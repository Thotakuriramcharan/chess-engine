#pragma once

#include <cstdint>
#include <string>

using Bitboard = std::uint64_t;

enum Square : int {
    A1, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8,
    SQ_NONE = 64
};

constexpr Bitboard FILE_A = 0x0101010101010101ULL;
constexpr Bitboard FILE_B = FILE_A << 1;
constexpr Bitboard FILE_C = FILE_A << 2;
constexpr Bitboard FILE_D = FILE_A << 3;
constexpr Bitboard FILE_E = FILE_A << 4;
constexpr Bitboard FILE_F = FILE_A << 5;
constexpr Bitboard FILE_G = FILE_A << 6;
constexpr Bitboard FILE_H = FILE_A << 7;

constexpr Bitboard RANK_1 = 0xFFULL;
constexpr Bitboard RANK_2 = RANK_1 << 8;
constexpr Bitboard RANK_3 = RANK_1 << 16;
constexpr Bitboard RANK_4 = RANK_1 << 24;
constexpr Bitboard RANK_5 = RANK_1 << 32;
constexpr Bitboard RANK_6 = RANK_1 << 40;
constexpr Bitboard RANK_7 = RANK_1 << 48;
constexpr Bitboard RANK_8 = RANK_1 << 56;

constexpr Bitboard NOT_FILE_A = ~FILE_A;
constexpr Bitboard NOT_FILE_H = ~FILE_H;
constexpr Bitboard NOT_FILE_AB = ~(FILE_A | FILE_B);
constexpr Bitboard NOT_FILE_GH = ~(FILE_G | FILE_H);

constexpr int file_of(int sq) {
    return sq & 7;
}

constexpr int rank_of(int sq) {
    return sq >> 3;
}

constexpr int make_square(int file, int rank) {
    return rank * 8 + file;
}

constexpr Bitboard bit(int sq) {
    return 1ULL << sq;
}

constexpr bool test_bit(Bitboard b, int sq) {
    return (b >> sq) & 1ULL;
}

inline void set_bit(Bitboard& b, int sq) {
    b |= bit(sq);
}

inline void clear_bit(Bitboard& b, int sq) {
    b &= ~bit(sq);
}

inline void toggle_bit(Bitboard& b, int sq) {
    b ^= bit(sq);
}

#if defined(__GNUC__) || defined(__clang__)

inline int popcount(Bitboard b) {
    return __builtin_popcountll(b);
}

inline int lsb(Bitboard b) {
    return __builtin_ctzll(b);
}

inline int msb(Bitboard b) {
    return 63 - __builtin_clzll(b);
}

#else

inline int popcount(Bitboard b) {
    int n = 0;
    while (b) {
        b &= b - 1;
        ++n;
    }
    return n;
}

inline int lsb(Bitboard b) {
    int i = 0;
    while (!((b >> i) & 1ULL))
        ++i;
    return i;
}

inline int msb(Bitboard b) {
    int i = 63;
    while (!((b >> i) & 1ULL))
        --i;
    return i;
}

#endif

inline int pop_lsb(Bitboard& b) {
    int s = lsb(b);
    b &= b - 1;
    return s;
}
constexpr Bitboard north(Bitboard b) {
    return b << 8;
}

constexpr Bitboard south(Bitboard b) {
    return b >> 8;
}

constexpr Bitboard east(Bitboard b) {
    return (b << 1) & NOT_FILE_A;
}

constexpr Bitboard west(Bitboard b) {
    return (b >> 1) & NOT_FILE_H;
}

constexpr Bitboard north_east(Bitboard b) {
    return (b << 9) & NOT_FILE_A;
}

constexpr Bitboard north_west(Bitboard b) {
    return (b << 7) & NOT_FILE_H;
}

constexpr Bitboard south_east(Bitboard b) {
    return (b >> 7) & NOT_FILE_A;
}

constexpr Bitboard south_west(Bitboard b) {
    return (b >> 9) & NOT_FILE_H;
}
inline std::string bitboard_to_string(Bitboard b) {
    std::string result;
    for (int rank = 7; rank >= 0; rank--) {
        for (int file = 0; file < 8; file++) {
            int sq = make_square(file, rank);
            if (test_bit(b, sq))
                result += "1 ";
            else
                result += ". ";
        }
        result += "\n";
    }
    result += "a b c d e f g h\n";
    return result;
}