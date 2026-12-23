#pragma once
#include "GamePieces.h"
#include "Position.h"

enum class MoveKind { Normal, CastleKingside, CastleQueenside, EnPassant };

// Zinvori poxakerpman depqum nshvum e qari tesaky, myus qaylerum None e
struct Move {
    Position from;
    Position to;
    PieceType promotion = PieceType::None;
    MoveKind kind = MoveKind::Normal;
};
