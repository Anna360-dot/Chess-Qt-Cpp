#include "ChessAI.h"
#include "AttackDetector.h"
#include "ChessNotation.h"
#include "GameRules.h"
#include "MoveExecutor.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>

namespace {
// Qareri himnakan arjeqnery centipawn-nerov.
int pieceValue(PieceType type) {
    switch (type) {
    case PieceType::Pawn:
        return 100;
    case PieceType::Knight:
        return 320;
    case PieceType::Bishop:
        return 330;
    case PieceType::Rook:
        return 500;
    case PieceType::Queen:
        return 900;
    case PieceType::King:
        return 0;
    case PieceType::None:
        return 0;
    }
    return 0;
}
struct Search {
    int nodes = 0;
    int limit = 60000;
};
constexpr int mateScore = 100000;

int movePriority(const GameState& s, const Move& m) {
    int priority = 0;
    Piece victim = s.board.squares[m.to.row][m.to.col];
    Piece attacker = s.board.squares[m.from.row][m.from.col];
    if (m.kind == MoveKind::EnPassant) priority += 100;
    if (victim.piece != PieceType::None)
        priority += 1000 + pieceValue(victim.piece) - pieceValue(attacker.piece) / 10;
    if (m.promotion != PieceType::None) priority += pieceValue(m.promotion);
    return priority;
}

void orderMoves(const GameState& s, std::vector<Move>& moves) {
    std::stable_sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b) {
        return movePriority(s, a) > movePriority(s, b);
    });
}

int search(const GameState& s, int depth, int alpha, int beta, int ply,
           Search& ctx, std::vector<Move>* pv = nullptr) {
    ++ctx.nodes;
    // Maty petq e stughel naev voronman verjin khorutyunum
    // Hakarak depqum poqr khorutyamb AI-n karogh e chgtnel mat mek qaylov
    if (depth <= 0 || ctx.nodes >= ctx.limit) {
        if (AttackDetector::isKingInCheck(s.board, s.turn) &&
            !GameRules::hasAnyLegalMoves(s))
            return s.turn == Color::White ? -mateScore + ply : mateScore - ply;
        return ChessAI::evaluate(s);
    }
    auto moves = GameRules::getAllLegalMoves(s);
    if (moves.empty()) {
        if (AttackDetector::isKingInCheck(s.board, s.turn))
            return s.turn == Color::White ? -mateScore + ply : mateScore - ply;
        return 0;
    }
    if (s.halfmoveClock >= 150) return 0;
    orderMoves(s, moves);
    int best = s.turn == Color::White ? -mateScore - 1 : mateScore + 1;
    std::vector<Move> bestLine;
    for (const Move& m : moves) {
        GameState next = s;
        MoveExecutor::apply(next, m);
        std::vector<Move> childLine;
        int value = search(next, depth-1, alpha, beta, ply+1, ctx,
                           pv ? &childLine : nullptr);
        if ((s.turn == Color::White && value > best) ||
            (s.turn == Color::Black && value < best)) {
            best = value;
            if (pv) {
                bestLine = std::move(childLine);
                bestLine.insert(bestLine.begin(), m);
            }
        }
        if (s.turn == Color::White) alpha = std::max(alpha, best);
        else beta = std::min(beta, best);
        if (beta <= alpha || ctx.nodes >= ctx.limit) break;
    }
    if (pv) *pv = std::move(bestLine);
    return best;
}
}

int ChessAI::evaluate(const GameState& s) {
    // Gnahatum enq amen qari arjeqy ev dirqayin havelyal miavornery.
    int score = 0;
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            const Piece p = s.board.squares[row][col];
            if (p.piece == PieceType::None) continue;
            int points = pieceValue(p.piece);
            const int central = 7 - (std::abs(2 * row-7) + std::abs(2 * col-7)) / 2;
            if (p.piece == PieceType::Knight || p.piece == PieceType::Bishop)
                points += central * 6;
            if (p.piece == PieceType::Pawn) {
                points += (p.color == Color::White ? row-1 : 6-row) * 7;
                points += central * 2;
            }
            if (p.piece == PieceType::Queen) points += central * 2;
            score += p.color == Color::White ? points : -points;
        }
    }
    return score;
}

AiResult ChessAI::analyze(const GameState& s, AiSettings settings) {
    AiResult answer;
    settings.depth = std::max(1, std::min(5, settings.depth));
    settings.maxNodes = std::max(1000, settings.maxNodes);
    auto moves = GameRules::getAllLegalMoves(s);
    if (moves.empty()) {
        answer.scoreWhite = AttackDetector::isKingInCheck(s.board, s.turn)
            ? (s.turn == Color::White ? -mateScore : mateScore) : 0;
        return answer;
    }
    orderMoves(s, moves);
    Search ctx;
    ctx.limit = settings.maxNodes;
    int best = s.turn == Color::White ? -mateScore-1 : mateScore+1;
    std::vector<std::pair<Move, int>> scored;
    for (const Move& m : moves) {
        GameState next = s;
        MoveExecutor::apply(next, m);
        std::vector<Move> line;
        const int value = search(next, settings.depth-1, -mateScore-1, mateScore+1,
                                 1, ctx, &line);
        scored.push_back({m, value});
        if (!answer.hasMove ||
            (s.turn == Color::White ? value > best : value < best)) {
            best = value;
            answer.hasMove = true;
            answer.move = m;
            answer.line = std::move(line);
            answer.line.insert(answer.line.begin(), m);
        }
        if (ctx.nodes >= ctx.limit) break;
    }
    if (settings.randomize && scored.size() > 1) {
        const int threshold = 140;
        std::vector<Move> nearBest;
        for (const auto& item : scored)
            if (std::abs(best-item.second) <= threshold) nearBest.push_back(item.first);
        if (!nearBest.empty()) {
            static thread_local std::mt19937 rng{std::random_device{}()};
            std::uniform_int_distribution<std::size_t> pick(0, nearBest.size()-1);
            answer.move = nearBest[pick(rng)];
            answer.line = {answer.move};
        }
    }
    answer.scoreWhite = best;
    answer.nodes = ctx.nodes;
    return answer;
}

int ChessAI::scoreMove(const GameState& s, const Move& move, AiSettings settings) {
    GameState next = s;
    MoveExecutor::apply(next, move);
    Search ctx;
    ctx.limit = std::max(1000, settings.maxNodes);
    return search(next, std::max(0, std::min(5, settings.depth)-1),
                  -mateScore-1, mateScore+1, 1, ctx);
}

CoachReport ChessCoach::explain(const GameState& before, const Move& played, int depth) {
    CoachReport report;
    const AiSettings settings{std::max(1, std::min(3, depth)), 35000, false};
    const AiResult ideal = ChessAI::analyze(before, settings);
    if (!ideal.hasMove) {report.message = "There is no legal move."; return report;}
    report.bestMove = ideal.move;
    const int chosenScore = ChessAI::scoreMove(before, played, settings);
    const int delta = before.turn == Color::White
        ? ideal.scoreWhite - chosenScore : chosenScore - ideal.scoreWhite;
    report.lossCentipawns = std::max(0, delta);
    const std::string playedSan = ChessNotation::san(before, played);
    const std::string bestSan = ChessNotation::san(before, ideal.move);
    if (report.lossCentipawns < 45) report.message = playedSan + ": Good move!";
    else if (report.lossCentipawns < 120) report.message = playedSan + ": A small inaccuracy.";
    else if (report.lossCentipawns < 280) report.message = playedSan + ": Consider a better move.";
    else report.message = playedSan + ": Serious mistake at this search depth.";
    if (ChessNotation::uci(ideal.move) != ChessNotation::uci(played))
        report.message += " Suggested: " + bestSan + ".";
    report.message += " Approx. loss: " + std::to_string(report.lossCentipawns) + " cp.";
    return report;
}
