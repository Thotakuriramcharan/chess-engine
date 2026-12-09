#include "board.h"
#include "move.h"
#include <array>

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
    history.clear();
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
std::string Move::to_uci() const {
    if (is_none())
        return "0000";

    std::string result =
        square_name(from()) + square_name(to());

    if (is_promotion())
        result += "nbrq"[promo_offset()];

    return result;
}
static const std::array<int, 64>& castling_mask() {
    static const std::array<int, 64> masks = [] {
        std::array<int, 64> a;
        a.fill(ALL_CASTLING);

        a[A1] = 13;
        a[H1] = 14;
        a[E1] = 12;

        a[A8] = 7;
        a[H8] = 11;
        a[E8] = 3;

        return a;
    }();

    return masks;
}
void Board::make_move(Move m) {
    StateInfo st{
        castling_rights,
        ep_square,
        halfmove_clock,
        NO_PIECE_TYPE,
        hash
    };

    const Color us = side_to_move;
    const Color them = ~us;
    const int from = m.from();
    const int to = m.to();
    const int flags = m.flags();

    const PieceType moving = piece_type_at(from);

    if (flags == EP_CAPTURE) {
        st.captured = PAWN;
        remove_piece(them, PAWN, us == WHITE ? to - 8 : to + 8);
    } else if (m.is_capture()) {
        st.captured = piece_type_at(to);
        remove_piece(them, st.captured, to);
    }

    remove_piece(us, moving, from);

    if (m.is_promotion())
        put_piece(us, PieceType(KNIGHT + m.promo_offset()), to);
    else
        put_piece(us, moving, to);

    if (flags == KING_CASTLE) {
        remove_piece(us, ROOK, us == WHITE ? H1 : H8);
        put_piece(us, ROOK, us == WHITE ? F1 : F8);
    } else if (flags == QUEEN_CASTLE) {
        remove_piece(us, ROOK, us == WHITE ? A1 : A8);
        put_piece(us, ROOK, us == WHITE ? D1 : D8);
    }

    castling_rights &= castling_mask()[from] & castling_mask()[to];

    ep_square = flags == DOUBLE_PUSH ? (from + to) / 2 : SQ_NONE;

    halfmove_clock = moving == PAWN || m.is_capture()
        ? 0
        : halfmove_clock + 1;

    if (us == BLACK)
        ++fullmove_number;

    side_to_move = them;
    history.push_back(st);
}
void Board::unmake_move(Move m) {
    const StateInfo st = history.back();
    history.pop_back();

    side_to_move = ~side_to_move;

    const Color us = side_to_move;
    const Color them = ~us;
    const int from = m.from();
    const int to = m.to();
    const int flags = m.flags();

    if (us == BLACK)
        --fullmove_number;

    if (m.is_promotion()) {
        remove_piece(us, PieceType(KNIGHT + m.promo_offset()), to);
        put_piece(us, PAWN, from);
    } else {
        PieceType moving = piece_type_at(to);
        remove_piece(us, moving, to);
        put_piece(us, moving, from);
    }

    if (flags == KING_CASTLE) {
        remove_piece(us, ROOK, us == WHITE ? F1 : F8);
        put_piece(us, ROOK, us == WHITE ? H1 : H8);
    } else if (flags == QUEEN_CASTLE) {
        remove_piece(us, ROOK, us == WHITE ? D1 : D8);
        put_piece(us, ROOK, us == WHITE ? A1 : A8);
    }

    if (flags == EP_CAPTURE)
        put_piece(them, PAWN, us == WHITE ? to - 8 : to + 8);
    else if (st.captured != NO_PIECE_TYPE)
        put_piece(them, st.captured, to);

    castling_rights = st.castling_rights;
    ep_square = st.ep_square;
    halfmove_clock = st.halfmove_clock;
    hash = st.hash;
}
bool same_position(const Board& a, const Board& b) {
    for (int c = 0; c < COLOR_NB; ++c) {
        for (int pt = 0; pt < PIECE_TYPE_NB; ++pt) {
            if (a.pieces[c][pt] != b.pieces[c][pt])
                return false;
        }

        if (a.by_color[c] != b.by_color[c])
            return false;
    }

    return a.occupied == b.occupied
        && a.side_to_move == b.side_to_move
        && a.castling_rights == b.castling_rights
        && a.ep_square == b.ep_square
        && a.halfmove_clock == b.halfmove_clock
        && a.fullmove_number == b.fullmove_number
        && a.hash == b.hash;
}