#include "move_generator.h"
#include <ostream>
#include <stdexcept>

Bitboard KnightAttacks[64];
Bitboard KingAttacks[64];
Bitboard PawnAttacks[2][64];
enum Direction {
    DIR_N,
    DIR_NE,
    DIR_E,
    DIR_SE,
    DIR_S,
    DIR_SW,
    DIR_W,
    DIR_NW,
    DIR_NB
};

Bitboard Ray[DIR_NB][64];

static const bool POSITIVE[DIR_NB] = {
    true, true, true, false,
    false, false, false, true
};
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
static void init_rays() {
    const int df[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    const int dr[8] = {1, 1, 0, -1, -1, -1, 0, 1};

    for (int sq = 0; sq < 64; ++sq) {
        for (int d = 0; d < DIR_NB; ++d) {
            Bitboard r = 0;

            int f = file_of(sq) + df[d];
            int rk = rank_of(sq) + dr[d];

            while (f >= 0 && f < 8 && rk >= 0 && rk < 8) {
                r |= bit(make_square(f, rk));

                f += df[d];
                rk += dr[d];
            }

            Ray[d][sq] = r;
        }
    }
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
    init_rays();
}
static inline Bitboard ray_attacks(int dir, int sq, Bitboard occ) {
    Bitboard attacks = Ray[dir][sq];
    Bitboard blockers = attacks & occ;

    if (blockers) {
        int first = POSITIVE[dir]
            ? lsb(blockers)
            : msb(blockers);

        attacks ^= Ray[dir][first];
    }

    return attacks;
}

Bitboard bishop_attacks(int sq, Bitboard occ) {
    return ray_attacks(DIR_NE, sq, occ)
         | ray_attacks(DIR_SE, sq, occ)
         | ray_attacks(DIR_SW, sq, occ)
         | ray_attacks(DIR_NW, sq, occ);
}

Bitboard rook_attacks(int sq, Bitboard occ) {
    return ray_attacks(DIR_N, sq, occ)
         | ray_attacks(DIR_E, sq, occ)
         | ray_attacks(DIR_S, sq, occ)
         | ray_attacks(DIR_W, sq, occ);
}

Bitboard queen_attacks(int sq, Bitboard occ) {
    return bishop_attacks(sq, occ) | rook_attacks(sq, occ);
}
static Bitboard attacks_for(PieceType pt, int sq, Bitboard occ) {
    switch (pt) {
        case KNIGHT:
            return knight_attacks(sq);

        case BISHOP:
            return bishop_attacks(sq, occ);

        case ROOK:
            return rook_attacks(sq, occ);

        case QUEEN:
            return queen_attacks(sq, occ);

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
static void add_promotions(MoveList& ml, int from, int to, bool capture) {
    const int base = capture ? PROMO_CAP_N : PROMO_N;

    ml.add(Move(from, to, base + 3));
    ml.add(Move(from, to, base + 2));
    ml.add(Move(from, to, base + 1));
    ml.add(Move(from, to, base));
}
static void generate_pawn_moves(const Board& b, MoveList& ml) {
    const Color us = b.side_to_move;
    const Bitboard pawns = b.pieces[us][PAWN];
    const Bitboard enemy = b.by_color[~us];
    const Bitboard empty = ~b.occupied;
    const int up = (us == WHITE) ? 8 : -8;
    const Bitboard last_rank = (us == WHITE) ? RANK_8 : RANK_1;

    Bitboard single = ((us == WHITE) ? north(pawns) : south(pawns)) & empty;

    Bitboard dbl = ((us == WHITE)
        ? north(single & RANK_3)
        : south(single & RANK_6)) & empty;

    Bitboard s = single & ~last_rank;

    while (s) {
        int to = pop_lsb(s);
        ml.add(Move(to - up, to, QUIET));
    }

    Bitboard sp = single & last_rank;

    while (sp) {
        int to = pop_lsb(sp);
        add_promotions(ml, to - up, to, false);
    }

    while (dbl) {
        int to = pop_lsb(dbl);
        ml.add(Move(to - 2 * up, to, DOUBLE_PUSH));
    }

    Bitboard p = pawns;

    while (p) {
        int from = pop_lsb(p);
        Bitboard atk = pawn_attacks(us, from);
        Bitboard caps = atk & enemy;

        while (caps) {
            int to = pop_lsb(caps);

            if (bit(to) & last_rank)
                add_promotions(ml, from, to, true);
            else
                ml.add(Move(from, to, CAPTURE));
        }

        if (b.ep_square != SQ_NONE && (atk & bit(b.ep_square))) {
            int captured = b.ep_square - up;

            if (test_bit(empty, b.ep_square) &&
                test_bit(b.pieces[~us][PAWN], captured))
                ml.add(Move(from, b.ep_square, EP_CAPTURE));
        }
    }
}
static void generate_castling(const Board& b, MoveList& ml) {
    const Color us = b.side_to_move;
    const Color them = ~us;

    const int k = us == WHITE ? E1 : E8;
    const int ks = us == WHITE ? WHITE_OO : BLACK_OO;
    const int qs = us == WHITE ? WHITE_OOO : BLACK_OOO;

    if (!test_bit(b.pieces[us][KING], k))
        return;

    if (is_square_attacked(b, k, them))
        return;

    if ((b.castling_rights & ks) &&
        test_bit(b.pieces[us][ROOK], k + 3) &&
        !(b.occupied & (bit(k + 1) | bit(k + 2))) &&
        !is_square_attacked(b, k + 1, them) &&
        !is_square_attacked(b, k + 2, them)) {
        ml.add(Move(k, k + 2, KING_CASTLE));
    }

    if ((b.castling_rights & qs) &&
        test_bit(b.pieces[us][ROOK], k - 4) &&
        !(b.occupied & (bit(k - 1) | bit(k - 2) | bit(k - 3))) &&
        !is_square_attacked(b, k - 1, them) &&
        !is_square_attacked(b, k - 2, them)) {
        ml.add(Move(k, k - 2, QUEEN_CASTLE));
    }
}
void generate_pseudo_legal(const Board& b, MoveList& out) {
    generate_pawn_moves(b, out);
    generate_piece_moves(b, out, KNIGHT);
    generate_piece_moves(b, out, BISHOP);
    generate_piece_moves(b, out, ROOK);
    generate_piece_moves(b, out, QUEEN);
    generate_piece_moves(b, out, KING);
    generate_castling(b, out);
}
bool is_square_attacked(const Board& b, int sq, Color by) {
    if (pawn_attacks(~by, sq) & b.pieces[by][PAWN])
        return true;

    if (knight_attacks(sq) & b.pieces[by][KNIGHT])
        return true;

    if (king_attacks(sq) & b.pieces[by][KING])
        return true;

    Bitboard diag = b.pieces[by][BISHOP]
                  | b.pieces[by][QUEEN];

    if (diag && (bishop_attacks(sq, b.occupied) & diag))
        return true;

    Bitboard orth = b.pieces[by][ROOK]
                  | b.pieces[by][QUEEN];

    if (orth && (rook_attacks(sq, b.occupied) & orth))
        return true;

    return false;
}
bool in_check(const Board& b, Color c) {
    Bitboard k = b.pieces[c][KING];

    return k && is_square_attacked(b, lsb(k), ~c);
}
void generate_legal(Board& b, MoveList& out) {
    MoveList pseudo;
    generate_pseudo_legal(b, pseudo);

    const Color us = b.side_to_move;

    for (Move m : pseudo) {
        b.make_move(m);

        if (!in_check(b, us))
            out.add(m);

        b.unmake_move(m);
    }
}
bool has_legal_moves(Board& b) {
    MoveList ml;
    generate_legal(b, ml);

    return ml.count > 0;
}

bool is_checkmate(Board& b) {
    return in_check(b, b.side_to_move)
        && !has_legal_moves(b);
}

bool is_stalemate(Board& b) {
    return !in_check(b, b.side_to_move)
        && !has_legal_moves(b);
}
std::uint64_t perft(Board& b, int depth) {
    if (depth < 0)
        throw std::invalid_argument("Negative perft depth");

    if (depth == 0)
        return 1;

    MoveList ml;
    generate_legal(b, ml);

    if (depth == 1)
        return ml.count;

    std::uint64_t nodes = 0;

    for (Move m : ml) {
        b.make_move(m);

        nodes += perft(b, depth - 1);

        b.unmake_move(m);
    }

    return nodes;
}
std::uint64_t perft_divide(
    Board& b, int depth, std::ostream& out) {

    if (depth < 0)
        throw std::invalid_argument("Negative perft depth");

    if (depth == 0) {
        out << "Nodes searched: 1\n";
        return 1;
    }

    MoveList ml;
    generate_legal(b, ml);

    std::uint64_t total = 0;

    for (Move m : ml) {
        b.make_move(m);

        std::uint64_t n = perft(b, depth - 1);

        b.unmake_move(m);

        out << m.to_uci() << ": " << n << '\n';

        total += n;
    }

    out << "\nNodes searched: " << total << '\n';

    return total;
}