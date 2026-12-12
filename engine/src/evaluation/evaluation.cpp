#include "evaluation/evaluation.hpp"

#include "evaluation/mobility.hpp"
#include "evaluation/king_safety.hpp"
#include "evaluation/pawn_structure.hpp"
#include "evaluation/piece_square_tables.hpp"
#include "evaluation/positional_bonuses.hpp"

#include <algorithm>
#include <bit>

namespace chesslab {
namespace {

int pieceValue(PieceType type) noexcept {
    switch (type) {
    case PieceType::Pawn: return 100;
    case PieceType::Knight: return 320;
    case PieceType::Bishop: return 330;
    case PieceType::Rook: return 500;
    case PieceType::Queen: return 900;
    case PieceType::King:
    case PieceType::None:
        return 0;
    }
    return 0;
}

int phaseUnits(const Board& board) noexcept {
    const int knights = std::popcount(board.pieceBitboard(Piece::WhiteKnight) |
                                      board.pieceBitboard(Piece::BlackKnight));
    const int bishops = std::popcount(board.pieceBitboard(Piece::WhiteBishop) |
                                      board.pieceBitboard(Piece::BlackBishop));
    const int rooks = std::popcount(board.pieceBitboard(Piece::WhiteRook) |
                                    board.pieceBitboard(Piece::BlackRook));
    const int queens = std::popcount(board.pieceBitboard(Piece::WhiteQueen) |
                                     board.pieceBitboard(Piece::BlackQueen));
    return std::min(24, knights + bishops + 2 * rooks + 4 * queens);
}

int kingTableValue(const Board& board, Square square) noexcept {
    const int phase = gamePhase(board);
    const int opening = evaluation::KingOpeningTable[square];
    const int endgame = evaluation::KingEndgameTable[square];
    return (opening * phase + endgame * (24 - phase)) / 24;
}

int tableValue(const Board& board, Piece piece, Square square) noexcept {
    const Square whitePerspectiveSquare = isWhitePiece(piece) ? square : static_cast<Square>(square ^ 56U);
    switch (pieceType(piece)) {
    case PieceType::Pawn: return evaluation::PawnTable[whitePerspectiveSquare];
    case PieceType::Knight: return evaluation::KnightTable[whitePerspectiveSquare];
    case PieceType::Bishop: return evaluation::BishopTable[whitePerspectiveSquare];
    case PieceType::Rook: return evaluation::RookTable[whitePerspectiveSquare];
    case PieceType::Queen: return evaluation::QueenTable[whitePerspectiveSquare];
    case PieceType::King: return kingTableValue(board, whitePerspectiveSquare);
    case PieceType::None: return 0;
    }
    return 0;
}

} // namespace

int evaluateMaterial(const Board& board, Color perspective) noexcept {
    return evaluatePosition(board, perspective).materialScore;
}

int gamePhase(const Board& board) noexcept {
    return phaseUnits(board);
}

EvaluationBreakdown evaluatePosition(const Board& board, Color perspective) noexcept {
    return evaluatePosition(board, perspective, EvaluationWeights{});
}

EvaluationBreakdown evaluatePosition(const Board& board, Color perspective,
                                     const EvaluationWeights& weights) noexcept {
    EvaluationBreakdown whitePerspective;
    constexpr Piece pieces[] = {
        Piece::WhitePawn, Piece::WhiteKnight, Piece::WhiteBishop,
        Piece::WhiteRook, Piece::WhiteQueen, Piece::WhiteKing,
        Piece::BlackPawn, Piece::BlackKnight, Piece::BlackBishop,
        Piece::BlackRook, Piece::BlackQueen, Piece::BlackKing,
    };

    for (const Piece piece : pieces) {
        Bitboard bitboard = board.pieceBitboard(piece);
        const int sign = isWhitePiece(piece) ? 1 : -1;
        const PieceType type = pieceType(piece);
        while (bitboard != 0) {
            const Square square = static_cast<Square>(std::countr_zero(bitboard));
            bitboard &= bitboard - 1;
            whitePerspective.materialScore += sign * pieceValue(type);
            const int positionalScore = sign * tableValue(board, piece, square);
            switch (type) {
            case PieceType::Pawn: whitePerspective.pawnPositionalScore += positionalScore; break;
            case PieceType::Knight: whitePerspective.knightPositionalScore += positionalScore; break;
            case PieceType::Bishop: whitePerspective.bishopPositionalScore += positionalScore; break;
            case PieceType::Rook: whitePerspective.rookPositionalScore += positionalScore; break;
            case PieceType::Queen: whitePerspective.queenPositionalScore += positionalScore; break;
            case PieceType::King: whitePerspective.kingPositionalScore += positionalScore; break;
            case PieceType::None: break;
            }
        }
    }

    whitePerspective.mobilityScore = evaluateMobility(board, Color::White, weights);
    whitePerspective.centreControlScore = evaluateCentreControl(board, Color::White, weights);
    whitePerspective.pawnStructureScore = evaluatePawnStructure(board, Color::White, weights);
    whitePerspective.kingSafetyScore = evaluateKingSafety(board, Color::White, weights);
    whitePerspective.bishopPairScore = evaluateBishopPair(board, Color::White, weights);
    whitePerspective.rookActivityScore = evaluateRookActivity(board, Color::White, weights);
    whitePerspective.totalScore = whitePerspective.materialScore +
                                  whitePerspective.pawnPositionalScore +
                                  whitePerspective.knightPositionalScore +
                                  whitePerspective.bishopPositionalScore +
                                  whitePerspective.rookPositionalScore +
                                  whitePerspective.queenPositionalScore +
                                  whitePerspective.kingPositionalScore +
                                  whitePerspective.mobilityScore +
                                  whitePerspective.centreControlScore +
                                  whitePerspective.pawnStructureScore +
                                  whitePerspective.kingSafetyScore +
                                  whitePerspective.bishopPairScore +
                                  whitePerspective.rookActivityScore;
    if (perspective == Color::White) {
        return whitePerspective;
    }

    whitePerspective.materialScore = -whitePerspective.materialScore;
    whitePerspective.pawnPositionalScore = -whitePerspective.pawnPositionalScore;
    whitePerspective.knightPositionalScore = -whitePerspective.knightPositionalScore;
    whitePerspective.bishopPositionalScore = -whitePerspective.bishopPositionalScore;
    whitePerspective.rookPositionalScore = -whitePerspective.rookPositionalScore;
    whitePerspective.queenPositionalScore = -whitePerspective.queenPositionalScore;
    whitePerspective.kingPositionalScore = -whitePerspective.kingPositionalScore;
    whitePerspective.mobilityScore = -whitePerspective.mobilityScore;
    whitePerspective.centreControlScore = -whitePerspective.centreControlScore;
    whitePerspective.pawnStructureScore = -whitePerspective.pawnStructureScore;
    whitePerspective.kingSafetyScore = -whitePerspective.kingSafetyScore;
    whitePerspective.bishopPairScore = -whitePerspective.bishopPairScore;
    whitePerspective.rookActivityScore = -whitePerspective.rookActivityScore;
    whitePerspective.totalScore = -whitePerspective.totalScore;
    return whitePerspective;
}

} // namespace chesslab
