# CHESS: Online Multiplayer

This is an educational, server-authoritative two-player TCP implementation in **C++17 and Qt Network**. The server owns the authoritative `Game`. The client never gets to declare its own position or result.

## What is implemented

- Create Room (private random eight-character invitation code), Join Room.
- White/Black assignments, displayed player names, synced legal moves, promotion, checkmate and draws handled by existing chess rules.
- Server-side clocks: no clock, 3, 5 or 10 minutes; ticking starts after the first move and pauses when either player disconnects.
- Offer, accept and decline draw; claim draw when eligible; resign; mutual rematch.
- Reconnect using a per-player secret token saved in local Qt `QSettings`. Tokens belong to the *local desktop profile*, not an online account.
- Online-specific Qt lobby and match controls, move history / PGN export, board flipping to the appropriate side.
- Max 200 simultaneous rooms per process; empty rooms expire after 2 hours. Single server process is authoritative.

## How to run on Windows / Qt Creator

1. Extract the whole ZIP into a **new** folder.
2. Qt Creator → **Open Project** → `CHESS/CMakeLists.txt`.
3. Select the configured **Qt 6.x MinGW** kit. It must have Qt **Widgets**, **Concurrent**, and **Network**.
4. **Build All** (or explicitly build `chess_server` and `chess_qt`). The Targets panel should include `chess_server`, `chess_qt` and `chess_network_tests`.
5. Start the server from a Windows terminal using the path of the compiled executable:

```powershell
# EXAMPLE: the exact path depends on your build directory and kit.
cd 'C:\Projects\CHESS\build\Desktop_Qt_6_9_1_shared_MinGW_w64_MINGW64_MSYS2-Debug'
.\chess_server.exe 127.0.0.1 45881
```

   Or select `chess_server` as the Run Configuration in Qt Creator and launch it. Keep the server running. You should see `CHESS multiplayer server listening on 127.0.0.1:45881`.
6. Run `chess_qt` (start a second app window for Player 2). Complete the Welcome → four biographies → Profile flow.
7. Player 1 opens **PLAY ONLINE**, keeps host `127.0.0.1` / port `45881`, clicks **CREATE ROOM**, and copies the **eight-character room code** from ONLINE MATCH.
8. Player 2 opens **PLAY ONLINE**, enters the same host, port and room code, then clicks **JOIN WITH CODE**.
9. Both boards are synced. Player 1 is White. Player 2 is Black. Only legal moves are accepted by the server.

## For two computers on the same Wi-Fi network

- Start `chess_server.exe 0.0.0.0 45881` on the host PC.
- Allow inbound TCP **45881** through the Windows firewall only on the trusted/private network.
- Both players use the host PC's **LAN IP** in the lobby (not `0.0.0.0` and not `127.0.0.1` on the second PC).
- Copy/paste the room code. Both clients need the same reachable server.

## For different cities

An **internet-reachable server / private VPN** is required. A room code alone cannot connect two PCs across the internet.

**Recommended for demos:** run the server within a private VPN such as Tailscale and connect both clients to its private IP. This avoids opening the raw game protocol to the public internet. Always follow the VPN's own access controls.

**Not yet production-safe for a public server:** the current protocol is raw, **unencrypted TCP** without an online account system, TLS termination, rate limiting, or hardened public-hosting controls. Do **not** expose it directly to the open internet in its present form. TLS (or a protected tunnel) and abuse protection are needed for a public launch.

## Commands and messages

Wire format: one compact UTF-8 JSON object followed by a newline (max 16 KiB per message).

Client → server:

```json
{"type":"create","name":"Player One","clock":300}
{"type":"join","name":"Player Two","room":"ABCDEFGH"}
{"type":"reconnect","room":"ABCDEFGH","token":"private-session-token"}
{"type":"move","from":"e2","to":"e4","promotion":""}
{"type":"offer_draw"}
{"type":"accept_draw"}
{"type":"decline_draw"}
{"type":"claim_draw"}
{"type":"resign"}
{"type":"rematch"}
```

The server responds with `joined`, `state`, or `error` messages; `state` includes FEN, PGN, player names, connection status, clocks, draw offer and outcome.

### Design notes

- Keep one source of truth: the server's `Game` instance.
- Do not trust moves, clock or outcome claims from the client.
- Qt `readyRead` can deliver partial or multiple frames; the code buffers and splits on newline.
- Disconnects pause the clock and leave the room available for reconnect.
- `Qt::KeepAspectRatio` is used for portrait artwork; no portrait is forced to a stretched box.
- Network integration tests run **only when Qt is found** in CMake. The chess-core tests remain runnable without Qt.

## Limitations

- One game per room, two human players; rematches keep the same colors.
- No public matchmaking, chat, dedicated persistence/database or encrypted account signup.
- Server process restarts remove all rooms. A reconnect token does not survive a server restart.
- Clock accuracy is one-second tick granularity, sufficient for a demonstration, not tournament-grade timekeeping.
- Game synchronization sends the PGN and FEN, which is simple but not efficient for very long games.

### One-click local server from the lobby

When `chess_server.exe` has been built in the same output folder as `chess_qt.exe`, the lobby's **START LOCAL SERVER · SAME PC TEST** button launches it bound to `127.0.0.1` for local testing. It is **not** an internet-hosting feature. If the server is already running, do not launch another instance on the same port. You may also run `chess_server` directly from Qt Creator to see its diagnostic output.
