#pragma once

enum class PieceType { None, Pawn, Knight, Bishop, Rook, Queen, King };
enum class Color { None, White, Black };

struct Piece {
    PieceType piece = PieceType::None;
    Color color = Color::None;
};

constexpr Color opposite(Color color) noexcept {
    if (color == Color::White)
        return Color::Black;

    if (color == Color::Black)
        return Color::White;

    return Color::None;
}
