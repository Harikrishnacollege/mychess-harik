#include "perft/perft.hpp"

#include <gtest/gtest.h>

#include <numeric>

namespace chesslab {
namespace {

TEST(PerftTest, StartingPositionMatchesKnownCounts) {
    Board board;
    const std::string before = board.fen();

    EXPECT_EQ(perft(board, 1), 20ULL);
    EXPECT_EQ(perft(board, 2), 400ULL);
    EXPECT_EQ(perft(board, 3), 8902ULL);
    EXPECT_EQ(perft(board, 4), 197281ULL);
    EXPECT_EQ(perft(board, 5), 4865609ULL);
    EXPECT_EQ(board.fen(), before);
}

TEST(PerftTest, KiwipeteMatchesKnownCounts) {
    Board board("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    const std::string before = board.fen();

    EXPECT_EQ(perft(board, 1), 48ULL);
    EXPECT_EQ(perft(board, 2), 2039ULL);
    EXPECT_EQ(perft(board, 3), 97862ULL);
    EXPECT_EQ(perft(board, 4), 4085603ULL);
    EXPECT_EQ(board.fen(), before);
}

TEST(PerftTest, DivideSumsToPerftAndRestoresBoard) {
    Board board;
    const std::string before = board.fen();
    const auto divide = perftDivide(board, 3);
    const std::uint64_t total = std::accumulate(
        divide.begin(), divide.end(), std::uint64_t{0},
        [](std::uint64_t sum, const PerftEntry& entry) { return sum + entry.nodes; });

    EXPECT_EQ(divide.size(), 20U);
    EXPECT_EQ(total, 8902ULL);
    EXPECT_EQ(board.fen(), before);
}

TEST(PerftTest, FormatsPromotionMovesInUci) {
    Board board("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");
    const auto divide = perftDivide(board, 1);

    EXPECT_NE(std::find_if(divide.begin(), divide.end(), [](const PerftEntry& entry) { return entry.uciMove == "a7a8q"; }), divide.end());
    EXPECT_NE(std::find_if(divide.begin(), divide.end(), [](const PerftEntry& entry) { return entry.uciMove == "a7a8r"; }), divide.end());
    EXPECT_NE(std::find_if(divide.begin(), divide.end(), [](const PerftEntry& entry) { return entry.uciMove == "a7a8b"; }), divide.end());
    EXPECT_NE(std::find_if(divide.begin(), divide.end(), [](const PerftEntry& entry) { return entry.uciMove == "a7a8n"; }), divide.end());
}

} // namespace
} // namespace chesslab
