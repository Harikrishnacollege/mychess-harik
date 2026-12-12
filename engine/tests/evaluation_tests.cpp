#include "evaluation/evaluation.hpp"
#include "search/search.hpp"

#include <gtest/gtest.h>

#include <cstdlib>

namespace chesslab {
namespace {

TEST(EvaluationTest, StartingPositionIsBalanced) {
    const Board board;
    const EvaluationBreakdown white = evaluatePosition(board, Color::White);
    const EvaluationBreakdown black = evaluatePosition(board, Color::Black);

    EXPECT_EQ(white.materialScore, 0);
    EXPECT_EQ(white.totalScore, 0);
    EXPECT_EQ(black.totalScore, 0);
}

TEST(EvaluationTest, MirroringAndSwappingColorsPreservesScorePerspective) {
    const Board whitePosition("7k/8/8/8/3N4/8/8/K7 w - - 0 1");
    const Board mirroredBlackPosition("k7/8/8/3n4/8/8/8/7K b - - 0 1");

    EXPECT_EQ(evaluatePosition(whitePosition, Color::White).totalScore,
              evaluatePosition(mirroredBlackPosition, Color::Black).totalScore);
}

TEST(EvaluationTest, CentralKnightScoresBetterThanBadlyPlacedKnight) {
    const Board central("4k3/8/8/8/3N4/8/8/4K3 w - - 0 1");
    const Board corner("4k3/8/8/8/8/8/8/1N2K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(central, Color::White).knightPositionalScore,
              evaluatePosition(corner, Color::White).knightPositionalScore);
}

TEST(EvaluationTest, DevelopedBishopScoresBetterThanHomeSquareBishop) {
    const Board developed("4k3/8/8/8/3B4/8/8/4K3 w - - 0 1");
    const Board homeSquare("4k3/8/8/8/8/8/8/2B1K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(developed, Color::White).bishopPositionalScore,
              evaluatePosition(homeSquare, Color::White).bishopPositionalScore);
}

TEST(EvaluationTest, BlackTablesAreVerticallyMirrored) {
    const Board whiteKnight("4k3/8/8/8/3N4/8/8/4K3 w - - 0 1");
    const Board blackKnight("4k3/8/8/3n4/8/8/8/4K3 b - - 0 1");

    EXPECT_EQ(evaluatePosition(whiteKnight, Color::White).knightPositionalScore,
              -evaluatePosition(blackKnight, Color::White).knightPositionalScore);
}

TEST(EvaluationTest, MaterialValuesRemainUnchanged) {
    const Board board("4k3/8/8/8/8/8/8/Q3K3 w - - 0 1");
    const EvaluationBreakdown breakdown = evaluatePosition(board, Color::White);

    EXPECT_EQ(evaluateMaterial(board, Color::White), 900);
    EXPECT_EQ(breakdown.materialScore, 900);
    EXPECT_EQ(evaluateMaterial(board, Color::Black), -900);
}

TEST(EvaluationTest, EvaluationIsDeterministicAndDoesNotModifyBoard) {
    const Board board("r3k2r/8/8/3pP3/8/8/8/R3K2R w KQkq d6 4 9");
    const std::string before = board.fen();
    const EvaluationBreakdown first = evaluatePosition(board, Color::White);
    const EvaluationBreakdown second = evaluatePosition(board, Color::White);

    EXPECT_EQ(first.totalScore, second.totalScore);
    EXPECT_EQ(first.materialScore, second.materialScore);
    EXPECT_EQ(board.fen(), before);
}

TEST(EvaluationTest, PerspectiveSignsRemainConsistentForSearch) {
    const Board board("4k3/8/8/8/8/8/8/Q3K3 w - - 0 1");
    const EvaluationBreakdown white = evaluatePosition(board, Color::White);
    const EvaluationBreakdown black = evaluatePosition(board, Color::Black);

    EXPECT_EQ(white.totalScore, -black.totalScore);
    EXPECT_EQ(evaluateMaterial(board, Color::White), 900);
}

TEST(EvaluationTest, ActiveKnightReceivesMoreMobilityThanBlockedKnight) {
    const Board active("4k3/8/8/8/3N4/8/8/4K3 w - - 0 1");
    const Board blocked("4k3/8/8/8/8/8/8/1N2K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(active, Color::White).mobilityScore,
              evaluatePosition(blocked, Color::White).mobilityScore);
}

TEST(EvaluationTest, CentreControlIsRewarded) {
    const Board centralPawn("4k3/8/8/8/3P4/8/8/4K3 w - - 0 1");
    const Board quietPawn("4k3/8/8/8/8/8/P7/4K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(centralPawn, Color::White).centreControlScore,
              evaluatePosition(quietPawn, Color::White).centreControlScore);
}

TEST(EvaluationTest, MobilityAndCentreControlMirrorByColor) {
    const Board whitePosition("4k3/8/8/8/3N4/8/8/4K3 w - - 0 1");
    const Board blackPosition("4k3/8/8/3n4/8/8/8/4K3 b - - 0 1");

    const EvaluationBreakdown white = evaluatePosition(whitePosition, Color::White);
    const EvaluationBreakdown black = evaluatePosition(blackPosition, Color::White);
    EXPECT_EQ(white.mobilityScore, -black.mobilityScore);
    EXPECT_EQ(white.centreControlScore, -black.centreControlScore);
}

TEST(EvaluationTest, DoubledPawnsArePenalized) {
    const Board doubled("4k3/8/8/8/8/P7/P7/4K3 w - - 0 1");
    const Board healthy("4k3/8/8/8/8/8/PP6/4K3 w - - 0 1");

    EXPECT_LT(evaluatePosition(doubled, Color::White).pawnStructureScore,
              evaluatePosition(healthy, Color::White).pawnStructureScore);
}

TEST(EvaluationTest, IsolatedPawnIsPenalized) {
    const Board isolated("4k3/8/8/8/8/8/P7/4K3 w - - 0 1");
    const Board supported("4k3/8/8/8/8/8/PP6/4K3 w - - 0 1");

    EXPECT_LT(evaluatePosition(isolated, Color::White).pawnStructureScore,
              evaluatePosition(supported, Color::White).pawnStructureScore);
}

TEST(EvaluationTest, AdvancedPassedPawnScoresBetter) {
    const Board advanced("4k3/8/4P3/8/8/8/8/4K3 w - - 0 1");
    const Board undeveloped("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(advanced, Color::White).pawnStructureScore,
              evaluatePosition(undeveloped, Color::White).pawnStructureScore);
}

TEST(EvaluationTest, ConnectedPawnsReceiveAReward) {
    const Board connected("4k3/8/8/8/8/8/PP6/4K3 w - - 0 1");
    const Board separate("4k3/8/8/8/8/8/P6P/4K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(connected, Color::White).pawnStructureScore,
              evaluatePosition(separate, Color::White).pawnStructureScore);
}

TEST(EvaluationTest, PawnStructureMirrorsByColor) {
    const Board white("4k3/8/8/3P4/8/8/8/4K3 w - - 0 1");
    const Board black("4k3/8/8/8/3p4/8/8/4K3 b - - 0 1");

    EXPECT_EQ(evaluatePosition(white, Color::White).pawnStructureScore,
              -evaluatePosition(black, Color::White).pawnStructureScore);
}

TEST(EvaluationTest, PawnShieldImprovesKingSafety) {
    const Board shielded("4k3/8/8/8/8/8/3PPP2/4K3 w - - 0 1");
    const Board exposed("4k3/8/8/8/8/8/8/4K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(shielded, Color::White).kingSafetyScore,
              evaluatePosition(exposed, Color::White).kingSafetyScore);
}

TEST(EvaluationTest, KingSafetyIsLessSignificantInTheEndgame) {
    const Board endgame("4k3/8/8/8/8/8/8/4K3 w - - 0 1");
    const Board middlegame("4k3/8/8/8/8/8/8/3QK3 w - - 0 1");

    EXPECT_LE(std::abs(evaluatePosition(endgame, Color::White).kingSafetyScore),
              std::abs(evaluatePosition(middlegame, Color::White).kingSafetyScore));
}

TEST(EvaluationTest, KingSafetyMirrorsByColor) {
    const Board whiteShield("4k3/8/8/8/8/8/3PPP2/4K3 w - - 0 1");
    const Board blackShield("4k3/3ppp2/8/8/8/8/8/4K3 b - - 0 1");

    EXPECT_EQ(evaluatePosition(whiteShield, Color::White).kingSafetyScore,
              -evaluatePosition(blackShield, Color::White).kingSafetyScore);
}

TEST(EvaluationTest, BishopPairReceivesAReward) {
    const Board pair("4k3/8/8/8/8/8/8/2B1KB2 w - - 0 1");
    const Board single("4k3/8/8/8/8/8/8/2B1K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(pair, Color::White).bishopPairScore,
              evaluatePosition(single, Color::White).bishopPairScore);
}

TEST(EvaluationTest, RookOnOpenFileIsRewarded) {
    const Board openFile("4k3/8/8/8/8/8/8/R3K3 w - - 0 1");
    const Board blockedFile("4k3/8/8/8/8/8/P7/R3K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(openFile, Color::White).rookActivityScore,
              evaluatePosition(blockedFile, Color::White).rookActivityScore);
}

TEST(EvaluationTest, RookOnSeventhRankIsRewarded) {
    const Board seventhRank("4k3/R7/8/8/8/8/8/4K3 w - - 0 1");
    const Board firstRank("4k3/8/8/8/8/8/8/R3K3 w - - 0 1");

    EXPECT_GT(evaluatePosition(seventhRank, Color::White).rookActivityScore,
              evaluatePosition(firstRank, Color::White).rookActivityScore);
}

} // namespace
} // namespace chesslab
