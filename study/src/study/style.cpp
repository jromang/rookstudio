#include "style.hpp"

#include <algorithm>
#include <bit>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <map>
#include <mutex>
#include <numeric>
#include <set>
#include <unordered_map>

#include <chess.hpp>

#include "crosstable.hpp"
#include "parallel.hpp"
#include "players.hpp"
#include "query.hpp"
#include "scan_board.hpp"
#include "striking.hpp"
#include "tree.hpp"

namespace fcg::study {

using namespace style_rule;

// ---------------------------------------------------------------------------------------------------------------------
// A game as the style reads it

std::optional<StyleGame> styleOf(const Snapshot& snapshot, GameId id, const Tree* tree) {
    try {
        if (id >= snapshot.games() || snapshot.deleted(id)) return std::nullopt;
        const auto m = snapshot.gameMoves(id);
        if ((m.flags & (GAME_FEN | GAME_CHESS960)) || variantGame(m.flags) || m.plies == 0) return std::nullopt;
        ScanBoard board;
        if (!startOf(snapshot, id, m.flags, board)) return std::nullopt;
        const ScanBoard start = board;
        StyleGame g;
        g.result = snapshot.numbers(id).result;
        // The tree tells the known games of its own games only once it covers the snapshot.
        const bool measure   = tree != nullptr && !tree->stale(snapshot);
        const bool covered   = measure && id < tree->games();
        const uint32_t until = measure ? tree->plies() : 0;  // the positions it follows: after fewer plies
        chess::Board chess_board;
        std::vector<chess::Move> moves;
        moves.reserve(m.plies);
        bool chess_moves = true;  // the moves read on chess.hpp's board too, for the sacrifices
        Cursor cursor(m.codes, m.plies);
        for (uint32_t ply = 0;; ++ply) {
            // The position after `ply` plies.
            if (ply <= QUEENS_PLY && !(board.pieces(WHITE_SIDE, QUEEN) | board.pieces(BLACK_SIDE, QUEEN)))
                g.queens_off = true;
            int pieces = 0;
            for (int s = 0; s < 2; ++s)
                for (int k = KNIGHT; k <= QUEEN; ++k) pieces += std::popcount(board.pieces(s, k));
            if (pieces <= ENDGAME_PIECES) g.endgame = true;
            if (ply == KING_PLY) {
                g.move_20 = true;
                for (int s = 0; s < 2; ++s) {
                    const uint64_t king = board.pieces(s, KING);
                    const int file      = king ? std::countr_zero(king) % 8 : -1;
                    auto& side          = g.sides[static_cast<std::size_t>(s)];
                    side.king_centre    = side.castled == 0 && (file == 3 || file == 4);
                }
            }
            const int code = cursor.next(board);
            if (code == Cursor::END) break;
            const auto move = board.decode(code);
            auto& side      = g.sides[static_cast<std::size_t>(board.sideToMove())];
            if ((move.flags & (MOVE_SHORT_CASTLE | MOVE_LONG_CASTLE)) && side.castled == 0)
                side.castled = (move.flags & MOVE_SHORT_CASTLE) ? 1 : 2;
            if (chess_moves) {
                if (const auto played = moveOfCode(chess_board, board, code)) {
                    moves.push_back(*played);
                    chess_board.makeMove(*played);
                } else {
                    chess_moves = false;
                }
            }
            board.play(move);
            ++g.plies;
            // Out of the known games: fewer than KNOWN_GAMES others of its database reach the position after the move.
            if (g.known < 0 && ply + 1 < until) {
                const uint64_t through = tree->gamesThrough(snapshot, board.key());
                const uint64_t others  = covered && through > 0 ? through - 1 : through;
                if (others < KNOWN_GAMES) g.known = static_cast<int>(ply);
            }
        }
        if (measure && g.known < 0) g.known = static_cast<int>(std::min(g.plies, until));
        g.themes = classifyGame(start, m.codes, m.plies, g.result);
        for (const auto& c : strikingCandidates(chess::Board(), moves))
            if (!c.combination) {
                auto& n = g.sides[c.side == WHITE_SIDE ? 0 : 1].sacrifices;
                if (n < UINT8_MAX) ++n;
            }
        return g;
    } catch (...) {
        return std::nullopt;  // a record that does not read: no style, never an exception on a worker's thread
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The traits

bool styleMean(std::size_t figure) noexcept {
    if (figure >= STYLE_TRAITS) return true;  // a score in a theme
    switch (static_cast<StyleTrait>(figure)) {
        case StyleTrait::Length:
        case StyleTrait::Sacrifices:
        case StyleTrait::EndgameScore:
        case StyleTrait::KnownUntil:
            return true;
        default:
            return false;
    }
}

bool styleScore(std::size_t figure) noexcept {
    // A winning sacrifice's score is the result its rule asks for (the side that gave won): 100 % for anyone, so
    // against the databases' average as before, never against their other games.
    if (figure >= STYLE_TRAITS)
        return figure < STYLE_FIGURES && static_cast<Theme>(figure - STYLE_TRAITS) != Theme::WinningSacrifice;
    return static_cast<StyleTrait>(figure) == StyleTrait::EndgameScore;
}

std::optional<double> styleValue(std::size_t figure, const StyleGame& g, int side) noexcept {
    const bool result   = g.result == '1' || g.result == '0' || g.result == '=';
    const bool won      = (g.result == '1' && side == WHITE_SIDE) || (g.result == '0' && side == BLACK_SIDE);
    const bool lost     = (g.result == '0' && side == WHITE_SIDE) || (g.result == '1' && side == BLACK_SIDE);
    const double points = won ? 1.0 : lost ? 0.0 : 0.5;
    const auto& s       = g.sides[side == WHITE_SIDE ? 0 : 1];
    const auto yes      = [](bool b) { return b ? 1.0 : 0.0; };
    if (figure >= STYLE_FIGURES) return std::nullopt;
    if (figure >= STYLE_TRAITS) {
        const auto theme  = static_cast<Theme>(figure - STYLE_TRAITS);
        const uint32_t on = side == WHITE_SIDE ? g.themes.white : g.themes.black;
        if (!(on & themeBit(theme)) || !result) return std::nullopt;
        return points;
    }
    switch (static_cast<StyleTrait>(figure)) {
        case StyleTrait::Decisive:
            if (!result) return std::nullopt;
            return yes(g.result != '=');
        case StyleTrait::ShortDraws:
            if (!result) return std::nullopt;
            return yes(g.result == '=' && g.moves() < SHORT_DRAW_MOVES);
        case StyleTrait::Length:
            return static_cast<double>(g.moves());
        case StyleTrait::EndgameWins:
            if (!won) return std::nullopt;
            return yes(g.endgame);
        case StyleTrait::Sacrifices:
            return static_cast<double>(s.sacrifices);
        case StyleTrait::Gambits:
            if (side != WHITE_SIDE) return std::nullopt;
            return yes((g.themes.white & themeBit(Theme::Gambit)) != 0);
        case StyleTrait::OppositeCastling:
            return yes(g.themes.has(Theme::OppositeCastling));
        case StyleTrait::ShortLosses:
            if (!result) return std::nullopt;
            return yes(lost && g.moves() < SHORT_LOSS_MOVES);
        case StyleTrait::QueensOff:
            return yes(g.queens_off);
        case StyleTrait::ShortCastling:
            return yes(s.castled == 1);
        case StyleTrait::LongCastling:
            return yes(s.castled == 2);
        case StyleTrait::KingCentre:
            if (!g.move_20) return std::nullopt;
            return yes(s.king_centre);
        case StyleTrait::Endgames:
            return yes(g.endgame);
        case StyleTrait::EndgameScore:
            if (!g.endgame || !result) return std::nullopt;
            return points;
        case StyleTrait::RookEndgames:
            if (!g.endgame) return std::nullopt;
            return yes(g.themes.has(Theme::RookEndgame));
        case StyleTrait::MinorEndgames:
            if (!g.endgame) return std::nullopt;
            return yes(g.themes.has(Theme::MinorPieceEndgame));
        case StyleTrait::PawnEndgames:
            if (!g.endgame) return std::nullopt;
            return yes(g.themes.has(Theme::PawnEndgame));
        case StyleTrait::KnownUntil:
            if (g.known < 0) return std::nullopt;
            return static_cast<double>(g.known / 2 + 1);  // the move its ply belongs to
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------------------------------------------------
// The tests

namespace {
constexpr double Z975 = 1.959963984540054;
}

double tQuantile975(double df) noexcept {
    if (!(df > 0)) return std::numeric_limits<double>::infinity();
    if (df > 1000) return Z975;
    // Cornish and Fisher's expansion of Student's t in the normal's quantile: within 0.001 from 5 degrees of freedom.
    const double z = Z975, z2 = z * z, z3 = z2 * z, z5 = z3 * z2, z7 = z5 * z2, z9 = z7 * z2;
    const double g1 = (z3 + z) / 4;
    const double g2 = (5 * z5 + 16 * z3 + 3 * z) / 96;
    const double g3 = (3 * z7 + 19 * z5 + 17 * z3 - 15 * z) / 384;
    const double g4 = (79 * z9 + 776 * z7 + 1482 * z5 - 1920 * z3 - 945 * z) / 92160;
    return z + g1 / df + g2 / (df * df) + g3 / (df * df * df) + g4 / (df * df * df * df);
}

namespace {

StyleTest apartBy(double value, double base, double margin) noexcept {
    StyleTest t;
    t.base   = base;
    t.margin = margin;
    // A margin of nothing (every game the same, here and in the average): any difference stands out.
    t.apart = margin > 0 ? std::abs(value - base) > margin : std::abs(value - base) > 1e-12;
    return t;
}

}  // namespace

StyleTest shareTest(double share, double n, double base, double null_variance, double base_variance) noexcept {
    if (!(n > 0)) return apartBy(share, base, std::numeric_limits<double>::infinity());
    return apartBy(share, base, Z975 * std::sqrt(std::max(0.0, null_variance / n + base_variance)));
}

StyleTest meanTest(double mean, double variance, double n, double base, double base_variance) noexcept {
    if (!(n > 1)) return apartBy(mean, base, std::numeric_limits<double>::infinity());
    return apartBy(mean, base, tQuantile975(n - 1) * std::sqrt(std::max(0.0, variance / n + base_variance)));
}

// ---------------------------------------------------------------------------------------------------------------------
// The sample of the databases' games

namespace {

constexpr uint64_t SAMPLE_BLOCK = 4096;

// The speeds compared: bullet, blitz, rapid, classical (Speed's 1 to 4).
constexpr bool comparedSpeed(Speed s) noexcept { return s >= Speed::Bullet && s <= Speed::Classical; }

// A multiplier that runs through every number below `n` once: an odd one near the golden ratio's share of it, prime
// with it.
uint64_t stride(uint64_t n) {
    if (n <= 2) return 1;
    uint64_t a = static_cast<uint64_t>(static_cast<double>(n) * 0.6180339887498949) | 1;
    while (std::gcd(a, n) != 1) a += 2;
    return a % n == 0 ? 1 : a % n;
}

}  // namespace

StyleSample styleSample(std::span<const std::shared_ptr<const Snapshot>> snapshots, std::span<const Tree* const> trees,
                        JobProgress& progress, const std::atomic<bool>& cancel, int threads) {
    StyleSample out;
    const int workers  = threadCount(threads);
    const auto stopped = [&] { return cancel.load(std::memory_order_relaxed); };
    std::vector<uint64_t> starts;  // each snapshot's first game in the whole
    for (const auto& s : snapshots) {
        starts.push_back(out.total);
        out.total += s ? s->games() : 0;
    }
    const uint64_t looking = std::min(out.total, SAMPLE_LOOKED);
    progress.total += looking + out.total;

    // The players' games by colour.
    out.by_name.resize(snapshots.size());
    for (std::size_t s = 0; s < snapshots.size() && !stopped(); ++s) {
        if (!snapshots[s]) continue;
        const auto& snap = *snapshots[s];
        auto& counts     = out.by_name[s];
        counts.assign(static_cast<std::size_t>(snap.names()) * 2, 0);
        const uint64_t n = snap.games();
        std::atomic<uint64_t> next{0};
        onThreads(static_cast<int>(std::min<uint64_t>(workers, n / 65536 + 1)), [&](int) {
            for (;;) {
                const uint64_t from = next.fetch_add(65536);
                if (from >= n || stopped()) break;
                const uint64_t to = std::min(n, from + 65536);
                for (GameId id = from; id < to; ++id) {
                    if (snap.deleted(id)) continue;
                    const auto ids = snap.rowIds(id);
                    if (ids.white < snap.names())
                        std::atomic_ref<uint32_t>(counts[2 * std::size_t{ids.white}])
                            .fetch_add(1, std::memory_order_relaxed);
                    if (ids.black < snap.names())
                        std::atomic_ref<uint32_t>(counts[2 * std::size_t{ids.black} + 1])
                            .fetch_add(1, std::memory_order_relaxed);
                }
                progress.done += to - from;
            }
        });
    }

    // The sample: the games in the order of a stride through them all, block after block; in each block the games of
    // the speeds not yet full, kept in that order up to SAMPLE_PER_SPEED a speed (the same sample whatever the
    // threads).
    const uint64_t a = stride(out.total), c = out.total / 3;
    std::array<uint32_t, 6> taken{};
    const auto full = [&] {
        for (int s = 1; s <= 4; ++s)
            if (taken[static_cast<std::size_t>(s)] < SAMPLE_PER_SPEED) return false;
        return true;
    };
    for (uint64_t block = 0; block < looking && !stopped() && !full(); block += SAMPLE_BLOCK) {
        const uint64_t end = std::min(looking, block + SAMPLE_BLOCK);
        const auto open    = taken;
        std::vector<std::pair<uint64_t, StyleSampled>> found;
        std::mutex merge;
        std::atomic<uint64_t> next{block};
        onThreads(static_cast<int>(std::min<uint64_t>(workers, (end - block) / 256 + 1)), [&](int) {
            std::vector<std::pair<uint64_t, StyleSampled>> mine;
            for (;;) {
                const uint64_t from = next.fetch_add(256);
                if (from >= end || stopped()) break;
                const uint64_t to = std::min(end, from + 256);
                for (uint64_t k = from; k < to; ++k) {
                    const uint64_t at = static_cast<uint64_t>((static_cast<unsigned __int128>(a) * k + c) % out.total);
                    const auto s      = static_cast<std::size_t>(std::upper_bound(starts.begin(), starts.end(), at) -
                                                                 starts.begin() - 1);
                    if (!snapshots[s]) continue;
                    const auto& snap = *snapshots[s];
                    const GameId id  = at - starts[s];
                    if (snap.deleted(id)) continue;
                    const auto row   = snap.row(id);
                    const auto speed = gameSpeed(row.time_control, row.event, Site::Board);
                    if (!comparedSpeed(speed) || open[static_cast<std::size_t>(speed)] >= SAMPLE_PER_SPEED) continue;
                    if ((row.flags & (GAME_FEN | GAME_CHESS960)) || variantGame(row.flags)) continue;
                    auto style = styleOf(snap, id, s < trees.size() ? trees[s] : nullptr);
                    if (!style) continue;
                    const auto ids = snap.rowIds(id);
                    mine.push_back({k, StyleSampled{static_cast<uint32_t>(s), ids.white, ids.black, speed, *style}});
                }
            }
            const std::lock_guard lock(merge);
            found.insert(found.end(), std::make_move_iterator(mine.begin()), std::make_move_iterator(mine.end()));
        });
        std::sort(found.begin(), found.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
        for (auto& [k, g] : found) {
            auto& n = taken[static_cast<std::size_t>(g.speed)];
            if (n >= SAMPLE_PER_SPEED) continue;
            ++n;
            out.games.push_back(std::move(g));
        }
        out.looked = end;
        progress.done += end - block;
    }
    progress.done += looking - std::min(looking, out.looked);  // what the speeds filled spared
    return out;
}

// ---------------------------------------------------------------------------------------------------------------------
// The style

namespace {

// The strata of the average: a speed and a colour.
constexpr std::size_t STRATA = 6 * 2;
constexpr std::size_t stratum(Speed speed, int side) noexcept {
    return static_cast<std::size_t>(speed) * 2 + (side == WHITE_SIDE ? 0 : 1);
}
// A stratum of fewer games than this is read from its colour's games of every speed.
constexpr double THIN_STRATUM = 30;

struct Moments {
    double n = 0, sum = 0, squares = 0;
    void add(double v) noexcept {
        n += 1;
        sum += v;
        squares += v * v;
    }
    void add(const Moments& o) noexcept {
        n += o.n;
        sum += o.sum;
        squares += o.squares;
    }
    [[nodiscard]] double mean() const noexcept { return n > 0 ? sum / n : 0; }
    // The sample's variance (n − 1).
    [[nodiscard]] double variance() const noexcept {
        if (n < 2) return 0;
        return std::max(0.0, (squares - sum * sum / n) / (n - 1));
    }
};

// One of their games compared.
struct Theirs {
    uint32_t game = 0;  // in Dossier::games
    int side      = WHITE_SIDE;
    Speed speed   = Speed::Classical;
    StyleGame style;
};

// A side's points in a game with a result.
std::optional<double> pointsOf(const StyleGame& g, int side) noexcept {
    if (g.result == '=') return 0.5;
    if (g.result != '1' && g.result != '0') return std::nullopt;
    return (g.result == '1') == (side == WHITE_SIDE) ? 1.0 : 0.0;
}

// What a figure's games (`weights`, by stratum) are compared with: the mean of `population`'s strata weighed as they
// are, a stratum of fewer than THIN_STRATUM games read from its colour's games of every speed; the variance a game
// would have under it, and that of its estimate. None when no game of `population` is in their strata.
struct Weighed {
    double base = 0, null_variance = 0, base_variance = 0, weighed = 0;
};
std::optional<Weighed> weighedBy(std::size_t figure, const std::array<double, STRATA>& weights,
                                 const std::array<Moments, STRATA>& population) {
    std::array<Moments, 2> pooled{};
    for (std::size_t s = 0; s < STRATA; ++s) pooled[s % 2].add(population[s]);
    Weighed out;
    for (std::size_t s = 0; s < STRATA; ++s) {
        if (weights[s] == 0) continue;
        const auto& p = population[s].n >= THIN_STRATUM ? population[s] : pooled[s % 2];
        if (p.n == 0) continue;
        const double w = weights[s];
        out.weighed += w;
        out.base += w * p.mean();
        const double var = styleMean(figure) ? p.variance() : p.mean() * (1 - p.mean());
        out.null_variance += w * var;
        out.base_variance += w * w * var / p.n;
    }
    if (out.weighed == 0) return std::nullopt;
    out.base /= out.weighed;
    out.null_variance /= out.weighed;
    out.base_variance /= out.weighed * out.weighed;
    return out;
}

// A figure of theirs against the sample's strata; a score against their other games' (#174).
StyleFigure figureOf(std::size_t figure, const std::vector<Theirs>& theirs,
                     const std::array<Moments, STRATA>& population) {
    StyleFigure f;
    Moments mine;
    std::array<double, STRATA> weights{};
    for (const auto& t : theirs) {
        const auto v = styleValue(figure, t.style, t.side);
        if (!v) continue;
        mine.add(*v);
        weights[stratum(t.speed, t.side)] += 1;
        // The games that show it: those that have it, a mean's those it counts (a sacrifice's: one at least).
        constexpr auto SACRIFICES = static_cast<std::size_t>(StyleTrait::Sacrifices);
        const bool shows          = styleMean(figure) ? (figure != SACRIFICES || *v > 0) : *v > 0.5;
        if (shows) f.shown.push_back(t.game);
    }
    f.games = static_cast<uint32_t>(mine.n);
    if (mine.n == 0) return f;
    f.value            = mine.mean();
    const auto average = weighedBy(figure, weights, population);
    if (average) f.base = average->base;
    if (styleScore(figure)) {
        // Their score there against their score in their other games with a result, at the same speeds and colours:
        // two groups of their games, apart.
        std::array<Moments, STRATA> others{};
        for (const auto& t : theirs)
            if (!styleValue(figure, t.style, t.side))
                if (const auto p = pointsOf(t.style, t.side)) others[stratum(t.speed, t.side)].add(*p);
        for (const auto& o : others) f.own_games += static_cast<uint32_t>(o.n);
        const auto own = weighedBy(figure, weights, others);
        if (!own) return f;
        f.own = own->base;
        if (mine.n >= COMPARED && f.own_games >= COMPARED)
            f.test = meanTest(f.value, mine.variance(), mine.n, own->base, own->base_variance);
        return f;
    }
    if (!average) return f;
    if (mine.n >= COMPARED && average->weighed >= COMPARED)
        f.test = styleMean(figure)
                     ? meanTest(f.value, mine.variance(), mine.n, average->base, average->base_variance)
                     : shareTest(f.value, mine.n, average->base, average->null_variance, average->base_variance);
    return f;
}

// The ECO codes that `share` of `codes` reach, the most met first.
uint32_t openingsFor(const std::vector<std::string>& codes, double share) {
    std::map<std::string, uint32_t> by;
    for (const auto& c : codes) ++by[c];
    std::vector<uint32_t> counts;
    for (const auto& [code, n] : by) counts.push_back(n);
    std::sort(counts.rbegin(), counts.rend());
    const double wanted = share * static_cast<double>(codes.size());
    uint32_t out        = 0;
    double reached      = 0;
    for (const auto n : counts) {
        if (reached >= wanted - 1e-9) break;
        reached += n;
        ++out;
    }
    return out;
}

// splitmix64: the peers' order, the same at each run.
uint64_t mixed(uint64_t x) noexcept {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

bool year(std::string_view token) {
    if (token.size() != 4 || !std::all_of(token.begin(), token.end(), [](char ch) { return ch >= '0' && ch <= '9'; }))
        return false;
    const int y = std::atoi(std::string(token).c_str());
    return y >= 1800 && y <= 2199;
}

}  // namespace

std::vector<Theme> styleThemes(const DossierStyle& style) {
    std::vector<Theme> out;
    for (std::size_t t = 0; t < THEME_COUNT; ++t)
        if (style.figures[themeFigure(static_cast<Theme>(t))].games > 0) out.push_back(static_cast<Theme>(t));
    std::stable_sort(out.begin(), out.end(), [&](Theme a, Theme b) {
        const auto& x = style.figures[themeFigure(a)];
        const auto& y = style.figures[themeFigure(b)];
        const bool xa = x.test && x.test->apart, ya = y.test && y.test->apart;
        if (xa != ya) return xa;
        return x.games > y.games;
    });
    if (out.size() > STYLE_THEMES_SHOWN) out.resize(STYLE_THEMES_SHOWN);
    return out;
}

std::string eventFamily(std::string_view event) {
    std::string out;
    for (std::size_t at = 0; at < event.size();) {
        auto end = event.find(' ', at);
        if (end == std::string_view::npos) end = event.size();
        const auto token = event.substr(at, end - at);
        at               = end + 1;
        if (token.empty()) continue;
        // The token less what surrounds it: "(2019)", "2019,", "2019/20", "2019-2020".
        auto core = token;
        while (!core.empty() && std::string_view("()[],.:;").find(core.front()) != std::string_view::npos)
            core.remove_prefix(1);
        while (!core.empty() && std::string_view("()[],.:;").find(core.back()) != std::string_view::npos)
            core.remove_suffix(1);
        bool dated = year(core);
        if (!dated && core.size() > 5 && year(core.substr(0, 4)) && (core[4] == '/' || core[4] == '-')) {
            const auto rest = core.substr(5);
            dated           = (rest.size() == 2 || rest.size() == 4) &&
                              std::all_of(rest.begin(), rest.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
        }
        if (dated) continue;
        if (!out.empty()) out += ' ';
        out += token;
    }
    while (!out.empty() && std::string_view(" -,.:;/").find(out.back()) != std::string_view::npos) out.pop_back();
    while (!out.empty() && std::string_view(" -,.:;/").find(out.front()) != std::string_view::npos) out.erase(0, 1);
    return out.empty() ? std::string(event) : out;
}

DossierStyle dossierStyle(const StyleAsk& ask, JobProgress& progress, const std::atomic<bool>& cancel) {
    const auto started = std::chrono::steady_clock::now();
    DossierStyle out;
    if (!ask.dossier) return out;
    const auto& dossier = *ask.dossier;
    const int workers   = threadCount(ask.threads);
    const auto stopped  = [&] { return cancel.load(std::memory_order_relaxed); };
    const auto treeOf   = [&](uint32_t source) -> const Tree* {
        return source < ask.trees.size() ? ask.trees[source] : nullptr;
    };

    // Their games compared: of the databases, at the clock, from the start, with moves.
    std::vector<uint32_t> candidates;
    for (uint32_t i = 0; i < dossier.games.size(); ++i) {
        const auto& g = dossier.games[i];
        if (!g.online() && comparedSpeed(g.speed) && g.source < dossier.sources.size() &&
            dossier.sources[g.source].snapshot)
            candidates.push_back(i);
    }
    progress.total += candidates.size();
    std::vector<std::optional<StyleGame>> styles(candidates.size());
    {
        std::atomic<std::size_t> next{0};
        onThreads(static_cast<int>(std::min<std::size_t>(workers, candidates.size() / 32 + 1)), [&](int) {
            for (;;) {
                const auto i = next.fetch_add(1);
                if (i >= candidates.size() || stopped()) break;
                const auto& g = dossier.games[candidates[i]];
                styles[i]     = styleOf(*dossier.sources[g.source].snapshot, g.id, treeOf(g.source));
                ++progress.done;
            }
        });
    }
    if (stopped()) {
        out.cancelled = true;
        return out;
    }
    std::vector<Theirs> theirs;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (!styles[i]) continue;
        const auto& g = dossier.games[candidates[i]];
        theirs.push_back({candidates[i], g.white ? WHITE_SIDE : BLACK_SIDE, g.speed, std::move(*styles[i])});
    }
    out.games = static_cast<uint32_t>(theirs.size());
    {
        Moments points;
        for (const auto& t : theirs)
            if (const auto p = dossier.games[t.game].points()) points.add(*p);
        if (points.n > 0) out.score = points.mean();
    }
    out.known_measured = std::any_of(theirs.begin(), theirs.end(), [](const Theirs& t) { return t.style.known >= 0; });

    // The sample of the databases' games, theirs left out.
    auto sample = ask.sample;
    if (!sample) {
        std::vector<std::shared_ptr<const Snapshot>> snapshots;
        for (const auto& s : dossier.sources) snapshots.push_back(s.site != Site::Board ? nullptr : s.snapshot);
        std::vector<const Tree*> trees;
        for (uint32_t s = 0; s < dossier.sources.size(); ++s) trees.push_back(treeOf(s));
        sample = std::make_shared<const StyleSample>(styleSample(snapshots, trees, progress, cancel, ask.threads));
        if (stopped()) {
            out.cancelled = true;
            return out;
        }
    }
    out.sample_used = sample;
    std::vector<std::vector<uint8_t>> subject(dossier.sources.size());  // by source: 1 a name of theirs
    for (std::size_t s = 0; s < dossier.sources.size(); ++s) {
        const auto& src = dossier.sources[s];
        if (!src.snapshot) continue;
        subject[s].assign(src.snapshot->names() + 1, 0);
        for (const auto* ids : {&src.spellings, &src.doubtful})
            for (const auto id : *ids)
                if (id < subject[s].size()) subject[s][id] = 1;
    }
    const auto isTheirs = [&](uint32_t source, uint32_t name) {
        return source < subject.size() && name < subject[source].size() && subject[source][name];
    };
    std::vector<const StyleSampled*> others;
    for (const auto& g : sample->games)
        if (!isTheirs(g.source, g.white) && !isTheirs(g.source, g.black)) others.push_back(&g);
    out.sample = others.size();

    // Each figure against the sample's games of the same speeds and colours.
    for (std::size_t f = 0; f < STYLE_FIGURES; ++f) {
        std::array<Moments, STRATA> population{};
        for (const auto* g : others)
            for (const int side : {WHITE_SIDE, BLACK_SIDE})
                if (const auto v = styleValue(f, g->style, side)) population[stratum(g->speed, side)].add(*v);
        out.figures[f] = figureOf(f, theirs, population);
    }

    // The breadth of their repertoire with each colour, against players with as many games.
    const auto* names = ask.openings ? ask.openings : dossier.openings;
    for (const int side : {WHITE_SIDE, BLACK_SIDE}) {
        auto& rep = out.repertoire[side == WHITE_SIDE ? 0 : 1];
        if (!names) break;
        std::vector<std::string> codes;
        for (const auto& t : theirs) {  // the latest first, as the dossier's games
            if (t.side != side || codes.size() >= REPERTOIRE_GAMES) continue;
            const auto& g = dossier.games[t.game];
            if (g.opening < 0 || static_cast<std::size_t>(g.opening) >= names->size()) continue;
            codes.push_back((*names)[static_cast<std::size_t>(g.opening)].eco);
            rep.shown.push_back(t.game);
        }
        rep.games = static_cast<uint32_t>(codes.size());
        if (codes.empty()) continue;
        rep.openings = openingsFor(codes, REPERTOIRE_SHARE);
        if (rep.games < COMPARED || stopped()) continue;
        // The players of the databases with as many games of that colour, in an order of their own.
        const std::size_t colour = side == WHITE_SIDE ? 0 : 1;
        std::vector<std::pair<uint64_t, std::pair<uint32_t, uint32_t>>> eligible;  // order, (source, name)
        for (uint32_t s = 0; s < sample->by_name.size() && s < dossier.sources.size(); ++s) {
            const auto& counts = sample->by_name[s];
            const auto& snap   = dossier.sources[s].snapshot;
            if (!snap || dossier.sources[s].site != Site::Board) continue;
            for (uint32_t n = 0; 2 * std::size_t{n} + colour < counts.size(); ++n)
                if (counts[2 * std::size_t{n} + colour] >= rep.games && !isTheirs(s, n))
                    eligible.push_back({mixed(uint64_t{s} << 32 | n), {s, n}});
        }
        std::sort(eligible.begin(), eligible.end());
        std::vector<std::pair<uint32_t, uint32_t>> peers;
        for (const auto& [order, who] : eligible) {
            if (peers.size() >= PEERS) break;
            if (anonymousName(dossier.sources[who.first].snapshot->name(who.second))) continue;
            peers.push_back(who);
        }
        // Their games, by source.
        std::vector<std::vector<GameId>> games(peers.size());
        for (uint32_t s = 0; s < dossier.sources.size() && !stopped(); ++s) {
            std::unordered_map<uint32_t, std::size_t> wanted;
            for (std::size_t p = 0; p < peers.size(); ++p)
                if (peers[p].first == s) wanted[peers[p].second] = p;
            if (wanted.empty()) continue;
            const auto& snap = *dossier.sources[s].snapshot;
            for (GameId id = 0; id < snap.games(); ++id) {
                if ((id & 0xFFFF) == 0 && stopped()) break;
                if (snap.deleted(id)) continue;
                const auto ids = snap.rowIds(id);
                if (const auto it = wanted.find(side == WHITE_SIDE ? ids.white : ids.black); it != wanted.end())
                    games[it->second].push_back(id);
            }
        }
        // Each one's breadth on as many of their last games with a named opening.
        std::vector<double> values(peers.size(), -1);
        std::atomic<std::size_t> next{0};
        onThreads(static_cast<int>(std::min<std::size_t>(workers, peers.size())), [&](int) {
            for (;;) {
                const auto p = next.fetch_add(1);
                if (p >= peers.size() || stopped()) break;
                const auto& snap = *dossier.sources[peers[p].first].snapshot;
                auto& ids        = games[p];
                std::stable_sort(ids.begin(), ids.end(),
                                 [&](GameId x, GameId y) { return snap.numbers(x).date > snap.numbers(y).date; });
                std::vector<std::string> theirs_codes;
                for (const auto id : ids) {
                    if (theirs_codes.size() >= rep.games) break;
                    const auto row = snap.row(id);
                    if ((row.flags & (GAME_FEN | GAME_CHESS960)) || variantGame(row.flags) || row.plies == 0 ||
                        !comparedSpeed(gameSpeed(row.time_control, row.event, Site::Board)))
                        continue;
                    if (const auto named = openingByPositions(snap, id, *names))
                        theirs_codes.push_back((*names)[*named].eco);
                }
                if (theirs_codes.size() >= rep.games) values[p] = openingsFor(theirs_codes, REPERTOIRE_SHARE);
            }
        });
        Moments m;
        for (const auto v : values)
            if (v >= 0) m.add(v);
        rep.peers = static_cast<uint32_t>(m.n);
        if (m.n == 0) continue;
        rep.base = m.mean();
        if (m.n >= MIN_PEERS) {
            // One player's value against theirs: the t prediction interval.
            const double margin = tQuantile975(m.n - 1) * std::sqrt(m.variance() * (1 + 1 / m.n));
            rep.test            = apartBy(rep.openings, m.mean(), margin);
        }
    }
    if (stopped()) {
        out.cancelled = true;
        return out;
    }

    // The lines first played in the last twelve months, when they played before.
    if (names && ask.today > (1u << 9)) {
        const uint32_t since = ask.today - (1u << 9);   // the same day a year before
        std::map<std::pair<int, int>, uint32_t> first;  // (side, opening): its first date
        bool before = false;
        for (const auto& t : theirs) {
            const auto& g = dossier.games[t.game];
            if (g.numbers.date == 0) continue;
            if (g.numbers.date < since) before = true;
            if (g.opening < 0) continue;
            auto& d = first[{t.side, g.opening}];
            d       = d == 0 ? g.numbers.date : std::min(d, g.numbers.date);
        }
        if (before) {
            uint32_t lines = 0;
            for (const auto& [line, date] : first) lines += date >= since ? 1 : 0;
            out.new_lines.value = lines;
            for (const auto& t : theirs) {
                const auto& g = dossier.games[t.game];
                if (g.numbers.date < since || g.opening < 0) continue;
                ++out.new_lines.games;
                if (first[{t.side, g.opening}] >= since) out.new_lines.shown.push_back(t.game);
            }
        }
    }

    // Their score by the opponents' strength, against FIDE's table.
    constexpr std::array<std::pair<int, int>, 5> BANDS{{{INT_MIN, -2 * BAND_STEP},
                                                        {-2 * BAND_STEP + 1, -BAND_STEP},
                                                        {-BAND_STEP + 1, BAND_STEP - 1},
                                                        {BAND_STEP, 2 * BAND_STEP - 1},
                                                        {2 * BAND_STEP, INT_MAX}}};
    struct Tally {
        Moments points, expected, difference;
    };
    std::array<Tally, 5> tallies{};
    Tally stronger, weaker;
    StyleBand stronger_band, weaker_band;
    stronger_band.low  = BAND_STEP;
    stronger_band.high = INT_MAX;
    weaker_band.low    = INT_MIN;
    weaker_band.high   = -BAND_STEP;
    for (std::size_t b = 0; b < BANDS.size(); ++b) {
        out.bands[b].low  = BANDS[b].first;
        out.bands[b].high = BANDS[b].second;
    }
    for (const auto& t : theirs) {
        const auto& g = dossier.games[t.game];
        const auto p  = g.points();
        const int own = g.ownElo(), opponent = g.opponentElo();
        if (!p || own <= 0 || opponent <= 0) continue;
        const int d           = opponent - own;
        const double expected = fideExpectedScore(own - opponent);
        const auto add        = [&](Tally& tally, StyleBand& band) {
            tally.points.add(*p);
            tally.expected.add(expected);
            tally.difference.add(*p - expected);
            band.score.add(g);
            band.games.push_back(t.game);
        };
        for (std::size_t b = 0; b < BANDS.size(); ++b)
            if (d >= BANDS[b].first && d <= BANDS[b].second) add(tallies[b], out.bands[b]);
        if (d >= BAND_STEP) add(stronger, stronger_band);
        if (d <= -BAND_STEP) add(weaker, weaker_band);
    }
    const auto close = [](const Tally& tally, StyleBand& band) {
        band.points   = tally.points.mean();
        band.expected = tally.expected.mean();
        if (tally.points.n >= COMPARED)
            band.test = meanTest(tally.difference.mean(), tally.difference.variance(), tally.difference.n, 0);
    };
    for (std::size_t b = 0; b < BANDS.size(); ++b) close(tallies[b], out.bands[b]);
    close(stronger, stronger_band);
    close(weaker, weaker_band);
    if (stronger.points.n > 0) out.stronger = std::move(stronger_band);
    if (weaker.points.n > 0) out.weaker = std::move(weaker_band);

    // Their opponents, and their events (each edition, then their names without the years).
    {
        std::map<std::string, StyleNamed> opponents;
        std::map<std::string, StyleNamed> events;
        std::map<std::string, std::set<int>> years;
        std::set<std::pair<std::string, int>> editions;
        for (const auto& t : theirs) {
            const auto& g    = dossier.games[t.game];
            const auto& snap = *dossier.sources[g.source].snapshot;
            const auto shown = snap.shownName(g.opponent);
            if (!anonymousName(shown)) {
                auto& o = opponents[foldText(shown)];
                if (o.name.empty()) o.name = std::string(shown);
                o.score.add(g);
                o.games.push_back(t.game);
            }
            const auto row = snap.row(g.id);
            const std::string event(row.event);
            if (event.empty() || event == "?" || event == "-") continue;
            const int y = static_cast<int>(g.numbers.date >> 9);
            editions.insert({foldText(event), y});
            const auto family = eventFamily(event);
            const auto key    = foldText(family);
            auto& e           = events[key];
            if (e.name.empty()) e.name = family;  // its latest edition's
            e.score.add(g);
            e.games.push_back(t.game);
            years[key].insert(y);
        }
        out.event_count   = static_cast<uint32_t>(editions.size());
        const auto ranked = [](std::map<std::string, StyleNamed>& by) {
            std::vector<StyleNamed> v;
            for (auto& [key, named] : by) v.push_back(std::move(named));
            std::stable_sort(v.begin(), v.end(), [](const StyleNamed& x, const StyleNamed& y) {
                if (x.times != y.times) return x.times > y.times;
                return x.score.games > y.score.games;
            });
            if (v.size() > 8) v.resize(8);
            return v;
        };
        for (auto& [key, e] : events) e.times = static_cast<uint32_t>(years[key].size());
        out.opponents = ranked(opponents);
        out.events    = ranked(events);
    }
    out.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    return out;
}

}  // namespace fcg::study
