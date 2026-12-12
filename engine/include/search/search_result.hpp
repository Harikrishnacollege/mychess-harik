#pragma once

#include "core/move.hpp"

#include <cstdint>
#include <optional>

namespace chesslab {

enum class SearchTerminationReason : std::uint8_t {
    Completed,
    TimeLimit,
    NodeLimit,
    Cancelled,
};

[[nodiscard]] const char* searchTerminationReasonName(SearchTerminationReason reason) noexcept;

struct SearchStats {
    std::uint64_t nodes{};
    std::uint64_t leafNodes{};
    std::uint64_t alphaBetaCutoffs{};
    int maximumDepthReached{};
    double durationMilliseconds{};
    double nodesPerSecond{};
};

struct SearchResult {
    std::optional<Move> bestMove{};
    int score{};
    int completedDepth{};
    SearchStats stats{};
    SearchTerminationReason terminationReason{SearchTerminationReason::Completed};
};

} // namespace chesslab
