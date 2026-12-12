#pragma once

#include "core/types.hpp"

#include <string>
#include <string_view>

namespace chesslab {

constexpr int BoardWidth = 8;
constexpr int BoardSquareCount = 64;

constexpr bool isValidSquare(Square square) noexcept {
    return square < BoardSquareCount;
}

constexpr Square makeSquare(int file, int rank) noexcept {
    return static_cast<Square>(rank * BoardWidth + file);
}

constexpr int fileOf(Square square) noexcept {
    return square % BoardWidth;
}

constexpr int rankOf(Square square) noexcept {
    return square / BoardWidth;
}

constexpr Bitboard bitAt(Square square) noexcept {
    return 1ULL << square;
}

Square squareFromAlgebraic(std::string_view algebraic);
std::string squareToAlgebraic(Square square);

} // namespace chesslab
