#include <gtest/gtest.h>
#include "move_generator.h"
#include "test_helpers.h"
#include <random>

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

    for (Color us : {WHITE, BLACK}) {
        b.side_to_move = us;

        MoveList ml;
        generate_pseudo_legal(b, ml);

        int pawns = 0;
        int knights = 0;

        for (Move m : ml) {
            PieceType pt = b.piece_type_at(m.from());

            if (pt == PAWN)
                ++pawns;
            else if (pt == KNIGHT)
                ++knights;
        }

        EXPECT_EQ(ml.count, 20);
        EXPECT_EQ(pawns, 16);
        EXPECT_EQ(knights, 4);
    }
}
TEST(MoveGenTest, CapturesAndOwnPieces) {
    Board b = make_board("Nd4 Pe6");

    b.remove_piece(WHITE, PAWN, E6);
    b.put_piece(BLACK, PAWN, E6);
    b.put_piece(WHITE, PAWN, C2);

    MoveList ml;
    generate_pseudo_legal(b, ml);

    int captures = 0;
    int quiets = 0;

    for (Move m : ml) {
        if (m.from() != D4)
            continue;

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

    for (Move m : ml) {
        PieceType pt = b.piece_type_at(m.from());

        EXPECT_NE(pt, BISHOP);
        EXPECT_NE(pt, ROOK);
        EXPECT_NE(pt, QUEEN);
    }
}
TEST(Sliders, RookMoveGeneration) {
    Board b = make_board("Ra1 Pa4 nd1");

    MoveList ml;
    generate_pseudo_legal(b, ml);

    int captures = 0;
    int quiets = 0;
    Bitboard targets = 0;

    for (Move m : ml) {
        if (m.from() != A1)
            continue;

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
TEST(PawnGen, WhitePushesAndBlockers) {
    Board b = make_board("Pe2");

    MoveList ml;
    generate_pseudo_legal(b, ml);

    ASSERT_EQ(ml.count, 2);

    EXPECT_EQ(ml.moves[0], Move(E2, E3, QUIET));
    EXPECT_EQ(ml.moves[1], Move(E2, E4, DOUBLE_PUSH));

    b = make_board("Pe2 ne3");
    ml.count = 0;

    generate_pseudo_legal(b, ml);
    EXPECT_EQ(ml.count, 0);

    b = make_board("Pe2 ne4");
    ml.count = 0;

    generate_pseudo_legal(b, ml);

    ASSERT_EQ(ml.count, 1);
    EXPECT_EQ(ml.moves[0], Move(E2, E3, QUIET));

    b = make_board("Pe3");
    ml.count = 0;

    generate_pseudo_legal(b, ml);

    ASSERT_EQ(ml.count, 1);
    EXPECT_EQ(ml.moves[0], Move(E3, E4, QUIET));
}
TEST(PawnGen, BlackPushes) {
    Board b = make_board("pe7", BLACK);

    MoveList ml;
    generate_pseudo_legal(b, ml);

    ASSERT_EQ(ml.count, 2);

    EXPECT_EQ(ml.moves[0], Move(E7, E6, QUIET));
    EXPECT_EQ(ml.moves[1], Move(E7, E5, DOUBLE_PUSH));

    b = make_board("pe7 Ne6", BLACK);
    ml.count = 0;

    generate_pseudo_legal(b, ml);
    EXPECT_EQ(ml.count, 0);
}
TEST(PawnGen, CapturesAndEdges) {
    Board b = make_board("Pe4 nd5 Pf5");

    MoveList ml;
    generate_pseudo_legal(b, ml);

    int captures = 0;

    for (Move m : ml) {
        if (m.from() != E4)
            continue;

        EXPECT_NE(m.to(), F5);

        if (m.is_capture()) {
            ++captures;
            EXPECT_EQ(m.to(), D5);
        }
    }

    EXPECT_EQ(captures, 1);

    b = make_board("Pa4 nh5");
    ml.count = 0;

    generate_pseudo_legal(b, ml);

    ASSERT_EQ(ml.count, 1);
    EXPECT_EQ(ml.moves[0], Move(A4, A5, QUIET));

    b = make_board("Ph4 na6");
    ml.count = 0;

    generate_pseudo_legal(b, ml);

    ASSERT_EQ(ml.count, 1);
    EXPECT_EQ(ml.moves[0], Move(H4, H5, QUIET));
}
TEST(PawnGen, QuietPromotions) {
    Board b = make_board("Pe7");

    MoveList ml;
    generate_pseudo_legal(b, ml);

    ASSERT_EQ(ml.count, 4);

    int flags = 0;

    for (Move m : ml) {
        EXPECT_EQ(m.from(), E7);
        EXPECT_EQ(m.to(), E8);
        EXPECT_TRUE(m.is_promotion());
        EXPECT_FALSE(m.is_capture());

        flags |= 1 << m.flags();
    }

    EXPECT_EQ(flags, 0xF00);
}
TEST(PawnGen, PromotionWithCaptures) {
    const Board positions[] = {
        make_board("Pe7 rd8 rf8"),
        make_board("pb2 Ra1 Rc1", BLACK)
    };

    for (const Board& b : positions) {
        MoveList ml;
        generate_pseudo_legal(b, ml);

        ASSERT_EQ(ml.count, 12);

        int captures = 0;
        int quiets = 0;

        for (Move m : ml) {
            EXPECT_TRUE(m.is_promotion());

            if (m.is_capture())
                ++captures;
            else
                ++quiets;
        }

        EXPECT_EQ(captures, 8);
        EXPECT_EQ(quiets, 4);
    }
}
TEST(PawnGen, EnPassantGenerated) {
    Board b = make_board("Pe5 pd7", BLACK);

    b.make_move(Move(D7, D5, DOUBLE_PUSH));

    EXPECT_EQ(b.ep_square, D6);

    MoveList ml;
    generate_pseudo_legal(b, ml);

    ASSERT_EQ(ml.count, 2);

    int ep = 0;

    for (Move m : ml) {
        if (m.flags() == EP_CAPTURE) {
            ++ep;
            EXPECT_EQ(m.from(), E5);
            EXPECT_EQ(m.to(), D6);
        }
    }

    EXPECT_EQ(ep, 1);

    b.remove_piece(BLACK, PAWN, D5);
    ml.count = 0;

    generate_pseudo_legal(b, ml);

    ASSERT_EQ(ml.count, 1);
    EXPECT_EQ(ml.moves[0], Move(E5, E6, QUIET));
}
TEST(SpecialMoves, CastlingRoundTrip) {
    for (Color us : {WHITE, BLACK}) {
        Board b = make_board("Ke1 Ra1 Rh1 ke8 ra8 rh8", us);
        b.castling_rights = ALL_CASTLING;

        Board original = b;
        int k = us == WHITE ? E1 : E8;

        for (bool kingside : {true, false}) {
            Move m(k, kingside ? k + 2 : k - 2,
                   kingside ? KING_CASTLE : QUEEN_CASTLE);

            b.make_move(m);

            EXPECT_TRUE(test_bit(b.pieces[us][KING], m.to()));
            EXPECT_TRUE(test_bit(b.pieces[us][ROOK],
                                 kingside ? k + 1 : k - 1));
            EXPECT_FALSE(test_bit(b.occupied,
                                  kingside ? k + 3 : k - 4));
            EXPECT_EQ(b.castling_rights,
                      us == WHITE ? 12 : 3);

            EXPECT_TRUE(b.is_consistent());

            b.unmake_move(m);

            EXPECT_TRUE(b.is_consistent());
            EXPECT_TRUE(same_position(b, original));
        }
    }
}
TEST(SpecialMoves, CastlingRightsLoss) {
    Board b = make_board("Ke1 Ra1 Rh1 ke8");
    b.castling_rights = WHITE_OO | WHITE_OOO;

    Board original = b;

    Move rook(H1, H2, QUIET);
    b.make_move(rook);
    EXPECT_EQ(b.castling_rights, WHITE_OOO);
    b.unmake_move(rook);
    EXPECT_TRUE(same_position(b, original));

    Move king(E1, E2, QUIET);
    b.make_move(king);
    EXPECT_EQ(b.castling_rights, 0);
    b.unmake_move(king);
    EXPECT_TRUE(same_position(b, original));

    b = make_board("Ke1 Bg7 ke8 rh8");
    b.castling_rights = BLACK_OO;
    original = b;

    Move capture(G7, H8, CAPTURE);
    b.make_move(capture);

    EXPECT_EQ(b.castling_rights, 0);
    EXPECT_TRUE(b.is_consistent());

    b.unmake_move(capture);

    EXPECT_TRUE(b.is_consistent());
    EXPECT_TRUE(same_position(b, original));
}
static int count_castles(const Board& b) {
    MoveList ml;
    generate_pseudo_legal(b, ml);

    int count = 0;

    for (Move m : ml) {
        if (m.flags() == KING_CASTLE ||
            m.flags() == QUEEN_CASTLE)
            ++count;
    }

    return count;
}
TEST(SpecialMoves, CastlingConditions) {
    Board b = make_board("Ke1 Ra1 Rh1 ke8");
    b.castling_rights = WHITE_OO | WHITE_OOO;

    EXPECT_EQ(count_castles(b), 2);

    b.put_piece(BLACK, ROOK, F8);
    EXPECT_EQ(count_castles(b), 1);
    b.remove_piece(BLACK, ROOK, F8);

    b.put_piece(BLACK, ROOK, E7);
    EXPECT_EQ(count_castles(b), 0);
    b.remove_piece(BLACK, ROOK, E7);

    b.put_piece(WHITE, KNIGHT, B1);
    EXPECT_EQ(count_castles(b), 1);
    b.remove_piece(WHITE, KNIGHT, B1);

    b.put_piece(BLACK, ROOK, B8);
    EXPECT_EQ(count_castles(b), 2);
    b.remove_piece(BLACK, ROOK, B8);

    b.put_piece(BLACK, ROOK, G8);
    EXPECT_EQ(count_castles(b), 1);
    b.remove_piece(BLACK, ROOK, G8);

    b.remove_piece(WHITE, ROOK, H1);
    EXPECT_EQ(count_castles(b), 1);

    b.castling_rights = 0;
    EXPECT_EQ(count_castles(b), 0);
}
TEST(SpecialMoves, BlackCastling) {
    Board b = make_board("Ke1 ke8 ra8 rh8", BLACK);
    b.castling_rights = BLACK_OO | BLACK_OOO;

    EXPECT_EQ(count_castles(b), 2);

    b.put_piece(WHITE, ROOK, D1);
    EXPECT_EQ(count_castles(b), 1);
    b.remove_piece(WHITE, ROOK, D1);

    b.put_piece(WHITE, ROOK, E2);
    EXPECT_EQ(count_castles(b), 0);
}
TEST(SpecialMoves, EnPassantRoundTrip) {
    for (Color us : {WHITE, BLACK}) {
        Board b = us == WHITE
            ? make_board("Ke1 Pe5 pd5 ke8", WHITE)
            : make_board("Ke1 Pd4 pe4 ke8", BLACK);

        const int from = us == WHITE ? E5 : E4;
        const int to = us == WHITE ? D6 : D3;
        const int captured = us == WHITE ? D5 : D4;

        b.ep_square = to;
        Board original = b;

        Move m(from, to, EP_CAPTURE);
        b.make_move(m);

        EXPECT_TRUE(test_bit(b.pieces[us][PAWN], to));
        EXPECT_FALSE(test_bit(b.occupied, captured));
        EXPECT_FALSE(test_bit(b.occupied, from));
        EXPECT_EQ(b.ep_square, SQ_NONE);
        EXPECT_EQ(b.halfmove_clock, 0);
        EXPECT_TRUE(b.is_consistent());

        b.unmake_move(m);

        EXPECT_TRUE(b.is_consistent());
        EXPECT_TRUE(same_position(b, original));
    }
}
TEST(SpecialMoves, PromotionRoundTrip) {
    for (Color us : {WHITE, BLACK}) {
        Board b = us == WHITE
            ? make_board("Ke1 Pa7 rb8 ke8", WHITE)
            : make_board("Ke1 Rb1 pa2 ke8", BLACK);

        Board original = b;

        const int from = us == WHITE ? A7 : A2;

        for (bool capture : {false, true}) {
            const int to = us == WHITE
                ? (capture ? B8 : A8)
                : (capture ? B1 : A1);

            const int base = capture ? PROMO_CAP_N : PROMO_N;

            for (int i = 0; i < 4; ++i) {
                Move m(from, to, base + i);

                b.make_move(m);

                EXPECT_TRUE(test_bit(
                    b.pieces[us][PieceType(KNIGHT + i)], to));

                EXPECT_EQ(b.pieces[us][PAWN], 0ULL);
                EXPECT_TRUE(b.is_consistent());

                if (capture) {
    EXPECT_EQ(b.pieces[~us][ROOK], 0ULL);
}

                b.unmake_move(m);

                EXPECT_TRUE(b.is_consistent());
                EXPECT_TRUE(same_position(b, original));
            }
        }
    }
}
TEST(Legality, StartPosition) {
    Board b;
    b.set_start_position();

    Board original = b;

    MoveList ml;
    generate_legal(b, ml);

    EXPECT_EQ(ml.count, 20);
    EXPECT_TRUE(same_position(b, original));
    EXPECT_TRUE(b.is_consistent());
    EXPECT_TRUE(b.history.empty());
}
TEST(Legality, PinnedRookStaysOnFile) {
    Board b = make_board("Ke1 Re2 ka8 re8");

    MoveList ml;
    generate_legal(b, ml);

    EXPECT_EQ(ml.count, 10);

    int rook_moves = 0;
    int king_moves = 0;

    for (Move m : ml) {
        if (m.from() == E2) {
            EXPECT_EQ(file_of(m.to()), 4);
            ++rook_moves;
        } else {
            EXPECT_EQ(m.from(), E1);
            ++king_moves;
        }
    }

    EXPECT_EQ(rook_moves, 6);
    EXPECT_EQ(king_moves, 4);
}
TEST(Legality, CheckEvasion) {
    Board b = make_board("Ke1 ka8 re8");

    EXPECT_TRUE(in_check(b, WHITE));

    MoveList ml;
    generate_legal(b, ml);

    EXPECT_EQ(ml.count, 4);

    Bitboard targets = 0;

    for (Move m : ml) {
        EXPECT_EQ(m.from(), E1);
        targets |= bit(m.to());
    }

    EXPECT_EQ(targets,
        bit(D1) | bit(D2) | bit(F1) | bit(F2));
}
TEST(Legality, KingCaptureSafety) {
    Board b = make_board("Ke1 qe2 re8 ka8");

    MoveList ml;
    generate_legal(b, ml);

    EXPECT_EQ(ml.count, 0);
    EXPECT_TRUE(is_checkmate(b));

    b.remove_piece(BLACK, ROOK, E8);

    ml.count = 0;
    generate_legal(b, ml);

    ASSERT_EQ(ml.count, 1);

    EXPECT_EQ(ml.moves[0], Move(E1, E2, CAPTURE));
    EXPECT_FALSE(is_checkmate(b));
}
TEST(Legality, FoolsMateIsCheckmate) {
    Board b;
    b.set_start_position();

    b.make_move(Move(F2, F3, QUIET));
    b.make_move(Move(E7, E5, DOUBLE_PUSH));
    b.make_move(Move(G2, G4, DOUBLE_PUSH));
    b.make_move(Move(D8, H4, QUIET));

    EXPECT_TRUE(in_check(b, WHITE));
    EXPECT_TRUE(is_checkmate(b));
    EXPECT_FALSE(is_stalemate(b));
    EXPECT_FALSE(has_legal_moves(b));
}
TEST(Legality, StalemateDetected) {
    Board b = make_board("Qf7 Kg6 kh8", BLACK);

    EXPECT_FALSE(in_check(b, BLACK));
    EXPECT_FALSE(has_legal_moves(b));

    EXPECT_TRUE(is_stalemate(b));
    EXPECT_FALSE(is_checkmate(b));
}
TEST(Legality, EnPassantExposesKing) {
    Board b = make_board("Kh5 Pg5 pf5 ra5 ka8");
    b.ep_square = F6;

    MoveList pseudo;
    generate_pseudo_legal(b, pseudo);

    bool ep_generated = false;

    for (Move m : pseudo) {
        if (m.flags() == EP_CAPTURE)
            ep_generated = true;
    }

    EXPECT_TRUE(ep_generated);

    Board original = b;

    MoveList legal;
    generate_legal(b, legal);

    for (Move m : legal) {
        EXPECT_NE(m.flags(), EP_CAPTURE);
    }

    EXPECT_TRUE(same_position(b, original));
    EXPECT_TRUE(b.is_consistent());
}
TEST(Legality, RandomPlayoutsNeverLeaveKingInCheck) {
    std::mt19937 rng(12345);

    for (int game = 0; game < 200; ++game) {
        Board b;
        b.set_start_position();

        for (int ply = 0; ply < 120; ++ply) {
            MoveList ml;
            generate_legal(b, ml);

            if (ml.count == 0)
                break;

            Move m = ml.moves[rng() % ml.count];
            const Color mover = b.side_to_move;

            if (ply % 10 == 0) {
                Board original = b;

                b.make_move(m);

                ASSERT_FALSE(in_check(b, mover))
                    << m.to_uci();

                ASSERT_TRUE(b.is_consistent());

                b.unmake_move(m);

                ASSERT_TRUE(same_position(b, original));
                ASSERT_TRUE(b.is_consistent());
                ASSERT_EQ(b.history.size(),
                          original.history.size());
            }

            b.make_move(m);

            ASSERT_FALSE(in_check(b, mover))
                << "Game: " << game
                << ", Ply: " << ply
                << ", Move: " << m.to_uci();

            ASSERT_TRUE(b.is_consistent());
        }
    }
}