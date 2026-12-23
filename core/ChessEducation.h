#pragma once
#include "GameState.h"
#include "Move.h"
#include <string>
#include <vector>

struct ChessLesson {
    std::string title;
    std::string introduction;
    std::string practice;
};

namespace ChessEducation {
const std::vector<ChessLesson>& lessons();
std::string pieceName(PieceType type);
std::string explainPiece(PieceType type);
std::string explainMove(const GameState& before, const Move& move);
std::string explainPosition(const GameState& state);
}
