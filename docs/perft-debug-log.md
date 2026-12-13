# Move Generation Validation

All six standard perft reference positions passed at the tested depths.

| Position | Depth | Nodes |
|---|---:|---:|
| Starting position | 5 | 4,865,609 |
| Kiwipete | 4 | 4,085,603 |
| Position 3 | 5 | 674,624 |
| Position 4 | 5 | 15,833,292 |
| Position 5 | 4 | 2,103,487 |
| Position 6 | 4 | 3,894,594 |

## Regression Testing

- Castling availability and restrictions
- En passant and discovered checks
- Quiet and capture promotions
- Checkmate and stalemate
- Board restoration after recursive move execution
- Random playout consistency

All 79 tests passed in 2.41 seconds.

## Debugging

No perft mismatches were encountered during reference-position validation. No changes to the move-generation algorithms were required.

Reference: https://www.chessprogramming.org/Perft_Results