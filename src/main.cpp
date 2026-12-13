#include <iostream>
#include <string>
#include <charconv>
#include <system_error>

#include "board.h"
#include "move_generator.h"

int main(int argc, char** argv) {
    init_attacks();

    if (argc > 1 && std::string(argv[1]) == "perft") {
        if (argc < 4) {
            std::cerr << "Usage: chess_engine perft DEPTH FEN\n";
            return 1;
        }

        std::string depth_text = argv[2];
        int depth = 0;

        const char* first = depth_text.data();
        const char* last = first + depth_text.size();

        auto result = std::from_chars(first, last, depth);

        if (result.ec != std::errc{} ||
            result.ptr != last || depth < 0) {
            std::cerr << "Invalid perft depth\n";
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

        perft_divide(b, depth, std::cout);

        return 0;
    }

    std::cout << "Chess engine skeleton v0.1\n";

    return 0;
}