#include "merge_games.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <map>
#include <sstream>

#include <chess.hpp>

#include "comment_langs.hpp"
#include "game_tree.hpp"
#include "nags.hpp"
#include "result_char.hpp"
#include "store.hpp"

namespace fcg::study {

namespace {

std::string trimmed(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return std::string(s);
}

std::string folded(std::string_view s) {
    std::string out;
    for (const char c : s)
        if (c != ' ') out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// A start position as two games are compared by: its placement, side to move and castling rights.
std::string startKey(const ReplayGame& game) {
    std::istringstream in(game.start_fen.empty() ? std::string(chess::constants::STARTPOS) : game.start_fen);
    std::string placement, side, castling;
    in >> placement >> side >> castling;
    return placement + ' ' + side + ' ' + castling;
}

bool knownText(std::string_view s) { return !s.empty() && s != "?" && s != "-" && s.find('?') == std::string::npos; }

// The variation the game's line `line` comes from at the game's moves: the first from of its chain.
int rootFrom(const GameTree& tree, int line) {
    int from = 0;
    for (int l = line; l >= 0 && l < static_cast<int>(tree.variations.size());
         l     = tree.variations[static_cast<std::size_t>(l)].parent)
        from = tree.variations[static_cast<std::size_t>(l)].from;
    return from;
}

int depthOf(const GameTree& tree, int line) {
    int depth = 0;
    for (int l = line; l >= 0 && l < static_cast<int>(tree.variations.size());
         l     = tree.variations[static_cast<std::size_t>(l)].parent)
        ++depth;
    return depth;
}

// The game's name, or "…", after the last move added; joined to a comment the move has.
void endComment(MoveNotes& notes, const std::string& label, bool cut) {
    const std::string text = cut ? (label.empty() ? std::string("…") : "… " + label) : label;
    if (text.empty()) return;
    if (trimmed(notes.after).empty())
        notes.after = text;
    else if (notes.after.find(text) == std::string::npos)
        notes.after = trimmed(notes.after) + ' ' + text;
}

class Merger {
   public:
    Merger(const GameTree& base, const MergeOptions& options) : options_(options) {
        r_.tree       = base;
        r_.base_lines = base.variations.size();
        made_by_.assign(base.variations.size(), -1);
        for (std::size_t v = 0; v < base.variations.size(); ++v)
            children_[{base.variations[v].parent, base.variations[v].from}].push_back(static_cast<int>(v));
        base_main_ = base.main;
    }

    MergeResult run(std::span<const GameTree> others) {
        int copies = 1;
        for (std::size_t gi = 0; gi < others.size(); ++gi) {
            if (options_.cancel && options_.cancel->load()) {
                r_.cancelled = true;
                break;
            }
            const auto& g = others[gi];
            MergedGame mg;
            mg.label = gameLabel(g.main);
            if (!sameStart(base_main_, g.main)) {
                mg.outcome = MergeOutcome::OtherStart;
                ++r_.other_start;
            } else {
                mg.copy = isCopyOf(base_main_, g.main);
                if (mg.copy) {
                    ++copies;
                    mg.annotator = gi < options_.annotators.size() ? options_.annotators[gi] : std::string();
                    if (mg.annotator.empty()) mg.annotator = g.main.header("Annotator");
                    if (mg.annotator.empty()) mg.annotator = "Copy " + std::to_string(copies);
                }
                merge(g, static_cast<int>(gi), mg);
                if (mg.moves == 0 && mg.comments + mg.symbols + mg.marks == 0) ++r_.nothing;
            }
            r_.comments += mg.comments;
            r_.symbols += mg.symbols;
            r_.marks += mg.marks;
            r_.games.push_back(std::move(mg));
            if (options_.done) options_.done->store(gi + 1);
        }
        // What the result holds more, counted in it.
        for (std::size_t v = r_.base_lines; v < r_.tree.variations.size(); ++v) {
            const auto& var = r_.tree.variations[v];
            (var.parent < 0 ? r_.variations : r_.sub_variations) += 1;
            r_.moves += var.moves.size();
        }
        for (const auto& [line, before] : r_.extended) {
            const auto& moves =
                line < 0 ? r_.tree.main.moves : r_.tree.variations[static_cast<std::size_t>(line)].moves;
            const int start = line < 0 ? 0 : r_.tree.variations[static_cast<std::size_t>(line)].from;
            r_.moves += static_cast<std::size_t>(std::max(0, start + static_cast<int>(moves.size()) - before));
        }
        std::sort(r_.noted.begin(), r_.noted.end());
        r_.noted.erase(std::unique(r_.noted.begin(), r_.noted.end()), r_.noted.end());
        return std::move(r_);
    }

   private:
    struct Followed {
        int line      = -1;
        int ply       = 0;
        std::size_t k = 0;      // the moves followed
        bool at_end   = false;  // the line ends there (the game goes on after it)
    };

    std::vector<ReplayMove>& movesOf(int line) {
        return line < 0 ? r_.tree.main.moves : r_.tree.variations[static_cast<std::size_t>(line)].moves;
    }
    int startOf(int line) const { return line < 0 ? 0 : r_.tree.variations[static_cast<std::size_t>(line)].from; }

    // `moves` (a line from the start) followed through the tree, the line's own move first, then the variations
    // there; `matched` told of each move found (its line, its index there, its index in `moves`).
    template <typename F>
    Followed follow(const std::vector<ReplayMove>& moves, F&& matched) {
        Followed f;
        while (f.k < moves.size()) {
            const auto& own = movesOf(f.line);
            const auto i    = static_cast<std::size_t>(f.ply - startOf(f.line));
            if (i >= own.size()) {
                f.at_end = true;
                break;
            }
            if (own[i].move == moves[f.k].move) {
                matched(f.line, i, f.k);
                ++f.ply;
                ++f.k;
                continue;
            }
            int found = -1;
            if (const auto it = children_.find({f.line, f.ply}); it != children_.end())
                for (const int v : it->second) {
                    const auto& vm = r_.tree.variations[static_cast<std::size_t>(v)].moves;
                    if (!vm.empty() && vm.front().move == moves[f.k].move) {
                        found = v;
                        break;
                    }
                }
            if (found < 0) break;
            f.line = found;
            matched(f.line, 0, f.k);
            ++f.ply;
            ++f.k;
        }
        return f;
    }

    int addLine(int parent, int from, std::vector<ReplayMove> moves, int game) {
        Variation v;
        v.parent = parent;
        v.from   = from;
        v.moves  = std::move(moves);
        r_.tree.variations.push_back(std::move(v));
        const int index = static_cast<int>(r_.tree.variations.size()) - 1;
        children_[{parent, from}].push_back(index);
        made_by_.push_back(game);
        return index;
    }

    // `added` put where `f` stopped: after its line's last move, or as a variation there. The line it is in.
    int place(const Followed& f, std::vector<ReplayMove> added, int game, MergedGame& mg) {
        mg.moves += added.size();
        if (f.at_end) {
            if (std::none_of(r_.extended.begin(), r_.extended.end(), [&](const auto& e) { return e.first == f.line; }))
                r_.extended.emplace_back(f.line, f.ply);
            auto& own = movesOf(f.line);
            own.insert(own.end(), std::make_move_iterator(added.begin()), std::make_move_iterator(added.end()));
            return f.line;
        }
        ++mg.lines;
        return addLine(f.line, f.ply, std::move(added), game);
    }

    void noteMatched(int line, std::size_t i, const ReplayMove& from, MergedGame& mg) {
        auto& into        = movesOf(line)[i];
        const auto joined = mergeNotes(into.notes, from.notes, mg.annotator);
        if (!into.clock_ms && from.clock_ms) into.clock_ms = from.clock_ms;
        mg.comments += joined.comments;
        mg.symbols += joined.symbols;
        mg.marks += joined.marks;
        if (joined.comments + joined.symbols + joined.marks > 0)
            r_.noted.emplace_back(line, startOf(line) + static_cast<int>(i) + 1);
    }

    void merge(const GameTree& g, int gi, MergedGame& mg) {
        // A copy's comment before the first move joins the game's.
        if (mg.copy) {
            NotesJoined pre;
            auto& main = r_.tree.main;
            if (joinComment(main.pre_comment, g.main.pre_comment, mg.annotator)) ++pre.comments;
            for (const auto& t : g.main.pre_langs) {
                const auto it = std::find_if(main.pre_langs.begin(), main.pre_langs.end(),
                                             [&](const LangText& l) { return sameLanguage(l.lang, t.lang); });
                if (it == main.pre_langs.end()) {
                    if (!trimmed(t.text).empty()) {
                        main.pre_langs.push_back(t);
                        ++pre.comments;
                    }
                } else if (joinComment(it->text, t.text, mg.annotator)) {
                    ++pre.comments;
                }
            }
            if (pre.comments > 0) r_.noted.emplace_back(-1, 0);
            mg.comments += pre.comments;
        }
        const auto& moves = g.main.moves;
        const auto f      = follow(moves, [&](int line, std::size_t i, std::size_t k) {
            if (mg.copy) noteMatched(line, i, moves[k], mg);
        });
        mg.line           = f.line;
        mg.ply            = f.ply;
        std::size_t end   = moves.size();
        const bool left   = f.k < moves.size();
        if (left) {
            end    = options_.cut > 0 ? std::min(moves.size(), f.k + options_.cut) : moves.size();
            mg.cut = end < moves.size();
            std::vector<ReplayMove> added(moves.begin() + static_cast<std::ptrdiff_t>(f.k),
                                          moves.begin() + static_cast<std::ptrdiff_t>(end));
            endComment(added.back().notes, mg.label, mg.cut);
            mg.added   = place(f, std::move(added), gi, mg);
            mg.outcome = f.at_end     ? MergeOutcome::Extended
                         : f.line < 0 ? MergeOutcome::Variation
                                      : MergeOutcome::SubVariation;
            if (!f.at_end && f.line >= 0 && static_cast<std::size_t>(f.line) < made_by_.size())
                mg.followed = made_by_[static_cast<std::size_t>(f.line)];
        }
        // The game's own variations: a copy's all, merged at their branch points; another game's those that branch
        // from the moves added, as sub-variations. Their parents first.
        std::vector<int> order(g.variations.size());
        for (std::size_t v = 0; v < order.size(); ++v) order[v] = static_cast<int>(v);
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return depthOf(g, a) < depthOf(g, b); });
        for (const int v : order) {
            if (!mg.copy) {
                const int root = rootFrom(g, v);
                if (!left || root <= static_cast<int>(f.k) || root >= static_cast<int>(end)) continue;
            }
            const auto line = lineOf(g, v);
            const auto own_start =
                static_cast<std::size_t>(std::max(0, g.variations[static_cast<std::size_t>(v)].from));
            const auto fv = follow(line.moves, [&](int l, std::size_t i, std::size_t k) {
                if (mg.copy && k >= own_start) noteMatched(l, i, line.moves[k], mg);
            });
            if (fv.k < own_start || fv.k >= line.moves.size()) continue;  // its way there is not in the tree, or it is
            std::vector<ReplayMove> added(line.moves.begin() + static_cast<std::ptrdiff_t>(fv.k), line.moves.end());
            place(fv, std::move(added), -1, mg);
        }
    }

    const MergeOptions& options_;
    MergeResult r_;
    ReplayGame base_main_;
    std::map<std::pair<int, int>, std::vector<int>> children_;  // the variations by the line and position they leave
    std::vector<int> made_by_;  // by variation: the game of this merge that made it as its departure, else -1
};

}  // namespace

MergeResult mergeGames(const GameTree& base, std::span<const GameTree> others, const MergeOptions& options) {
    return Merger(base, options).run(others);
}

std::string playerSurname(std::string_view name) {
    auto s = name.substr(0, name.find(','));
    while (!s.empty() && s.back() == ' ') s.remove_suffix(1);
    while (!s.empty() && s.front() == ' ') s.remove_prefix(1);
    return s.empty() || s == "?" ? std::string("?") : std::string(s);
}

int yearOf(std::string_view date) {
    if (date.size() < 4) return 0;
    int year = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) return 0;
        year = year * 10 + (date[i] - '0');
    }
    return year;
}

std::string gameLabel(std::string_view white, std::string_view black, int year, char result) {
    const auto w = playerSurname(white), b = playerSurname(black);
    if (w == "?" && b == "?" && year <= 0) return {};
    std::string out = w + " – " + b;
    if (year > 0) out += ", " + std::to_string(year);
    if (result != '*') out += ", " + shownResult(result);
    return out;
}

std::string gameDate(const ReplayGame& game) {
    return std::string(knownDate(game.header("Date"), game.header("UTCDate")));
}

std::string gameLabel(const ReplayGame& game) {
    return gameLabel(game.header("White"), game.header("Black"), yearOf(gameDate(game)),
                     resultChar(game.result.empty() ? game.header("Result") : game.result));
}

bool sameStart(const ReplayGame& a, const ReplayGame& b) { return startKey(a) == startKey(b); }

bool isCopyOf(const ReplayGame& base, const ReplayGame& game) {
    if (!sameStart(base, game)) return false;
    const auto& a      = base.moves;
    const auto& b      = game.moves;
    const auto n       = std::min(a.size(), b.size());
    std::size_t shared = 0;
    while (shared < n && a[shared].move == b[shared].move) ++shared;
    if (shared == n) return n > 0 || a.size() == b.size();
    // The same game with another ending: its players known and alike, nothing else telling them apart.
    const auto wa = playerSurname(base.header("White")), ba = playerSurname(base.header("Black"));
    const auto wb = playerSurname(game.header("White")), bb = playerSurname(game.header("Black"));
    if (wa == "?" || ba == "?" || folded(wa) != folded(wb) || folded(ba) != folded(bb)) return false;
    const auto da = base.header("Date"), db = game.header("Date");
    if (knownText(da) && knownText(db) && da != db) return false;
    if (yearOf(da) > 0 && yearOf(db) > 0 && yearOf(da) != yearOf(db)) return false;
    const auto ra = base.header("Round"), rb = game.header("Round");
    if (knownText(ra) && knownText(rb) && ra != rb) return false;
    return shared * 4 >= n * 3;
}

bool joinComment(std::string& into, std::string_view from, std::string_view annotator) {
    const auto b = trimmed(from);
    if (b.empty()) return false;
    const auto a = trimmed(into);
    if (a == b) return false;
    const auto signed_text = annotator.empty() ? b : std::string(annotator) + ": " + b;
    if (into.find(signed_text) != std::string::npos) return false;  // joined so before
    into = a.empty() ? b : a + ' ' + signed_text;
    return true;
}

NotesJoined mergeNotes(MoveNotes& into, const MoveNotes& from, std::string_view annotator) {
    NotesJoined out;
    const auto texts = [&](std::string& a, LangTexts& al, const std::string& b, const LangTexts& bl) {
        if (joinComment(a, b, annotator)) ++out.comments;
        for (const auto& t : bl) {
            const auto it =
                std::find_if(al.begin(), al.end(), [&](const LangText& l) { return sameLanguage(l.lang, t.lang); });
            if (it == al.end()) {
                if (trimmed(t.text).empty()) continue;
                al.push_back(t);
                ++out.comments;
            } else if (joinComment(it->text, t.text, annotator)) {
                ++out.comments;
            }
        }
    };
    texts(into.before, into.before_langs, from.before, from.before_langs);
    texts(into.after, into.after_langs, from.after, from.after_langs);
    texts(into.assistant, into.assistant_langs, from.assistant, from.assistant_langs);
    for (const auto nag : from.nags)
        if (std::find(into.nags.begin(), into.nags.end(), nag) == into.nags.end()) {
            into.nags.push_back(nag);
            ++out.symbols;
        }
    if (out.symbols > 0)
        std::stable_sort(into.nags.begin(), into.nags.end(), [](uint8_t a, uint8_t b) {
            const auto rank = [](uint8_t n) { return nagJudgesMove(n) ? 0 : nagJudgesPosition(n) ? 1 : 2; };
            return rank(a) != rank(b) ? rank(a) < rank(b) : a < b;
        });
    const auto marks = [&](std::vector<BoardMark>& a, const std::vector<BoardMark>& b) {
        for (const auto& m : b)
            if (std::none_of(a.begin(), a.end(),
                             [&](const BoardMark& x) { return x.from == m.from && x.to == m.to; })) {
                a.push_back(m);
                ++out.marks;
            }
    };
    marks(into.arrows, from.arrows);
    marks(into.squares, from.squares);
    if (!into.emt_ms && from.emt_ms) into.emt_ms = from.emt_ms;
    for (const auto& c : from.commands)
        if (std::find(into.commands.begin(), into.commands.end(), c) == into.commands.end()) into.commands.push_back(c);
    return out;
}

}  // namespace fcg::study
