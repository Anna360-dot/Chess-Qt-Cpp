#include "BoardState.h"

void BoardState::initBoard() {
    for (auto& rank : squares) {
        rank.fill(Piece{});
    }

    constexpr std::array<PieceType, 8> backRank = {
        PieceType::Rook, PieceType::Knight, PieceType::Bishop,
        PieceType::Queen, PieceType::King, PieceType::Bishop,
        PieceType::Knight, PieceType::Rook
    };

    for (int col = 0; col < 8; ++col) {
        squares[0][col] = {backRank[col], Color::White};
        squares[1][col] = {PieceType::Pawn, Color::White};
        squares[6][col] = {PieceType::Pawn, Color::Black};
        squares[7][col] = {backRank[col], Color::Black};
    }
}
