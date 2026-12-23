#include "PositionKey.h"
#include "GameRules.h"

namespace {
char letter(Piece p) {
    char c = '.';
    switch (p.piece) {
    case PieceType::Pawn: c = 'p'; break;
    case PieceType::Knight: c = 'n'; break;
    case PieceType::Bishop: c = 'b'; break;
    case PieceType::Rook: c = 'r'; break;
    case PieceType::Queen: c = 'q'; break;
    case PieceType::King: c = 'k'; break;
    case PieceType::None: break;
    }
    if (p.color == Color::White && c != '.') c = char(c - 'a' + 'A');
    return c;
}
}

std::string PositionKey::make(const GameState& s) {
    std::string key;
    key.reserve(70);
    for (int row = 0; row < 8; ++row)
        for (int col = 0; col < 8; ++col)
            key += letter(s.board.squares[row][col]);
    key += s.turn == Color::White ? 'w' : 'b';
    key += char('A' + s.castlingRights);
    // En passant-y krknutyun stughelis karevor e miayn ete ka orinakan vercnum
    char ep = '-';
    if (isInsideBoard(s.enPassantTarget)) {
        const int sourceRow = s.enPassantTarget.row + (s.turn == Color::White ? -1 : 1);
        for (int dc : {-1, 1}) {
            Position from{sourceRow, s.enPassantTarget.col + dc};
            if (!isInsideBoard(from)) continue;
            for (const Move& m : GameRules::getLegalMoves(s, from)) {
                if (m.kind == MoveKind::EnPassant) {
                    ep = char('a' + s.enPassantTarget.col);
                    break;
                }
            }
            if (ep != '-') break;
        }
    }
    key += ep;
    return key;
}

bool PositionKey::insufficientMaterial(const BoardState& b) {
    int minor = 0;
    bool allBishops = true;
    int bishopColor = -1;
    bool sameColor = true;
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            const auto piece = b.squares[row][col].piece;
            if (piece == PieceType::None || piece == PieceType::King) continue;
            if (piece != PieceType::Bishop && piece != PieceType::Knight) return false;
            ++minor;
            if (piece != PieceType::Bishop) allBishops = false;
            else {
                int color = (row + col) % 2;
                if (bishopColor != -1 && bishopColor != color) sameColor = false;
                bishopColor = color;
            }
        }
    }
    return minor <= 1 || (allBishops && sameColor);
}
