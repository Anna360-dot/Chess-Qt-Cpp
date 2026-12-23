#pragma once
#include "GamePieces.h"
#include <array>

struct BoardState {
    std::array<std::array<Piece, 8>, 8> squares{};

    void initBoard();
};
