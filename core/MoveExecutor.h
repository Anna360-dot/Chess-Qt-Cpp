#pragma once
#include "GameState.h"
#include "Move.h"

namespace MoveExecutor {
// Nakhapayman: qayly arden stugvel e GameRules-i koghmic
// Nuyn funkcian ogtagorcum enq irakan ev pordznakan qayleri hamar
void apply(GameState& state, const Move& move);
}
