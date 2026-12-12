#pragma once

#include "core/types.hpp"

namespace chesslab {

enum class MoveFlag : std::uint8_t {
    Normal = 0,
    Capture = 1U << 0U,
    DoublePawnPush = 1U << 1U,
    EnPassant = 1U << 2U,
    KingSideCastle = 1U << 3U,
    QueenSideCastle = 1U << 4U,
    Promotion = 1U << 5U,
};

constexpr MoveFlag operator|(MoveFlag lhs, MoveFlag rhs) noexcept {
    return static_cast<MoveFlag>(static_cast<std::uint8_t>(lhs) | static_cast<std::uint8_t>(rhs));
}

constexpr MoveFlag operator&(MoveFlag lhs, MoveFlag rhs) noexcept {
    return static_cast<MoveFlag>(static_cast<std::uint8_t>(lhs) & static_cast<std::uint8_t>(rhs));
}

constexpr MoveFlag& operator|=(MoveFlag& lhs, MoveFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

constexpr bool hasMoveFlag(MoveFlag flags, MoveFlag flag) noexcept {
    return (flags & flag) != MoveFlag::Normal;
}

struct Move {
    Square from{};
    Square to{};
    Piece movingPiece{Piece::None};
    Piece capturedPiece{Piece::None};
    Piece promotionPiece{Piece::None};
    MoveFlag flags{MoveFlag::Normal};

    constexpr bool isCapture() const noexcept {
        return hasMoveFlag(flags, MoveFlag::Capture);
    }

    constexpr bool isPromotion() const noexcept {
        return hasMoveFlag(flags, MoveFlag::Promotion);
    }

    constexpr bool operator==(const Move&) const noexcept = default;
};

} // namespace chesslab
