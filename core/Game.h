#pragma once
#include "GameRules.h"
#include "GameState.h"
#include <string>
#include <vector>

enum class GameStatus {
    Playing, Check, Checkmate, Stalemate,
    DrawInsufficientMaterial, Draw75Moves, DrawFivefold, DrawClaimed
};

class Game {
public:
    Game();
    Game(const BoardState& initialBoard, Color turn);
    explicit Game(const GameState& initialState);

    const BoardState& getBoard() const noexcept;
    Color getCurrentTurn() const noexcept;
    const GameState& getState() const noexcept;
    const GameState& getInitialState() const noexcept;
    const std::vector<Move>& getMoveHistory() const noexcept;
    std::vector<GameState> getTimeline() const;

    std::vector<Position> getPossibleMovesFor(Position from) const;
    std::vector<Move> getLegalMoves(Position from) const;
    std::vector<Move> getAllLegalMoves() const;
    bool makeMove(Position from, Position to, PieceType promotionType = PieceType::Queen);
    bool makeMove(const Move& move);
    bool undoMove();
    bool redoMove();
    bool canRedo() const noexcept;
    GameStatus getGameStatus() const;
    bool canClaimDraw() const;
    bool claimDraw();

    bool isSquareAttacked(const BoardState& board, Position p, Color attacker) const;
    bool isKingInCheck(const BoardState& board, Color kingColor) const;

private:
    GameState state_;
    GameState startingState_;
    std::vector<GameState> history_;
    std::vector<Move> moves_;
    std::vector<Move> redo_;
    bool drawClaimed_ = false;
};
