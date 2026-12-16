#include "zobrist.h"
#include <random>

namespace zobrist {

std::uint64_t piece[2][6][64];
std::uint64_t side;
std::uint64_t castling[16];
std::uint64_t en_passant[8];

void init() {
    static bool initialized = false;

    if (initialized)
    return;
    std::mt19937_64 rng(42);

    for (int c = 0; c < 2; ++c) {
        for (int p = 0; p < 6; ++p) {
            for (int sq = 0; sq < 64; ++sq) {
                piece[c][p][sq] = rng();
            }
        }
    }

    side = rng();

    for (int i = 0; i < 16; ++i) {
        castling[i] = rng();
    }

    for (int i = 0; i < 8; ++i) {
        en_passant[i] = rng();
    }
    initialized = true;
}
std::uint64_t compute(const Board& b) {
    init();
    std::uint64_t hash = 0;

    for (int c = 0; c < COLOR_NB; ++c) {
        for (int p = 0; p < PIECE_TYPE_NB; ++p) {
            Bitboard bb = b.pieces[c][p];

            while (bb) {
                int sq = pop_lsb(bb);
                hash ^= piece[c][p][sq];
            }
        }
    }

    if (b.side_to_move == BLACK) {
        hash ^= side;
    }

    hash ^= castling[b.castling_rights];

    if (b.ep_square != SQ_NONE) {
        hash ^= en_passant[b.ep_square & 7];
    }

    return hash;
}
}