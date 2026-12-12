#include "movegen/legal.hpp"
#include "movegen/movegen.hpp"
#include "utils/square.hpp"

#include <gtest/gtest.h>

#include <optional>

namespace chesslab {
namespace {

std::optional<Move> findMove(const std::vector<Move>& moves, std::string_view from, std::string_view to) {
    const Square fromSquare = squareFromAlgebraic(from);
    const Square toSquare = squareFromAlgebraic(to);
    for (const Move& move : moves) {
        if (move.from == fromSquare && move.to == toSquare) {
            return move;
        }
    }
    return std::nullopt;
}

Move requireMove(const Board& board, std::string_view from, std::string_view to) {
    const auto move = findMove(generateLegalMoves(board), from, to);
    EXPECT_TRUE(move.has_value());
    return move.value_or(Move{});
}

TEST(LegalMoveTest, DetectsCheckForBothColors) {
    const Board whiteInCheck("4r1k1/8/8/8/8/8/8/4K2R w - - 0 1");
    EXPECT_TRUE(isSquareAttacked(whiteInCheck, squareFromAlgebraic("e1"), Color::Black));
    EXPECT_TRUE(isInCheck(whiteInCheck, Color::White));

    const Board blackInCheck("4k3/8/8/8/8/8/4R3/4K3 b - - 0 1");
    EXPECT_TRUE(isInCheck(blackInCheck, Color::Black));
}

TEST(LegalMoveTest, KingCannotMoveIntoCheck) {
    const Board board("4r1k1/8/8/8/8/8/8/4K3 w - - 0 1");
    const auto moves = generateLegalMoves(board);

    EXPECT_EQ(findMove(moves, "e1", "e2"), std::nullopt);
    EXPECT_NE(findMove(moves, "e1", "d1"), std::nullopt);
}

TEST(LegalMoveTest, PinnedPieceCannotExposeItsKing) {
    const Board board("4r1k1/8/8/8/8/8/4R3/4K3 w - - 0 1");
    const auto moves = generateLegalMoves(board);

    EXPECT_EQ(findMove(moves, "e2", "a2"), std::nullopt);
    EXPECT_NE(findMove(moves, "e2", "e3"), std::nullopt);
}

TEST(LegalMoveTest, EnPassantThatOpensTheKingFileIsRejected) {
    const Board board("4r1k1/8/8/3pP3/8/8/8/4K2R w - d6 0 1");
    const auto pseudoMoves = generatePseudoLegalMoves(board);
    const auto legalMoves = generateLegalMoves(board);

    EXPECT_NE(findMove(pseudoMoves, "e5", "d6"), std::nullopt);
    EXPECT_EQ(findMove(legalMoves, "e5", "d6"), std::nullopt);
}

TEST(LegalMoveTest, CastlingIsRejectedWhileInCheckOrThroughCheck) {
    const Board whileInCheck("4r1k1/8/8/8/8/8/8/4K2R w K - 0 1");
    EXPECT_EQ(findMove(generateLegalMoves(whileInCheck), "e1", "g1"), std::nullopt);

    const Board throughCheck("4kr2/8/8/8/8/8/8/4K2R w K - 0 1");
    EXPECT_EQ(findMove(generateLegalMoves(throughCheck), "e1", "g1"), std::nullopt);

    const Board intoCheck("4k1r1/8/8/8/8/8/8/4K2R w K - 0 1");
    EXPECT_EQ(findMove(generateLegalMoves(intoCheck), "e1", "g1"), std::nullopt);
}

TEST(LegalMoveTest, LegalCastlingDirectionsArePreserved) {
    const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    const auto moves = generateLegalMoves(board);

    EXPECT_NE(findMove(moves, "e1", "g1"), std::nullopt);
    EXPECT_NE(findMove(moves, "e1", "c1"), std::nullopt);
}

TEST(LegalMoveTest, DetectsCheckmateAndStalemate) {
    const Board checkmate("rnb1kbnr/pppp1ppp/5n2/4p3/7q/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3");
    EXPECT_TRUE(isCheckmate(checkmate));
    EXPECT_FALSE(isStalemate(checkmate));

    const Board stalemate("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
    EXPECT_FALSE(isCheckmate(stalemate));
    EXPECT_TRUE(isStalemate(stalemate));
}

TEST(LegalMoveTest, DetectsDrawConditions) {
    const Board insufficient("8/8/8/8/8/8/1N6/K1k5 w - - 0 1");
    EXPECT_TRUE(isInsufficientMaterial(insufficient));

    const Board fiftyMove("8/8/8/8/8/8/8/K1k5 w - - 100 1");
    EXPECT_TRUE(isFiftyMoveRule(fiftyMove));
}

TEST(LegalMoveTest, DetectsThreefoldRepetitionWithFullPositionIdentity) {
    Board board;
    const std::pair<std::string_view, std::string_view> sequence[] = {
        {"g1", "f3"}, {"g8", "f6"}, {"f3", "g1"}, {"f6", "g8"},
        {"g1", "f3"}, {"g8", "f6"}, {"f3", "g1"}, {"f6", "g8"},
    };
    for (const auto [from, to] : sequence) {
        board.makeMove(requireMove(board, from, to));
    }
    EXPECT_TRUE(isThreefoldRepetition(board));
}

void expectMakeUndoRestoresPosition(std::string_view fen, std::string_view from, std::string_view to) {
    Board board(fen);
    const Board original = board;
    board.makeMove(requireMove(board, from, to));
    board.undoMove();
    EXPECT_EQ(board, original);
    EXPECT_EQ(board.fen(), original.fen());
}

TEST(MakeUndoTest, RestoresNormalMove) {
    expectMakeUndoRestoresPosition(Board::StartingFen, "e2", "e4");
}

TEST(MakeUndoTest, RestoresCapture) {
    expectMakeUndoRestoresPosition("4k3/8/8/3p4/4P3/8/8/4K3 w - - 0 1", "e4", "d5");
}

TEST(MakeUndoTest, RestoresEnPassant) {
    expectMakeUndoRestoresPosition("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1", "e5", "d6");
}

TEST(MakeUndoTest, RestoresPromotion) {
    expectMakeUndoRestoresPosition("4k3/P7/8/8/8/8/8/4K3 w - - 0 1", "a7", "a8");
}

TEST(MakeUndoTest, RestoresCastling) {
    expectMakeUndoRestoresPosition("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", "e1", "g1");
}

} // namespace
} // namespace chesslab
