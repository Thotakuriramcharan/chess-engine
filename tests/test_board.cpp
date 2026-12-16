#include <gtest/gtest.h>
#include "bitboard.h"
#include "board.h"
#include "move_generator.h"
#include "zobrist.h"
TEST(BitboardTest, SetClearTest) {
    Bitboard b = 0;
    set_bit(b, E4);
    EXPECT_TRUE(test_bit(b, E4));
    EXPECT_EQ(popcount(b), 1);
    clear_bit(b, E4);
    EXPECT_EQ(b, 0ULL);
}

TEST(BitboardTest, FileRankMasks) {
    EXPECT_EQ(popcount(FILE_A), 8);
    EXPECT_EQ(popcount(RANK_4), 8);
    EXPECT_EQ(FILE_A & RANK_1, bit(A1));
    EXPECT_EQ(FILE_H & RANK_8, bit(H8));
}

TEST(BitboardTest, LsbMsbPop) {
    Bitboard b = bit(3) | bit(4) | bit(6);
    EXPECT_EQ(lsb(b), 3);
    EXPECT_EQ(msb(b), 6);
    EXPECT_EQ(pop_lsb(b), 3);
    EXPECT_EQ(pop_lsb(b), 4);
    EXPECT_EQ(pop_lsb(b), 6);
    EXPECT_EQ(b, 0ULL);
}

TEST(BitboardTest, ShiftsDoNotWrap) {
    EXPECT_EQ(east(bit(H1)), 0ULL);
    EXPECT_EQ(west(bit(A1)), 0ULL);
    EXPECT_EQ(north(RANK_8), 0ULL);
    EXPECT_EQ(south(RANK_1), 0ULL);
    EXPECT_EQ(north_east(bit(H4)), 0ULL);
    EXPECT_EQ(north_west(bit(A4)), 0ULL);
    EXPECT_EQ(north_east(bit(B2)), bit(C3));
    EXPECT_EQ(south_west(bit(B2)), bit(A1));
}

TEST(BitboardTest, ToggleBit) {
    Bitboard b = bit(E4);
    toggle_bit(b, E4);
    EXPECT_EQ(b, 0ULL);
    toggle_bit(b, E4);
    EXPECT_EQ(b, bit(E4));
}

TEST(BitboardTest, SquareConversion) {
    EXPECT_EQ(file_of(E4), 4);
    EXPECT_EQ(rank_of(E4), 3);
    EXPECT_EQ(make_square(4, 3), E4);
}

TEST(BitboardTest, Printing) {
    EXPECT_EQ(bitboard_to_string(FILE_A | RANK_1),
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 1 1 1 1 1 1 1 \n"
        "a b c d e f g h\n");
}
TEST(BoardTest, StartPosition) {
    Board b;
    b.set_start_position();

    EXPECT_EQ(b.pieces[WHITE][PAWN], RANK_2);
    EXPECT_EQ(b.pieces[BLACK][PAWN], RANK_7);

    EXPECT_EQ(b.by_color[WHITE], RANK_1 | RANK_2);
    EXPECT_EQ(b.by_color[BLACK], RANK_7 | RANK_8);

    EXPECT_EQ(b.pieces[WHITE][KING], bit(E1));
    EXPECT_EQ(b.pieces[BLACK][QUEEN], bit(D8));
    EXPECT_EQ(b.pieces[WHITE][KNIGHT], bit(B1) | bit(G1));

    EXPECT_EQ(popcount(b.occupied), 32);
    EXPECT_EQ(b.side_to_move, WHITE);
    EXPECT_EQ(b.castling_rights, ALL_CASTLING);
    EXPECT_EQ(b.ep_square, SQ_NONE);
    EXPECT_EQ(b.halfmove_clock, 0);
    EXPECT_EQ(b.fullmove_number, 1);

    EXPECT_TRUE(b.is_consistent());
}
TEST(BoardTest, PutRemovePiece) {
    Board b;

    b.put_piece(BLACK, ROOK, H5);

    EXPECT_EQ(b.pieces[BLACK][ROOK], bit(H5));
    EXPECT_EQ(b.by_color[BLACK], bit(H5));
    EXPECT_EQ(b.occupied, bit(H5));

    EXPECT_EQ(b.piece_type_at(H5), ROOK);
    EXPECT_EQ(b.color_at(H5), BLACK);
    EXPECT_TRUE(b.is_consistent());

    b.remove_piece(BLACK, ROOK, H5);

    EXPECT_EQ(b.pieces[BLACK][ROOK], 0ULL);
    EXPECT_EQ(b.by_color[BLACK], 0ULL);
    EXPECT_EQ(b.occupied, 0ULL);
    EXPECT_EQ(b.piece_type_at(H5), NO_PIECE_TYPE);
    EXPECT_TRUE(b.is_consistent());
}
TEST(BoardTest, SquareNames) {
    EXPECT_EQ(square_name(0), "a1");
    EXPECT_EQ(square_name(63), "h8");
    EXPECT_EQ(square_name(28), "e4");

    EXPECT_EQ(parse_square("e4"), 28);
    EXPECT_EQ(parse_square("a1"), 0);
    EXPECT_EQ(parse_square("h8"), 63);

    EXPECT_EQ(parse_square("i9"), SQ_NONE);
    EXPECT_EQ(parse_square(""), SQ_NONE);

    for (int sq = 0; sq < 64; ++sq) {
        EXPECT_EQ(parse_square(square_name(sq)), sq);
    }
}
TEST(BoardTest, ClearBoard) {
    Board b;
    b.set_start_position();
    b.clear();

    for (int c = 0; c < COLOR_NB; ++c) {
        for (int pt = 0; pt < PIECE_TYPE_NB; ++pt) {
            EXPECT_EQ(b.pieces[c][pt], 0ULL);
        }

        EXPECT_EQ(b.by_color[c], 0ULL);
    }

    EXPECT_EQ(b.occupied, 0ULL);
    EXPECT_EQ(b.side_to_move, WHITE);
    EXPECT_EQ(b.castling_rights, 0);
    EXPECT_EQ(b.ep_square, SQ_NONE);
    EXPECT_EQ(b.halfmove_clock, 0);
    EXPECT_EQ(b.fullmove_number, 1);
    EXPECT_EQ(b.hash, zobrist::compute(b));

    EXPECT_TRUE(b.is_consistent());
}
TEST(BoardTest, DetectInconsistency) {
    Board b;
    b.set_start_position();

    EXPECT_TRUE(b.is_consistent());

    b.occupied &= ~bit(E1);

    EXPECT_FALSE(b.is_consistent());

    b.set_start_position();

    b.pieces[WHITE][QUEEN] |= bit(E1);

    EXPECT_FALSE(b.is_consistent());
}
TEST(MoveTest, EncodingRoundTrip) {
    Move m(E2, E4, DOUBLE_PUSH);

    EXPECT_EQ(m.from(), E2);
    EXPECT_EQ(m.to(), E4);
    EXPECT_EQ(m.flags(), DOUBLE_PUSH);
    EXPECT_FALSE(m.is_capture());
    EXPECT_FALSE(m.is_promotion());
    EXPECT_EQ(m.to_uci(), "e2e4");
    EXPECT_EQ(sizeof(Move), 2U);

    for (int from = 0; from < 64; ++from) {
        for (int to = 0; to < 64; ++to) {
            for (int flag = 0; flag < 16; ++flag) {
                Move move(from, to, flag);

                EXPECT_EQ(move.from(), from);
                EXPECT_EQ(move.to(), to);
                EXPECT_EQ(move.flags(), flag);
            }
        }
    }
}
TEST(MoveTest, FlagsAndUCI) {
    Move promotion(A7, A8, PROMO_Q);

    EXPECT_TRUE(promotion.is_promotion());
    EXPECT_FALSE(promotion.is_capture());
    EXPECT_EQ(promotion.to_uci(), "a7a8q");

    Move capture(B7, A8, PROMO_CAP_N);

    EXPECT_TRUE(capture.is_capture());
    EXPECT_TRUE(capture.is_promotion());
    EXPECT_EQ(capture.to_uci(), "b7a8n");

    EXPECT_TRUE(Move(E5, F6, EP_CAPTURE).is_capture());
    EXPECT_EQ(Move(E1, G1, KING_CASTLE).to_uci(), "e1g1");
    EXPECT_TRUE(Move().is_none());
    EXPECT_EQ(Move().to_uci(), "0000");
}
TEST(MoveTest, MoveListOperations) {
    MoveList ml;

    EXPECT_EQ(ml.count, 0);

    ml.add(Move(E2, E4, DOUBLE_PUSH));
    ml.add(Move(G1, F3, QUIET));

    EXPECT_EQ(ml.count, 2);
    EXPECT_EQ(ml.moves[0].to_uci(), "e2e4");
    EXPECT_EQ(ml.moves[1].to_uci(), "g1f3");

    int count = 0;

    for (Move m : ml) {
        EXPECT_FALSE(m.is_none());
        ++count;
    }

    EXPECT_EQ(count, 2);
}
TEST(MakeUnmakeTest, DoublePushRoundTrip) {
    Board b, ref;

    b.set_start_position();
    ref.set_start_position();

    Move m(E2, E4, DOUBLE_PUSH);

    b.make_move(m);

    EXPECT_TRUE(test_bit(b.pieces[WHITE][PAWN], E4));
    EXPECT_FALSE(test_bit(b.pieces[WHITE][PAWN], E2));

    EXPECT_EQ(b.ep_square, E3);
    EXPECT_EQ(b.side_to_move, BLACK);
    EXPECT_EQ(b.halfmove_clock, 0);
    EXPECT_EQ(b.fullmove_number, 1);
    EXPECT_EQ(b.history.size(), 1U);

    EXPECT_TRUE(b.is_consistent());

    b.unmake_move(m);

    EXPECT_TRUE(same_position(b, ref));
    EXPECT_TRUE(b.history.empty());
}
TEST(MakeUnmakeTest, CaptureRoundTrip) {
    Board b;

    b.put_piece(WHITE, KNIGHT, D4);
    b.put_piece(BLACK, PAWN, E6);
    b.halfmove_clock = 5;

    Board ref = b;

    Move m(D4, E6, CAPTURE);

    b.make_move(m);

    EXPECT_EQ(b.piece_type_at(E6), KNIGHT);
    EXPECT_EQ(b.color_at(E6), WHITE);
    EXPECT_EQ(b.by_color[BLACK], 0ULL);
    EXPECT_EQ(b.halfmove_clock, 0);
    EXPECT_EQ(b.history.back().captured, PAWN);

    EXPECT_TRUE(b.is_consistent());

    b.unmake_move(m);

    EXPECT_EQ(b.piece_type_at(D4), KNIGHT);
    EXPECT_EQ(b.piece_type_at(E6), PAWN);
    EXPECT_EQ(b.color_at(E6), BLACK);

    EXPECT_TRUE(same_position(b, ref));
    EXPECT_TRUE(b.history.empty());
}
TEST(MakeUnmakeTest, QuietSequenceRestoresBoard) {
    Board b, ref;

    b.set_start_position();
    ref.set_start_position();

    Move seq[3] = {
        Move(E2, E4, DOUBLE_PUSH),
        Move(E7, E5, DOUBLE_PUSH),
        Move(G1, F3, QUIET)
    };

    b.make_move(seq[0]);

    EXPECT_EQ(b.ep_square, E3);
    EXPECT_EQ(b.fullmove_number, 1);

    b.make_move(seq[1]);

    EXPECT_EQ(b.ep_square, E6);
    EXPECT_EQ(b.fullmove_number, 2);

    b.make_move(seq[2]);

    EXPECT_EQ(b.side_to_move, BLACK);
    EXPECT_EQ(b.ep_square, SQ_NONE);
    EXPECT_EQ(b.halfmove_clock, 1);
    EXPECT_EQ(b.history.size(), 3U);

    EXPECT_TRUE(b.is_consistent());

    for (int i = 2; i >= 0; --i) {
        b.unmake_move(seq[i]);
        EXPECT_TRUE(b.is_consistent());
    }

    EXPECT_TRUE(same_position(b, ref));
    EXPECT_TRUE(b.history.empty());
    EXPECT_EQ(b.fullmove_number, 1);
    EXPECT_EQ(b.halfmove_clock, 0);
}
TEST(Fen, RoundTrips) {
    const std::string fens[] = {
        START_FEN,
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3",
        "4k3/8/8/8/8/8/8/4K3 b - - 17 42"
    };

    for (const std::string& fen : fens) {
        Board b;

        ASSERT_TRUE(b.set_fen(fen)) << fen;

        EXPECT_EQ(b.to_fen(), fen);
        EXPECT_TRUE(b.is_consistent());
        EXPECT_TRUE(b.history.empty());
    }
}
TEST(Fen, StartPosition) {
    Board b;

    ASSERT_TRUE(b.set_fen(START_FEN));

    EXPECT_EQ(popcount(b.occupied), 32);
    EXPECT_EQ(b.by_color[WHITE], RANK_1 | RANK_2);
    EXPECT_EQ(b.by_color[BLACK], RANK_7 | RANK_8);

    EXPECT_EQ(b.pieces[WHITE][PAWN], RANK_2);
    EXPECT_EQ(b.pieces[BLACK][PAWN], RANK_7);

    EXPECT_EQ(b.pieces[WHITE][KING], bit(E1));
    EXPECT_EQ(b.pieces[BLACK][KING], bit(E8));

    EXPECT_EQ(b.castling_rights, ALL_CASTLING);
    EXPECT_EQ(b.side_to_move, WHITE);
    EXPECT_EQ(b.ep_square, SQ_NONE);
    EXPECT_EQ(b.halfmove_clock, 0);
    EXPECT_EQ(b.fullmove_number, 1);

    Board start;
    start.set_start_position();

    EXPECT_TRUE(same_position(b, start));
    EXPECT_TRUE(b.is_consistent());
}
TEST(Fen, ReferenceMoveCounts) {
    const std::string fens[] = {
        START_FEN,
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"
    };

    const int expected[] = {20, 48, 14};

    init_attacks();

    for (int i = 0; i < 3; ++i) {
        Board b;

        ASSERT_TRUE(b.set_fen(fens[i]));

        Board original = b;

        MoveList ml;
        generate_legal(b, ml);

        EXPECT_EQ(ml.count, expected[i]) << fens[i];
        EXPECT_TRUE(same_position(b, original));
        EXPECT_TRUE(b.history.empty());
    }
}
TEST(Fen, EnPassant) {
    Board b;

    ASSERT_TRUE(b.set_fen(
        "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3"
    ));

    EXPECT_EQ(b.ep_square, F6);
    EXPECT_EQ(b.fullmove_number, 3);

    init_attacks();

    MoveList ml;
    generate_legal(b, ml);

    bool found = false;

    for (Move m : ml) {
        if (m == Move(E5, F6, EP_CAPTURE))
            found = true;
    }

    EXPECT_TRUE(found);
}
TEST(Fen, OptionalClocks) {
    Board b;

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/8/8/8/8/4K3 w - -"
    ));

    EXPECT_EQ(b.halfmove_clock, 0);
    EXPECT_EQ(b.fullmove_number, 1);

    EXPECT_EQ(
        b.to_fen(),
        "4k3/8/8/8/8/8/8/4K3 w - - 0 1"
    );

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/8/8/8/8/4K3 b - - 15"
    ));

    EXPECT_EQ(b.halfmove_clock, 15);
    EXPECT_EQ(b.fullmove_number, 1);
}
TEST(Fen, RejectsInvalid) {
    const std::string invalid[] = {
        "",
        "8/8/8/8/8/8/8/8 w - - 0 1",
        "4k3/8/8/8/8/8/8/4K2 w - - 0 1",
        "4k3/9/8/8/8/8/8/4K3 w - - 0 1",
        "4k3/8/8/8/8/8/8/4K3 x - - 0 1",
        "4k3/8/8/8/8/8/8/4K3 w Kz - 0 1",
        "4k3/8/8/8/8/8/8/8/4K3 w - - 0 1",
        "4k3/8/8/8/8/8/8/4K3 w - z9 0 1",
        "4k3/8/8/8/8/8/8/4K3 w - e4 0 1",
        "4k3/8/8/8/8/8/8/4K3 w - - -1 1",
        "4k3/8/8/8/8/8/8/4K3 w - - 0 0",
        "4k3/8/8/8/8/8/8/4K3 w - - abc 1",
        "4k3/8/8/8/8/8/8/4K3 w - - 0 1 extra",
        "4k3/8/8/8/8/8/8/3KK3 w - - 0 1",
        "4k3/8/8/8/8/8/8/3XK3 w - - 0 1",
        "4k3/8/8/8/8/8/8/4K3 w KK - 0 1"
    };

    for (const std::string& fen : invalid) {
        Board b;
        b.set_start_position();
        b.make_move(Move(E2, E4, DOUBLE_PUSH));

        EXPECT_FALSE(b.set_fen(fen)) << fen;

        Board empty;

        EXPECT_TRUE(same_position(b, empty));
        EXPECT_TRUE(b.history.empty());
        EXPECT_TRUE(b.is_consistent());
    }
}
TEST(Fen, ReloadClearsHistory) {
    Board b;
    b.set_start_position();

    b.make_move(Move(E2, E4, DOUBLE_PUSH));

    ASSERT_FALSE(b.history.empty());

    EXPECT_EQ(
        b.to_fen(),
        "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"
    );

    ASSERT_TRUE(b.set_fen(START_FEN));

    EXPECT_TRUE(b.history.empty());
    EXPECT_EQ(b.ep_square, SQ_NONE);
    EXPECT_EQ(b.to_fen(), START_FEN);
    EXPECT_TRUE(b.is_consistent());
}