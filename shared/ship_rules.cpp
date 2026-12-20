#include "ship_rules.h"

#include <algorithm>

namespace warships {

bool canPlaceShip(
    const std::uint8_t* board,
    int boardSize,
    int x,
    int y,
    int length,
    bool horizontal
    )
{
    if (board == nullptr || boardSize <= 0)
        return false;

    if (length <= 0 || length > boardSize)
        return false;

    if (x < 0 || y < 0 ||
        x >= boardSize || y >= boardSize)
        return false;

    if (horizontal) {
        if (x + length > boardSize)
            return false;
    } else {
        if (y + length > boardSize)
            return false;
    }

    const int startX = std::max(0, x - 1);
    const int startY = std::max(0, y - 1);

    const int endX = std::min(
        boardSize - 1,
        horizontal ? x + length : x + 1
        );

    const int endY = std::min(
        boardSize - 1,
        horizontal ? y + 1 : y + length
        );

    for (int row = startY; row <= endY; ++row) {
        for (int col = startX; col <= endX; ++col) {
            const int index = row * boardSize + col;

            if (board[index] != 0)
                return false;
        }
    }

    return true;
}

}
