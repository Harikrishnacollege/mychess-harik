#include "movegen/attacks.hpp"

#include "utils/square.hpp"

namespace chesslab {
namespace {

Bitboard slidingAttacks(Square square, Bitboard occupancy, const int (&directions)[4][2]) noexcept {
    Bitboard attacks = 0;
    const int startFile = fileOf(square);
    const int startRank = rankOf(square);

    for (const auto& direction : directions) {
        int file = startFile + direction[0];
        int rank = startRank + direction[1];
        while (file >= 0 && file < BoardWidth && rank >= 0 && rank < BoardWidth) {
            const Square target = makeSquare(file, rank);
            attacks |= bitAt(target);
            if ((occupancy & bitAt(target)) != 0) {
                break;
            }
            file += direction[0];
            rank += direction[1];
        }
    }
    return attacks;
}

} // namespace

Bitboard pawnAttacks(Color color, Square square) noexcept {
    if (!isValidSquare(square)) {
        return 0;
    }

    constexpr int pawnFiles[] = {-1, 1};
    const int file = fileOf(square);
    const int rank = rankOf(square);
    const int rankDelta = color == Color::White ? 1 : -1;
    Bitboard attacks = 0;

    for (const int fileDelta : pawnFiles) {
        const int targetFile = file + fileDelta;
        const int targetRank = rank + rankDelta;
        if (targetFile >= 0 && targetFile < BoardWidth && targetRank >= 0 && targetRank < BoardWidth) {
            attacks |= bitAt(makeSquare(targetFile, targetRank));
        }
    }
    return attacks;
}

Bitboard knightAttacks(Square square) noexcept {
    if (!isValidSquare(square)) {
        return 0;
    }

    constexpr int jumps[][2] = {
        {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
        {1, -2},  {1, 2},  {2, -1},  {2, 1},
    };
    const int file = fileOf(square);
    const int rank = rankOf(square);
    Bitboard attacks = 0;

    for (const auto& jump : jumps) {
        const int targetFile = file + jump[0];
        const int targetRank = rank + jump[1];
        if (targetFile >= 0 && targetFile < BoardWidth && targetRank >= 0 && targetRank < BoardWidth) {
            attacks |= bitAt(makeSquare(targetFile, targetRank));
        }
    }
    return attacks;
}

Bitboard kingAttacks(Square square) noexcept {
    if (!isValidSquare(square)) {
        return 0;
    }

    const int file = fileOf(square);
    const int rank = rankOf(square);
    Bitboard attacks = 0;
    for (int fileDelta = -1; fileDelta <= 1; ++fileDelta) {
        for (int rankDelta = -1; rankDelta <= 1; ++rankDelta) {
            if (fileDelta == 0 && rankDelta == 0) {
                continue;
            }
            const int targetFile = file + fileDelta;
            const int targetRank = rank + rankDelta;
            if (targetFile >= 0 && targetFile < BoardWidth && targetRank >= 0 && targetRank < BoardWidth) {
                attacks |= bitAt(makeSquare(targetFile, targetRank));
            }
        }
    }
    return attacks;
}

Bitboard bishopAttacks(Square square, Bitboard occupancy) noexcept {
    constexpr int directions[][2] = {
        {-1, -1}, {-1, 1}, {1, -1}, {1, 1},
    };
    return isValidSquare(square) ? slidingAttacks(square, occupancy, directions) : 0;
}

Bitboard rookAttacks(Square square, Bitboard occupancy) noexcept {
    constexpr int directions[][2] = {
        {-1, 0}, {1, 0}, {0, -1}, {0, 1},
    };
    return isValidSquare(square) ? slidingAttacks(square, occupancy, directions) : 0;
}

Bitboard queenAttacks(Square square, Bitboard occupancy) noexcept {
    return bishopAttacks(square, occupancy) | rookAttacks(square, occupancy);
}

} // namespace chesslab
