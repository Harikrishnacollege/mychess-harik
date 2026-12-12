#pragma once

#include "board/board.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace chesslab {

struct PerftEntry {
    std::string uciMove;
    std::uint64_t nodes{};
};

[[nodiscard]] std::string moveToUci(const Move& move);
[[nodiscard]] std::uint64_t perft(Board& board, int depth);
[[nodiscard]] std::vector<PerftEntry> perftDivide(Board& board, int depth);

} // namespace chesslab
