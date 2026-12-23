#pragma once
#include "BoardState.h"
#include "Position.h"

namespace AttackDetector {
bool isSquareAttacked(const BoardState& board, Position target, Color attacker);
bool isKingInCheck(const BoardState& board, Color kingColor);
}
