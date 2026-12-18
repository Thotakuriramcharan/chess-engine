# Engine Architecture

The engine is organized around a mutable board shared by move
generation, evaluation and search. The UCI layer handles communication
with external chess applications.

## Module Overview

```mermaid
flowchart TD
    A[UCI / Command Line] --> B[Search]
    A --> C[Board]
    B --> D[Move Generation]
    B --> E[Evaluation]
    B --> F[Transposition Table]
    D --> C
    E --> C
    C --> G[Bitboards]
    C --> H[Zobrist Hashing]
```

| Module | Responsibility |
|---|---|
| bitboard.h | Bit operations, square masks and directional shifts |
| move.h | Move encoding and move lists |
| board.cpp | Position state, FEN parsing and move execution |
| move_generator.cpp | Attack generation, legal moves and perft |
| evaluation.cpp | Static position evaluation |
| search.cpp | Negamax, alpha-beta pruning and move ordering |
| zobrist.cpp | Position hashing |
| transposition_table.cpp | Search result caching |
| uci.cpp | UCI command processing |
| main.cpp | Command-line interface and benchmarks |

## Board Representation

The board uses twelve 64-bit bitboards, one for each combination
of piece type and color. Three additional bitboards track white,
black and total occupancy.

Squares are numbered from A1 (0) to H8 (63).

Each move occupies 16 bits.

| Bits | Information |
|---|---|
| 0-5 | Source square |
| 6-11 | Destination square |
| 12-15 | Move flags |

The board also maintains castling rights, the en passant square,
move counters, side to move and a Zobrist hash.

## Move Generation

Knight, king and pawn attacks are precomputed for each square.
Sliding piece attacks are calculated by following rays until
a blocker or board boundary is reached.

Legal moves are obtained by applying candidate moves and
rejecting those that leave the moving side's king in check.

## Search

The engine uses fixed-depth negamax with fail-soft alpha-beta
pruning. Moves are searched in the following order:

1. Best move retrieved from the transposition table, if legal.
2. Captures.
3. Remaining moves.

The search modifies a single board using make and unmake
operations. Previous state information is stored in a history
stack so that each position can be restored after exploring
a branch.

Evaluation combines material values and piece-square tables.
Scores are expressed in centipawns relative to the side to move.

## Position Hashing and Caching

The Zobrist hash incorporates piece placement, side to move,
castling rights and en passant state.

The hash is updated incrementally as moves are made and restored
when moves are undone.

The transposition table uses 16-byte entries and a default
capacity of 16 MiB, allowing 1,048,576 entries.

Each entry stores the position key, search depth, score,
bound type and best move.

The table uses power-of-two indexing with an always-replace
policy. The full key is checked before accepting a matching entry.

## UCI Communication

The engine reads commands from standard input and writes
responses to standard output.

A position command loads a starting position or FEN and applies
the supplied moves. A go command starts the search and returns
search statistics followed by the best move.

The transposition table persists across searches within a UCI
session and is cleared when a new game is initialized.

## Design Decisions

| Decision | Trade-off |
|---|---|
| Bitboards | Efficient set operations with more complex debugging |
| Make/unmake | Avoids board copies but requires accurate state restoration |
| Classical sliding attacks | Simple implementation with additional ray traversal |
| Incremental hashing | Reduces recomputation but requires careful state updates |
| Fixed-size transposition table | Predictable memory usage with possible entry replacement |
| Fixed-depth search | Reproducible searches without dynamic time management |