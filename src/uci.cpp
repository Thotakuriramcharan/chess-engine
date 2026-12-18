#include "uci.h"
#include "move_generator.h"
#include "search.h"
#include <algorithm>
#include <charconv>
#include <iostream>
#include <sstream>
#include <utility>
static std::string format_score(int score) {
    if (score >= MATE_BOUND) {
        int moves = (MATE - score + 1) / 2;
        return "mate " + std::to_string(moves);
    }

    if (score <= -MATE_BOUND) {
        int moves = (MATE + score + 1) / 2;
        return "mate " + std::to_string(-moves);
    }

    return "cp " + std::to_string(score);
}
UCI::UCI(std::istream& in, std::ostream& out)
    : in_(in), out_(out) {
    board_.set_start_position();
}

void UCI::loop() {
    std::string line;

    while (std::getline(in_, line)) {
        if (!handle(line))
            break;
    }
}

bool UCI::handle(const std::string& line) {
    std::istringstream is(line);
    std::string cmd;

    if (!(is >> cmd))
        return true;

    if (cmd == "uci") {
        out_ << "id name BitboardEngine 1.0\n";
        out_ << "id author Thotakuri Ram Charan\n";
        out_ << "uciok\n";
    } else if (cmd == "isready") {
        out_ << "readyok\n";
    } else if (cmd == "ucinewgame") {
        board_.set_start_position();
        tt_.clear();
    } else if (cmd == "position") {
        cmd_position(is);
    } else if (cmd == "go") {
        cmd_go(is);
    } else if (cmd == "stop") {
        return true;
    } else if (cmd == "quit") {
        return false;
    }

    out_.flush();
    return true;
}
bool UCI::apply_move_string(
    Board& b,
    const std::string& s) {

    MoveList ml;
    generate_legal(b, ml);

    for (Move m : ml) {
        if (m.to_uci() == s) {
            b.make_move(m);
            return true;
        }
    }

    return false;
}

void UCI::cmd_position(std::istringstream& is) {
    std::string token;

    if (!(is >> token))
        return;

    Board next;

    if (token == "startpos") {
        next.set_start_position();
    } else if (token == "fen") {
        std::string fen;

        for (int i = 0; i < 6; ++i) {
            if (!(is >> token))
                return;

            if (i > 0)
                fen += ' ';

            fen += token;
        }

        if (!next.set_fen(fen))
            return;
    } else {
        return;
    }

    if (is >> token) {
        if (token != "moves")
            return;

        std::string move;

        while (is >> move) {
            if (!apply_move_string(next, move))
                return;
        }
    }

    next.history.clear();
    board_ = std::move(next);
}
void UCI::cmd_go(std::istringstream& is) {
    int depth = 4;
    std::string token;

    while (is >> token) {
        if (token == "depth") {
            std::string value;

            if (!(is >> value))
                break;

            int d = 0;

            auto result = std::from_chars(
                value.data(),
                value.data() + value.size(),
                d
            );

            if (result.ec == std::errc{} &&
                result.ptr == value.data() + value.size()) {
                depth = std::clamp(d, 1, 20);
            }
        }
    }

    Board work = board_;

    SearchOptions opt;
    opt.alpha_beta = true;
    opt.move_ordering = true;
    opt.use_tt = true;
    opt.shared_tt = &tt_;

    SearchResult r = search(work, depth, opt);

    out_ << "info depth " << r.depth
         << " score " << format_score(r.score)
         << " nodes " << r.nodes
         << " time " << static_cast<long long>(r.time_ms)
         << " nps " << static_cast<long long>(r.nps)
         << '\n';

    out_ << "bestmove "
         << (r.best_move.is_none()
             ? "0000"
             : r.best_move.to_uci())
         << '\n';
}