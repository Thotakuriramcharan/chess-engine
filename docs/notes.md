# Performance Baseline

## Move Generation — Day 12

- Build configuration: Release (-O3)
- Compiler: GCC 16.2.0
- Language standard: C++17
- Position: Standard starting position
- Perft depth: 5
- Reference nodes: 4,865,609
- Generated nodes: 4,865,609
- Elapsed time: 0.429527 seconds
- Throughput: approximately 11.33 million leaf nodes/second
- Correctness: Reference count matched
- Test suite: 69/69 passed

Timing was measured externally using PowerShell Stopwatch and includes process startup and console output. This is the initial move-generation performance baseline before further optimization.
Piece-square tables: Tomasz Michniewski, Simplified Evaluation Function,
Chess Programming Wiki (CC BY-SA 3.0).
https://www.chessprogramming.org/Simplified_Evaluation_Function
## Plain Negamax Search Baseline

Configuration: C++17, GCC 16.2.0, Release (-O3).

Position: Standard starting position.

| Depth | Best move | Score (cp) | Nodes | Time (ms) | NPS |
|---|---|---:|---:|---:|---:|
| 1 | b1c3 | 50 | 21 | 0.0474 | 443038 |
| 2 | b1c3 | 0 | 421 | 1.118 | 376565 |
| 3 | b1c3 | 50 | 9323 | 11.644 | 800670 |
| 4 | b1c3 | 0 | 206604 | 253.870 | 813818 |

All node counts matched the expected full game-tree counts.

### Tactical Validation

- Position: 6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1
- Best move: a1a8
- Score: 29999
- Depth: 2
- Nodes: 173
- Time: 0.1454 ms

All 92 automated tests passed in 2.59 seconds.

Measurements represent single runs using std::chrono::steady_clock. This baseline will be used to compare the effect of alpha-beta pruning and subsequent search optimizations.