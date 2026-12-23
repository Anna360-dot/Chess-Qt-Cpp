# GAME OVER screen — feature guide

## What changed

The CHESS game now switches away from the normal board and control sidebar when a match is finished. The result is a full-page, English-language ending experience that matches the existing navy / gold / mint design.

| Result | Heading | Effect |
| --- | --- | --- |
| Player wins | `GAME OVER / YOU WON!` | Falling gold, mint and ivory confetti |
| Player loses | `GAME OVER / A NEW CHANCE AWAITS` | Quiet background; encouraging note |
| Draw | `GAME OVER / A WELL-FOUGHT DRAW` | Quiet background; balanced-message |
| Local 2-player / self-study / AI vs AI | `GAME OVER / WHITE WINS!` (or Black) | Winner celebration |
| Puzzle solved | `GAME OVER / BRILLIANT MOVE!` | Confetti and next-puzzle option |

## Controls

- **PLAY AGAIN**: restart offline mode.
- **NEXT PUZZLE**: load the next mate-in-one puzzle.
- **REQUEST REMATCH**: send an online rematch request to the server. Both players must agree before either board resets.
- **REVIEW BOARD**: view the final board and use existing review features.
- **MAIN MENU**: leave the finished session and choose a new mode.

## Triggers

- Checkmate and automatic draw statuses from `Game::getGameStatus()`.
- Offline clock expiration and successful puzzle completion.
- Online `state` messages from `chess_server`, including resignation, clock expiration and draw-by-agreement.
- Game outcomes are interpreted from the local player's chosen color (or online seat); the result is **not** globally treated as a win for both clients.

## How to test in Qt Creator

1. Open `CHESS/CMakeLists.txt` and choose the installed **Qt 6.9.1 MinGW** kit.
2. Select the `chess_qt` run configuration and rebuild.
3. Go to **Chess Puzzles**, choose a highlighted winning move and verify the victory/confetti screen appears.
4. Select **REVIEW BOARD**; verify it stays on the board, even when the match is over.
5. Select **PLAY AGAIN** (or **NEXT PUZZLE**) and verify a fresh game appears.
6. For multiplayer, run `chess_server`, connect two clients, finish by resignation, and verify winner/loser screens are different on the two clients.
7. Select **REQUEST REMATCH** on both clients; verify both return to the fresh board automatically.
8. Try draw-by-agreement and an offline clock expiration.

**Validation caveat:** C++ core unit tests can be run without Qt. GUI compilation and these visual interaction tests require Qt installed on Windows and cannot be verified in the non-Qt build environment.
