#include "movegen/legal.hpp"

#include "movegen/attacks.hpp"
#include "movegen/movegen.hpp"
#include "utils/square.hpp"

#include <bit>

namespace chesslab {
namespace {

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

Color oppositeColor(Color color) noexcept {
    return color == Color::White ? Color::Black : Color::White;
}

std::optional<Square> findKing(const Board& board, Color color) noexcept {
    Bitboard kings = board.pieceBitboard(pieceFor(color, PieceType::King));
    if (kings == 0) {
        return std::nullopt;
    }
    return static_cast<Square>(std::countr_zero(kings));
}

bool sameColorSquare(Square lhs, Square rhs) noexcept {
    return ((fileOf(lhs) + rankOf(lhs)) & 1) == ((fileOf(rhs) + rankOf(rhs)) & 1);
}

} // namespace

bool isSquareAttacked(const Board& board, Square square, Color attacker) noexcept {
    if (!isValidSquare(square)) {
        return false;
    }

    const Bitboard target = bitAt(square);
    const Bitboard occupancy = board.occupancy();

    Bitboard pawns = board.pieceBitboard(pieceFor(attacker, PieceType::Pawn));
    while (pawns != 0) {
        const Square source = static_cast<Square>(std::countr_zero(pawns));
        pawns &= pawns - 1;
        if ((pawnAttacks(attacker, source) & target) != 0) {
            return true;
        }
    }

    if ((knightAttacks(square) & board.pieceBitboard(pieceFor(attacker, PieceType::Knight))) != 0) {
        return true;
    }
    if ((kingAttacks(square) & board.pieceBitboard(pieceFor(attacker, PieceType::King))) != 0) {
        return true;
    }

    const Bitboard bishopsAndQueens = board.pieceBitboard(pieceFor(attacker, PieceType::Bishop)) |
                                      board.pieceBitboard(pieceFor(attacker, PieceType::Queen));
    if ((bishopAttacks(square, occupancy) & bishopsAndQueens) != 0) {
        return true;
    }

    const Bitboard rooksAndQueens = board.pieceBitboard(pieceFor(attacker, PieceType::Rook)) |
                                    board.pieceBitboard(pieceFor(attacker, PieceType::Queen));
    return (rookAttacks(square, occupancy) & rooksAndQueens) != 0;
}

bool isInCheck(const Board& board, Color color) noexcept {
    const auto kingSquare = findKing(board, color);
    return kingSquare.has_value() && isSquareAttacked(board, *kingSquare, oppositeColor(color));
}

std::vector<Move> generateLegalMoves(const Board& board) {
    const Color movingColor = board.sideToMove();
    const Color opposingColor = oppositeColor(movingColor);
    const auto pseudoLegalMoves = generatePseudoLegalMoves(board);
    std::vector<Move> legalMoves;
    legalMoves.reserve(pseudoLegalMoves.size());
    Board temporary = board;

    for (const Move& move : pseudoLegalMoves) {
        if (move.capturedPiece == pieceFor(opposingColor, PieceType::King)) {
            continue;
        }

        if (hasMoveFlag(move.flags, MoveFlag::KingSideCastle) || hasMoveFlag(move.flags, MoveFlag::QueenSideCastle)) {
            if (isInCheck(board, movingColor)) {
                continue;
            }
            const Square transitSquare = makeSquare((fileOf(move.from) + fileOf(move.to)) / 2, rankOf(move.from));
            Board transit = board;
            const Move transitMove{move.from, transitSquare, move.movingPiece, Piece::None, Piece::None, MoveFlag::Normal};
            UndoState transitUndo;
            transit.makeMove(transitMove, transitUndo);
            if (isInCheck(transit, movingColor)) {
                continue;
            }
        }

        UndoState undoState;
        temporary.makeMove(move, undoState);
        const bool kingIsSafe = !isInCheck(temporary, movingColor);
        temporary.undoMove(undoState);
        if (kingIsSafe) {
            legalMoves.push_back(move);
        }
    }
    return legalMoves;
}

bool isCheckmate(const Board& board) {
    return isInCheck(board, board.sideToMove()) && generateLegalMoves(board).empty();
}

bool isStalemate(const Board& board) {
    return !isInCheck(board, board.sideToMove()) && generateLegalMoves(board).empty();
}

bool isInsufficientMaterial(const Board& board) noexcept {
    if (board.pieceBitboard(Piece::WhitePawn) != 0 || board.pieceBitboard(Piece::BlackPawn) != 0 ||
        board.pieceBitboard(Piece::WhiteRook) != 0 || board.pieceBitboard(Piece::BlackRook) != 0 ||
        board.pieceBitboard(Piece::WhiteQueen) != 0 || board.pieceBitboard(Piece::BlackQueen) != 0) {
        return false;
    }

    const Bitboard bishops = board.pieceBitboard(Piece::WhiteBishop) | board.pieceBitboard(Piece::BlackBishop);
    const Bitboard knights = board.pieceBitboard(Piece::WhiteKnight) | board.pieceBitboard(Piece::BlackKnight);
    const int bishopCount = std::popcount(bishops);
    const int knightCount = std::popcount(knights);
    const int minorCount = bishopCount + knightCount;

    if (minorCount <= 1) {
        return true;
    }
    if (minorCount != 2 || knightCount != 0) {
        return false;
    }

    Bitboard bishopBits = bishops;
    const Square firstBishop = static_cast<Square>(std::countr_zero(bishopBits));
    bishopBits &= bishopBits - 1;
    const Square secondBishop = static_cast<Square>(std::countr_zero(bishopBits));
    return sameColorSquare(firstBishop, secondBishop);
}

bool isFiftyMoveRule(const Board& board) noexcept {
    return board.halfmoveClock() >= 100;
}

bool isThreefoldRepetition(const Board& board) noexcept {
    return board.isThreefoldRepetition();
}

bool isDraw(const Board& board) noexcept {
    return isStalemate(board) || isInsufficientMaterial(board) || isFiftyMoveRule(board) || isThreefoldRepetition(board);
}

} // namespace chesslab
