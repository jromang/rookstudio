#include "themes.hpp"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdlib>
#include <initializer_list>

#include <chess.hpp>

#include "background.hpp"
#include "parallel.hpp"

namespace fcg::study {

namespace {

using namespace theme_rule;

constexpr std::array<std::string_view, THEME_COUNT> KEYS{
    "king-attack", "opposite-castling", "winning-sacrifice", "gambit",       "isolated-d-pawn",  "carlsbad",
    "maroczy",     "hedgehog",          "minority-attack",   "bishop-pair",  "opposite-bishops", "fianchetto",
    "open-centre", "closed-centre",     "queenless",         "rook-endgame", "minor-endgame",    "pawn-endgame"};

constexpr uint64_t FILE_A = 0x0101010101010101ULL;
constexpr uint64_t LIGHT  = 0x55AA55AA55AA55AAULL;  // a1 is dark
constexpr uint64_t fileMask(int file) noexcept { return FILE_A << file; }
constexpr uint64_t bit(int square) noexcept { return uint64_t{1} << square; }
enum Files : int { FA = 0, FB, FC, FD, FE, FF, FG, FH };

// The square of `side`'s `file`, `steps` ranks up from its first rank.
constexpr int squareFor(int side, int file, int steps) noexcept {
    return file + 8 * (side == WHITE_SIDE ? steps : 7 - steps);
}

// The pawn formations the commentary names (commentary/formation.cpp), for the side that owns them.
struct Pawns {
    const ScanBoard& b;
    [[nodiscard]] uint64_t of(int side) const noexcept { return b.pieces(side, PAWN); }
    [[nodiscard]] bool at(int side, int file, int steps) const noexcept {
        return (of(side) & bit(squareFor(side, file, steps))) != 0;
    }
    [[nodiscard]] bool on(int side, int file) const noexcept { return (of(side) & fileMask(file)) != 0; }
    // A pawn of `side` on `file` at least `steps` ranks up.
    [[nodiscard]] bool up(int side, int file, int steps) const noexcept {
        for (uint64_t p = of(side) & fileMask(file); p; p &= p - 1) {
            const int rank = std::countr_zero(p) / 8;
            if ((side == WHITE_SIDE ? rank : 7 - rank) >= steps) return true;
        }
        return false;
    }
    // d4 against d5, the owner's e-pawn at home or a step up and no c-pawn, the other's c-pawn at home or a step up
    // and no e-pawn: the exchange variation's structure.
    [[nodiscard]] bool carlsbad(int s) const noexcept {
        const int o = 1 - s;
        return at(s, FD, 3) && at(o, FD, 3) && (at(s, FE, 1) || at(s, FE, 2)) && !on(s, FC) &&
               (at(o, FC, 1) || at(o, FC, 2)) && !on(o, FE);
    }
    // Pawns on a3, b3, d3 and e3 (the owner's third rank), no c-pawn, against c4 and e4 and no d-pawn.
    [[nodiscard]] bool hedgehog(int s) const noexcept {
        const int o = 1 - s;
        return at(s, FA, 2) && at(s, FB, 2) && at(s, FD, 2) && at(s, FE, 2) && !on(s, FC) && at(o, FC, 3) &&
               at(o, FE, 3) && !on(o, FD);
    }
    // c4 and e4 without a d-pawn, against a d-pawn kept back, no c-pawn and no e-pawn gone past the fourth rank: the
    // bind (a hedgehog against it is a hedgehog).
    [[nodiscard]] bool maroczy(int s) const noexcept {
        const int o = 1 - s;
        return at(s, FC, 3) && at(s, FE, 3) && !on(s, FD) && !on(o, FC) && (at(o, FD, 1) || at(o, FD, 2)) &&
               !up(o, FE, 3) && !hedgehog(o);
    }
    // In a Carlsbad's place, its owner's b-pawn on the fifth rank: d4 against d5, no c-pawn against a c-pawn at home or
    // a step up.
    [[nodiscard]] bool minorityAttack(int s) const noexcept {
        const int o = 1 - s;
        return at(s, FD, 3) && at(o, FD, 3) && !on(s, FC) && (at(o, FC, 1) || at(o, FC, 2)) && at(s, FB, 4);
    }
    // A pawn on d4 without a c- or an e-pawn of its side, against no d-pawn and a c- or e-pawn: the isolani.
    [[nodiscard]] bool isolani(int s) const noexcept {
        const int o = 1 - s;
        return at(s, FD, 3) && !on(s, FC) && !on(s, FE) && !on(o, FD) && (on(o, FC) || on(o, FE));
    }
};

// Each side's men counted.
struct Count {
    std::array<std::array<int, 6>, 2> n{};
    explicit Count(const ScanBoard& b) noexcept {
        for (int s = 0; s < 2; ++s)
            for (int k = PAWN; k <= KING; ++k) n[s][k] = std::popcount(b.pieces(s, k));
    }
    [[nodiscard]] int pieces(int s) const noexcept {
        return 3 * n[s][KNIGHT] + 3 * n[s][BISHOP] + 5 * n[s][ROOK] + 9 * n[s][QUEEN];
    }
    [[nodiscard]] int material(int s) const noexcept { return n[s][PAWN] + pieces(s); }
    [[nodiscard]] bool only(int s, std::initializer_list<int> kinds) const noexcept {
        for (int k = KNIGHT; k <= QUEEN; ++k)
            if (n[s][k] && std::find(kinds.begin(), kinds.end(), k) == kinds.end()) return false;
        return true;
    }
};

// Three pieces of `s` or more, its queen among them, attack the squares around the other king.
bool attacksKing(const ScanBoard& b, int s) noexcept {
    const uint64_t queens = b.pieces(s, QUEEN), king = b.pieces(1 - s, KING);
    if (!queens || !king) return false;
    const int k         = std::countr_zero(king);
    const uint64_t zone = chess::attacks::king(chess::Square(k)).getBits() | bit(k);
    const chess::Bitboard occ(b.occupied());
    int n      = 0;
    bool queen = false;
    for (uint64_t q = queens; q; q &= q - 1)
        if (chess::attacks::queen(chess::Square(std::countr_zero(q)), occ).getBits() & zone) {
            ++n;
            queen = true;
        }
    if (!queen) return false;
    for (uint64_t r = b.pieces(s, ROOK); r; r &= r - 1)
        if (chess::attacks::rook(chess::Square(std::countr_zero(r)), occ).getBits() & zone) ++n;
    for (uint64_t x = b.pieces(s, BISHOP); x; x &= x - 1)
        if (chess::attacks::bishop(chess::Square(std::countr_zero(x)), occ).getBits() & zone) ++n;
    for (uint64_t x = b.pieces(s, KNIGHT); x; x &= x - 1)
        if (chess::attacks::knight(chess::Square(std::countr_zero(x))).getBits() & zone) ++n;
    return n >= ATTACK_PIECES;
}

// Both colours of bishops.
bool bothColours(uint64_t bishops) noexcept { return (bishops & LIGHT) && (bishops & ~LIGHT); }

// A fianchetto: the bishop on its knight's second square, the knight's pawn one step up.
bool fianchettoed(const ScanBoard& b, int s) noexcept {
    const uint64_t bishops = b.pieces(s, BISHOP), pawns = b.pieces(s, PAWN);
    const auto on = [&](int file) {
        return (bishops & bit(squareFor(s, file, 1))) && (pawns & bit(squareFor(s, file, 2)));
    };
    return on(FG) || on(FB);
}

// A run of positions in a row: its length and its first ply.
struct Run {
    uint32_t n = 0, first = 0;
    void step(bool on, uint32_t ply) noexcept {
        if (!on) {
            n = 0;
            return;
        }
        if (n++ == 0) first = ply;
    }
};

struct Look {
    GameThemes out;
    std::array<Run, 2> attack, iqp, carlsbad, maroczy, hedgehog, pair, fianchetto;
    std::array<bool, 2> carlsbad_seen{};
    Run opposite, open, closed, queenless, rook, minor, pawn;
    std::array<int, 2> castled{};  // 0 not yet, 1 short, 2 long

    void mark(int side, Theme t) noexcept { (side == WHITE_SIDE ? out.white : out.black) |= themeBit(t); }
    void mark(Theme t) noexcept {
        out.white |= themeBit(t);
        out.black |= themeBit(t);
    }
    // A side's run of at least `plies`.
    void held(std::array<Run, 2>& runs, int side, bool on, uint32_t ply, uint32_t plies, Theme t) noexcept {
        runs[static_cast<std::size_t>(side)].step(on, ply);
        if (runs[static_cast<std::size_t>(side)].n >= plies) mark(side, t);
    }
    void held(Run& run, bool on, uint32_t ply, uint32_t plies, Theme t) noexcept {
        run.step(on, ply);
        if (run.n >= plies) mark(t);
    }

    void position(const ScanBoard& b, uint32_t ply, const Count& c) noexcept {
        const Pawns p{b};
        const bool middle = ply >= ATTACK_FROM && ply <= ATTACK_TO;
        for (int s = 0; s < 2; ++s) {
            held(attack, s, middle && attacksKing(b, s), ply, ATTACK_PLIES, Theme::KingAttack);
            held(iqp, s, ply >= IQP_FROM && ply <= IQP_TO && p.isolani(s), ply, IQP_PLIES, Theme::IsolatedQueenPawn);
            const bool carls                           = p.carlsbad(s);
            carlsbad_seen[static_cast<std::size_t>(s)] = carlsbad_seen[static_cast<std::size_t>(s)] || carls;
            held(carlsbad, s, carls, ply, SHAPE_PLIES, Theme::Carlsbad);
            held(maroczy, s, p.maroczy(s), ply, SHAPE_PLIES, Theme::Maroczy);
            held(hedgehog, s, p.hedgehog(s), ply, SHAPE_PLIES, Theme::Hedgehog);
            if (carlsbad_seen[static_cast<std::size_t>(s)] && p.minorityAttack(s)) mark(s, Theme::MinorityAttack);
            held(pair, s, ply >= PAIR_FROM && bothColours(b.pieces(s, BISHOP)) && !bothColours(b.pieces(1 - s, BISHOP)),
                 ply, PAIR_PLIES, Theme::BishopPair);
            held(fianchetto, s, fianchettoed(b, s), ply, SHAPE_PLIES, Theme::Fianchetto);
        }
        const uint64_t wb = b.pieces(WHITE_SIDE, BISHOP), bb = b.pieces(BLACK_SIDE, BISHOP);
        held(opposite,
             std::popcount(wb) == 1 && std::popcount(bb) == 1 &&
                 static_cast<bool>(wb & LIGHT) != static_cast<bool>(bb & LIGHT),
             ply, SHAPE_PLIES, Theme::OppositeBishops);
        // The centre, in the middlegame.
        const bool centre_time = ply >= CENTRE_FROM && ply <= CENTRE_TO;
        const uint64_t centre  = fileMask(FD) | fileMask(FE);
        const uint64_t white = b.pieces(WHITE_SIDE, PAWN), black = b.pieces(BLACK_SIDE, PAWN);
        held(open, centre_time && !((white | black) & centre), ply, CENTRE_PLIES, Theme::OpenCentre);
        const auto locked = [&](int file) {
            const uint64_t w = white & fileMask(file);
            return w && ((w << 8) & black) == (w << 8) && std::popcount(w) == 1;
        };
        held(closed, centre_time && locked(FD) && locked(FE), ply, CENTRE_PLIES, Theme::ClosedCentre);
        // Without the queens, the pieces still on.
        const bool queenless = c.n[0][QUEEN] == 0 && c.n[1][QUEEN] == 0 && c.pieces(0) >= QUEENLESS_PIECES &&
                               c.pieces(1) >= QUEENLESS_PIECES && std::abs(c.material(0) - c.material(1)) <= 1;
        queenless_run(queenless, ply);
        // The endgames.
        held(rook, endgameRook(c), ply, ENDGAME_PLIES, Theme::RookEndgame);
        held(minor, endgameMinor(c), ply, ENDGAME_PLIES, Theme::MinorPieceEndgame);
        held(pawn, endgamePawn(c), ply, ENDGAME_PLIES, Theme::PawnEndgame);
    }
    void queenless_run(bool on, uint32_t ply) noexcept {
        queenless.step(on, ply);
        if (queenless.n >= QUEENLESS_PLIES && queenless.first <= QUEENLESS_BY) mark(Theme::QueenlessMiddlegame);
    }
    static bool endgameRook(const Count& c) noexcept {
        return c.only(0, {ROOK}) && c.only(1, {ROOK}) && c.n[0][ROOK] > 0 && c.n[1][ROOK] > 0;
    }
    static bool endgameMinor(const Count& c) noexcept {
        return c.only(0, {KNIGHT, BISHOP}) && c.only(1, {KNIGHT, BISHOP}) && c.n[0][KNIGHT] + c.n[0][BISHOP] > 0 &&
               c.n[1][KNIGHT] + c.n[1][BISHOP] > 0;
    }
    static bool endgamePawn(const Count& c) noexcept {
        return c.pieces(0) == 0 && c.pieces(1) == 0 && c.n[0][PAWN] + c.n[1][PAWN] > 0;
    }
    // The game's last position: an endgame reached at its end counts.
    void last(const Count& c) noexcept {
        if (endgameRook(c)) mark(Theme::RookEndgame);
        if (endgameMinor(c)) mark(Theme::MinorPieceEndgame);
        if (endgamePawn(c)) mark(Theme::PawnEndgame);
    }
};

// What a move was.
constexpr uint8_t MOVE_CAPTURE   = 1;
constexpr uint8_t MOVE_CHECK     = 2;
constexpr uint8_t MOVE_PROMOTION = 4;
constexpr uint8_t MOVE_PUSH      = 8;  // a pawn's, not a capture

}  // namespace

ThemeGroup themeGroup(Theme t) noexcept {
    switch (t) {
        case Theme::KingAttack:
        case Theme::OppositeCastling:
            return ThemeGroup::Attack;
        case Theme::WinningSacrifice:
        case Theme::Gambit:
            return ThemeGroup::Material;
        case Theme::IsolatedQueenPawn:
        case Theme::Carlsbad:
        case Theme::Maroczy:
        case Theme::Hedgehog:
        case Theme::MinorityAttack:
            return ThemeGroup::Pawns;
        case Theme::BishopPair:
        case Theme::OppositeBishops:
        case Theme::Fianchetto:
            return ThemeGroup::Pieces;
        case Theme::OpenCentre:
        case Theme::ClosedCentre:
            return ThemeGroup::Centre;
        case Theme::QueenlessMiddlegame:
            return ThemeGroup::Queenless;
        default:
            return ThemeGroup::Endgames;
    }
}

bool themeSided(Theme t) noexcept {
    switch (t) {
        case Theme::KingAttack:
        case Theme::WinningSacrifice:
        case Theme::Gambit:
        case Theme::IsolatedQueenPawn:
        case Theme::Carlsbad:
        case Theme::Maroczy:
        case Theme::Hedgehog:
        case Theme::MinorityAttack:
        case Theme::BishopPair:
        case Theme::Fianchetto:
            return true;
        default:
            return false;
    }
}

std::string_view themeKey(Theme t) noexcept { return KEYS[static_cast<std::size_t>(t)]; }

std::optional<Theme> themeOfKey(std::string_view key) noexcept {
    for (std::size_t i = 0; i < THEME_COUNT; ++i)
        if (KEYS[i] == key) return static_cast<Theme>(i);
    return std::nullopt;
}

GameThemes classifyGame(ScanBoard board, std::span<const uint8_t> codes, uint32_t plies, char result) {
    // White's material less Black's at each position, and what each move was.
    thread_local std::vector<int16_t> balance;
    thread_local std::vector<uint8_t> moved, to;
    balance.clear();
    moved.clear();
    to.clear();
    Look look;
    const int first = board.sideToMove();
    Cursor cursor(codes, plies);
    for (uint32_t ply = 0;; ++ply) {
        const Count count(board);
        look.position(board, ply, count);
        balance.push_back(static_cast<int16_t>(count.material(WHITE_SIDE) - count.material(BLACK_SIDE)));
        const int code = cursor.next(board);
        if (code == Cursor::END) {
            look.last(count);
            break;
        }
        const auto move = board.decode(code);
        const int side  = board.sideToMove();
        uint8_t info    = 0;
        if (move.flags & (MOVE_SHORT_CASTLE | MOVE_LONG_CASTLE)) {
            look.castled[static_cast<std::size_t>(side)] = (move.flags & MOVE_SHORT_CASTLE) ? 1 : 2;
            const auto& c                                = look.castled;
            if (c[0] && c[1] && c[0] != c[1] && count.n[0][QUEEN] && count.n[1][QUEEN])
                look.mark(Theme::OppositeCastling);
        } else {
            const bool capture = board.on(move.to) || (move.flags & MOVE_EN_PASSANT);
            if (capture) info |= MOVE_CAPTURE;
            if (!capture && board.on(move.from) == 1 + PAWN + 6 * side) info |= MOVE_PUSH;
        }
        if (move.promotion != NO_KIND) info |= MOVE_PROMOTION;
        board.play(move);
        if (board.inCheck()) info |= MOVE_CHECK;
        moved.push_back(info);
        to.push_back(move.to);
    }
    // The material given: from the balances, each move's side's point of view.
    const auto n  = static_cast<uint32_t>(moved.size());
    const auto at = [&](uint32_t ply, int side) {
        const int b = balance[std::min(ply, n)];
        return side == WHITE_SIDE ? b : -b;
    };
    // The move from ply `i` gives check, or its side's next or next but one does.
    const auto checkFollows = [&](uint32_t i) {
        for (uint32_t k = i; k <= i + 2 * SACRIFICE_CHECK_WITHIN && k < n; k += 2)
            if (moved[k] & MOVE_CHECK) return true;
        return false;
    };
    for (uint32_t i = 0; i < n; ++i) {
        const int side = first ^ static_cast<int>(i & 1);
        const int b0   = at(i, side);
        // A winning sacrifice (striking.hpp's, a capture or a check followed by a check, by the winner, who won soon
        // after).
        const bool won  = (side == WHITE_SIDE && result == '1') || (side == BLACK_SIDE && result == '0');
        const uint8_t m = moved[i];
        if (won && (m & (MOVE_CAPTURE | MOVE_CHECK)) && !(m & MOVE_PROMOTION) && checkFollows(i) && b0 >= -1 &&
            i + 2 <= n && n <= i + SACRIFICE_WON_WITHIN && at(i + 2, side) <= b0 - SACRIFICE_GIVEN &&
            at(i + 4, side) <= b0 - SACRIFICE_GIVEN)
            look.mark(side, Theme::WinningSacrifice);
        // A gambit: a pawn pushed in the first ten moves and taken at once, and still a pawn behind five moves later.
        if (i < GAMBIT_BEFORE && (m & MOVE_PUSH) && i + 2 + GAMBIT_PLIES <= n && (moved[i + 1] & MOVE_CAPTURE) &&
            to[i + 1] == to[i] && b0 - at(i + 2, side) == 1) {
            bool behind = true;
            for (uint32_t k = i + 2; k <= i + 2 + GAMBIT_PLIES && behind; ++k) behind = at(k, side) <= b0 - 1;
            if (behind) look.mark(side, Theme::Gambit);
        }
    }
    return look.out;
}

GameThemes classifyGame(const Snapshot& snapshot, GameId id) {
    try {
        const auto m = snapshot.gameMoves(id);
        if (variantGame(m.flags)) return {};
        ScanBoard board;
        if (!startOf(snapshot, id, m.flags, board)) return {};
        return classifyGame(board, m.codes, m.plies, snapshot.numbers(id).result);
    } catch (...) {
        return {};  // a record that does not read has no theme: never an exception on a finder's thread
    }
}

namespace {

// The games replaced, or put back, since the themes were found: their versions differ.
std::vector<GameId> changedSince(const Snapshot& snapshot, const FoundThemes& kept) {
    const auto& now = snapshot.replacedVersions();
    std::vector<GameId> changed;
    std::size_t a = 0, b = 0;
    while (a < kept.versions.size() || b < now.size()) {
        if (b >= now.size() || (a < kept.versions.size() && kept.versions[a].id < now[b].id)) {
            changed.push_back(kept.versions[a++].id);
        } else if (a >= kept.versions.size() || now[b].id < kept.versions[a].id) {
            changed.push_back(now[b++].id);
        } else {
            if (kept.versions[a].segment != now[b].segment || kept.versions[a].local != now[b].local)
                changed.push_back(now[b].id);
            ++a, ++b;
        }
    }
    return changed;
}

}  // namespace

std::vector<uint64_t> validThemes(const Snapshot& snapshot, const FoundThemes& kept) {
    std::vector<uint64_t> words(snapshot.games(), 0);
    if (kept.rules != THEME_RULES) return words;
    const auto n = std::min<std::size_t>(kept.games.size(), words.size());
    std::copy(kept.games.begin(), kept.games.begin() + static_cast<std::ptrdiff_t>(n), words.begin());
    for (const auto id : changedSince(snapshot, kept))
        if (id < words.size()) words[id] = 0;
    return words;
}

std::vector<GameId> themesToFind(const Snapshot& snapshot, const FoundThemes& kept) {
    const auto words = validThemes(snapshot, kept);
    std::vector<GameId> out;
    for (GameId id = 0; id < words.size(); ++id)
        if (!(words[id] & THEMES_FOUND) && !snapshot.deleted(id)) out.push_back(id);
    return out;
}

// ---------------------------------------------------------------------------------------------------------------------
// The finder

namespace {
constexpr uint64_t PART = 512;  // the games a thread takes at a time
}

ThemeFinder::ThemeFinder(std::shared_ptr<const Snapshot> snapshot, int threads, Keep keep)
    : snapshot_(std::move(snapshot)), keep_(std::move(keep)) {
    // What is kept read, and the games to look at listed, on the first thread: the window does not wait for a large
    // database's.
    first_ = std::thread([this, threads] { prepare(threads); });
}

ThemeFinder::~ThemeFinder() {
    cancel_ = true;
    if (first_.joinable()) first_.join();  // the others started before it worked: threads_ is whole
    for (auto& th : threads_)
        if (th.joinable()) th.join();
}

double ThemeFinder::seconds() const noexcept {
    return static_cast<double>(worked_us_.load()) / 1e6 / static_cast<double>(std::max<std::size_t>(workers_, 1));
}

void ThemeFinder::prepare(int threads) {
    enterBackground();  // the tournaments' engines keep the machine first
    int n = 1;
    try {
        const auto words = validThemes(*snapshot_, *snapshot_->foundThemes());
        size_            = words.size();
        words_           = std::make_unique<std::atomic<uint64_t>[]>(size_);
        for (std::size_t i = 0; i < size_; ++i) {
            words_[i].store(words[i], std::memory_order_relaxed);
            if (!(words[i] & THEMES_FOUND) && !snapshot_->deleted(i)) todo_.push_back(i);
        }
        const auto parts = (todo_.size() + PART - 1) / PART;
        n = static_cast<int>(std::clamp<uint64_t>(parts, 1, static_cast<uint64_t>(threadCount(threads))));
    } catch (...) {
        std::lock_guard lock(mutex_);
        error_  = std::current_exception();
        cancel_ = true;
        n       = 1;
    }
    workers_  = static_cast<std::size_t>(n);
    running_  = static_cast<std::size_t>(n);
    prepared_ = true;
    threads_.reserve(static_cast<std::size_t>(n));
    for (int t = 1; t < n; ++t) {
        try {
            threads_.emplace_back([this] { work(); });
        } catch (...) {
            running_.fetch_sub(1);  // fewer threads: the others take the work
        }
    }
    work();
}

uint64_t ThemeFinder::total() const noexcept { return prepared_ ? todo_.size() : 0; }

void ThemeFinder::work() {
    enterBackground();
    try {
        while (!cancel_) {
            if (paused_) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                continue;
            }
            const auto from = next_.fetch_add(PART);
            if (from >= todo_.size()) break;
            const auto to      = std::min<uint64_t>(from + PART, todo_.size());
            const auto started = std::chrono::steady_clock::now();
            for (auto i = from; i < to && !cancel_; ++i) {
                const auto id = todo_[i];
                words_[id].store(classifyGame(*snapshot_, id).kept(), std::memory_order_relaxed);
                looked_.fetch_add(1, std::memory_order_relaxed);
            }
            worked_us_ +=
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started)
                    .count();
        }
    } catch (...) {
        std::lock_guard lock(mutex_);
        if (!error_) error_ = std::current_exception();
        cancel_ = true;
    }
    if (running_.fetch_sub(1) == 1) finish();
}

void ThemeFinder::finish() {
    try {
        if (keep_ && looked_ > 0) keep_(result());
    } catch (...) {
        std::lock_guard lock(mutex_);
        if (!error_) error_ = std::current_exception();
    }
    ended_ = true;
}

std::vector<uint64_t> ThemeFinder::words() const {
    if (!prepared_) return validThemes(*snapshot_, *snapshot_->foundThemes());
    std::vector<uint64_t> out(size_);
    for (std::size_t i = 0; i < size_; ++i) out[i] = words_[i].load(std::memory_order_relaxed);
    return out;
}

FoundThemes ThemeFinder::result() const {
    FoundThemes t;
    t.rules = THEME_RULES;
    t.games = words();
    for (const auto& v : snapshot_->replacedVersions()) t.versions.push_back({v.id, v.segment, v.local});
    return t;
}

std::exception_ptr ThemeFinder::error() const {
    std::lock_guard lock(mutex_);
    return error_;
}

// ---------------------------------------------------------------------------------------------------------------------
// What they say

void ThemeScore::add(char result, int side) noexcept {
    if (result == '=') {
        ++draws;
        return;
    }
    if (result != '1' && result != '0') return;
    if ((result == '1') == (side == WHITE_SIDE))
        ++wins;
    else
        ++losses;
}

void ThemeScore::add(const ThemeScore& o) noexcept {
    wins += o.wins;
    draws += o.draws;
    losses += o.losses;
}

double ThemeScore::score() const noexcept {
    const auto n = games();
    return n ? (static_cast<double>(wins) + 0.5 * static_cast<double>(draws)) / static_cast<double>(n) : 0.0;
}

ThemeStats themeStats(const Snapshot& snapshot, std::span<const uint64_t> words, const std::atomic<bool>* cancel) {
    const auto n      = static_cast<std::size_t>(snapshot.games());
    const int threads = threadCount();
    std::vector<ThemeStats> parts(static_cast<std::size_t>(threads));
    forEachPart(n, static_cast<std::size_t>(threads), [&](std::size_t from, std::size_t to, std::size_t part) {
        auto& s = parts[part];
        for (std::size_t id = from; id < to; ++id) {
            if ((id & 0xFFFF) == 0 && cancel && cancel->load(std::memory_order_relaxed)) return;
            if (snapshot.deleted(id)) continue;
            ++s.games;
            const uint64_t kept = id < words.size() ? words[id] : 0;
            if (!(kept & THEMES_FOUND)) continue;
            ++s.looked;
            const char result = snapshot.numbers(id).result;
            s.white.add(result, WHITE_SIDE);
            const auto g = themesOfKept(kept);
            for (uint32_t bits = g.any(); bits; bits &= bits - 1) {
                const auto t = static_cast<std::size_t>(std::countr_zero(bits));
                if (t >= THEME_COUNT) break;
                auto& tally = s.themes[t];
                ++tally.games;
                if (!themeSided(static_cast<Theme>(t))) {
                    tally.side.add(result, WHITE_SIDE);
                    continue;
                }
                if (g.white & (1u << t)) {
                    tally.side.add(result, WHITE_SIDE);
                    tally.as_white.add(result, WHITE_SIDE);
                }
                if (g.black & (1u << t)) {
                    tally.side.add(result, BLACK_SIDE);
                    tally.as_black.add(result, BLACK_SIDE);
                }
            }
        }
    });
    ThemeStats all;
    if (cancel && cancel->load()) return all;
    for (const auto& p : parts) {
        all.games += p.games;
        all.looked += p.looked;
        all.white.add(p.white);
        for (std::size_t t = 0; t < THEME_COUNT; ++t) {
            all.themes[t].games += p.themes[t].games;
            all.themes[t].side.add(p.themes[t].side);
            all.themes[t].as_white.add(p.themes[t].as_white);
            all.themes[t].as_black.add(p.themes[t].as_black);
        }
    }
    return all;
}

std::vector<GameId> gamesWithTheme(const Snapshot& snapshot, std::span<const uint64_t> words, Theme theme,
                                   int outcome) {
    std::vector<GameId> out;
    const uint32_t b = themeBit(theme);
    const bool sided = themeSided(theme);
    const auto n     = std::min<std::size_t>(words.size(), snapshot.games());
    for (std::size_t id = 0; id < n; ++id) {
        const auto kept = words[id];
        if (!(kept & THEMES_FOUND)) continue;
        const auto g = themesOfKept(kept);
        if (!(g.any() & b) || snapshot.deleted(id)) continue;
        if (outcome) {
            const char r = snapshot.numbers(id).result;
            const bool w = sided ? (g.white & b) != 0 : true, k = sided && (g.black & b) != 0;
            const bool won  = (w && r == '1') || (k && r == '0');
            const bool lost = (w && r == '0') || (k && r == '1');
            if (outcome == 1 ? !won : !lost) continue;
        }
        out.push_back(id);
    }
    return out;
}

std::vector<GameId> ownThemeGames(const Snapshot& snapshot, const OwnTheme& theme) {
    auto ids = theme.all();
    std::erase_if(ids, [&](GameId id) { return id >= snapshot.games() || snapshot.deleted(id); });
    return ids;
}

ThemeScore whiteScore(const Snapshot& snapshot, std::span<const GameId> games) {
    ThemeScore s;
    for (const auto id : games)
        if (id < snapshot.games()) s.add(snapshot.numbers(id).result, WHITE_SIDE);
    return s;
}

std::vector<Theme> firstThemes(uint64_t kept, std::size_t at_most) {
    std::vector<Theme> out;
    if (!(kept & THEMES_FOUND)) return out;
    for (uint32_t bits = themesOfKept(kept).any(); bits && out.size() < at_most; bits &= bits - 1) {
        const auto t = static_cast<std::size_t>(std::countr_zero(bits));
        if (t < THEME_COUNT) out.push_back(static_cast<Theme>(t));
    }
    return out;
}

std::vector<PlayerTheme> playerThemes(const Snapshot& snapshot, std::span<const uint64_t> words,
                                      std::span<const std::pair<GameId, int>> games) {
    // The database's score of the side that had each theme (a theme of the game: of each colour), by colour.
    const auto stats = themeStats(snapshot, words);
    std::array<std::array<double, 2>, THEME_COUNT> base{};
    for (std::size_t t = 0; t < THEME_COUNT; ++t) {
        const auto& tally = stats.themes[t];
        if (themeSided(static_cast<Theme>(t))) {
            base[t] = {tally.as_white.score(), tally.as_black.score()};
        } else {
            const double w = tally.side.score();
            base[t]        = {w, tally.side.games() ? 1.0 - w : 0.0};
        }
    }
    std::array<PlayerTheme, THEME_COUNT> by{};
    std::array<double, THEME_COUNT> expected{};
    for (const auto& [id, side] : games) {
        if (id >= words.size() || !(words[id] & THEMES_FOUND) || snapshot.deleted(id)) continue;
        const auto g      = themesOfKept(words[id]);
        const uint32_t on = side == WHITE_SIDE ? g.white : g.black;
        const char result = snapshot.numbers(id).result;
        for (uint32_t bits = on; bits; bits &= bits - 1) {
            const auto t = static_cast<std::size_t>(std::countr_zero(bits));
            if (t >= THEME_COUNT) break;
            ++by[t].games;
            by[t].player.add(result, side);
            if (result == '1' || result == '0' || result == '=') expected[t] += base[t][side == WHITE_SIDE ? 0 : 1];
        }
    }
    std::vector<PlayerTheme> out;
    for (std::size_t t = 0; t < THEME_COUNT; ++t) {
        if (by[t].games == 0) continue;
        by[t].theme    = static_cast<Theme>(t);
        const auto n   = by[t].player.games();
        by[t].database = n ? expected[t] / static_cast<double>(n) : 0.0;
        out.push_back(by[t]);
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const PlayerTheme& a, const PlayerTheme& b) { return a.games > b.games; });
    return out;
}

// ---------------------------------------------------------------------------------------------------------------------
// ECO codes and opening names

std::optional<std::size_t> openingByPositions(const Snapshot& snapshot, GameId id, const OpeningNames& names) {
    const auto m = snapshot.gameMoves(id);
    if (variantGame(m.flags)) return std::nullopt;
    ScanBoard board;
    if (!startOf(snapshot, id, m.flags, board)) return std::nullopt;
    std::optional<std::size_t> last = names.at(board.key());
    Cursor cursor(m.codes, m.plies);
    for (uint32_t ply = 0; ply < 40; ++ply) {
        const int code = cursor.next(board);
        if (code == Cursor::END) break;
        board.play(board.decode(code));
        if (const auto named = names.at(board.key())) last = named;
    }
    return last;
}

EcoPlan planEco(const Snapshot& snapshot, const OpeningNames& names, JobProgress& progress,
                const std::atomic<bool>& cancel) {
    EcoPlan plan;
    const auto n   = snapshot.games();
    progress.total = n;
    for (GameId id = 0; id < n; ++id) {
        if ((id & 0x3FF) == 0) {
            progress.done = id;
            if (cancel) return plan;
        }
        if (snapshot.deleted(id)) continue;
        const auto numbers = snapshot.numbers(id);
        const bool eco     = numbers.eco == 0;
        const bool name    = snapshot.tag(id, "Opening").empty();
        if (!eco && !name) continue;
        ++plan.missing;
        if ((numbers.flags & (GAME_FEN | GAME_CHESS960)) || variantGame(numbers.flags)) {
            ++plan.set_up;
            continue;
        }
        if (numbers.plies < ECO_MIN_PLIES) {
            ++plan.short_games;
            continue;
        }
        const auto opening = openingByPositions(snapshot, id, names);
        if (!opening) {
            ++plan.unnamed;
            continue;
        }
        plan.found.push_back({id, static_cast<uint32_t>(*opening), eco, name});
    }
    progress.done = n;
    return plan;
}

}  // namespace fcg::study
