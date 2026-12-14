#include "search.h"
#include "evaluation.h"
#include "move_generator.h"
#include <algorithm>
#include <chrono>

struct SearchStats {
    std::uint64_t nodes = 0;
};
static void order_moves(MoveList& ml) {
    std::stable_partition(
        ml.begin(),
        ml.end(),
        [](Move m) { return m.is_capture(); }
    );
}
static int negamax(
    Board& b, int depth, int ply, SearchStats& st) {

    ++st.nodes;

    MoveList ml;
    generate_legal(b, ml);

    if (ml.count == 0)
        return in_check(b, b.side_to_move)
            ? -MATE + ply
            : 0;

    if (depth == 0)
        return evaluate(b);

    int best = -INF;

    for (Move m : ml) {
        b.make_move(m);

        int score = -negamax(
            b, depth - 1, ply + 1, st
        );

        b.unmake_move(m);

        if (score > best)
            best = score;
    }

    return best;
}
static int alphabeta(
    Board& b, int depth, int alpha,
    int beta, int ply, SearchStats& st,
    const SearchOptions& opt) {

    ++st.nodes;

    MoveList ml;
    generate_legal(b, ml);
    if (opt.alpha_beta && opt.move_ordering)
    order_moves(ml);
    if (ml.count == 0)
        return in_check(b, b.side_to_move)
            ? -MATE + ply
            : 0;

    if (depth == 0)
    return evaluate(b);

if (opt.move_ordering)
    order_moves(ml);

int best = -INF;

    for (Move m : ml) {
        b.make_move(m);

        int score = -alphabeta(
            b, depth - 1,
            -beta, -alpha,
            ply + 1, st, opt
        );

        b.unmake_move(m);

        if (score > best)
            best = score;

        if (best > alpha)
            alpha = best;

        if (alpha >= beta)
            break;
    }

    return best;
}
SearchResult search(
    Board& b,
    int depth,
    const SearchOptions& opt) {
    using clock = std::chrono::steady_clock;

    auto t0 = clock::now();

    if (depth < 1)
        depth = 1;

    SearchStats st;

    SearchResult r;
    r.depth = depth;

    MoveList ml;
    generate_legal(b, ml);

    int alpha = -INF;
int beta = INF;
int best = -INF;

    for (Move m : ml) {
    b.make_move(m);

    int score = opt.alpha_beta
    ? -alphabeta(
        b, depth - 1,
        -beta, -alpha,
        1, st, opt
    )
    : -negamax(
        b, depth - 1, 1, st
    );

    b.unmake_move(m);

    if (score > best) {
        best = score;
        r.best_move = m;
    }

    if (best > alpha)
        alpha = best;
}

    if (ml.count == 0)
        best = in_check(b, b.side_to_move)
            ? -MATE
            : 0;

    r.score = best;
    r.nodes = st.nodes + 1;

    auto t1 = clock::now();

    r.time_ms =
        std::chrono::duration<double, std::milli>(
            t1 - t0
        ).count();

    r.nps = r.time_ms > 0
        ? r.nodes / (r.time_ms / 1000.0)
        : 0.0;

    return r;
}