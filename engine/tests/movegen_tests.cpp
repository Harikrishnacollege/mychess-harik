#include "movegen/attacks.hpp"
#include "movegen/movegen.hpp"
#include "utils/square.hpp"

#include <gtest/gtest.h>

#include <set>
#include <tuple>

namespace chesslab {
namespace {

Square square(std::string_view name) {
    return squareFromAlgebraic(name);
}

const Move* findMove(const std::vector<Move>& moves, std::string_view from, std::string_view to) {
    const Square fromSquare = square(from);
    const Square toSquare = square(to);
    for (const Move& move : moves) {
        if (move.from == fromSquare && move.to == toSquare) {
            return &move;
        }
    }
    return nullptr;
}

std::size_t countMovesFrom(const std::vector<Move>& moves, std::string_view from) {
    const Square fromSquare = square(from);
    std::size_t count = 0;
    for (const Move& move : moves) {
        if (move.from == fromSquare) {
            ++count;
        }
    }
    return count;
}

TEST(MoveGenerationTest, StartingPositionHasTwentyMoves) {
    const Board board;
    const auto moves = generatePseudoLegalMoves(board);

    EXPECT_EQ(moves.size(), 20U);
    EXPECT_NE(findMove(moves, "e2", "e3"), nullptr);
    EXPECT_NE(findMove(moves, "e2", "e4"), nullptr);
    EXPECT_NE(findMove(moves, "g1", "f3"), nullptr);
    EXPECT_NE(findMove(moves, "b1", "c3"), nullptr);
}

TEST(MoveGenerationTest, PawnSingleAndDoublePushes) {
    const Board board("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1");
    const auto moves = generatePseudoLegalMoves(board);

    ASSERT_EQ(countMovesFrom(moves, "e2"), 2U);
    const Move* single = findMove(moves, "e2", "e3");
    const Move* doubled = findMove(moves, "e2", "e4");
    ASSERT_NE(single, nullptr);
    ASSERT_NE(doubled, nullptr);
    EXPECT_FALSE(hasMoveFlag(single->flags, MoveFlag::DoublePawnPush));
    EXPECT_TRUE(hasMoveFlag(doubled->flags, MoveFlag::DoublePawnPush));
}

TEST(MoveGenerationTest, PawnCapturesEnemyPiece) {
    const Board board("4k3/8/8/3p4/4P3/8/8/4K3 w - - 0 1");
    const auto moves = generatePseudoLegalMoves(board);
    const Move* capture = findMove(moves, "e4", "d5");

    ASSERT_NE(capture, nullptr);
    EXPECT_TRUE(capture->isCapture());
    EXPECT_EQ(capture->capturedPiece, Piece::BlackPawn);
}

TEST(MoveGenerationTest, KnightMovesAndFriendlyBlocking) {
    const Board board("4k3/8/8/8/3p4/2N5/4P3/4K3 w - - 0 1");
    const auto moves = generatePseudoLegalMoves(board);

    EXPECT_EQ(countMovesFrom(moves, "c3"), 7U);
    EXPECT_NE(findMove(moves, "c3", "d5"), nullptr);
    EXPECT_NE(findMove(moves, "c3", "a2"), nullptr);
    EXPECT_EQ(findMove(moves, "c3", "e2"), nullptr);
}

TEST(MoveGenerationTest, BishopMovesRespectBlockersAndCapture) {
    const Board board("4k3/8/6p1/8/8/8/2B5/4K3 w - - 0 1");
    const auto moves = generatePseudoLegalMoves(board);

    EXPECT_NE(findMove(moves, "c2", "d3"), nullptr);
    EXPECT_NE(findMove(moves, "c2", "e4"), nullptr);
    EXPECT_NE(findMove(moves, "c2", "f5"), nullptr);
    const Move* capture = findMove(moves, "c2", "g6");
    ASSERT_NE(capture, nullptr);
    EXPECT_TRUE(capture->isCapture());
    EXPECT_EQ(findMove(moves, "c2", "h7"), nullptr);
}

TEST(MoveGenerationTest, RookMovesStopAtFirstOccupiedSquare) {
    const Board board("4k3/8/8/8/3p4/8/3R4/4K3 w - - 0 1");
    const auto moves = generatePseudoLegalMoves(board);

    EXPECT_NE(findMove(moves, "d2", "d3"), nullptr);
    const Move* capture = findMove(moves, "d2", "d4");
    ASSERT_NE(capture, nullptr);
    EXPECT_TRUE(capture->isCapture());
    EXPECT_EQ(capture->capturedPiece, Piece::BlackPawn);
    EXPECT_EQ(findMove(moves, "d2", "d5"), nullptr);
}

TEST(MoveGenerationTest, QueenCombinesRookAndBishopMovement) {
    const Board board("4k3/8/8/8/3p4/8/3Q4/4K3 w - - 0 1");
    const auto moves = generatePseudoLegalMoves(board);

    EXPECT_NE(findMove(moves, "d2", "d3"), nullptr);
    EXPECT_NE(findMove(moves, "d2", "c3"), nullptr);
    EXPECT_NE(findMove(moves, "d2", "e3"), nullptr);
    EXPECT_NE(findMove(moves, "d2", "d4"), nullptr);
    EXPECT_EQ(findMove(moves, "d2", "d5"), nullptr);
}

TEST(MoveGenerationTest, KingMovesExcludeFriendlyPiecesButIncludeCaptures) {
    const Board board("4k3/8/8/8/8/4p3/3K4/8 w - - 0 1");
    const auto moves = generatePseudoLegalMoves(board);

    EXPECT_NE(findMove(moves, "d2", "c1"), nullptr);
    EXPECT_NE(findMove(moves, "d2", "e2"), nullptr);
    const Move* capture = findMove(moves, "d2", "e3");
    ASSERT_NE(capture, nullptr);
    EXPECT_TRUE(capture->isCapture());
    EXPECT_EQ(capture->capturedPiece, Piece::BlackPawn);
}

TEST(MoveGenerationTest, EnPassantUsesFenTargetAndCapturedPawn) {
    const Board board("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    const auto moves = generatePseudoLegalMoves(board);
    const Move* enPassant = findMove(moves, "e5", "d6");

    ASSERT_NE(enPassant, nullptr);
    EXPECT_TRUE(hasMoveFlag(enPassant->flags, MoveFlag::EnPassant));
    EXPECT_TRUE(enPassant->isCapture());
    EXPECT_EQ(enPassant->capturedPiece, Piece::BlackPawn);
}

TEST(MoveGenerationTest, GeneratesBothCastlingDirectionsWhenAvailable) {
    const Board board("4k3/8/8/8/8/8/8/R3K2R w KQ - 0 1");
    const auto moves = generatePseudoLegalMoves(board);
    const Move* kingSide = findMove(moves, "e1", "g1");
    const Move* queenSide = findMove(moves, "e1", "c1");

    ASSERT_NE(kingSide, nullptr);
    ASSERT_NE(queenSide, nullptr);
    EXPECT_TRUE(hasMoveFlag(kingSide->flags, MoveFlag::KingSideCastle));
    EXPECT_TRUE(hasMoveFlag(queenSide->flags, MoveFlag::QueenSideCastle));
}

TEST(MoveGenerationTest, CastlingRequiresEmptySquares) {
    const Board board("4k3/8/8/8/8/8/8/R3KB1R w KQ - 0 1");
    const auto moves = generatePseudoLegalMoves(board);

    EXPECT_EQ(findMove(moves, "e1", "g1"), nullptr);
    EXPECT_NE(findMove(moves, "e1", "c1"), nullptr);
}

TEST(MoveGenerationTest, GeneratesAllFourWhitePromotionChoices) {
    const Board board("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");
    const auto moves = generatePseudoLegalMoves(board);

    std::set<Piece> promotions;
    for (const Move& move : moves) {
        if (move.from == square("a7") && move.to == square("a8")) {
            EXPECT_TRUE(move.isPromotion());
            promotions.insert(move.promotionPiece);
        }
    }
    EXPECT_EQ(promotions, std::set<Piece>({Piece::WhiteQueen, Piece::WhiteRook, Piece::WhiteBishop, Piece::WhiteKnight}));
}

TEST(MoveGenerationTest, GeneratesAllFourBlackPromotionChoices) {
    const Board board("4k3/8/8/8/8/8/p7/4K3 b - - 0 1");
    const auto moves = generatePseudoLegalMoves(board);

    std::set<Piece> promotions;
    for (const Move& move : moves) {
        if (move.from == square("a2") && move.to == square("a1")) {
            EXPECT_TRUE(move.isPromotion());
            promotions.insert(move.promotionPiece);
        }
    }
    EXPECT_EQ(promotions, std::set<Piece>({Piece::BlackQueen, Piece::BlackRook, Piece::BlackBishop, Piece::BlackKnight}));
}

TEST(MoveGenerationTest, GeneratesBlackMovesAndDoesNotModifyBoard) {
    const Board board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b - - 0 1");
    const std::string before = board.fen();
    const auto moves = generatePseudoLegalMoves(board);

    EXPECT_EQ(moves.size(), 20U);
    EXPECT_NE(findMove(moves, "e7", "e6"), nullptr);
    EXPECT_NE(findMove(moves, "e7", "e5"), nullptr);
    EXPECT_EQ(board.fen(), before);
}

TEST(MoveGenerationTest, DoesNotProduceDuplicateMoves) {
    const Board board;
    const auto moves = generatePseudoLegalMoves(board);
    std::set<std::tuple<Square, Square, Piece, Piece, Piece, MoveFlag>> uniqueMoves;

    for (const Move& move : moves) {
        uniqueMoves.emplace(move.from, move.to, move.movingPiece, move.capturedPiece, move.promotionPiece, move.flags);
    }
    EXPECT_EQ(uniqueMoves.size(), moves.size());
}

TEST(AttackTest, SlidingAttacksStopAfterBlocker) {
    const Bitboard occupancy = bitAt(square("d4"));
    const Bitboard attacks = rookAttacks(square("d2"), occupancy);

    EXPECT_NE(attacks & bitAt(square("d3")), 0ULL);
    EXPECT_NE(attacks & bitAt(square("d4")), 0ULL);
    EXPECT_EQ(attacks & bitAt(square("d5")), 0ULL);
}

} // namespace
} // namespace chesslab
