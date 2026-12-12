#include "evaluation/pawn_structure.hpp"

#include "utils/square.hpp"

#include <algorithm>
#include <bit>

namespace chesslab {
namespace {

struct PawnStructureScore {
    int score{};
};

Bitboard fileMask(int file) noexcept {
    Bitboard mask = 0;
    for (int rank = 0; rank < 8; ++rank) {
        mask |= bitAt(makeSquare(file, rank));
    }
    return mask;
}

int fileDistance(Square lhs, Square rhs) noexcept {
    return std::abs(fileOf(lhs) - fileOf(rhs));
}

bool isAhead(Color color, Square pawn, Square other) noexcept {
    return color == Color::White ? rankOf(other) > rankOf(pawn) : rankOf(other) < rankOf(pawn);
}

bool isBehindOrLevel(Color color, Square pawn, Square other) noexcept {
    return color == Color::White ? rankOf(other) <= rankOf(pawn) : rankOf(other) >= rankOf(pawn);
}

int scoreForColor(const Board& board, Color color, const EvaluationWeights& weights) noexcept {
    const Piece ownPiece = color == Color::White ? Piece::WhitePawn : Piece::BlackPawn;
    const Piece enemyPiece = color == Color::White ? Piece::BlackPawn : Piece::WhitePawn;
    const Bitboard ownPawns = board.pieceBitboard(ownPiece);
    const Bitboard enemyPawns = board.pieceBitboard(enemyPiece);
    int score = 0;

    int pawnsPerFile[8]{};
    for (int file = 0; file < 8; ++file) {
        pawnsPerFile[file] = std::popcount(ownPawns & fileMask(file));
        if (pawnsPerFile[file] > 1) {
            score -= (pawnsPerFile[file] - 1) * weights.doubledPawnPenalty;
        }
    }

    Bitboard pawns = ownPawns;
    while (pawns != 0) {
        const Square pawn = static_cast<Square>(std::countr_zero(pawns));
        pawns &= pawns - 1;
        const int file = fileOf(pawn);
        const int relativeRank = color == Color::White ? rankOf(pawn) : 7 - rankOf(pawn);

        const bool hasAdjacentFile = (file > 0 && pawnsPerFile[file - 1] > 0) ||
                                     (file < 7 && pawnsPerFile[file + 1] > 0);
        if (!hasAdjacentFile) {
            score -= weights.isolatedPawnPenalty;
        }

        bool passed = true;
        Bitboard enemy = enemyPawns;
        while (enemy != 0) {
            const Square opposingPawn = static_cast<Square>(std::countr_zero(enemy));
            enemy &= enemy - 1;
            if (fileDistance(pawn, opposingPawn) <= 1 && isAhead(color, pawn, opposingPawn)) {
                passed = false;
                break;
            }
        }
        if (passed) {
            score += weights.passedPawnBonus[std::clamp(relativeRank, 0, 7)];
        }

        bool connected = false;
        Bitboard supportingPawns = ownPawns;
        while (supportingPawns != 0) {
            const Square other = static_cast<Square>(std::countr_zero(supportingPawns));
            supportingPawns &= supportingPawns - 1;
            if (other != pawn && fileDistance(pawn, other) == 1 &&
                std::abs(rankOf(pawn) - rankOf(other)) <= 1) {
                connected = other > pawn;
                if (connected) break;
            }
        }
        if (connected) {
            score += weights.connectedPawnBonus;
        }

        bool hasSupport = false;
        Bitboard adjacentPawns = ownPawns;
        while (adjacentPawns != 0) {
            const Square other = static_cast<Square>(std::countr_zero(adjacentPawns));
            adjacentPawns &= adjacentPawns - 1;
            if (other != pawn && fileDistance(pawn, other) == 1 && isBehindOrLevel(color, pawn, other)) {
                hasSupport = true;
                break;
            }
        }
        const int forwardRank = color == Color::White ? rankOf(pawn) + 1 : rankOf(pawn) - 1;
        const bool blocked = forwardRank >= 0 && forwardRank < 8 &&
                             board.pieceAt(makeSquare(file, forwardRank)) != Piece::None;
        if (hasAdjacentFile && !hasSupport && blocked) {
            score -= weights.backwardPawnPenalty;
        }
    }

    return score;
}

} // namespace

int evaluatePawnStructure(const Board& board, Color perspective,
                          const EvaluationWeights& weights) noexcept {
    const int score = scoreForColor(board, Color::White, weights) -
                      scoreForColor(board, Color::Black, weights);
    return perspective == Color::White ? score : -score;
}

} // namespace chesslab
