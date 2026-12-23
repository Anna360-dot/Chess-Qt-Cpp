# Design and Testing Notes

## Navigation

The Qt main window uses one `QStackedWidget` with named page indices:

`IntroPage -> LegendsPage -> ProfilePage -> MenuPage -> GamePage`.

The history library is accessible from the menu and the game page. The page index constants in `main_qt.cpp` are intentionally kept together. The mode constants (`PlayVsAi`, `TwoPlayers`, `SelfStudy`, `AiVsAi`, `PuzzleMode`, `TutorMode`) correspond to the mode selector's order.

## Why the chess rules stay in `core/`

The UI paints the board and responds to events; the chess engine is the source of truth for legality, turns, castling, en passant, promotion, check and draw conditions. The same core code supports Qt, CLI and tests. AI search is computed on a copied state.

## The beginner tutor

Lessons are in `ChessEducation.cpp`. The assistant handles a few predictable English question categories (piece movement, check, special moves, position, hint). It is an **offline rules-based assistant**, not a hosted LLM; unsupported questions yield a helpful capabilities description rather than an invented answer.

## Chess legends onboarding

Onboarding includes four offline illustrative portraits, concise verified biographies, and a link to each person's *real* photograph. This avoids depending on the player's internet connection for the actual game UI. The local profile collects a first and last name for display and PGN tagging. It does not create accounts or transmit data to a server.

## Engine tests

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS='-Wall -Wextra -Wpedantic -Werror'
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Test groups:
- `chess_engine`: standard chess move rules and perft checks.
- `chess_features`: AI, notation, puzzles, undo/redo and draw-related features.
- `chess_library`: historical PGN parsing and featured positions.
- `chess_content`: English lessons, AI tutor explanations and historical entries.

## Build caveats

Qt Widgets and Qt Concurrent are discovered conditionally in CMake. If neither compatible Qt 5 nor Qt 6 development package is found, CMake still builds the CLI and tests, but omits `chess_qt`. Qt 5 and Qt 6 both enable automatic Qt resource processing (`AUTORCC`).

The Linux environment used for the C++ test build did **not** contain a Qt development SDK; consequently the graphical application must be compiled and smoke-tested using Qt Creator on the end user's computer. Suggested smoke test: Intro -> Legends -> Profile -> Play vs AI -> e2-e4 -> AI reply -> Undo -> Hint -> Main menu -> Learn Chess -> History -> Replay.

## Known limitations

- The built-in AI is limited to shallow search and has no deep opening book, quiescence search, or tablebases.
- Coach and evaluation are approximate, not authoritative assessments of chess quality.
- The tutor accepts basic English keywords but does not have general-language reasoning or web search.
- The clocks are simple countdown timers; no increment, latency correction or online multiplayer.
- No drag-and-drop movement or board animations yet; pieces are selected by two clicks.
- Three puzzles and three featured historical positions are bundled offline.
- Certain extended PGN constructs and exotic FEN positions are unsupported.
- The first/last name form is local and in-session; there is no network-based identity management.
