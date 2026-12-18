#include <gtest/gtest.h>
#include <sstream>
#include <string>

#include "uci.h"
#include "move_generator.h"
#include "zobrist.h"

class Integration : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        init_attacks();
        zobrist::init();
    }

    void play_game(const std::string& opening) {
        std::istringstream white_in, black_in;
        std::ostringstream white_out, black_out;

        UCI white(white_in, white_out);
        UCI black(black_in, black_out);

        Board ref;
        ref.set_start_position();

        std::string moves;
        std::istringstream opening_moves(opening);
        std::string token;

        int ply = 0;

        while (opening_moves >> token) {
            MoveList ml;
            generate_legal(ref, ml);

            bool found = false;

            for (Move m : ml) {
                if (m.to_uci() == token) {
                    ref.make_move(m);
                    found = true;
                    break;
                }
            }

            ASSERT_TRUE(found) << "Invalid opening move " << token;
            ASSERT_EQ(ref.hash, zobrist::compute(ref));

            moves += " " + token;
            ++ply;
        }

        ASSERT_EQ(ply, 2);

        int searched_moves = 0;

        for (; ply < 80; ++ply) {
            SCOPED_TRACE("Ply " + std::to_string(ply) + moves);

            MoveList ml;
            generate_legal(ref, ml);

            if (ml.count == 0)
                break;

            UCI& engine = ref.side_to_move == WHITE
                ? white : black;

            std::ostringstream& out = ref.side_to_move == WHITE
                ? white_out : black_out;

            out.str("");
            out.clear();

            ASSERT_TRUE(engine.handle(
                "position startpos moves" + moves
            ));

            ASSERT_EQ(engine.board().to_fen(), ref.to_fen());
            ASSERT_EQ(engine.board().hash, ref.hash);

            ASSERT_TRUE(engine.handle("go depth 2"));

            ASSERT_EQ(engine.board().to_fen(), ref.to_fen());
            ASSERT_EQ(engine.board().hash, ref.hash);

            std::istringstream response(out.str());
            std::string line;
            std::string best_move;
            int best_move_count = 0;

            while (std::getline(response, line)) {
                std::istringstream fields(line);
                std::string command;

                if (fields >> command && command == "bestmove") {
                    ASSERT_TRUE(fields >> best_move);
                    ++best_move_count;
                }
            }

            ASSERT_EQ(best_move_count, 1);
            ASSERT_NE(best_move, "0000");

            bool found = false;

            for (Move m : ml) {
                if (m.to_uci() == best_move) {
                    ref.make_move(m);
                    found = true;
                    break;
                }
            }

            ASSERT_TRUE(found)
                << "Illegal move " << best_move;

            ASSERT_TRUE(ref.is_consistent());
            ASSERT_EQ(ref.hash, zobrist::compute(ref));

            moves += " " + best_move;
            ++searched_moves;
        }

        EXPECT_GT(searched_moves, 0);
    }
};

TEST_F(Integration, SelfPlayOpenGame) {
    play_game("e2e4 e7e5");
}

TEST_F(Integration, SelfPlayQueensPawn) {
    play_game("d2d4 d7d5");
}

TEST_F(Integration, SelfPlaySicilian) {
    play_game("e2e4 c7c5");
}