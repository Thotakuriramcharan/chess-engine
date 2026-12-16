#include <gtest/gtest.h>
#include <set>
#include "board.h"
#include "zobrist.h"
#include <string>
#include "move_generator.h"
#include <random>
#include <vector>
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
static void check_hash_move(Board& b, const std::string& uci) {
    Board original = b;

    ASSERT_EQ(b.hash, zobrist::compute(b));

    MoveList moves;
    generate_legal(b, moves);

    for (Move m : moves) {
        if (m.to_uci() != uci)
            continue;

        b.make_move(m);

        EXPECT_EQ(b.hash, zobrist::compute(b)) << uci;

        b.unmake_move(m);

        EXPECT_EQ(b.hash, original.hash) << uci;
        EXPECT_EQ(b.hash, zobrist::compute(b)) << uci;
        EXPECT_TRUE(same_position(b, original)) << uci;

        return;
    }

    FAIL() << "Legal move not found: " << uci;
}
TEST(Zobrist, IncrementalQuietAndDoublePush) {
    Board b;
    b.set_start_position();

    check_hash_move(b, "b1c3");
    check_hash_move(b, "e2e4");
}

TEST(Zobrist, IncrementalCapture) {
    Board b;

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/3p4/4P3/8/8/4K3 w - - 0 1"
    ));

    check_hash_move(b, "e4d5");
}
TEST(Zobrist, IncrementalEnPassant) {
    Board b;

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1"
    ));

    check_hash_move(b, "e5d6");
    check_hash_move(b, "e1f1");
}

TEST(Zobrist, IncrementalPromotion) {
    Board b;

    ASSERT_TRUE(b.set_fen(
        "1r2k3/P7/8/8/8/8/8/4K3 w - - 0 1"
    ));

    for (char promotion : std::string("qrbn")) {
        check_hash_move(b, std::string("a7a8") + promotion);
        check_hash_move(b, std::string("a7b8") + promotion);
    }
}

TEST(Zobrist, IncrementalCastling) {
    Board b;

    ASSERT_TRUE(b.set_fen(
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"
    ));

    check_hash_move(b, "e1g1");
    check_hash_move(b, "e1c1");
    check_hash_move(b, "h1h2");
    check_hash_move(b, "a1a8");

    ASSERT_TRUE(b.set_fen(
        "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1"
    ));

    check_hash_move(b, "e8g8");
    check_hash_move(b, "e8c8");
}
static void walk_hash(Board& b, int depth) {
    ASSERT_EQ(b.hash, zobrist::compute(b));

    if (depth == 0)
        return;

    MoveList moves;
    generate_legal(b, moves);

    for (Move m : moves) {
        std::uint64_t before = b.hash;

        b.make_move(m);

        walk_hash(b, depth - 1);

        b.unmake_move(m);

        ASSERT_EQ(b.hash, before) << m.to_uci();
        ASSERT_EQ(b.hash, zobrist::compute(b));
    }
}

TEST(Zobrist, RecursiveValidation) {
    Board b;
    b.set_start_position();

    Board original = b;

    walk_hash(b, 3);

    EXPECT_TRUE(same_position(b, original));

    ASSERT_TRUE(b.set_fen(
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"
    ));

    original = b;

    walk_hash(b, 2);

    EXPECT_TRUE(same_position(b, original));
}
static void play_hash_move(Board& b, const std::string& uci) {
    MoveList moves;
    generate_legal(b, moves);

    for (Move m : moves) {
        if (m.to_uci() == uci) {
            b.make_move(m);
            ASSERT_EQ(b.hash, zobrist::compute(b));
            return;
        }
    }

    FAIL() << "Legal move not found: " << uci;
}

TEST(Zobrist, TranspositionEquality) {
    Board a;
    Board b;

    a.set_start_position();
    b.set_start_position();

    play_hash_move(a, "g1f3");
    play_hash_move(a, "g8f6");
    play_hash_move(a, "b1c3");
    play_hash_move(a, "b8c6");

    play_hash_move(b, "b1c3");
    play_hash_move(b, "b8c6");
    play_hash_move(b, "g1f3");
    play_hash_move(b, "g8f6");

    EXPECT_EQ(a.hash, b.hash);
    EXPECT_TRUE(same_position(a, b));
}
TEST(Zobrist, RandomPlayoutRoundTrip) {
    std::mt19937 rng(19);

    for (int game = 0; game < 6; ++game) {
        Board b;
        b.set_start_position();

        Board original = b;
        std::vector<Move> played;

        for (int ply = 0; ply < 64; ++ply) {
            MoveList moves;
            generate_legal(b, moves);

            std::vector<Move> legal(moves.begin(), moves.end());

            if (legal.empty())
                break;

            std::uniform_int_distribution<int> pick(
                0, static_cast<int>(legal.size()) - 1
            );

            Move m = legal[pick(rng)];

            b.make_move(m);
            played.push_back(m);

            ASSERT_EQ(b.hash, zobrist::compute(b));
        }

        while (!played.empty()) {
            b.unmake_move(played.back());
            played.pop_back();

            ASSERT_EQ(b.hash, zobrist::compute(b));
        }

        EXPECT_TRUE(same_position(b, original));
    }
}