# Benchmarks

I compared four search configurations across six positions at depth 4.
Each configuration was run three times, using the median total time.

## Setup

- AMD Ryzen AI 7 350
- Windows 11, GCC 16.2.0
- Release build (-O3), 16 MiB transposition table

## Results

| Configuration | Nodes searched | Time (ms) |
|---|---:|---:|
| Negamax | 11,024,491 | 14,717.99 |
| Alpha-beta | 378,818 | 592.15 |
| + Move ordering | 81,549 | 114.73 |
| + Transposition table | 75,522 | 111.46 |

Alpha-beta made the biggest difference. Move ordering reduced the
search further by allowing earlier cutoffs. The transposition table
provided a smaller improvement at this depth.

Overall, the engine searched 99.31% fewer nodes than plain negamax
while returning the same evaluation scores across all six positions.

## Reproducing the results

```bash
./build/chess_engine --bench 4
```