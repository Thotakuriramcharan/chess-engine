#include <gtest/gtest.h>
#include "move_generator.h"

namespace {
    struct AttackInit {
        AttackInit() {
            init_attacks();
        }
    } attack_init_once;
}
TEST(AttackTables, KnightAttacks) {
    EXPECT_EQ(knight_attacks(A1), bit(B3) | bit(C2));
    EXPECT_EQ(knight_attacks(H8), bit(F7) | bit(G6));
    EXPECT_EQ(knight_attacks(B1), bit(A3) | bit(C3) | bit(D2));
    EXPECT_EQ(popcount(knight_attacks(D4)), 8);
}
TEST(AttackTables, KingAttacks) {
    EXPECT_EQ(king_attacks(A1), bit(A2) | bit(B1) | bit(B2));

    EXPECT_EQ(king_attacks(E1),
        bit(D1) | bit(F1) | bit(D2) | bit(E2) | bit(F2));

    EXPECT_EQ(popcount(king_attacks(E4)), 8);

    EXPECT_EQ(king_attacks(H1), bit(G1) | bit(G2) | bit(H2));
}
TEST(AttackTables, PawnAttacks) {
    EXPECT_EQ(pawn_attacks(WHITE, E4), bit(D5) | bit(F5));
    EXPECT_EQ(pawn_attacks(WHITE, A2), bit(B3));
    EXPECT_EQ(pawn_attacks(WHITE, H2), bit(G3));
    EXPECT_EQ(pawn_attacks(BLACK, E5), bit(D4) | bit(F4));

    EXPECT_EQ(pawn_attacks(WHITE, E8), 0ULL);
    EXPECT_EQ(pawn_attacks(BLACK, E1), 0ULL);
}
TEST(AttackTables, TotalAttackCounts) {
    int knights = 0;
    int kings = 0;

    for (int sq = 0; sq < 64; ++sq) {
        knights += popcount(knight_attacks(sq));
        kings += popcount(king_attacks(sq));
    }

    EXPECT_EQ(knights, 336);
    EXPECT_EQ(kings, 420);
}
TEST(MoveGenTest, StartPosition) {
    Board b;
    b.set_start_position();

    MoveList ml;
    generate_pseudo_legal(b, ml);

    EXPECT_EQ(ml.count, 4);

    for (Move m : ml) {
        EXPECT_EQ(b.piece_type_at(m.from()), KNIGHT);
        EXPECT_EQ(m.flags(), QUIET);
    }
}
TEST(MoveGenTest, CapturesAndOwnPieces) {
    Board b;

    b.put_piece(WHITE, KNIGHT, D4);
    b.put_piece(BLACK, PAWN, E6);
    b.put_piece(WHITE, PAWN, C2);

    MoveList ml;
    generate_pseudo_legal(b, ml);

    EXPECT_EQ(ml.count, 7);

    int captures = 0;
    int quiets = 0;

    for (Move m : ml) {
        EXPECT_NE(m.to(), C2);

        if (m.is_capture()) {
            ++captures;
            EXPECT_EQ(m.to(), E6);
        } else {
            ++quiets;
        }
    }

    EXPECT_EQ(captures, 1);
    EXPECT_EQ(quiets, 6);
}