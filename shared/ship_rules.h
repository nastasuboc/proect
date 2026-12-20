#ifndef SHIP_RULES_H
#define SHIP_RULES_H

#include <cstdint>

#ifdef _WIN32
#ifdef WARSHIPS_RULES_BUILD
#define WARSHIPS_API __declspec(dllexport)
#else
#define WARSHIPS_API __declspec(dllimport)
#endif
#else
#define WARSHIPS_API __attribute__((visibility("default")))
#endif

namespace warships {

WARSHIPS_API bool canPlaceShip(
    const std::uint8_t* board,
    int boardSize,
    int x,
    int y,
    int length,
    bool horizontal
    );

}

#endif