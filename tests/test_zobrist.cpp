#include <gtest/gtest.h>
#include <set>
#include "board.h"
#include "zobrist.h"

TEST(Zobrist, KeyInitialization) {
    zobrist::init();

    std::set<std::uint64_t> keys;

    for (int c = 0; c < COLOR_NB; ++c) {
        for (int p = 0; p < PIECE_TYPE_NB; ++p) {
            for (int sq = 0; sq < 64; ++sq) {
                keys.insert(zobrist::piece[c][p][sq]);
            }
        }
    }

    keys.insert(zobrist::side);

    for (int i = 0; i < 16; ++i) {
        keys.insert(zobrist::castling[i]);
    }

    for (int i = 0; i < 8; ++i) {
        keys.insert(zobrist::en_passant[i]);
    }

    EXPECT_EQ(keys.size(), 793U);
    EXPECT_EQ(keys.count(0), 0U);
}

TEST(Zobrist, IdenticalPositions) {
    Board a;
    Board b;

    a.set_start_position();
    b.set_start_position();

    EXPECT_EQ(a.hash, b.hash);
    EXPECT_EQ(a.hash, zobrist::compute(a));
    EXPECT_EQ(b.hash, zobrist::compute(b));

    zobrist::init();

    EXPECT_EQ(a.hash, zobrist::compute(a));
}

TEST(Zobrist, KingsOnly) {
    Board b;

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/8/8/8/8/4K3 w - - 0 1"
    ));

    std::uint64_t expected =
        zobrist::piece[WHITE][KING][E1] ^
        zobrist::piece[BLACK][KING][E8] ^
        zobrist::castling[0];

    EXPECT_EQ(b.hash, expected);
    EXPECT_EQ(zobrist::compute(b), expected);
}
TEST(Zobrist, PiecePositions) {
    Board a;
    Board b;

    ASSERT_TRUE(a.set_fen("4k3/8/8/8/8/8/8/1N2K3 w - - 0 1"));
    ASSERT_TRUE(b.set_fen("4k3/8/8/8/8/2N5/8/4K3 w - - 0 1"));

    EXPECT_NE(a.hash, b.hash);
    EXPECT_EQ(
        a.hash ^ b.hash,
        zobrist::piece[WHITE][KNIGHT][B1] ^
        zobrist::piece[WHITE][KNIGHT][C3]
    );
}

TEST(Zobrist, SideToMove) {
    Board a;
    Board b;

    ASSERT_TRUE(a.set_fen("4k3/8/8/8/8/8/8/4K3 w - - 0 1"));
    ASSERT_TRUE(b.set_fen("4k3/8/8/8/8/8/8/4K3 b - - 0 1"));

    EXPECT_NE(a.hash, b.hash);
    EXPECT_EQ(a.hash ^ b.hash, zobrist::side);
}

TEST(Zobrist, CastlingRights) {
    Board a;
    Board b;

    ASSERT_TRUE(a.set_fen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"));
    ASSERT_TRUE(b.set_fen("r3k2r/8/8/8/8/8/8/R3K2R w - - 0 1"));

    EXPECT_NE(a.hash, b.hash);
    EXPECT_EQ(
        a.hash ^ b.hash,
        zobrist::castling[15] ^ zobrist::castling[0]
    );
}

TEST(Zobrist, EnPassant) {
    Board a;
    Board b;

    ASSERT_TRUE(a.set_fen("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1"));
    ASSERT_TRUE(b.set_fen("4k3/8/8/3pP3/8/8/8/4K3 w - - 0 1"));

    EXPECT_NE(a.hash, b.hash);
    EXPECT_EQ(a.hash ^ b.hash, zobrist::en_passant[3]);
}

TEST(Zobrist, ClocksIgnored) {
    Board a;
    Board b;

    ASSERT_TRUE(a.set_fen("4k3/8/8/8/8/8/8/4K3 w - - 0 1"));
    ASSERT_TRUE(b.set_fen("4k3/8/8/8/8/8/8/4K3 w - - 16 10"));

    EXPECT_EQ(a.hash, b.hash);
}