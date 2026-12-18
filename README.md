# BitboardEngine

A chess engine built from scratch in C++17 using bitboards, alpha-beta
pruning and Zobrist hashing. It supports the UCI protocol and can be
played against using Cute Chess.

## Features

- 64-bit bitboards and 16-bit move encoding
- Legal move generation, including castling, en passant and promotions
- FEN parsing and perft validation
- Make/unmake with incremental position hashing
- Material and piece-square table evaluation
- Negamax with alpha-beta pruning and move ordering
- 16 MiB transposition table
- UCI interface with fixed-depth search

## Build

Requires a C++17 compiler, CMake 3.24+ and Ninja.
GoogleTest is fetched automatically during configuration.

```bash
git clone https://github.com/Thotakuriramcharan/chess-engine.git
cd chess-engine
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Usage

Run `./build/chess_engine` on Linux or `.\build\chess_engine.exe`
on Windows.

Example UCI session:

```text
uci
isready
position startpos moves e2e4 e7e5
go depth 4
quit
```

To play against the engine, add the compiled executable to Cute Chess
and select UCI as the communication protocol.

[Sample game](docs/sample-game.pgn)

## Testing

```bash
ctest --test-dir build --output-on-failure
```

The engine passes 166 automated tests covering move generation,
board state, hashing, search and UCI integration.

Move generation was validated against six reference perft positions.
The starting position produces 4,865,609 nodes at depth 5.

The full test suite also passed with AddressSanitizer and
UndefinedBehaviorSanitizer enabled.

## Benchmarks

```bash
./build/chess_engine --bench 4
```

Combined results across six positions at depth 4, measured on an
AMD Ryzen AI 7 350 using GCC 16.2.0 with `-O3`.

| Search configuration | Nodes | Median time |
|---|---:|---:|
| Negamax | 11,024,491 | 14,717.99 ms |
| Alpha-beta | 378,818 | 592.15 ms |
| + Move ordering | 81,549 | 114.73 ms |
| + Transposition table | 75,522 | 111.46 ms |

The optimized search visited 99.31% fewer nodes than plain negamax
while returning the same evaluation scores across all six positions.

[Detailed benchmark results](docs/benchmarks.md)

## Limitations

The engine currently uses single-threaded, fixed-depth search.
It does not implement time management, iterative deepening,
quiescence search or repetition detection.

## Documentation

- [Benchmarks](docs/benchmarks.md)
- [Perft validation](docs/perft-debug-log.md)
- [Sample game](docs/sample-game.pgn)
- [Engine architecture](docs/architecture.md)
## Acknowledgements

Piece-square tables are adapted from Tomasz Michniewski's
[Simplified Evaluation Function](https://www.chessprogramming.org/Simplified_Evaluation_Function)
on the Chess Programming Wiki (CC BY-SA 3.0).