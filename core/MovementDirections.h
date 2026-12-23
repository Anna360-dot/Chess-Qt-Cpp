#pragma once
#include "Position.h"
#include <array>

// Yndhanur anpopox sharjman uxutyunner, dinamik hishoghutyun chi ogtagorcvum
namespace MovementDirections {
inline constexpr std::array<Position, 8> Knight{{
    {-2,-1}, {-2,1}, {-1,-2}, {-1,2},
    { 1,-2}, { 1,2}, { 2,-1}, { 2,1}
}};
inline constexpr std::array<Position, 8> King{{
    {-1,-1}, {-1,0}, {-1,1}, {0,-1},
    { 0, 1}, { 1,-1}, { 1,0}, {1,1}
}};
inline constexpr std::array<Position, 4> Straight{{
    {1,0}, {-1,0}, {0,1}, {0,-1}
}};
inline constexpr std::array<Position, 4> Diagonal{{
    {1,1}, {1,-1}, {-1,1}, {-1,-1}
}};
}
