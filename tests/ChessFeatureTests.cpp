#include "ChessAI.h"
#include "ChessNotation.h"
#include "PositionKey.h"
#include "Puzzles.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>

namespace {
void move(Game& g, const std::string& text) {
    Move m;
    assert(ChessNotation::parseUci(g.getState(),text,m));
    assert(g.makeMove(m));
}
}
int main() {
    const std::string initial="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    Game game;
    assert(ChessNotation::toFen(game.getState())==initial);
    GameState round;
    std::string err;
    assert(ChessNotation::fromFen(initial,round,err));
    assert(ChessNotation::toFen(round)==initial);
    assert(!ChessNotation::fromFen("bad FEN",round,err));
    assert(!ChessNotation::fromFen("8/8/8/8/8/8/8/8 w - - 0 1",round,err));
    move(game,"e2e4");
    move(game,"e7e5");
    move(game,"g1f3");
    move(game,"b8c6");
    assert(game.getMoveHistory().size()==4);
    const auto fen4=ChessNotation::toFen(game.getState());
    assert(game.undoMove());
    assert(game.undoMove());
    assert(game.getMoveHistory().size()==2);
    assert(game.redoMove());
    assert(game.redoMove());
    assert(ChessNotation::toFen(game.getState())==fen4);
    assert(game.undoMove());
    move(game,"g8f6");
    assert(!game.canRedo());

    const std::string pgn=ChessNotation::toPgn(game);
    Game parsed;
    assert(ChessNotation::fromPgn(pgn,parsed,err));
    assert(ChessNotation::toFen(parsed.getState())==ChessNotation::toFen(game.getState()));
    assert(parsed.getMoveHistory().size()==game.getMoveHistory().size());

    // En passant-i nshanaket vandaky datark e, isk vercnumy heracnum e koxqi zinvory.
    assert(ChessNotation::fromFen("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1",round,err));
    Game ep(round);
    Move special;
    assert(ChessNotation::parseUci(ep.getState(),"e5d6",special));
    assert(special.kind==MoveKind::EnPassant);
    assert(ep.makeMove(special));
    assert(ep.getBoard().squares[4][3].piece==PieceType::None);
    assert(ep.getBoard().squares[5][3].piece==PieceType::Pawn);

    // Voch-vokii pahandjman ev avtomat haytararman qayleri hashvichneri stugum.
    assert(ChessNotation::fromFen("4k3/8/8/8/8/8/8/R3K3 w Q - 100 51",round,err));
    Game draw(round);
    assert(draw.canClaimDraw());
    assert(draw.claimDraw());
    assert(draw.getGameStatus()==GameStatus::DrawClaimed);
    assert(ChessNotation::fromFen("4k3/8/8/8/8/8/8/R3K3 w Q - 150 51",round,err));
    assert(Game(round).getGameStatus()==GameStatus::Draw75Moves);
    assert(ChessNotation::fromFen("4k3/8/8/8/8/8/8/4K3 w - - 0 1",round,err));
    assert(Game(round).getGameStatus()==GameStatus::DrawInsufficientMaterial);

    Game repeat;
    for (int n=0;n<2;++n) {
        move(repeat,"g1f3");move(repeat,"g8f6");move(repeat,"f3g1");move(repeat,"f6g8");
    }
    assert(repeat.canClaimDraw());
    for (int n=0;n<2;++n) {
        move(repeat,"g1f3");move(repeat,"g8f6");move(repeat,"f3g1");move(repeat,"f6g8");
    }
    assert(repeat.getGameStatus()==GameStatus::DrawFivefold);

    for(const auto& puzzle:Puzzles::all()) {
        assert(ChessNotation::fromFen(puzzle.fen,round,err));
        Game puzzleGame(round);
        Move solution;
        assert(ChessNotation::parseUci(puzzleGame.getState(),puzzle.solutionUci,solution));
        assert(puzzleGame.makeMove(solution));
        assert(puzzleGame.getGameStatus()==GameStatus::Checkmate);
        const auto saved=ChessNotation::toPgn(puzzleGame);
        Game reloaded;
        assert(ChessNotation::fromPgn(saved,reloaded,err));
        assert(ChessNotation::toFen(reloaded.getState())==ChessNotation::toFen(puzzleGame.getState()));
    }

    // Angam amenahesht AI-n petq e gtni partadir mat mek qaylov.
    for (const auto& puzzle : Puzzles::all()) {
        assert(ChessNotation::fromFen(puzzle.fen,round,err));
        Game mate(round);
        const auto best=ChessAI::analyze(mate.getState(),{1,20000,false});
        assert(best.hasMove);
        assert(mate.makeMove(best.move));
        assert(mate.getGameStatus()==GameStatus::Checkmate);
    }

    AiResult ai=ChessAI::analyze(Game().getState(),{2,15000,false});
    assert(ai.hasMove);
    assert(ai.nodes>0);
    Move legal;
    assert(ChessNotation::parseUci(Game().getState(),ChessNotation::uci(ai.move),legal));
    assert(ChessAI::evaluate(Game().getState())==0);
    Game base;
    Move humanMove;
    assert(ChessNotation::parseUci(base.getState(),"e2e4",humanMove));
    CoachReport coach=ChessCoach::explain(base.getState(),humanMove,2);
    assert(!coach.message.empty());
    std::cout<<"Chess feature tests PASSED (FEN/PGN, puzzles, AI, coach, undo/redo, draw rules)\n";
}
