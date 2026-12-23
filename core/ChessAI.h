#pragma once
#include "GameState.h"
#include "Move.h"
#include <string>
#include <vector>

struct AiSettings {
    int depth = 2;              // 1 = hesht, 2 = mijin, 3 = bard, 4 = amenabard
    int maxNodes = 60000;       // Voronman qayleri qanaky sahmanapakum enq, vor shat erkar chashxati
    bool randomize = false;     // Hesht AI-n karogh e yntrel tarber qayler
};

struct AiResult {
    bool hasMove = false;
    Move move;
    int scoreWhite = 0;         // Drakan tivy nshanakum e spitakneri aravelutyun, 100-y mot 1 zinvor e
    int nodes = 0;
    std::vector<Move> line;    // Lavaguyn qayleri hajordakanutyun
};

namespace ChessAI {
int evaluate(const GameState& state);                  // Dirqi arag gnahatakan centipawn-nerov
AiResult analyze(const GameState& state, AiSettings settings = {});
int scoreMove(const GameState& state, const Move& move, AiSettings settings = {});
}

struct CoachReport {
    int lossCentipawns = 0;
    std::string message;
    Move bestMove;
};
namespace ChessCoach {
CoachReport explain(const GameState& before, const Move& played, int depth = 2);
}
