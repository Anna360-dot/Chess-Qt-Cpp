#include "ChessAI.h"
#include "MoveExecutor.h"
#include <algorithm>
#include <stdexcept>
#include "ChessNotation.h"
#include "Puzzles.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace {
char symbol(Piece p) {
    char c = '.';
    switch (p.piece) {
    case PieceType::Pawn: c='p'; break;
    case PieceType::Knight: c='n'; break;
    case PieceType::Bishop: c='b'; break;
    case PieceType::Rook: c='r'; break;
    case PieceType::Queen: c='q'; break;
    case PieceType::King: c='k'; break;
    case PieceType::None: break;
    }
    if (p.color == Color::White && c!='.') c = char(c-'a'+'A');
    return c;
}
void board(const GameState& s) {
    std::cout << "\n   a b c d e f g h\n";
    for (int row=7;row>=0;--row) {
        std::cout << row+1 << "  ";
        for (int col=0;col<8;++col) std::cout << symbol(s.board.squares[row][col]) << ' ';
        std::cout << ' ' << row+1 << '\n';
    }
    std::cout << "   a b c d e f g h\n";
    std::cout << (s.turn == Color::White ? "White" : "Black") << " to move | FEN: "
              << ChessNotation::toFen(s) << "\n";
}
std::string statusName(const Game& g) {
    switch (g.getGameStatus()) {
    case GameStatus::Playing: return "Playing";
    case GameStatus::Check: return "Check";
    case GameStatus::Checkmate: return "Checkmate";
    case GameStatus::Stalemate: return "Stalemate - draw";
    case GameStatus::DrawInsufficientMaterial: return "Draw - insufficient material";
    case GameStatus::Draw75Moves: return "Draw - 75-move rule";
    case GameStatus::DrawFivefold: return "Draw - fivefold repetition";
    case GameStatus::DrawClaimed: return "Draw claimed";
    }
    return "Unknown";
}
int depth = 2;
bool coach = false;
std::string mode = "ai";
Color human = Color::White;
Game game;
int puzzleId = 0;
bool isOver() { const auto s=game.getGameStatus(); return s!=GameStatus::Playing && s!=GameStatus::Check; }
bool automated() {
    return mode == "avai" || (mode == "ai" && game.getCurrentTurn() != human);
}
void computerMove() {
    if (isOver()) return;
    auto result = ChessAI::analyze(game.getState(), {depth, 65000, depth==1});
    if (!result.hasMove) return;
    std::cout << "Computer plays " << ChessNotation::san(game.getState(), result.move)
              << " (" << ChessNotation::uci(result.move) << ")\n";
    game.makeMove(result.move);
    board(game.getState());
    std::cout << statusName(game) << '\n';
}
void help() {
    std::cout << R"(
Commands:
  move e2e4        Play a legal move (promotion: a7a8q)
  mode ai|pvp|self|avai     AI, two people, self-study, or AI vs AI
  side white|black         Your color in vs-AI mode
  level 1|2|3|4            AI search depth
  auto 10                 Let AI play up to 10 moves (AI vs AI)
  hint                    Show AI's suggested move
  analyze                 Best move, score and principal variation
  coach on|off            Comment on human moves
  undo / redo             Go backward/forward
  replay [index]          Show numbered position (0 = initial)
  fen / loadfen <FEN>     Show or load an exact position
  pgn / loadpgn <FILE>    Show or open a PGN game
  savefen <FILE>          Save current position to file
  savepgn <FILE>          Save full game to file
  puzzle [1|2|3]         Try a mate-in-one puzzle
  claim                   Claim a 50-move / threefold draw when eligible
  board / new / help / quit
)";
}
}
int main() {
    std::cout << "CHESS: C++17 Engine + AI. Type 'help' for commands.\n";
    board(game.getState());
    std::string input;
    while (std::cout << "chess> " && std::getline(std::cin,input)) {
        std::istringstream stream(input);
        std::string cmd, arg;
        if (!(stream >> cmd)) continue;
        stream >> arg;
        if (cmd == "quit" || cmd == "exit") break;
        if (cmd == "help") help();
        else if (cmd == "board") board(game.getState());
        else if (cmd == "new") {game=Game();mode="ai";board(game.getState());}
        else if (cmd == "mode") {
            if(arg=="ai"||arg=="pvp"||arg=="self"||arg=="avai") {
                mode=arg;game=Game();std::cout<<"Mode: "<<mode<<'\n';board(game.getState());
                if (automated() && mode=="ai") computerMove();
            } else std::cout<<"Choose ai, pvp, self or avai.\n";
        }
        else if (cmd == "side") {
            if(arg=="white"||arg=="black") {
                human=arg=="white"?Color::White:Color::Black;
                game=Game();board(game.getState());if(automated()&&mode=="ai")computerMove();
            } else std::cout << "Choose white or black.\n";
        }
        else if (cmd == "level") {
            try {int n=std::stoi(arg);if(n<1||n>4)throw std::exception();depth=n;std::cout<<"AI depth: "<<depth<<'\n';}
            catch (...) {std::cout << "Level must be 1..4.\n";}
        }
        else if (cmd == "auto") {
            int amount=1;try{amount=std::max(0,std::min(30,std::stoi(arg)));}catch(...){ }
            if(mode!="avai")std::cout<<"Switch to 'mode avai' first.\n";
            else for(int i=0;i<amount&&!isOver();++i)computerMove();
        }
        else if (cmd == "move") {
            Move move;
            if (isOver()) {std::cout<<"Game is over.\n";continue;}
            if (mode=="avai" || (mode=="ai"&&automated())) {std::cout<<"It is the computer's turn.\n";continue;}
            if(!ChessNotation::parseUci(game.getState(),arg,move)) {std::cout<<"Illegal move. Example: e2e4\n";continue;}
            if(mode=="puzzle"&&ChessNotation::uci(move)!=Puzzles::all()[puzzleId].solutionUci) {
                std::cout << "Not the intended mate. Try again.\n";continue;
            }
            const GameState before = game.getState();
            const std::string notation=ChessNotation::san(before,move);
            game.makeMove(move);
            std::cout<<"Played: "<<notation<<"\n";
            if(coach&&mode!="puzzle")std::cout<<ChessCoach::explain(before,move,depth>=3?2:depth).message<<'\n';
            if(mode=="puzzle")std::cout<<"Puzzle solved! "<<Puzzles::all()[puzzleId].explanation<<'\n';
            board(game.getState());
            std::cout<<statusName(game)<<'\n';
            if(mode=="ai"&&!isOver()&&automated())computerMove();
        }
        else if (cmd == "hint" || cmd == "analyze") {
            if(isOver()) {std::cout << statusName(game)<<'\n';continue;}
            auto a=ChessAI::analyze(game.getState(),{depth,65000,false});
            if(a.hasMove) {
                std::cout<<"Suggested: "<<ChessNotation::san(game.getState(),a.move)
                         <<" ("<<ChessNotation::uci(a.move)<<")"
                         <<" | score (White): "<<std::fixed<<std::setprecision(2)<<a.scoreWhite/100.0
                         <<" | nodes: "<<a.nodes<<'\n';
                if(cmd=="analyze") {
                    GameState cursor=game.getState();
                    std::cout<<"Line: ";
                    for(const auto& m:a.line) {
                        std::cout<<ChessNotation::san(cursor,m)<<' ';
                        MoveExecutor::apply(cursor,m);
                    }
                    std::cout<<'\n';
                }
            }
        }
        else if (cmd == "coach") {coach=(arg=="on");std::cout<<"Coach: "<<(coach?"on":"off")<<'\n';}
        else if (cmd == "undo") {if(!game.undoMove())std::cout<<"Nothing to undo.\n";board(game.getState());}
        else if (cmd == "redo") {if(!game.redoMove())std::cout<<"Nothing to redo.\n";board(game.getState());}
        else if (cmd == "replay") {
            auto t=game.getTimeline();
            try{std::size_t n=arg.empty()?0:static_cast<std::size_t>(std::stoul(arg));
                if(n<t.size())board(t[n]);else std::cout<<"Position range: 0.."<<t.size()-1<<'\n';}
            catch(...) {std::cout<<"Enter an index.\n";}
        }
        else if (cmd == "fen") std::cout<<ChessNotation::toFen(game.getState())<<'\n';
        else if (cmd == "loadfen") {
            std::string rest;std::getline(stream,rest);if(!rest.empty()&&rest[0]==' ')rest.erase(0,1);
            std::string fen=arg+(rest.empty()?"":" "+rest),error;GameState s;
            if(ChessNotation::fromFen(fen,s,error)) {game=Game(s);mode="self";board(game.getState());}
            else std::cout<<"FEN error: "<<error<<'\n';
        }
        else if (cmd == "pgn") std::cout<<ChessNotation::toPgn(game)<<'\n';
        else if (cmd == "loadpgn") {
            std::ifstream file(arg);std::ostringstream text;text<<file.rdbuf();std::string error;
            if(!file)std::cout<<"Cannot open file.\n";
            else if(ChessNotation::fromPgn(text.str(),game,error)){mode="self";board(game.getState());}
            else std::cout<<"PGN error: "<<error<<'\n';
        }
        else if (cmd == "savefen" || cmd == "savepgn") {
            std::ofstream file(arg);
            if(!file)std::cout<<"Cannot write file.\n";
            else {file<<(cmd=="savefen"?ChessNotation::toFen(game.getState())+"\n":ChessNotation::toPgn(game));std::cout<<"Saved: "<<arg<<'\n';}
        }
        else if (cmd == "puzzle") {
            try {int n=arg.empty()?1:std::stoi(arg);if(n<1||n>int(Puzzles::all().size()))throw std::exception();
                puzzleId=n-1;GameState s;std::string error;
                if(!ChessNotation::fromFen(Puzzles::all()[puzzleId].fen,s,error))throw std::runtime_error(error);
                game=Game(s);mode="puzzle";std::cout<<Puzzles::all()[puzzleId].title<<'\n';board(game.getState());
            }catch(const std::exception&e){std::cout<<"Select puzzle 1.."<<Puzzles::all().size()<<' '<<e.what()<<'\n';}
        }
        else if (cmd == "claim") std::cout<<(game.claimDraw()?"Draw claimed.\n":"Cannot claim a draw.\n");
        else std::cout << "Unknown command; type help.\n";
    }
}
