#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include "move.h"

enum Bound : std::uint8_t {
    BOUND_NONE = 0,
    BOUND_EXACT = 1,
    BOUND_LOWER = 2,
    BOUND_UPPER = 3
};

struct TTEntry {
    std::uint64_t key = 0;
    std::int32_t score = 0;
    Move move{};
    std::int8_t depth = -1;
    Bound bound = BOUND_NONE;
};

static_assert(sizeof(TTEntry) == 16);

class TranspositionTable {
public:
    explicit TranspositionTable(std::size_t megabytes = 16) {
        resize(megabytes);
    }

    void resize(std::size_t megabytes);

    void clear();

    void store(std::uint64_t key, int depth, int score,
               Bound bound, Move best);

    bool probe(std::uint64_t key, TTEntry& out) const;

    std::size_t size() const {
        return table_.size();
    }

private:
    std::vector<TTEntry> table_;
    std::size_t mask_ = 0;
};