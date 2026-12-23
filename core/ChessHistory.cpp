#include "ChessHistory.h"

const std::vector<HistoricGame>& ChessHistory::games() {
    // Patmakan partianeri qaylery stugvel en Historic Chess Games ev ChessBase aghbyurnerov
    // Nerarrvats en miayn partianeri irakan qaylery ev hamarrrot bacatrutyunnery
    static const std::string petrosian = R"PGN([Event "World Championship 1966"]
[Site "Moscow"]
[Date "1966.00.00"]
[Round "10"]
[White "Tigran Petrosian"]
[Black "Boris Spassky"]
[Result "1-0"]

1. Nf3 Nf6 2. g3 g6 3. c4 Bg7 4. Bg2 O-O 5. O-O Nc6
6. Nc3 d6 7. d4 a6 8. d5 Na5 9. Nd2 c5 10. Qc2 e5
11. b3 Ng4 12. e4 f5 13. exf5 gxf5 14. Nd1 b5 15. f3 e4
16. Bb2 exf3 17. Bxf3 Bxb2 18. Qxb2 Ne5 19. Be2 f4
20. gxf4 Bh3 21. Ne3 Bxf1 22. Rxf1 Ng6 23. Bg4 Nxf4
24. Rxf4 Rxf4 25. Be6+ Rf7 26. Ne4 Qh4 27. Nxd6 Qg5+
28. Kh1 Ra7 29. Bxf7+ Rxf7 30. Qh8+ 1-0
)PGN";
    static const std::string aronian = R"PGN([Event "Norway Chess 2017"]
[Site "Stavanger"]
[Date "2017.06.10"]
[Round "4"]
[White "Levon Aronian"]
[Black "Magnus Carlsen"]
[Result "1-0"]

1. d4 d5 2. c4 c6 3. Nf3 Nf6 4. Nc3 e6 5. e3 a6
6. b3 Bb4 7. Bd2 Nbd7 8. Bd3 O-O 9. O-O Qe7
10. Bc2 Rd8 11. a3 Bxa3 12. Rxa3 Qxa3 13. c5 b6
14. b4 Ne4 15. Nxe4 dxe4 16. Bxe4 Rb8 17. Bxh7+ Kxh7
18. Ng5+ Kg8 19. Qh5 Nf6 20. Qxf7+ Kh8 21. Qc7 Bd7
22. Nf7+ Kh7 23. Nxd8 Rc8 24. Qxb6 Nd5 25. Qa7 Rxd8
26. e4 Qd3 27. exd5 Qxd2 28. Qc7 Qg5 29. dxc6 Bc8
30. h3 Qd5 31. Rd1 e5 32. Rd3 exd4 33. Qe7 Bf5
34. Rg3 Bg6 35. Qh4+ 1-0
)PGN";
    static const std::vector<HistoricGame> entries = {
        {"Petrosian / Counterattack", "Tigran Petrosian — Boris Spassky", "1966 World Championship · Moscow", "1966", "Position after 23...Nxf4: look for the way Petrosian turns defense into counterplay with 24.Rxf4.", petrosian, "https://historicchessgames.com/games/world-championship-1966-petrosian-spassky-10/", 46},
        {"Aronian / 11.a3", "Levon Aronian — Magnus Carlsen", "Norway Chess · Stavanger", "2017", "Before White's 11th move: watch how Aronian challenges the bishop on b4 and invites complications.", aronian, "https://historicchessgames.com/games/norway-chess-2017-aronian-carlsen-17/", 20},
        {"Aronian / Bishop sacrifice", "Levon Aronian — Magnus Carlsen", "Norway Chess · Stavanger", "2017", "Before White's 17th move: discover how 17.Bxh7+ exposes the black king.", aronian, "https://historicchessgames.com/games/norway-chess-2017-aronian-carlsen-17/", 32}
    };
    return entries;
}
