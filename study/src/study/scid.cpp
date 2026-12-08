#include "scid.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <tour/chess_text.hpp>

#include "chessbase.hpp"
#include "chessbase_detail.hpp"
#include "comment_langs.hpp"
#include "pgn_reader.hpp"
#include "sevenzip.hpp"

namespace fcg::study {

namespace fs = std::filesystem;

namespace {

std::string extensionOf(const fs::path& file) {
    auto ext = file.extension().string();
    for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext;
}

// A problem in a record's data: what could be read before it is kept.
struct Broken : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Runs of spaces and line ends as one space, none at either end.
std::string tidy(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    bool space = false;
    for (const char c : text) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            space = !out.empty();
            continue;
        }
        if (space) out += ' ';
        space = false;
        out += c;
    }
    return out;
}

// ---------------------------------------------------------------------------------------------------------------
// Bytes
// ---------------------------------------------------------------------------------------------------------------

class Bytes {
   public:
    Bytes(const uint8_t* data, std::size_t size) : at_(data), end_(data + size) {}
    [[nodiscard]] bool done() const noexcept { return at_ >= end_; }
    [[nodiscard]] std::size_t left() const noexcept { return static_cast<std::size_t>(end_ - at_); }
    uint8_t byte(const char* what) {
        if (at_ >= end_) throw Broken(std::string("its data ends in ") + what);
        return *at_++;
    }
    uint32_t big(int n, const char* what) {  // big-endian, as format 4 writes its numbers
        uint32_t v = 0;
        for (int i = 0; i < n; ++i) v = v << 8 | byte(what);
        return v;
    }
    std::string_view take(std::size_t n, const char* what) {
        if (left() < n) throw Broken(std::string("its data ends in ") + what);
        const std::string_view out(reinterpret_cast<const char*>(at_), n);
        at_ += n;
        return out;
    }
    // A string ended by a zero byte; none when the data ends first.
    std::optional<std::string_view> terminated() {
        const auto* zero = std::find(at_, end_, uint8_t{0});
        if (zero == end_) return std::nullopt;
        const std::string_view out(reinterpret_cast<const char*>(at_), static_cast<std::size_t>(zero - at_));
        at_ = zero + 1;
        return out;
    }

   private:
    const uint8_t* at_;
    const uint8_t* end_;
};

uint32_t little32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) | static_cast<uint32_t>(p[1]) << 8 | static_cast<uint32_t>(p[2]) << 16 |
           static_cast<uint32_t>(p[3]) << 24;
}

uint32_t big(const uint8_t* p, int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; ++i) v = v << 8 | p[i];
    return v;
}

// ---------------------------------------------------------------------------------------------------------------
// A record
// ---------------------------------------------------------------------------------------------------------------

enum Kind : uint8_t { PLAYER, EVENT, SITE, ROUND, KINDS };

struct Record {
    uint64_t offset = 0;
    uint32_t length = 0;
    uint32_t flags  = 0;
    std::array<uint32_t, 5> names{};  // white, black, event, site, round
    uint32_t date = 0, event_date = 0;
    uint16_t white_elo = 0, black_elo = 0;
    uint8_t white_type = 0, black_type = 0;
    uint8_t result = 0;  // 0 none, 1 White won, 2 Black won, 3 drawn
    uint16_t eco   = 0;
    bool chess960  = false;
};

constexpr uint32_t FLAG_DELETE = 1u << 3;
// The letters of the flags from the fourth bit on, as Scid writes them (the first three are its own bookkeeping).
constexpr std::string_view FLAG_LETTERS = "DWBMENPTKQ!?U123456";

uint32_t dateYear(uint32_t date) { return date >> 9; }

// Format 4's record: 47 bytes (46 in format 3, without the byte of the long games' length and the custom flags).
Record record4(const uint8_t* p, bool old) {
    Record r;
    std::size_t at = 0;
    const auto get = [&](int n) {
        const uint32_t v = big(p + at, n);
        at += static_cast<std::size_t>(n);
        return v;
    };
    r.offset                 = get(4);
    const uint32_t len_low   = get(2);
    const uint32_t len_flags = old ? 0 : get(1);
    r.length                 = (len_flags & 0x80) << 9 | len_low;
    r.flags                  = (len_flags & 0x3F) << 16 | get(2);
    const uint32_t wb_high   = get(1);
    r.names[0]               = (wb_high & 0xF0) << 12 | get(2);
    r.names[1]               = (wb_high & 0x0F) << 16 | get(2);
    const uint32_t esr_high  = get(1);
    r.names[2]               = (esr_high & 0xE0) << 11 | get(2);
    r.names[3]               = (esr_high & 0x1C) << 14 | get(2);
    r.names[4]               = (esr_high & 0x03) << 16 | get(2);
    const uint32_t counts    = get(2);
    r.result                 = static_cast<uint8_t>(counts >> 12 & 0x0F);
    r.eco                    = static_cast<uint16_t>(get(2));
    const uint32_t dates     = get(4);
    r.date                   = dates & 0xFFFFF;
    // The event's date is kept within a few years of the game's: its year as an offset of -4 to +3, 0 for none.
    const uint32_t edate = dates >> 20;
    if (const uint32_t offset = dateYear(edate) & 7; offset != 0) {
        const uint32_t year = dateYear(r.date) + offset;
        r.event_date        = (year < 4 ? 0 : year - 4) << 9 | (edate & 0x1FF);
    }
    const uint32_t welo = get(2), belo = get(2);
    r.white_elo  = static_cast<uint16_t>(welo & 0xFFF);
    r.white_type = static_cast<uint8_t>(welo >> 12);
    r.black_elo  = static_cast<uint16_t>(belo & 0xFFF);
    r.black_type = static_cast<uint8_t>(belo >> 12);
    return r;
}

// Format 5's record: twelve little-endian words and 8 bytes of pawn data.
Record record5(const uint8_t* p) {
    Record r;
    const auto word    = [&](int i) { return little32(p + 4 * i); };
    const auto low     = [](uint32_t v, int bits) { return bits >= 32 ? v : v & ((1u << bits) - 1); };
    r.names[0]         = low(word(0), 28);
    r.names[1]         = low(word(1), 28);
    r.names[2]         = low(word(2), 28);
    r.names[3]         = word(3);
    r.chess960         = (word(4) >> 31) != 0;
    r.names[4]         = low(word(4), 31);
    r.white_elo        = static_cast<uint16_t>(word(5) >> 20);
    r.date             = low(word(5), 20);
    r.black_elo        = static_cast<uint16_t>(word(6) >> 20);
    r.event_date       = low(word(6), 20);
    r.flags            = low(word(7), 22);
    r.length           = word(8) >> 15;
    r.offset           = static_cast<uint64_t>(low(word(8), 15)) << 32 | word(9);
    const uint32_t w11 = word(11);
    const uint32_t top = w11 >> 16;  // home pawn count, rating types, result
    r.white_type       = static_cast<uint8_t>(top >> 5 & 7);
    r.black_type       = static_cast<uint8_t>(top >> 2 & 7);
    r.result           = static_cast<uint8_t>(top & 3);
    r.eco              = static_cast<uint16_t>(w11 & 0xFFFF);
    return r;
}

// ---------------------------------------------------------------------------------------------------------------
// Tags
// ---------------------------------------------------------------------------------------------------------------

std::string ecoOf(uint16_t eco) {  // A00 to E99; Scid's own subdivisions (A00a1) left out
    if (eco == 0) return {};
    const uint32_t code = (eco - 1u) / 131u;
    if (code >= 500) return {};
    return {static_cast<char>('A' + code / 100), static_cast<char>('0' + code / 10 % 10),
            static_cast<char>('0' + code % 10)};
}

const char* resultOf(uint8_t result) {
    switch (result) {
        case 1:
            return "1-0";
        case 2:
            return "0-1";
        case 3:
            return "1/2-1/2";
        default:
            return "*";
    }
}

constexpr std::array<const char*, 7> RATING_TYPES = {"Elo", "Rating", "Rapid", "ICCF", "USCF", "DWZ", "ECF"};

// The tags format 4 and 5 write in one byte, by their number from 241.
constexpr std::array<std::string_view, 10> COMMON_TAGS = {"WhiteCountry", "BlackCountry", "Annotator", "PlyCount",
                                                          "EventDate",    "Opening",      "Variation", "Setup",
                                                          "Source",       "SetUp"};

// ---------------------------------------------------------------------------------------------------------------
// Moves: Scid's numbers for each side's men
// ---------------------------------------------------------------------------------------------------------------

// The position with each side's men numbered as Scid numbers them: the king 0, the others as they were added, a man
// taken giving its number to the side's last; a move is that number and a code of where the man goes.
struct Numbered {
    chess::Board board;
    std::array<std::array<int8_t, 16>, 2> list{};
    std::array<int8_t, 64> number{};
    std::array<int, 2> count{};

    void add(int colour, int square, bool king) {
        if (count[colour] >= 16) throw Broken("more than 16 men of a side");
        auto& l = list[static_cast<std::size_t>(colour)];
        int& n  = count[static_cast<std::size_t>(colour)];
        if (king) {
            if (n > 0) {
                l[static_cast<std::size_t>(n)]         = l[0];
                number[static_cast<std::size_t>(l[0])] = static_cast<int8_t>(n);
            }
            l[0]                                     = static_cast<int8_t>(square);
            number[static_cast<std::size_t>(square)] = 0;
        } else {
            l[static_cast<std::size_t>(n)]           = static_cast<int8_t>(square);
            number[static_cast<std::size_t>(square)] = static_cast<int8_t>(n);
        }
        ++n;
    }

    // The standard start, numbered as Scid numbers it: the king, a rook, a knight, a bishop, the queen, the other
    // bishop, knight and rook, then the pawns from a to h.
    void standard() {
        board                                    = chess::Board();
        count                                    = {0, 0};
        static constexpr std::array<int, 8> back = {4, 0, 1, 2, 3, 5, 6, 7};
        for (int colour = 0; colour < 2; ++colour) {
            const int rank = colour == 0 ? 0 : 7, pawns = colour == 0 ? 1 : 6;
            for (std::size_t i = 0; i < back.size(); ++i) add(colour, rank * 8 + back[i], i == 0);
            for (int f = 0; f < 8; ++f) add(colour, pawns * 8 + f, false);
        }
    }

    // A set-up position, its men numbered in the order its FEN gives them: from a8 to h8, then down to h1.
    void setUp(const chess::Board& start) {
        board = start;
        count = {0, 0};
        for (int rank = 7; rank >= 0; --rank)
            for (int file = 0; file < 8; ++file) {
                const int sq  = rank * 8 + file;
                const auto pc = board.at(chess::Square(sq));
                if (pc == chess::Piece::NONE) continue;
                add(pc.color() == chess::Color::WHITE ? 0 : 1, sq, pc.type() == chess::PieceType::KING);
            }
        if (count[0] == 0 || count[1] == 0) throw Broken("a side without men");
    }

    void place(int colour, int index, int square) {
        list[static_cast<std::size_t>(colour)][static_cast<std::size_t>(index)] = static_cast<int8_t>(square);
        number[static_cast<std::size_t>(square)]                                = static_cast<int8_t>(index);
    }

    // Plays `move`, legal here, keeping the numbers as Scid keeps them.
    void play(chess::Move move) {
        const int us = board.sideToMove() == chess::Color::WHITE ? 0 : 1, them = 1 - us;
        if (move == chess::Move(chess::Move::NULL_MOVE)) {
            board.makeNullMove();
            return;
        }
        const int from = move.from().index();
        const int man  = number[static_cast<std::size_t>(from)];
        if (move.typeOf() == chess::Move::CASTLING) {
            const int rook_from  = move.to().index();  // the king takes its own rook
            const bool king_side = rook_from > from;
            const int rank       = from / 8;
            const int king_to = rank * 8 + (king_side ? 6 : 2), rook_to = rank * 8 + (king_side ? 5 : 3);
            const int rook = number[static_cast<std::size_t>(rook_from)];
            place(us, 0, king_to);
            place(us, rook, rook_to);
            board.makeMove<true>(move);
            return;
        }
        int taken = move.to().index();
        if (move.typeOf() == chess::Move::ENPASSANT) taken = (from / 8) * 8 + move.to().index() % 8;
        if (board.at(chess::Square(taken)) != chess::Piece::NONE) {
            const int gone = number[static_cast<std::size_t>(taken)];
            const int last = --count[static_cast<std::size_t>(them)];
            place(them, gone, list[static_cast<std::size_t>(them)][static_cast<std::size_t>(last)]);
        }
        place(us, man, move.to().index());
        board.makeMove<true>(move);
    }
};

// The move `value` (a man's number in its high four bits, a code in its low four) of the side to move; a queen's
// diagonal move takes a second byte from `bytes`.
chess::Move decodeMove(const Numbered& pos, uint8_t value, Bytes& bytes) {
    const int us    = pos.board.sideToMove() == chess::Color::WHITE ? 0 : 1;
    const int index = value >> 4, code = value & 15;
    if (index >= pos.count[static_cast<std::size_t>(us)]) throw Broken("a move of a man its side does not have");
    const int from  = pos.list[static_cast<std::size_t>(us)][static_cast<std::size_t>(index)];
    const auto type = pos.board.at(chess::Square(from)).type();
    const int file  = from % 8;
    int to          = -1;
    int promotion   = -1;
    int castle      = 0;
    bool null       = false;
    if (type == chess::PieceType::PAWN) {
        static constexpr std::array<int, 16> step  = {7, 8, 9, 7, 8, 9, 7, 8, 9, 7, 8, 9, 7, 8, 9, 16};
        static constexpr std::array<int, 16> promo = {-1, -1, -1, 4, 4, 4, 3, 3, 3, 2, 2, 2, 1, 1, 1, -1};
        to        = us == 0 ? from + step[static_cast<std::size_t>(code)] : from - step[static_cast<std::size_t>(code)];
        promotion = promo[static_cast<std::size_t>(code)];  // chess::PieceType: knight 1 to queen 4
    } else if (type == chess::PieceType::KNIGHT) {
        static constexpr std::array<int, 9> step = {0, -17, -15, -10, -6, 6, 10, 15, 17};
        if (code == 0 || code > 8) throw Broken("a knight's move that is none");
        to = from + step[static_cast<std::size_t>(code)];
    } else if (type == chess::PieceType::BISHOP) {
        const int files = (code & 7) - file;
        to              = code >= 8 ? from - 7 * files : from + 9 * files;
    } else if (type == chess::PieceType::ROOK || type == chess::PieceType::QUEEN) {
        if (type == chess::PieceType::QUEEN && code == file)
            to = bytes.byte("a queen's move") - 64;  // a diagonal move: its square in a second byte
        else
            to = code >= 8 ? (code - 8) * 8 + file : (from / 8) * 8 + code;
    } else if (type == chess::PieceType::KING) {
        static constexpr std::array<int, 9> step = {0, -9, -8, -7, -1, 1, 7, 8, 9};
        if (code == 0)
            null = true;
        else if (code <= 8)
            to = from + step[static_cast<std::size_t>(code)];
        else if (code == 9)
            castle = 2;
        else if (code == 10)
            castle = 1;
        else
            throw Broken("a king's move that is none");
    } else {
        throw Broken("a move from an empty square");
    }
    if (null) {
        if (pos.board.inCheck()) throw Broken("a null move in check");
        return chess::Move(chess::Move::NULL_MOVE);
    }
    if (!castle && (to < 0 || to > 63)) throw Broken("a move off the board");
    if (const auto move = chessbase::legalMove(pos.board, from, castle ? from : to, promotion, castle)) return *move;
    throw Broken("a move that is not legal");
}

// ---------------------------------------------------------------------------------------------------------------
// A game's data: its tags, its start, its moves, its comments
// ---------------------------------------------------------------------------------------------------------------

constexpr uint8_t CODE_NAG = 11, CODE_COMMENT = 12, CODE_START = 13, CODE_END = 14, CODE_END_GAME = 15;

// Where a comment goes: before the game's first move, after a move, or before a variation's first move.
struct Slot {
    enum Kind : uint8_t { Game, After, Before } kind = Game;
    int line                                         = -1;
    int index                                        = 0;
};

class GameReader {
   public:
    GameReader(GameTree& tree, std::string& problem) : tree_(tree), problem_(problem) {}

    // The moves from the start `start` (numbered), then the comments.
    void read(Bytes& bytes, const Numbered& start) {
        stack_.clear();
        slots_.assign(1, Slot{});
        marks_.clear();
        stack_.push_back(Frame{-1, 0, start, start, 0});
        try {
            moves(bytes);
            comments(bytes);
        } catch (const Broken& e) {
            problem_ = e.what();
        }
    }

   private:
    struct Frame {
        int line = -1;
        int base = 0;  // the ply of the line's first move, counted from the game's start
        Numbered now, before;
        std::size_t slot = 0;  // where a comment marked now goes
    };

    std::vector<ReplayMove>& line(int which) {
        return which < 0 ? tree_.main.moves : tree_.variations[static_cast<std::size_t>(which)].moves;
    }

    void moves(Bytes& bytes) {
        std::size_t total = 0;
        for (;;) {
            const uint8_t value = bytes.byte("its moves");
            auto& f             = stack_.back();
            switch (value) {
                case CODE_NAG: {
                    const uint8_t nag = bytes.byte("a symbol");
                    auto& list        = line(f.line);
                    if (!list.empty() && nag != 0) list.back().notes.nags.push_back(nag);
                    continue;
                }
                case CODE_COMMENT:
                    marks_.push_back(f.slot);
                    continue;
                case CODE_START: {
                    const auto& list = line(f.line);
                    if (list.empty()) throw Broken("a variation of no move");
                    // An alternative to the line's last move, as the PGN reader makes it (one to a variation's
                    // first move is a variation of that variation).
                    const int ply = f.base + static_cast<int>(list.size()) - 1;
                    Variation v;
                    v.parent = f.line;
                    v.from   = ply;
                    tree_.variations.push_back(std::move(v));
                    const int made = static_cast<int>(tree_.variations.size()) - 1;
                    slots_.push_back(Slot{Slot::Before, made, 0});
                    Frame next{made, ply, f.before, f.before, slots_.size() - 1};
                    stack_.push_back(std::move(next));
                    continue;
                }
                case CODE_END:
                    if (stack_.size() == 1) throw Broken("the end of a variation in the game's moves");
                    stack_.pop_back();
                    continue;
                case CODE_END_GAME:
                    if (stack_.size() != 1) throw Broken("the end of the game inside a variation");
                    return;
                default:
                    break;
            }
            if (++total > 100000) throw Broken("more moves than a game holds");
            const chess::Move move = decodeMove(f.now, value, bytes);
            ReplayMove m;
            m.move   = move;
            m.mover  = f.now.board.sideToMove();
            m.san    = move == chess::Move(chess::Move::NULL_MOVE) ? "--" : chess::uci::moveToSan(f.now.board, move);
            f.before = f.now;
            f.now.play(move);
            auto& list = line(f.line);
            list.push_back(std::move(m));
            slots_.push_back(Slot{Slot::After, f.line, static_cast<int>(list.size()) - 1});
            f.slot = slots_.size() - 1;
        }
    }

    void put(const Slot& slot, std::string_view raw) {
        const auto text = utf8Text(raw);
        switch (slot.kind) {
            case Slot::Game: {
                auto said = tidy(text);
                if (said.empty()) return;
                addReadComment(tree_.main.pre_comment, tree_.main.pre_langs, std::move(said));  // its language (#190)
                return;
            }
            case Slot::Before: {
                auto& list = line(slot.line);
                if (list.empty()) return;
                auto& notes = list.front().notes;
                notes.before.clear();
                notes.before_langs.clear();
                addReadComment(notes.before, notes.before_langs, tidy(scidMarksAsCommands(text)));
                return;
            }
            case Slot::After: {
                auto& list = line(slot.line);
                applyMoveComment(scidMarksAsCommands(text), list[static_cast<std::size_t>(slot.index)]);
                return;
            }
        }
    }

    // The comments in the order of their marks; those after the last mark go to the places after it in turn.
    void comments(Bytes& bytes) {
        for (const auto slot : marks_) {
            const auto text = bytes.terminated();
            if (!text) throw Broken("its comments end before their last");
            put(slots_[slot], *text);
        }
        std::size_t next = marks_.empty() ? 0 : marks_.back() + 1;
        while (const auto text = bytes.terminated()) {
            if (next >= slots_.size()) throw Broken("more comments than places for them");
            put(slots_[next++], *text);
        }
    }

    GameTree& tree_;
    std::string& problem_;
    std::vector<Frame> stack_;
    std::vector<Slot> slots_;
    std::vector<std::size_t> marks_;
};

// ---------------------------------------------------------------------------------------------------------------
// Scid's marks as [%csl] and [%cal]
// ---------------------------------------------------------------------------------------------------------------

std::optional<int> squareOf(std::string_view s) {
    if (s.size() != 2 || s[0] < 'a' || s[0] > 'h' || s[1] < '1' || s[1] > '8') return std::nullopt;
    return (s[1] - '1') * 8 + (s[0] - 'a');
}

// The nearest of the four colours of [%csl] and [%cal] to a colour Scid names: a word, or #rgb / #rrggbb.
char colourOf(std::string_view name) {
    std::string n(name);
    for (auto& c : n) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (n.empty()) return 'R';
    if (n[0] == '#') {
        const auto hex = [&](std::size_t at, std::size_t len) {
            int v = 0;
            for (std::size_t i = 0; i < len && at + i < n.size(); ++i) {
                const char c = n[at + i];
                v            = v * 16 + (c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 0);
            }
            return len == 1 ? v * 17 : v;
        };
        const std::size_t len = n.size() >= 7 ? 2 : 1;
        const int r = hex(1, len), g = hex(1 + len, len), b = hex(1 + 2 * len, len);
        if (r > 2 * b && g > 2 * b && std::min(r, g) * 3 > std::max(r, g) * 2) return 'Y';
        if (b >= r && b >= g) return 'B';
        return g > r ? 'G' : 'R';
    }
    if (n.find("yellow") != std::string::npos || n.find("orange") != std::string::npos ||
        n.find("gold") != std::string::npos)
        return 'Y';
    if (n.find("green") != std::string::npos) return 'G';
    if (n.find("blue") != std::string::npos || n.find("cyan") != std::string::npos ||
        n.find("navy") != std::string::npos)
        return 'B';
    return 'R';
}

// The words of a mark's arguments, split at commas and spaces.
std::vector<std::string_view> wordsOf(std::string_view args) {
    std::vector<std::string_view> out;
    std::size_t at = 0;
    while (at < args.size()) {
        while (at < args.size() && (args[at] == ',' || args[at] == ' ' || args[at] == '\t')) ++at;
        std::size_t end = at;
        while (end < args.size() && args[end] != ',' && args[end] != ' ' && args[end] != '\t') ++end;
        if (end > at) out.push_back(args.substr(at, end - at));
        at = end;
    }
    return out;
}

// One of Scid's commands ("draw", "mark", "arrow") as a square or an arrow: the colour letter and its squares.
std::optional<std::string> markOf(std::string_view name, std::string_view args) {
    auto words = wordsOf(args);
    if (words.empty()) return std::nullopt;
    // [%draw type,square,...]: a kind (full, square, circle, disk, tux, arrow) or a letter written on the square.
    if (name == "draw" && !squareOf(words[0])) words.erase(words.begin());
    if (words.empty()) return std::nullopt;
    const auto from = squareOf(words[0]);
    if (!from) return std::nullopt;
    std::optional<int> to;
    std::size_t next = 1;
    if (words.size() > 1 && (to = squareOf(words[1]))) next = 2;
    const char colour = colourOf(words.size() > next ? words[next] : std::string_view{});
    std::string out(1, colour);
    out += words[0];
    if (to) out += words[1];
    return out;
}

}  // namespace

std::string scidMarksAsCommands(std::string_view comment) {
    std::string out, squares, arrows;
    std::size_t at = 0;
    while (at < comment.size()) {
        const auto open = comment.find("[%", at);
        if (open == std::string_view::npos) break;
        const auto close = comment.find(']', open);
        if (close == std::string_view::npos) break;
        const auto body = comment.substr(open + 2, close - open - 2);
        std::size_t cut = 0;
        while (cut < body.size() && std::isalpha(static_cast<unsigned char>(body[cut]))) ++cut;
        std::string name(body.substr(0, cut));
        for (auto& c : name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        out.append(comment, at, open - at);
        std::optional<std::string> mark;
        if (name == "draw" || name == "mark" || name == "arrow") mark = markOf(name, body.substr(cut));
        if (mark) {
            auto& to = mark->size() > 3 ? arrows : squares;
            if (!to.empty()) to += ',';
            to += *mark;
        } else {
            out.append(comment, open, close + 1 - open);
        }
        at = close + 1;
    }
    out.append(comment.substr(std::min(at, comment.size())));
    if (!squares.empty()) out += " [%csl " + squares + "]";
    if (!arrows.empty()) out += " [%cal " + arrows + "]";
    return out;
}

// ---------------------------------------------------------------------------------------------------------------
// The database
// ---------------------------------------------------------------------------------------------------------------

namespace {

constexpr std::size_t MAX_PROBLEMS = 100;
constexpr std::size_t HEADER4      = 182;
constexpr std::size_t RECORD4      = 47;
constexpr std::size_t RECORD3      = 46;
constexpr std::size_t RECORD5      = 56;
constexpr uint32_t MAX_GAME_BYTES  = 1u << 17;

// Format 4's names: for each kind, its count, then the names sorted, each after its number and an old frequency, all
// but the first written after the bytes they share with the one before.
std::array<std::vector<std::string>, KINDS> names4(std::span<const uint8_t> file, const std::string& label) {
    std::array<std::vector<std::string>, KINDS> out;
    Bytes b(file.data(), file.size());
    try {
        if (b.take(8, "its header") != std::string_view("Scid.sn\0", 8)) throw Broken("");
        b.big(4, "its header");
        std::array<uint32_t, KINDS> count{}, freq{};
        for (auto& c : count) c = b.big(3, "its header");
        for (auto& f : freq) f = b.big(3, "its header");
        for (int kind = 0; kind < KINDS; ++kind) {
            auto& names = out[static_cast<std::size_t>(kind)];
            names.resize(count[static_cast<std::size_t>(kind)]);
            std::string last;
            for (uint32_t i = 0; i < count[static_cast<std::size_t>(kind)]; ++i) {
                const uint32_t id = b.big(count[static_cast<std::size_t>(kind)] >= 65536 ? 3 : 2, "a name");
                const uint32_t f  = freq[static_cast<std::size_t>(kind)];
                b.big(f >= 65536 ? 3 : f >= 256 ? 2 : 1, "a name");
                const uint8_t length = b.byte("a name");
                const uint8_t prefix = i > 0 ? b.byte("a name") : 0;
                if (prefix > length || prefix > last.size()) throw Broken("a name");
                last.resize(prefix);
                last += b.take(length - prefix, "a name");
                if (id >= names.size()) throw Broken("a name");
                names[id] = utf8Text(last);
            }
        }
    } catch (const Broken&) {
        throw std::runtime_error(label + ": its names (.sn4) cannot be read");
    }
    return out;
}

// Format 5's names: one after the other, each a varint (its length times 8 plus its kind) then its bytes; the kind 4
// is the database's own information.
std::array<std::vector<std::string>, KINDS> names5(std::span<const uint8_t> file, const std::string& label) {
    std::array<std::vector<std::string>, KINDS> out;
    Bytes b(file.data(), file.size());
    try {
        while (!b.done()) {
            uint64_t v = 0;
            for (int shift = 0;; shift += 7) {
                if (shift >= 63) throw Broken("");
                const uint8_t c = b.byte("a name");
                v |= static_cast<uint64_t>(c & 127) << shift;
                if (c < 128) break;
            }
            const auto kind = static_cast<unsigned>(v & 7);
            const auto len  = v >> 3;
            if (kind > 4 || len > b.left()) throw Broken("");
            const auto text = b.take(static_cast<std::size_t>(len), "a name");
            if (kind < KINDS) out[kind].push_back(utf8Text(text));
        }
    } catch (const Broken&) {
        throw std::runtime_error(label + ": its names (.sn5) cannot be read");
    }
    return out;
}

// A database's files named so, whatever their case.
bool scidName(const fs::path& file) {
    const auto ext = extensionOf(file);
    for (const char* known : {".si4", ".sn4", ".sg4", ".si5", ".sn5", ".sg5"})
        if (ext == known) return true;
    return false;
}

std::string lower(std::string text) {
    for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

// The name of an archive's file that is a database's index (.si4, then .si5: the first of either), none when it holds
// none; a Mac's copies of its files' resource forks (__MACOSX/, ._Base.si4) left out.
std::optional<std::string> indexAmong(const std::vector<std::string>& names) {
    for (const char* ext : {".si4", ".si5"}) {
        for (const auto& name : names) {
            const auto low   = lower(name);
            const auto slash = low.find_last_of("/\\");
            const auto base  = slash == std::string::npos ? low : low.substr(slash + 1);
            if (low.starts_with("__macosx/") || base.starts_with("._") || base.size() <= 4) continue;
            if (low.ends_with(ext)) return name;
        }
    }
    return std::nullopt;
}

}  // namespace

struct ScidDatabase::Impl {
    ScidFormat format = ScidFormat::Scid4;
    std::string label;
    std::unique_ptr<chessbase::Source> index, games;
    std::size_t first = 0, size = RECORD4;  // where the records start in the index, and their size
    uint32_t records = 0;
    std::array<std::vector<std::string>, KINDS> names;
    ScidReport report;

    void problem(std::string text) {
        if (report.problems.size() < MAX_PROBLEMS) report.problems.push_back(std::move(text));
    }
    [[nodiscard]] Record record(uint32_t n) const {
        const uint8_t* p = index->read(first + static_cast<uint64_t>(n - 1) * size, size).data();
        return format == ScidFormat::Scid5 ? record5(p) : record4(p, size == RECORD3);
    }
    [[nodiscard]] std::string name(int kind, uint32_t id) const {
        const auto& list = names[static_cast<std::size_t>(kind)];
        return id < list.size() && !list[id].empty() ? list[id] : std::string("?");
    }
};

bool isScidArchive(const fs::path& file) {
    const auto ext = extensionOf(file);
    if (ext != ".zip" && ext != ".7z") return false;
    try {
        if (ext == ".7z") return indexAmong(sevenZipNames(file)).has_value();
        (void)chessbase::zipMembers(file, {".si4", ".si5"}, true, 0, "Scid");
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool isScid(const fs::path& file) { return scidName(file) || isScidArchive(file); }

ScidDatabase::ScidDatabase(const fs::path& file, uint64_t unpack_most) : impl_(std::make_unique<Impl>()) {
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) throw std::runtime_error(file.string() + ": no such file");
    const auto ext = extensionOf(file);
    auto& d        = *impl_;
    std::unique_ptr<chessbase::Source> names;
    if (ext == ".zip") {
        // Its files unpacked as they are read: whole up to 1 GiB (the games too, which a sorted database reads out
        // of order), a larger one as the reads go.
        auto zip        = chessbase::zipMembers(file, {".si4", ".si5"}, true, 16u << 20, "Scid");
        d.format        = zip->has(".si4") ? ScidFormat::Scid4 : ScidFormat::Scid5;
        d.label         = zip->label();
        const char v    = d.format == ScidFormat::Scid5 ? '5' : '4';
        const auto need = [&](const char* kind) {
            const auto extension = std::string(".s") + kind + v;
            auto source          = zip->open(extension, true);
            if (!source) throw std::runtime_error(d.label + ": its file " + extension + " is missing from the archive");
            return source;
        };
        try {
            d.index = need("i");
            names   = need("n");
            d.games = need("g");
        } catch (const chessbase::Damage& e) {
            throw std::runtime_error(e.what());
        }
    } else if (ext == ".7z") {
        const auto index = indexAmong(sevenZipNames(file));
        if (!index) throw std::runtime_error(file.string() + ": the archive holds no Scid database (no .si4 or .si5)");
        const auto base = lower(index->substr(0, index->size() - 4));
        const char v    = index->back();
        d.format        = v == '5' ? ScidFormat::Scid5 : ScidFormat::Scid4;
        d.label         = file.string() + ": " + index->substr(0, index->size() - 4);
        auto files      = sevenZipFiles(
            file,
            [&](const std::string& name) {
                const auto low = lower(name);
                for (const char kind : {'i', 'n', 'g'})
                    if (low == base + ".s" + kind + v) return true;
                return false;
            },
            unpack_most);
        for (auto& [name, bytes] : files) {
            const char kind = static_cast<char>(std::tolower(static_cast<unsigned char>(name[name.size() - 2])));
            auto source     = chessbase::memorySource(file.string() + ": " + name, std::move(bytes));
            (kind == 'i' ? d.index : kind == 'n' ? names : d.games) = std::move(source);
        }
        for (const auto& [kind, source] : {std::pair{'i', &d.index}, {'n', &names}, {'g', &d.games}})
            if (!*source)
                throw std::runtime_error(d.label + ": its file .s" + std::string(1, kind) + v +
                                         " is missing from the archive");
    } else {
        if (!scidName(file)) throw std::runtime_error(file.string() + ": not a Scid database");
        d.format      = ext.back() == '5' ? ScidFormat::Scid5 : ScidFormat::Scid4;
        const char v  = d.format == ScidFormat::Scid5 ? '5' : '4';
        fs::path stem = file;
        stem.replace_extension();
        d.label         = stem.filename().string();
        const auto need = [&](const char* kind) {
            const auto path = chessbase::sibling(stem, std::string(".s") + kind + v);  // in any case
            if (!fs::is_regular_file(path, ec))
                throw std::runtime_error(d.label + ": its file " + path.filename().string() + " is missing");
            return chessbase::mappedSource(path);
        };
        d.index = need("i");
        names   = need("n");
        d.games = need("g");
    }
    const auto index_size = d.index->size();
    const auto all_names  = names->read(0, static_cast<std::size_t>(names->size()));
    if (d.format == ScidFormat::Scid5) {
        if (index_size % RECORD5 != 0) throw std::runtime_error(d.label + ": its index (.si5) is not whole");
        d.first   = 0;
        d.size    = RECORD5;
        d.records = static_cast<uint32_t>(std::min<uint64_t>(index_size / RECORD5, UINT32_MAX - 1));
        d.names   = names5(all_names, d.label);
    } else {
        if (index_size < HEADER4)
            throw std::runtime_error(d.label + ": not a Scid database (its index, .si4, is of another kind)");
        const uint8_t* header = d.index->read(0, HEADER4).data();
        if (std::memcmp(header, "Scid.si\0", 8) != 0)
            throw std::runtime_error(d.label + ": not a Scid database (its index, .si4, is of another kind)");
        const uint32_t version = big(header + 8, 2);
        if (version < 300 || version > 400)
            throw std::runtime_error(d.label + ": a Scid database of a version this reader does not know (" +
                                     std::to_string(version) + ")");
        const uint32_t said = big(header + 14, 3);
        d.size              = version < 400 ? RECORD3 : RECORD4;
        // Format 3's header has no descriptions of the custom flags.
        d.first              = version < 400 ? HEADER4 - 54 : HEADER4;
        const uint64_t whole = (index_size - d.first) / d.size;
        d.records            = static_cast<uint32_t>(std::min<uint64_t>(said, whole));
        d.names              = names4(all_names, d.label);
    }
}

ScidDatabase::~ScidDatabase()                                  = default;
ScidDatabase::ScidDatabase(ScidDatabase&&) noexcept            = default;
ScidDatabase& ScidDatabase::operator=(ScidDatabase&&) noexcept = default;

ScidFormat ScidDatabase::format() const noexcept { return impl_->format; }
uint32_t ScidDatabase::records() const noexcept { return impl_->records; }
const ScidReport& ScidDatabase::report() const noexcept { return impl_->report; }
uint64_t ScidDatabase::indexBytes() const noexcept { return impl_->index->size(); }
uint64_t ScidDatabase::indexEnd(uint32_t record) const noexcept {
    return impl_->first + static_cast<uint64_t>(std::min(record, impl_->records)) * impl_->size;
}

std::optional<ScidGame> ScidDatabase::read(uint32_t number) {
    auto& d = *impl_;
    if (number == 0 || number > d.records)
        throw std::out_of_range("record " + std::to_string(number) + " of a database of " + std::to_string(d.records));
    ++d.report.records;
    const auto unreadable = [&](const std::string& why) {
        ++d.report.unreadable;
        d.problem("game " + std::to_string(number) + ": " + why);
        return std::nullopt;
    };
    Record r;
    try {
        r = d.record(number);
    } catch (const chessbase::Damage& e) {  // an archive's index cut short
        return unreadable(e.what());
    }
    if (r.flags & FLAG_DELETE) {
        ++d.report.deleted;
        return std::nullopt;
    }
    if (r.length == 0 || r.length >= MAX_GAME_BYTES || r.offset > d.games->size() ||
        r.length > d.games->size() - r.offset)
        return unreadable("its data lies outside the games' file");
    std::span<const uint8_t> data;
    try {
        data = d.games->read(r.offset, r.length);
    } catch (const chessbase::Damage& e) {  // an archive's games that do not unpack
        return unreadable(e.what());
    }

    ScidGame game;
    game.record   = number;
    game.chess960 = r.chess960;
    auto& main    = game.tree.main;
    auto& tags    = main.headers;
    tags.emplace_back("Event", d.name(EVENT, r.names[2]));
    tags.emplace_back("Site", d.name(SITE, r.names[3]));
    tags.emplace_back("Date", chessbase::dateText(r.date));
    tags.emplace_back("Round", d.name(ROUND, r.names[4]));
    tags.emplace_back("White", d.name(PLAYER, r.names[0]));
    tags.emplace_back("Black", d.name(PLAYER, r.names[1]));
    tags.emplace_back("Result", resultOf(r.result));
    if (r.white_elo)
        tags.emplace_back(std::string("White") + RATING_TYPES[std::min<std::size_t>(r.white_type, 6)],
                          std::to_string(r.white_elo));
    if (r.black_elo)
        tags.emplace_back(std::string("Black") + RATING_TYPES[std::min<std::size_t>(r.black_type, 6)],
                          std::to_string(r.black_elo));
    if (const auto eco = ecoOf(r.eco); !eco.empty()) tags.emplace_back("ECO", eco);
    std::vector<std::pair<std::string, std::string>> extra;
    Bytes bytes(data.data(), data.size());
    std::string fen;
    try {
        // The tags its record does not hold: a length and a name (or a number from 241 for a common one), then a
        // length and a value; a zero length ends them.
        for (;;) {
            const uint8_t len = bytes.byte("its tags");
            if (len == 0) break;
            std::string name;
            if (len > 240) {
                if (len - 241u < COMMON_TAGS.size()) name = COMMON_TAGS[len - 241u];
            } else {
                name = std::string(bytes.take(len, "its tags"));
            }
            // 255: Scid 2's event date in three bytes, which the record holds too.
            const std::size_t value_len = len == 255 ? 3 : bytes.byte("its tags");
            const auto value            = bytes.take(value_len, "its tags");
            if (!name.empty() && len != 255) extra.emplace_back(utf8Text(name), utf8Text(value));
        }
    } catch (const Broken& e) {
        return unreadable(e.what());
    }
    const auto has = [&](std::string_view name) {
        return std::any_of(extra.begin(), extra.end(), [&](const auto& t) { return t.first == name; });
    };
    if (r.event_date && !has("EventDate")) tags.emplace_back("EventDate", chessbase::dateText(r.event_date));
    if (r.chess960 && !has("Variant")) tags.emplace_back("Variant", "Chess960");
    std::string letters;
    for (std::size_t bit = 4; bit < 3 + FLAG_LETTERS.size(); ++bit)
        if (r.flags & (1u << bit)) letters += FLAG_LETTERS[bit - 3];
    if (!letters.empty()) tags.emplace_back("ScidFlags", letters);
    static constexpr std::string_view ROSTER[] = {"Event", "Site",   "Date", "Round", "White",
                                                  "Black", "Result", "FEN",  "SetUp", "Setup"};
    for (auto& t : extra) {
        if (std::find(std::begin(ROSTER), std::end(ROSTER), t.first) != std::end(ROSTER)) continue;
        if (t.first == "Variant" && (t.second == "Chess960" || t.second == "chess960" || t.second == "fischerandom"))
            game.chess960 = true;
        tags.push_back(std::move(t));
    }

    Numbered start;
    try {
        // The start: a byte of flags (1: a set-up position, whose FEN follows, ended by a zero byte).
        const uint8_t flags = bytes.byte("its start");
        if (flags & 1) {
            const auto text = bytes.terminated();
            if (!text) throw Broken("its start position");
            fen = std::string(*text);
        }
    } catch (const Broken& e) {
        return unreadable(e.what());
    }
    if (!fen.empty()) {
        chess::Board board;
        board.set960(game.chess960);
        if (!tour::readableFen(fen)) return unreadable("its start position is not one");
        board.setFen(fen);
        if (!tour::legalPosition(board)) return unreadable("its start position is not legal");
        try {
            start.setUp(board);
        } catch (const Broken& e) {
            return unreadable(e.what());
        }
        main.start_fen = board.getFen();
        tags.emplace_back("SetUp", "1");
        tags.emplace_back("FEN", main.start_fen);
    } else {
        start.standard();
        start.board.set960(game.chess960);
        main.start_fen = std::string(chess::constants::STARTPOS);
    }
    main.result = resultOf(r.result);
    GameReader(game.tree, game.problem).read(bytes, start);
    game.damaged = !game.problem.empty();
    ++d.report.games;
    if (game.damaged) {
        ++d.report.damaged;
        d.problem("game " + std::to_string(number) + ": " + game.problem);
    }
    return game;
}

ImportReport importScid(const fs::path& file, const ImportOptions& options, ImportProgress& progress,
                        const std::atomic<bool>& cancel, const std::function<void(std::vector<ImportedGame>&&)>& sink,
                        ScidReport* left_out) {
    ImportReport report;
    std::optional<ScidDatabase> db;
    try {
        db.emplace(file);
    } catch (const std::exception& e) {
        report.error = e.what();
        return report;
    }
    progress.total_bytes    = db->indexBytes();
    const std::size_t batch = std::max<std::size_t>(1, options.piece_bytes / 1024);
    std::vector<ImportedGame> games;
    const auto give = [&] {
        if (games.empty()) return;
        report.games += games.size();
        for (const auto& g : games) report.damaged += g.damaged;
        progress.games.store(report.games, std::memory_order_relaxed);
        sink(std::move(games));
        games.clear();
    };
    for (uint32_t record = 1; record <= db->records(); ++record) {
        if (games.empty() && cancel.load(std::memory_order_relaxed)) break;  // between batches
        if (auto game = db->read(record)) games.push_back(importedGame(game->tree, game->chess960, game->damaged));
        progress.bytes.store(db->indexEnd(record), std::memory_order_relaxed);
        if (games.size() >= batch) give();
    }
    if (!cancel.load(std::memory_order_relaxed)) give();
    report.cancelled = cancel.load();
    if (left_out) *left_out = db->report();
    return report;
}

}  // namespace fcg::study
