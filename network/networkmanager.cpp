
#include "networkmanager.h"
#include "networkprotocol.h"

#include <QAbstractSocket>
#include <QDateTime>
#include <QDebug>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkDatagram>
#include <QUuid>

// --------------------------------------------------
// Конструктор
// --------------------------------------------------

NetworkManager::NetworkManager(QObject *parent)
    : QObject(parent)
{
    m_deviceId = QUuid::createUuid().toString(
        QUuid::WithoutBraces
        );

    connect(
        &m_udpSocket,
        &QUdpSocket::readyRead,
        this,
        &NetworkManager::readPendingDatagrams
        );

    connect(
        &m_tcpServer,
        &QTcpServer::newConnection,
        this,
        &NetworkManager::onNewConnection
        );

    connect(
        &m_announceTimer,
        &QTimer::timeout,
        this,
        &NetworkManager::sendAnnouncement
        );

    connect(
        &m_playersCleanupTimer,
        &QTimer::timeout,
        this,
        [this]() {
            // Здесь можно добавить очистку списка
            // игроков, которые давно не отправляли announce.
        }
        );
}

// --------------------------------------------------
// Сброс сетевого состояния
// --------------------------------------------------

void NetworkManager::resetNetworkState()
{
    qDebug() << "<NetworkManager> Сброс сетевого состояния";

    closeCurrentSocket(false);

    m_announceTimer.stop();
    m_playersCleanupTimer.stop();

    m_pendingRemoteName.clear();
    m_enemyName.clear();

    setConnected(false);
}

// --------------------------------------------------
// Имя игрока
// --------------------------------------------------

QString NetworkManager::playerName() const
{
    return m_playerName;
}

void NetworkManager::setPlayerName(const QString &name)
{
    const QString trimmedName = name.trimmed();

    if (m_playerName == trimmedName)
        return;

    m_playerName = trimmedName;

    emit playerNameChanged();
}

// --------------------------------------------------
// Имя противника
// --------------------------------------------------

QString NetworkManager::enemyName() const
{
    return m_enemyName;
}

void NetworkManager::setEnemyName(const QString name)
{
    const QString trimmedName = name.trimmed();

    if (m_enemyName == trimmedName)
        return;

    m_enemyName = trimmedName;
}

// --------------------------------------------------
// Модель игроков
// --------------------------------------------------

PlayersModel *NetworkManager::playersModel()
{
    return &m_playersModel;
}

// --------------------------------------------------
// Проверка подключения
// --------------------------------------------------

bool NetworkManager::isConnected() const
{
    return m_connected;
}

// --------------------------------------------------
// Проверка работы сервера
// --------------------------------------------------

bool NetworkManager::isServerListening() const
{
    return m_tcpServer.isListening();
}

// --------------------------------------------------
// Запуск сервера
// --------------------------------------------------

void NetworkManager::startHosting()
{
    if (m_playerName.isEmpty()) {
        emit networkError(
            QStringLiteral("Сначала укажите имя игрока")
            );
        return;
    }

    const bool wasListening = m_tcpServer.isListening();

    startTcpServer();

    if (m_tcpServer.isListening()) {

        if (!wasListening)
            emit serverListeningChanged();

        qDebug()
            << "<NetworkManager> Сервер запущен."
            << "Ожидание подключения игрока...";
    }
}

// --------------------------------------------------
// Подключение клиента по IP из переменной окружения
// --------------------------------------------------

void NetworkManager::connectToServerFromEnvironment()
{
    if (m_playerName.isEmpty()) {
        emit networkError(
            QStringLiteral("Сначала укажите имя игрока")
            );
        return;
    }

    if (m_tcpSocket) {
        emit networkError(
            QStringLiteral("Соединение уже существует")
            );
        return;
    }

    // Получаем IP-адрес из переменной окружения.
    const QString serverIp =
        qEnvironmentVariable("WARSHIPS_SERVER_IP").trimmed();

    if (serverIp.isEmpty()) {
        emit networkError(
            QStringLiteral(
                "Не задана переменная окружения WARSHIPS_SERVER_IP"
                )
            );
        return;
    }

    // Проверяем корректность IPv4-адреса.
    QHostAddress address;

    if (!address.setAddress(serverIp)
        || address.protocol() != QAbstractSocket::IPv4Protocol) {

        emit networkError(
            QStringLiteral("Некорректный IPv4-адрес сервера: ")
            + serverIp
            );
        return;
    }

    auto *socket = new QTcpSocket(this);

    m_tcpSocket = socket;

    connect(
        socket,
        &QTcpSocket::connected,
        this,
        [this]() {
            qDebug()
            << "<NetworkManager> TCP-соединение установлено";

            QJsonObject request;

            request["type"] =
                NetworkProtocol::ConnectionRequest;

            request["protocol"] =
                NetworkProtocol::Version;

            request["game"] =
                NetworkProtocol::GameName;

            request["id"] =
                m_deviceId;

            request["name"] =
                m_playerName;

            sendJson(request);
        }
        );

    connect(
        socket,
        &QTcpSocket::readyRead,
        this,
        &NetworkManager::onSocketReadyRead
        );

    connect(
        socket,
        &QTcpSocket::disconnected,
        this,
        &NetworkManager::onSocketDisconnected
        );

    connect(
        socket,
        &QTcpSocket::errorOccurred,
        this,
        &NetworkManager::onSocketError
        );

    qDebug()
        << "<NetworkManager> Подключение к серверу:"
        << serverIp
        << "порт:"
        << NetworkProtocol::TcpPort;

    socket->connectToHost(
        address,
        NetworkProtocol::TcpPort
        );
}

// --------------------------------------------------
// Запуск обнаружения игроков через UDP
// --------------------------------------------------

void NetworkManager::startDiscovery()
{
    if (m_playerName.isEmpty()) {
        emit networkError(
            QStringLiteral("Сначала укажите имя игрока")
            );
        return;
    }

    startTcpServer();

    if (!m_tcpServer.isListening()) {
        emit networkError(
            QStringLiteral(
                "TCP-сервер не запущен. Обнаружение остановлено."
                )
            );
        return;
    }

    if (m_udpSocket.state() != QAbstractSocket::BoundState) {

        const bool success = m_udpSocket.bind(
            QHostAddress::AnyIPv4,
            NetworkProtocol::UdpPort,
            QUdpSocket::ShareAddress
                | QUdpSocket::ReuseAddressHint
            );

        if (!success) {
            emit networkError(
                QStringLiteral("Не удалось открыть UDP-порт: ")
                + m_udpSocket.errorString()
                );
            return;
        }
    }

    m_announceTimer.start(1000);
    m_playersCleanupTimer.start(3000);

    sendAnnouncement();
}

// --------------------------------------------------
// Остановка UDP-обнаружения
// --------------------------------------------------

void NetworkManager::stopDiscovery()
{
    m_announceTimer.stop();
    m_playersCleanupTimer.stop();

    if (m_udpSocket.state() == QAbstractSocket::BoundState)
        m_udpSocket.close();

    m_playersModel.clear();
}

// --------------------------------------------------
// Запуск TCP-сервера
// --------------------------------------------------

void NetworkManager::startTcpServer()
{
    if (m_tcpServer.isListening())
        return;

    const bool success = m_tcpServer.listen(
        QHostAddress::AnyIPv4,
        NetworkProtocol::TcpPort
        );

    if (!success) {
        emit networkError(
            QStringLiteral("Не удалось открыть TCP-порт: ")
            + m_tcpServer.errorString()
            );
    }
}

// --------------------------------------------------
// Отправка UDP-объявления
// --------------------------------------------------

void NetworkManager::sendAnnouncement()
{
    if (m_playerName.isEmpty())
        return;

    if (m_udpSocket.state() != QAbstractSocket::BoundState)
        return;

    QJsonObject object;

    object["type"] =
        NetworkProtocol::PlayerAnnounce;

    object["protocol"] =
        NetworkProtocol::Version;

    object["game"] =
        NetworkProtocol::GameName;

    object["id"] =
        m_deviceId;

    object["name"] =
        m_playerName;

    object["port"] =
        static_cast<int>(NetworkProtocol::TcpPort);

    object["timestamp"] =
        QDateTime::currentMSecsSinceEpoch();

    const QByteArray data =
        QJsonDocument(object).toJson(
            QJsonDocument::Compact
            );

    const qint64 bytesWritten =
        m_udpSocket.writeDatagram(
            data,
            QHostAddress::Broadcast,
            NetworkProtocol::UdpPort
            );

    if (bytesWritten < 0) {
        emit networkError(
            QStringLiteral("Ошибка отправки UDP: ")
            + m_udpSocket.errorString()
            );
    }
}

// --------------------------------------------------
// Получение UDP-объявлений других игроков
// --------------------------------------------------

void NetworkManager::readPendingDatagrams()
{
    while (m_udpSocket.hasPendingDatagrams()) {

        const QNetworkDatagram datagram =
            m_udpSocket.receiveDatagram();

        if (datagram.isNull())
            continue;

        const QJsonDocument document =
            QJsonDocument::fromJson(datagram.data());

        if (!document.isObject())
            continue;

        const QJsonObject object =
            document.object();

        const QString type =
            object["type"].toString();

        if (type != NetworkProtocol::PlayerAnnounce)
            continue;

        const int protocol =
            object["protocol"].toInt();

        if (protocol != NetworkProtocol::Version)
            continue;

        const QString game =
            object["game"].toString();

        if (game != NetworkProtocol::GameName)
            continue;

        const QString id =
            object["id"].toString();

        const QString name =
            object["name"].toString();

        const int port =
            object["port"].toInt();

        if (id.isEmpty()
            || name.isEmpty()
            || port <= 0
            || port > 65535) {
            continue;
        }

        if (id == m_deviceId)
            continue;

        m_playersModel.addOrUpdatePlayer(
            id,
            name,
            datagram.senderAddress(),
            static_cast<quint16>(port)
            );
    }
}

// --------------------------------------------------
// Обработка нового входящего TCP-подключения
// --------------------------------------------------

void NetworkManager::onNewConnection()
{
    while (m_tcpServer.hasPendingConnections()) {

        QTcpSocket *socket =
            m_tcpServer.nextPendingConnection();

        if (!socket)
            continue;

        // Одновременно принимаем только одного соперника.
        if (m_tcpSocket) {
            socket->disconnectFromHost();
            socket->deleteLater();
            continue;
        }

        m_tcpSocket = socket;

        qDebug()
            << "<NetworkManager> Входящее подключение:"
            << socket->peerAddress().toString();

        connect(
            socket,
            &QTcpSocket::readyRead,
            this,
            &NetworkManager::onSocketReadyRead
            );

        connect(
            socket,
            &QTcpSocket::disconnected,
            this,
            &NetworkManager::onSocketDisconnected
            );

        connect(
            socket,
            &QTcpSocket::errorOccurred,
            this,
            &NetworkManager::onSocketError
            );
    }
}

// --------------------------------------------------
// Подключение игрока из списка обнаруженных устройств
// --------------------------------------------------

void NetworkManager::connectToPlayer(int index)
{
    if (index < 0 || index >= m_playersModel.rowCount()) {
        emit networkError(
            QStringLiteral("Игрок не выбран")
            );
        return;
    }

    if (m_tcpSocket) {
        emit networkError(
            QStringLiteral("Соединение уже существует")
            );
        return;
    }

    const QHostAddress address =
        m_playersModel.addressAt(index);

    const quint16 port =
        m_playersModel.portAt(index);

    if (address.isNull() || port == 0) {
        emit networkError(
            QStringLiteral("Некорректный адрес игрока")
            );
        return;
    }

    auto *socket = new QTcpSocket(this);

    m_tcpSocket = socket;

    connect(
        socket,
        &QTcpSocket::connected,
        this,
        [this]() {
            QJsonObject request;

            request["type"] =
                NetworkProtocol::ConnectionRequest;

            request["protocol"] =
                NetworkProtocol::Version;

            request["game"] =
                NetworkProtocol::GameName;

            request["id"] =
                m_deviceId;

            request["name"] =
                m_playerName;

            sendJson(request);
        }
        );

    connect(
        socket,
        &QTcpSocket::readyRead,
        this,
        &NetworkManager::onSocketReadyRead
        );

    connect(
        socket,
        &QTcpSocket::disconnected,
        this,
        &NetworkManager::onSocketDisconnected
        );

    connect(
        socket,
        &QTcpSocket::errorOccurred,
        this,
        &NetworkManager::onSocketError
        );

    qDebug()
        << "<NetworkManager> Подключение к игроку:"
        << address.toString()
        << "порт:"
        << port;

    socket->connectToHost(address, port);
}

// --------------------------------------------------
// Чтение данных из TCP-сокета
// --------------------------------------------------

void NetworkManager::onSocketReadyRead()
{
    if (!m_tcpSocket)
        return;

    while (m_tcpSocket->canReadLine()) {

        const QByteArray line =
            m_tcpSocket->readLine().trimmed();

        if (line.isEmpty())
            continue;

        const QJsonDocument document =
            QJsonDocument::fromJson(line);

        if (!document.isObject()) {
            qDebug()
            << "<NetworkManager> Получено некорректное JSON-сообщение";
            continue;
        }

        processJson(document.object());
    }
}

// --------------------------------------------------
// Обработка JSON-сообщений
// --------------------------------------------------

void NetworkManager::processJson(const QJsonObject &object)
{
    const QString type =
        object["type"].toString();

    const int protocol =
        object["protocol"].toInt();

    if (protocol != NetworkProtocol::Version) {
        qDebug()
        << "<NetworkManager> Несовместимая версия протокола";
        return;
    }

    const QString game =
        object["game"].toString();

    if (!game.isEmpty()
        && game != NetworkProtocol::GameName) {
        qDebug()
        << "<NetworkManager> Получено сообщение другой игры";
        return;
    }

    // Запрос на подключение.
    if (type == NetworkProtocol::ConnectionRequest) {

        const QString remoteName =
            object["name"].toString().trimmed();

        if (remoteName.isEmpty())
            return;

        if (m_connected) {
            qDebug()
            << "<NetworkManager> Игрок уже подключен";
            return;
        }

        m_pendingRemoteName = remoteName;

        qDebug()
            << "<NetworkManager> Запрос на подключение от:"
            << remoteName;

        emit connectionRequestReceived(remoteName);

        return;
    }

    // Подключение принято.
    if (type == NetworkProtocol::ConnectionAccepted) {

        m_announceTimer.stop();
        m_playersCleanupTimer.stop();

        const QString remoteName =
            object["name"].toString();

        setEnemyName(remoteName);

        qDebug()
            << "<NetworkManager> Подключение принято:"
            << remoteName;

        setConnected(true);

        return;
    }

    // Подключение отклонено.
    if (type == NetworkProtocol::ConnectionRejected) {

        qDebug()
        << "<NetworkManager> Получен отказ подключения";

        const QString reason =
            object["reason"].toString(
                QStringLiteral("Подключение отклонено")
                );

        emit connectionRejected(reason);

        QTimer::singleShot(
            100,
            this,
            [this]() {
                closeCurrentSocket(false);
            }
            );

        return;
    }

    // Противник отключился.
    if (type == "OPPONENT_DISCONNECTED") {

        qDebug()
        << "<NetworkManager> Противник отключился";

        emit opponentDisconnected();

        closeCurrentSocket(false);

        return;
    }

    // Игровое действие.
    if (type == NetworkProtocol::GameAction) {

        const QString action =
            object["action"].toString();

        const QVariantMap data =
            object["data"].toObject().toVariantMap();

        emit gameActionReceived(action, data);

        return;
    }

    qDebug()
        << "<NetworkManager> Неизвестный тип сообщения:"
        << type;
}

// --------------------------------------------------
// Принятие входящего подключения
// --------------------------------------------------

void NetworkManager::acceptConnection()
{
    if (!m_tcpSocket)
        return;

    if (m_tcpSocket->state()
        != QAbstractSocket::ConnectedState) {
        return;
    }

    QJsonObject response;

    response["type"] =
        NetworkProtocol::ConnectionAccepted;

    response["protocol"] =
        NetworkProtocol::Version;

    response["game"] =
        NetworkProtocol::GameName;

    response["name"] =
        m_playerName;

    sendJson(response);

    m_announceTimer.stop();
    m_playersCleanupTimer.stop();

    setEnemyName(m_pendingRemoteName);

    m_pendingRemoteName.clear();

    qDebug()
        << "<NetworkManager> Подключение принято."
        << "Противник:"
        << m_enemyName;

    setConnected(true);
}

// --------------------------------------------------
// Отклонение входящего подключения
// --------------------------------------------------

void NetworkManager::rejectConnection()
{
    if (!m_tcpSocket)
        return;

    QTcpSocket *socket = m_tcpSocket.data();

    QJsonObject response;

    response["type"] =
        NetworkProtocol::ConnectionRejected;

    response["protocol"] =
        NetworkProtocol::Version;

    response["game"] =
        NetworkProtocol::GameName;

    response["reason"] =
        QStringLiteral("Игрок отклонил запрос");

    sendJson(response);

    m_pendingRemoteName.clear();

    qDebug()
        << "<NetworkManager> Запрос подключения отклонён";

    // Закрываем соединение после отправки ответа.
    connect(
        socket,
        &QTcpSocket::bytesWritten,
        this,
        [this](qint64) {
            if (!m_tcpSocket)
                return;

            if (m_tcpSocket->bytesToWrite() == 0)
                closeCurrentSocket(false);
        },
        Qt::SingleShotConnection
        );

    socket->flush();

    // Если данные уже отправлены, закрываем соединение.
    if (socket->bytesToWrite() == 0)
        closeCurrentSocket(false);
}

// --------------------------------------------------
// Отправка игрового действия
// --------------------------------------------------

void NetworkManager::sendGameAction(
    const QString &action,
    const QVariantMap &data
    )
{
    if (!m_connected || !m_tcpSocket)
        return;

    if (m_tcpSocket->state()
        != QAbstractSocket::ConnectedState) {
        return;
    }

    QJsonObject object;

    object["type"] =
        NetworkProtocol::GameAction;

    object["protocol"] =
        NetworkProtocol::Version;

    object["game"] =
        NetworkProtocol::GameName;

    object["action"] =
        action;

    object["data"] =
        QJsonObject::fromVariantMap(data);

    sendJson(object);
}

// --------------------------------------------------
// Отправка JSON через TCP
// --------------------------------------------------

void NetworkManager::sendJson(const QJsonObject &object)
{
    if (!m_tcpSocket)
        return;

    if (m_tcpSocket->state()
        != QAbstractSocket::ConnectedState) {
        return;
    }

    QByteArray data =
        QJsonDocument(object).toJson(
            QJsonDocument::Compact
            );

    // Каждое сообщение заканчивается символом новой строки.
    data.append('\n');

    const qint64 bytesWritten =
        m_tcpSocket->write(data);

    if (bytesWritten < 0) {
        emit networkError(
            QStringLiteral("Ошибка отправки TCP: ")
            + m_tcpSocket->errorString()
            );
        return;
    }

    m_tcpSocket->flush();
}

// --------------------------------------------------
// Отключение от противника
// --------------------------------------------------

void NetworkManager::disconnectFromPlayer()
{
    qDebug()
    << "<NetworkManager> Игрок закрывает соединение";

    if (m_tcpSocket) {

        QJsonObject object;

        object["type"] =
            "OPPONENT_DISCONNECTED";

        object["protocol"] =
            NetworkProtocol::Version;

        object["game"] =
            NetworkProtocol::GameName;

        sendJson(object);

        setEnemyName("");

        m_tcpSocket->disconnectFromHost();
    }

    m_announceTimer.stop();

    setConnected(false);
}

// --------------------------------------------------
// Закрытие текущего TCP-соединения
// --------------------------------------------------

void NetworkManager::closeCurrentSocket(bool notifyOpponent)
{
    if (notifyOpponent && m_tcpSocket) {

        QJsonObject object;

        object["type"] =
            "OPPONENT_DISCONNECTED";

        object["protocol"] =
            NetworkProtocol::Version;

        object["game"] =
            NetworkProtocol::GameName;

        sendJson(object);
    }

    if (m_tcpSocket) {

        QTcpSocket *socket =
            m_tcpSocket.data();

        m_tcpSocket.clear();

        socket->disconnectFromHost();
        socket->deleteLater();
    }

    m_pendingRemoteName.clear();
    m_enemyName.clear();

    setConnected(false);
}

// --------------------------------------------------
// Обработка отключения TCP-соединения
// --------------------------------------------------

void NetworkManager::onSocketDisconnected()
{
    qDebug()
    << "<NetworkManager> TCP-соединение закрыто";

    if (m_connected) {
        emit opponentDisconnected();
    }

    m_pendingRemoteName.clear();

    if (m_tcpSocket) {

        QTcpSocket *socket =
            m_tcpSocket.data();

        m_tcpSocket.clear();

        socket->deleteLater();
    }

    m_enemyName.clear();

    setConnected(false);
}

// --------------------------------------------------
// Обработка ошибок TCP-соединения
// --------------------------------------------------

void NetworkManager::onSocketError(
    QAbstractSocket::SocketError error
    )
{
    Q_UNUSED(error)

    if (!m_tcpSocket)
        return;

    const QString message =
        m_tcpSocket->errorString();

    qDebug()
        << "<NetworkManager> Ошибка TCP:"
        << message;

    emit networkError(message);

    // Освобождаем сокет, чтобы можно было
    // повторить попытку подключения.
    closeCurrentSocket(false);
}

// --------------------------------------------------
// Изменение состояния подключения
// --------------------------------------------------

void NetworkManager::setConnected(bool value)
{
    if (m_connected == value)
        return;

    m_connected = value;

    emit connectedChanged();
}

// --------------------------------------------------
// Идентификатор устройства
// --------------------------------------------------

QString NetworkManager::deviceId() const
{
    return m_deviceId;
}
