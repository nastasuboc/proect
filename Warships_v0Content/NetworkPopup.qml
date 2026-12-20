
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Effects
import QtMultimedia

Popup {
    id: networkPopup

    width: 385
    height: 500

    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape

    anchors.centerIn: Overlay.overlay

    background: Image {
        source: "images/LogoTable.png"
        fillMode: Image.Stretch
    }

    Overlay.modal: Rectangle {
        color: "#000000"
        opacity: 0.7
    }

    property string errorText: ""
    property bool showPlayers: false

    SoundEffect {
        id: clickSound
        source: "sounds/click.wav"
        volume: 1.0
    }

    ConnectionRequestPopup {
        id: connectionRequestPopup
    }

    // Окно ожидания подключения
    Popup {
        id: statusPopup

        width: 380
        height: 240

        modal: true
        focus: true
        closePolicy: Popup.NoAutoClose

        anchors.centerIn: Overlay.overlay

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 12

            BusyIndicator {
                running: statusPopup.visible
                Layout.alignment: Qt.AlignHCenter
            }

            Text {
                text: "Подключение..."
                color: "#C1C9CC"
                font.bold: true
                Layout.alignment: Qt.AlignHCenter
            }

            Text {
                id: statusText
                text: "Ожидание ответа от игрока"
                color: "#C1C9CC"
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                Layout.alignment: Qt.AlignHCenter
            }
        }
    }

    onOpened: {
        showPlayers = false
        errorText = ""

        connectionRequestPopup.close()
        statusPopup.close()

        nameInput.clear()
        nameInput.forceActiveFocus()
    }

    onClosed: {
        connectionRequestPopup.close()
        statusPopup.close()

        networkManager.stopDiscovery()

        showPlayers = false
        errorText = ""

        nameInput.clear()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 10

        Text {
            text: networkPopup.showPlayers
                  ? "Выберите режим игры"
                  : "Введите имя"

            font.pixelSize: 20
            font.bold: true
            color: "#C1C9CC"

            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 5
            Layout.topMargin: 70
        }

        StackLayout {
            id: pages

            Layout.fillWidth: true
            Layout.fillHeight: true

            currentIndex: networkPopup.showPlayers ? 1 : 0

            // Страница 0: ввод имени
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.centerIn: parent

                    width: 300
                    spacing: 12

                    TextField {
                        id: nameInput

                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 280
                        Layout.preferredHeight: 50

                        background: Rectangle {
                            color: "#162433"
                            border.width: 2
                            border.color: "#C1C9CC"
                            radius: 5
                        }

                        color: "#C1C9CC"
                        font.pixelSize: 16
                        maximumLength: 15

                        onTextChanged: {
                            networkPopup.errorText = ""
                        }

                        Keys.onReturnPressed: {
                            acceptNameButton.clicked()
                        }

                        Keys.onEnterPressed: {
                            acceptNameButton.clicked()
                        }
                    }

                    Text {
                        text: networkPopup.errorText
                        color: "#D32F2F"
                        visible: text.length > 0
                        horizontalAlignment: Text.AlignHCenter

                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 280

                        wrapMode: Text.WordWrap
                    }

                    Item {
                        Layout.fillHeight: true
                    }

                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        spacing: 5

                        Button {
                            id: acceptNameButton

                            text: "Принять"

                            contentItem: Text {
                                text: acceptNameButton.text
                                color: "#C1C9CC"
                                verticalAlignment: Text.AlignVCenter
                                horizontalAlignment: Text.AlignHCenter
                            }

                            font.pixelSize: 16
                            leftPadding: acceptNameButton.pressed ? 8 : 4
                            topPadding: acceptNameButton.pressed ? 8 : 4

                            implicitWidth: 140
                            implicitHeight: implicitWidth / 3.4

                            enabled: nameInput.text.trim().length > 0

                            onClicked: {
                                clickSound.play()

                                const name = nameInput.text.trim()

                                if (name.length === 0) {
                                    networkPopup.errorText =
                                        "Введите имя игрока"

                                    nameInput.forceActiveFocus()
                                    return
                                }

                                networkManager.playerName = name

                                console.log(
                                    "<NetworkPopup> имя игрока:",
                                    networkManager.playerName
                                )

                                networkPopup.showPlayers = true
                            }

                            background: Image {
                                source: acceptNameButton.pressed
                                        ? "images/ButtonBG_pressed.png"
                                        : (acceptNameButton.hovered
                                           && acceptNameButton.enabled)
                                          ? "images/ButtonBG_hover.png"
                                          : "images/ButtonBG_not_pressed.png"

                                fillMode: Image.Stretch
                                opacity: acceptNameButton.enabled ? 1.0 : 0.5
                            }
                        }

                        Button {
                            id: rejectButton

                            text: "Отмена"

                            contentItem: Text {
                                text: rejectButton.text
                                color: "#C1C9CC"
                                verticalAlignment: Text.AlignVCenter
                                horizontalAlignment: Text.AlignHCenter
                            }

                            font.pixelSize: 16
                            leftPadding: rejectButton.pressed ? 8 : 4
                            topPadding: rejectButton.pressed ? 8 : 4

                            implicitWidth: 140
                            implicitHeight: implicitWidth / 3.4

                            onClicked: {
                                clickSound.play()
                                networkPopup.close()
                            }

                            background: Image {
                                source: rejectButton.pressed
                                        ? "images/ButtonBG_pressed.png"
                                        : rejectButton.hovered
                                          ? "images/ButtonBG_hover.png"
                                          : "images/ButtonBG_not_pressed.png"

                                fillMode: Image.Stretch
                            }
                        }
                    }
                }
            }

            // Страница 1: выбор режима игры
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.centerIn: parent

                    width: 300
                    spacing: 18

                    Text {
                        text: "Выберите способ игры"
                        color: "#C1C9CC"
                        font.pixelSize: 17
                        font.bold: true
                        Layout.alignment: Qt.AlignHCenter
                    }

                    // Режим хоста
                    Button {
                        id: hostButton

                        text: "Создать игру"
                        Layout.alignment: Qt.AlignHCenter

                        implicitWidth: 220
                        implicitHeight: 55

                        contentItem: Text {
                            text: hostButton.text
                            color: "#C1C9CC"
                            font.pixelSize: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        background: Image {
                            source: hostButton.pressed
                                    ? "images/ButtonBG_pressed.png"
                                    : hostButton.hovered
                                      ? "images/ButtonBG_hover.png"
                                      : "images/ButtonBG_not_pressed.png"

                            fillMode: Image.Stretch
                        }

                        onClicked: {
                            clickSound.play()

                            networkPopup.errorText = ""

                            networkManager.startHosting()

                            if (networkManager.serverListening) {
                                statusText.text =
                                    "Сервер запущен. Ожидаем подключения игрока..."

                                statusPopup.open()
                            }
                        }
                    }

                    // Режим клиента
                    Button {
                        id: clientButton

                        text: "Подключиться"
                        Layout.alignment: Qt.AlignHCenter

                        implicitWidth: 220
                        implicitHeight: 55

                        contentItem: Text {
                            text: clientButton.text
                            color: "#C1C9CC"
                            font.pixelSize: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        background: Image {
                            source: clientButton.pressed
                                    ? "images/ButtonBG_pressed.png"
                                    : clientButton.hovered
                                      ? "images/ButtonBG_hover.png"
                                      : "images/ButtonBG_not_pressed.png"

                            fillMode: Image.Stretch
                        }

                        onClicked: {
                            clickSound.play()

                            networkPopup.errorText = ""

                            statusText.text = "Подключение к серверу..."
                            statusPopup.open()

                            networkManager.connectToServerFromEnvironment()
                        }
                    }

                    Text {
                        text: "IP сервера берётся из переменной\nWARSHIPS_SERVER_IP"
                        color: "#C1C9CC"
                        font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Text {
                        text: networkPopup.errorText
                        color: "#D32F2F"
                        visible: text.length > 0
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                        Layout.preferredWidth: 280
                    }

                    Button {
                        id: backButton

                        text: "Назад"
                        Layout.alignment: Qt.AlignHCenter

                        implicitWidth: 140
                        implicitHeight: 42

                        onClicked: {
                            clickSound.play()

                            statusPopup.close()
                            networkPopup.showPlayers = false
                            networkPopup.errorText = ""

                            nameInput.forceActiveFocus()
                        }

                        background: Image {
                            source: backButton.pressed
                                    ? "images/ButtonBG_pressed.png"
                                    : backButton.hovered
                                      ? "images/ButtonBG_hover.png"
                                      : "images/ButtonBG_not_pressed.png"

                            fillMode: Image.Stretch
                        }

                        contentItem: Text {
                            text: backButton.text
                            color: "#C1C9CC"
                            font.pixelSize: 16
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }
        }
    }

    // Обработка сетевых событий
    Connections {
        target: networkManager

        function onConnectionRequestReceived(playerName) {
            if (!networkPopup.visible)
                return

            if (!networkPopup.showPlayers)
                return

            if (networkManager.playerName.trim().length === 0)
                return

            statusPopup.close()

            connectionRequestPopup.requestedPlayerName =
                playerName

            connectionRequestPopup.open()
        }

        function onConnectedChanged() {
            if (!networkManager.connected)
                return

            connectionRequestPopup.close()
            statusPopup.close()

            networkPopup.close()
            stackView.push("PlacementScreen.qml")
        }

        function onNetworkError(message) {
            statusPopup.close()

            networkPopup.errorText = message

            console.log(
                "<NetworkPopup> Ошибка сети:",
                message
            )
        }

        function onConnectionRejected(reason) {
            statusPopup.close()

            networkPopup.errorText = reason

            console.log(
                "<NetworkPopup> Подключение отклонено:",
                reason
            )
        }
    }
}
