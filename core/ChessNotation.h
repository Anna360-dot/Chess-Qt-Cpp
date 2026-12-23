#pragma once
#include "Game.h"
#include <string>

namespace ChessNotation {
std::string square(Position p);                    // {1,4} dirqy dardznum e e2 vandak
Position parseSquare(const std::string& text);     // e2-n dardznum e {1,4}, sxali depqum veradardznum e {-1,-1}
std::string uci(const Move& move);                 // Qayly grum e UCI tesqov, orinak e7e8q
bool parseUci(const GameState& state, const std::string& text, Move& move);
std::string san(const GameState& state, const Move& move);
std::string toFen(const GameState& state);
bool fromFen(const std::string& fen, GameState& out, std::string& error);
std::string toPgn(const Game& game, const std::string& white = "White", const std::string& black = "Black");
bool fromPgn(const std::string& pgn, Game& game, std::string& error);
}
