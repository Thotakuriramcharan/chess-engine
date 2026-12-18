#include "search.h"
#include "evaluation.h"
#include "move_generator.h"
#include <algorithm>
#include <chrono>
#include "transposition_table.h"
#include <optional>
static constexpr int score_to_tt(int score, int ply);
static constexpr int score_from_tt(int score, int ply);
struct SearchStats {
    std::uint64_t nodes = 0;
    std::uint64_t tt_probes = 0;
    std::uint64_t tt_hits = 0;
    std::uint64_t tt_cutoffs = 0;
    std::optional<TranspositionTable> owned_tt;
    TranspositionTable* tt = nullptr;
};
static void order_moves(MoveList& ml) {
    std::stable_partition(
        ml.begin(),
        ml.end(),
        [](Move m) { return m.is_capture(); }
    );
}
void order_moves(MoveList& ml, Move tt_move) {
    order_moves(ml);

    auto it = std::find(ml.begin(), ml.end(), tt_move);

    if (it != ml.end() && it != ml.begin()) {
        std::rotate(ml.begin(), it, it + 1);
    }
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

    const int alpha_orig = alpha;
    Move tt_move{};

    if (st.tt && depth > 0) {
        ++st.tt_probes;

        TTEntry entry;

        if (st.tt->probe(b.hash, entry)) {
            ++st.tt_hits;

            tt_move = entry.move;

            if (entry.depth >= depth) {
                int score = score_from_tt(entry.score, ply);

                if (entry.bound == BOUND_EXACT ||
                    (entry.bound == BOUND_LOWER && score >= beta) ||
                    (entry.bound == BOUND_UPPER && score <= alpha)) {

                    ++st.tt_cutoffs;
                    return score;
                }
            }
        }
    }

    MoveList ml;
    generate_legal(b, ml);

    if (ml.count == 0)
        return in_check(b, b.side_to_move)
            ? -MATE + ply
            : 0;

    if (depth == 0)
        return evaluate(b);

    if (opt.move_ordering) {
        if (!tt_move.is_none())
            order_moves(ml, tt_move);
        else
            order_moves(ml);
    }

    int best = -INF;
    Move best_move{};

    for (Move m : ml) {
        b.make_move(m);

        int score = -alphabeta(
            b, depth - 1,
            -beta, -alpha,
            ply + 1, st, opt
        );

        b.unmake_move(m);

        if (score > best) {
            best = score;
            best_move = m;
        }

        if (best > alpha)
            alpha = best;

        if (alpha >= beta)
            break;
    }

    if (st.tt && depth <= 127) {
        Bound bound;

        if (best <= alpha_orig)
            bound = BOUND_UPPER;
        else if (best >= beta)
            bound = BOUND_LOWER;
        else
            bound = BOUND_EXACT;

        st.tt->store(
            b.hash,
            depth,
            score_to_tt(best, ply),
            bound,
            best_move
        );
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
    if (opt.alpha_beta && opt.use_tt) {
    if (opt.shared_tt) {
        st.tt = opt.shared_tt;
    } else {
        st.owned_tt.emplace();
        st.tt = &st.owned_tt.value();
    }
}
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
    r.tt_probes = st.tt_probes;
r.tt_hits = st.tt_hits;
r.tt_cutoffs = st.tt_cutoffs;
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
static constexpr int score_to_tt(int score, int ply) {
    if (score >= MATE_BOUND)
        return score + ply;

    if (score <= -MATE_BOUND)
        return score - ply;

    return score;
}

static constexpr int score_from_tt(int score, int ply) {
    if (score >= MATE_BOUND)
        return score - ply;

    if (score <= -MATE_BOUND)
        return score + ply;

    return score;
}
static_assert(score_to_tt(29993, 4) == 29997);
static_assert(score_from_tt(29997, 8) == 29989);

static_assert(score_to_tt(-29994, 4) == -29998);
static_assert(score_from_tt(-29998, 8) == -29990);

static_assert(score_to_tt(500, 4) == 500);
static_assert(score_from_tt(-500, 8) == -500);

static_assert(score_from_tt(score_to_tt(29993, 4), 4) == 29993);
static_assert(score_from_tt(score_to_tt(-29994, 4), 4) == -29994);