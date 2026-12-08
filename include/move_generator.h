#pragma once

#include "board.h"

extern Bitboard KnightAttacks[64];
extern Bitboard KingAttacks[64];
extern Bitboard PawnAttacks[2][64];

void init_attacks();

inline Bitboard knight_attacks(int sq) {
    return KnightAttacks[sq];
}

inline Bitboard king_attacks(int sq) {
    return KingAttacks[sq];
}

inline Bitboard pawn_attacks(Color c, int sq) {
    return PawnAttacks[c][sq];
}

void generate_pseudo_legal(const Board& b, MoveList& out);
