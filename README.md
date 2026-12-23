# CHESS — Play, Learn, Explore

A beginner-friendly, offline **C++17 chess application** with an optional **Qt Widgets GUI**, a built-in chess engine, a modest AI opponent, chess lessons, historical games, and a polished onboarding experience.

## First launch: three steps

1. **IT IS YOUR TURN** — opening screen with the three requested chess quotations and a **NEXT** button.
2. **Legends of the Board** — four **separate, full-width biography pages** for **Levon Aronian, Tigran Petrosian, Garry Kasparov and Magnus Carlsen**, each with a large, correctly proportioned portrait on the **left** and the story on the **right**. Use **Next** and **Previous**; the final Next goes to your profile. Artwork is illustrative, not an archival photograph.
3. **Create Your Profile** — enter first and last name, then proceed to the main menu. This is a local in-session profile, **not an online account**.

You can go back from both the legends page and profile page. All user-facing text, explanations, lessons, history and chess archive descriptions are now in English.

## Modes and features

| Mode or tool | What it does |
|---|---|
| Play vs AI | Human vs a simple local minimax + alpha-beta engine. Choose your color, opponent avatar, and level. |
| Two Players | Play locally with a friend on the same board. |
| Play Online | Connect two human players using a server, room code and server-validated moves; includes draw offers, resignation, rematch and reconnect. |
| Self Study | Freely explore and replay positions without an automated opponent. |
| AI vs AI | Watch two local engine instances play. |
| Puzzle Arena | Three built-in mate-in-one challenges. |
| Learn Chess | Ten structured English lessons, move explanations and a local rules-based tutor. |
| Chess History | Chess timeline, Armenian and world players, plus real game excerpts. |
| Hint / Analyze | Suggested legal move and approximate analysis. |
| Coach | Simplified move-quality feedback with approximate centipawn loss. |
| Evaluation | Fast static score shown in the game sidebar. |
| Replay / Undo / Redo | Review or reverse moves. |
| FEN / PGN | Import or export positions and games. |
| Chess clocks | Optional 3-, 5- or 10-minute games. |

**Important:** The built-in tutor is not a general-purpose chatbot. The chess AI is an educational search engine, not Stockfish. Some historical formats or positions may exceed the parsers' supported scope; see tests.

## Open with Qt Creator (Windows)

1. Extract this ZIP to a separate folder, for example `C:\Projects\CHESS`.
2. In **Qt Creator**, choose **Open Project** and select `CHESS/CMakeLists.txt`.
3. Configure a Qt 6 kit with **Widgets, Concurrent, Network, CMake, and a working compiler** (your installed Qt 6.9.1 MSYS2 MinGW kit should be a suitable starting point if configured correctly).
4. Select the run target **`chess_qt`**, not `chess_cli`.
5. Press **Ctrl+R**. The opening screen should say **IT IS YOUR TURN**.

If you still see the old welcome screen, confirm you opened the `CMakeLists.txt` from this extracted package, not the older `ChessLab` folder. In Qt Creator use **Build → Rebuild** if necessary.

### Run the C++ engine without Qt

```powershell
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Then run either `build/chess_cli.exe` or `build/Debug/chess_cli.exe`, depending on the generator. `build_windows.bat` builds and runs the command-line client.

## Source layout

```text
CHESS/
  CMakeLists.txt
  network/
    OnlineClient.h/.cpp  # Client socket, JSON message framing
    OnlineServer.h/.cpp  # Authoritative rooms, moves, reconnect and clocks
  server/
    main.cpp            # Dedicated multiplayer server executable
  app/
    main_qt.cpp       # Qt onboarding, menu, history page, tutor and game board
    main_cli.cpp      # Command-line version for debugging
    ChessSquareButton.h/.cpp  # Dedicated board-square painting component
    resources.qrc     # Offline artwork bundled into the executable
    assets/           # Four illustrated chess legends + two fictional AI avatars
  core/
    Game.*            # Valid moves, state changes, undo/redo, draw handling
    MoveGenerator.*   # Pseudo-legal move generation
    GameRules.*       # Legal move filtering
    MoveExecutor.*    # Applies a move to the game state
    AttackDetector.*  # Attack and check detection
    ChessAI.*         # Minimax, alpha-beta, static evaluation, coach
    ChessEducation.*  # English lessons and tutor explanations
    ChessHistory.*    # Historical PGNs and featured learning positions
    ChessNotation.*   # SAN, UCI, FEN and PGN
    PositionKey.*     # Repetition and insufficient-material checks
    Puzzles.*         # Tactical puzzles
  tests/
    ChessNetworkTests.cpp     # Qt-dependent loopback integration test
    ChessEngineTests.cpp
    ChessFeatureTests.cpp
    ChessLibraryTests.cpp
    ChessContentTests.cpp
  examples/
  docs/
    DESIGN_AND_TESTING.md
    SOURCES_AND_ARTWORK.md
```

## Test status and limitations

The **four C++ test suites pass** on Linux using CMake, C++17, Debug, and `-Wall -Wextra -Wpedantic -Werror`. The chess-engine tests include perft coverage, and the new content test confirms all ten chess lessons and three featured historical game entries are English and valid.

**Qt GUI runtime and compilation have not been tested in this environment, because the Qt development libraries are not installed here.** Use the Qt Creator steps above to verify the GUI on your machine. This is source code, not a prebuilt Windows installer.

Images of the four historical grandmasters are **newly created artistic illustrations**, not documentary photographs. Links for viewing real photographs and sources are included in the legends cards; see `docs/SOURCES_AND_ARTWORK.md`.

## Online multiplayer (NEW)

A running `chess_server` is required, even for creating a room. **Room codes do not replace a server.**

Build both `chess_server` and `chess_qt` in Qt Creator, run the server, then open two GUI instances. Select **PLAY ONLINE** → **CREATE ROOM** in the first; in the second choose **JOIN WITH CODE** using the displayed eight-character code. The default address is `127.0.0.1:45881`, suitable for both instances on the same PC.

**For different cities:** both clients need a reachable host (a private VPN or properly secured hosted server). The prototype uses **unencrypted TCP**, so avoid exposing it on a public IP without TLS or a protected tunnel. Reconnection stores a room token locally; there are no user accounts or server-side persistent storage.

See **[`docs/ONLINE_MULTIPLAYER.md`](docs/ONLINE_MULTIPLAYER.md)** for exact steps, features, protocol and security limitations.

**Windows convenience:** after **Build All** in Qt Creator, you can double-click `start_local_server.bat` in the CHESS folder to look for the built `chess_server.exe` and launch the localhost-only server. Leave that terminal window open while playing.

In the Online Lobby you can also choose **START LOCAL SERVER · SAME PC TEST** after building both executables. This launches a localhost-only server as a separate process and is intended for testing two GUI windows on one PC.

## End-of-game screen (new)

When a real match ends, the game screen is replaced by a dedicated **GAME OVER** page.

- **Victory:** an English congratulatory message and gold/mint confetti falling at the left and right edges.
- **Defeat:** an encouraging message, without confetti.
- **Draw:** a sportsmanlike message, without confetti.
- **Local two-player, self-study, or AI-vs-AI:** names the winning side rather than falsely treating the registered player as the winner.
- **Chess Puzzles:** solving a puzzle triggers an animated success screen and a **NEXT PUZZLE** button.
- **Online Multiplayer:** winning by checkmate, resignation, or time; and draws by agreement or claim are displayed from the *local player's* perspective. **REQUEST REMATCH** asks the server for another game. Both players must agree.

The end screen includes **PLAY AGAIN / REQUEST REMATCH**, **REVIEW BOARD**, and **MAIN MENU**. Review Board returns to the frozen, final board without reopening the result screen. A rematch automatically returns both online players to the board when the server confirms the fresh game.

New files: `app/GameOverBackdrop.h` and `app/GameOverBackdrop.cpp`. This widget draws the animation directly with Qt Painter, so no additional image assets or dependencies are required.

**Important:** the chess engine tests run without Qt; the graphical target must be built with your Qt Creator kit (Qt Widgets, Concurrent, Network). To test the new screen, try the mate-in-one Chess Puzzles, and an online resignation with two clients. No build artifacts or DLL files are contained in the source ZIP.
