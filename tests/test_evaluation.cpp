#include <gtest/gtest.h>
#include "zobrist.h"
#include "board.h"
#include "evaluation.h"

static Board mirror_position(const Board& b) {
    Board mirrored;

    mirrored.clear();

    for (int c = WHITE; c <= BLACK; ++c) {
        Color col = static_cast<Color>(c);

        for (int pt = PAWN; pt <= KING; ++pt) {
            Bitboard bb = b.pieces[col][pt];

            while (bb) {
                int sq = pop_lsb(bb);

                mirrored.put_piece(
                    ~col,
                    static_cast<PieceType>(pt),
                    sq ^ 56
                );
            }
        }
    }

    mirrored.side_to_move = ~b.side_to_move;

    mirrored.castling_rights =
        ((b.castling_rights & 3) << 2) |
        ((b.castling_rights & 12) >> 2);

    mirrored.ep_square =
        b.ep_square == SQ_NONE
            ? SQ_NONE
            : b.ep_square ^ 56;

    mirrored.halfmove_clock = b.halfmove_clock;
    mirrored.fullmove_number = b.fullmove_number;

    mirrored.hash = zobrist::compute(mirrored);
    return mirrored;
}
TEST(Eval, StartPositionIsZero) {
    Board b;
    b.set_start_position();

    EXPECT_EQ(evaluate(b), 0);

    b.side_to_move = BLACK;

    EXPECT_EQ(evaluate(b), 0);
}
TEST(Eval, ExtraQueenIsSideRelative) {
    Board b;

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/8/8/8/8/3QK3 w - - 0 1"
    ));

    int white_score = evaluate(b);

    EXPECT_GT(white_score, 800);
    EXPECT_EQ(white_score, 895);

    b.side_to_move = BLACK;

    EXPECT_LT(evaluate(b), -800);
    EXPECT_EQ(evaluate(b), -white_score);
}
TEST(Eval, WhitePawnAdvanceHelps) {
    Board a, b;

    ASSERT_TRUE(a.set_fen(
        "4k3/8/8/8/8/8/4P3/4K3 w - - 0 1"
    ));

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/8/4P3/8/8/4K3 w - - 0 1"
    ));

    EXPECT_EQ(evaluate(a), 80);
    EXPECT_EQ(evaluate(b), 120);

    EXPECT_GT(evaluate(b), evaluate(a));
}
TEST(Eval, BlackPawnAdvanceHelps) {
    Board a, b;

    ASSERT_TRUE(a.set_fen(
        "4k3/4p3/8/8/8/8/8/4K3 b - - 0 1"
    ));

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/4p3/8/8/8/4K3 b - - 0 1"
    ));

    EXPECT_EQ(evaluate(a), 80);
    EXPECT_EQ(evaluate(b), 120);

    EXPECT_GT(evaluate(b), evaluate(a));
}
TEST(Eval, CentralKnightIsBetter) {
    Board a, b;

    ASSERT_TRUE(a.set_fen(
        "4k3/8/8/8/8/8/8/N3K3 w - - 0 1"
    ));

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/8/3N4/8/8/4K3 w - - 0 1"
    ));

    EXPECT_EQ(evaluate(a), 270);
    EXPECT_EQ(evaluate(b), 340);

    EXPECT_GT(evaluate(b), evaluate(a));
}
TEST(Eval, MirrorSymmetry) {
    const std::string fens[] = {
        START_FEN,
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
        "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3"
    };

    for (const std::string& fen : fens) {
        Board b;

        ASSERT_TRUE(b.set_fen(fen)) << fen;

        Board original = b;
        Board mirrored = mirror_position(b);

        EXPECT_EQ(evaluate(b), evaluate(mirrored))
            << fen;

        EXPECT_TRUE(mirrored.is_consistent());
        EXPECT_TRUE(same_position(b, original));

        Board restored = mirror_position(mirrored);

        EXPECT_TRUE(same_position(b, restored));
    }
}
TEST(Eval, AllPieceSquareIndices) {
    for (int pt = PAWN; pt <= KING; ++pt) {
        for (int sq = 0; sq < 64; ++sq) {
            Board w, k;

            w.put_piece(
                WHITE,
                static_cast<PieceType>(pt),
                sq
            );

            k.put_piece(
                BLACK,
                static_cast<PieceType>(pt),
                sq ^ 56
            );

            w.side_to_move = WHITE;
            k.side_to_move = BLACK;

            int score = evaluate(w);

            EXPECT_EQ(score, evaluate(k))
                << "Piece: " << pt
                << " Square: " << sq;

            w.side_to_move = BLACK;

            EXPECT_EQ(evaluate(w), -score);
        }
    }
}