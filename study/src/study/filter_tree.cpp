#include "filter_tree.hpp"

#include <algorithm>
#include <mutex>
#include <set>

#include "parallel.hpp"
#include "signature.hpp"

namespace fcg::study {

namespace {

bool samePosition(const ScanBoard& a, const ScanBoard& b) noexcept {
    if (a.key() != b.key() || a.sideToMove() != b.sideToMove()) return false;
    for (int side = 0; side < 2; ++side)
        for (int kind = PAWN; kind <= KING; ++kind)
            if (a.pieces(side, kind) != b.pieces(side, kind)) return false;
    return true;
}

// What one thread found.
struct Part {
    std::map<int, FilterTreeMove> moves;
    std::map<std::vector<int>, FilterTreeOrder> orders;
    uint64_t games = 0;
};

// The years of the tree (those known), in order.
std::vector<uint16_t> yearsOf(const FilterTree& tree, int band) {
    std::set<uint16_t> years;
    for (const auto& m : tree.moves)
        for (const auto& [year, stats] : m.byYear(band))
            if (year && stats.games) years.insert(year);
    return {years.begin(), years.end()};
}

uint64_t gamesIn(const FilterTreeMove& m, int band, uint16_t from, uint16_t to) {
    uint64_t n = 0;
    for (const auto& [year, stats] : m.byYear(band))
        if (year >= from && year <= to) n += stats.games;
    return n;
}

}  // namespace

int ratingBand(const HeaderNumbers& game) noexcept {
    if (!game.white_elo || !game.black_elo) return 4;
    const int average = (game.white_elo + game.black_elo) / 2;
    return average < 2200 ? 0 : average < 2400 ? 1 : average < 2600 ? 2 : 3;
}

TreeStats FilterTreeMove::stats(int band) const {
    TreeStats out;
    for (int b = 0; b < RATING_BANDS; ++b) {
        if (band >= 0 && b != band) continue;
        for (const auto& [year, s] : years[static_cast<std::size_t>(b)]) out.add(s);
    }
    return out;
}

std::map<uint16_t, TreeStats> FilterTreeMove::byYear(int band) const {
    std::map<uint16_t, TreeStats> out;
    for (int b = 0; b < RATING_BANDS; ++b) {
        if (band >= 0 && b != band) continue;
        for (const auto& [year, s] : years[static_cast<std::size_t>(b)]) out[year].add(s);
    }
    return out;
}

FilterTree filterTree(const Snapshot& snap, std::span<const GameId> ids, const ScanBoard& position, int threads,
                      const std::atomic<bool>* cancel, std::atomic<uint64_t>* done) {
    const auto n = ids.size();
    const auto count =
        std::min<std::size_t>(static_cast<std::size_t>(threadCount(threads)), std::max<std::size_t>(1, n / 4096));
    std::vector<Part> parts(count);
    forEachPart(n, count, [&](std::size_t from, std::size_t to, std::size_t index) {
        auto& part = parts[index];
        std::vector<int> codes;
        for (std::size_t i = from; i < to; ++i) {
            if ((i & 0x3FF) == 0 && cancel && cancel->load(std::memory_order_relaxed)) return;
            if (done && (i & 0xFF) == 0xFF) done->fetch_add(256, std::memory_order_relaxed);
            const auto id = ids[i];
            if (snap.deleted(id)) continue;
            const auto m   = snap.gameMoves(id);
            uint32_t first = 0, last = m.plies;
            if (const auto signature = snap.signature(id)) {
                const auto window = plyWindow(*signature, m.plies, position);
                if (!window) continue;
                first = window->from;
                last  = std::min(window->to, m.plies);
            }
            ScanBoard board;
            if (!startOf(snap, id, m.flags, board)) continue;
            Cursor cursor(m.codes, m.plies);
            codes.clear();
            for (uint32_t ply = 0;; ++ply) {
                const int code = cursor.next(board);
                if (ply >= first && samePosition(board, position)) {
                    const auto numbers = snap.numbers(id);
                    auto& move         = part.moves[code];
                    move.code          = code;
                    move.years[static_cast<std::size_t>(ratingBand(numbers))][static_cast<uint16_t>(numbers.date >> 9)]
                        .add(numbers);
                    auto& order = part.orders[codes];
                    if (order.games++ == 0) {
                        order.codes = codes;
                        order.game  = id;
                        order.ply   = ply;
                    }
                    ++part.games;
                    break;
                }
                if (ply >= last || code == Cursor::END) break;
                codes.push_back(code);
                board.play(board.decode(code));
            }
        }
    });
    // The parts together.
    FilterTree tree;
    std::map<int, FilterTreeMove> moves;
    std::map<std::vector<int>, FilterTreeOrder> orders;
    for (auto& part : parts) {
        tree.games += part.games;
        for (auto& [code, m] : part.moves) {
            auto& into = moves[code];
            into.code  = code;
            for (int b = 0; b < RATING_BANDS; ++b)
                for (const auto& [year, s] : m.years[static_cast<std::size_t>(b)])
                    into.years[static_cast<std::size_t>(b)][year].add(s);
        }
        for (auto& [codes, o] : part.orders) {
            auto& into = orders[codes];
            if (into.games == 0) {
                into.codes = o.codes;
                into.game  = o.game;
                into.ply   = o.ply;
            }
            into.games += o.games;
        }
    }
    for (auto& [code, m] : moves) tree.moves.push_back(std::move(m));
    std::stable_sort(tree.moves.begin(), tree.moves.end(), [](const FilterTreeMove& a, const FilterTreeMove& b) {
        if ((a.code == TreeMove::END) != (b.code == TreeMove::END)) return b.code == TreeMove::END;
        return a.stats().games > b.stats().games;
    });
    for (auto& [codes, o] : orders) tree.orders.push_back(std::move(o));
    std::stable_sort(tree.orders.begin(), tree.orders.end(),
                     [](const FilterTreeOrder& a, const FilterTreeOrder& b) { return a.games > b.games; });
    if (tree.orders.size() > 8) tree.orders.resize(8);
    return tree;
}

Trend trendOf(const FilterTree& tree, std::size_t move, int band) {
    if (move >= tree.moves.size()) return Trend::Unknown;
    const auto years = yearsOf(tree, band);
    if (years.size() < 6 || tree.moves[move].stats(band).games < 20) return Trend::Unknown;
    const std::size_t third = years.size() / 3;
    const auto share        = [&](uint16_t from, uint16_t to) {
        uint64_t all = 0;
        for (const auto& m : tree.moves) all += gamesIn(m, band, from, to);
        return all ? static_cast<double>(gamesIn(tree.moves[move], band, from, to)) / static_cast<double>(all) : 0.0;
    };
    const double early = share(years.front(), years[third - 1]);
    const double late  = share(years[years.size() - third], years.back());
    if (late >= early * 1.5 && late > 0) return Trend::Rising;
    if (late <= early * (2.0 / 3.0)) return Trend::Fading;
    return Trend::Steady;
}

std::optional<MainLineChange> mainLineChange(const FilterTree& tree, bool white_to_move, int band) {
    const auto years = yearsOf(tree, band);
    if (years.size() < 4 || tree.moves.size() < 2) return std::nullopt;
    const std::size_t third = std::max<std::size_t>(1, years.size() / 3);
    const uint16_t recent   = years[years.size() - third];
    const auto leader       = [&](uint16_t from, uint16_t to, uint64_t& games) {
        std::size_t best = 0;
        games            = 0;
        for (std::size_t i = 0; i < tree.moves.size(); ++i) {
            if (tree.moves[i].code == TreeMove::END) continue;
            const auto n = gamesIn(tree.moves[i], band, from, to);
            if (n > games) {
                games = n;
                best  = i;
            }
        }
        return best;
    };
    uint64_t early_games = 0, late_games = 0;
    const auto old_move = leader(years.front(), static_cast<uint16_t>(recent - 1), early_games);
    const auto new_move = leader(recent, years.back(), late_games);
    if (old_move == new_move || early_games < 10 || late_games < 10) return std::nullopt;
    MainLineChange change;
    change.old_move = old_move;
    change.new_move = new_move;
    // The last year the old move was played more than the new one.
    const auto old_years = tree.moves[old_move].byYear(band), new_years = tree.moves[new_move].byYear(band);
    for (const auto year : years) {
        const auto o = old_years.count(year) ? old_years.at(year).games : 0;
        const auto n = new_years.count(year) ? new_years.at(year).games : 0;
        if (o > n) change.until = year;
    }
    // What each scored since.
    const auto score = [&](const std::map<uint16_t, TreeStats>& by_year) {
        TreeStats s;
        for (const auto& [year, stats] : by_year)
            if (year > change.until) s.add(stats);
        const auto decided = s.white + s.draws + s.black;
        if (!decided) return 0.0;
        return (static_cast<double>(white_to_move ? s.white : s.black) + s.draws / 2.0) / static_cast<double>(decided);
    };
    change.old_score = score(old_years);
    change.new_score = score(new_years);
    return change;
}

}  // namespace fcg::study
