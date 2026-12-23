# CHESS: Online + separate Legends pages — upgrade notes

## Changes

### Welcome / Legends
- Kept the requested **IT IS YOUR TURN** opening screen and all three quotations.
- Replaced the former four-small-cards biography layout with **four separate Next/Previous slides**.
- Each page shows one chess legend with large artwork on the **left**, story on the **right**.
- Portraits use `Qt::KeepAspectRatio` (no forced stretch or crops); illustrations are labeled accurately.
- The fourth Next continues to player name registration, then the main menu.

### Online chess
- Added `network/OnlineServer.*`: authoritative room registry, random room codes, move validation, clocks, draws, resignations, rematch and reconnect.
- Added `network/OnlineClient.*`: Qt TCP client with buffered, newline-delimited JSON messages.
- Added `server/main.cpp`: standalone `chess_server` run target.
- Added **PLAY ONLINE** to the main menu and an **Online Lobby** page with server host/port, Create Room / Join / Reconnect.
- Added **ONLINE MATCH** buttons next to the board; your online color and the opponent's name are shown.
- Existing `Game`, `GameRules`, `MoveExecutor`, `ChessNotation` stay the legal-move authority on the server.
- Exporting PGN is allowed; local undo/editing is unavailable during an online game.
- Added `tests/ChessNetworkTests.cpp` for Qt loopback smoke checks (runs only when Qt Network exists).

## Testing

- Offline: 4/4 existing C++ suites pass, with `-Wall -Wextra -Wpedantic -Werror`.
- New Qt GUI/server/network components **were not compiled or executed in the preparation environment** (Qt development SDK unavailable there). Please run `chess_network_tests` and `chess_qt` in Qt Creator; inspect Build Output if you see any compiler errors.
- For new features, see `docs/ONLINE_MULTIPLAYER.md`.

## Security scope

This is a demonstration, not an internet-production multiplayer service. It has **no TLS, authentication or anti-abuse layer**. Keep raw TCP off the public internet; use a trusted LAN or protected tunnel / VPN until a secure deployment is configured.
