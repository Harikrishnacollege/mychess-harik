#include "perft/perft.hpp"

#include "movegen/legal.hpp"
#include "utils/square.hpp"

namespace chesslab {

std::string moveToUci(const Move& move) {
    std::string result = squareToAlgebraic(move.from) + squareToAlgebraic(move.to);
    if (move.isPromotion()) {
        switch (pieceType(move.promotionPiece)) {
        case PieceType::Queen: result += 'q'; break;
        case PieceType::Rook: result += 'r'; break;
        case PieceType::Bishop: result += 'b'; break;
        case PieceType::Knight: result += 'n'; break;
        case PieceType::Pawn:
        case PieceType::King:
        case PieceType::None:
            break;
        }
    }
    return result;
}

std::uint64_t perft(Board& board, int depth) {
    if (depth <= 0) {
        return 1;
    }

    const auto moves = generateLegalMoves(board);
    std::uint64_t nodes = 0;
    for (const Move& move : moves) {
        UndoState undoState;
        board.makeMove(move, undoState);
        nodes += perft(board, depth - 1);
        board.undoMove(undoState);
    }
    return nodes;
}

std::vector<PerftEntry> perftDivide(Board& board, int depth) {
    std::vector<PerftEntry> divide;
    if (depth <= 0) {
        return divide;
    }

    const auto moves = generateLegalMoves(board);
    divide.reserve(moves.size());
    for (const Move& move : moves) {
        UndoState undoState;
        board.makeMove(move, undoState);
        divide.push_back(PerftEntry{moveToUci(move), perft(board, depth - 1)});
        board.undoMove(undoState);
    }
    return divide;
}

} // namespace chesslab
