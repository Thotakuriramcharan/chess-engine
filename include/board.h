#pragma once

#include <string>
#include <vector>
#include "bitboard.h"
#include "move.h"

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

struct StateInfo {
    int castling_rights;
    int ep_square;
    int halfmove_clock;
    PieceType captured;
    std::uint64_t hash;
};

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
    std::vector<StateInfo> history;

    Board();

    void clear();
    void set_start_position();
    void make_move(Move m);
    void unmake_move(Move m);

    void put_piece(Color c, PieceType pt, int sq);
    void remove_piece(Color c, PieceType pt, int sq);

    PieceType piece_type_at(int sq) const;
    Color color_at(int sq) const;

    bool is_consistent() const;
    std::string to_string() const;
    bool set_fen(const std::string& fen);
    std::string to_fen() const;
};
bool same_position(const Board& a, const Board& b);
inline const std::string START_FEN =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
