#pragma once
#include "GameState.h"
#include <string>

// Dirqeri havasarutyan stugum krknutyunneri hamar ev avtomat voch-vokii stugum
namespace PositionKey {
std::string make(const GameState& state);
bool insufficientMaterial(const BoardState& board);
}
