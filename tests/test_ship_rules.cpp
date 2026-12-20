#include <QtTest>
#include "ship_rules.h"

#include <cstdint>

class ShipRulesTest : public QObject
{
    Q_OBJECT

private slots:

    // Размещение корабля на пустом поле
    void canPlaceOnEmptyBoard()
    {
        std::uint8_t board[100] = {};

        QVERIFY(warships::canPlaceShip(
            board, 10, 2, 2, 3, true
            ));
    }

    // Горизонтальное размещение
    void canPlaceHorizontal()
    {
        std::uint8_t board[100] = {};

        QVERIFY(warships::canPlaceShip(
            board, 10, 1, 3, 4, true
            ));
    }

    // Вертикальное размещение
    void canPlaceVertical()
    {
        std::uint8_t board[100] = {};

        QVERIFY(warships::canPlaceShip(
            board, 10, 3, 1, 4, false
            ));
    }

    // Нельзя выйти за границы поля
    void cannotPlaceOutsideBoard()
    {
        std::uint8_t board[100] = {};

        QVERIFY(!warships::canPlaceShip(
            board, 10, 8, 2, 3, true
            ));
    }

    // Нельзя разместить корабль поверх другого
    void cannotOverlapShips()
    {
        std::uint8_t board[100] = {};
        board[4 * 10 + 4] = 1;

        QVERIFY(!warships::canPlaceShip(
            board, 10, 4, 4, 2, true
            ));
    }

    // Нельзя размещать корабли вплотную друг к другу
    void cannotPlaceNextToAnotherShip()
    {
        std::uint8_t board[100] = {};
        board[4 * 10 + 4] = 1;

        QVERIFY(!warships::canPlaceShip(
            board, 10, 5, 4, 2, true
            ));
    }

    // Некорректная длина корабля
    void rejectsInvalidLength()
    {
        std::uint8_t board[100] = {};

        QVERIFY(!warships::canPlaceShip(
            board, 10, 2, 2, 0, true
            ));

        QVERIFY(!warships::canPlaceShip(
            board, 10, 2, 2, 11, true
            ));
    }

    // Нулевой указатель на игровое поле
    void rejectsNullBoard()
    {
        QVERIFY(!warships::canPlaceShip(
            nullptr, 10, 2, 2, 3, true
            ));
    }
};

QTEST_APPLESS_MAIN(ShipRulesTest)

#include "test_ship_rules.moc"