#include "board/board.hpp"
#include "utils/square.hpp"

#include <gtest/gtest.h>

#include <bit>
#include <sstream>
#include <stdexcept>

namespace chesslab {
namespace {

TEST(BoardTest, StartsInStandardPosition) {
    const Board board;

    EXPECT_EQ(board.fen(), Board::StartingFen);
    EXPECT_EQ(board.sideToMove(), Color::White);
    EXPECT_EQ(board.pieceAt(squareFromAlgebraic("e1")), Piece::WhiteKing);
    EXPECT_EQ(board.pieceAt(squareFromAlgebraic("e8")), Piece::BlackKing);
    EXPECT_EQ(board.pieceAt(squareFromAlgebraic("a3")), Piece::None);
}

TEST(BoardTest, StartingPositionHasCorrectPieceBitboards) {
    const Board board;

    EXPECT_EQ(board.pieceBitboard(Piece::WhitePawn), 0x000000000000FF00ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::WhiteKnight), 0x0000000000000042ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::WhiteBishop), 0x0000000000000024ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::WhiteRook), 0x0000000000000081ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::WhiteQueen), 0x0000000000000008ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::WhiteKing), 0x0000000000000010ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::BlackPawn), 0x00FF000000000000ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::BlackKnight), 0x4200000000000000ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::BlackBishop), 0x2400000000000000ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::BlackRook), 0x8100000000000000ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::BlackQueen), 0x0800000000000000ULL);
    EXPECT_EQ(board.pieceBitboard(Piece::BlackKing), 0x1000000000000000ULL);
}

TEST(BoardTest, OccupancyBitboardsAreCalculated) {
    const Board board;

    EXPECT_EQ(board.whiteOccupancy(), 0x000000000000FFFFULL);
    EXPECT_EQ(board.blackOccupancy(), 0xFFFF000000000000ULL);
    EXPECT_EQ(board.occupancy(), 0xFFFF00000000FFFFULL);
}

TEST(BoardTest, CustomFenPreservesAllMetadata) {
    constexpr std::string_view customFen =
        "r3k2r/p1p2ppp/1n1b1n2/3q4/8/1N1B1N2/P1P2PPP/R2QK2R w KQkq e6 12 34";
    const Board board(customFen);

    EXPECT_EQ(board.fen(), customFen);
    EXPECT_EQ(board.sideToMove(), Color::White);
    EXPECT_EQ(board.castlingRights(), CastlingRights::WhiteKingSide | CastlingRights::WhiteQueenSide |
                                           CastlingRights::BlackKingSide | CastlingRights::BlackQueenSide);
    ASSERT_TRUE(board.enPassantSquare().has_value());
    EXPECT_EQ(*board.enPassantSquare(), squareFromAlgebraic("e6"));
    EXPECT_EQ(board.halfmoveClock(), 12U);
    EXPECT_EQ(board.fullmoveNumber(), 34U);
}

TEST(BoardTest, CustomFenContainsAllTwelvePieceBitboards) {
    const Board board("r3k2r/p1p2ppp/1n1b1n2/3q4/8/1N1B1N2/P1P2PPP/R2QK2R w - - 0 1");

    for (std::size_t index = 0; index < pieceIndex(Piece::None); ++index) {
        const auto piece = static_cast<Piece>(index);
        EXPECT_GT(std::popcount(board.pieceBitboard(piece)), 0) << "Missing piece bitboard " << index;
    }
}

TEST(BoardTest, FenRoundTripIsStable) {
    constexpr std::string_view positions[] = {
        Board::StartingFen,
        "8/8/8/3k4/8/4K3/8/8 b - - 99 50",
        "r3k2r/ppp2ppp/2n5/3pP3/8/2N5/PPP2PPP/R3K2R b KQkq d6 7 12",
    };

    for (const auto fen : positions) {
        EXPECT_EQ(Board(Board(fen).fen()).fen(), fen);
    }
}

TEST(BoardTest, InvalidFenIsRejected) {
    constexpr std::string_view invalidPositions[] = {
        "8/8/8/8/8/8/8/8 w - - 0 1",
        "8/8/8/8/8/8/8/9 w - - 0 1",
        "8/8/8/8/8/8/8/7X w - - 0 1",
        "8/8/8/8/8/8/8/K6k x - - 0 1",
        "8/8/8/8/8/8/8/K6k KK - 0 1",
        "8/8/8/8/8/8/8/K6k w - i3 0 1",
        "8/8/8/8/8/8/8/K6k w - - -1 1",
        "8/8/8/8/8/8/8/K6k w - - 0 0",
        "8/8/8/8/8/8/8/K6k w - - 0 1 extra",
    };

    for (const auto fen : invalidPositions) {
        const auto constructBoard = [fen]() { Board board(fen); };
        EXPECT_THROW(constructBoard(), std::invalid_argument) << fen;
    }
}

TEST(SquareTest, UsesA1AsZeroAndH8AsSixtyThree) {
    EXPECT_EQ(squareFromAlgebraic("a1"), 0);
    EXPECT_EQ(squareFromAlgebraic("h1"), 7);
    EXPECT_EQ(squareFromAlgebraic("a8"), 56);
    EXPECT_EQ(squareFromAlgebraic("h8"), 63);
    EXPECT_EQ(squareToAlgebraic(0), "a1");
    EXPECT_EQ(squareToAlgebraic(63), "h8");
}

TEST(SquareTest, RejectsInvalidAlgebraicSquares) {
    EXPECT_THROW(squareFromAlgebraic("a0"), std::invalid_argument);
    EXPECT_THROW(squareFromAlgebraic("i1"), std::invalid_argument);
    EXPECT_THROW(squareFromAlgebraic("a10"), std::invalid_argument);
    EXPECT_THROW(squareToAlgebraic(64), std::invalid_argument);
}

TEST(BoardTest, PrintsReadableAsciiBoard) {
    const Board board;
    std::ostringstream output;
    board.print(output);

    EXPECT_NE(output.str().find("8 r n b q k b n r"), std::string::npos);
    EXPECT_NE(output.str().find("1 R N B Q K B N R"), std::string::npos);
    EXPECT_NE(output.str().find("a b c d e f g h"), std::string::npos);
}

} // namespace
} // namespace chesslab
