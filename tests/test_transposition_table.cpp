#include <gtest/gtest.h>
#include "board.h"
#include "transposition_table.h"
TEST(TT, StoreProbeRoundTrip) {
    TranspositionTable tt(1);

    tt.store(0x1234ULL, 5, 42, BOUND_EXACT,
             Move(E2, E4, DOUBLE_PUSH));

    TTEntry e;

    ASSERT_TRUE(tt.probe(0x1234ULL, e));

    EXPECT_EQ(e.key, 0x1234ULL);
    EXPECT_EQ(e.depth, 5);
    EXPECT_EQ(e.score, 42);
    EXPECT_EQ(e.bound, BOUND_EXACT);
    EXPECT_EQ(e.move.to_uci(), "e2e4");
}

TEST(TT, IndexCollisionAndReplacement) {
    TranspositionTable tt(1);

    std::uint64_t k1 = 0x1234ULL;
    std::uint64_t k2 = k1 + tt.size();

    TTEntry e;

    EXPECT_FALSE(tt.probe(k1, e));

    tt.store(k1, 7, 10, BOUND_LOWER, Move{});

    EXPECT_TRUE(tt.probe(k1, e));
    EXPECT_FALSE(tt.probe(k2, e));

    tt.store(k2, 2, 20, BOUND_UPPER, Move{});

    EXPECT_FALSE(tt.probe(k1, e));
    ASSERT_TRUE(tt.probe(k2, e));

    EXPECT_EQ(e.depth, 2);
    EXPECT_EQ(e.score, 20);
}

TEST(TT, BoundTypes) {
    TranspositionTable tt(1);
    TTEntry e;

    for (Bound bound : {BOUND_EXACT, BOUND_LOWER, BOUND_UPPER}) {
        tt.store(100, 4, -75, bound, Move{});

        ASSERT_TRUE(tt.probe(100, e));

        EXPECT_EQ(e.bound, bound);
        EXPECT_EQ(e.score, -75);
        EXPECT_EQ(e.move.to_uci(), Move{}.to_uci());
    }
}

TEST(TT, SizeAndResize) {
    TranspositionTable tt(1);

    EXPECT_EQ(tt.size(), 65536U);

    tt.store(100, 4, 50, BOUND_EXACT, Move{});

    tt.resize(3);

    EXPECT_EQ(tt.size(), 131072U);
    EXPECT_EQ(tt.size() & (tt.size() - 1), 0U);

    TTEntry e;
    EXPECT_FALSE(tt.probe(100, e));

    tt.resize(16);

    EXPECT_EQ(tt.size(), 1048576U);
}

TEST(TT, Clear) {
    TranspositionTable tt(1);

    tt.store(100, 3, 50, BOUND_EXACT, Move{});
    tt.store(200, 4, 80, BOUND_LOWER, Move{});

    tt.clear();

    TTEntry e;

    EXPECT_FALSE(tt.probe(100, e));
    EXPECT_FALSE(tt.probe(200, e));
    EXPECT_EQ(tt.size(), 65536U);
}

TEST(TT, SingleEntryTable) {
    TranspositionTable tt(0);

    EXPECT_EQ(tt.size(), 1U);

    tt.store(15, 4, 50, BOUND_EXACT, Move{});
    tt.store(25, 2, 30, BOUND_LOWER, Move{});

    TTEntry e;

    EXPECT_FALSE(tt.probe(15, e));
    EXPECT_TRUE(tt.probe(25, e));
}

TEST(TT, ZeroKey) {
    TranspositionTable tt(1);
    TTEntry e;

    EXPECT_FALSE(tt.probe(0, e));

    tt.store(0, 3, 40, BOUND_EXACT, Move{});

    ASSERT_TRUE(tt.probe(0, e));

    EXPECT_EQ(e.key, 0U);
    EXPECT_EQ(e.score, 40);

    tt.clear();

    EXPECT_FALSE(tt.probe(0, e));
}