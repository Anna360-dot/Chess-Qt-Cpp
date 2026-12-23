#pragma once
#include "GameState.h"
#include "Move.h"
#include <vector>

namespace MoveGenerator {
// Qareri sharjery, sovorakan vercnumy, zinvori poxakerpumy ev en passant-y
// Sepakan arqayi anvtangutyuny ev castling-y stugvum en GameRules-um
std::vector<Move> generatePseudoMoves(const GameState& state, Position from);
}
