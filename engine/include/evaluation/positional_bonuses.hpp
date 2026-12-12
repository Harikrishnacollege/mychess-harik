#pragma once

#include "evaluation/evaluation.hpp"

namespace chesslab {

[[nodiscard]] int evaluateBishopPair(const Board& board, Color perspective,
                                     const EvaluationWeights& weights) noexcept;
[[nodiscard]] int evaluateRookActivity(const Board& board, Color perspective,
                                       const EvaluationWeights& weights) noexcept;

} // namespace chesslab
