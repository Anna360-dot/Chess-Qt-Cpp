#include "MoveExecutor.h"
#include <cstdlib>

namespace {
void revokeRookRight(GameState& s, Position p, Color rookColor) {
    using namespace CastlingRight;
    if (rookColor == Color::White && p.row == 0) {
        if (p.col == 0) s.castlingRights &= ~WhiteQueenside;
        if (p.col == 7) s.castlingRights &= ~WhiteKingside;
    } else if (rookColor == Color::Black && p.row == 7) {
        if (p.col == 0) s.castlingRights &= ~BlackQueenside;
        if (p.col == 7) s.castlingRights &= ~BlackKingside;
    }
}
}

void MoveExecutor::apply(GameState& s, const Move& m) {
    Piece moving = s.board.squares[m.from.row][m.from.col];
    const Piece captured = s.board.squares[m.to.row][m.to.col];
    const bool isPawn = moving.piece == PieceType::Pawn;
    const bool isCapture = captured.piece != PieceType::None || m.kind == MoveKind::EnPassant;

    if (moving.piece == PieceType::King) {
        s.castlingRights &= s.turn == Color::White ? ~std::uint8_t(3) : ~std::uint8_t(12);
    } else if (moving.piece == PieceType::Rook) {
        revokeRookRight(s, m.from, s.turn);
    }
    if (captured.piece == PieceType::Rook) {
        revokeRookRight(s, m.to, captured.color);
    }

    s.board.squares[m.from.row][m.from.col] = Piece{};

    if (m.kind == MoveKind::EnPassant) {
        s.board.squares[m.from.row][m.to.col] = Piece{};
    }
    if (m.kind == MoveKind::CastleKingside) {
        s.board.squares[m.from.row][5] = s.board.squares[m.from.row][7];
        s.board.squares[m.from.row][7] = Piece{};
    } else if (m.kind == MoveKind::CastleQueenside) {
        s.board.squares[m.from.row][3] = s.board.squares[m.from.row][0];
        s.board.squares[m.from.row][0] = Piece{};
    }

    if (m.promotion != PieceType::None) moving.piece = m.promotion;
    s.board.squares[m.to.row][m.to.col] = moving;

    s.enPassantTarget = {-1, -1};
    if (isPawn && std::abs(m.to.row - m.from.row) == 2) {
        s.enPassantTarget = {(m.from.row + m.to.row) / 2, m.from.col};
    }
    s.halfmoveClock = (isPawn || isCapture) ? 0 : s.halfmoveClock + 1;
    if (s.turn == Color::Black) ++s.fullmoveNumber;
    s.turn = opposite(s.turn);
}
