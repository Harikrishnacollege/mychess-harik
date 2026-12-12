#pragma once

#include "core/types.hpp"

namespace chesslab {

[[nodiscard]] Bitboard pawnAttacks(Color color, Square square) noexcept;
[[nodiscard]] Bitboard knightAttacks(Square square) noexcept;
[[nodiscard]] Bitboard kingAttacks(Square square) noexcept;
[[nodiscard]] Bitboard bishopAttacks(Square square, Bitboard occupancy) noexcept;
[[nodiscard]] Bitboard rookAttacks(Square square, Bitboard occupancy) noexcept;
[[nodiscard]] Bitboard queenAttacks(Square square, Bitboard occupancy) noexcept;

} // namespace chesslab
