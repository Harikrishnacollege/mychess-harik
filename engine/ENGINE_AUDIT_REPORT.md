# ChessLab Engine Strength Audit

Date: 2026-12-13

## A. Executive Summary

ChessLab's current engine is mechanically sound and consistently solves the deliberately forced tactical positions in this audit. It found the hanging-queen capture, mate in 1, mate in 2, winning capture, promotion, and knight fork at every tested depth.

The result is not evidence of strong general chess play. The engine has fixed-depth Negamax with Alpha-Beta pruning, but no iterative deepening, transposition table, quiescence search, or principal-variation reporting. Its selected opening move changed from `b1c3` at depths 3-4 to `e2e3` at depth 5. The balanced middlegame stayed on `b1c3`, but this was not compared against a reference engine. Overall, ChessLab is a correct research foundation with useful shallow tactical strength, not yet a strong standalone player.

Stockfish was checked in the project directory, standard Windows Program Files locations, and the command path. It was not available. No dependency was installed automatically.

## B. Benchmark Positions

Search scores are from the root side-to-move perspective: positive values favor the side to move, and negative values favor that side's opponent. All benchmark positions below have White to move, so positive scores favor White.

| Position | FEN | Expected move / alternatives | Objective verification |
|---|---|---|---|
| Starting position | `rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1` | `e2e4`, `d2d4`, `c2c4`, or `g1f3` | Opening choice is unverified without a reference engine |
| Hanging queen | `4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1` | `d1d5` captures the queen | Direct tactical capture; globally best move not reference-verified |
| Mate in 1 | `4k3/2K5/8/8/2B5/8/8/3Q4 w - - 0 1` | `d1d8#` | Verified by legal move/checkmate detection |
| Mate in 2 | `kbK5/pp6/1P6/8/8/8/8/R7 w - - 0 1` | `a1a6!` | Published composition; solution is `Ra6!` |
| Winning material | `4k3/8/8/8/8/8/4r3/3QK3 w - - 0 1` | `d1e2` or `e1e2`, both capture the rook | Direct tactical capture; no reference-engine comparison |
| Defensive check | `6k1/8/8/2b5/8/8/8/6K1 w - - 0 1` | Legal king escape/block, engine candidate `g1f1` | Defensive objective unverified |
| Passed pawn | `4k3/P7/8/8/8/8/8/4K3 w - - 0 1` | `a7a8q` | Immediate legal promotion; globally best choice not reference-verified |
| King-and-pawn endgame | `k7/8/8/8/8/8/4K1P1/8 w - - 0 1` | Centralize the king or advance the pawn | Unverified endgame choice |
| Knight fork | `q3k3/8/4N3/8/8/8/8/4K3 w - - 0 1` | `e6c7`, forking king and queen | Direct tactical fork |
| Balanced middlegame | `r1bqk2r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 2 4` | Developing moves such as `b1c3`, `c2c3`, or castling plans | Positional choice unverified |

The mate-in-2 position and `Ra6!` solution are documented in the published problem reference: [AJCC mock questions, Q4](https://static1.squarespace.com/static/678cce233b804b49d14f8300/t/696a152ec024583a9ae9584a/1768559918807/AJCC_2026_MOCK_QUESTIONS_AND_ANSWERS.pdf#page=5).

### Search results

`Stockfish` is `N/A` in every row because it was unavailable. Therefore the result column is deliberately `Unverified`; it does not imply that a ChessLab move is objectively best.

| Position | Depth | ChessLab best | Stockfish | Score | Nodes | NPS | Duration ms | Result |
|---|---:|---|---|---:|---:|---:|---:|---|
| Starting position | 3 | `b1c3` | N/A | 77 | 3,572 | 9,011 | 396 | Unverified |
| Hanging queen | 3 | `d1d5` | N/A | 562 | 761 | 14,614 | 52 | Unverified |
| Mate in 1 | 3 | `d1d8` | N/A | 29,999 | 1,489 | 21,517 | 69 | Unverified |
| Mate in 2 | 3 | `a1a6` | N/A | 29,997 | 386 | 16,178 | 24 | Unverified |
| Winning material | 3 | `e1e2` | N/A | 957 | 123 | 21,992 | 6 | Unverified |
| Defensive check | 3 | `g1f1` | N/A | 0 | 55 | 52,451 | 1 | Unverified |
| Passed pawn | 3 | `a7a8q` | N/A | 939 | 156 | 27,375 | 6 | Unverified |
| King-and-pawn endgame | 3 | `e2d3` | N/A | 192 | 165 | 35,600 | 5 | Unverified |
| Knight fork | 3 | `e6c7` | N/A | 0 | 377 | 13,591 | 28 | Unverified |
| Balanced middlegame | 3 | `b1c3` | N/A | 512 | 4,755 | 7,183 | 662 | Unverified |
| Starting position | 4 | `b1c3` | N/A | 0 | 30,957 | 9,130 | 3,391 | Unverified |
| Hanging queen | 4 | `d1d5` | N/A | 525 | 4,516 | 13,735 | 329 | Unverified |
| Mate in 1 | 4 | `d1d8` | N/A | 29,999 | 3,021 | 17,929 | 168 | Unverified |
| Mate in 2 | 4 | `a1a6` | N/A | 29,997 | 1,458 | 13,321 | 109 | Unverified |
| Winning material | 4 | `e1e2` | N/A | 935 | 345 | 9,687 | 36 | Unverified |
| Defensive check | 4 | `g1f1` | N/A | 0 | 307 | 41,462 | 7 | Unverified |
| Passed pawn | 4 | `a7a8q` | N/A | 922 | 452 | 9,210 | 49 | Unverified |
| King-and-pawn endgame | 4 | `e2d3` | N/A | 148 | 540 | 24,232 | 22 | Unverified |
| Knight fork | 4 | `e6c7` | N/A | 0 | 3,670 | 16,732 | 219 | Unverified |
| Balanced middlegame | 4 | `b1c3` | N/A | 247 | 54,960 | 6,364 | 8,637 | Unverified |
| Starting position | 5 | `e2e3` | N/A | 99 | 380,576 | 8,280 | 45,962 | Unverified |
| Hanging queen | 5 | `d1d5` | N/A | 556 | 27,832 | 13,088 | 2,127 | Unverified |
| Mate in 1 | 5 | `d1d8` | N/A | 29,999 | 53,024 | 19,505 | 2,719 | Unverified |
| Mate in 2 | 5 | `a1a6` | N/A | 29,997 | 10,250 | 19,346 | 530 | Unverified |
| Winning material | 5 | `e1e2` | N/A | 959 | 3,610 | 19,874 | 182 | Unverified |
| Defensive check | 5 | `g1f1` | N/A | 0 | 624 | 44,604 | 14 | Unverified |
| Passed pawn | 5 | `a7a8q` | N/A | 940 | 4,288 | 25,152 | 170 | Unverified |
| King-and-pawn endgame | 5 | `g2g4` | N/A | 163 | 3,003 | 21,435 | 140 | Unverified |
| Knight fork | 5 | `e6c7` | N/A | 0 | 10,737 | 14,033 | 765 | Unverified |
| Balanced middlegame | 5 | `b1c3` | N/A | 522 | 555,752 | 7,411 | 74,991 | Unverified |

No requested search stopped early: all 30 searches completed their requested depth.

## C. Tactical Performance

The engine solved the six clearly forcing tests at all three depths:

- `d1d5` captured the hanging queen at depths 3, 4, and 5.
- `d1d8` found the constructed mate in 1 and returned a mate score.
- `a1a6` found the published mate-in-2 key and returned a mate-distance score.
- `e1e2` captured the rook in the winning-material position. `d1e2` is also a direct capture and was documented as an acceptable alternative.
- `a7a8q` promoted immediately in the passed-pawn position.
- `e6c7` found the knight fork at every depth.

The defensive-check position produced the legal move `g1f1` consistently, but there was no reference engine or exhaustive endgame verification to classify that move as uniquely best. The king-and-pawn endgame changed from `e2d3` at depths 3-4 to `g2g4` at depth 5, showing that the audit position is sensitive to search depth and should not be treated as a solved endgame result.

## D. Search Performance

The engine used the existing fixed-depth Alpha-Beta search with the existing evaluation and weights. It does not report a principal variation; only the root best move and aggregate statistics are available.

Representative performance:

- Starting position: 3,572 nodes at depth 3, 30,957 at depth 4, and 380,576 at depth 5.
- Balanced middlegame: 4,755 nodes at depth 3, 54,960 at depth 4, and 555,752 at depth 5.
- NPS ranged approximately from 6,364 to 52,451 depending on position and depth.
- Depth 5 took about 46 seconds for the starting position and 75 seconds for the balanced middlegame on this environment.

The starting move was `b1c3` at depths 3-4 but changed to `e2e3` at depth 5. That instability is an audit finding, not a claim that either move is objectively wrong.

## E. Weaknesses

1. Fixed-depth search has no time management or iterative-deepening framework.
2. There is no transposition table or Zobrist hashing, so repeated positions are searched repeatedly.
3. There is no quiescence search; tactical leaf evaluations can be taken during unresolved capture/check sequences.
4. Move ordering is limited, which reduces Alpha-Beta efficiency and contributes to the low search speed in middlegame positions.
5. The evaluation is hand-weighted and has no reference-engine calibration. A large positional score in a sparse or artificial benchmark should not be interpreted as an Elo-strength estimate.
6. `SearchResult` has no principal variation, making tactical explanations and independent audit of the selected line harder.
7. No Stockfish comparison was possible in the current environment, so there is no objective move agreement, centipawn-loss, or playing-strength measurement.

## F. Recommended Improvements

For Phase 8, based on this audit, prioritize:

1. Add iterative deepening with a time limit and preserve the last completed result.
2. Add quiescence search for captures, promotions, and checking moves to reduce horizon effects.
3. Add Zobrist hashing and a transposition table.
4. Improve move ordering using hash moves, captures, promotions, killer moves, and history ordering.
5. Add principal-variation storage and UCI-compatible diagnostics for reproducible analysis.
6. Benchmark against a locally supplied Stockfish binary or a curated tactical/endgame suite before changing evaluation weights.

These are recommendations only. No Phase 8 search changes were implemented during this audit.

## G. Final Verdict

ChessLab is correct enough to pass its existing board, legal-move, perft, search, and evaluation regression tests, and it handles obvious shallow tactics reliably. It is not yet strong enough to claim consistent opening, middlegame, defensive, or endgame play. The depth-5 opening instability, lack of PV/reference comparison, and slow growth in node count are concrete reasons to treat it as an engine foundation rather than a competitive chess engine.

## Audit Commands and Regression

Build:

```powershell
cmake --build engine/build --config Debug --parallel
```

Benchmark utility:

```powershell
engine/build/Debug/chess_engine_cli.exe --search-fen "<FEN>" 5
```

Regression:

```powershell
ctest --test-dir engine/build -C Debug --output-on-failure
```

Result: **74/74 GoogleTests passed**. Existing search tests verified legal returned moves, board restoration, terminal mate/draw handling, deterministic perspective behavior, node limits, and cancellation behavior.
