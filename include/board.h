#pragma once

#include <string>
#include <vector>
#include "bitboard.h"

enum Color : int {
    WHITE = 0,
    BLACK = 1,
    COLOR_NB = 2
};

constexpr Color operator~(Color c) {
    return Color(c ^ 1);
}

enum PieceType : int {
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING,
    NO_PIECE_TYPE = 6,
    PIECE_TYPE_NB = 6
};

enum CastlingRight : int {
    WHITE_OO = 1,
    WHITE_OOO = 2,
    BLACK_OO = 4,
    BLACK_OOO = 8,
    ALL_CASTLING = 15
};

std::string square_name(int sq);

int parse_square(const std::string& s);

class Board {
public:
    Bitboard pieces[COLOR_NB][PIECE_TYPE_NB];
    Bitboard by_color[COLOR_NB];
    Bitboard occupied;

    Color side_to_move;
    int castling_rights;
    int ep_square;
    int halfmove_clock;
    int fullmove_number;

    std::uint64_t hash;

    Board();

    void clear();
    void set_start_position();

    void put_piece(Color c, PieceType pt, int sq);
    void remove_piece(Color c, PieceType pt, int sq);

    PieceType piece_type_at(int sq) const;
    Color color_at(int sq) const;

    bool is_consistent() const;
    std::string to_string() const;
};
