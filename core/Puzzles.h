#pragma once
#include <string>
#include <vector>

struct ChessPuzzle {
    std::string title;
    std::string fen;
    std::string solutionUci;
    std::string explanation;
};

namespace Puzzles {
const std::vector<ChessPuzzle>& all();
}
