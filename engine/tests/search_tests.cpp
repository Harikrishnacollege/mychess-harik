#include "movegen/legal.hpp"
#include "search/search.hpp"
#include "utils/square.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <sstream>

namespace chesslab {
namespace {

bool containsMove(const std::vector<Move>& moves, const Move& candidate) {
    return std::find(moves.begin(), moves.end(), candidate) != moves.end();
}

TEST(SearchTest, ReturnsLegalMovesAtDepthsOneTwoAndThree) {
    for (const int depth : {1, 2, 3}) {
        Board board;
        const std::string before = board.fen();
        SearchConfig config;
        config.maxDepth = depth;
        const SearchResult result = searchBestMove(board, config);

        ASSERT_TRUE(result.bestMove.has_value()) << "depth " << depth;
        EXPECT_TRUE(containsMove(generateLegalMoves(board), *result.bestMove));
        EXPECT_EQ(result.completedDepth, depth);
        EXPECT_GT(result.stats.nodes, 0U);
        EXPECT_GT(result.stats.leafNodes, 0U);
        EXPECT_EQ(board.fen(), before);
    }
}

TEST(SearchTest, SearchesForBothWhiteAndBlack) {
    Board whiteBoard;
    SearchConfig config;
    config.maxDepth = 2;
    const SearchResult whiteResult = searchBestMove(whiteBoard, config);
    ASSERT_TRUE(whiteResult.bestMove.has_value());
    EXPECT_TRUE(isWhitePiece(whiteResult.bestMove->movingPiece));

    Board blackBoard("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b - - 0 1");
    const SearchResult blackResult = searchBestMove(blackBoard, config);
    ASSERT_TRUE(blackResult.bestMove.has_value());
    EXPECT_TRUE(isBlackPiece(blackResult.bestMove->movingPiece));
}

TEST(SearchTest, MaterialEvaluationUsesRequestedPerspective) {
    const Board whiteUpQueen("4k3/8/8/8/8/8/8/Q3K3 w - - 0 1");
    EXPECT_EQ(evaluateMaterial(whiteUpQueen, Color::White), 900);
    EXPECT_EQ(evaluateMaterial(whiteUpQueen, Color::Black), -900);

    const Board equalMaterial("4k3/8/8/8/8/8/8/4K3 w - - 0 1");
    EXPECT_EQ(evaluateMaterial(equalMaterial, Color::White), 0);
    EXPECT_EQ(evaluateMaterial(equalMaterial, Color::Black), 0);
}

TEST(SearchTest, FindsMateInOne) {
    Board board("7k/5Q2/6K1/8/8/8/8/8 w - - 0 1");
    SearchConfig config;
    config.maxDepth = 1;
    const SearchResult result = searchBestMove(board, config);

    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_GE(result.score, MateScore - 1);
    EXPECT_TRUE(isCheckmate([&]() {
        Board after = board;
        after.makeMove(*result.bestMove);
        return after;
    }()));
}

TEST(SearchTest, PrefersCapturingAFreeQueen) {
    Board board("q3k3/8/8/8/8/8/8/R3K3 w - - 0 1");
    SearchConfig config;
    config.maxDepth = 1;
    const SearchResult result = searchBestMove(board, config);

    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(result.bestMove->from, squareFromAlgebraic("a1"));
    EXPECT_EQ(result.bestMove->to, squareFromAlgebraic("a8"));
    EXPECT_EQ(result.bestMove->capturedPiece, Piece::BlackQueen);
}

TEST(SearchTest, TerminalPositionsReturnMateOrDrawScores) {
    Board checkmate("7k/6Q1/5K2/8/8/8/8/8 b - - 0 1");
    SearchConfig config;
    config.maxDepth = 3;
    const SearchResult mateResult = searchBestMove(checkmate, config);
    EXPECT_FALSE(mateResult.bestMove.has_value());
    EXPECT_EQ(mateResult.score, -MateScore);

    Board stalemate("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
    EXPECT_EQ(searchBestMove(stalemate, config).score, 0);

    Board draw("8/8/8/8/8/8/1N6/K1k5 w - - 0 1");
    EXPECT_EQ(searchBestMove(draw, config).score, 0);
}

TEST(SearchTest, AlphaBetaMatchesPlainNegamaxAndSearchesNoMoreNodes) {
    Board plainBoard;
    Board alphaBetaBoard;
    SearchConfig plainConfig;
    plainConfig.maxDepth = 3;
    plainConfig.useAlphaBeta = false;
    SearchConfig alphaBetaConfig = plainConfig;
    alphaBetaConfig.useAlphaBeta = true;

    const SearchResult plain = searchBestMove(plainBoard, plainConfig);
    const SearchResult alphaBeta = searchBestMove(alphaBetaBoard, alphaBetaConfig);

    EXPECT_EQ(alphaBeta.score, plain.score);
    EXPECT_LE(alphaBeta.stats.nodes, plain.stats.nodes);
    EXPECT_GT(alphaBeta.stats.alphaBetaCutoffs, 0U);
}

TEST(SearchTest, SupportsNodeLimitCancellationAndDiagnostics) {
    Board board;
    std::atomic_bool cancelled{false};
    std::ostringstream diagnostics;
    SearchConfig config;
    config.maxDepth = 5;
    config.nodeLimit = 10;
    config.cancellationFlag = &cancelled;
    config.diagnostics = &diagnostics;
    const SearchResult limited = searchBestMove(board, config);

    EXPECT_LE(limited.stats.nodes, 10U);
    EXPECT_EQ(limited.completedDepth, 0);
    EXPECT_NE(diagnostics.str().find("nodes="), std::string::npos);

    cancelled.store(true);
    const SearchResult cancelledResult = searchBestMove(board, config);
    EXPECT_EQ(cancelledResult.completedDepth, 0);
    EXPECT_EQ(board.fen(), Board::StartingFen);
}

TEST(SearchTest, IterativeDeepeningCompletesRequestedDepths) {
    Board board;
    const std::string before = board.fen();
    SearchConfig config;
    config.maxDepth = 3;
    config.iterativeDeepening = true;
    config.timeLimitMilliseconds = 10000;

    const SearchResult result = searchBestMove(board, config);

    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(result.completedDepth, 3);
    EXPECT_EQ(result.terminationReason, SearchTerminationReason::Completed);
    EXPECT_TRUE(containsMove(generateLegalMoves(board), *result.bestMove));
    EXPECT_EQ(board.fen(), before);
}

TEST(SearchTest, PreservesLastCompletedIterationAfterInterruption) {
    Board board;
    SearchConfig config;
    config.maxDepth = 5;
    config.iterativeDeepening = true;
    config.nodeLimit = 25;

    const SearchResult result = searchBestMove(board, config);

    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(result.completedDepth, 1);
    EXPECT_EQ(result.terminationReason, SearchTerminationReason::NodeLimit);
    EXPECT_TRUE(containsMove(generateLegalMoves(board), *result.bestMove));
}

TEST(SearchTest, VeryShortTimeLimitStillReturnsLegalFallback) {
    Board board;
    const std::string before = board.fen();
    SearchConfig config;
    config.maxDepth = 64;
    config.timeLimitMilliseconds = 1;

    const SearchResult result = searchBestMove(board, config);

    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_TRUE(containsMove(generateLegalMoves(board), *result.bestMove));
    EXPECT_EQ(board.fen(), before);
    EXPECT_LE(result.completedDepth, config.maxDepth);
}

TEST(SearchTest, IterativeCancellationReturnsSafeMoveAndRestoresBoard) {
    Board board;
    const std::string before = board.fen();
    std::atomic_bool cancelled{true};
    SearchConfig config;
    config.maxDepth = 5;
    config.iterativeDeepening = true;
    config.cancellationFlag = &cancelled;

    const SearchResult result = searchBestMove(board, config);

    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(result.completedDepth, 0);
    EXPECT_EQ(result.terminationReason, SearchTerminationReason::Cancelled);
    EXPECT_TRUE(containsMove(generateLegalMoves(board), *result.bestMove));
    EXPECT_EQ(board.fen(), before);
}

TEST(SearchTest, IterativeSearchHandlesTerminalPositions) {
    SearchConfig config;
    config.maxDepth = 3;
    config.iterativeDeepening = true;
    config.timeLimitMilliseconds = 1000;

    Board checkmate("7k/6Q1/5K2/8/8/8/8/8 b - - 0 1");
    const SearchResult mateResult = searchBestMove(checkmate, config);
    EXPECT_FALSE(mateResult.bestMove.has_value());
    EXPECT_EQ(mateResult.score, -MateScore);
    EXPECT_EQ(mateResult.terminationReason, SearchTerminationReason::Completed);

    Board stalemate("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
    const SearchResult stalemateResult = searchBestMove(stalemate, config);
    EXPECT_FALSE(stalemateResult.bestMove.has_value());
    EXPECT_EQ(stalemateResult.score, 0);
    EXPECT_EQ(stalemateResult.terminationReason, SearchTerminationReason::Completed);
}

TEST(SearchTest, IterativeStatisticsAndProgressAreConsistent) {
    Board board;
    std::ostringstream diagnostics;
    SearchConfig config;
    config.maxDepth = 2;
    config.iterativeDeepening = true;
    config.timeLimitMilliseconds = 10000;
    config.diagnostics = &diagnostics;

    const SearchResult result = searchBestMove(board, config);

    EXPECT_EQ(result.completedDepth, 2);
    EXPECT_GT(result.stats.nodes, 0U);
    EXPECT_GT(result.stats.leafNodes, 0U);
    EXPECT_GE(result.stats.maximumDepthReached, result.completedDepth);
    EXPECT_GE(result.stats.durationMilliseconds, 0.0);
    EXPECT_GE(result.stats.nodesPerSecond, 0.0);
    EXPECT_NE(diagnostics.str().find("Depth: 1"), std::string::npos);
    EXPECT_NE(diagnostics.str().find("Depth: 2"), std::string::npos);
    EXPECT_NE(diagnostics.str().find("Final:"), std::string::npos);
    EXPECT_NE(diagnostics.str().find("reason=completed"), std::string::npos);
}

TEST(SearchTest, NonPositiveTimeLimitIsSafe) {
    Board board;
    SearchConfig config;
    config.maxDepth = 1;
    config.iterativeDeepening = true;
    config.timeLimitMilliseconds = -1;

    const SearchResult result = searchBestMove(board, config);

    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(result.completedDepth, 1);
    EXPECT_EQ(result.terminationReason, SearchTerminationReason::Completed);
}

} // namespace
} // namespace chesslab
