#include "ChessHistory.h"
#include "ChessNotation.h"
#include "ChessEducation.h"
#include <iostream>
#include <cassert>
int main() {
    assert(ChessEducation::lessons().size()>=8);
    int id=0;
    for (const auto& entry:ChessHistory::games()) {
        Game game;std::string error;
        const bool ok=ChessNotation::fromPgn(entry.pgn,game,error);
        if(!ok){std::cerr<<entry.title<<": "<<error<<"\n";return 1;}
        const auto timeline=game.getTimeline();
        if(entry.featuredPly<0||entry.featuredPly >=static_cast<int>(game.getMoveHistory().size()))return 2;
        const auto expected=id==0?"Rxf4":id==1?"a3":"Bxh7+";
        const auto observed=ChessNotation::san(timeline[entry.featuredPly], game.getMoveHistory()[entry.featuredPly]);
        if(observed!=expected){std::cerr<<"Wrong featured move "<<observed<<" (expected "<<expected<<")\n"; return 3;}
        std::cout<<entry.title<<" "<<game.getMoveHistory().size()<<" plies; featured "<<entry.featuredPly<<" valid; SAN "<<observed<<"; FEN "<<ChessNotation::toFen(timeline[entry.featuredPly])<<"\n";
        ++id;
        assert(!game.getMoveHistory().empty());
    }
    std::cout<<"Library tests passed\n";
}
