#pragma once

#include <cstdint>
#include "board.h"

namespace zobrist {

extern std::uint64_t piece[2][6][64];
extern std::uint64_t side;
extern std::uint64_t castling[16];
extern std::uint64_t en_passant[8];

void init();

std::uint64_t compute(const Board& b);

}