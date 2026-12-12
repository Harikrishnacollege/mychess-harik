# ChessLab C++ Chess Engine Foundation

Phases 2-5 are a standalone C++20 board and chess-rules foundation. The engine is intentionally independent from the existing React frontend and does not contain search, evaluation, or UCI communication.

## Architecture

```text
engine/
├── include/
│   ├── board/board.hpp       Board state, FEN, occupancy, ASCII output
│   ├── core/types.hpp        Bitboards, colors, pieces, castling flags
│   ├── core/move.hpp         Move fields and move flags
│   ├── movegen/attacks.hpp   Pawn, leaper, and sliding attack helpers
│   ├── movegen/legal.hpp     Attack, check, and legal-move APIs
│   ├── movegen/movegen.hpp   Public pseudo-legal move-generation API
│   ├── perft/perft.hpp       Perft and perft-divide APIs
│   └── utils/square.hpp      a1 = 0 square helpers
├── src/
│   ├── board/board.cpp       FEN parsing/serialization and board utilities
│   ├── movegen/attacks.cpp   Bitboard attack generation
│   ├── movegen/legal.cpp     Attack detection and legal filtering
│   ├── movegen/movegen.cpp   Pseudo-legal moves and special moves
│   ├── perft/perft.cpp       Recursive legal perft and divide
│   ├── utils/square.cpp      Algebraic square conversion
│   └── main.cpp              Small starting-position CLI
├── tests/board_tests.cpp     Phase 2 GoogleTest coverage
├── tests/legal_tests.cpp     Phase 4 legality and make/undo coverage
├── tests/movegen_tests.cpp   Phase 3 move-generation coverage
├── tests/perft_tests.cpp     Phase 5 known-count coverage
└── CMakeLists.txt
```

The `Board` class stores twelve independent piece bitboards in a fixed array, then derives white occupancy, black occupancy, and combined occupancy. It also stores side to move, castling rights, en passant target, halfmove clock, and fullmove number.

`generatePseudoLegalMoves(const Board&)` reads the board without modifying it. It generates pawn, knight, bishop, rook, queen, and king movement, plus captures, double pawn pushes, en passant, castling with empty-square and piece/right checks, and all four promotion choices. It deliberately does not test whether either king is in check or exposed to check.

`generateLegalMoves(const Board&)` filters pseudo-legal moves by applying each move to a temporary board and checking the moving side's king. Castling additionally checks the current, transit, and destination king squares. `isSquareAttacked` is implemented independently from legal move generation so pinned pieces still count as attackers.

`Board::makeMove` and `Board::undoMove` update and restore the complete board state through `UndoState`, including special moves, castling rights, counters, en passant, and repetition history. `perft` uses the explicit `UndoState` overload to avoid copying the board at every recursive node.

FEN parsing is transactional: malformed input throws `std::invalid_argument` without partially updating an existing board.

## Build

From the repository root:

```powershell
cmake -S engine -B engine/build -DCHESSLAB_BUILD_TESTS=ON
cmake --build engine/build --config Debug --parallel
```

GoogleTest is found from the local CMake environment when available. Otherwise CMake FetchContent downloads GoogleTest during configuration.

## Run

```powershell
engine/build/Debug/chess_engine_cli.exe
ctest --test-dir engine/build -C Debug --output-on-failure
```

The known-count tests cover the standard starting position through depth 5 and the canonical Kiwipete position through depth 4:

```text
r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1
```

`perftDivide` returns UCI moves and per-root node counts whose sum equals `perft`.

On single-configuration generators, the executable and test paths may be directly under `engine/build/`.

## Known limitations

- No search, evaluation, or UCI protocol.
- No React integration or move application UI.
- The supplied Phase 4/5 text labels a non-canonical Kiwipete FEN as Kiwipete. The 48/2039/97862/4085603 expected counts correspond to the canonical Kiwipete FEN used in `tests/perft_tests.cpp`.
