#include "ChessEducation.h"
#include "ChessHistory.h"
#include "ChessNotation.h"
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void expect(bool condition, const char* message) {
    if(!condition) throw std::runtime_error(message);
}

bool containsArmenian(const std::string& text) {
    // Hayeren tareri UTF-8 kodavorumy sksvum e 0xD4, 0xD5 kam 0xD6 baiterov.
    for(unsigned char byte : text)
        if(byte >= 0xD4 && byte <= 0xD6) return true;
    return false;
}
}

int main() {
    try {
        const auto& lessons = ChessEducation::lessons();
        expect(lessons.size() == 10, "Expected ten introductory chess lessons");
        for(const auto& lesson : lessons) {
            expect(!lesson.title.empty() && !lesson.introduction.empty() && !lesson.practice.empty(),
                   "Incomplete chess lesson");
            expect(!containsArmenian(lesson.title + lesson.introduction + lesson.practice),
                   "Found non-English chess lesson content");
        }
        Game opening;
        const auto legal = opening.getAllLegalMoves();
        expect(!legal.empty(), "Expected legal starting moves");
        const std::string explanation = ChessEducation::explainMove(opening.getState(), legal.front());
        expect(explanation.find("Move played:") != std::string::npos,
               "Move explanation is incomplete");
        expect(!containsArmenian(explanation), "Move explanation contains Armenian text");
        expect(!containsArmenian(ChessEducation::explainPosition(opening.getState())),
               "Position explanation contains Armenian text");
        for(const auto& entry : ChessHistory::games()) {
            expect(!containsArmenian(entry.title + entry.players + entry.event + entry.lesson),
                   "Historic game text contains Armenian");
            Game game;
            std::string error;
            expect(ChessNotation::fromPgn(entry.pgn, game, error), "Historic game PGN invalid");
            expect(entry.featuredPly >= 0 &&
                   entry.featuredPly < static_cast<int>(game.getMoveHistory().size()),
                   "Historic game featured ply out of range");
        }
        std::cout << "Content, localization and historical games tests passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << '\n';
        return 1;
    }
}
