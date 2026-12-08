#include "earlier_games.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <string_view>

#include <fmt/include/fmt/format.h>
#include <chess.hpp>

#include <study/comment_langs.hpp>
#include <study/comment_links.hpp>
#include <study/game_tree.hpp>
#include <study/merge_games.hpp>
#include <study/result_char.hpp>
#include <study/scan_board.hpp>
#include <study/search.hpp>
#include <study/tree.hpp>

#include "annotate.hpp"

namespace fcg::commentary {

namespace {

constexpr int END = study::TreeMove::END;

// A game of a database at a position: where it is in it, its move from there, its numbers.
struct Seen {
    std::size_t base = 0;
    study::GameId id = 0;
    uint32_t ply     = 0;
    int code         = END;
    study::HeaderNumbers numbers;
};

// The earlier games at a position: those listed, and the numbers of the trees too full to list (every date).
struct Here {
    std::vector<Seen> games;
    std::map<int, uint64_t> unlisted;
    uint64_t unlisted_total = 0;
    bool all_listed         = true;
    std::vector<bool> listed;  // by database: its games are in `games`

    [[nodiscard]] uint64_t reached() const noexcept { return games.size() + unlisted_total; }
    [[nodiscard]] uint64_t played(int code) const {
        uint64_t n = 0;
        for (const auto& g : games) n += g.code == code ? 1 : 0;
        if (const auto it = unlisted.find(code); it != unlisted.end()) n += it->second;
        return n;
    }
};

int meanRating(int white, int black) {
    if (white && black) return (white + black) / 2;
    return white ? white : black;
}

// Whether a game of `date` was played before one of `game`'s, as far as both dates tell.
bool isEarlier(uint32_t date, uint32_t game) {
    const uint32_t gy = game >> 9, ry = date >> 9;
    if (gy == 0 || ry == 0) return true;
    if (ry != gy) return ry < gy;
    const uint32_t gm = (game >> 5) & 15, rm = (date >> 5) & 15;
    if (gm == 0 || rm == 0) return false;
    if (rm != gm) return rm < gm;
    const uint32_t gd = game & 31, rd = date & 31;
    if (gd == 0 || rd == 0) return false;
    return rd < gd;
}

std::string folded(std::string_view s) {
    std::string out;
    for (const char c : s)
        if (c != ' ') out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// A player as the notation names them: the surname of "Surname, First names".
std::string surname(std::string_view name) {
    auto s = name.substr(0, name.find(','));
    while (!s.empty() && s.back() == ' ') s.remove_suffix(1);
    while (!s.empty() && s.front() == ' ') s.remove_prefix(1);
    return s.empty() || s == "?" ? std::string("?") : std::string(s);
}

// The code of the move a game of a database plays at its ply `ply`, the position being `scan`'s.
int codeAt(const study::Snapshot& snap, study::GameId id, uint32_t ply, const study::ScanBoard& scan) {
    const auto m = snap.gameMoves(id);
    if (ply >= m.plies || ply >= m.codes.size() || scan.codeCount() > 256) return END;
    return m.codes[ply];
}

class Walk {
   public:
    Walk(const ReplayGame& game, bool chess960, std::span<const ReferenceBase> bases, const EarlierOptions& options)
        : game_(game), chess960_(chess960), bases_(bases), o_(options) {}

    EarlierFindings run();

   private:
    // A game of the walk's: one of a database (`seen`), or the outer source's.
    struct Pick {
        const Seen* seen    = nullptr;
        const OuterGame* og = nullptr;
        int rating          = 0;
        uint32_t date       = 0;
        [[nodiscard]] explicit operator bool() const noexcept { return seen || og; }
    };

    [[nodiscard]] bool counted(std::size_t base, study::GameId id, const study::HeaderNumbers& n) const;
    // The earlier games at the position `scan` holds: from the trees, the games followed from the position before
    // (`tracked`), or a search where neither tells (`search`).
    [[nodiscard]] Here gather(const study::ScanBoard& scan,
                              const std::vector<std::optional<std::vector<Seen>>>& tracked, bool search) const;
    [[nodiscard]] static bool better(const Pick& a, const Pick& b) {
        if (a.rating != b.rating) return a.rating > b.rating;
        if (a.date != b.date) return a.date > b.date;
        if (a.seen && b.seen)
            return a.seen->base != b.seen->base ? a.seen->base < b.seen->base : a.seen->id < b.seen->id;
        return a.seen != nullptr;
    }
    [[nodiscard]] EarlierGame describe(const Pick& pick) const;
    // Whether the game's move (`code`, `uci`; `played` earlier games) is the one most of them played here, a tie
    // included: every earlier game counted, the databases' listed and not, the outer source's, each move once.
    [[nodiscard]] bool mostPlayed(const Here& here, const std::optional<OuterAnswer>& outer, const chess::Board& board,
                                  const study::ScanBoard& scan, int code, const std::string& uci,
                                  uint64_t played) const;
    // A reference's moves from the position (`board`, `scan`).
    void movesOf(EarlierGame& g, const Pick& pick, const chess::Board& board, const study::ScanBoard& scan) const;

    const ReplayGame& game_;
    bool chess960_;
    std::span<const ReferenceBase> bases_;
    const EarlierOptions& o_;
    mutable std::size_t games_asked_ = 0;                        // the outer source's games asked for their moves
    std::vector<std::pair<std::size_t, study::GameId>> copies_;  // games taken for copies of the game
};

bool Walk::counted(std::size_t base, study::GameId id, const study::HeaderNumbers& n) const {
    for (const auto& [b, i] : o_.itself)
        if (b == base && i == id) return false;
    for (const auto& [b, i] : copies_)
        if (b == base && i == id) return false;
    if (!isEarlier(n.date, o_.date)) return false;
    // A game without a date: a game of the same players and length is a copy of it.
    if ((o_.date >> 9) == 0 && n.plies == game_.moves.size() && !o_.white.empty()) {
        const auto row = bases_[base].snapshot->row(id);
        if (folded(row.white) == folded(o_.white) && folded(row.black) == folded(o_.black)) return false;
    }
    return true;
}

Here Walk::gather(const study::ScanBoard& scan, const std::vector<std::optional<std::vector<Seen>>>& tracked,
                  bool search) const {
    Here here;
    here.listed.assign(bases_.size(), false);
    const auto key = scan.key();
    for (std::size_t b = 0; b < bases_.size(); ++b) {
        const auto& base = bases_[b];
        if (!base.snapshot) continue;
        const auto& snap = *base.snapshot;
        const bool tree  = base.tree && !base.tree->stale(snap);
        const auto add   = [&](study::GameId id, uint32_t ply, int code) {
            const auto n = snap.numbers(id);
            if (counted(b, id, n)) here.games.push_back({b, id, ply, code, n});
        };
        std::optional<study::TreeAnswer> record;
        if (tree) record = base.tree->at(snap, key);
        if (record) {
            if (record->total.games <= LISTED_GAMES) {
                for (const auto& g : base.tree->gamesAt(snap, key)) add(g.id, g.ply, g.code);
                here.listed[b] = true;
            } else {
                here.all_listed = false;
                for (const auto& m : record->moves) here.unlisted[m.code] += m.stats.games;
                here.unlisted_total += record->total.games;
            }
            continue;
        }
        if (b < tracked.size() && tracked[b]) {
            // Past the tree's plies, or a position a single game reaches: the games that came, followed.
            for (const auto& t : *tracked[b])
                here.games.push_back({b, t.id, t.ply, codeAt(snap, t.id, t.ply, scan), t.numbers});
            here.listed[b] = true;
            continue;
        }
        if (!search && tree) continue;
        // A database without a tree, the walk's first position, or a novelty confirmed: every game searched.
        const auto hits = study::searchAll(base.snapshot, study::PositionQuery{scan, {}});
        if (hits.size() > LISTED_GAMES) {
            here.all_listed = false;
            for (const auto& hit : hits) here.unlisted[codeAt(snap, hit.id, hit.ply, scan)] += 1;
            here.unlisted_total += hits.size();
            continue;
        }
        for (const auto& hit : hits) add(hit.id, hit.ply, codeAt(snap, hit.id, hit.ply, scan));
        here.listed[b] = true;
    }
    return here;
}

bool Walk::mostPlayed(const Here& here, const std::optional<OuterAnswer>& outer, const chess::Board& board,
                      const study::ScanBoard& scan, int code, const std::string& uci, uint64_t played) const {
    std::map<int, uint64_t> by_code;
    for (const auto& g : here.games)
        if (g.code != END && g.code != code) ++by_code[g.code];
    for (const auto& [c, n] : here.unlisted)
        if (c != END && c != code) by_code[c] += n;
    // By move across the sources: a move of the databases and of the outer source is one move.
    std::map<std::string, uint64_t> by_move;
    for (const auto& [c, n] : by_code)
        if (const auto move = study::moveOfCode(board, scan, c)) by_move[chess::uci::moveToUci(*move, chess960_)] += n;
    if (outer)
        for (const auto& [m, n] : outer->moves)
            if (m != uci && !m.empty()) by_move[m] += n;
    return std::none_of(by_move.begin(), by_move.end(), [&](const auto& m) { return m.second > played; });
}

EarlierGame Walk::describe(const Pick& pick) const {
    EarlierGame g;
    g.rating = pick.rating;
    if (pick.og) {
        const auto& og = *pick.og;
        g.outer_id     = og.id;
        g.white        = surname(og.white);
        g.black        = surname(og.black);
        g.year         = og.year;
        g.result       = og.result;
        return g;
    }
    const auto& s    = *pick.seen;
    const auto& snap = *bases_[s.base].snapshot;
    const auto row   = snap.row(s.id);
    const auto names = snap.rowIds(s.id);
    g.base           = s.base;
    g.id             = s.id;
    // The players as the database's table of names gives them (#88), as the References tab does.
    g.white     = surname(snap.shownName(names.white));
    g.black     = surname(snap.shownName(names.black));
    g.row_white = std::string(row.white);
    g.row_black = std::string(row.black);
    g.date      = study::dateText(row.date);
    g.round     = std::string(row.round);
    g.year      = static_cast<int>(row.date >> 9);
    g.result    = row.result;
    g.ply       = s.ply;
    return g;
}

void Walk::movesOf(EarlierGame& g, const Pick& pick, const chess::Board& board, const study::ScanBoard& scan) const {
    auto b = board;
    if (pick.og) {
        if (!o_.outer || !o_.outer->moves) return;
        if (o_.asked) o_.asked->fetch_add(1);
        ++games_asked_;
        for (const auto& uci : o_.outer->moves(*pick.og, board.getFen(), o_.plies)) {
            if (g.sans.size() >= o_.plies) break;
            const auto move = chess::uci::uciToMove(b, uci);
            if (move == chess::Move::NO_MOVE) break;
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, b);
            if (std::find(legal.begin(), legal.end(), move) == legal.end()) break;
            g.sans.push_back(moveSan(b, move));
            playMove(b, move);
        }
        return;
    }
    const auto& s    = *pick.seen;
    const auto& snap = *bases_[s.base].snapshot;
    const auto moves = snap.gameMoves(s.id);
    study::Cursor cursor(moves.codes, moves.plies, s.ply);
    auto sc = scan;
    while (g.sans.size() < o_.plies) {
        const int code = cursor.next(sc);
        if (code == study::Cursor::END) break;
        const auto move = study::moveOfCode(b, sc, code);
        if (!move) break;
        g.sans.push_back(moveSan(b, *move));
        sc.play(sc.decode(code));
        playMove(b, *move);
    }
}

EarlierFindings Walk::run() {
    EarlierFindings out;
    out.theory_games = o_.book_games;
    const auto n = game_.moves.size();
    auto board   = boardAt(game_, chess960_, 0);
    study::ScanBoard scan;
    if (!scan.set(board)) return out;
    std::vector<std::optional<std::vector<Seen>>> tracked(bases_.size());
    std::optional<Here> pending;  // the next position's games, gathered when a novelty turned out a transposition
    uint64_t local_limit = LISTED_GAMES, outer_limit = LISTED_GAMES;
    bool outer_on = o_.outer && o_.outer->at;
    // The game followed (Followed): its database's game and where it is, or the outer source's.
    struct Current {
        Pick pick;
        Seen seen;
        OuterGame og;
        EarlierGame info;
    };
    std::optional<Current> cur;
    const auto soFar = [&](std::size_t ply) {
        if (!cur) return;
        out.notes.push_back({EarlierNote::Kind::SoFar, ply, cur->info});
        cur.reset();
    };
    const auto cancelled = [&] { return o_.cancel && o_.cancel->load(); };

    for (std::size_t i = 0; i <= n; ++i) {
        if (cancelled()) {
            out.cancelled = true;
            break;
        }
        out.walked = i + 1;
        if (o_.walked) o_.walked->store(i + 1);
        Here here = pending ? std::move(*pending) : gather(scan, tracked, i == 0);
        pending.reset();
        std::optional<OuterAnswer> outer;
        if (outer_on) {
            if (o_.asked) o_.asked->fetch_add(1);
            ++out.asked;
            outer = o_.outer->at(board.getFen());
            if (!outer) {
                outer_on         = false;
                out.outer_failed = true;
                out.outer_until  = i;
            } else {
                std::erase_if(outer->games_listed, [&](const OuterGame& g) {
                    const auto date = static_cast<uint32_t>(std::max(g.year, 0)) << 9 |
                                      static_cast<uint32_t>(std::clamp(g.month, 0, 12)) << 5;
                    return !isEarlier(date, o_.date);
                });
            }
        }
        const uint64_t local_reached = here.reached();
        const uint64_t outer_reached = outer ? outer->games : 0;
        if (local_reached + outer_reached == 0) {
            // No earlier game came here: the move before was new to them.
            if (i > 0 && !out.novelty) {
                out.novelty    = i - 1;
                out.book_plies = std::min(out.book_plies, i - 1);
            }
            break;
        }
        if (i == 0) {
            out.reached = true;
            if (o_.common_share > 0) {
                local_limit = std::min<uint64_t>(LISTED_GAMES, std::max<uint64_t>(local_reached / o_.common_share, 1));
                outer_limit = std::min<uint64_t>(LISTED_GAMES, std::max<uint64_t>(outer_reached / o_.common_share, 1));
            }
        }
        // The games a reference may be taken from here: not too common a position, all of a database's listed.
        const bool local_listed = here.all_listed && local_reached <= local_limit;
        const bool outer_listed = outer && outer_reached <= outer_limit;
        // Every game listed here (`all`), and those a reference may be taken from (`picks`).
        std::vector<Pick> all, picks;
        for (const auto& g : here.games) {
            all.push_back({&g, nullptr, meanRating(g.numbers.white_elo, g.numbers.black_elo), g.numbers.date});
            if (local_listed) picks.push_back(all.back());
        }
        if (outer)
            for (const auto& g : outer->games_listed) {
                all.push_back({nullptr, &g, g.rating,
                               static_cast<uint32_t>(std::max(g.year, 0)) << 9 |
                                   static_cast<uint32_t>(std::clamp(g.month, 0, 12)) << 5});
                if (outer_listed) picks.push_back(all.back());
            }
        const auto listed = local_listed || outer_listed;
        if (i == n) {
            // The game's last position: earlier games played it all.
            out.to_end = true;
            out.at_end = local_reached + outer_reached;
            if (cur) soFar(n);
            break;
        }
        const auto& played_move = game_.moves[i];
        const auto coded        = scan.parseSan(played_move.san);
        if (!coded) break;
        const int code        = scan.encode(*coded);
        const std::string uci = chess::uci::moveToUci(played_move.move, chess960_);
        const auto plays      = [&](const Pick& p) { return p.seen ? p.seen->code == code : p.og->uci == uci; };
        const auto hasMove    = [&](const Pick& p) { return p.seen ? p.seen->code != END : !p.og->uci.empty(); };
        uint64_t played       = here.played(code);
        if (outer)
            for (const auto& [m, games] : outer->moves)
                if (m == uci) played += games;
        // A single game of the game's year that played the move: another copy of the game (theoryOf's rule).
        if (played == 1 && (o_.date >> 9) != 0) {
            const auto it = std::find_if(here.games.begin(), here.games.end(), [&](const Seen& g) {
                return g.code == code && (g.numbers.date >> 9) == (o_.date >> 9);
            });
            if (it != here.games.end()) {
                const auto copy = *it;
                copies_.emplace_back(copy.base, copy.id);
                const auto isCopy = [&](const Pick& p) {
                    return p.seen && p.seen->id == copy.id && p.seen->base == copy.base;
                };
                std::erase_if(picks, isCopy);
                std::erase_if(all, isCopy);
                played = 0;
            }
        }
        if (played >= o_.book_games) {
            out.book_plies = i + 1;
            out.book_games = played;
        }
        if (!listed) ++out.skipped;

        // The game followed so far (Followed): does it play the game's move?
        if (o_.mode == EarlierMode::Followed && cur) {
            bool on = false;
            if (cur->pick.seen) {
                const auto& snap = *bases_[cur->seen.base].snapshot;
                on               = codeAt(snap, cur->seen.id, cur->seen.ply, scan) == code;
                if (on) cur->seen.ply += 1;
            } else if (outer) {
                on = std::any_of(outer->games_listed.begin(), outer->games_listed.end(),
                                 [&](const OuterGame& g) { return g.id == cur->og.id && g.uci == uci; });
            }
            if (!on) soFar(i);
        }

        // Where it goes: a novelty, unless earlier games reached the next position by other moves.
        bool novelty = false;
        if (played == 0) {
            auto next_board = board;
            auto next_scan  = scan;
            playMove(next_board, played_move.move);
            next_scan.play(*coded);
            std::vector<std::optional<std::vector<Seen>>> none(bases_.size());
            auto next = gather(next_scan, none, o_.confirm);
            if (next.reached() > 0) {
                pending = std::move(next);
            } else {
                novelty     = true;
                out.novelty = i;
            }
        }

        if (o_.mode == EarlierMode::Departures) {
            if (novelty) {
                // The last game known here, whatever its strength: the newest that went on from the position.
                Pick newest;
                for (const auto& p : all)
                    if (hasMove(p) && (!newest || p.date > newest.date || (p.date == newest.date && better(p, newest))))
                        newest = p;
                if (newest) {
                    auto g = describe(newest);
                    movesOf(g, newest, board, scan);
                    if (!g.sans.empty()) out.notes.push_back({EarlierNote::Kind::LastKnown, i, std::move(g)});
                }
            } else if (listed && !mostPlayed(here, outer, board, scan, code, uci, played)) {
                // The game took a road fewer earlier games took: the strongest game of another one shows it.
                Pick strongest;
                for (const auto& p : picks)
                    if (hasMove(p) && !plays(p) && (!strongest || better(p, strongest))) strongest = p;
                if (strongest && (o_.rating == 0 || strongest.rating > o_.rating)) {
                    auto g = describe(strongest);
                    movesOf(g, strongest, board, scan);
                    if (!g.sans.empty()) out.notes.push_back({EarlierNote::Kind::Departure, i, std::move(g)});
                }
            }
        } else if (!cur && listed && !novelty) {
            // The strongest of those that play the game's move, followed from here.
            Pick strongest;
            for (const auto& p : picks)
                if (plays(p) && (!strongest || better(p, strongest))) strongest = p;
            if (strongest) {
                Current c;
                c.pick = strongest;
                if (strongest.seen) {
                    c.seen = *strongest.seen;
                    c.seen.ply += 1;
                } else {
                    c.og = *strongest.og;
                }
                c.info         = describe(strongest);
                cur            = std::move(c);
                cur->pick.seen = strongest.seen ? &cur->seen : nullptr;
                cur->pick.og   = strongest.og ? &cur->og : nullptr;
            }
        }
        if (novelty) {
            if (cur) soFar(i);
            break;
        }

        // The next position, and the games of each database that go there.
        for (std::size_t b = 0; b < bases_.size(); ++b) {
            if (pending || !here.listed[b]) {
                tracked[b].reset();
                continue;
            }
            std::vector<Seen> next;
            for (const auto& g : here.games)
                if (g.base == b && g.code == code) next.push_back({b, g.id, g.ply + 1, END, g.numbers});
            tracked[b] = std::move(next);
        }
        if (pending) {
            // The game left the earlier games' moves, not their positions: the one followed stops there.
            if (cur) soFar(i);
        }
        playMove(board, played_move.move);
        scan.play(*coded);
    }
    out.asked += games_asked_;
    return out;
}

void addWords(std::string& untagged, LangTexts& langs, const std::string& text, const std::string& lang) {
    if (text.empty() || untagged.find(text) != std::string::npos) return;
    if (!lang.empty() && !langs.empty()) {
        for (const auto& l : langs)
            if (l.lang == lang && l.text.find(text) != std::string::npos) return;
        study::addLangText(langs, lang, text);
        return;
    }
    untagged += (untagged.empty() ? "" : " ") + text;
}

bool says(const std::string& untagged, const LangTexts& langs, const std::string& text) {
    return study::allText(untagged, langs).find(text) != std::string::npos;
}

std::string pattern(const std::string& p, const std::string& value) {
    try {
        return fmt::format(fmt::runtime(p), value);
    } catch (...) {
        return p + " " + value;
    }
}

}  // namespace

EarlierFindings findEarlierGames(const ReplayGame& game, bool chess960, std::span<const ReferenceBase> bases,
                                 const EarlierOptions& options) {
    return Walk(game, chess960, bases, options).run();
}

std::string earlierLabel(const EarlierGame& g) {
    // Written as the games merged into one name theirs (#189); a game without players nor year still named.
    if (auto out = study::gameLabel(g.white, g.black, g.year, g.result); !out.empty()) return out;
    return g.result == '*' ? std::string("? – ?") : "? – ?, " + study::shownResult(g.result);
}

std::string numberedMove(const ReplayGame& game, bool chess960, std::size_t ply) {
    if (ply >= game.moves.size()) return {};
    const auto at = boardAt(game, chess960, static_cast<int>(ply));
    return fmt::format("{}{}{}", at.fullMoveNumber(), at.sideToMove() == chess::Color::WHITE ? "." : "…",
                       game.moves[ply].san);
}

EarlierWritten writeEarlierGames(GameTree& tree, bool chess960, const EarlierFindings& f, const EarlierWords& w) {
    EarlierWritten out;
    out.written.assign(f.notes.size(), false);
    auto& main = tree.main;
    if (f.novelty && *f.novelty < main.moves.size()) {
        auto& nags = main.moves[*f.novelty].notes.nags;
        if (std::find(nags.begin(), nags.end(), NAG_NOVELTY) == nags.end()) {
            toggleNag(nags, NAG_NOVELTY);
            out.novelty = true;
        }
    }
    for (std::size_t k = 0; k < f.notes.size(); ++k) {
        const auto& note = f.notes[k];
        const auto& g    = note.game;
        const auto label = earlierLabel(g);
        std::optional<std::string> link;
        if (g.base) {
            study::GameLink l;
            l.label    = label;
            l.database = *g.base < w.bases.size() ? w.bases[*g.base] : std::string();
            l.number   = g.id;
            l.white    = g.row_white;
            l.black    = g.row_black;
            l.date     = g.date;
            l.round    = g.round;
            l.ply      = static_cast<int>(g.ply);
            link       = study::gameLinkCommand(l);
        }
        if (note.kind == EarlierNote::Kind::SoFar) {
            if (note.ply == 0 || note.ply > main.moves.size()) continue;
            auto& notes      = main.moves[note.ply - 1].notes;
            const auto words = pattern(w.so_far, label);
            if (says(notes.after, notes.after_langs, words)) {
                ++out.already;
                continue;
            }
            addWords(notes.after, notes.after_langs, words, w.language);
            if (link) notes.commands.push_back(*link);
            ++out.comments;
            out.written[k] = true;
            continue;
        }
        if (g.sans.empty() || note.ply >= main.moves.size()) continue;
        // A variation there that plays the same first move already: left as it is.
        const bool there = std::any_of(tree.variations.begin(), tree.variations.end(), [&](const Variation& v) {
            return v.parent == -1 && v.from == static_cast<int>(note.ply) && !v.moves.empty() &&
                   v.moves.front().san == g.sans.front();
        });
        if (there) {
            ++out.already;
            continue;
        }
        Variation v;
        v.parent   = -1;
        v.from     = static_cast<int>(note.ply);
        auto board = boardAt(main, chess960, static_cast<int>(note.ply));
        for (const auto& san : g.sans) {
            chess::Move move = chess::Move::NO_MOVE;
            try {
                move = san == NULL_MOVE_SAN ? chess::Move(chess::Move::NULL_MOVE) : chess::uci::parseSan(board, san);
            } catch (const std::exception&) {
                break;
            }
            if (move == chess::Move::NO_MOVE) break;
            ReplayMove m;
            m.san   = san;
            m.move  = move;
            m.mover = board.sideToMove();
            playMove(board, move);
            v.moves.push_back(std::move(m));
        }
        if (v.moves.empty()) continue;
        // Its game named at its end, a new comment: plain, as no language is marked there (#190).
        auto& last = v.moves.back().notes;
        last.after = note.kind == EarlierNote::Kind::LastKnown ? pattern(w.last_known, label) : label;
        if (link) last.commands.push_back(*link);
        tree.variations.push_back(std::move(v));
        ++out.references;
        out.written[k] = true;
    }
    if (!w.head.empty() && !says(main.pre_comment, main.pre_langs, w.head)) {
        addWords(main.pre_comment, main.pre_langs, w.head, w.language);
        out.head = true;
    }
    return out;
}

}  // namespace fcg::commentary
