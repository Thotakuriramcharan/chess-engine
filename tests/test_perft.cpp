#include <gtest/gtest.h>
#include <sstream>

#include "board.h"
#include "move_generator.h"

TEST(Perft, StartPosition) {
    init_attacks();

    Board b;
    b.set_start_position();

    Board original = b;

    const std::uint64_t expected[] = {
        1, 20, 400, 8902, 197281
    };

    for (int depth = 0; depth <= 4; ++depth) {
        EXPECT_EQ(perft(b, depth), expected[depth])
            << "Depth: " << depth;

        EXPECT_TRUE(same_position(b, original));
        EXPECT_TRUE(b.is_consistent());
        EXPECT_TRUE(b.history.empty());
    }
}

TEST(Perft, Kiwipete) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"
    ));

    Board original = b;

    const std::uint64_t expected[] = {
        1, 48, 2039, 97862
    };

    for (int depth = 1; depth <= 3; ++depth) {
        EXPECT_EQ(perft(b, depth), expected[depth])
            << "Depth: " << depth;

        EXPECT_TRUE(same_position(b, original));
        EXPECT_TRUE(b.is_consistent());
        EXPECT_TRUE(b.history.empty());
    }
}

TEST(Perft, TerminalPositions) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "7k/6Q1/6K1/8/8/8/8/8 b - - 0 1"
    ));

    EXPECT_TRUE(is_checkmate(b));
    EXPECT_EQ(perft(b, 0), 1ULL);
    EXPECT_EQ(perft(b, 1), 0ULL);
    EXPECT_EQ(perft(b, 2), 0ULL);

    ASSERT_TRUE(b.set_fen(
        "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"
    ));

    EXPECT_TRUE(is_stalemate(b));
    EXPECT_EQ(perft(b, 0), 1ULL);
    EXPECT_EQ(perft(b, 1), 0ULL);
}

TEST(Perft, DivideMatchesPerft) {
    init_attacks();

    Board b;
    b.set_start_position();

    Board original = b;

    std::ostringstream out;

    EXPECT_EQ(perft_divide(b, 3, out), 8902ULL);
    EXPECT_EQ(perft(b, 3), 8902ULL);

    const std::string result = out.str();

    EXPECT_NE(result.find("e2e4: 600\n"),
              std::string::npos);

    EXPECT_NE(result.find("Nodes searched: 8902"),
              std::string::npos);

    EXPECT_TRUE(same_position(b, original));
    EXPECT_TRUE(b.is_consistent());
    EXPECT_TRUE(b.history.empty());
}