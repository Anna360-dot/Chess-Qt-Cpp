#include "ChessNotation.h"
#include "AttackDetector.h"
#include "GameRules.h"
#include "MoveExecutor.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace {
char code(PieceType type) {
    switch (type) {
    case PieceType::Pawn: return 'p';
    case PieceType::Knight: return 'n';
    case PieceType::Bishop: return 'b';
    case PieceType::Rook: return 'r';
    case PieceType::Queen: return 'q';
    case PieceType::King: return 'k';
    case PieceType::None: return '.';
    }
    return '.';
}
PieceType fromCode(char c) {
    switch (char(std::tolower(static_cast<unsigned char>(c)))) {
    case 'p': return PieceType::Pawn;
    case 'n': return PieceType::Knight;
    case 'b': return PieceType::Bishop;
    case 'r': return PieceType::Rook;
    case 'q': return PieceType::Queen;
    case 'k': return PieceType::King;
    default: return PieceType::None;
    }
}
char pieceCode(Piece p) {
    char c = code(p.piece);
    if (p.color == Color::White && c != '.') c = char(std::toupper(static_cast<unsigned char>(c)));
    return c;
}
std::string simplifiedSan(std::string s) {
    // PGN-y kardalis yndunum enq verji shakh, mat ev ayl nshannery
    while (!s.empty() && (s.back() == '+' || s.back() == '#' || s.back() == '!' || s.back() == '?')) s.pop_back();
    if (s == "0-0") s = "O-O";
    if (s == "0-0-0") s = "O-O-O";
    return s;
}
std::string cleanPgnMoves(const std::string& pgn) {
    std::string out;
    int braces = 0, variations = 0;
    bool commentLine = false, tag = false, lineStart = true;
    for (char c : pgn) {
        if (c == '\n' || c == '\r') {commentLine = false; lineStart = true; if (!braces && !variations && !tag) out += ' '; tag = false; continue;}
        if (lineStart && std::isspace(static_cast<unsigned char>(c))) continue;
        if (lineStart && c == '[') {tag = true; lineStart = false; continue;}
        lineStart = false;
        if (tag) continue;
        if (c == '{') {++braces; continue;}
        if (c == '}' && braces) {--braces; continue;}
        if (braces) continue;
        if (c == ';') {commentLine = true; continue;}
        if (commentLine) continue;
        if (c == '(') {++variations; continue;}
        if (c == ')' && variations) {--variations; continue;}
        if (variations) continue;
        out += c;
    }
    return out;
}
}

std::string ChessNotation::square(Position p) {
    if (!isInsideBoard(p)) return "--";
    return std::string(1, char('a' + p.col)) + char('1' + p.row);
}
Position ChessNotation::parseSquare(const std::string& s) {
    if (s.size() != 2 || s[0] < 'a' || s[0] > 'h' || s[1] < '1' || s[1] > '8') return {-1, -1};
    return {s[1] - '1', s[0] - 'a'};
}
std::string ChessNotation::uci(const Move& m) {
    std::string result = square(m.from) + square(m.to);
    if (m.promotion != PieceType::None) result += code(m.promotion);
    return result;
}
bool ChessNotation::parseUci(const GameState& state, const std::string& text, Move& out) {
    if (text.size() != 4 && text.size() != 5) return false;
    Position from = parseSquare(text.substr(0, 2)), to = parseSquare(text.substr(2, 2));
    if (!isInsideBoard(from) || !isInsideBoard(to)) return false;
    PieceType promotion = PieceType::None;
    if (text.size() == 5) {
        promotion = fromCode(text[4]);
        if (promotion != PieceType::Queen && promotion != PieceType::Rook &&
            promotion != PieceType::Bishop && promotion != PieceType::Knight) return false;
    }
    for (const Move& m : GameRules::getLegalMoves(state, from)) {
        if (m.to == to && m.promotion == promotion) {out = m; return true;}
    }
    return false;
}
std::string ChessNotation::san(const GameState& state, const Move& m) {
    if (m.kind == MoveKind::CastleKingside) return "O-O" + [&]() {
        GameState next = state; MoveExecutor::apply(next, m);
        if (!AttackDetector::isKingInCheck(next.board, next.turn)) return std::string();
        return GameRules::hasAnyLegalMoves(next) ? std::string("+") : std::string("#");
    }();
    if (m.kind == MoveKind::CastleQueenside) return "O-O-O" + [&]() {
        GameState next = state; MoveExecutor::apply(next, m);
        if (!AttackDetector::isKingInCheck(next.board, next.turn)) return std::string();
        return GameRules::hasAnyLegalMoves(next) ? std::string("+") : std::string("#");
    }();
    Piece piece = state.board.squares[m.from.row][m.from.col];
    const bool capture = m.kind == MoveKind::EnPassant ||
        state.board.squares[m.to.row][m.to.col].piece != PieceType::None;
    std::string result;
    if (piece.piece != PieceType::Pawn) {
        result += char(std::toupper(static_cast<unsigned char>(code(piece.piece))));
        bool ambiguity = false, sameFile = false, sameRank = false;
        for (const Move& other : GameRules::getAllLegalMoves(state)) {
            if (other.from == m.from || other.to != m.to) continue;
            Piece rival = state.board.squares[other.from.row][other.from.col];
            if (rival.piece != piece.piece) continue;
            ambiguity = true;
            if (other.from.col == m.from.col) sameFile = true;
            if (other.from.row == m.from.row) sameRank = true;
        }
        if (ambiguity) {
            if (!sameFile) result += char('a' + m.from.col);
            else if (!sameRank) result += char('1' + m.from.row);
            else result += square(m.from);
        }
    } else if (capture) result += char('a' + m.from.col);
    if (capture) result += 'x';
    result += square(m.to);
    if (m.promotion != PieceType::None) {
        result += '=';
        result += char(std::toupper(static_cast<unsigned char>(code(m.promotion))));
    }
    GameState next = state;
    MoveExecutor::apply(next, m);
    if (AttackDetector::isKingInCheck(next.board, next.turn))
        result += GameRules::hasAnyLegalMoves(next) ? '+' : '#';
    return result;
}

std::string ChessNotation::toFen(const GameState& s) {
    std::string text;
    for (int row = 7; row >= 0; --row) {
        int empty = 0;
        for (int col = 0; col < 8; ++col) {
            Piece piece = s.board.squares[row][col];
            if (piece.piece == PieceType::None) ++empty;
            else {if (empty) {text += char('0' + empty); empty = 0;} text += pieceCode(piece);}
        }
        if (empty) text += char('0' + empty);
        if (row) text += '/';
    }
    text += s.turn == Color::White ? " w " : " b ";
    if (s.castlingRights == 0) text += '-';
    else {
        if (s.castlingRights & CastlingRight::WhiteKingside) text += 'K';
        if (s.castlingRights & CastlingRight::WhiteQueenside) text += 'Q';
        if (s.castlingRights & CastlingRight::BlackKingside) text += 'k';
        if (s.castlingRights & CastlingRight::BlackQueenside) text += 'q';
    }
    text += ' ';
    text += isInsideBoard(s.enPassantTarget) ? square(s.enPassantTarget) : "-";
    text += " " + std::to_string(s.halfmoveClock) + " " + std::to_string(s.fullmoveNumber);
    return text;
}

bool ChessNotation::fromFen(const std::string& fen, GameState& out, std::string& error) {
    std::istringstream stream(fen);
    std::string board, turn, castles, ep, extra;
    int half = -1, full = 0;
    if (!(stream >> board >> turn >> castles >> ep >> half >> full) || (stream >> extra)) {
        error = "FEN needs exactly six fields"; return false;
    }
    if (half < 0 || full < 1 || (turn != "w" && turn != "b")) {
        error = "Invalid FEN counters or side"; return false;
    }
    GameState s;
    s.turn = turn == "w" ? Color::White : Color::Black;
    s.halfmoveClock = half;
    s.fullmoveNumber = full;
    int row = 7, col = 0, whiteKing = 0, blackKing = 0, slashes = 0;
    for (char c : board) {
        if (c == '/') {
            if (col != 8 || row <= 0) {error = "Invalid FEN rank"; return false;}
            --row; col = 0; ++slashes; continue;
        }
        if (c >= '1' && c <= '8') { col += c - '0'; if (col > 8) {error = "Rank too long"; return false;} continue; }
        PieceType type = fromCode(c);
        if (type == PieceType::None || col >= 8) {error = "Unknown piece or rank too long"; return false;}
        Color color = std::isupper(static_cast<unsigned char>(c)) ? Color::White : Color::Black;
        if (type == PieceType::King) (color == Color::White ? whiteKing : blackKing)++;
        if (type == PieceType::Pawn && (row == 0 || row == 7)) {error = "Pawn on promotion rank"; return false;}
        s.board.squares[row][col++] = {type, color};
    }
    if (slashes != 7 || row != 0 || col != 8 || whiteKing != 1 || blackKing != 1) {
        error = "FEN needs eight ranks and one king per side"; return false;
    }
    if (castles != "-") {
        for (char c : castles) {
            std::uint8_t mask = c == 'K' ? 1 : c == 'Q' ? 2 : c == 'k' ? 4 : c == 'q' ? 8 : 0;
            if (!mask || (s.castlingRights & mask)) {error = "Invalid castling rights"; return false;}
            s.castlingRights |= mask;
        }
    }
    if (ep != "-") {
        s.enPassantTarget = parseSquare(ep);
        const int expected = s.turn == Color::White ? 5 : 2;
        if (!isInsideBoard(s.enPassantTarget) || s.enPassantTarget.row != expected ||
            s.board.squares[s.enPassantTarget.row][s.enPassantTarget.col].piece != PieceType::None) {
            error = "Invalid en passant target"; return false;
        }
        const int pawnRow = expected + (s.turn == Color::White ? -1 : 1);
        Piece pawn = s.board.squares[pawnRow][s.enPassantTarget.col];
        if (pawn.piece != PieceType::Pawn || pawn.color != opposite(s.turn)) {
            error = "En passant target has no opposing pawn"; return false;
        }
    }
    for (int rowHome : {0, 7}) {
        const bool white = rowHome == 0;
        const Color color = white ? Color::White : Color::Black;
        for (int colRook : {0, 7}) {
            const std::uint8_t mask = white ? (colRook == 7 ? 1 : 2) : (colRook == 7 ? 4 : 8);
            if (!(s.castlingRights & mask)) continue;
            Piece king = s.board.squares[rowHome][4], rook = s.board.squares[rowHome][colRook];
            if (king.piece != PieceType::King || king.color != color ||
                rook.piece != PieceType::Rook || rook.color != color) {
                error = "Castling rights inconsistent with pieces"; return false;
            }
        }
    }
    // Chyndunel ayn dirqy, vortex nor qayl arats koghmi arqan shakhi tak e
    try {
        if (AttackDetector::isKingInCheck(s.board, opposite(s.turn))) {
            error = "Side that just moved is in check"; return false;
        }
    } catch (const std::exception& e) {error = e.what(); return false;}
    out = s;
    error.clear();
    return true;
}

std::string ChessNotation::toPgn(const Game& game, const std::string& white, const std::string& black) {
    const auto moves = game.getMoveHistory();
    const auto positions = game.getTimeline();
    const bool nonstandard = ChessNotation::toFen(game.getInitialState()) !=
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    const GameStatus status = game.getGameStatus();
    std::string outcome = "*";
    if (status == GameStatus::Checkmate)
        outcome = game.getCurrentTurn() == Color::White ? "0-1" : "1-0";
    else if (status != GameStatus::Playing && status != GameStatus::Check)
        outcome = "1/2-1/2";
    std::ostringstream out;
    out << "[Event \"Chess Game\"]\n[White \"" << white << "\"]\n[Black \"" << black << "\"]\n[Result \"" << outcome << "\"]\n";
    if (nonstandard) out << "[SetUp \"1\"]\n[FEN \"" << toFen(game.getInitialState()) << "\"]\n";
    out << '\n';
    for (std::size_t i = 0; i < moves.size(); ++i) {
        const auto& s = positions[i];
        if (s.turn == Color::White) out << s.fullmoveNumber << ". ";
        else if (i == 0) out << s.fullmoveNumber << "... ";
        out << san(s, moves[i]) << ' ';
    }
    out << outcome << '\n';
    return out.str();
}

bool ChessNotation::fromPgn(const std::string& pgn, Game& game, std::string& error) {
    Game working;
    std::istringstream lines(pgn);
    std::string line, fen;
    while (std::getline(lines, line)) {
        const auto start = line.find("[FEN \"");
        if (start != std::string::npos) {
            auto begin = start + 6, end = line.find('"', begin);
            if (end == std::string::npos) {error = "Invalid FEN PGN header"; return false;}
            fen = line.substr(begin, end-begin);
        }
    }
    if (!fen.empty()) {
        GameState s;
        if (!fromFen(fen, s, error)) return false;
        working = Game(s);
    }
    const std::string cleaned = cleanPgnMoves(pgn);
    std::istringstream tokens(cleaned);
    std::string token;
    int count = 0;
    while (tokens >> token) {
        if (token == "*" || token == "1-0" || token == "0-1" || token == "1/2-1/2") break;
        if (!token.empty() && token[0] == '$') continue;
        // Heracnum enq qayleri hamarakan nshanumnery: "1.", "1...", "1.e4", "1...e5"
        if (std::isdigit(static_cast<unsigned char>(token[0]))) {
            auto pos = token.find_first_not_of("0123456789");
            if (pos != std::string::npos && token[pos] == '.') {
                auto next = token.find_first_not_of('.', pos);
                if (next == std::string::npos) continue;
                token = token.substr(next);
            }
        }
        if (token == "e.p." || token == "ep") continue;
        const auto moves = working.getAllLegalMoves();
        Move chosen;
        bool found = false;
        for (const Move& m : moves) {
            if (simplifiedSan(san(working.getState(), m)) == simplifiedSan(token) || uci(m) == token) {
                chosen = m; found = true; break;
            }
        }
        if (!found) {error = "Invalid PGN move " + token + " at ply " + std::to_string(count + 1); return false;}
        working.makeMove(chosen);
        ++count;
        if (count > 2000) {error = "PGN exceeds 2000 plies"; return false;}
    }
    game = std::move(working);
    error.clear();
    return true;
}
