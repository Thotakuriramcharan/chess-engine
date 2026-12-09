#pragma once

#include <sstream>
#include <string>
#include <cctype>
#include <stdexcept>
#include "board.h"

inline Board make_board(const std::string& pieces, Color stm = WHITE) {
    Board b;
    b.clear();
    b.side_to_move = stm;

    std::istringstream ss(pieces);
    std::string tok;

    while (ss >> tok) {
        if (tok.size() != 3)
            throw std::invalid_argument("Invalid piece token");

        unsigned char ch = tok[0];

        Color col = std::isupper(ch) ? WHITE : BLACK;
        PieceType pt;

        switch (std::tolower(ch)) {
            case 'p': pt = PAWN; break;
            case 'n': pt = KNIGHT; break;
            case 'b': pt = BISHOP; break;
            case 'r': pt = ROOK; break;
            case 'q': pt = QUEEN; break;
            case 'k': pt = KING; break;
            default:
                throw std::invalid_argument("Invalid piece type");
        }

        int sq = parse_square(tok.substr(1));

        if (sq == SQ_NONE || test_bit(b.occupied, sq))
            throw std::invalid_argument("Invalid piece square");

        b.put_piece(col, pt, sq);
    }

    return b;
}