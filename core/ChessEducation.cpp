#include "ChessEducation.h"
#include "AttackDetector.h"
#include "ChessAI.h"
#include "ChessNotation.h"
#include "GameRules.h"
#include "MoveExecutor.h"

const std::vector<ChessLesson>& ChessEducation::lessons() {
    static const std::vector<ChessLesson> items = {
        {"01 / The board", "Chess uses an 8x8 board with files a-h and ranks 1-8. White starts from the bottom. The aim is to checkmate your opponent's king, not to capture it.", "Select one of your pieces to see its legal destinations."},
        {"02 / Pawns", "A pawn moves one square forward, or two squares from its starting rank if clear. It captures one square diagonally forward. On the last rank it promotes to a queen, rook, bishop, or knight.", "Try e2-e4 as White."},
        {"03 / Knights", "A knight moves in an L-shape: two squares in one direction and one perpendicular. It is the only piece that jumps over other pieces.", "Select the knight on g1 and try Nf3."},
        {"04 / Bishops and rooks", "Bishops move diagonally; rooks move along files and ranks. They cannot pass through other pieces.", "Move a pawn to open a diagonal, then develop a bishop."},
        {"05 / Queens and kings", "A queen combines rook and bishop movement. A king moves one square in any direction, but never into check.", "Select your king and inspect which nearby squares are safe."},
        {"06 / Check, mate and stalemate", "Check means the king is under attack. You must escape check. Checkmate occurs when no legal escape exists. Stalemate is a draw: the player has no legal move but is not in check.", "Use Explain Position to check whether the king is under attack."},
        {"07 / Special moves", "Castling moves the king and a rook together, if legal. En passant is a special pawn capture available only immediately after an opposing pawn advances two squares. Promotion happens when a pawn reaches the last rank.", "Develop your pieces and prepare to castle."},
        {"08 / Opening principles", "Control the center, develop knights and bishops, and protect your king. Avoid moving the same piece repeatedly without a purpose.", "Try e4, Nf3 and Bc4, then compare your plan with Hint."},
        {"09 / Tactics", "A fork creates two threats at once. A pin limits a piece because moving it would expose a more valuable target. Always check for captures and forcing moves.", "Use Hint and compare the engine's suggestion with your own idea."},
        {"10 / Endgames", "In an endgame, the king becomes an active piece and passed pawns can promote. King safety remains important, but central activity grows in value.", "Try the one-move checkmate puzzles."}
    };
    return items;
}

std::string ChessEducation::pieceName(PieceType type) {
    switch(type) {
    case PieceType::Pawn: return "pawn";
    case PieceType::Knight: return "knight";
    case PieceType::Bishop: return "bishop";
    case PieceType::Rook: return "rook";
    case PieceType::Queen: return "queen";
    case PieceType::King: return "king";
    default: return "empty square";
    }
}

std::string ChessEducation::explainPiece(PieceType type) {
    switch(type) {
    case PieceType::Pawn: return "Pawns advance one square (or two from their starting rank), capture diagonally, and promote on the last rank.";
    case PieceType::Knight: return "Knights move two squares in one direction and one perpendicular, making an L. They jump over pieces.";
    case PieceType::Bishop: return "Bishops slide diagonally any distance, but cannot jump over pieces.";
    case PieceType::Rook: return "Rooks slide along ranks and files. A rook may participate in castling.";
    case PieceType::Queen: return "The queen combines rook and bishop movement in eight directions.";
    case PieceType::King: return "The king moves one square in any direction but cannot move into check. Castling is possible under special conditions.";
    default: return "Select a piece to learn how it moves.";
    }
}

std::string ChessEducation::explainMove(const GameState& before, const Move& move) {
    const Piece moving = before.board.squares[move.from.row][move.from.col];
    const Piece target = before.board.squares[move.to.row][move.to.col];
    std::string text = "Move played: " + ChessNotation::san(before, move) + " (" +
                       ChessNotation::square(move.from) + " -> " + ChessNotation::square(move.to) + ").\n";
    text += "You moved a " + pieceName(moving.piece) + ". ";
    if(move.kind == MoveKind::CastleKingside || move.kind == MoveKind::CastleQueenside)
        text += "Castling: the king moves two squares and the rook moves beside it. ";
    else if(move.kind == MoveKind::EnPassant)
        text += "En passant: a pawn moves diagonally to an empty square and captures the opposing pawn behind it. ";
    else if(move.promotion != PieceType::None)
        text += "Promotion: your pawn became a " + pieceName(move.promotion) + ". ";
    else if(target.piece != PieceType::None)
        text += "You captured the opponent's " + pieceName(target.piece) + ". ";
    else text += "No piece was captured. ";

    if(moving.piece == PieceType::Pawn && move.from.col == move.to.col)
        text += "Pawns do not capture directly ahead. ";
    if(moving.piece == PieceType::Knight)
        text += "Remember that knights can jump over other pieces. ";
    if(move.to.row >= 3 && move.to.row <= 4 && move.to.col >= 3 && move.to.col <= 4)
        text += "This move heads toward the four central squares (d4, e4, d5, e5). ";
    if((moving.piece == PieceType::Knight || moving.piece == PieceType::Bishop) &&
       (move.from.row == 0 || move.from.row == 7))
        text += "Moving a minor piece from the home rank is called development. ";

    GameState after = before;
    MoveExecutor::apply(after, move);
    if(AttackDetector::isKingInCheck(after.board, after.turn)) {
        if(!GameRules::hasAnyLegalMoves(after)) text += "Checkmate: the defending king has no legal escape. ";
        else text += "Check: the opposing king is now attacked. ";
    }
    if(AttackDetector::isSquareAttacked(after.board, move.to, after.turn))
        text += "Warning: the destination is attacked. Consider whether your piece is defended. ";

    const double pawns = ChessAI::evaluate(after) / 100.0;
    text += "\nStatic evaluation: " + std::to_string(pawns) + " pawns (positive favors White).";
    text += "\nTip: before your next move, look for your opponent's most forcing threat.";
    return text;
}

std::string ChessEducation::explainPosition(const GameState& state) {
    const int score = ChessAI::evaluate(state);
    const bool check = AttackDetector::isKingInCheck(state.board, state.turn);
    const auto moves = GameRules::getAllLegalMoves(state);
    std::string text = "CHESS TUTOR / POSITION GUIDE\n";
    text += state.turn == Color::White ? "White" : "Black";
    text += " to move. Legal moves available: " + std::to_string(moves.size()) + ".\n";
    text += check ? "Your king is in check; deal with the immediate threat.\n"
                  : "Your king is not currently in check.\n";
    if(score > 100) text += "The static evaluation currently favors White.\n";
    else if(score < -100) text += "The static evaluation currently favors Black.\n";
    else text += "The position appears relatively balanced.\n";
    text += "Ask yourself: Is my king safe? Is there a free capture? Which piece can I improve?";
    return text;
}
