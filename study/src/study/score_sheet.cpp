#include "score_sheet.hpp"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdlib>
#include <functional>
#include <map>

#include <fmt/include/fmt/format.h>

#include "comment_langs.hpp"
#include "game_tree.hpp"
#include "pgn_lexer.hpp"
#include "pgn_reader.hpp"

namespace fcg::study {

namespace {

// The move written without what does not name it: the symbols and check signs after it, "e.p.", a castling's zeros.
std::string bareSan(std::string_view san) {
    std::string s(san);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(0, 1);
    if (const auto ep = s.find("e.p."); ep != std::string::npos) s.erase(ep);
    while (!s.empty() && (s.back() == '!' || s.back() == '?' || s.back() == '+' || s.back() == '#')) s.pop_back();
    if (s == "0-0" || s == "O-0" || s == "0-O") s = "O-O";
    if (s == "0-0-0" || s == "O-O-0" || s == "0-0-O") s = "O-O-O";
    return s;
}

bool isFile(char c) { return c >= 'a' && c <= 'h'; }
bool isRank(char c) { return c >= '1' && c <= '8'; }

chess::PieceType pieceOfLetter(char c) {
    switch (c) {
        case 'K':
            return chess::PieceType::KING;
        case 'Q':
            return chess::PieceType::QUEEN;
        case 'R':
            return chess::PieceType::ROOK;
        case 'B':
            return chess::PieceType::BISHOP;
        case 'N':
            return chess::PieceType::KNIGHT;
        default:
            return chess::PieceType::NONE;
    }
}

int pieceValue(chess::PieceType t) {
    switch (static_cast<int>(t)) {
        case static_cast<int>(chess::PieceType::PAWN):
            return 1;
        case static_cast<int>(chess::PieceType::KNIGHT):
        case static_cast<int>(chess::PieceType::BISHOP):
            return 3;
        case static_cast<int>(chess::PieceType::ROOK):
            return 5;
        case static_cast<int>(chess::PieceType::QUEEN):
            return 9;
        default:
            return 0;
    }
}

bool isCastling(const chess::Move& m) { return m.typeOf() == chess::Move::CASTLING; }

// Whether the legal move `m` is a capture (en passant included).
bool captures(const chess::Board& board, const chess::Move& m) {
    if (isCastling(m)) return false;
    if (m.typeOf() == chess::Move::ENPASSANT) return true;
    const auto target = board.at(m.to());
    return target != chess::Piece::NONE && target.color() != board.sideToMove();
}

chess::PieceType movedType(const chess::Board& board, const chess::Move& m) { return board.at(m.from()).type(); }

// Whether a legal move is the one the parts write; castling by its side, the rest by piece, square, capture sign,
// promotion and the hints of where it comes from.
bool partsMatch(const chess::Board& board, const SanParts& p, const chess::Move& m) {
    if (p.castle_short || p.castle_long) {
        if (!isCastling(m)) return false;
        return p.castle_short ? m.to() > m.from() : m.to() < m.from();
    }
    if (isCastling(m) || m.to().index() != p.to) return false;
    if (movedType(board, m) != p.piece) return false;
    if (captures(board, m) != p.capture) return false;
    if (p.from_file >= 0 && static_cast<int>(m.from().file()) != p.from_file) return false;
    if (p.from_rank >= 0 && static_cast<int>(m.from().rank()) != p.from_rank) return false;
    const bool promotion = m.typeOf() == chess::Move::PROMOTION;
    if (promotion != (p.promotion != chess::PieceType::NONE)) return false;
    if (promotion && m.promotionType() != p.promotion) return false;
    return true;
}

// The one legal move that the parts write; none when no move or several do.
std::optional<chess::Move> matchParts(const chess::Board& board, const SanParts& p) {
    if (!p.ok) return std::nullopt;
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    std::optional<chess::Move> found;
    for (const auto& m : legal) {
        if (!partsMatch(board, p, m)) continue;
        if (found) return std::nullopt;  // ambiguous
        found = m;
    }
    return found;
}

// The board after a move, the original kept.
chess::Board after(chess::Board board, const chess::Move& m) {
    board.makeMove<true>(m);
    return board;
}

// How far `parts`, from `from` on, play one after the other from `board`: how many, the board where they stop, and the
// name of the move they stop at (or of the last one, when all play).
struct Plays {
    int n = 0;
    std::string reach;
};

std::string numbered(const chess::Board& board, const std::string& san);

Plays playsFrom(chess::Board board, const std::vector<SanParts>& parts, const std::vector<PendingMove>& pending,
                std::size_t from) {
    Plays out;
    std::string last;
    for (std::size_t i = from; i < parts.size(); ++i) {
        const auto m = matchParts(board, parts[i]);
        if (!m) {
            out.reach = numbered(board, pending[i].san);
            return out;
        }
        last = numbered(board, chess::uci::moveToSan(board, *m));
        board.makeMove<true>(*m);
        ++out.n;
    }
    out.reach = last;
    return out;
}

// The material two plies after a candidate's moves (as far as the moves waiting play), less before, for `side`.
int materialAfter(const chess::Board& before, chess::Board board, const std::vector<SanParts>& parts, std::size_t next,
                  chess::Color side) {
    for (std::size_t i = next; i < parts.size() && i < next + 2; ++i) {
        const auto m = matchParts(board, parts[i]);
        if (!m) break;
        board.makeMove<true>(*m);
    }
    return materialBalance(board, side) - materialBalance(before, side);
}

// The number of a move waiting from the position it would be played in: "20.Qh5", "18…Qxf2".
std::string numbered(const chess::Board& board, const std::string& san) {
    return fmt::format("{}{}{}", board.fullMoveNumber(), board.sideToMove() == chess::Color::WHITE ? "." : "…", san);
}

// A word of a sheet kept as a move waiting: one word, without what would end a PGN command or comment.
std::string sheetWord(std::string_view word) {
    std::string out;
    for (const char c : word)
        if (c != '"' && c != ']' && c != '[' && c != '{' && c != '}' && c != '\\' &&
            !std::isspace(static_cast<unsigned char>(c)))
            out += c;
    return out;
}

bool resultWord(std::string_view w) {
    return w == "1-0" || w == "0-1" || w == "1/2-1/2" || w == "\xC2\xBD-\xC2\xBD" || w == "*";
}

std::vector<ReplayMove>& movesOf(GameTree& tree, int line) {
    return line < 0 ? tree.main.moves : tree.variations[static_cast<std::size_t>(line)].moves;
}
std::vector<PendingMove>& pendingOf(GameTree& tree, int line) {
    return line < 0 ? tree.main.pending : tree.variations[static_cast<std::size_t>(line)].pending;
}

ReplayMove replayed(const chess::Board& board, const chess::Move& m, const PendingMove* times) {
    ReplayMove rm;
    rm.move  = m;
    rm.san   = moveSan(board, m);
    rm.mover = board.sideToMove();
    if (times) {
        rm.clock_ms     = times->clock_ms;
        rm.notes.emt_ms = times->emt_ms;
    }
    return rm;
}

// Moves replayed by their SAN from `board` (a move without one by its own legal move), notes kept: those that play
// stay, the others go. Returns how many stay.
std::size_t replayKept(std::vector<ReplayMove>& moves, chess::Board board) {
    std::size_t k = 0;
    for (; k < moves.size(); ++k) {
        auto& m = moves[k];
        std::optional<chess::Move> now;
        if (!m.san.empty()) {
            now = sheetMove(board, m.san);
        } else {
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (std::find(legal.begin(), legal.end(), m.move) != legal.end()) now = m.move;
        }
        if (!now) break;
        m.move  = *now;
        m.san   = moveSan(board, *now);
        m.mover = board.sideToMove();
        playMove(board, *now);
    }
    moves.resize(k);
    return k;
}

// The variations marked gone taken out, with those branching from them; the others renumbered.
void dropVariations(GameTree& tree, std::vector<bool> gone) {
    for (bool more = true; more;) {
        more = false;
        for (std::size_t v = 0; v < tree.variations.size(); ++v) {
            const int p = tree.variations[v].parent;
            if (!gone[v] && p >= 0 && gone[static_cast<std::size_t>(p)]) gone[v] = more = true;
        }
    }
    std::vector<int> index(tree.variations.size(), -1);
    std::vector<Variation> kept;
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        if (gone[v]) continue;
        index[v] = static_cast<int>(kept.size());
        kept.push_back(std::move(tree.variations[v]));
    }
    for (auto& v : kept)
        if (v.parent >= 0) v.parent = index[static_cast<std::size_t>(v.parent)];
    tree.variations = std::move(kept);
}

}  // namespace

// --- Moves as written ---

SanParts sanParts(std::string_view written) {
    SanParts p;
    const auto s = bareSan(written);
    if (s.size() < 2) return p;
    if (s == "O-O" || s == "O-O-O") {
        p.ok           = true;
        p.piece        = chess::PieceType::KING;
        p.castle_short = s == "O-O";
        p.castle_long  = !p.castle_short;
        return p;
    }
    std::size_t i = 0;
    if (const auto piece = pieceOfLetter(s[0]); piece != chess::PieceType::NONE) {
        p.piece = piece;
        i       = 1;
    } else if (!isFile(s[0])) {
        return p;
    }
    // The promotion: "=Q", or a letter right after the last rank ("e8Q").
    std::string body = s.substr(i);
    if (const auto eq = body.find('='); eq != std::string::npos) {
        if (eq + 2 != body.size()) return p;
        p.promotion = pieceOfLetter(body[eq + 1]);
        if (p.promotion == chess::PieceType::NONE || p.promotion == chess::PieceType::KING) return p;
        body.erase(eq);
    } else if (p.piece == chess::PieceType::PAWN && body.size() >= 3 &&
               pieceOfLetter(body.back()) != chess::PieceType::NONE &&
               (body[body.size() - 2] == '1' || body[body.size() - 2] == '8')) {
        p.promotion = pieceOfLetter(body.back());
        if (p.promotion == chess::PieceType::KING) return p;
        body.pop_back();
    }
    // From the end: the square, the capture sign, then the hints of where it comes from.
    if (body.size() < 2 || !isFile(body[body.size() - 2]) || !isRank(body.back())) return p;
    p.to = (body.back() - '1') * 8 + (body[body.size() - 2] - 'a');
    body.resize(body.size() - 2);
    if (!body.empty() && (body.back() == 'x' || body.back() == ':')) {
        p.capture = true;
        body.pop_back();
    }
    std::size_t j = 0;
    if (j < body.size() && isFile(body[j])) p.from_file = body[j++] - 'a';
    if (j < body.size() && isRank(body[j])) p.from_rank = body[j++] - '1';
    if (j != body.size()) return p;
    // A pawn that takes says its file; one that goes forward stays on its file. A pawn going to another file takes,
    // its sign written or not ("ed5" is exd5): its files say it.
    if (p.piece == chess::PieceType::PAWN && p.capture && p.from_file < 0) return p;
    if (p.piece == chess::PieceType::PAWN && !p.capture && p.from_file >= 0 && p.from_file != p.to % 8) {
        if (std::abs(p.from_file - p.to % 8) != 1) return p;
        p.capture = true;
    } else if (p.piece == chess::PieceType::PAWN && !p.capture && (p.from_file >= 0 || p.from_rank >= 0)) {
        p.from_file = -1;
        p.from_rank = -1;
    }
    p.ok = true;
    return p;
}

std::optional<chess::Move> sheetMove(const chess::Board& board, std::string_view san) {
    // A null move (#183) passes, but never in check.
    if (san == NULL_MOVE_SAN || san == "Z0")
        return board.inCheck() ? std::nullopt : std::optional<chess::Move>(chess::Move(chess::Move::NULL_MOVE));
    return matchParts(board, sanParts(san));
}

SheetFaultInfo sheetFault(const chess::Board& board, std::string_view san) {
    SheetFaultInfo info;
    const auto p = sanParts(san);
    if (!p.ok) {
        info.fault = SheetFault::NotAMove;
        return info;
    }
    if (matchParts(board, p)) return info;
    info.piece  = p.piece;
    info.square = p.to;
    if (p.castle_short || p.castle_long) {
        info.fault = SheetFault::Castling;
        return info;
    }
    const auto side = board.sideToMove();
    auto pieces     = board.pieces(p.piece, side);
    if (pieces.empty()) {
        info.fault = SheetFault::NoPiece;
        return info;
    }
    const chess::Square to(p.to);
    const auto target = board.at(to);
    if (target != chess::Piece::NONE && target.color() == side) {
        info.fault = SheetFault::OwnPiece;
        return info;
    }
    const bool enemy = target != chess::Piece::NONE;
    const bool ep    = p.piece == chess::PieceType::PAWN && to == board.enpassantSq();
    // The pieces of the kind (from the file or rank written) that go to the square, check aside.
    std::vector<int> reach;
    const auto occ = board.occ();
    while (!pieces.empty()) {
        const chess::Square from(pieces.pop());
        if (p.from_file >= 0 && static_cast<int>(from.file()) != p.from_file) continue;
        if (p.from_rank >= 0 && static_cast<int>(from.rank()) != p.from_rank) continue;
        bool goes = false;
        switch (static_cast<int>(p.piece)) {
            case static_cast<int>(chess::PieceType::PAWN): {
                if (enemy || ep) {
                    goes = (chess::attacks::pawn(side, from) & chess::Bitboard::fromSquare(to)) != 0;
                } else {
                    const int step = side == chess::Color::WHITE ? 8 : -8;
                    const int one  = from.index() + step;
                    goes = one == to.index() ||
                           (one + step == to.index() && board.at(chess::Square(one)) == chess::Piece::NONE &&
                            from.rank() == (side == chess::Color::WHITE ? chess::Rank::RANK_2 : chess::Rank::RANK_7));
                }
                break;
            }
            case static_cast<int>(chess::PieceType::KNIGHT):
                goes = (chess::attacks::knight(from) & chess::Bitboard::fromSquare(to)) != 0;
                break;
            case static_cast<int>(chess::PieceType::BISHOP):
                goes = (chess::attacks::bishop(from, occ) & chess::Bitboard::fromSquare(to)) != 0;
                break;
            case static_cast<int>(chess::PieceType::ROOK):
                goes = (chess::attacks::rook(from, occ) & chess::Bitboard::fromSquare(to)) != 0;
                break;
            case static_cast<int>(chess::PieceType::QUEEN):
                goes = (chess::attacks::queen(from, occ) & chess::Bitboard::fromSquare(to)) != 0;
                break;
            case static_cast<int>(chess::PieceType::KING):
                goes = (chess::attacks::king(from) & chess::Bitboard::fromSquare(to)) != 0;
                break;
            default:
                break;
        }
        if (goes) reach.push_back(from.index());
    }
    if (reach.empty()) {
        info.fault = SheetFault::NoneReaches;
        return info;
    }
    if (p.capture && !enemy && !ep) {
        info.fault = SheetFault::NothingToTake;
        return info;
    }
    if (!p.capture && enemy) {
        info.fault = SheetFault::TakesUnsaid;
        return info;
    }
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    std::vector<int> legal_from;
    bool promotes = false;
    for (const auto& m : legal) {
        if (isCastling(m) || m.to() != to || std::find(reach.begin(), reach.end(), m.from().index()) == reach.end())
            continue;
        if (m.typeOf() == chess::Move::PROMOTION) promotes = true;
        if (std::find(legal_from.begin(), legal_from.end(), m.from().index()) == legal_from.end())
            legal_from.push_back(m.from().index());
    }
    if (legal_from.empty()) {
        if (board.inCheck()) {
            info.fault    = SheetFault::InCheck;
            auto checkers = board.checkers();
            while (!checkers.empty()) info.checkers.push_back(checkers.pop());
        } else {
            info.fault  = SheetFault::Pinned;
            info.pieces = reach;
        }
        return info;
    }
    if (promotes && p.promotion == chess::PieceType::NONE) {
        info.fault = SheetFault::Promotion;
        return info;
    }
    if (legal_from.size() > 1) {
        info.fault  = SheetFault::Ambiguous;
        info.pieces = legal_from;
        std::sort(info.pieces.begin(), info.pieces.end());
        return info;
    }
    info.fault = SheetFault::NoneReaches;  // what is left: a promotion to a piece it cannot be
    return info;
}

// --- Times typed ---

ClockReading clockReading(std::string_view tc) {
    // "5400+30", "5400", "40/7200:3600+30": the first period's base.
    auto first = tc.substr(0, tc.find(':'));
    if (const auto slash = first.find('/'); slash != std::string_view::npos) first = first.substr(slash + 1);
    first = first.substr(0, first.find('+'));
    if (first.empty() || first.find_first_not_of("0123456789.") != std::string_view::npos)
        return ClockReading::HoursMinutes;
    try {
        return std::stod(std::string(first)) >= 3600 ? ClockReading::HoursMinutes : ClockReading::MinutesSeconds;
    } catch (...) {
        return ClockReading::HoursMinutes;
    }
}

namespace {

// "1:12", "1:12:30", "1:12:30.5": its parts, each digits (the last may have a fraction), at least two.
std::optional<std::vector<double>> timeParts(std::string_view text) {
    std::vector<double> parts;
    std::size_t from = 0;
    while (true) {
        const auto colon = text.find(':', from);
        const auto part  = text.substr(from, colon == std::string_view::npos ? std::string_view::npos : colon - from);
        const bool last  = colon == std::string_view::npos;
        if (part.empty() || part.size() > 4) return std::nullopt;
        const auto allowed = last ? std::string_view("0123456789.") : std::string_view("0123456789");
        if (part.find_first_not_of(allowed) != std::string_view::npos || part.front() == '.' ||
            std::count(part.begin(), part.end(), '.') > 1)
            return std::nullopt;
        try {
            parts.push_back(std::stod(std::string(part)));
        } catch (...) {
            return std::nullopt;
        }
        if (last) break;
        from = colon + 1;
    }
    if (parts.size() < 2 || parts.size() > 3) return std::nullopt;
    // The minutes and seconds after the first part: two digits written, under 60.
    for (std::size_t i = 1; i < parts.size(); ++i)
        if (parts[i] >= 60) return std::nullopt;
    return parts;
}

int64_t millis(double seconds) { return static_cast<int64_t>(seconds * 1000.0 + 0.5); }

}  // namespace

std::optional<int64_t> typedTime(std::string_view text, ClockReading reading) {
    const auto parts = timeParts(text);
    if (!parts) return std::nullopt;
    const auto& v = *parts;
    if (v.size() == 3) return millis(v[0] * 3600 + v[1] * 60 + v[2]);
    // Two parts: the hours have no fraction, nor the minutes of h:mm.
    if (reading == ClockReading::HoursMinutes) {
        if (v[1] != static_cast<int>(v[1])) return std::nullopt;
        return millis(v[0] * 3600 + v[1] * 60);
    }
    return millis(v[0] * 60 + v[1]);
}

std::optional<int64_t> typedSpent(std::string_view text) {
    const auto parts = timeParts(text);
    if (!parts) return std::nullopt;
    const auto& v = *parts;
    return v.size() == 3 ? millis(v[0] * 3600 + v[1] * 60 + v[2]) : millis(v[0] * 60 + v[1]);
}

std::string sheetTime(int64_t ms) {
    const int64_t s = ms / 1000;
    auto out        = fmt::format("{}:{:02}:{:02}", s / 3600, (s / 60) % 60, s % 60);
    if (ms % 1000 != 0) out += fmt::format(".{:03}", ms % 1000);
    return out;
}

TypedEntry readTypedEntry(std::string_view text, ClockReading reading) {
    TypedEntry e;
    std::size_t at = 0;
    bool first     = true;
    while (at < text.size()) {
        while (at < text.size() && std::isspace(static_cast<unsigned char>(text[at]))) ++at;
        if (at >= text.size()) break;
        auto end = at;
        while (end < text.size() && !std::isspace(static_cast<unsigned char>(text[end]))) ++end;
        const auto word = text.substr(at, end - at);
        at              = end;
        const bool time_like =
            word.find(':') != std::string_view::npos ||
            (word.size() > 1 && word.front() == '+' && std::isdigit(static_cast<unsigned char>(word[1])));
        if (first && !time_like) {
            e.move = std::string(word);
            first  = false;
            continue;
        }
        first = false;
        // Symbols after the move, apart from it ("Bd3 !?"), are the move's.
        if (!e.move.empty() && word.find_first_not_of("!?+#") == std::string_view::npos) {
            e.move += std::string(word);
            continue;
        }
        if (word.front() == '+') {
            if (const auto spent = typedSpent(word.substr(1))) {
                e.emt_ms = spent;
                continue;
            }
        } else if (const auto left = typedTime(word, reading)) {
            e.clock_ms = left;
            continue;
        }
        if (e.bad_time.empty()) e.bad_time = std::string(word);
    }
    return e;
}

std::optional<std::string> typedResult(std::string_view text) {
    std::string t(text);
    while (!t.empty() && std::isspace(static_cast<unsigned char>(t.back()))) t.pop_back();
    while (!t.empty() && std::isspace(static_cast<unsigned char>(t.front()))) t.erase(0, 1);
    if (t == "1-0" || t == "1:0") return std::string("1-0");
    if (t == "0-1" || t == "0:1") return std::string("0-1");
    if (t == "1/2" || t == "1/2-1/2" || t == "\xC2\xBD" || t == "\xC2\xBD-\xC2\xBD" || t == "=" || t == "1/2:1/2")
        return std::string("1/2-1/2");
    if (t == "*") return std::string("*");
    return std::nullopt;
}

// --- The moves waiting ---

std::vector<PendingMove> readSheetMoves(std::string_view text, ClockReading reading, std::string* result) {
    std::vector<PendingMove> out;
    std::size_t at = 0;
    while (at < text.size()) {
        while (at < text.size() && std::isspace(static_cast<unsigned char>(text[at]))) ++at;
        if (at >= text.size()) break;
        auto end = at;
        while (end < text.size() && !std::isspace(static_cast<unsigned char>(text[end]))) ++end;
        std::string_view word = text.substr(at, end - at);
        at                    = end;
        if (resultWord(word)) {
            if (result) *result = word == "\xC2\xBD-\xC2\xBD" ? "1/2-1/2" : std::string(word);
            break;
        }
        // A number, glued to its move or not: "14.", "14...", "14…", "14.Nd3".
        if (std::isdigit(static_cast<unsigned char>(word.front()))) {
            std::size_t digits = 0;
            while (digits < word.size() && std::isdigit(static_cast<unsigned char>(word[digits]))) ++digits;
            auto rest = word.substr(digits);
            bool dots = false;
            while (!rest.empty() && (rest.front() == '.' || rest.substr(0, 3) == "\xE2\x80\xA6")) {
                rest.remove_prefix(rest.front() == '.' ? 1 : 3);
                dots = true;
            }
            if (rest.empty() && (dots || digits == word.size())) continue;
            if (dots) {
                word = rest;
            } else if (word.find(':') != std::string_view::npos && !out.empty()) {
                if (const auto left = typedTime(word, reading)) {
                    out.back().clock_ms = left;
                    continue;
                }
            }
        }
        if (word.front() == '+' && word.size() > 1 && !out.empty()) {
            if (const auto spent = typedSpent(word.substr(1))) {
                out.back().emt_ms = spent;
                continue;
            }
        }
        if (auto san = sheetWord(word); !san.empty()) out.push_back({std::move(san), std::nullopt, std::nullopt});
    }
    return out;
}

namespace {

std::string sheetMovesFrom(const std::vector<PendingMove>& moves, int number, bool white) {
    std::string out;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        if (!out.empty()) out += ' ';
        if (white)
            out += fmt::format("{}.", number);
        else if (i == 0)
            out += fmt::format("{}...", number);
        out += sheetWord(moves[i].san);
        if (moves[i].clock_ms) out += " " + sheetTime(*moves[i].clock_ms);
        if (moves[i].emt_ms) out += " +" + sheetTime(*moves[i].emt_ms);
        if (!white) ++number;
        white = !white;
    }
    return out;
}

}  // namespace

std::string sheetMovesText(const std::vector<PendingMove>& moves, const chess::Board& after) {
    return sheetMovesFrom(moves, after.fullMoveNumber(), after.sideToMove() == chess::Color::WHITE);
}

std::string pendingCommand(const std::vector<PendingMove>& moves, const chess::Board& after) {
    return "[%rs pending \"" + sheetMovesText(moves, after) + "\"]";
}

std::string pendingCommand(const std::vector<PendingMove>& moves, int full_move, bool white_to_move) {
    return "[%rs pending \"" + sheetMovesFrom(moves, full_move, white_to_move) + "\"]";
}

std::optional<std::vector<PendingMove>> readPendingCommand(std::string_view command) {
    constexpr std::string_view head = "[%rs pending \"";
    if (command.substr(0, head.size()) != head || command.size() < head.size() + 2 ||
        command.substr(command.size() - 2) != "\"]")
        return std::nullopt;
    const auto inner = command.substr(head.size(), command.size() - head.size() - 2);
    return readSheetMoves(inner, ClockReading::HoursMinutes);
}

std::vector<PendingMove> sheetRemainder(std::string_view pgn, std::size_t played, std::string* result) {
    std::vector<PendingMove> out;
    PgnLexer lex(pgn);
    auto word = lex.next();
    while (word.kind == PgnToken::Tag) word = lex.next();
    int depth         = 0;
    std::size_t sans  = 0;
    bool last_is_ours = false;  // the last main-line move is one of `out`
    for (; word.kind != PgnToken::End && word.kind != PgnToken::Result && word.kind != PgnToken::Tag;
         word = lex.next()) {
        switch (word.kind) {
            case PgnToken::VariationStart:
                ++depth;
                break;
            case PgnToken::VariationEnd:
                if (depth > 0) --depth;
                break;
            case PgnToken::San:
                if (depth != 0) break;
                ++sans;
                last_is_ours = sans > played;
                if (last_is_ours) out.push_back({sheetWord(word.text), std::nullopt, std::nullopt});
                break;
            case PgnToken::Comment:
                if (depth == 0 && last_is_ours && !out.empty()) {
                    ReplayMove probe;
                    (void)applyMoveComment(word.text, probe);
                    if (probe.clock_ms) out.back().clock_ms = probe.clock_ms;
                    if (probe.notes.emt_ms) out.back().emt_ms = probe.notes.emt_ms;
                }
                break;
            default:
                break;
        }
    }
    if (result && word.kind == PgnToken::Result)
        *result = word.text == "\xC2\xBD-\xC2\xBD" ? std::string("1/2-1/2") : std::string(word.text);
    return out;
}

SheetReplay replaySheet(chess::Board board, const std::vector<PendingMove>& moves) {
    SheetReplay r;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        const auto m = sheetMove(board, moves[i].san);
        if (!m) {
            r.pending.assign(moves.begin() + static_cast<std::ptrdiff_t>(i), moves.end());
            break;
        }
        r.played.push_back(replayed(board, *m, &moves[i]));
        playMove(board, *m);
    }
    return r;
}

chess::Board lineEnd(const GameTree& tree, int line, bool chess960) {
    return boardAt(lineOf(tree, line), chess960, INT_MAX);
}

int appendToLine(GameTree& tree, int line, bool chess960, const std::vector<PendingMove>& moves) {
    auto& pending = pendingOf(tree, line);
    if (!pending.empty()) {  // once one waits, those after it wait too, until it is repaired
        pending.insert(pending.end(), moves.begin(), moves.end());
        return 0;
    }
    auto r      = replaySheet(lineEnd(tree, line, chess960), moves);
    auto& list  = movesOf(tree, line);
    const int n = static_cast<int>(r.played.size());
    list.insert(list.end(), std::make_move_iterator(r.played.begin()), std::make_move_iterator(r.played.end()));
    pending = std::move(r.pending);
    return n;
}

int replayPending(GameTree& tree, int line, bool chess960) {
    auto& pending = pendingOf(tree, line);
    if (pending.empty()) return 0;
    auto r      = replaySheet(lineEnd(tree, line, chess960), pending);
    auto& list  = movesOf(tree, line);
    const int n = static_cast<int>(r.played.size());
    list.insert(list.end(), std::make_move_iterator(r.played.begin()), std::make_move_iterator(r.played.end()));
    pendingOf(tree, line) = std::move(r.pending);
    return n;
}

std::pair<int, int> rewriteLine(GameTree& tree, int line, bool chess960, int ply, int remove,
                                const std::vector<chess::Move>& insert) {
    if (line >= static_cast<int>(tree.variations.size())) return {line, 0};
    const int base = line < 0 ? 0 : tree.variations[static_cast<std::size_t>(line)].from;
    auto& list     = movesOf(tree, line);
    const int li   = ply - base;
    if (li < 0 || li > static_cast<int>(list.size())) return {line, static_cast<int>(pendingOf(tree, line).size())};
    remove = std::clamp(remove, 0, static_cast<int>(list.size()) - li);
    std::vector<ReplayMove> tail(list.begin() + li + remove, list.end());
    list.resize(static_cast<std::size_t>(li));
    auto board = boardAt(lineOf(tree, line), chess960, ply);
    for (const auto& m : insert) {
        list.push_back(replayed(board, m, nullptr));
        playMove(board, m);
    }
    const int shift = static_cast<int>(insert.size()) - remove;
    // The rest replayed by its SANs, its notes kept.
    std::vector<ReplayMove> kept = tail;
    const auto k                 = replayKept(kept, board);
    list.insert(list.end(), kept.begin(), kept.end());
    std::vector<PendingMove> held;
    for (std::size_t i = k; i < tail.size(); ++i) held.push_back({tail[i].san, tail[i].clock_ms, tail[i].notes.emt_ms});
    auto& pending = pendingOf(tree, line);
    pending.insert(pending.begin(), held.begin(), held.end());
    // The variations: those branching where nothing changed stay; those of the moves taken away, or of the moves now
    // waiting, go; the others follow their move, their own moves replayed from where it now stands.
    std::vector<bool> gone(tree.variations.size(), false);
    const std::function<void(int)> follow = [&](int parent) {
        for (std::size_t v = 0; v < tree.variations.size(); ++v) {
            auto& var = tree.variations[v];
            if (var.parent != parent || gone[v]) continue;
            var.from += shift;
            const auto parent_line = lineOf(tree, parent);
            if (var.from < 0 || var.from >= static_cast<int>(parent_line.moves.size())) {
                gone[v] = true;
                continue;
            }
            if (replayKept(var.moves, boardAt(parent_line, chess960, var.from)) == 0) {
                gone[v] = true;
                continue;
            }
            follow(static_cast<int>(v));
        }
    };
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        auto& var = tree.variations[v];
        if (var.parent != line || var.from < ply) continue;
        if (var.from == ply) continue;  // from the position the edit starts at, which has not changed
        if (var.from < ply + remove) {  // from a position taken away
            gone[v] = true;
            continue;
        }
        if (var.from - (ply + remove) >= static_cast<int>(k)) {  // from a move now waiting
            gone[v] = true;
            continue;
        }
        var.from += shift;
        if (replayKept(var.moves, boardAt(lineOf(tree, line), chess960, var.from)) == 0) {
            gone[v] = true;
            continue;
        }
        follow(static_cast<int>(v));
    }
    const int waiting = static_cast<int>(pendingOf(tree, line).size());
    if (std::find(gone.begin(), gone.end(), true) == gone.end()) return {line, waiting};
    // The edited line never goes, but those before it in the list may: its number after.
    int now = line;
    if (line >= 0)
        for (int v = 0; v < line; ++v)
            if (gone[static_cast<std::size_t>(v)]) --now;
    dropVariations(tree, gone);
    return {now, waiting};
}

Inserted insertVariation(GameTree& tree, int variation, bool chess960) {
    Inserted out;
    if (variation < 0 || variation >= static_cast<int>(tree.variations.size())) return out;
    // Set aside while the line is rewritten: the variation, and those branching from it straight off. rewriteLine()
    // leaves lines whose parent is none of the tree's.
    constexpr int ITSELF = -100, ITS_OWN = -101;
    auto& var                           = tree.variations[static_cast<std::size_t>(variation)];
    const int parent                    = var.parent;
    const int from                      = var.from;
    const std::vector<ReplayMove> moves = var.moves;
    var.parent                          = ITSELF;
    for (auto& v : tree.variations)
        if (v.parent == variation) v.parent = ITS_OWN;
    std::vector<chess::Move> insert;
    insert.reserve(moves.size());
    for (const auto& m : moves) insert.push_back(m.move);
    const auto [now, waiting] = rewriteLine(tree, parent, chess960, from, 0, insert);
    // Its moves' notes and data, the same moves from the same positions.
    auto& list     = movesOf(tree, now);
    const int base = now < 0 ? 0 : tree.variations[static_cast<std::size_t>(now)].from;
    const int at   = from - base;
    const bool put = at >= 0 && static_cast<std::size_t>(at) + moves.size() <= list.size();
    for (std::size_t i = 0; put && i < moves.size(); ++i) list[static_cast<std::size_t>(at) + i] = moves[i];
    // A comment before its first move: only a line's first move keeps one; else it joins the move before's after it.
    if (put && at > 0 && !moves.empty() && hasText(moves.front().notes.before, moves.front().notes.before_langs)) {
        auto& first = list[static_cast<std::size_t>(at)].notes;
        auto& prev  = list[static_cast<std::size_t>(at - 1)].notes;
        if (!first.before.empty()) prev.after = prev.after.empty() ? first.before : prev.after + " " + first.before;
        for (auto& l : first.before_langs) {
            const auto same = std::find_if(prev.after_langs.begin(), prev.after_langs.end(),
                                           [&](const LangText& p) { return p.lang == l.lang; });
            if (same == prev.after_langs.end())
                prev.after_langs.push_back(std::move(l));
            else
                same->text += " " + l.text;
        }
        first.before.clear();
        first.before_langs.clear();
    }
    // The variation itself goes; those of its moves branch from the line now.
    std::vector<int> index(tree.variations.size(), -1);
    std::vector<Variation> kept;
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        if (tree.variations[v].parent == ITSELF) continue;
        index[v] = static_cast<int>(kept.size());
        kept.push_back(std::move(tree.variations[v]));
    }
    const int line = now < 0 ? -1 : index[static_cast<std::size_t>(now)];
    for (auto& v : kept) {
        if (v.parent == ITS_OWN)
            v.parent = line;
        else if (v.parent >= 0)
            v.parent = index[static_cast<std::size_t>(v.parent)];
    }
    tree.variations = std::move(kept);
    out.line        = line;
    out.moves       = put ? static_cast<int>(moves.size()) : 0;
    out.waiting     = waiting;
    return out;
}

// --- The moves most likely meant ---

namespace {

// How a legal move differs from the move written, when it is one of the kinds offered.
std::optional<RepairKind> kindOf(const chess::Board& board, const SanParts& t, const chess::Move& m) {
    if (!t.ok || t.castle_short || t.castle_long || isCastling(m)) return std::nullopt;
    const auto piece     = movedType(board, m);
    const int to         = m.to().index();
    const bool cap       = captures(board, m);
    const bool same_to   = to == t.to;
    const bool same_cap  = cap == t.capture;
    const bool same_kind = piece == t.piece;
    const bool hints_ok  = (t.from_file < 0 || static_cast<int>(m.from().file()) == t.from_file) &&
                           (t.from_rank < 0 || static_cast<int>(m.from().rank()) == t.from_rank);
    const bool promotion = m.typeOf() == chess::Move::PROMOTION;
    // A promotion is offered as a queen when none was written, as the piece written otherwise.
    if (promotion && t.promotion == chess::PieceType::NONE && m.promotionType() != chess::PieceType::QUEEN)
        return std::nullopt;
    if (promotion && t.promotion != chess::PieceType::NONE && m.promotionType() != t.promotion) return std::nullopt;
    if (same_kind && same_to && same_cap) return RepairKind::Piece;  // another of its kind, or the one it is ambiguous
    if (!same_kind && same_to && same_cap && hints_ok) return RepairKind::Letter;
    if (same_kind && same_to && !same_cap && hints_ok) return RepairKind::Capture;
    if (same_kind && same_cap && hints_ok && t.to >= 0) {
        const bool file = to % 8 == t.to % 8, rank = to / 8 == t.to / 8;
        if (file != rank) return RepairKind::Square;  // one of the two characters differs
    }
    return std::nullopt;
}

}  // namespace

RepairSearch findRepairs(const chess::Board& board, const std::vector<PendingMove>& pending,
                         const std::atomic<bool>* cancel) {
    RepairSearch out;
    if (pending.empty()) return out;
    out.fault = sheetFault(board, pending.front().san);
    std::vector<SanParts> parts;
    parts.reserve(pending.size());
    for (const auto& p : pending) parts.push_back(sanParts(p.san));
    const auto side      = board.sideToMove();
    const auto cancelled = [&] { return cancel && cancel->load(std::memory_order_relaxed); };
    const auto finish    = [&](RepairCandidate& c, const chess::Board& after_moves, std::size_t next) {
        const auto tail    = playsFrom(after_moves, parts, pending, next);
        c.plays            = c.consumed - 1 + tail.n;
        const auto stopped = next + static_cast<std::size_t>(tail.n);
        c.stop             = stopped < parts.size() ? static_cast<int>(stopped) : -1;
        c.reach    = tail.reach.empty() ? numbered(board, chess::uci::moveToSan(board, c.moves.front())) : tail.reach;
        c.material = materialAfter(board, after_moves, parts, next, side);
    };
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    const auto& t = parts.front();
    // One move in place of the first: a letter, a square, the capture sign, another piece of its kind.
    for (const auto& m : legal) {
        const auto kind = kindOf(board, t, m);
        if (!kind) continue;
        RepairCandidate c;
        c.kind  = *kind;
        c.moves = {m};
        finish(c, after(board, m), 1);
        out.candidates.push_back(std::move(c));
    }
    // Swapped with the side's next move: that one first, the reply, then the first.
    if (parts.size() >= 3) {
        if (const auto m2 = matchParts(board, parts[2])) {
            const auto b1 = after(board, *m2);
            if (const auto m1 = matchParts(b1, parts[1])) {
                const auto b2 = after(b1, *m1);
                if (const auto m0 = matchParts(b2, parts[0])) {
                    RepairCandidate c;
                    c.kind     = RepairKind::Swap;
                    c.moves    = {*m2, *m1, *m0};
                    c.consumed = 3;
                    finish(c, after(b2, *m0), 3);
                    out.candidates.push_back(std::move(c));
                }
            }
        }
    }
    // The move and the next one played already (#183): each to a square that holds a piece of its kind and side.
    if (parts.size() >= 3 && t.ok && !t.castle_short && !t.castle_long && t.to >= 0 && parts[1].ok &&
        !parts[1].castle_short && !parts[1].castle_long && parts[1].to >= 0 &&
        board.at(chess::Square(t.to)) == chess::Piece(t.piece, side) &&
        board.at(chess::Square(parts[1].to)) == chess::Piece(parts[1].piece, ~side)) {
        const auto tail = playsFrom(board, parts, pending, 2);
        if (tail.n > 0) {
            RepairCandidate c;
            c.kind             = RepairKind::Twice;
            c.consumed         = 2;
            c.plays            = 1 + tail.n;
            const auto stopped = 2 + static_cast<std::size_t>(tail.n);
            c.stop             = stopped < parts.size() ? static_cast<int>(stopped) : -1;
            c.reach            = tail.reach;
            c.material         = materialAfter(board, board, parts, 2, side);
            out.candidates.push_back(std::move(c));
        }
    }
    int best_single = -1;
    for (const auto& c : out.candidates) best_single = std::max(best_single, c.plays);
    // A pair forgotten: a move of each side before the first, which then plays. Grouped by the other side's move.
    struct PairGroup {
        int plays    = -1;
        int material = INT_MIN;
        std::vector<chess::Move> firsts;
    };
    std::map<uint16_t, PairGroup> groups;
    std::map<uint16_t, chess::Move> reply_of;
    if (t.ok) {
        for (const auto& x : legal) {
            if (cancelled()) {
                out.cancelled = true;
                return out;
            }
            const auto b1 = after(board, x);
            chess::Movelist replies;
            chess::movegen::legalmoves(replies, b1);
            for (const auto& y : replies) {
                ++out.pairs_tried;
                const auto b2 = after(b1, y);
                const auto m0 = matchParts(b2, t);
                if (!m0) continue;
                const auto b3      = after(b2, *m0);
                const int plays    = playsFrom(b3, parts, pending, 1).n;
                auto& g            = groups[y.move()];
                reply_of[y.move()] = y;
                const int material = materialAfter(board, b3, parts, 1, side);
                if (plays > g.plays) {
                    g.plays    = plays;
                    g.material = material;
                    g.firsts   = {x};
                } else if (plays == g.plays) {
                    g.firsts.push_back(x);
                    g.material = std::max(g.material, material);
                }
            }
        }
    }
    int pair_best = -1, at_best = 0;
    for (const auto& [y, g] : groups) {
        if (g.plays > pair_best) {
            pair_best = g.plays;
            at_best   = 1;
        } else if (g.plays == pair_best) {
            ++at_best;
        }
    }
    // The other side's moves that let the sheet play furthest, three at most: past them, pairs are only noise.
    std::vector<std::pair<uint16_t, const PairGroup*>> kept;
    for (const auto& [y, g] : groups)
        if (g.plays >= best_single && g.plays >= 0) kept.emplace_back(y, &g);
    std::stable_sort(kept.begin(), kept.end(), [](const auto& a, const auto& b) {
        if (a.second->plays != b.second->plays) return a.second->plays > b.second->plays;
        return a.second->material > b.second->material;
    });
    if (kept.size() > 3) kept.resize(3);
    for (const auto& [y, group] : kept) {
        const auto& g = *group;
        RepairCandidate c;
        c.kind   = RepairKind::Pair;
        c.firsts = g.firsts;
        std::sort(c.firsts.begin(), c.firsts.end(), [&](const chess::Move& a, const chess::Move& b) {
            return chess::uci::moveToSan(board, a) < chess::uci::moveToSan(board, b);
        });
        const auto reply = reply_of[y];
        const auto b2    = after(after(board, c.firsts.front()), reply);
        const auto m0    = matchParts(b2, t);
        if (!m0) continue;
        c.moves         = {c.firsts.front(), reply, *m0};
        c.plays         = g.plays;
        c.stop          = 1 + g.plays < static_cast<int>(parts.size()) ? 1 + g.plays : -1;
        const auto tail = playsFrom(after(b2, *m0), parts, pending, 1);
        c.reach         = tail.reach.empty() ? numbered(b2, chess::uci::moveToSan(b2, *m0)) : tail.reach;
        c.material      = g.material;
        c.only_reply    = g.plays == pair_best && at_best == 1;
        out.candidates.push_back(std::move(c));
    }
    rankRepairs(out.candidates, board);
    // Those that let no move waiting play are noise beside one that lets some play; alone (the sheet's last move, or
    // a move that every repair stops after), they are all there is.
    if (!out.candidates.empty() && out.candidates.front().plays > 0)
        std::erase_if(out.candidates, [](const RepairCandidate& c) { return c.plays == 0; });
    return out;
}

void rankRepairs(std::vector<RepairCandidate>& candidates, const chess::Board& board) {
    // The kind's place in the tie-break: a capture sign dropped (written where nothing is taken) comes last, after a
    // pair that makes the move a capture as written; a capture sign added keeps its place, after a letter or a square.
    const auto place = [&](const RepairCandidate& c) {
        if (c.kind == RepairKind::Capture && !c.moves.empty() && !captures(board, c.moves.front()))
            return static_cast<int>(RepairKind::Pair) + 1;
        return static_cast<int>(c.kind);
    };
    std::stable_sort(candidates.begin(), candidates.end(), [&](const RepairCandidate& a, const RepairCandidate& b) {
        if (a.plays != b.plays) return a.plays > b.plays;
        // A pair played twice changes no move typed: first among those that let the sheet play as far.
        const bool a_twice = a.kind == RepairKind::Twice, b_twice = b.kind == RepairKind::Twice;
        if (a_twice != b_twice) return a_twice;
        if (a.material != b.material) return a.material > b.material;
        if (place(a) != place(b)) return place(a) < place(b);
        if (a.moves.empty() || b.moves.empty()) return a.moves.size() < b.moves.size();
        return chess::uci::moveToSan(board, a.moves.front()) < chess::uci::moveToSan(board, b.moves.front());
    });
}

void orderPairFirsts(RepairCandidate& pair, const std::vector<chess::Move>& order) {
    std::vector<chess::Move> sorted;
    for (const auto& m : order)
        if (std::find(pair.firsts.begin(), pair.firsts.end(), m) != pair.firsts.end() &&
            std::find(sorted.begin(), sorted.end(), m) == sorted.end())
            sorted.push_back(m);
    for (const auto& m : pair.firsts)
        if (std::find(sorted.begin(), sorted.end(), m) == sorted.end()) sorted.push_back(m);
    pair.firsts = std::move(sorted);
    if (!pair.firsts.empty() && !pair.moves.empty()) pair.moves[0] = pair.firsts.front();
}

int applyRepair(GameTree& tree, int line, bool chess960, const RepairCandidate& candidate,
                std::optional<chess::Move> first) {
    auto& pending = pendingOf(tree, line);
    if (pending.empty() || static_cast<std::size_t>(candidate.consumed) > pending.size()) return 0;
    if (candidate.kind == RepairKind::Twice) {  // dropped, the rest replayed
        pending.erase(pending.begin(), pending.begin() + candidate.consumed);
        return replayPending(tree, line, chess960);
    }
    if (candidate.moves.empty()) return 0;
    auto board = lineEnd(tree, line, chess960);
    std::vector<std::pair<chess::Move, const PendingMove*>> plays;
    if (candidate.kind == RepairKind::Pair) {
        const auto x = first ? *first : candidate.moves[0];
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (std::find(legal.begin(), legal.end(), x) == legal.end()) return 0;
        const auto b1 = after(board, x);
        chess::Movelist replies;
        chess::movegen::legalmoves(replies, b1);
        if (candidate.moves.size() < 2 ||
            std::find(replies.begin(), replies.end(), candidate.moves[1]) == replies.end())
            return 0;
        const auto m0 = sheetMove(after(b1, candidate.moves[1]), pending.front().san);
        if (!m0) return 0;
        plays = {{x, nullptr}, {candidate.moves[1], nullptr}, {*m0, &pending[0]}};
    } else if (candidate.kind == RepairKind::Swap && candidate.moves.size() == 3) {
        plays = {
            {candidate.moves[0], &pending[2]}, {candidate.moves[1], &pending[1]}, {candidate.moves[2], &pending[0]}};
    } else {
        plays = {{candidate.moves[0], &pending[0]}};
    }
    auto& list = movesOf(tree, line);
    std::vector<ReplayMove> added;
    for (const auto& [m, times] : plays) {
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (std::find(legal.begin(), legal.end(), m) == legal.end()) return 0;
        added.push_back(replayed(board, m, times));
        board.makeMove<true>(m);
    }
    list.insert(list.end(), added.begin(), added.end());
    auto& still = pendingOf(tree, line);
    still.erase(still.begin(), still.begin() + candidate.consumed);
    return static_cast<int>(added.size()) + replayPending(tree, line, chess960);
}

std::string numberedSan(const chess::Board& board, chess::Move move) {
    return numbered(board, chess::uci::moveToSan(board, move));
}

int materialBalance(const chess::Board& board, chess::Color side) {
    int total = 0;
    for (const auto type : {chess::PieceType::PAWN, chess::PieceType::KNIGHT, chess::PieceType::BISHOP,
                            chess::PieceType::ROOK, chess::PieceType::QUEEN}) {
        total += pieceValue(type) * (board.pieces(type, side).count() - board.pieces(type, ~side).count());
    }
    return total;
}

}  // namespace fcg::study
