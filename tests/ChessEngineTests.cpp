#include "Game.h"
#include "AttackDetector.h"
#include "MoveExecutor.h"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool contains(const std::vector<Position>& moves, Position p) {
    return std::find(moves.begin(), moves.end(), p) != moves.end();
}

int countAllLegalMoves(const GameState& state) {
    int count = 0;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            count += static_cast<int>(GameRules::getLegalMoves(state, {r, c}).size());
    return count;
}

std::uint64_t perft(const GameState& s, int depth) {
    if (depth == 0) return 1;
    std::uint64_t nodes = 0;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            for (const Move& move : GameRules::getLegalMoves(s, {r, c})) {
                GameState next = s;
                MoveExecutor::apply(next, move);
                nodes += perft(next, depth - 1);
            }
        }
    }
    return nodes;
}

GameState emptyState(Color turn = Color::White) {
    GameState s{};
    s.turn = turn;
    return s;
}

void set(GameState& s, int row, int col, PieceType type, Color color) {
    s.board.squares[row][col] = {type, color};
}

bool sameBoard(const BoardState& a, const BoardState& b) {
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            if (a.squares[r][c].piece != b.squares[r][c].piece ||
                a.squares[r][c].color != b.squares[r][c].color) return false;
    return true;
}

bool sameState(const GameState& a, const GameState& b) {
    return sameBoard(a.board, b.board) &&
        a.turn == b.turn && a.castlingRights == b.castlingRights &&
        a.enPassantTarget == b.enPassantTarget &&
        a.halfmoveClock == b.halfmoveClock && a.fullmoveNumber == b.fullmoveNumber;
}

int tests = 0;
template <typename Function>
void run(const char* name, Function test) {
    test();
    ++tests;
    std::cout << "PASS " << tests << ": " << name << '\n';
}
}

int main() {
    try {
        run("starting position and basic pawn moves", [] {
            Game g;
            require(countAllLegalMoves(g.getState()) == 20, "initially there must be 20 moves");
            auto p = g.getPossibleMovesFor({1,4});
            require(contains(p,{2,4}) && contains(p,{3,4}), "e2 pawn should go e3/e4");
            require(!contains(p,{4,4}), "e2 pawn cannot go e5");
        });

        run("illegal move cannot mutate state", [] {
            Game g;
            const GameState before = g.getState();
            require(!g.makeMove({1,4},{4,4}), "e2->e5 must be rejected");
            require(sameState(before, g.getState()), "illegal move mutated state");
            require(!g.undoMove(), "illegal move must not enter history");
        });

        run("turn, pawn advance, and undo", [] {
            Game g;
            const auto before = g.getState();
            require(g.makeMove({1,4},{3,4}), "e2e4 must work");
            require(g.getCurrentTurn() == Color::Black, "black should move next");
            require(g.getState().enPassantTarget == Position{2,4}, "en passant target e3");
            require(g.getBoard().squares[3][4].piece == PieceType::Pawn, "pawn at e4");
            require(!g.makeMove({0,6},{2,5}), "white cannot move twice");
            require(g.undoMove() && sameState(before, g.getState()), "undo e2e4 failed");
        });

        run("two pawn moves and counters", [] {
            Game g;
            require(g.makeMove({1,4},{3,4}), "white e4");
            require(g.makeMove({6,4},{4,4}), "black e5");
            require(g.getState().enPassantTarget == Position{5,4}, "e6 ep square");
            require(g.getState().fullmoveNumber == 2, "fullmove increment after black");
            require(!contains(g.getPossibleMovesFor({3,4}),{4,4}), "white cannot go to occupied e5");
        });

        run("pinned rook stays on the e-file", [] {
            auto s = emptyState();
            set(s,0,4,PieceType::King,Color::White);
            set(s,1,4,PieceType::Rook,Color::White);
            set(s,7,4,PieceType::Rook,Color::Black);
            set(s,7,0,PieceType::King,Color::Black);
            Game g(s);
            auto moves = g.getPossibleMovesFor({1,4});
            require(!contains(moves,{1,3}) && !contains(moves,{1,5}), "rook unpins king");
            require(contains(moves,{2,4}), "rook e3 should remain legal");
            require(!g.makeMove({1,4},{1,3}), "pinned rook move accepted");
        });

        run("king must escape check", [] {
            auto s = emptyState();
            set(s,0,4,PieceType::King,Color::White);
            set(s,7,4,PieceType::Rook,Color::Black);
            set(s,7,0,PieceType::King,Color::Black);
            Game g(s);
            require(g.getGameStatus() == GameStatus::Check, "white should be checked");
            auto moves = g.getPossibleMovesFor({0,4});
            require(!contains(moves,{1,4}), "king cannot go e2");
            require(contains(moves,{0,3}), "king can go d1");
        });

        run("en passant capture and undo", [] {
            auto s = emptyState(Color::Black);
            set(s,0,4,PieceType::King,Color::White);
            set(s,7,4,PieceType::King,Color::Black);
            set(s,4,4,PieceType::Pawn,Color::White); // e5 vandak
            set(s,6,3,PieceType::Pawn,Color::Black); // d7 vandak
            Game g(s);
            require(g.makeMove({6,3},{4,3}), "black d7d5");
            const GameState beforeCapture = g.getState();
            require(contains(g.getPossibleMovesFor({4,4}),{5,3}), "white ep e5d6");
            require(g.makeMove({4,4},{5,3}), "en passant must execute");
            require(g.getBoard().squares[4][3].piece == PieceType::None, "captured pawn still on d5");
            require(g.getBoard().squares[5][3].piece == PieceType::Pawn, "white pawn not on d6");
            require(g.undoMove() && sameState(beforeCapture,g.getState()), "EP undo failed");
        });

        run("pinned en passant must be illegal", [] {
            auto s = emptyState();
            set(s,0,4,PieceType::King,Color::White);
            set(s,7,0,PieceType::King,Color::Black);
            set(s,7,4,PieceType::Rook,Color::Black);
            set(s,4,4,PieceType::Pawn,Color::White); // e5-i zinvory pakum e navaki uxutyuny
            set(s,4,3,PieceType::Pawn,Color::Black); // d5 vandak
            s.enPassantTarget = {5,3}; // d6 vandak
            Game g(s);
            require(!contains(g.getPossibleMovesFor({4,4}),{5,3}), "EP exposes rook check");
            require(!g.makeMove({4,4},{5,3}), "illegal EP was accepted");
        });

        run("invalid en passant target without pawn", [] {
            auto s = emptyState();
            set(s,0,4,PieceType::King,Color::White);
            set(s,7,4,PieceType::King,Color::Black);
            set(s,4,4,PieceType::Pawn,Color::White);
            s.enPassantTarget = {5,3};
            Game g(s);
            require(!contains(g.getPossibleMovesFor({4,4}),{5,3}), "EP requires actual victim pawn");
        });

        run("underpromotion and promotion undo", [] {
            auto s = emptyState();
            set(s,0,4,PieceType::King,Color::White);
            set(s,7,4,PieceType::King,Color::Black);
            set(s,6,0,PieceType::Pawn,Color::White); // a7 vandak
            Game g(s);
            const auto moves = g.getLegalMoves({6,0});
            require(moves.size() == 4, "a7a8 should have four promotions");
            auto before = g.getState();
            require(g.makeMove({6,0},{7,0},PieceType::Knight), "knight promotion failed");
            require(g.getBoard().squares[7][0].piece == PieceType::Knight, "not a knight");
            require(g.undoMove() && sameState(before,g.getState()), "promotion undo failed");
            require(g.makeMove({6,0},{7,0}), "default queen promotion failed");
            require(g.getBoard().squares[7][0].piece == PieceType::Queen, "not a queen");
        });

        run("castling both sides and undo", [] {
            auto s = emptyState();
            set(s,0,4,PieceType::King,Color::White);
            set(s,0,0,PieceType::Rook,Color::White);
            set(s,0,7,PieceType::Rook,Color::White);
            set(s,7,4,PieceType::King,Color::Black);
            s.castlingRights = CastlingRight::WhiteKingside | CastlingRight::WhiteQueenside;
            Game g(s);
            const auto initial = g.getState();
            require(contains(g.getPossibleMovesFor({0,4}),{0,6}), "white O-O missing");
            require(contains(g.getPossibleMovesFor({0,4}),{0,2}), "white O-O-O missing");
            require(g.makeMove({0,4},{0,6}), "O-O failed");
            require(g.getBoard().squares[0][6].piece == PieceType::King, "king not at g1");
            require(g.getBoard().squares[0][5].piece == PieceType::Rook, "rook not at f1");
            require(g.getState().castlingRights == 0, "castle rights not cleared");
            require(g.undoMove() && sameState(initial,g.getState()), "castle undo failed");
            require(g.makeMove({0,4},{0,2}), "O-O-O failed");
            require(g.getBoard().squares[0][2].piece == PieceType::King, "king not at c1");
            require(g.getBoard().squares[0][3].piece == PieceType::Rook, "rook not at d1");
        });

        run("castling through attacked square is illegal", [] {
            auto s = emptyState();
            set(s,0,4,PieceType::King,Color::White);
            set(s,0,7,PieceType::Rook,Color::White);
            set(s,7,0,PieceType::King,Color::Black);
            set(s,7,5,PieceType::Rook,Color::Black); // Harvakum e f1 vandaky
            s.castlingRights = CastlingRight::WhiteKingside;
            Game g(s);
            require(!contains(g.getPossibleMovesFor({0,4}),{0,6}), "castle through f1 attack");
        });

        run("rook movement permanently removes castling right", [] {
            auto s = emptyState();
            set(s,0,4,PieceType::King,Color::White);
            set(s,0,7,PieceType::Rook,Color::White);
            set(s,7,4,PieceType::King,Color::Black);
            s.castlingRights = CastlingRight::WhiteKingside;
            Game g(s);
            require(g.makeMove({0,7},{1,7}), "rook h1h2");
            require(!(g.getState().castlingRights & CastlingRight::WhiteKingside), "right not cleared");
            require(g.makeMove({7,4},{6,4}), "black king e8e7");
            require(g.makeMove({1,7},{0,7}), "rook h2h1");
            require(g.makeMove({6,4},{7,4}), "black king e7e8");
            require(!contains(g.getPossibleMovesFor({0,4}),{0,6}), "castling right revived");
        });

        run("capturing corner rook removes its castling right", [] {
            auto s = emptyState(Color::Black);
            set(s,0,4,PieceType::King,Color::White);
            set(s,0,0,PieceType::Rook,Color::White);
            set(s,7,7,PieceType::King,Color::Black);
            set(s,7,0,PieceType::Rook,Color::Black);
            s.castlingRights = CastlingRight::WhiteQueenside;
            Game g(s);
            require(g.makeMove({7,0},{0,0}), "black rook a8xa1");
            require(!(g.getState().castlingRights & CastlingRight::WhiteQueenside),
                    "capture should clear white Q rights");
        });

        run("fool's mate detected", [] {
            Game g;
            require(g.makeMove({1,5},{2,5}), "f3");
            require(g.makeMove({6,4},{4,4}), "e5");
            require(g.makeMove({1,6},{3,6}), "g4");
            require(g.makeMove({7,3},{3,7}), "Qh4");
            require(g.getGameStatus() == GameStatus::Checkmate, "must be checkmate");
        });

        run("stalemate detected", [] {
            auto s = emptyState();
            set(s,0,0,PieceType::King,Color::White); // a1 vandak
            set(s,1,2,PieceType::King,Color::Black); // c2 vandak
            set(s,2,1,PieceType::Queen,Color::Black); // b3 vandak
            Game g(s);
            require(g.getGameStatus() == GameStatus::Stalemate, "must be stalemate");
        });

        run("initial perft depths 1-4", [] {
            Game g;
            require(perft(g.getState(),1) == 20, "perft(1) != 20");
            require(perft(g.getState(),2) == 400, "perft(2) != 400");
            require(perft(g.getState(),3) == 8902, "perft(3) != 8902");
            require(perft(g.getState(),4) == 197281, "perft(4) != 197281");
        });

        std::cout << "\nAll " << tests << " tests PASSED!\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAILED: " << error.what() << '\n';
        return 1;
    }
}
