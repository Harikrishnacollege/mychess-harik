#include "evaluation/king_safety.hpp"

#include "movegen/attacks.hpp"
#include "movegen/legal.hpp"
#include "utils/square.hpp"

#include <bit>

namespace chesslab {
namespace {

Piece pieceFor(Color color, PieceType type) noexcept {
    if (color == Color::White) {
        switch (type) {
        case PieceType::Pawn: return Piece::WhitePawn;
        case PieceType::King: return Piece::WhiteKing;
        default: return Piece::None;
        }
    }
    switch (type) {
    case PieceType::Pawn: return Piece::BlackPawn;
    case PieceType::King: return Piece::BlackKing;
    default: return Piece::None;
    }
}

Color oppositeColor(Color color) noexcept {
    return color == Color::White ? Color::Black : Color::White;
}

int filePawnCount(const Board& board, Color color, int file) noexcept {
    const Piece pawn = pieceFor(color, PieceType::Pawn);
    int count = 0;
    for (int rank = 0; rank < 8; ++rank) {
        if (board.pieceAt(makeSquare(file, rank)) == pawn) ++count;
    }
    return count;
}

int kingSafetyForColor(const Board& board, Color color, const EvaluationWeights& weights) noexcept {
    const Bitboard kingBits = board.pieceBitboard(pieceFor(color, PieceType::King));
    if (kingBits == 0) return 0;

    const Square king = static_cast<Square>(std::countr_zero(kingBits));
    const int phase = gamePhase(board);
    const int safetyScale = phase;
    const int file = fileOf(king);
    int score = 0;

    const int forwardRank = color == Color::White ? rankOf(king) + 1 : rankOf(king) - 1;
    if (forwardRank >= 0 && forwardRank < 8) {
        for (int shieldFile = file - 1; shieldFile <= file + 1; ++shieldFile) {
            if (shieldFile >= 0 && shieldFile < 8 &&
                board.pieceAt(makeSquare(shieldFile, forwardRank)) == pieceFor(color, PieceType::Pawn)) {
                score += weights.pawnShieldBonus;
            }
        }
    }

    const int ownPawns = filePawnCount(board, color, file);
    const int enemyPawns = filePawnCount(board, oppositeColor(color), file);
    if (ownPawns == 0) {
        score -= (enemyPawns == 0 ? weights.kingOpenFilePenalty : weights.kingSemiOpenFilePenalty) * safetyScale / 24;
    }

    int attackedRingSquares = 0;
    Bitboard ring = kingAttacks(king);
    while (ring != 0) {
        const Square square = static_cast<Square>(std::countr_zero(ring));
        ring &= ring - 1;
        if (isSquareAttacked(board, square, oppositeColor(color))) {
            ++attackedRingSquares;
        }
    }
    score -= attackedRingSquares * weights.kingAttackPenalty * safetyScale / 24;

    const int homeRank = color == Color::White ? 0 : 7;
    if (rankOf(king) == homeRank && (file == 2 || file == 6)) {
        score += weights.castledKingBonus * safetyScale / 24;
    }

    return score;
}

} // namespace

int evaluateKingSafety(const Board& board, Color perspective,
                       const EvaluationWeights& weights) noexcept {
    const int score = kingSafetyForColor(board, Color::White, weights) -
                      kingSafetyForColor(board, Color::Black, weights);
    return perspective == Color::White ? score : -score;
}

} // namespace chesslab
