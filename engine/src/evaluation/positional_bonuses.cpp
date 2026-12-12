#include "evaluation/positional_bonuses.hpp"

#include "utils/square.hpp"

#include <bit>

namespace chesslab {
namespace {

Piece rookFor(Color color) noexcept {
    return color == Color::White ? Piece::WhiteRook : Piece::BlackRook;
}

Piece bishopFor(Color color) noexcept {
    return color == Color::White ? Piece::WhiteBishop : Piece::BlackBishop;
}

Piece pawnFor(Color color) noexcept {
    return color == Color::White ? Piece::WhitePawn : Piece::BlackPawn;
}

int filePawnCount(const Board& board, Color color, int file) noexcept {
    int count = 0;
    for (int rank = 0; rank < 8; ++rank) {
        if (board.pieceAt(makeSquare(file, rank)) == pawnFor(color)) ++count;
    }
    return count;
}

int bishopPairForColor(const Board& board, Color color, const EvaluationWeights& weights) noexcept {
    return std::popcount(board.pieceBitboard(bishopFor(color))) >= 2 ? weights.bishopPairBonus : 0;
}

int rookActivityForColor(const Board& board, Color color, const EvaluationWeights& weights) noexcept {
    const Color enemy = color == Color::White ? Color::Black : Color::White;
    int score = 0;
    Bitboard rooks = board.pieceBitboard(rookFor(color));
    while (rooks != 0) {
        const Square rook = static_cast<Square>(std::countr_zero(rooks));
        rooks &= rooks - 1;
        const int file = fileOf(rook);
        const int ownPawns = filePawnCount(board, color, file);
        const int enemyPawns = filePawnCount(board, enemy, file);
        if (ownPawns == 0 && enemyPawns == 0) {
            score += weights.rookOpenFileBonus;
        } else if (ownPawns == 0) {
            score += weights.rookSemiOpenFileBonus;
        }

        const int seventhRank = color == Color::White ? 6 : 1;
        if (rankOf(rook) == seventhRank) {
            score += weights.rookSeventhRankBonus;
        }
    }
    return score;
}

} // namespace

int evaluateBishopPair(const Board& board, Color perspective,
                       const EvaluationWeights& weights) noexcept {
    const int score = bishopPairForColor(board, Color::White, weights) -
                      bishopPairForColor(board, Color::Black, weights);
    return perspective == Color::White ? score : -score;
}

int evaluateRookActivity(const Board& board, Color perspective,
                         const EvaluationWeights& weights) noexcept {
    const int score = rookActivityForColor(board, Color::White, weights) -
                      rookActivityForColor(board, Color::Black, weights);
    return perspective == Color::White ? score : -score;
}

} // namespace chesslab
