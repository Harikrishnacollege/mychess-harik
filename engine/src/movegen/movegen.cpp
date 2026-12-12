#include "movegen/movegen.hpp"

#include "movegen/attacks.hpp"
#include "utils/square.hpp"

#include <bit>

namespace chesslab {
namespace {

constexpr Square WhiteKingSquare = makeSquare(4, 0);
constexpr Square WhiteQueenRookSquare = makeSquare(0, 0);
constexpr Square WhiteKingRookSquare = makeSquare(7, 0);
constexpr Square BlackKingSquare = makeSquare(4, 7);
constexpr Square BlackQueenRookSquare = makeSquare(0, 7);
constexpr Square BlackKingRookSquare = makeSquare(7, 7);

Piece pieceFor(Color color, PieceType type) noexcept {
    if (color == Color::White) {
        switch (type) {
        case PieceType::Pawn: return Piece::WhitePawn;
        case PieceType::Knight: return Piece::WhiteKnight;
        case PieceType::Bishop: return Piece::WhiteBishop;
        case PieceType::Rook: return Piece::WhiteRook;
        case PieceType::Queen: return Piece::WhiteQueen;
        case PieceType::King: return Piece::WhiteKing;
        case PieceType::None: return Piece::None;
        }
    } else {
        switch (type) {
        case PieceType::Pawn: return Piece::BlackPawn;
        case PieceType::Knight: return Piece::BlackKnight;
        case PieceType::Bishop: return Piece::BlackBishop;
        case PieceType::Rook: return Piece::BlackRook;
        case PieceType::Queen: return Piece::BlackQueen;
        case PieceType::King: return Piece::BlackKing;
        case PieceType::None: return Piece::None;
        }
    }
    return Piece::None;
}

Piece opponentPiece(Color color, PieceType type) noexcept {
    return pieceFor(color == Color::White ? Color::Black : Color::White, type);
}

bool isWhiteTurn(Color color) noexcept {
    return color == Color::White;
}

bool isPromotionRank(Color color, Square square) noexcept {
    return isWhiteTurn(color) ? rankOf(square) == 7 : rankOf(square) == 0;
}

bool isStartingPawnRank(Color color, Square square) noexcept {
    return isWhiteTurn(color) ? rankOf(square) == 1 : rankOf(square) == 6;
}

int pawnDirection(Color color) noexcept {
    return isWhiteTurn(color) ? 1 : -1;
}

template <typename Callback>
void forEachSquare(Bitboard bitboard, Callback&& callback) {
    while (bitboard != 0) {
        const auto square = static_cast<Square>(std::countr_zero(bitboard));
        bitboard &= bitboard - 1;
        callback(square);
    }
}

void appendMove(std::vector<Move>& moves, Square from, Square to, Piece movingPiece,
                Piece capturedPiece = Piece::None, MoveFlag extraFlags = MoveFlag::Normal,
                Piece promotionPiece = Piece::None) {
    MoveFlag flags = extraFlags;
    if (capturedPiece != Piece::None) {
        flags |= MoveFlag::Capture;
    }
    moves.push_back(Move{from, to, movingPiece, capturedPiece, promotionPiece, flags});
}

void appendPromotionMoves(std::vector<Move>& moves, Square from, Square to, Color color,
                          Piece capturedPiece = Piece::None) {
    constexpr PieceType promotionTypes[] = {
        PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight,
    };
    const Piece pawn = pieceFor(color, PieceType::Pawn);
    for (const PieceType type : promotionTypes) {
        appendMove(moves, from, to, pawn, capturedPiece, MoveFlag::Promotion, pieceFor(color, type));
    }
}

void generatePawnMoves(const Board& board, Color color, std::vector<Move>& moves) {
    const Piece pawn = pieceFor(color, PieceType::Pawn);
    const Piece opposingPawn = opponentPiece(color, PieceType::Pawn);
    const Bitboard pawns = board.pieceBitboard(pawn);
    const int direction = pawnDirection(color);

    forEachSquare(pawns, [&](Square from) {
        const int fromFile = fileOf(from);
        const int fromRank = rankOf(from);
        const int forwardRank = fromRank + direction;
        if (forwardRank >= 0 && forwardRank < BoardWidth) {
            const Square forward = makeSquare(fromFile, forwardRank);
            if (board.pieceAt(forward) == Piece::None) {
                if (isPromotionRank(color, forward)) {
                    appendPromotionMoves(moves, from, forward, color);
                } else {
                    appendMove(moves, from, forward, pawn);
                    if (isStartingPawnRank(color, from)) {
                        const int doubleRank = fromRank + 2 * direction;
                        const Square doubleForward = makeSquare(fromFile, doubleRank);
                        if (board.pieceAt(doubleForward) == Piece::None) {
                            appendMove(moves, from, doubleForward, pawn, Piece::None, MoveFlag::DoublePawnPush);
                        }
                    }
                }
            }
        }

        Bitboard captures = pawnAttacks(color, from) & board.occupancy();
        const Bitboard friendly = color == Color::White ? board.whiteOccupancy() : board.blackOccupancy();
        captures &= ~friendly;
        forEachSquare(captures, [&](Square target) {
            const Piece capturedPiece = board.pieceAt(target);
            if (isPromotionRank(color, target)) {
                appendPromotionMoves(moves, from, target, color, capturedPiece);
            } else {
                appendMove(moves, from, target, pawn, capturedPiece);
            }
        });

        if (board.enPassantSquare().has_value()) {
            const Square target = *board.enPassantSquare();
            const int capturedRank = rankOf(target) - direction;
            if ((pawnAttacks(color, from) & bitAt(target)) != 0 && capturedRank >= 0 && capturedRank < BoardWidth) {
                const Square capturedSquare = makeSquare(fileOf(target), capturedRank);
                if (board.pieceAt(target) == Piece::None && board.pieceAt(capturedSquare) == opposingPawn) {
                    appendMove(moves, from, target, pawn, opposingPawn, MoveFlag::EnPassant);
                }
            }
        }
    });
}

void generateLeaperMoves(const Board& board, Color color, PieceType type, Bitboard (*attackMask)(Square) noexcept,
                         std::vector<Move>& moves) {
    const Piece movingPiece = pieceFor(color, type);
    const Bitboard friendly = color == Color::White ? board.whiteOccupancy() : board.blackOccupancy();
    Bitboard pieces = board.pieceBitboard(movingPiece);
    forEachSquare(pieces, [&](Square from) {
        Bitboard targets = attackMask(from) & ~friendly;
        forEachSquare(targets, [&](Square target) {
            appendMove(moves, from, target, movingPiece, board.pieceAt(target));
        });
    });
}

void generateSlidingMoves(const Board& board, Color color, PieceType type,
                          Bitboard (*attackMask)(Square, Bitboard) noexcept, std::vector<Move>& moves) {
    const Piece movingPiece = pieceFor(color, type);
    const Bitboard friendly = color == Color::White ? board.whiteOccupancy() : board.blackOccupancy();
    Bitboard pieces = board.pieceBitboard(movingPiece);
    forEachSquare(pieces, [&](Square from) {
        const Bitboard targets = attackMask(from, board.occupancy()) & ~friendly;
        forEachSquare(targets, [&](Square target) {
            appendMove(moves, from, target, movingPiece, board.pieceAt(target));
        });
    });
}

void generateCastlingMoves(const Board& board, Color color, std::vector<Move>& moves) {
    const Piece king = pieceFor(color, PieceType::King);
    const Piece rook = pieceFor(color, PieceType::Rook);
    const Square kingSquare = color == Color::White ? WhiteKingSquare : BlackKingSquare;
    const Square queenRookSquare = color == Color::White ? WhiteQueenRookSquare : BlackQueenRookSquare;
    const Square kingRookSquare = color == Color::White ? WhiteKingRookSquare : BlackKingRookSquare;
    const Square kingSideF = makeSquare(5, color == Color::White ? 0 : 7);
    const Square kingSideG = makeSquare(6, color == Color::White ? 0 : 7);
    const Square queenSideB = makeSquare(1, color == Color::White ? 0 : 7);
    const Square queenSideC = makeSquare(2, color == Color::White ? 0 : 7);
    const Square queenSideD = makeSquare(3, color == Color::White ? 0 : 7);

    if (board.pieceAt(kingSquare) != king) {
        return;
    }

    const CastlingRights kingSide = color == Color::White ? CastlingRights::WhiteKingSide : CastlingRights::BlackKingSide;
    const CastlingRights queenSide = color == Color::White ? CastlingRights::WhiteQueenSide : CastlingRights::BlackQueenSide;

    if (hasCastlingRight(board.castlingRights(), kingSide) &&
        board.pieceAt(kingRookSquare) == rook &&
        board.pieceAt(kingSideF) == Piece::None && board.pieceAt(kingSideG) == Piece::None) {
        appendMove(moves, kingSquare, kingSideG, king, Piece::None, MoveFlag::KingSideCastle);
    }

    if (hasCastlingRight(board.castlingRights(), queenSide) &&
        board.pieceAt(queenRookSquare) == rook &&
        board.pieceAt(queenSideB) == Piece::None && board.pieceAt(queenSideC) == Piece::None &&
        board.pieceAt(queenSideD) == Piece::None) {
        appendMove(moves, kingSquare, queenSideC, king, Piece::None, MoveFlag::QueenSideCastle);
    }
}

void generateKingMoves(const Board& board, Color color, std::vector<Move>& moves) {
    generateLeaperMoves(board, color, PieceType::King, kingAttacks, moves);
    generateCastlingMoves(board, color, moves);
}

} // namespace

std::vector<Move> generatePseudoLegalMoves(const Board& board) {
    const Color color = board.sideToMove();
    std::vector<Move> moves;
    moves.reserve(64);

    generatePawnMoves(board, color, moves);
    generateLeaperMoves(board, color, PieceType::Knight, knightAttacks, moves);
    generateSlidingMoves(board, color, PieceType::Bishop, bishopAttacks, moves);
    generateSlidingMoves(board, color, PieceType::Rook, rookAttacks, moves);
    generateSlidingMoves(board, color, PieceType::Queen, queenAttacks, moves);
    generateKingMoves(board, color, moves);
    return moves;
}

} // namespace chesslab
