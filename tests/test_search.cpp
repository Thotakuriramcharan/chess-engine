#include <gtest/gtest.h>
#include <algorithm>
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

    SearchOptions plain;
    plain.alpha_beta = false;

    EXPECT_EQ(search(b, 1, plain).nodes, 21ULL);
    EXPECT_EQ(search(b, 2, plain).nodes, 421ULL);
    EXPECT_EQ(search(b, 3, plain).nodes, 9323ULL);
    EXPECT_EQ(search(b, 4, plain).nodes, 206604ULL);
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
TEST(AlphaBeta, SameResultAsNegamax) {
    init_attacks();

    const char* fens[] = {
        START_FEN.c_str(),
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
        "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1",
        "4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1",
        "3rk3/8/8/8/3Q4/8/8/4K3 b - - 0 1",
        "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"
    };

    SearchOptions plain;
plain.alpha_beta = false;

SearchOptions unordered;
unordered.move_ordering = false;

    for (const char* fen : fens) {
        Board a, b;

        ASSERT_TRUE(a.set_fen(fen));
        ASSERT_TRUE(b.set_fen(fen));

        Board original = a;

        for (int depth = 1; depth <= 3; ++depth) {
            SearchResult nm = search(a, depth, plain);
            SearchResult ab = search(b, depth, unordered);

            EXPECT_EQ(nm.score, ab.score)
                << fen << " Depth: " << depth;

            EXPECT_EQ(nm.best_move, ab.best_move)
                << fen << " Depth: " << depth;

            EXPECT_LE(ab.nodes, nm.nodes)
                << fen << " Depth: " << depth;

            EXPECT_TRUE(same_position(a, original));
            EXPECT_TRUE(same_position(b, original));
        }
    }
}
TEST(AlphaBeta, ReducesNodesAtDepthFour) {
    init_attacks();

    Board b;
    b.set_start_position();

    SearchOptions plain;
    plain.alpha_beta = false;

    SearchOptions unordered;
    unordered.move_ordering = false;

    SearchResult nm = search(b, 4, plain);
    SearchResult ab = search(b, 4, unordered);

    EXPECT_EQ(nm.nodes, 206604ULL);
    EXPECT_EQ(ab.score, nm.score);
    EXPECT_EQ(ab.best_move, nm.best_move);
    EXPECT_LT(ab.nodes, nm.nodes / 2);
}
TEST(AlphaBeta, FindsMateAcrossDepths) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1"
    ));

    Board original = b;

    for (int depth = 1; depth <= 3; ++depth) {
        SearchResult r = search(b, depth);

        EXPECT_EQ(r.best_move.to_uci(), "a1a8");
        EXPECT_EQ(r.score, MATE - 1);
        EXPECT_TRUE(same_position(b, original));
    }
}
TEST(AlphaBeta, DeterministicResults) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"
    ));

    Board original = b;

    SearchResult first = search(b, 3);

    EXPECT_TRUE(same_position(b, original));

    SearchResult second = search(b, 3);

    EXPECT_EQ(first.best_move, second.best_move);
    EXPECT_EQ(first.score, second.score);
    EXPECT_EQ(first.nodes, second.nodes);

    EXPECT_TRUE(same_position(b, original));
    EXPECT_TRUE(b.is_consistent());
    EXPECT_TRUE(b.history.empty());
}
TEST(AlphaBeta, DeeperEndgameEquivalence) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"
    ));

    Board original = b;

    SearchOptions plain;
    plain.alpha_beta = false;

    SearchResult nm = search(b, 4, plain);
    SearchResult ab = search(b, 4);

    EXPECT_EQ(ab.score, nm.score);
    EXPECT_EQ(ab.best_move, nm.best_move);
    EXPECT_LE(ab.nodes, nm.nodes);

    EXPECT_TRUE(same_position(b, original));
    EXPECT_TRUE(b.is_consistent());
    EXPECT_TRUE(b.history.empty());
}
TEST(Ordering, SameScoreAcrossPositions) {
    init_attacks();

    const char* fens[] = {
        START_FEN.c_str(),
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
        "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1",
        "4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1",
        "3rk3/8/8/8/3Q4/8/8/4K3 b - - 0 1",
        "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"
    };

    SearchOptions off;
    off.move_ordering = false;

    for (const char* fen : fens) {
        Board b;

        ASSERT_TRUE(b.set_fen(fen));

        Board original = b;

        for (int depth = 1; depth <= 4; ++depth) {
            SearchResult unordered = search(b, depth, off);

            EXPECT_TRUE(same_position(b, original));
            EXPECT_TRUE(b.history.empty());

            SearchResult ordered = search(b, depth);

            EXPECT_EQ(ordered.score, unordered.score)
                << fen << " Depth: " << depth;

            EXPECT_TRUE(same_position(b, original));
            EXPECT_TRUE(b.is_consistent());
            EXPECT_TRUE(b.history.empty());
        }
    }
}
TEST(Ordering, SameScoreFewerNodesOnTactics) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"
    ));

    Board original = b;

    SearchOptions off;
    off.move_ordering = false;

    SearchResult unordered = search(b, 4, off);
    SearchResult ordered = search(b, 4);

    EXPECT_EQ(ordered.score, unordered.score);
    EXPECT_LT(ordered.nodes, unordered.nodes);

    EXPECT_TRUE(same_position(b, original));
    EXPECT_TRUE(b.is_consistent());
    EXPECT_TRUE(b.history.empty());
}
TEST(Ordering, CapturesAreFirst) {
    MoveList ml;

    Move q1(E2, E3, QUIET);
    Move c1(D4, E5, CAPTURE);
    Move q2(A2, A3, QUIET);
    Move c2(C4, D5, CAPTURE);
    Move q3(G1, F3, QUIET);

    ml.add(q1);
    ml.add(c1);
    ml.add(q2);
    ml.add(c2);
    ml.add(q3);

    std::stable_partition(
        ml.begin(), ml.end(),
        [](Move m) { return m.is_capture(); }
    );

    ASSERT_EQ(ml.count, 5);

    EXPECT_EQ(ml.moves[0], c1);
    EXPECT_EQ(ml.moves[1], c2);
    EXPECT_EQ(ml.moves[2], q1);
    EXPECT_EQ(ml.moves[3], q2);
    EXPECT_EQ(ml.moves[4], q3);
}
TEST(Ordering, EmptyMoveList) {
    MoveList ml;

    std::stable_partition(
        ml.begin(), ml.end(),
        [](Move m) { return m.is_capture(); }
    );

    EXPECT_EQ(ml.count, 0);
}
TEST(Ordering, NoCapturesPreservesOrder) {
    MoveList ml;

    ml.add(Move(E2, E3, QUIET));
    ml.add(Move(A2, A4, DOUBLE_PUSH));
    ml.add(Move(G1, F3, QUIET));

    MoveList original = ml;

    std::stable_partition(
        ml.begin(), ml.end(),
        [](Move m) { return m.is_capture(); }
    );

    ASSERT_EQ(ml.count, original.count);

    for (int i = 0; i < ml.count; ++i)
        EXPECT_EQ(ml.moves[i], original.moves[i]);
}
TEST(Ordering, AllCapturesPreserveOrder) {
    MoveList ml;

    ml.add(Move(D4, E5, CAPTURE));
    ml.add(Move(E5, D6, EP_CAPTURE));
    ml.add(Move(G7, H8, PROMO_CAP_Q));

    MoveList original = ml;

    std::stable_partition(
        ml.begin(), ml.end(),
        [](Move m) { return m.is_capture(); }
    );

    ASSERT_EQ(ml.count, original.count);

    for (int i = 0; i < ml.count; ++i) {
        EXPECT_TRUE(ml.moves[i].is_capture());
        EXPECT_EQ(ml.moves[i], original.moves[i]);
    }
}
TEST(Ordering, RepeatedOrderingIsIdempotent) {
    MoveList ml;

    ml.add(Move(E2, E3, QUIET));
    ml.add(Move(D4, E5, CAPTURE));
    ml.add(Move(A2, A3, QUIET));
    ml.add(Move(G7, H8, PROMO_CAP_Q));

    auto predicate = [](Move m) {
        return m.is_capture();
    };

    std::stable_partition(
        ml.begin(), ml.end(), predicate
    );

    MoveList once = ml;

    std::stable_partition(
        ml.begin(), ml.end(), predicate
    );

    ASSERT_EQ(ml.count, once.count);

    for (int i = 0; i < ml.count; ++i)
        EXPECT_EQ(ml.moves[i], once.moves[i]);
}
TEST(Ordering, TTQuietMoveFirst) {
    MoveList ml;

    Move q1(1, 18, QUIET);
    Move q2(6, 21, QUIET);
    Move c1(27, 36, CAPTURE);
    Move c2(28, 35, CAPTURE);

    ml.add(q1);
    ml.add(c1);
    ml.add(q2);
    ml.add(c2);

    order_moves(ml, q2);

    ASSERT_EQ(ml.count, 4);
    EXPECT_EQ(ml.moves[0], q2);
    EXPECT_EQ(ml.moves[1], c1);
    EXPECT_EQ(ml.moves[2], c2);
    EXPECT_EQ(ml.moves[3], q1);
}
TEST(Ordering, TTCaptureMoveFirst) {
    MoveList ml;

    Move q1(1, 18, QUIET);
    Move c1(27, 36, CAPTURE);
    Move c2(28, 35, CAPTURE);
    Move c3(29, 38, CAPTURE);

    ml.add(q1);
    ml.add(c1);
    ml.add(c2);
    ml.add(c3);

    order_moves(ml, c3);

    ASSERT_EQ(ml.count, 4);
    EXPECT_EQ(ml.moves[0], c3);
    EXPECT_EQ(ml.moves[1], c1);
    EXPECT_EQ(ml.moves[2], c2);
    EXPECT_EQ(ml.moves[3], q1);
}
TEST(Ordering, TTMissingMove) {
    MoveList ml;

    Move q1(1, 18, QUIET);
    Move q2(6, 21, QUIET);
    Move c1(27, 36, CAPTURE);
    Move missing(12, 28, DOUBLE_PUSH);

    ml.add(q1);
    ml.add(c1);
    ml.add(q2);

    order_moves(ml, missing);

    ASSERT_EQ(ml.count, 3);
    EXPECT_EQ(ml.moves[0], c1);
    EXPECT_EQ(ml.moves[1], q1);
    EXPECT_EQ(ml.moves[2], q2);
}
TEST(Ordering, TTMoveAlreadyFirst) {
    MoveList ml;

    Move c1(27, 36, CAPTURE);
    Move c2(28, 35, CAPTURE);
    Move q1(1, 18, QUIET);

    ml.add(c1);
    ml.add(c2);
    ml.add(q1);

    order_moves(ml, c1);

    ASSERT_EQ(ml.count, 3);
    EXPECT_EQ(ml.moves[0], c1);
    EXPECT_EQ(ml.moves[1], c2);
    EXPECT_EQ(ml.moves[2], q1);
}
TEST(Ordering, TTEmptyMoveList) {
    MoveList ml;

    order_moves(ml, Move(12, 28, DOUBLE_PUSH));

    EXPECT_EQ(ml.count, 0);
}
TEST(Ordering, TTOrderingIsIdempotent) {
    MoveList ml;

    Move q1(1, 18, QUIET);
    Move q2(6, 21, QUIET);
    Move c1(27, 36, CAPTURE);
    Move c2(28, 35, CAPTURE);

    ml.add(q1);
    ml.add(c1);
    ml.add(q2);
    ml.add(c2);

    order_moves(ml, q2);

    MoveList first = ml;

    order_moves(ml, q2);

    ASSERT_EQ(ml.count, first.count);

    for (int i = 0; i < ml.count; ++i) {
        EXPECT_EQ(ml.moves[i], first.moves[i]);
    }
}
TEST(TTSearch, SameScoreAsAlphaBeta) {
    Board b;
    b.set_start_position();

    SearchOptions off;
    off.use_tt = false;

    SearchOptions on;
    on.use_tt = true;

    for (int depth = 1; depth <= 4; ++depth) {
        auto a = search(b, depth, off);
        auto c = search(b, depth, on);

        EXPECT_EQ(a.score, c.score);
    }
}
TEST(TTSearch, RecordsStatistics) {
    Board b;
    b.set_start_position();

    SearchOptions opt;
    opt.use_tt = true;

    auto r = search(b, 4, opt);

    EXPECT_GT(r.tt_probes, 0ULL);
    EXPECT_GT(r.tt_hits, 0ULL);
    EXPECT_GT(r.tt_cutoffs, 0ULL);

    EXPECT_LE(r.tt_hits, r.tt_probes);
    EXPECT_LE(r.tt_cutoffs, r.tt_hits);
}
TEST(TTSearch, ReducesNodes) {
    Board b;
    b.set_start_position();

    SearchOptions off;
    off.use_tt = false;

    SearchOptions on;
    on.use_tt = true;

    auto a = search(b, 4, off);
    auto c = search(b, 4, on);

    EXPECT_EQ(a.score, c.score);
    EXPECT_LT(c.nodes, a.nodes);
}
TEST(TTSearch, DisabledStatisticsAreZero) {
    Board b;
    b.set_start_position();

    SearchOptions opt;
    opt.use_tt = false;

    auto r = search(b, 3, opt);

    EXPECT_EQ(r.tt_probes, 0ULL);
    EXPECT_EQ(r.tt_hits, 0ULL);
    EXPECT_EQ(r.tt_cutoffs, 0ULL);
}
TEST(TTSearch, PreservesBoardState) {
    Board b;
    b.set_start_position();

    Board original = b;

    SearchOptions opt;
    opt.use_tt = true;

    search(b, 4, opt);

    EXPECT_TRUE(same_position(b, original));
    EXPECT_EQ(b.hash, original.hash);
}
TEST(TTSearch, FindsMateInOne) {
    Board b;

    ASSERT_TRUE(b.set_fen(
        "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1"
    ));

    SearchOptions opt;
    opt.use_tt = true;

    auto r = search(b, 4, opt);

    EXPECT_EQ(r.best_move.to_uci(), "a1a8");
    EXPECT_EQ(r.score, MATE - 1);
}