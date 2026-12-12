#pragma once

#include "board/board.hpp"
#include "evaluation/evaluation.hpp"
#include "search/search_config.hpp"
#include "search/search_result.hpp"

namespace chesslab {

constexpr int MateScore = 30000;

[[nodiscard]] SearchResult searchBestMove(Board& board, const SearchConfig& config = {});

} // namespace chesslab
