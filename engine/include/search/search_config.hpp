#pragma once

#include <atomic>
#include <cstdint>
#include <iosfwd>

namespace chesslab {

struct SearchConfig {
    int maxDepth{3};
    bool iterativeDeepening{false};
    std::int64_t timeLimitMilliseconds{0};
    std::uint64_t nodeLimit{0};
    bool useAlphaBeta{true};
    const std::atomic_bool* cancellationFlag{nullptr};
    std::ostream* diagnostics{nullptr};
};

} // namespace chesslab
