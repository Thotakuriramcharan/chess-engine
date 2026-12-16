#include "board.h"
#include "move.h"
#include <array>
#include <sstream>
#include <cctype>
#include <charconv>
#include <system_error>
#include "zobrist.h"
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
    zobrist::init();
hash = zobrist::castling[0];
    history.clear();
}
void Board::put_piece(Color c, PieceType pt, int sq) {
    Bitboard m = bit(sq);

    pieces[c][pt] |= m;
    by_color[c] |= m;
    occupied |= m;

    hash ^= zobrist::piece[c][pt][sq];
}


void Board::remove_piece(Color c, PieceType pt, int sq) {
    Bitboard m = bit(sq);

    pieces[c][pt] &= ~m;
    by_color[c] &= ~m;
    occupied &= ~m;

    hash ^= zobrist::piece[c][pt][sq];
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
    set_fen(START_FEN);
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

    const int old_castling = castling_rights;
const int old_ep = ep_square;

castling_rights &= castling_mask()[from] & castling_mask()[to];

    ep_square = flags == DOUBLE_PUSH ? (from + to) / 2 : SQ_NONE;

    halfmove_clock = moving == PAWN || m.is_capture()
        ? 0
        : halfmove_clock + 1;

    if (us == BLACK)
        ++fullmove_number;

    side_to_move = them;

hash ^= zobrist::castling[old_castling];
hash ^= zobrist::castling[castling_rights];

if (old_ep != SQ_NONE) {
    hash ^= zobrist::en_passant[old_ep & 7];
}

if (ep_square != SQ_NONE) {
    hash ^= zobrist::en_passant[ep_square & 7];
}

hash ^= zobrist::side;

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
static bool parse_fen_number(const std::string& token, int& value) {
    if (token.empty() ||
        token.find_first_not_of("0123456789") != std::string::npos)
        return false;

    const char* first = token.data();
    const char* last = first + token.size();

    auto result = std::from_chars(first, last, value);

    return result.ec == std::errc{} && result.ptr == last;
}
bool Board::set_fen(const std::string& fen) {
    clear();

    auto fail = [this]() {
        clear();
        return false;
    };

    std::istringstream ss(fen);

    std::string placement, side, castle, ep;

    if (!(ss >> placement >> side >> castle >> ep))
        return fail();

    int hm = 0;
    int fm = 1;

    std::string token;

    if (ss >> token) {
        if (!parse_fen_number(token, hm))
            return fail();

        if (ss >> token) {
            if (!parse_fen_number(token, fm) || fm < 1)
                return fail();

            if (ss >> token)
                return fail();
        }
    }

    int rank = 7;
    int file = 0;

    for (char ch : placement) {
        if (ch == '/') {
            if (file != 8 || rank == 0)
                return fail();

            --rank;
            file = 0;
        } else if (ch >= '1' && ch <= '8') {
            file += ch - '0';

            if (file > 8)
                return fail();
        } else {
            if (file >= 8)
                return fail();

            unsigned char letter = static_cast<unsigned char>(ch);

            Color col = std::isupper(letter) ? WHITE : BLACK;
            PieceType pt;

            switch (std::tolower(letter)) {
                case 'p': pt = PAWN; break;
                case 'n': pt = KNIGHT; break;
                case 'b': pt = BISHOP; break;
                case 'r': pt = ROOK; break;
                case 'q': pt = QUEEN; break;
                case 'k': pt = KING; break;
                default: return fail();
            }

            put_piece(col, pt, make_square(file, rank));

            ++file;
        }
    }

    if (rank != 0 || file != 8)
        return fail();

    if (popcount(pieces[WHITE][KING]) != 1 ||
        popcount(pieces[BLACK][KING]) != 1)
        return fail();

    if (side == "w")
        side_to_move = WHITE;
    else if (side == "b")
        side_to_move = BLACK;
    else
        return fail();

    castling_rights = 0;

    if (castle != "-") {
        for (char ch : castle) {
            int right;

            switch (ch) {
                case 'K': right = WHITE_OO; break;
                case 'Q': right = WHITE_OOO; break;
                case 'k': right = BLACK_OO; break;
                case 'q': right = BLACK_OOO; break;
                default: return fail();
            }

            if (castling_rights & right)
                return fail();

            castling_rights |= right;
        }
    }

    ep_square = SQ_NONE;

    if (ep != "-") {
        ep_square = parse_square(ep);

        if (ep_square == SQ_NONE)
            return fail();

        int expected_rank = side_to_move == WHITE ? 5 : 2;

        if (rank_of(ep_square) != expected_rank ||
            test_bit(occupied, ep_square))
            return fail();
    }

    halfmove_clock = hm;
    fullmove_number = fm;
    hash = zobrist::compute(*this);
    return true;
}
std::string Board::to_fen() const {
    std::string fen;

    const char* white_pieces = "PNBRQK";
    const char* black_pieces = "pnbrqk";

    for (int rank = 7; rank >= 0; --rank) {
        int empty = 0;

        for (int file = 0; file < 8; ++file) {
            int sq = make_square(file, rank);
            PieceType pt = piece_type_at(sq);

            if (pt == NO_PIECE_TYPE) {
                ++empty;
            } else {
                if (empty > 0) {
                    fen += char('0' + empty);
                    empty = 0;
                }

                Color col = color_at(sq);

                fen += col == WHITE
                    ? white_pieces[pt]
                    : black_pieces[pt];
            }
        }

        if (empty > 0)
            fen += char('0' + empty);

        if (rank > 0)
            fen += '/';
    }

    fen += side_to_move == WHITE ? " w " : " b ";

    if (castling_rights == 0) {
        fen += '-';
    } else {
        if (castling_rights & WHITE_OO)
            fen += 'K';

        if (castling_rights & WHITE_OOO)
            fen += 'Q';

        if (castling_rights & BLACK_OO)
            fen += 'k';

        if (castling_rights & BLACK_OOO)
            fen += 'q';
    }

    fen += ' ';
    fen += ep_square == SQ_NONE ? "-" : square_name(ep_square);

    fen += ' ';
    fen += std::to_string(halfmove_clock);

    fen += ' ';
    fen += std::to_string(fullmove_number);

    return fen;
}