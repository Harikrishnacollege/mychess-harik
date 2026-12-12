#pragma once

#include "board/board.hpp"

#include <array>

namespace chesslab {

struct EvaluationWeights {
    int knightMobility{4};
    int bishopMobility{4};
    int rookMobility{2};
    int queenMobility{1};
    int minorDevelopment{5};
    int centreOccupancy{12};
    int centreAttack{4};
    int doubledPawnPenalty{15};
    int isolatedPawnPenalty{12};
    int backwardPawnPenalty{8};
    std::array<int, 8> passedPawnBonus{0, 10, 20, 35, 55, 80, 110, 0};
    int connectedPawnBonus{6};
    int pawnShieldBonus{12};
    int kingOpenFilePenalty{18};
    int kingSemiOpenFilePenalty{8};
    int kingAttackPenalty{8};
    int castledKingBonus{10};
    int bishopPairBonus{30};
    int rookOpenFileBonus{18};
    int rookSemiOpenFileBonus{8};
    int rookSeventhRankBonus{18};
};

struct EvaluationBreakdown {
    int materialScore{};
    int pawnPositionalScore{};
    int knightPositionalScore{};
    int bishopPositionalScore{};
    int rookPositionalScore{};
    int queenPositionalScore{};
    int kingPositionalScore{};
    int mobilityScore{};
    int centreControlScore{};
    int pawnStructureScore{};
    int kingSafetyScore{};
    int bishopPairScore{};
    int rookActivityScore{};
    int totalScore{};
};

[[nodiscard]] int gamePhase(const Board& board) noexcept;
[[nodiscard]] int evaluateMaterial(const Board& board, Color perspective) noexcept;
[[nodiscard]] EvaluationBreakdown evaluatePosition(const Board& board, Color perspective) noexcept;
[[nodiscard]] EvaluationBreakdown evaluatePosition(const Board& board, Color perspective,
                                                   const EvaluationWeights& weights) noexcept;

} // namespace chesslab
