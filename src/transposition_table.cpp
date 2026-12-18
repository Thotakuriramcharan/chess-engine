#include "transposition_table.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

void TranspositionTable::resize(std::size_t megabytes) {
    constexpr std::size_t mib = 1024 * 1024;

    if (megabytes > std::numeric_limits<std::size_t>::max() / mib)
        throw std::length_error("Transposition table too large");

    std::size_t entries = (megabytes * mib) / sizeof(TTEntry);

    if (entries < 1)
        entries = 1;

    std::size_t p = 1;

    while (p <= entries / 2) {
        p *= 2;
    }

    table_ = std::vector<TTEntry>(p);
    mask_ = p - 1;
}

void TranspositionTable::clear() {
    std::fill(table_.begin(), table_.end(), TTEntry{});
}
void TranspositionTable::store(std::uint64_t key, int depth,
                               int score, Bound bound, Move best) {
    TTEntry& e = table_[key & mask_];

    e.key = key;
    e.score = score;
    e.move = best;
    e.depth = static_cast<std::int8_t>(depth);
    e.bound = bound;
}

bool TranspositionTable::probe(std::uint64_t key, TTEntry& out) const {
    const TTEntry& e = table_[key & mask_];

    if (e.bound == BOUND_NONE || e.key != key)
        return false;

    out = e;

    return true;
}
