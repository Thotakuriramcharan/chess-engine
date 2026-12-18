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
struct BenchConfig {
    const char* name;
    bool alpha_beta;
    bool ordering;
    bool use_tt;
};

static int run_bench(int depth) {
    const char* names[] = {
        "Start",
        "Kiwipete",
        "Position3",
        "Position4",
        "Position5",
        "Position6"
    };

    const char* fens[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10"
    };

    const BenchConfig configs[] = {
        {"Negamax", false, false, false},
        {"AlphaBeta", true, false, false},
        {"+Ordering", true, true, false},
        {"+TT", true, true, true}
    };

    std::cout << std::left
              << std::setw(13) << "Position"
              << std::setw(13) << "Config"
              << std::right
              << std::setw(7) << "Depth"
              << std::setw(8) << "Score"
              << std::setw(14) << "Nodes"
              << std::setw(13) << "Time(ms)"
              << std::setw(14) << "NPS"
              << '\n';

    std::cout << std::string(82, '-') << '\n';

    bool scores_match = true;

    for (int i = 0; i < 6; ++i) {
        int reference_score = 0;

        for (const auto& config : configs) {
            Board b;

            if (!b.set_fen(fens[i])) {
                std::cerr << "Invalid benchmark FEN: "
                          << names[i] << '\n';
                return 1;
            }

            SearchOptions opt;
            opt.alpha_beta = config.alpha_beta;
            opt.move_ordering = config.ordering;
            opt.use_tt = config.use_tt;

            SearchResult r;

            if (config.use_tt) {
                TranspositionTable tt(16);
                opt.shared_tt = &tt;
                r = search(b, depth, opt);
            } else {
                r = search(b, depth, opt);
            }

            if (!config.alpha_beta) {
                reference_score = r.score;
            } else if (r.score != reference_score) {
                std::cerr << "Score mismatch: "
                          << names[i] << " "
                          << config.name << '\n';
                scores_match = false;
            }

            std::cout << std::left
                      << std::setw(13) << names[i]
                      << std::setw(13) << config.name
                      << std::right
                      << std::setw(7) << r.depth
                      << std::setw(8) << r.score
                      << std::setw(14) << r.nodes
                      << std::fixed
                      << std::setprecision(3)
                      << std::setw(13) << r.time_ms
                      << std::setprecision(0)
                      << std::setw(14) << r.nps
                      << '\n';
        }

        std::cout << '\n';
    }

    if (scores_match)
        std::cout << "All search scores match.\n";

    return scores_match ? 0 : 1;
}
int main(int argc, char** argv) {
    init_attacks();
    zobrist::init();
    if (argc > 1) {
        std::string command = argv[1];
        if (command == "--bench") {
    int depth = 4;

    if (argc > 3) {
        std::cerr << "Usage: chess_engine --bench [depth]\n";
        return 1;
    }

    if (argc == 3) {
        std::string text = argv[2];

        const char* first = text.data();
        const char* last = first + text.size();

        auto result = std::from_chars(first, last, depth);

        if (result.ec != std::errc{} ||
            result.ptr != last ||
            depth < 1) {
            std::cerr << "Invalid benchmark depth\n";
            return 1;
        }
    }

    return run_bench(depth);
}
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