#pragma once

#include "board/board.hpp"
#include "core/move.hpp"

#include <vector>

namespace chesslab {

[[nodiscard]] bool isSquareAttacked(const Board& board, Square square, Color attacker) noexcept;
[[nodiscard]] bool isInCheck(const Board& board, Color color) noexcept;
[[nodiscard]] std::vector<Move> generateLegalMoves(const Board& board);

[[nodiscard]] bool isCheckmate(const Board& board);
[[nodiscard]] bool isStalemate(const Board& board);
[[nodiscard]] bool isInsufficientMaterial(const Board& board) noexcept;
[[nodiscard]] bool isFiftyMoveRule(const Board& board) noexcept;
[[nodiscard]] bool isThreefoldRepetition(const Board& board) noexcept;
[[nodiscard]] bool isDraw(const Board& board) noexcept;

} // namespace chesslab
