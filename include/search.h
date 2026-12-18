#pragma once

#include <cstdint>
#include "board.h"
#include "transposition_table.h"
constexpr int INF = 32000;
constexpr int MATE = 30000;
constexpr int MATE_BOUND = MATE - 256;

struct SearchOptions {
    bool alpha_beta = true;
    bool move_ordering = true;
    bool use_tt = false;
    TranspositionTable* shared_tt = nullptr;
};

struct SearchResult {
    Move best_move{};
    int score = 0;
    int depth = 0;
    std::uint64_t nodes = 0;
    double time_ms = 0.0;
    double nps = 0.0;
    std::uint64_t tt_probes = 0;
    std::uint64_t tt_hits = 0;
    std::uint64_t tt_cutoffs = 0;
};

SearchResult search(
    Board& b,
    int depth,
    const SearchOptions& opt = SearchOptions()
);
void order_moves(MoveList& ml, Move tt_move);