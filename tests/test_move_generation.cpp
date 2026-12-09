#include <gtest/gtest.h>
#include "move_generator.h"
#include "test_helpers.h"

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
TEST(Sliders, EmptyBoardCounts) {
    EXPECT_EQ(popcount(rook_attacks(D4, 0)), 14);
    EXPECT_EQ(popcount(bishop_attacks(D4, 0)), 13);
    EXPECT_EQ(popcount(queen_attacks(D4, 0)), 27);

    EXPECT_EQ(popcount(rook_attacks(A1, 0)), 14);
    EXPECT_EQ(popcount(bishop_attacks(A1, 0)), 7);
    EXPECT_EQ(popcount(bishop_attacks(E4, 0)), 13);
}
TEST(Sliders, BlockersBothDirections) {
    Bitboard occ = bit(D4) | bit(D6) | bit(D8)
                 | bit(D2) | bit(D1);

    Bitboard attacks = rook_attacks(D4, occ);

    EXPECT_TRUE(test_bit(attacks, D5));
    EXPECT_TRUE(test_bit(attacks, D6));
    EXPECT_FALSE(test_bit(attacks, D7));
    EXPECT_FALSE(test_bit(attacks, D8));

    EXPECT_TRUE(test_bit(attacks, D3));
    EXPECT_TRUE(test_bit(attacks, D2));
    EXPECT_FALSE(test_bit(attacks, D1));
}
TEST(Sliders, StartPositionBishopBlocked) {
    Board b;
    b.set_start_position();

    EXPECT_EQ(
        bishop_attacks(C1, b.occupied),
        bit(B2) | bit(D2)
    );

    MoveList ml;
    generate_pseudo_legal(b, ml);

    EXPECT_EQ(ml.count, 4);

    for (Move m : ml) {
        EXPECT_EQ(b.piece_type_at(m.from()), KNIGHT);
    }
}
TEST(Sliders, RookMoveGeneration) {
    Board b;

    b.put_piece(WHITE, ROOK, A1);
    b.put_piece(WHITE, PAWN, A4);
    b.put_piece(BLACK, KNIGHT, D1);

    MoveList ml;
    generate_pseudo_legal(b, ml);

    EXPECT_EQ(ml.count, 5);

    int captures = 0;
    int quiets = 0;
    Bitboard targets = 0;

    for (Move m : ml) {
        EXPECT_EQ(m.from(), A1);

        targets |= bit(m.to());

        if (m.is_capture()) {
            ++captures;
            EXPECT_EQ(m.to(), D1);
        } else {
            ++quiets;
            EXPECT_EQ(m.flags(), QUIET);
        }
    }

    EXPECT_EQ(targets,
        bit(A2) | bit(A3) | bit(B1) | bit(C1) | bit(D1));

    EXPECT_EQ(captures, 1);
    EXPECT_EQ(quiets, 4);
}
TEST(Attacks, RookCheckAndBlock) {
    Board b = make_board("Ra1 ka8");

    EXPECT_TRUE(in_check(b, BLACK));

    b.put_piece(WHITE, PAWN, A4);
    EXPECT_FALSE(in_check(b, BLACK));

    b.remove_piece(WHITE, PAWN, A4);
    EXPECT_TRUE(in_check(b, BLACK));

    b.put_piece(BLACK, PAWN, A4);
    EXPECT_FALSE(in_check(b, BLACK));
}
TEST(Attacks, KnightCheck) {
    Board b = make_board("Nf6 ke8");

    EXPECT_TRUE(in_check(b, BLACK));

    b.remove_piece(WHITE, KNIGHT, F6);
    b.put_piece(WHITE, KNIGHT, D5);

    EXPECT_FALSE(in_check(b, BLACK));

    EXPECT_TRUE(is_square_attacked(b, E7, WHITE));
}
TEST(Attacks, PawnAsymmetry) {
    Board b = make_board("Pe4");

    EXPECT_TRUE(is_square_attacked(b, D5, WHITE));
    EXPECT_TRUE(is_square_attacked(b, F5, WHITE));
    EXPECT_FALSE(is_square_attacked(b, E5, WHITE));
    EXPECT_FALSE(is_square_attacked(b, D3, WHITE));

    b = make_board("pe5");

    EXPECT_TRUE(is_square_attacked(b, D4, BLACK));
    EXPECT_TRUE(is_square_attacked(b, F4, BLACK));
    EXPECT_FALSE(is_square_attacked(b, E4, BLACK));
    EXPECT_FALSE(is_square_attacked(b, D6, BLACK));

    b = make_board("Pd4 ke5");
    EXPECT_TRUE(in_check(b, BLACK));

    b = make_board("Pe4 ke5");
    EXPECT_FALSE(in_check(b, BLACK));

    b = make_board("pd4 Ke3");
    EXPECT_TRUE(in_check(b, WHITE));
}
TEST(Attacks, BishopAndQueenChecks) {
    Board b = make_board("Bb2 kh8");

    EXPECT_TRUE(in_check(b, BLACK));

    b.put_piece(WHITE, PAWN, D4);
    EXPECT_FALSE(in_check(b, BLACK));

    b = make_board("Qb2 kh8");
    EXPECT_TRUE(in_check(b, BLACK));

    b.put_piece(BLACK, PAWN, D4);
    EXPECT_FALSE(in_check(b, BLACK));

    b = make_board("Qa1 ka8");
    EXPECT_TRUE(in_check(b, BLACK));
}
TEST(Attacks, KingAttacksAndMissingKing) {
    Board b = make_board("ke3");

    EXPECT_TRUE(is_square_attacked(b, F2, BLACK));
    EXPECT_TRUE(is_square_attacked(b, E4, BLACK));
    EXPECT_FALSE(is_square_attacked(b, G2, BLACK));

    EXPECT_FALSE(in_check(b, WHITE));

    Board empty;

    EXPECT_FALSE(in_check(empty, WHITE));
    EXPECT_FALSE(in_check(empty, BLACK));
}
TEST(Attacks, StartPosition) {
    Board b;
    b.set_start_position();

    EXPECT_FALSE(in_check(b, WHITE));
    EXPECT_FALSE(in_check(b, BLACK));

    EXPECT_TRUE(is_square_attacked(b, F3, WHITE));
    EXPECT_TRUE(is_square_attacked(b, F6, BLACK));

    EXPECT_FALSE(is_square_attacked(b, E4, BLACK));
}
TEST(Attacks, DiscoveredAttackAfterMove) {
    Board b = make_board("Ke1 Re2 re8 ka8");
    Board original = b;

    EXPECT_FALSE(in_check(b, WHITE));

    Move m(E2, D2, QUIET);

    b.make_move(m);

    EXPECT_TRUE(in_check(b, WHITE));
    EXPECT_EQ(b.side_to_move, BLACK);

    b.unmake_move(m);

    EXPECT_FALSE(in_check(b, WHITE));
    EXPECT_TRUE(same_position(b, original));
}
static Bitboard forward_attacks(const Board& b, Color by) {
    Bitboard result = 0;

    for (int p = 0; p < PIECE_TYPE_NB; ++p) {
        PieceType pt = static_cast<PieceType>(p);
        Bitboard pcs = b.pieces[by][pt];

        while (pcs) {
            int sq = pop_lsb(pcs);

            switch (pt) {
                case PAWN:
                    result |= pawn_attacks(by, sq);
                    break;

                case KNIGHT:
                    result |= knight_attacks(sq);
                    break;

                case BISHOP:
                    result |= bishop_attacks(sq, b.occupied);
                    break;

                case ROOK:
                    result |= rook_attacks(sq, b.occupied);
                    break;

                case QUEEN:
                    result |= queen_attacks(sq, b.occupied);
                    break;

                case KING:
                    result |= king_attacks(sq);
                    break;

                default:
                    break;
            }
        }
    }

    return result;
}
TEST(Attacks, ForwardReverseAgreement) {
    Board start;
    start.set_start_position();

    const Board positions[] = {
        start,
        make_board("Ke1 Qd4 Ra1 Bc3 Nf3 Pe4 ke8 qd6 rh8 bg7 nc6 pe5"),
        make_board("Ka1 Rh1 Bb2 Pa7 kh8 ra8 bg7 ph2"),
        make_board("Ke1 Re2 re8 ka8"),
        Board{}
    };

    for (const Board& b : positions) {
        for (Color by : {WHITE, BLACK}) {
            Bitboard expected = forward_attacks(b, by);

            for (int sq = 0; sq < 64; ++sq) {
                EXPECT_EQ(
                    is_square_attacked(b, sq, by),
                    test_bit(expected, sq)
                ) << "Square: " << square_name(sq)
                  << ", Color: " << by;
            }
        }
    }
}