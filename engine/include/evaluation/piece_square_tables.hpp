#pragma once

#include <array>

namespace chesslab::evaluation {

using PstTable = std::array<int, 64>;

extern const PstTable PawnTable;
extern const PstTable KnightTable;
extern const PstTable BishopTable;
extern const PstTable RookTable;
extern const PstTable QueenTable;
extern const PstTable KingOpeningTable;
extern const PstTable KingEndgameTable;

} // namespace chesslab::evaluation
