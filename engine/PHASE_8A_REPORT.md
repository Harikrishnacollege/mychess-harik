# ChessLab Phase 8A Report

Date: 2026-12-13

## Summary

Phase 8A adds iterative deepening and basic time management while preserving the existing fixed-depth search mode, Alpha-Beta behavior, evaluation weights, move generation, and React frontend.

The timed search starts at depth 1 and keeps the best move and score from the deepest fully completed iteration. If the next iteration is interrupted by a time limit, node limit, or cancellation flag, its partial result is discarded. A legal root move is returned as a safe fallback when iterative search is interrupted before depth 1 completes.

## Files created and modified

Modified:

- `engine/include/search/search_config.hpp` — added iterative-deepening and millisecond time-limit settings.
- `engine/include/search/search_result.hpp` — added explicit termination reasons.
- `engine/src/search/search.cpp` — added iterative root iterations, periodic `steady_clock` checks, fallback handling, progress output, and final termination reporting.
- `engine/src/main.cpp` — added `--search-time` and `--search-time-fen` CLI modes.
- `engine/tests/search_tests.cpp` — added iterative, timeout, cancellation, fallback, terminal-position, statistics, and restoration tests.
- `engine/README.md` — documented the new search modes and CLI commands.

No new engine algorithm, move-ordering heuristic, evaluation weight, frontend component, UCI protocol, transposition table, or quiescence search was added.

## Architecture and behavior

`SearchConfig` now contains:

```cpp
bool iterativeDeepening{false};
std::int64_t timeLimitMilliseconds{0};
```

A non-positive time limit is treated as disabled. The original fixed-depth mode remains the default when `iterativeDeepening` is false and the time limit is zero.

Iterative mode is selected when either `iterativeDeepening` is true or the time limit is positive. It searches depth 1 through `maxDepth`. Each completed iteration updates `SearchResult`; an interrupted iteration does not. Time checks use `std::chrono::steady_clock` and are throttled during recursive search, with forced checks at root move boundaries to improve responsiveness without reading the clock at every node.

`SearchTerminationReason` reports:

- `completed`
- `time-limit`
- `node-limit`
- `cancelled`

Search statistics remain cumulative across iterative-deepening passes. `SearchResult` still does not store a principal variation, as required by the phase scope.

## CLI

Starting position with a five-second limit:

```powershell
.\engine\build\Debug\chess_engine_cli.exe --search-time 5000
```

Custom FEN with a five-second limit:

```powershell
.\engine\build\Debug\chess_engine_cli.exe --search-time-fen "<FEN>" 5000
```

The CLI prints a line after each completed depth and a final line containing completed depth, best move, score, nodes, duration, NPS, and termination reason.

## Performance benchmark

Scores are from the root side-to-move perspective. Both benchmark positions have White to move, so positive scores favor White. Timed searches were run in the Debug build on the current environment.

| Position | Time limit | Completed depth | Best move | Score | Nodes | NPS | Duration ms | Termination |
|---|---:|---:|---|---:|---:|---:|---:|---|
| Starting position | 1,000 ms | 3 | `b1c3` | 77 | 7,939 | 7,827 | 1,014.32 | time-limit |
| Starting position | 3,000 ms | 3 | `b1c3` | 77 | 23,981 | 7,989 | 3,001.86 | time-limit |
| Starting position | 5,000 ms | 4 | `b1c3` | 0 | 45,060 | 8,977 | 5,019.33 | time-limit |
| Balanced middlegame | 1,000 ms | 3 | `b1c3` | 512 | 7,868 | 7,586 | 1,037.12 | time-limit |
| Balanced middlegame | 3,000 ms | 3 | `b1c3` | 512 | 20,572 | 6,783 | 3,032.69 | time-limit |
| Balanced middlegame | 5,000 ms | 3 | `b1c3` | 512 | 33,614 | 6,702 | 5,015.22 | time-limit |

The small overrun beyond the requested limit comes from periodic clock checks and completing the current node/leaf operation before returning. No timed search exceeded the limit by more than approximately 38 ms in this run.

### Comparison with the previous fixed-depth audit

The previous audit recorded these fixed-depth results:

| Position | Mode | Depth | Best move | Nodes | NPS | Duration ms |
|---|---|---:|---|---:|---:|---:|
| Starting position | Fixed | 3 | `b1c3` | 3,572 | 9,011 | 396 |
| Starting position | Fixed | 4 | `b1c3` | 30,957 | 9,130 | 3,391 |
| Starting position | Fixed | 5 | `e2e3` | 380,576 | 8,280 | 45,962 |
| Balanced middlegame | Fixed | 3 | `b1c3` | 4,755 | 7,183 | 662 |
| Balanced middlegame | Fixed | 4 | `b1c3` | 54,960 | 6,364 | 8,637 |
| Balanced middlegame | Fixed | 5 | `b1c3` | 555,752 | 7,411 | 74,991 |

Iterative mode provides useful intermediate results and avoids returning an incomplete depth. It does not make the underlying search faster; because there are no transposition tables or other reuse mechanisms, earlier completed depths add work to the total node count.

## Tests

New tests cover:

1. Completing all requested iterative depths with sufficient time.
2. Legal best moves.
3. Preservation of the last completed iteration after deterministic node-limit interruption.
4. Legal fallback under a very short time limit.
5. Node-limit behavior.
6. Cancellation behavior.
7. Checkmate and stalemate handling.
8. Board restoration.
9. Existing fixed-depth search behavior.
10. Statistics and progress-output consistency.
11. Non-positive time-limit safety.

Validation commands:

```powershell
cmake --build engine/build --config Debug --parallel
ctest --test-dir engine/build -C Debug --output-on-failure
npm run build
```

Final validation results:

- C++ build: passed.
- GoogleTest/CTest: 81/81 tests passed.
- React production build: passed.
- Existing fixed-depth SearchTests: passed.
- Board state was restored after fixed-depth and iterative searches in tests.

## Limitations and known issues

- No principal variation storage was added.
- No move-ordering improvements, quiescence search, transposition table, Zobrist hashing, or UCI were added.
- Time checks are periodic, so exact wall-clock termination is approximate.
- Iterative deepening repeats work at each depth because this phase intentionally adds no caching.
- A positive time limit automatically selects iterative mode; zero or negative values disable time limiting. The CLI rejects non-positive values instead of starting an unbounded timed command.

## Confirmation

The existing fixed-depth search remains available, the evaluation and weights are unchanged, all existing tests pass, and the React frontend was not modified.
