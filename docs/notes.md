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