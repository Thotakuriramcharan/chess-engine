# Search Benchmarks

## Alpha-Beta Pruning

The engine supports fixed-depth Negamax search with optional fail-soft alpha-beta pruning. Both algorithms use the same evaluation function and natural move ordering.

### Starting Position

Benchmarks performed using a C++17 release build with GCC and `-O3` optimization.

| Depth | Negamax Nodes | Alpha-Beta Nodes | Node Reduction |
|---:|---:|---:|---:|
| 1 | 21 | 21 | 0.00% |
| 2 | 421 | 233 | 44.66% |
| 3 | 9,323 | 2,829 | 69.66% |
| 4 | 206,604 | 28,778 | 86.07% |

### Execution Time

| Depth | Negamax (ms) | Alpha-Beta (ms) |
|---:|---:|---:|
| 1 | 0.0463 | 0.0447 |
| 2 | 0.4548 | 0.4760 |
| 3 | 11.8741 | 4.2014 |
| 4 | 128.338 | 24.3346 |

At depth 4, alpha-beta avoided searching 177,826 nodes and achieved approximately 5.27x speedup in this benchmark run.

Both algorithms selected `b1c3` and returned identical evaluation scores at all four depths.

Execution times are single-run measurements and may vary depending on system load.

### Kiwipete Stress Test

| Metric | Result |
|---|---:|
| Search depth | 5 |
| Best move | d5e6 |
| Evaluation | +315 cp |
| Nodes searched | 1,951,116 |
| Execution time | 2669.99 ms |
| Nodes per second | 730,757 |

### Validation

All 97 automated tests passed, including five alpha-beta-specific tests covering:

- Equivalence with plain Negamax
- Node reduction
- Mate detection
- Deterministic search results
- Deeper endgame equivalence

The engine preserves the original board state after search.

Move ordering and transposition tables are not yet implemented.
## Captures-First Move Ordering

Move ordering uses `std::stable_partition` to prioritize capturing moves while preserving relative order within the capture and non-capture groups.

Ordering can be enabled or disabled independently of alpha-beta pruning. Plain Negamax retains its original move order.

### Depth-4 Node Comparison

| Position | Unordered Nodes | Ordered Nodes | Reduction |
|---|---:|---:|---:|
| Start Position | 28,778 | 25,180 | 12.50% |
| Kiwipete | 101,678 | 17,841 | 82.45% |
| Position 3 | 2,164 | 1,420 | 34.38% |
| Position 4 | 51,028 | 8,676 | 83.00% |
| Position 5 | 56,481 | 5,818 | 89.70% |
| Position 6 | 138,689 | 22,614 | 83.69% |
| Total | 378,818 | 81,549 | 78.47% |

### Execution Time Comparison

| Position | Unordered (ms) | Ordered (ms) | Speedup |
|---|---:|---:|---:|
| Start Position | 37.9628 | 45.3395 | 0.84x |
| Kiwipete | 271.466 | 27.7692 | 9.78x |
| Position 3 | 1.3947 | 0.8575 | 1.63x |
| Position 4 | 55.7851 | 9.8064 | 5.69x |
| Position 5 | 65.6051 | 11.5014 | 5.70x |
| Position 6 | 148.765 | 26.8765 | 5.54x |

The combined node count decreased by 78.47%, with approximately 4.76x combined execution speedup in this benchmark batch.

### Search Correctness

| Position | Best Move | Score (cp) |
|---|---|---:|
| Start Position | b1c3 | 0 |
| Kiwipete | e2a6 | 50 |
| Position 3 | b4f4 | 10 |
| Position 4 | g1h1 | -615 |
| Position 5 | d7c8q | 275 |
| Position 6 | c3d5 | -110 |

Both configurations returned identical scores and best moves across all six benchmark positions. In general, equally scored moves may be selected differently because of ordering.

### Observations

Captures-first ordering reduces search effort significantly in tactical positions. The starting position showed a smaller node reduction and increased execution time in this run.

Execution times are single-run measurements and may vary with system load. Captures-first ordering does not guarantee improved performance in every position.

### Validation

All 104 automated tests passed, including seven move-ordering tests covering score equivalence, tactical node reduction, stable partitioning, empty lists, capture classification and idempotence.

No additional move-ordering heuristics are implemented.
## Incremental Zobrist Hashing

Starting-position perft at depth 5 returned 4,865,609 nodes
in all three runs.

| Run | Time (s) | NPS |
|---|---:|---:|
| 1 | 0.4479518 | 10,861,903 |
| 2 | 0.2691843 | 18,075,382 |
| 3 | 0.1963358 | 24,782,077 |

Depth 4 search validation:

| Position | Best move | Score | Nodes |
|---|---|---:|---:|
| Start position | b1c3 | 0 | 25,180 |
| Kiwipete | e2a6 | 50 | 17,841 |

Search results and node counts remain unchanged.
Timing varies between runs, so these measurements do not
establish a performance improvement.

All 119 tests passed, including incremental hash validation,
transpositions and random make/unmake sequences.