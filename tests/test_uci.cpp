#include <gtest/gtest.h>
#include <sstream>
#include <string>

#include "uci.h"
#include "move_generator.h"
#include "zobrist.h"

class UciTest : public ::testing::Test {
protected:
    std::istringstream in;
    std::ostringstream out;

    static void SetUpTestSuite() {
        init_attacks();
        zobrist::init();
    }
};

TEST_F(UciTest, Identification) {
    UCI uci(in, out);

    EXPECT_TRUE(uci.handle("uci"));

    EXPECT_EQ(out.str(),
        "id name BitboardEngine 1.0\n"
        "id author Thotakuri Ram Charan\n"
        "uciok\n");
}

TEST_F(UciTest, IsReady) {
    UCI uci(in, out);

    EXPECT_TRUE(uci.handle("isready"));
    EXPECT_EQ(out.str(), "readyok\n");
}

TEST_F(UciTest, StartPosition) {
    UCI uci(in, out);

    uci.handle("position startpos");

    EXPECT_EQ(uci.board().to_fen(),
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

TEST_F(UciTest, StartPositionWithMoves) {
    UCI uci(in, out);

    uci.handle("position startpos moves e2e4 e7e5");

    EXPECT_EQ(uci.board().to_fen(),
        "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2");

    EXPECT_EQ(uci.board().hash,
              zobrist::compute(uci.board()));
}

TEST_F(UciTest, LoadFen) {
    UCI uci(in, out);

    std::string fen =
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/"
        "1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

    uci.handle("position fen " + fen);

    EXPECT_EQ(uci.board().to_fen(), fen);
}

TEST_F(UciTest, Castling) {
    UCI uci(in, out);

    uci.handle(
        "position fen r3k2r/8/8/8/8/8/8/R3K2R "
        "w KQkq - 0 1 moves e1g1"
    );

    EXPECT_EQ(uci.board().to_fen(),
        "r3k2r/8/8/8/8/8/8/R4RK1 b kq - 1 1");
}

TEST_F(UciTest, Promotion) {
    UCI uci(in, out);

    uci.handle(
        "position fen 4k3/P7/8/8/8/8/8/4K3 "
        "w - - 0 1 moves a7a8q"
    );

    EXPECT_EQ(uci.board().to_fen(),
        "Q3k3/8/8/8/8/8/8/4K3 b - - 0 1");
}

TEST_F(UciTest, EnPassant) {
    UCI uci(in, out);

    uci.handle(
        "position startpos moves e2e4 a7a6 e4e5 d7d5 e5d6"
    );

    EXPECT_EQ(uci.board().to_fen(),
        "rnbqkbnr/1pp1pppp/p2P4/8/8/8/"
        "PPPP1PPP/RNBQKBNR b KQkq - 0 3");
}

TEST_F(UciTest, IllegalMovePreservesBoard) {
    UCI uci(in, out);

    uci.handle("position startpos moves d2d4");

    std::string before = uci.board().to_fen();
    auto hash = uci.board().hash;

    uci.handle("position startpos moves e2e4 e7e5 e1e8");

    EXPECT_EQ(uci.board().to_fen(), before);
    EXPECT_EQ(uci.board().hash, hash);
}

TEST_F(UciTest, InvalidFenPreservesBoard) {
    UCI uci(in, out);

    uci.handle("position startpos moves e2e4");

    std::string before = uci.board().to_fen();

    uci.handle("position fen garbage");
    uci.handle("position fen invalid w - - 0 1");

    EXPECT_EQ(uci.board().to_fen(), before);
}

TEST_F(UciTest, NewGameResetsBoard) {
    UCI uci(in, out);

    uci.handle("position startpos moves e2e4 e7e5");
    uci.handle("ucinewgame");

    EXPECT_EQ(uci.board().to_fen(),
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    EXPECT_TRUE(uci.board().history.empty());
}

TEST_F(UciTest, UnknownCommandsIgnored) {
    UCI uci(in, out);

    EXPECT_TRUE(uci.handle("foobar"));
    EXPECT_TRUE(uci.handle(""));
    EXPECT_TRUE(uci.handle("    "));

    EXPECT_TRUE(out.str().empty());
}

TEST_F(UciTest, ExtraWhitespace) {
    UCI uci(in, out);

    uci.handle("   position   startpos   moves   e2e4   ");

    EXPECT_EQ(uci.board().to_fen(),
        "rnbqkbnr/pppppppp/8/8/4P3/8/"
        "PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
}

TEST_F(UciTest, QuitStopsLoop) {
    in.str("isready\nquit\nisready\n");

    UCI uci(in, out);

    uci.loop();

    EXPECT_EQ(out.str(), "readyok\n");
}

TEST_F(UciTest, WindowsLineEndings) {
    in.str("isready\r\nquit\r\n");

    UCI uci(in, out);

    uci.loop();

    EXPECT_EQ(out.str(), "readyok\n");
}