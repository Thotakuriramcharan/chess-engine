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