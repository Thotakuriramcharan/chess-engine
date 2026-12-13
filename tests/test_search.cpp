#include <gtest/gtest.h>

#include "board.h"
#include "move_generator.h"
#include "search.h"

TEST(Search, FindsMateInOne) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1"
    ));

    SearchResult r = search(b, 1);

    EXPECT_EQ(r.best_move.to_uci(), "a1a8");
    EXPECT_EQ(r.score, MATE - 1);
    EXPECT_GT(r.score, MATE_BOUND);

    SearchResult deeper = search(b, 2);

    EXPECT_EQ(deeper.best_move.to_uci(), "a1a8");
    EXPECT_EQ(deeper.score, MATE - 1);

    b.make_move(r.best_move);

    EXPECT_TRUE(is_checkmate(b));
}
TEST(Search, CapturesFreeQueen) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1"
    ));

    SearchResult r = search(b, 2);

    EXPECT_EQ(r.best_move.to_uci(), "d1d5");
    EXPECT_GT(r.score, 450);
    EXPECT_LT(r.score, 600);

    SearchResult deeper = search(b, 3);

    EXPECT_EQ(deeper.best_move.to_uci(), "d1d5");
    EXPECT_GT(deeper.score, 450);
}
TEST(Search, BlackCapturesFreeQueen) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "3rk3/8/8/8/3Q4/8/8/4K3 b - - 0 1"
    ));

    SearchResult r = search(b, 2);

    EXPECT_EQ(r.best_move.to_uci(), "d8d4");
    EXPECT_GT(r.score, 450);
    EXPECT_LT(r.score, 600);
}
TEST(Search, TerminalPositions) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "7k/6Q1/6K1/8/8/8/8/8 b - - 0 1"
    ));

    SearchResult mate = search(b, 2);

    EXPECT_TRUE(mate.best_move.is_none());
    EXPECT_EQ(mate.score, -MATE);
    EXPECT_EQ(mate.nodes, 1ULL);

    ASSERT_TRUE(b.set_fen(
        "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"
    ));

    SearchResult stale = search(b, 2);

    EXPECT_TRUE(stale.best_move.is_none());
    EXPECT_EQ(stale.score, 0);
    EXPECT_EQ(stale.nodes, 1ULL);
}
TEST(Search, NodeCountsPlainNegamax) {
    init_attacks();

    Board b;
    b.set_start_position();

    EXPECT_EQ(search(b, 1).nodes, 21ULL);
    EXPECT_EQ(search(b, 2).nodes, 421ULL);
    EXPECT_EQ(search(b, 3).nodes, 9323ULL);
}
TEST(Search, PreservesBoardState) {
    init_attacks();

    Board b;
    b.set_start_position();

    Board start = b;

    Move first(E2, E4, DOUBLE_PUSH);

    b.make_move(first);

    Board original = b;

    SearchResult r = search(b, 3);

    EXPECT_FALSE(r.best_move.is_none());

    EXPECT_TRUE(same_position(b, original));
    EXPECT_TRUE(b.is_consistent());
    EXPECT_EQ(b.history.size(), original.history.size());

    b.unmake_move(first);

    EXPECT_TRUE(same_position(b, start));
    EXPECT_TRUE(b.history.empty());
}
TEST(Search, DepthAndStatistics) {
    init_attacks();

    Board b;
    b.set_start_position();

    SearchResult r = search(b, 0);

    EXPECT_EQ(r.depth, 1);
    EXPECT_EQ(r.nodes, 21ULL);
    EXPECT_FALSE(r.best_move.is_none());

    EXPECT_GE(r.time_ms, 0.0);
    EXPECT_GE(r.nps, 0.0);

    MoveList ml;
    generate_legal(b, ml);

    bool found = false;

    for (Move m : ml) {
        if (m == r.best_move)
            found = true;
    }

    EXPECT_TRUE(found);
}