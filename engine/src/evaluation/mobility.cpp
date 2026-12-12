#include "evaluation/mobility.hpp"

#include "movegen/attacks.hpp"
#include "movegen/legal.hpp"
#include "utils/square.hpp"

#include <bit>

namespace chesslab {
namespace {

Color oppositeColor(Color color) noexcept {
    return color == Color::White ? Color::Black : Color::White;
}

Piece pieceFor(Color color, PieceType type) noexcept {
    if (color == Color::White) {
        switch (type) {
        case PieceType::Knight: return Piece::WhiteKnight;
        case PieceType::Bishop: return Piece::WhiteBishop;
        case PieceType::Rook: return Piece::WhiteRook;
        case PieceType::Queen: return Piece::WhiteQueen;
        default: return Piece::None;
        }
    }
    switch (type) {
    case PieceType::Knight: return Piece::BlackKnight;
    case PieceType::Bishop: return Piece::BlackBishop;
    case PieceType::Rook: return Piece::BlackRook;
    case PieceType::Queen: return Piece::BlackQueen;
    default: return Piece::None;
    }
}

template <typename Callback>
void forEachSquare(Bitboard bitboard, Callback&& callback) noexcept {
    while (bitboard != 0) {
        const Square square = static_cast<Square>(std::countr_zero(bitboard));
        bitboard &= bitboard - 1;
        callback(square);
    }
}

int mobilityForColor(const Board& board, Color color, const EvaluationWeights& weights) noexcept {
    const Color enemy = oppositeColor(color);
    const Bitboard friendly = color == Color::White ? board.whiteOccupancy() : board.blackOccupancy();
    int score = 0;

    const auto countTargets = [&](PieceType type, auto attackFunction, int weight) {
        Bitboard pieces = board.pieceBitboard(pieceFor(color, type));
        forEachSquare(pieces, [&](Square from) {
            Bitboard targets = attackFunction(from, board.occupancy()) & ~friendly;
            int usefulSquares = 0;
            forEachSquare(targets, [&](Square target) {
                if (!isSquareAttacked(board, target, enemy)) {
                    ++usefulSquares;
                }
            });
            score += usefulSquares * weight;
        });
    };

    Bitboard knights = board.pieceBitboard(pieceFor(color, PieceType::Knight));
    forEachSquare(knights, [&](Square from) {
        Bitboard targets = knightAttacks(from) & ~friendly;
        int usefulSquares = 0;
        forEachSquare(targets, [&](Square target) {
            if (!isSquareAttacked(board, target, enemy)) ++usefulSquares;
        });
        score += usefulSquares * weights.knightMobility;
        const int rank = color == Color::White ? rankOf(from) : 7 - rankOf(from);
        if (rank >= 2) score += weights.minorDevelopment;
    });

    Bitboard bishops = board.pieceBitboard(pieceFor(color, PieceType::Bishop));
    forEachSquare(bishops, [&](Square from) {
        Bitboard targets = bishopAttacks(from, board.occupancy()) & ~friendly;
        int usefulSquares = 0;
        forEachSquare(targets, [&](Square target) {
            if (!isSquareAttacked(board, target, enemy)) ++usefulSquares;
        });
        score += usefulSquares * weights.bishopMobility;
        const int rank = color == Color::White ? rankOf(from) : 7 - rankOf(from);
        if (rank >= 1) score += weights.minorDevelopment;
    });

    countTargets(PieceType::Rook, [](Square square, Bitboard occupancy) { return rookAttacks(square, occupancy); }, weights.rookMobility);
    countTargets(PieceType::Queen, [](Square square, Bitboard occupancy) { return queenAttacks(square, occupancy); }, weights.queenMobility);
    return score;
}

int centreForColor(const Board& board, Color color, const EvaluationWeights& weights) noexcept {
    constexpr Square centreSquares[] = {
        makeSquare(3, 3), makeSquare(4, 3), makeSquare(3, 4), makeSquare(4, 4),
    };
    int score = 0;
    for (const Square square : centreSquares) {
        const Piece occupant = board.pieceAt(square);
        if ((color == Color::White && isWhitePiece(occupant)) || (color == Color::Black && isBlackPiece(occupant))) {
            score += weights.centreOccupancy;
        }
        if (isSquareAttacked(board, square, color)) {
            score += weights.centreAttack;
        }
    }
    return score;
}

} // namespace

int evaluateMobility(const Board& board, Color perspective, const EvaluationWeights& weights) noexcept {
    const int white = mobilityForColor(board, Color::White, weights);
    const int black = mobilityForColor(board, Color::Black, weights);
    const int score = white - black;
    return perspective == Color::White ? score : -score;
}

int evaluateCentreControl(const Board& board, Color perspective, const EvaluationWeights& weights) noexcept {
    const int score = centreForColor(board, Color::White, weights) - centreForColor(board, Color::Black, weights);
    return perspective == Color::White ? score : -score;
}

} // namespace chesslab
