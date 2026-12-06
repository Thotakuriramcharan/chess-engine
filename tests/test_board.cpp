#include <gtest/gtest.h>
#include "bitboard.h"

TEST(BitboardTest, SetClearTest) {
    Bitboard b = 0;
    set_bit(b, E4);
    EXPECT_TRUE(test_bit(b, E4));
    EXPECT_EQ(popcount(b), 1);
    clear_bit(b, E4);
    EXPECT_EQ(b, 0ULL);
}

TEST(BitboardTest, FileRankMasks) {
    EXPECT_EQ(popcount(FILE_A), 8);
    EXPECT_EQ(popcount(RANK_4), 8);
    EXPECT_EQ(FILE_A & RANK_1, bit(A1));
    EXPECT_EQ(FILE_H & RANK_8, bit(H8));
}

TEST(BitboardTest, LsbMsbPop) {
    Bitboard b = bit(3) | bit(4) | bit(6);
    EXPECT_EQ(lsb(b), 3);
    EXPECT_EQ(msb(b), 6);
    EXPECT_EQ(pop_lsb(b), 3);
    EXPECT_EQ(pop_lsb(b), 4);
    EXPECT_EQ(pop_lsb(b), 6);
    EXPECT_EQ(b, 0ULL);
}

TEST(BitboardTest, ShiftsDoNotWrap) {
    EXPECT_EQ(east(bit(H1)), 0ULL);
    EXPECT_EQ(west(bit(A1)), 0ULL);
    EXPECT_EQ(north(RANK_8), 0ULL);
    EXPECT_EQ(south(RANK_1), 0ULL);
    EXPECT_EQ(north_east(bit(H4)), 0ULL);
    EXPECT_EQ(north_west(bit(A4)), 0ULL);
    EXPECT_EQ(north_east(bit(B2)), bit(C3));
    EXPECT_EQ(south_west(bit(B2)), bit(A1));
}

TEST(BitboardTest, ToggleBit) {
    Bitboard b = bit(E4);
    toggle_bit(b, E4);
    EXPECT_EQ(b, 0ULL);
    toggle_bit(b, E4);
    EXPECT_EQ(b, bit(E4));
}

TEST(BitboardTest, SquareConversion) {
    EXPECT_EQ(file_of(E4), 4);
    EXPECT_EQ(rank_of(E4), 3);
    EXPECT_EQ(make_square(4, 3), E4);
}

TEST(BitboardTest, Printing) {
    EXPECT_EQ(bitboard_to_string(FILE_A | RANK_1),
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 . . . . . . . \n"
        "1 1 1 1 1 1 1 1 \n"
        "a b c d e f g h\n");
}