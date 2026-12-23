#pragma once
#include "BoardState.h"
#include "Position.h"
#include <cstdint>

// Castling-i iravunqnery pahvum en flag-erov, voronq hanvum en arqayi kam navaki qaylic heto
// Kam erb navaky vercnum en ir skzbnakan vandakum
namespace CastlingRight {
constexpr std::uint8_t WhiteKingside  = 1;
constexpr std::uint8_t WhiteQueenside = 2;
constexpr std::uint8_t BlackKingside  = 4;
constexpr std::uint8_t BlackQueenside = 8;
constexpr std::uint8_t All = 15;
}

struct GameState {
    BoardState board;
    Color turn = Color::White;
    std::uint8_t castlingRights = 0;
    Position enPassantTarget{-1, -1};
    int halfmoveClock = 0;
    int fullmoveNumber = 1;
};
