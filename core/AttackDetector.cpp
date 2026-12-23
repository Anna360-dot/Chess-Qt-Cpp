#include "AttackDetector.h"
#include "MovementDirections.h"
#include <array>
#include <stdexcept>

namespace {
template <std::size_t N>
bool isAttackedByStepPiece(const BoardState& b, Position target,
                           Color attacker, PieceType type,
                           const std::array<Position, N>& offsets) {
    for (Position step : offsets) {
        Position p{target.row + step.row, target.col + step.col};
        if (!isInsideBoard(p)) continue;
        const Piece& piece = b.squares[p.row][p.col];
        if (piece.color == attacker && piece.piece == type) return true;
    }
    return false;
}

template <std::size_t N>
bool isAttackedBySlider(const BoardState& b, Position target,
                        Color attacker, PieceType type,
                        const std::array<Position, N>& directions) {
    for (Position dir : directions) {
        Position p{target.row + dir.row, target.col + dir.col};
        while (isInsideBoard(p)) {
            const Piece& piece = b.squares[p.row][p.col];
            if (piece.piece != PieceType::None) {
                if (piece.color == attacker &&
                    (piece.piece == type || piece.piece == PieceType::Queen)) {
                    return true;
                }
                break; // Arajin handipac qary argelekum e ayd uxutyamb sharjvely
            }
            p.row += dir.row;
            p.col += dir.col;
        }
    }
    return false;
}
} // namespace-i avart

bool AttackDetector::isSquareAttacked(const BoardState& b,
                                       Position target, Color attacker) {
    if (!isInsideBoard(target) || attacker == Color::None) return false;

    const int pawnDir = attacker == Color::White ? 1 : -1;
    for (int dc : {-1, 1}) {
        Position source{target.row - pawnDir, target.col + dc};
        if (!isInsideBoard(source)) continue;
        const Piece& piece = b.squares[source.row][source.col];
        if (piece.color == attacker && piece.piece == PieceType::Pawn) return true;
    }
    return isAttackedByStepPiece(b, target, attacker, PieceType::Knight, MovementDirections::Knight) ||
           isAttackedByStepPiece(b, target, attacker, PieceType::King, MovementDirections::King) ||
           isAttackedBySlider(b, target, attacker, PieceType::Rook, MovementDirections::Straight) ||
           isAttackedBySlider(b, target, attacker, PieceType::Bishop, MovementDirections::Diagonal);
}

bool AttackDetector::isKingInCheck(const BoardState& b, Color kingColor) {
    if (kingColor == Color::None) throw std::invalid_argument("Invalid king color");
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            const Piece& piece = b.squares[row][col];
            if (piece.piece == PieceType::King && piece.color == kingColor) {
                return isSquareAttacked(b, {row, col}, opposite(kingColor));
            }
        }
    }
    throw std::logic_error("King not found in board state");
}
