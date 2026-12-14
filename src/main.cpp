#include <iostream>
#include <string>
#include <charconv>
#include <system_error>
#include "board.h"
#include "move_generator.h"
#include "search.h"

int main(int argc, char** argv) {
    init_attacks();

    if (argc > 1) {
        std::string command = argv[1];

        if (command == "perft" ||
    command == "search" ||
    command == "search-plain" ||
    command == "search-unordered") {

            if (argc < 4) {
                std::cerr << "Usage: chess_engine perft|search|search-plain|search-unordered DEPTH FEN\n";
                return 1;
            }

            std::string depth_text = argv[2];
            int depth = 0;

            const char* first = depth_text.data();
            const char* last = first + depth_text.size();

            auto result = std::from_chars(first, last, depth);

            if (result.ec != std::errc{} ||
                result.ptr != last || depth < 0) {
                std::cerr << "Invalid depth\n";
                return 1;
            }

            std::string fen = argv[3];

            for (int i = 4; i < argc; ++i)
                fen += std::string(" ") + argv[i];

            Board b;

            if (!b.set_fen(fen)) {
                std::cerr << "Invalid FEN\n";
                return 1;
            }

            if (command == "perft") {
                perft_divide(b, depth, std::cout);
            } else {
                SearchOptions opt;
opt.alpha_beta = command != "search-plain";
opt.move_ordering = command == "search";

                SearchResult r = search(b, depth, opt);

                std::cout << "Algorithm: "
                          << (opt.alpha_beta ? "Alpha-beta" : "Negamax") << '\n';
                std::cout << "Move ordering: "
          << (opt.alpha_beta && opt.move_ordering
              ? "Enabled" : "Disabled") << '\n';
                std::cout << "Best move: " << r.best_move.to_uci() << '\n';
                std::cout << "Score: " << r.score << '\n';
                std::cout << "Depth: " << r.depth << '\n';
                std::cout << "Nodes searched: " << r.nodes << '\n';
                std::cout << "Time (ms): " << r.time_ms << '\n';
                std::cout << "NPS: " << r.nps << '\n';
            }

            return 0;
        }
    }

    std::cout << "Chess engine skeleton v0.1\n";
    return 0;
}