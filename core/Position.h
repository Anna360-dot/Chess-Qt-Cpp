#pragma once

struct Position {
    int row = -1;
    int col = -1;
};

constexpr bool operator==(Position a, Position b) noexcept {
    return a.row == b.row && a.col == b.col;
}

constexpr bool operator!=(Position a, Position b) noexcept {
    return !(a == b);
}

constexpr bool isInsideBoard(Position p) noexcept {
    return p.row >= 0 && p.row < 8 && p.col >= 0 && p.col < 8;
}
