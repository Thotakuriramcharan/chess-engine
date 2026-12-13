#include <gtest/gtest.h>
#include <sstream>
#include <initializer_list>
#include "board.h"
#include "move_generator.h"

TEST(Perft, StartPosition) {
    init_attacks();

    Board b;
    b.set_start_position();

    Board original = b;

    const std::uint64_t expected[] = {
        1, 20, 400, 8902, 197281, 4865609
    };

    for (int depth = 0; depth <= 5; ++depth) {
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
    1, 48, 2039, 97862, 4085603
};

   for (int depth = 1; depth <= 4; ++depth){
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
static void check_reference_perft(
    const std::string& fen,
    std::initializer_list<std::uint64_t> expected) {

    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(fen));

    Board original = b;

    int depth = 1;

    for (std::uint64_t nodes : expected) {
        EXPECT_EQ(perft(b, depth), nodes)
            << "FEN: " << fen
            << " Depth: " << depth;

        EXPECT_TRUE(same_position(b, original));
        EXPECT_TRUE(b.is_consistent());
        EXPECT_TRUE(b.history.empty());

        ++depth;
    }
}
TEST(Perft, Position3) {
    check_reference_perft(
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        {14, 191, 2812, 43238, 674624}
    );
}

TEST(Perft, Position4) {
    check_reference_perft(
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        {6, 264, 9467, 422333, 15833292}
    );
}

TEST(Perft, Position5) {
    check_reference_perft(
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        {44, 1486, 62379, 2103487}
    );
}

TEST(Perft, Position6) {
    check_reference_perft(
        "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
        {46, 2079, 89890, 3894594}
    );
}
static bool has_move(
    const MoveList& ml, const std::string& uci) {

    for (Move m : ml) {
        if (m.to_uci() == uci)
            return true;
    }

    return false;
}
TEST(Rules, BothCastlesAvailable) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"
    ));

    MoveList ml;
    generate_legal(b, ml);

    EXPECT_EQ(ml.count, 26);
    EXPECT_TRUE(has_move(ml, "e1g1"));
    EXPECT_TRUE(has_move(ml, "e1c1"));
}
TEST(Rules, CastlingThroughCheckDenied) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "r4rk1/8/8/8/8/8/8/R3K2R w KQ - 0 1"
    ));

    MoveList ml;
    generate_legal(b, ml);

    EXPECT_FALSE(has_move(ml, "e1g1"));
    EXPECT_TRUE(has_move(ml, "e1c1"));
}
TEST(Rules, CastlingOutOfCheckDenied) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "4r1k1/8/8/8/8/8/8/R3K2R w KQ - 0 1"
    ));

    EXPECT_TRUE(in_check(b, WHITE));

    MoveList ml;
    generate_legal(b, ml);

    EXPECT_FALSE(has_move(ml, "e1g1"));
    EXPECT_FALSE(has_move(ml, "e1c1"));
}
TEST(Rules, EnPassantLegality) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3"
    ));

    MoveList ml;
    generate_legal(b, ml);

    EXPECT_TRUE(has_move(ml, "e5f6"));

    ASSERT_TRUE(b.set_fen(
        "8/8/8/KPp4r/8/8/8/7k w - c6 0 1"
    ));

    ml.count = 0;
    generate_legal(b, ml);

    EXPECT_FALSE(has_move(ml, "b5c6"));
}
TEST(Rules, AllPromotionChoices) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "8/P7/8/8/8/8/8/k6K w - - 0 1"
    ));

    MoveList ml;
    generate_legal(b, ml);

    for (const char* move : {
        "a7a8q", "a7a8r", "a7a8b", "a7a8n"
    }) {
        EXPECT_TRUE(has_move(ml, move)) << move;
    }

    int pawn_moves = 0;

    for (Move m : ml) {
        if (m.from() == A7)
            ++pawn_moves;
    }

    EXPECT_EQ(pawn_moves, 4);

    ASSERT_TRUE(b.set_fen(
        "1r5k/P7/8/8/8/8/8/7K w - - 0 1"
    ));

    ml.count = 0;
    generate_legal(b, ml);

    for (const char* move : {
        "a7b8q", "a7b8r", "a7b8b", "a7b8n"
    }) {
        EXPECT_TRUE(has_move(ml, move)) << move;
    }
}
TEST(Rules, TerminalPositionsFromFen) {
    init_attacks();

    Board b;

    ASSERT_TRUE(b.set_fen(
        "rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3"
    ));

    EXPECT_TRUE(is_checkmate(b));
    EXPECT_FALSE(is_stalemate(b));
    EXPECT_EQ(perft(b, 1), 0ULL);

    ASSERT_TRUE(b.set_fen(
        "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"
    ));

    EXPECT_FALSE(is_checkmate(b));
    EXPECT_TRUE(is_stalemate(b));
    EXPECT_EQ(perft(b, 1), 0ULL);
}