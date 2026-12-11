// The notation of the variants (variant.hpp): FEN in and out, SAN and UCI.

#include <algorithm>
#include <cctype>
#include <charconv>

#include "variant.hpp"
#include "variant_detail.hpp"
#include "zobrist.hpp"

namespace fcg::study {

namespace {

using namespace variant_detail;

std::vector<std::string_view> fields(std::string_view text) {
    std::vector<std::string_view> out;
    std::size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
        const auto start = i;
        while (i < text.size() && !std::isspace(static_cast<unsigned char>(text[i]))) ++i;
        if (i > start) out.push_back(text.substr(start, i - start));
    }
    return out;
}

std::optional<int> number(std::string_view s) {
    int n = 0;
    if (s.empty() || s.size() > 6) return std::nullopt;
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), n);
    if (ec != std::errc{} || end != s.data() + s.size() || n < 0) return std::nullopt;
    return n;
}

}  // namespace

// --- FEN ---

bool VariantBoard::setFen(std::string_view fen, Variant variant) {
    VariantBoard t(nullptr);
    t.variant_   = variant;
    const auto f = fields(fen);
    if (f.size() < 2) return false;
    const bool crazyhouse = variant == Variant::Crazyhouse;

    // The board, its reserve in brackets or as a ninth rank, "~" after a promoted piece.
    std::string_view board = f[0];
    std::string_view reserve;
    bool has_reserve = false;
    if (const auto open = board.find('['); open != std::string_view::npos) {
        if (board.back() != ']') return false;
        reserve     = board.substr(open + 1, board.size() - open - 2);
        board       = board.substr(0, open);
        has_reserve = true;
    } else if (std::count(board.begin(), board.end(), '/') == 8) {
        const auto slash = board.rfind('/');
        reserve          = board.substr(slash + 1);
        board            = board.substr(0, slash);
        has_reserve      = true;
    }
    if (has_reserve && !crazyhouse) return false;
    int rank = 7, file = 0;
    for (std::size_t i = 0; i < board.size(); ++i) {
        const char c = board[i];
        if (c == '/') {
            if (file != 8 || rank == 0) return false;
            --rank;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
            if (file > 8) return false;
        } else if (c == '~') {
            if (file == 0) return false;
            if (crazyhouse) t.setPromoted(rank * 8 + file - 1, true);
        } else {
            const int kind = kindOfLetter(c);
            if (kind == NO_KIND || file > 7) return false;
            t.put(rank * 8 + file, std::isupper(static_cast<unsigned char>(c)) ? WHITE_SIDE : BLACK_SIDE, kind);
            ++file;
        }
    }
    if (rank != 0 || file != 8) return false;
    if (!reserve.empty() && reserve != "-") {
        for (const char c : reserve) {
            const int kind = kindOfLetter(c);
            if (kind == NO_KIND || kind == KING) return false;
            const int side = std::isupper(static_cast<unsigned char>(c)) ? WHITE_SIDE : BLACK_SIDE;
            if (t.pocket_[side][kind] >= 32) return false;
            t.setPocket(side, kind, t.pocket_[side][kind] + 1);
        }
    }
    // A promoted mark on a pawn or a king, or on nothing, is no mark.
    for (uint64_t b = t.promoted_; b; b &= b - 1) {
        const int s = lowest(b);
        if (!t.board_[s] || kindOf(t.board_[s]) == PAWN || kindOf(t.board_[s]) == KING) t.setPromoted(s, false);
    }

    if (f[1] == "w") {
        t.stm_ = WHITE_SIDE;
        t.key_ ^= zobrist::whiteToMove();
    } else if (f[1] == "b") {
        t.stm_ = BLACK_SIDE;
    } else {
        return false;
    }

    // The fields after: castling, en passant, three-check's checks in either form, the move numbers.
    std::string_view castling = f.size() > 2 ? f[2] : "-";
    std::string_view ep       = f.size() > 3 ? f[3] : "-";
    std::vector<int> numbers;
    for (std::size_t i = 4; i < f.size(); ++i) {
        const auto w = f[i];
        if (const auto plus = w.find('+'); plus != std::string_view::npos) {
            if (variant != Variant::ThreeCheck) return false;
            if (w.front() == '+') {  // checks given: "+1+0"
                const auto rest = w.substr(1);
                const auto p    = rest.find('+');
                const auto a    = number(rest.substr(0, p)),
                           b    = p == std::string_view::npos ? std::nullopt : number(rest.substr(p + 1));
                if (!a || !b || *a > 3 || *b > 3) return false;
                t.setChecks(WHITE_SIDE, *a);
                t.setChecks(BLACK_SIDE, *b);
            } else {  // checks left: "3+3"
                const auto a = number(w.substr(0, plus)), b = number(w.substr(plus + 1));
                if (!a || !b || *a > 3 || *b > 3) return false;
                t.setChecks(WHITE_SIDE, 3 - *a);
                t.setChecks(BLACK_SIDE, 3 - *b);
            }
            continue;
        }
        const auto n = number(w);
        if (!n || numbers.size() >= 2) return false;
        numbers.push_back(*n);
    }
    if (!numbers.empty()) t.halfmove_ = static_cast<uint16_t>(std::min(numbers[0], 9999));
    if (numbers.size() > 1) t.fullmove_ = static_cast<uint16_t>(std::clamp(numbers[1], 1, 9999));

    // Castling rights: KQkq for the outermost rooks, or by the rook's file; one without its king and rook on their
    // first rank is left out, and so is every right where the variant has no castling.
    if (castling != "-") {
        for (const char c : castling) {
            const int side = std::isupper(static_cast<unsigned char>(c)) ? WHITE_SIDE : BLACK_SIDE;
            const int back = side == WHITE_SIDE ? 0 : 56;
            const char u   = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            if (u != 'K' && u != 'Q' && (u < 'A' || u > 'H')) return false;
            if (variant == Variant::Antichess || variant == Variant::RacingKings) continue;
            const uint64_t kings = t.bb_[side][KING] & (RANK_1 << back);
            if (!kings) continue;
            const int king       = lowest(kings);
            const uint64_t rooks = t.bb_[side][ROOK] & (RANK_1 << back);
            int rook             = -1;
            if (u == 'K') {
                for (int s = back + 7; s > king; --s)
                    if (rooks & bit(s)) {
                        rook = s;
                        break;
                    }
            } else if (u == 'Q') {
                for (int s = back; s < king; ++s)
                    if (rooks & bit(s)) {
                        rook = s;
                        break;
                    }
            } else if (rooks & bit(back + (u - 'A'))) {
                rook = back + (u - 'A');
            }
            if (rook < 0) continue;
            // Outside Chess960, only the king of the e-file with the rooks of the a- and h-files.
            if (variant != Variant::Chess960 && (fileOf(king) != 4 || (fileOf(rook) != 0 && fileOf(rook) != 7)))
                continue;
            const int which = rook > king ? 0 : 1;
            if (t.rook_[side][which] < 0) {
                t.rook_[side][which] = static_cast<int8_t>(rook);
                t.key_ ^= zobrist::castling(2 * side + which);
            }
        }
    }

    if (!t.validPosition()) return false;

    // The en passant square, kept when a pawn can take there.
    if (ep != "-") {
        const int square = squareOf(ep);
        if (square < 0) return false;
        const int them   = 1 - t.stm_;
        const int pawn   = square + (t.stm_ == WHITE_SIDE ? -8 : 8);
        const int expect = t.stm_ == WHITE_SIDE ? 5 : 2;
        if (rankOf(square) == expect && !t.board_[square] && t.board_[pawn] == 1 + PAWN + 6 * them) {
            t.setEnPassant(square);
            bool can = false;
            for (uint64_t b = VariantBoard::pawnAttackSquares(them, square) & t.bb_[t.stm_][PAWN]; b && !can;
                 b &= b - 1)
                can = t.isLegal(chess::Move(static_cast<uint16_t>(chess::Move::ENPASSANT | (lowest(b) << 6) | square)));
            if (!can) t.setEnPassant(-1);
        }
    }
    *this = t;
    return true;
}

std::optional<VariantBoard> VariantBoard::fromFen(std::string_view fen, Variant variant) {
    VariantBoard board(nullptr);
    if (!board.setFen(fen, variant)) return std::nullopt;
    return board;
}

bool VariantBoard::validPosition() const noexcept {
    const int white_kings = __builtin_popcountll(bb_[WHITE_SIDE][KING]);
    const int black_kings = __builtin_popcountll(bb_[BLACK_SIDE][KING]);
    switch (variant_) {
        case Variant::Antichess:
            break;
        case Variant::Horde:
            if (white_kings != 0 || black_kings != 1) return false;
            break;
        default:
            if (white_kings != 1 || black_kings != 1) return false;
    }
    // No pawn on the first or last rank, but horde's White's on its first.
    const uint64_t pawns   = bb_[WHITE_SIDE][PAWN] | bb_[BLACK_SIDE][PAWN];
    const uint64_t allowed = variant_ == Variant::Horde ? (bb_[WHITE_SIDE][PAWN] & RANK_1) : uint64_t{0};
    if (pawns & (RANK_1 | RANK_8) & ~allowed) return false;
    if (variant_ == Variant::RacingKings && pawns) return false;
    // The side not to move is not in check: it would be taken.
    if (variant_ == Variant::RacingKings) return !kingAttacked(WHITE_SIDE) && !kingAttacked(BLACK_SIDE);
    if (variantHasCheck(variant_) && kingAttacked(1 - stm_)) return false;
    return true;
}

std::string VariantBoard::boardFen() const {
    std::string out;
    for (int rank = 7; rank >= 0; --rank) {
        int empty = 0;
        for (int file = 0; file < 8; ++file) {
            const int s = rank * 8 + file;
            if (!board_[s]) {
                ++empty;
                continue;
            }
            if (empty) out += static_cast<char>('0' + empty);
            empty        = 0;
            const char c = LETTERS[kindOf(board_[s])];
            out += sideOf(board_[s]) == WHITE_SIDE ? c : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (variant_ == Variant::Crazyhouse && (promoted_ & bit(s))) out += '~';
        }
        if (empty) out += static_cast<char>('0' + empty);
        if (rank) out += '/';
    }
    if (variant_ == Variant::Crazyhouse) {
        out += '[';
        for (int side = 0; side < 2; ++side)
            for (int kind = PAWN; kind <= QUEEN; ++kind)
                out.append(pocket_[side][kind],
                           side == WHITE_SIDE
                               ? LETTERS[kind]
                               : static_cast<char>(std::tolower(static_cast<unsigned char>(LETTERS[kind]))));
        out += ']';
    }
    return out;
}

std::string VariantBoard::castlingFen() const {
    std::string out;
    for (int side = 0; side < 2; ++side) {
        for (int which = 0; which < 2; ++which) {
            const int rook = rook_[side][which];
            if (rook < 0) continue;
            char c = which == 0 ? (fileOf(rook) == 7 ? 'K' : static_cast<char>('A' + fileOf(rook)))
                                : (fileOf(rook) == 0 ? 'Q' : static_cast<char>('A' + fileOf(rook)));
            if (side == BLACK_SIDE) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            out += c;
        }
    }
    return out.empty() ? "-" : out;
}

std::string VariantBoard::epd() const {
    std::string out = boardFen();
    out += stm_ == WHITE_SIDE ? " w " : " b ";
    out += castlingFen();
    out += ' ';
    out += ep_ >= 0 ? squareName(ep_) : "-";
    if (variant_ == Variant::ThreeCheck)
        out += " +" + std::to_string(checks_[WHITE_SIDE]) + "+" + std::to_string(checks_[BLACK_SIDE]);
    return out;
}

std::string VariantBoard::fen(FenForm form) const {
    std::string out = boardFen();
    out += stm_ == WHITE_SIDE ? " w " : " b ";
    out += castlingFen();
    out += ' ';
    out += ep_ >= 0 ? squareName(ep_) : "-";
    // The standard's three-check: the checks each side has left to give, between the en passant square and the
    // halfmove clock.
    if (variant_ == Variant::ThreeCheck && form == FenForm::Standard)
        out += ' ' + std::to_string(std::max(0, 3 - checks_[WHITE_SIDE])) + '+' +
               std::to_string(std::max(0, 3 - checks_[BLACK_SIDE]));
    out += ' ' + std::to_string(halfmove_) + ' ' + std::to_string(fullmove_);
    if (variant_ == Variant::ThreeCheck && form == FenForm::Lichess)
        out += " +" + std::to_string(checks_[WHITE_SIDE]) + "+" + std::to_string(checks_[BLACK_SIDE]);
    return out;
}

// --- SAN ---

namespace {

std::string sanOf(const VariantBoard& board, chess::Move move, const std::array<std::string_view, 5>* letters) {
    const auto p = parts(move);
    if (p.kind == MoveKind::Null) return "--";
    // The letter of a piece: English, or the language's (king, queen, rook, bishop, knight).
    const auto letter = [&](int kind) -> std::string {
        if (!letters) return std::string(1, LETTERS[kind]);
        switch (kind) {
            case KING:
                return std::string((*letters)[0]);
            case QUEEN:
                return std::string((*letters)[1]);
            case ROOK:
                return std::string((*letters)[2]);
            case BISHOP:
                return std::string((*letters)[3]);
            case KNIGHT:
                return std::string((*letters)[4]);
            default:
                return {};
        }
    };
    // A move that is none here (from an empty square): written as UCI writes it, never read as a piece.
    if (p.kind != MoveKind::Drop && !board.on(p.from)) return variantUci(board, move);
    std::string san;
    if (p.kind == MoveKind::Drop) {
        san = (p.promotion == PAWN && letters ? std::string() : letter(p.promotion)) + "@" + squareName(p.to);
    } else if (p.kind == MoveKind::Castling) {
        san = fileOf(p.to) > fileOf(p.from) ? "O-O" : "O-O-O";
    } else {
        const int kind = kindOf(board.on(p.from));
        VariantMoves moves;
        board.legalMoves(moves);
        if (kind == PAWN) {
            if (board.isCapture(move)) san = std::string(1, static_cast<char>('a' + fileOf(p.from))) + "x";
            san += squareName(p.to);
            if (p.promotion != NO_KIND) san += "=" + letter(p.promotion);
        } else {
            // Another piece of the kind that can go there: its file, else its rank, else both tell them apart.
            bool other = false, same_file = false, same_rank = false;
            for (const auto m : moves) {
                const auto q = parts(m);
                if (q.kind == MoveKind::Drop || q.kind == MoveKind::Castling || q.from == p.from || q.to != p.to)
                    continue;
                if (kindOf(board.on(q.from)) != kind) continue;
                other     = true;
                same_file = same_file || fileOf(q.from) == fileOf(p.from);
                same_rank = same_rank || rankOf(q.from) == rankOf(p.from);
            }
            san = letter(kind);
            if (other) {
                if (!same_file)
                    san += static_cast<char>('a' + fileOf(p.from));
                else if (!same_rank)
                    san += static_cast<char>('1' + rankOf(p.from));
                else
                    san += squareName(p.from);
            }
            if (board.isCapture(move)) san += 'x';
            san += squareName(p.to);
        }
    }
    // "#" when the move ends the game with a win, "+" for a check (Lichess's marks).
    const auto next = board.after(move);
    if (next.end().decisive())
        san += '#';
    else if (next.inCheck())
        san += '+';
    return san;
}

}  // namespace

std::string variantSan(const VariantBoard& board, chess::Move move) { return sanOf(board, move, nullptr); }

std::string variantSan(const VariantBoard& board, chess::Move move, const std::array<std::string_view, 5>& letters) {
    return sanOf(board, move, &letters);
}

std::optional<chess::Move> parseVariantSan(const VariantBoard& board, std::string_view san) {
    // Its signs after it left out.
    while (!san.empty() && (san.back() == '+' || san.back() == '#' || san.back() == '!' || san.back() == '?'))
        san.remove_suffix(1);
    if (san.empty()) return std::nullopt;
    VariantMoves moves;
    board.legalMoves(moves);
    const auto unique = [&](auto&& wanted) -> std::optional<chess::Move> {
        std::optional<chess::Move> found;
        for (const auto m : moves) {
            if (!wanted(m)) continue;
            if (found) return std::nullopt;
            found = m;
        }
        return found;
    };

    if (san == "O-O" || san == "0-0" || san == "O-O-O" || san == "0-0-0") {
        const bool short_side = san.size() == 3;
        return unique([&](chess::Move m) {
            const auto q = parts(m);
            return q.kind == MoveKind::Castling && (fileOf(q.to) > fileOf(q.from)) == short_side;
        });
    }
    if (const auto at = san.find('@'); at != std::string_view::npos) {
        // "N@d4", "P@d6" or "@d6".
        const int square = squareOf(san.substr(at + 1));
        if (square < 0 || at > 1) return std::nullopt;
        const int kind = at == 0 ? PAWN : kindOfLetter(san[0]);
        if (kind == NO_KIND || kind == KING || (at == 1 && !std::isupper(static_cast<unsigned char>(san[0]))))
            return std::nullopt;
        const auto drop = dropMove(kind, square);
        return std::find(moves.begin(), moves.end(), drop) != moves.end() ? std::optional(drop) : std::nullopt;
    }

    // [piece][file][rank][x]square[=promotion]
    int promotion = NO_KIND;
    if (san.size() >= 3 && std::isalpha(static_cast<unsigned char>(san.back()))) {
        // "e8=Q", or "e8Q" and "e8q": after a square, a letter can only be what the pawn becomes.
        const char c      = san.back();
        const char before = san[san.size() - 2];
        if (before != '=' && (before < '1' || before > '8')) return std::nullopt;
        promotion = kindOfLetter(c);
        if (promotion == NO_KIND || promotion == PAWN) return std::nullopt;
        san.remove_suffix(before == '=' ? 2 : 1);
    }
    if (san.size() < 2) return std::nullopt;
    const int to = squareOf(san.substr(san.size() - 2));
    if (to < 0) return std::nullopt;
    san.remove_suffix(2);
    int kind = PAWN;
    if (!san.empty() && std::isupper(static_cast<unsigned char>(san.front()))) {
        kind = kindOfLetter(san.front());
        if (kind == NO_KIND || kind == PAWN) return std::nullopt;
        san.remove_prefix(1);
    }
    int from_file = -1, from_rank = -1;
    for (const char c : san) {
        if (c >= 'a' && c <= 'h')
            from_file = c - 'a';
        else if (c >= '1' && c <= '8')
            from_rank = c - '1';
        else if (c != 'x' && c != ':' && c != '-')
            return std::nullopt;
    }
    return unique([&](chess::Move m) {
        const auto q = parts(m);
        if (q.kind == MoveKind::Drop || q.kind == MoveKind::Castling || q.to != to) return false;
        if (kindOf(board.on(q.from)) != kind) return false;
        if (q.promotion != promotion) return false;
        if (from_file >= 0 && fileOf(q.from) != from_file) return false;
        if (from_rank >= 0 && rankOf(q.from) != from_rank) return false;
        return true;
    });
}

// --- UCI ---

std::string variantUci(const VariantBoard& board, chess::Move move) {
    const auto p = parts(move);
    if (p.kind == MoveKind::Null) return "0000";
    if (p.kind == MoveKind::Drop) return std::string(1, LETTERS[p.promotion]) + "@" + squareName(p.to);
    if (p.kind == MoveKind::Castling && !board.chess960()) {
        const int to = (p.from & ~7) + (fileOf(p.to) > fileOf(p.from) ? 6 : 2);
        return squareName(p.from) + squareName(to);
    }
    std::string out = squareName(p.from) + squareName(p.to);
    if (p.promotion != NO_KIND)
        out += static_cast<char>(std::tolower(static_cast<unsigned char>(LETTERS[p.promotion])));
    return out;
}

std::optional<chess::Move> parseVariantUci(const VariantBoard& board, std::string_view uci) {
    VariantMoves moves;
    board.legalMoves(moves);
    for (const auto m : moves)
        if (variantUci(board, m) == uci) return m;
    // Castling in its other form: the king to its rook's square, or two squares.
    for (const auto m : moves) {
        const auto p = parts(m);
        if (p.kind != MoveKind::Castling) continue;
        const int two = (p.from & ~7) + (fileOf(p.to) > fileOf(p.from) ? 6 : 2);
        if (uci == squareName(p.from) + squareName(p.to) || uci == squareName(p.from) + squareName(two)) return m;
    }
    return std::nullopt;
}

}  // namespace fcg::study
