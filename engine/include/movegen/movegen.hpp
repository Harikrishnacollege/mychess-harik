#pragma once

#include "board/board.hpp"
#include "core/move.hpp"

#include <vector>

namespace chesslab {

[[nodiscard]] std::vector<Move> generatePseudoLegalMoves(const Board& board);

} // namespace chesslab
