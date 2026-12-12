#pragma once

#include "evaluation/evaluation.hpp"

namespace chesslab {

[[nodiscard]] int evaluateMobility(const Board& board, Color perspective,
                                   const EvaluationWeights& weights) noexcept;
[[nodiscard]] int evaluateCentreControl(const Board& board, Color perspective,
                                        const EvaluationWeights& weights) noexcept;

} // namespace chesslab
