#include "query.hpp"

#include "parallel.hpp"
#include "striking.hpp"
#include "themes.hpp"

#include <algorithm>
#include <map>
#include <mutex>
#include <numeric>

namespace fcg::study {

namespace {

// Latin-1's letters U+00C0 to U+00FF without their accents, lower case; 0 for the signs among them.
constexpr char LATIN1[64] = {'a', 'a', 'a', 'a', 'a', 'a', 'a', 'c', 'e', 'e', 'e', 'e', 'i', 'i', 'i', 'i',
                             'd', 'n', 'o', 'o', 'o', 'o', 'o', 0,   'o', 'u', 'u', 'u', 'u', 'y', 't', 's',
                             'a', 'a', 'a', 'a', 'a', 'a', 'a', 'c', 'e', 'e', 'e', 'e', 'i', 'i', 'i', 'i',
                             'd', 'n', 'o', 'o', 'o', 'o', 'o', 0,   'o', 'u', 'u', 'u', 'u', 'y', 't', 'y'};

std::vector<std::string> words(std::string_view text) {
    std::vector<std::string> out;
    const auto folded = foldText(text);
    std::size_t at    = 0;
    while (at < folded.size()) {
        auto end = folded.find_first_of(" ,;", at);
        if (end == std::string::npos) end = folded.size();
        if (end > at) out.push_back(folded.substr(at, end - at));
        at = end + 1;
    }
    return out;
}

// Runs f(from, to, part) on parts of [0, n) on `threads` threads at most: a part for every 65536 games.
template <typename F>
void parallel(std::size_t n, int threads, F&& f) {
    forEachPart(n, std::min<std::size_t>(static_cast<std::size_t>(threads), std::max<std::size_t>(1, n / 65536)), f);
}

// The names of a snapshot folded and ranked in alphabetical order, kept while the names and the table of names do not
// change: a later snapshot with the same names reuses them. A name of a player of the table of names is also found by
// the words of the player's name, and ranked as it: the spellings of one player share a rank.
struct NameIndex {
    uint32_t count = 0;
    std::shared_ptr<const PlayerTable> table;
    std::vector<std::string> folded;
    std::vector<uint32_t> rank;
};

std::shared_ptr<const NameIndex> nameIndex(const Snapshot& snapshot) {
    static std::mutex mutex;
    static std::shared_ptr<const NameIndex> cached;
    std::lock_guard lock(mutex);
    if (cached && cached->count == snapshot.names() && cached->table == snapshot.players()) return cached;
    auto index   = std::make_shared<NameIndex>();
    index->count = snapshot.names();
    index->table      = snapshot.players();
    const auto& table = *index->table;
    index->folded.resize(index->count);
    for (uint32_t id = 0; id < index->count; ++id) index->folded[id] = foldText(snapshot.name(id));
    std::vector<std::string> player_folded;
    for (const auto& p : table.players()) player_folded.push_back(foldText(p.name));
    std::vector<int64_t> player(index->count, -1);
    if (!table.players().empty())
        for (uint32_t id = 0; id < index->count; ++id)
            if (const auto p = table.playerOf(id)) player[id] = static_cast<int64_t>(*p);
    const auto key = [&](uint32_t id) -> const std::string& {
        return player[id] >= 0 ? player_folded[static_cast<std::size_t>(player[id])] : index->folded[id];
    };
    std::vector<uint32_t> order(index->count);
    std::iota(order.begin(), order.end(), 0u);
    std::sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) {
        if (key(a) != key(b)) return key(a) < key(b);
        if (player[a] != player[b]) return player[a] < player[b];
        return snapshot.name(a) < snapshot.name(b);
    });
    index->rank.resize(index->count);
    uint32_t rank = 0;
    for (uint32_t r = 0; r < index->count; ++r) {
        const auto id = order[r];
        // One rank for a player's spellings, which follow one another.
        if (r > 0 && player[id] >= 0 && player[order[r - 1]] == player[id])
            index->rank[id] = index->rank[order[r - 1]];
        else
            index->rank[id] = rank++;
    }
    for (uint32_t id = 0; id < index->count; ++id)
        if (player[id] >= 0) index->folded[id] += "\n" + player_folded[static_cast<std::size_t>(player[id])];
    cached = index;
    return index;
}

// The bits of the words a name holds: bit i for word i.
std::vector<uint32_t> wordBits(const NameIndex& names, const std::vector<std::string>& list) {
    std::vector<uint32_t> bits;
    if (list.empty()) return bits;
    bits.resize(names.count);
    for (uint32_t id = 0; id < names.count; ++id) {
        uint32_t b = 0;
        for (std::size_t w = 0; w < list.size() && w < 32; ++w) {
            if (names.folded[id].find(list[w]) != std::string::npos) b |= 1u << w;
        }
        bits[id] = b;
    }
    return bits;
}

// A stable sort of (key, id) by key: four passes of one byte.
void radixSort(std::vector<std::pair<uint32_t, GameId>>& items) {
    std::vector<std::pair<uint32_t, GameId>> other(items.size());
    for (int shift = 0; shift < 32; shift += 8) {
        std::array<std::size_t, 257> count{};
        for (const auto& item : items) ++count[((item.first >> shift) & 0xFF) + 1];
        if (count[1] == items.size() && shift > 0) continue;  // every key alike in this byte
        for (std::size_t b = 1; b < count.size(); ++b) count[b] += count[b - 1];
        for (const auto& item : items) other[count[(item.first >> shift) & 0xFF]++] = item;
        items.swap(other);
    }
}

}  // namespace

std::string foldText(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c < 0x80) {
            out += static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        } else if (c == 0xC3 && i + 1 < text.size()) {
            const auto next = static_cast<unsigned char>(text[i + 1]);
            if (next >= 0x80 && next <= 0xBF && LATIN1[next - 0x80]) {
                out += LATIN1[next - 0x80];
                ++i;
                continue;
            }
            out += static_cast<char>(c);
        } else {
            out += static_cast<char>(c);
        }
    }
    return out;
}

bool Filter::empty() const noexcept {
    return words.empty() && white.empty() && black.empty() && player.empty() && date_from == 0 && date_to == 0 &&
           elo_min == 0 && eco_from == 0 && eco_to == 0 && result == 0 && !annotated && !damaged && annotator.empty() &&
           round.empty() && plies_min == 0 && plies_max == 0 && elo_average == 0 && upset == 0 && !variant &&
           theme < 0 && own_theme == 0;
}

View makeView(const std::shared_ptr<const Snapshot>& snapshot, const Filter& filter, SortBy sort, bool descending,
              int threads, const std::atomic<bool>* cancel) {
    View view;
    view.snapshot  = snapshot;
    threads        = threadCount(threads);
    const auto n   = static_cast<std::size_t>(snapshot->games());
    const auto all = words(filter.words), white = words(filter.white), black = words(filter.black),
               player = words(filter.player), annotator = words(filter.annotator), round = words(filter.round);
    const bool names_needed = !all.empty() || !white.empty() || !black.empty() || !player.empty() ||
                              (sort >= SortBy::White && sort <= SortBy::Round);
    const auto names        = names_needed ? nameIndex(*snapshot) : nullptr;
    const auto all_bits     = names ? wordBits(*names, all) : std::vector<uint32_t>{};
    const auto white_bits   = names ? wordBits(*names, white) : std::vector<uint32_t>{};
    const auto black_bits   = names ? wordBits(*names, black) : std::vector<uint32_t>{};
    const auto player_bits  = names ? wordBits(*names, player) : std::vector<uint32_t>{};
    const auto full         = [](const std::vector<std::string>& list) {
        const auto k = std::min<std::size_t>(list.size(), 32);
        return k == 32 ? ~0u : (1u << k) - 1;
    };

    // The themes asked for (#162): the found ones of these rules, the games of one of the user's.
    const auto& found        = *snapshot->foundThemes();
    const bool themes_hold   = found.rules == THEME_RULES;
    const uint32_t theme_bit = filter.theme >= 0 && filter.theme < static_cast<int>(THEME_COUNT)
                                   ? themeBit(static_cast<Theme>(filter.theme))
                                   : 0;
    const bool theme_sided   = theme_bit && themeSided(static_cast<Theme>(filter.theme));
    std::vector<GameId> own_games;
    if (filter.own_theme)
        if (const auto* t = snapshot->ownThemes()->find(filter.own_theme)) own_games = t->all();

    std::vector<std::vector<GameId>> parts(static_cast<std::size_t>(threads));
    const bool hide_deleted = !filter.with_deleted && snapshot->deletedCount() > 0;
    // The games of a segment that cannot be read are no game to show, the deleted ones shown or not.
    const bool unreadable = !snapshot->unreadable().empty();
    const bool everything = filter.empty() && !hide_deleted && !unreadable;
    parallel(n, threads, [&](std::size_t from, std::size_t to, std::size_t part) {
        auto& out = parts[part];
        if (everything) {
            out.resize(to - from);
            std::iota(out.begin(), out.end(), static_cast<GameId>(from));
            return;
        }
        for (std::size_t id = from; id < to; ++id) {
            if ((id & 0xFFFF) == 0 && cancel && cancel->load(std::memory_order_relaxed)) return;
            if (hide_deleted && snapshot->deleted(id)) continue;
            if (unreadable && !snapshot->readable(id)) continue;
            const auto row = snapshot->numbers(id);
            if (filter.result && row.result != filter.result) continue;
            if (filter.annotated && !(row.flags & GAME_ANNOTATED)) continue;
            if (filter.variant && gameVariant(row.flags) != *filter.variant) continue;
            // Damaged when imported, or found so since (#119).
            if (filter.damaged && !snapshot->damaged(id)) continue;
            if (filter.elo_min && (row.white_elo < filter.elo_min || row.black_elo < filter.elo_min)) continue;
            if ((filter.date_from || filter.date_to) &&
                (row.date == 0 || (filter.date_from && row.date < filter.date_from) ||
                 (filter.date_to && row.date > filter.date_to)))
                continue;
            if ((filter.eco_from || filter.eco_to) && (row.eco == 0 || (filter.eco_from && row.eco < filter.eco_from) ||
                                                       (filter.eco_to && row.eco > filter.eco_to)))
                continue;
            if (filter.plies_min && row.plies < filter.plies_min) continue;
            if (filter.plies_max && row.plies > filter.plies_max) continue;
            // Both ratings known for an average or an upset.
            const bool rated = row.white_elo && row.black_elo;
            if (filter.elo_average && (!rated || (row.white_elo + row.black_elo) / 2 < filter.elo_average)) continue;
            if (filter.upset) {
                const bool white_won = row.result == '1' && row.white_elo + filter.upset <= row.black_elo;
                const bool black_won = row.result == '0' && row.black_elo + filter.upset <= row.white_elo;
                if (!rated || (!white_won && !black_won)) continue;
            }
            if (filter.theme >= 0) {
                const auto kept = themes_hold ? found.of(id) : 0;
                const auto g    = themesOfKept(kept);
                if (!(kept & THEMES_FOUND) || !(g.any() & theme_bit)) continue;
                if (filter.theme_outcome) {
                    const bool w = !theme_sided || (g.white & theme_bit), b = theme_sided && (g.black & theme_bit);
                    const bool won  = (w && row.result == '1') || (b && row.result == '0');
                    const bool lost = (w && row.result == '0') || (b && row.result == '1');
                    if (filter.theme_outcome == 1 ? !won : !lost) continue;
                }
            }
            if (filter.own_theme && !std::binary_search(own_games.begin(), own_games.end(), static_cast<GameId>(id)))
                continue;
            // The annotator and the round, each of their words in it.
            if (!annotator.empty() || !round.empty()) {
                const auto r       = snapshot->row(id);
                const auto has_all = [](std::string_view text, const std::vector<std::string>& list) {
                    const auto folded = foldText(text);
                    return std::all_of(list.begin(), list.end(),
                                       [&](const std::string& w) { return folded.find(w) != std::string::npos; });
                };
                if (!annotator.empty() && !has_all(r.annotator, annotator)) continue;
                if (!round.empty() && !has_all(r.round, round)) continue;
            }
            if (names) {
                const auto ids = snapshot->rowIds(id);
                if (!all.empty() &&
                    (all_bits[ids.white] | all_bits[ids.black] | all_bits[ids.event] | all_bits[ids.site]) != full(all))
                    continue;
                if (!white.empty() && white_bits[ids.white] != full(white)) continue;
                if (!black.empty() && black_bits[ids.black] != full(black)) continue;
                if (!player.empty() && player_bits[ids.white] != full(player) && player_bits[ids.black] != full(player))
                    continue;
            }
            out.push_back(static_cast<GameId>(id));
        }
    });
    if (cancel && cancel->load()) return view;
    std::size_t total = 0;
    for (const auto& p : parts) total += p.size();
    view.ids.reserve(total);
    for (auto& p : parts) view.ids.insert(view.ids.end(), p.begin(), p.end());

    if (sort == SortBy::Number) {
        if (descending) std::reverse(view.ids.begin(), view.ids.end());
        return view;
    }
    std::vector<std::pair<uint32_t, GameId>> items(view.ids.size());
    parallel(view.ids.size(), threads, [&](std::size_t from, std::size_t to, std::size_t) {
        for (std::size_t i = from; i < to; ++i) {
            const auto id = view.ids[i];
            uint32_t key  = 0;
            if (sort >= SortBy::White && sort <= SortBy::Round) {
                const auto ids      = snapshot->rowIds(id);
                const uint32_t name = sort == SortBy::White   ? ids.white
                                      : sort == SortBy::Black ? ids.black
                                      : sort == SortBy::Event ? ids.event
                                      : sort == SortBy::Site  ? ids.site
                                                              : ids.round;
                key                 = names->rank[name];
            } else {
                const auto row = snapshot->numbers(id);
                switch (sort) {
                    case SortBy::Date:
                        key = row.date;
                        break;
                    case SortBy::WhiteElo:
                        key = row.white_elo;
                        break;
                    case SortBy::BlackElo:
                        key = row.black_elo;
                        break;
                    case SortBy::Eco:
                        key = row.eco;
                        break;
                    case SortBy::Plies:
                        key = row.plies;
                        break;
                    case SortBy::Interest:
                        key = static_cast<uint32_t>(interestOf(row));
                        break;
                    default:
                        key = static_cast<unsigned char>(row.result);
                        break;
                }
            }
            // Descending: the keys turned over, the games of one key still in the database's order.
            items[i] = {descending ? ~key : key, id};
        }
    });
    radixSort(items);
    for (std::size_t i = 0; i < items.size(); ++i) view.ids[i] = items[i].second;
    return view;
}

}  // namespace fcg::study
