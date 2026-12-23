#pragma once
#include "GameState.h"
#include "Move.h"
#include <vector>

namespace GameRules {
std::vector<Move> getLegalMoves(const GameState& state, Position from);
std::vector<Move> getAllLegalMoves(const GameState& state);
bool hasAnyLegalMoves(const GameState& state);
}
