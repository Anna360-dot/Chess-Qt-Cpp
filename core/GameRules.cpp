#include "GameRules.h"
#include "AttackDetector.h"
#include "MoveExecutor.h"
#include "MoveGenerator.h"

namespace {
using namespace CastlingRight;

bool canCastle(const GameState& s, bool kingside) {
    const int row = s.turn == Color::White ? 0 : 7;
    const Color opponent = opposite(s.turn);
    const auto& b = s.board.squares;
    const std::uint8_t flag = s.turn == Color::White
        ? (kingside ? WhiteKingside : WhiteQueenside)
        : (kingside ? BlackKingside : BlackQueenside);
    if (!(s.castlingRights & flag)) return false;
    if (b[row][4].piece != PieceType::King || b[row][4].color != s.turn) return false;

    const int rookCol = kingside ? 7 : 0;
    if (b[row][rookCol].piece != PieceType::Rook ||
        b[row][rookCol].color != s.turn) return false;
    if (AttackDetector::isSquareAttacked(s.board, {row, 4}, opponent)) return false;

    if (kingside) {
        if (b[row][5].piece != PieceType::None ||
            b[row][6].piece != PieceType::None) return false;
        if (AttackDetector::isSquareAttacked(s.board, {row, 5}, opponent) ||
            AttackDetector::isSquareAttacked(s.board, {row, 6}, opponent)) return false;
    } else {
        if (b[row][1].piece != PieceType::None ||
            b[row][2].piece != PieceType::None ||
            b[row][3].piece != PieceType::None) return false;
        if (AttackDetector::isSquareAttacked(s.board, {row, 3}, opponent) ||
            AttackDetector::isSquareAttacked(s.board, {row, 2}, opponent)) return false;
    }
    return true;
}
}

std::vector<Move> GameRules::getLegalMoves(const GameState& s, Position from) {
    if (!isInsideBoard(from)) return {};
    const Piece& piece = s.board.squares[from.row][from.col];
    if (piece.piece == PieceType::None || piece.color != s.turn) return {};

    std::vector<Move> candidates = MoveGenerator::generatePseudoMoves(s, from);
    if (piece.piece == PieceType::King && from.col == 4 &&
        from.row == (s.turn == Color::White ? 0 : 7)) {
        if (canCastle(s, true))
            candidates.push_back({from, {from.row, 6}, PieceType::None, MoveKind::CastleKingside});
        if (canCastle(s, false))
            candidates.push_back({from, {from.row, 2}, PieceType::None, MoveKind::CastleQueenside});
    }

    std::vector<Move> legal;
    legal.reserve(candidates.size());
    for (const Move& move : candidates) {
        GameState simulated = s; // Dirqi poqr patjen e, taxtaki hamar heap-um hishoghutyun chi hatkacvum
        MoveExecutor::apply(simulated, move);
        if (!AttackDetector::isKingInCheck(simulated.board, s.turn)) {
            legal.push_back(move);
        }
    }
    return legal;
}

bool GameRules::hasAnyLegalMoves(const GameState& s) {
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            if (s.board.squares[row][col].color == s.turn &&
                !getLegalMoves(s, {row, col}).empty()) return true;
        }
    }
    return false;
}

std::vector<Move> GameRules::getAllLegalMoves(const GameState& s) {
    std::vector<Move> result;
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            if (s.board.squares[row][col].color != s.turn) continue;
            auto moves = getLegalMoves(s, {row, col});
            result.insert(result.end(), moves.begin(), moves.end());
        }
    }
    return result;
}
