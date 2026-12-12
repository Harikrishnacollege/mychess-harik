#pragma once

#include "evaluation/evaluation.hpp"

namespace chesslab {

[[nodiscard]] int evaluatePawnStructure(const Board& board, Color perspective,
                                        const EvaluationWeights& weights) noexcept;

} // namespace chesslab
