#include "board.h"

Board::Board() {
    clear();
}

void Board::clear() {
    for (int c = 0; c < COLOR_NB; c++) {
        for (int pt = 0; pt < PIECE_TYPE_NB; pt++) {
            pieces[c][pt] = 0;
        }

        by_color[c] = 0;
    }

    occupied = 0;
    side_to_move = WHITE;
    castling_rights = 0;
    ep_square = SQ_NONE;
    halfmove_clock = 0;
    fullmove_number = 1;
    hash = 0;
}
void Board::put_piece(Color c, PieceType pt, int sq) {
    Bitboard m = bit(sq);

    pieces[c][pt] |= m;
    by_color[c] |= m;
    occupied |= m;
}

void Board::remove_piece(Color c, PieceType pt, int sq) {
    Bitboard m = bit(sq);

    pieces[c][pt] &= ~m;
    by_color[c] &= ~m;
    occupied &= ~m;
}
PieceType Board::piece_type_at(int sq) const {
    Bitboard m = bit(sq);

    if (!(occupied & m))
        return NO_PIECE_TYPE;

    for (int c = 0; c < COLOR_NB; ++c) {
        for (int pt = PAWN; pt <= KING; ++pt) {
            if (pieces[c][pt] & m)
                return PieceType(pt);
        }
    }

    return NO_PIECE_TYPE;
}

Color Board::color_at(int sq) const {
    return (by_color[WHITE] & bit(sq)) ? WHITE : BLACK;
}
void Board::set_start_position() {
    clear();

    const PieceType back[8] = {
        ROOK, KNIGHT, BISHOP, QUEEN,
        KING, BISHOP, KNIGHT, ROOK
    };

    for (int f = 0; f < 8; ++f) {
        put_piece(WHITE, back[f], make_square(f, 0));
        put_piece(WHITE, PAWN, make_square(f, 1));
        put_piece(BLACK, PAWN, make_square(f, 6));
        put_piece(BLACK, back[f], make_square(f, 7));
    }

    side_to_move = WHITE;
    castling_rights = ALL_CASTLING;
    ep_square = SQ_NONE;
    halfmove_clock = 0;
    fullmove_number = 1;
}
bool Board::is_consistent() const {
    Bitboard white = 0;
    Bitboard black = 0;
    int total = 0;

    for (int pt = PAWN; pt <= KING; pt++) {
        white |= pieces[WHITE][pt];
        black |= pieces[BLACK][pt];

        total += popcount(pieces[WHITE][pt]);
        total += popcount(pieces[BLACK][pt]);
    }

    if (white != by_color[WHITE])
        return false;

    if (black != by_color[BLACK])
        return false;

    if ((white | black) != occupied)
        return false;

    if (total != popcount(occupied))
        return false;

    return true;
}
std::string Board::to_string() const {
    const char symbols[2][6] = {
        {'P', 'N', 'B', 'R', 'Q', 'K'},
        {'p', 'n', 'b', 'r', 'q', 'k'}
    };

    std::string result;

    for (int rank = 7; rank >= 0; --rank) {
        result += std::to_string(rank + 1);
        result += " ";

        for (int file = 0; file < 8; ++file) {
            int sq = make_square(file, rank);
            PieceType pt = piece_type_at(sq);

            if (pt == NO_PIECE_TYPE) {
                result += ". ";
            } else {
                Color c = color_at(sq);
                result += symbols[c][pt];
                result += " ";
            }
        }

        result += "\n";
    }

    result += "  a b c d e f g h\n";

    result += "Side to move: ";
    result += side_to_move == WHITE ? "White\n" : "Black\n";

    result += "Castling rights: ";

    if (castling_rights & WHITE_OO)
        result += 'K';

    if (castling_rights & WHITE_OOO)
        result += 'Q';

    if (castling_rights & BLACK_OO)
        result += 'k';

    if (castling_rights & BLACK_OOO)
        result += 'q';

    if (castling_rights == 0)
        result += '-';

    result += "\n";

    return result;
}
std::string square_name(int sq) {
    if (sq < 0 || sq >= 64)
        return "-";

    std::string name;

    name += char('a' + file_of(sq));
    name += char('1' + rank_of(sq));

    return name;
}
int parse_square(const std::string& s) {
    if (s.size() != 2)
        return SQ_NONE;

    if (s[0] < 'a' || s[0] > 'h')
        return SQ_NONE;

    if (s[1] < '1' || s[1] > '8')
        return SQ_NONE;

    int file = s[0] - 'a';
    int rank = s[1] - '1';

    return make_square(file, rank);
}