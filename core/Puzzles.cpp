#include "Puzzles.h"

const std::vector<ChessPuzzle>& Puzzles::all() {
    // Yuraqanchyur dirq arandzin poqr xndir e, vortex petq e gtnel mat mek qaylov
    static const std::vector<ChessPuzzle> puzzles = {
        {"Mate in one - white queen",
         "7k/8/5KQ1/8/8/8/8/8 w - - 0 1",
         "g6g7", "Protect the queen with the king and trap the opposing king."},
        {"Mate in one - mirrored",
         "8/8/8/8/8/5KQ1/8/7k w - - 0 1",
         "g3g2", "The queen covers every escape square."},
        {"Fool's mate - black",
         "rnbqkbnr/pppp1ppp/8/4p3/6P1/5P2/PPPPP2P/RNBQKBNR b KQkq g3 0 2",
         "d8h4", "The queen attacks the weakened white king on h4."}
    };
    return puzzles;
}
