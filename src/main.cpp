#include <iostream>
#include <string>
#include <charconv>
#include <system_error>
#include <iomanip>
#include "board.h"
#include "move_generator.h"
#include "search.h"
#include "uci.h"
#include "zobrist.h"
int main(int argc, char** argv) {
    init_attacks();
    zobrist::init();
    if (argc > 1) {
        std::string command = argv[1];

        if (command == "perft" ||
            command == "search" ||
            command == "search-plain" ||
            command == "search-unordered" ||
            command == "search-no-tt") {

            if (argc < 4) {
                std::cerr << "Usage: chess_engine "
                          << "perft|search|search-plain|"
                          << "search-unordered|search-no-tt DEPTH FEN\n";
                return 1;
            }

            std::string depth_text = argv[2];
            int depth = 0;

            const char* first = depth_text.data();
            const char* last = first + depth_text.size();

            auto result = std::from_chars(first, last, depth);

            if (result.ec != std::errc{} ||
                result.ptr != last ||
                depth < 0 ||
                (command != "perft" && depth == 0)) {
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
                return 0;
            }

            SearchOptions opt;

            opt.alpha_beta = command != "search-plain";

            opt.move_ordering =
                command == "search" ||
                command == "search-no-tt";

            opt.use_tt = command == "search";

            SearchResult r = search(b, depth, opt);

            double hit_rate = r.tt_probes > 0
                ? 100.0 * r.tt_hits / r.tt_probes
                : 0.0;

            double cutoff_rate = r.tt_probes > 0
                ? 100.0 * r.tt_cutoffs / r.tt_probes
                : 0.0;

            std::cout << "Algorithm: "
                      << (opt.alpha_beta ? "Alpha-beta" : "Negamax")
                      << '\n';

            std::cout << "Move ordering: "
                      << (opt.move_ordering ? "Enabled" : "Disabled")
                      << '\n';

            std::cout << "Transposition table: "
                      << (opt.use_tt ? "Enabled" : "Disabled")
                      << '\n';

            std::cout << "Best move: "
                      << (r.best_move.is_none()
                          ? "0000" : r.best_move.to_uci())
                      << '\n';

            std::cout << "Score: " << r.score << '\n';
            std::cout << "Depth: " << r.depth << '\n';
            std::cout << "Nodes searched: " << r.nodes << '\n';
            std::cout << "Time (ms): " << r.time_ms << '\n';
            std::cout << "NPS: " << r.nps << '\n';

            if (opt.use_tt) {
                std::cout << "TT probes: " << r.tt_probes << '\n';
                std::cout << "TT hits: " << r.tt_hits << '\n';
                std::cout << "TT cutoffs: " << r.tt_cutoffs << '\n';

                std::cout << std::fixed << std::setprecision(2);

                std::cout << "TT hit rate: "
                          << hit_rate << "%\n";

                std::cout << "TT cutoff rate: "
                          << cutoff_rate << "%\n";
            }

            return 0;
        }
    }

    UCI uci(std::cin, std::cout);
uci.loop();

return 0;
}