# High-Performance C++ Chess Engine

A bitboard-based UCI chess engine implemented from scratch using C++17.

## Technology Stack

- C++17
- CMake
- Ninja
- GoogleTest
- Git and GitHub

## Transposition Table

The engine uses a fixed-size transposition table with
16-byte entries and a default capacity of 16 MiB.

Each entry stores the full Zobrist key, search depth,
score, bound type and best move.

The table uses power-of-two indexing and verifies the
full key before returning an entry. Index collisions
are handled using an always-replace policy.

This policy keeps storage and retrieval simple, at the
cost of occasionally replacing deeper search results.
## Project Status

Under development.