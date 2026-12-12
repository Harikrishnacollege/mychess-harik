#pragma once

#include "evaluation/evaluation.hpp"

namespace chesslab {

[[nodiscard]] int evaluateKingSafety(const Board& board, Color perspective,
                                     const EvaluationWeights& weights) noexcept;

} // namespace chesslab
