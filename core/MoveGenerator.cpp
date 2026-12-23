#include "MoveGenerator.h"
#include "MovementDirections.h"
#include <array>

namespace {
void addMove(std::vector<Move>& out, Position from, Position to,
             PieceType movedType, MoveKind kind = MoveKind::Normal) {
    const bool promotionRank = to.row == 0 || to.row == 7;
    if (movedType == PieceType::Pawn && promotionRank) {
        for (PieceType promotion : {PieceType::Queen, PieceType::Rook,
                                    PieceType::Bishop, PieceType::Knight}) {
            out.push_back({from, to, promotion, kind});
        }
    } else {
        out.push_back({from, to, PieceType::None, kind});
    }
}

// Hakarakordi arqayin vercnel chi kareli, xaghy avartvum e matov
bool canLand(const Piece& destination, Color mover) {
    return destination.color != mover && destination.piece != PieceType::King;
}

template <std::size_t N>
void addSteps(const GameState& s, Position from, PieceType type,
              const std::array<Position, N>& steps, std::vector<Move>& out) {
    for (Position d : steps) {
        Position to{from.row + d.row, from.col + d.col};
        if (isInsideBoard(to) && canLand(s.board.squares[to.row][to.col], s.turn)) {
            addMove(out, from, to, type);
        }
    }
}

template <std::size_t N>
void addSliding(const GameState& s, Position from, PieceType type,
                const std::array<Position, N>& dirs, std::vector<Move>& out) {
    for (Position d : dirs) {
        Position to{from.row + d.row, from.col + d.col};
        while (isInsideBoard(to)) {
            const Piece& dest = s.board.squares[to.row][to.col];
            if (dest.color == s.turn) break;
            if (canLand(dest, s.turn)) addMove(out, from, to, type);
            if (dest.piece != PieceType::None) break;
            to.row += d.row;
            to.col += d.col;
        }
    }
}
} // namespace-i avart

std::vector<Move> MoveGenerator::generatePseudoMoves(const GameState& s,
                                                      Position from) {
    std::vector<Move> out;
    if (!isInsideBoard(from)) return out;
    const Piece& piece = s.board.squares[from.row][from.col];
    if (piece.piece == PieceType::None || piece.color != s.turn) return out;

    switch (piece.piece) {
    case PieceType::Pawn: {
        const int dir = s.turn == Color::White ? 1 : -1;
        const int startRow = s.turn == Color::White ? 1 : 6;
        Position one{from.row + dir, from.col};
        if (isInsideBoard(one) &&
            s.board.squares[one.row][one.col].piece == PieceType::None) {
            addMove(out, from, one, PieceType::Pawn);
            Position two{from.row + 2 * dir, from.col};
            if (from.row == startRow && isInsideBoard(two) &&
                s.board.squares[two.row][two.col].piece == PieceType::None) {
                addMove(out, from, two, PieceType::Pawn);
            }
        }
        for (int dc : {-1, 1}) {
            Position target{from.row + dir, from.col + dc};
            if (!isInsideBoard(target)) continue;
            const Piece& victim = s.board.squares[target.row][target.col];
            if (victim.color == opposite(s.turn) && victim.piece != PieceType::King) {
                addMove(out, from, target, PieceType::Pawn);
            } else if (target == s.enPassantTarget && victim.piece == PieceType::None) {
                // En passant-i jamanak petq e vercvi koxqin gtnvox hakarakordi irakan zinvory
                const Piece& adjacent = s.board.squares[from.row][target.col];
                if (adjacent.color == opposite(s.turn) &&
                    adjacent.piece == PieceType::Pawn) {
                    addMove(out, from, target, PieceType::Pawn, MoveKind::EnPassant);
                }
            }
        }
        break;
    }
    case PieceType::Knight:
        addSteps(s, from, piece.piece, MovementDirections::Knight, out); break;
    case PieceType::Bishop:
        addSliding(s, from, piece.piece, MovementDirections::Diagonal, out); break;
    case PieceType::Rook:
        addSliding(s, from, piece.piece, MovementDirections::Straight, out); break;
    case PieceType::Queen:
        addSliding(s, from, piece.piece, MovementDirections::Straight, out);
        addSliding(s, from, piece.piece, MovementDirections::Diagonal, out);
        break;
    case PieceType::King:
        addSteps(s, from, piece.piece, MovementDirections::King, out); break;
    case PieceType::None:
        break;
    }
    return out;
}
