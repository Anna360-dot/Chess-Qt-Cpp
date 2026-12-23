# Revision Notes

## English UI and three-step onboarding

- New introduction with oversized "IT IS YOUR TURN" headline, all three requested quotations, and NEXT.
- New legends screen with four illustrated biographies and external links to authentic chess portraits.
- Moved first/last name registration after the legends screen and before mode selection; added a back button.
- Refined page constants and mode identifiers to remove unexplained navigation numbers.
- Replaced Armenian and mixed-language tutor, history, library and sidebar text with English.
- Converted all 10 educational lessons and three historical game descriptions to English.
- Preserved existing chess rules, AI features, AI avatars, games, puzzles, and FEN/PGN tools.
- Enabled Qt `AUTORCC` for both Qt 5 and Qt 6 configurations.
- Added `chess_content` tests and removed obsolete Armenian documentation.

## Testing

Four native C++ test suites pass using C++17, Debug and warnings-as-errors. Qt GUI build requires a Qt-equipped desktop and is **not verified** in this container.
- Extracted custom square rendering into `ChessSquareButton.h/.cpp` for clearer Qt UI organization.
- Fixed depth-1 AI search to recognize checkmate at the search horizon; added mate-in-one regression assertions for all three puzzles.
