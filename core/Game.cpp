#include "Game.h"
#include "AttackDetector.h"
#include "MoveExecutor.h"
#include "PositionKey.h"
#include <algorithm>
#include <stdexcept>

namespace {
bool validPromotion(PieceType p) {
    return p == PieceType::Queen || p == PieceType::Rook ||
           p == PieceType::Bishop || p == PieceType::Knight;
}
}

Game::Game() {
    state_.board.initBoard();
    state_.turn = Color::White;
    state_.castlingRights = CastlingRight::All;
    startingState_ = state_;
}

Game::Game(const BoardState& initialBoard, Color turn) {
    if (turn == Color::None) throw std::invalid_argument("Invalid side to move");
    state_.board = initialBoard;
    state_.turn = turn;
    state_.castlingRights = 0;
    startingState_ = state_;
}

Game::Game(const GameState& initialState) : state_(initialState), startingState_(initialState) {
    if (state_.turn == Color::None) throw std::invalid_argument("Invalid side to move");
}

const BoardState& Game::getBoard() const noexcept { return state_.board; }
Color Game::getCurrentTurn() const noexcept { return state_.turn; }
const GameState& Game::getState() const noexcept { return state_; }
const GameState& Game::getInitialState() const noexcept { return startingState_; }
const std::vector<Move>& Game::getMoveHistory() const noexcept { return moves_; }

std::vector<GameState> Game::getTimeline() const {
    auto timeline = history_;
    timeline.push_back(state_);
    return timeline;
}

std::vector<Move> Game::getLegalMoves(Position from) const {
    return GameRules::getLegalMoves(state_, from);
}

std::vector<Move> Game::getAllLegalMoves() const {
    return GameRules::getAllLegalMoves(state_);
}

std::vector<Position> Game::getPossibleMovesFor(Position from) const {
    const auto moves = getLegalMoves(from);
    std::vector<Position> destinations;
    destinations.reserve(moves.size());
    for (const Move& move : moves) {
        if (std::find(destinations.begin(), destinations.end(), move.to) == destinations.end())
            destinations.push_back(move.to);
    }
    return destinations;
}

bool Game::makeMove(Position from, Position to, PieceType promotionType) {
    if (promotionType != PieceType::None && !validPromotion(promotionType)) return false;
    for (const Move& m : getLegalMoves(from)) {
        if (m.to == to && (m.promotion == PieceType::None || m.promotion == promotionType))
            return makeMove(m);
    }
    return false;
}

bool Game::makeMove(const Move& move) {
    const auto legal = getLegalMoves(move.from);
    const auto found = std::find_if(legal.begin(), legal.end(), [&](const Move& m) {
        return m.to == move.to && m.promotion == move.promotion && m.kind == move.kind;
    });
    if (found == legal.end()) return false;
    history_.push_back(state_);
    moves_.push_back(*found);
    MoveExecutor::apply(state_, *found);
    redo_.clear();
    drawClaimed_ = false;
    return true;
}

bool Game::undoMove() {
    if (history_.empty()) return false;
    redo_.push_back(moves_.back());
    moves_.pop_back();
    state_ = history_.back();
    history_.pop_back();
    drawClaimed_ = false;
    return true;
}

bool Game::redoMove() {
    if (redo_.empty()) return false;
    const Move m = redo_.back();
    redo_.pop_back();
    // makeMove()-y chenq kanchum, vorovhetev ayn maqrum e mnacac redo qaylery
    const auto legal = getLegalMoves(m.from);
    if (std::find_if(legal.begin(), legal.end(), [&](const Move& x) {
            return x.to == m.to && x.promotion == m.promotion && x.kind == m.kind;
        }) == legal.end()) return false;
    history_.push_back(state_);
    moves_.push_back(m);
    MoveExecutor::apply(state_, m);
    return true;
}

bool Game::canRedo() const noexcept { return !redo_.empty(); }

bool Game::isSquareAttacked(const BoardState& b, Position p, Color color) const {
    return AttackDetector::isSquareAttacked(b, p, color);
}
bool Game::isKingInCheck(const BoardState& b, Color color) const {
    return AttackDetector::isKingInCheck(b, color);
}

bool Game::canClaimDraw() const {
    if (state_.halfmoveClock >= 100) return true;
    const std::string current = PositionKey::make(state_);
    int count = 1;
    for (const auto& earlier : history_) if (PositionKey::make(earlier) == current) ++count;
    return count >= 3;
}

bool Game::claimDraw() {
    if (!canClaimDraw()) return false;
    drawClaimed_ = true;
    return true;
}

GameStatus Game::getGameStatus() const {
    if (drawClaimed_) return GameStatus::DrawClaimed;
    const bool checked = AttackDetector::isKingInCheck(state_.board, state_.turn);
    if (!GameRules::hasAnyLegalMoves(state_))
        return checked ? GameStatus::Checkmate : GameStatus::Stalemate;
    if (PositionKey::insufficientMaterial(state_.board))
        return GameStatus::DrawInsufficientMaterial;
    if (state_.halfmoveClock >= 150) return GameStatus::Draw75Moves;
    const std::string current = PositionKey::make(state_);
    int count = 1;
    for (const auto& earlier : history_) if (PositionKey::make(earlier) == current) ++count;
    if (count >= 5) return GameStatus::DrawFivefold;
    return checked ? GameStatus::Check : GameStatus::Playing;
}
