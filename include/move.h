#pragma once

#include <cstdint>
#include <string>

enum MoveFlag : int {
    QUIET = 0,
    DOUBLE_PUSH = 1,
    KING_CASTLE = 2,
    QUEEN_CASTLE = 3,
    CAPTURE = 4,
    EP_CAPTURE = 5,
    PROMO_N = 8,
    PROMO_B = 9,
    PROMO_R = 10,
    PROMO_Q = 11,
    PROMO_CAP_N = 12,
    PROMO_CAP_B = 13,
    PROMO_CAP_R = 14,
    PROMO_CAP_Q = 15
};

class Move {
    std::uint16_t data_;

public:
    constexpr Move() : data_(0) {}

    constexpr Move(int from, int to, int flags)
        : data_(static_cast<std::uint16_t>(
            from | (to << 6) | (flags << 12))) {}

    constexpr int from() const {
        return data_ & 63;
    }

    constexpr int to() const {
        return (data_ >> 6) & 63;
    }

    constexpr int flags() const {
        return data_ >> 12;
    }

    constexpr bool is_capture() const {
        return flags() & 4;
    }

    constexpr bool is_promotion() const {
        return flags() & 8;
    }

    constexpr int promo_offset() const {
        return flags() & 3;
    }

    constexpr bool is_none() const {
        return data_ == 0;
    }

    constexpr bool operator==(Move o) const {
        return data_ == o.data_;
    }

    constexpr bool operator!=(Move o) const {
        return data_ != o.data_;
    }

    constexpr std::uint16_t raw() const {
        return data_;
    }

    std::string to_uci() const;
};

struct MoveList {
    Move moves[256];
    int count = 0;

    void add(Move m) {
        moves[count++] = m;
    }

    Move* begin() {
        return moves;
    }

    Move* end() {
        return moves + count;
    }

    const Move* begin() const {
        return moves;
    }

    const Move* end() const {
        return moves + count;
    }
};
