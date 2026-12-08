#include "move_generator.h"

Bitboard KnightAttacks[64];
Bitboard KingAttacks[64];
Bitboard PawnAttacks[2][64];

static Bitboard knight_from(Bitboard n) {
    Bitboard l1 = (n >> 1) & NOT_FILE_H;
    Bitboard l2 = (n >> 2) & NOT_FILE_GH;
    Bitboard r1 = (n << 1) & NOT_FILE_A;
    Bitboard r2 = (n << 2) & NOT_FILE_AB;

    Bitboard h1 = l1 | r1;
    Bitboard h2 = l2 | r2;

    return (h1 << 16) | (h1 >> 16)
         | (h2 << 8) | (h2 >> 8);
}

static Bitboard king_from(Bitboard k) {
    return north(k) | south(k)
         | east(k) | west(k)
         | north_east(k) | north_west(k)
         | south_east(k) | south_west(k);
}

void init_attacks() {
    for (int sq = 0; sq < 64; ++sq) {
        Bitboard b = bit(sq);

        KnightAttacks[sq] = knight_from(b);
        KingAttacks[sq] = king_from(b);

        PawnAttacks[WHITE][sq] =
            north_east(b) | north_west(b);

        PawnAttacks[BLACK][sq] =
            south_east(b) | south_west(b);
    }
}
static Bitboard attacks_for(PieceType pt, int sq, Bitboard) {
    switch (pt) {
        case KNIGHT:
            return knight_attacks(sq);

        case KING:
            return king_attacks(sq);

        default:
            return 0;
    }
}

static void generate_piece_moves(
    const Board& b, MoveList& ml, PieceType pt
) {
    const Color us = b.side_to_move;

    const Bitboard own = b.by_color[us];
    const Bitboard enemy = b.by_color[~us];

    Bitboard pcs = b.pieces[us][pt];

    while (pcs) {
        int from = pop_lsb(pcs);

        Bitboard targets =
            attacks_for(pt, from, b.occupied) & ~own;

        Bitboard caps = targets & enemy;
        Bitboard quiets = targets & ~enemy;

        while (caps)
            ml.add(Move(from, pop_lsb(caps), CAPTURE));

        while (quiets)
            ml.add(Move(from, pop_lsb(quiets), QUIET));
    }
}

void generate_pseudo_legal(const Board& b, MoveList& out) {
    generate_piece_moves(b, out, KNIGHT);
    generate_piece_moves(b, out, KING);
}
