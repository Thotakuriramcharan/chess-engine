#pragma once

#include "board.h"
#include <cstdint>
#include <iosfwd>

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
Bitboard bishop_attacks(int sq, Bitboard occ);
Bitboard rook_attacks(int sq, Bitboard occ);
Bitboard queen_attacks(int sq, Bitboard occ);
bool is_square_attacked(const Board& b, int sq, Color by);
bool in_check(const Board& b, Color c);
void generate_legal(Board& b, MoveList& out);

bool has_legal_moves(Board& b);
bool is_checkmate(Board& b);
bool is_stalemate(Board& b);
std::uint64_t perft(Board& b, int depth);

std::uint64_t perft_divide(
    Board& b, int depth, std::ostream& out);