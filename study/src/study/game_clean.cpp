#include "game_clean.hpp"

#include <algorithm>
#include <string_view>
#include <vector>

#include "comment_langs.hpp"
#include "game_marks.hpp"
#include "game_tree.hpp"

namespace fcg {

namespace {

bool question(const std::string& command) { return command.rfind("[%tqu", 0) == 0; }
bool critical(const std::string& command) { return command == study::CRITICAL_MARK; }

// The scope's line and its parents: the path the cleaning starts on.
std::vector<bool> pathOf(const GameTree& tree, int line) {
    std::vector<bool> on(tree.variations.size(), false);
    for (int l = line; l >= 0 && l < static_cast<int>(tree.variations.size());
         l     = tree.variations[static_cast<std::size_t>(l)].parent)
        on[static_cast<std::size_t>(l)] = true;
    return on;
}

// Where a variation leaves the path (the position of the path's line it starts from); a line of the path: -1.
int forkOnPath(const GameTree& tree, const std::vector<bool>& path, int line) {
    if (line < 0 || path[static_cast<std::size_t>(line)]) return -1;
    int child = line;
    for (int l = tree.variations[static_cast<std::size_t>(line)].parent; l >= 0 && !path[static_cast<std::size_t>(l)];
         l     = tree.variations[static_cast<std::size_t>(l)].parent)
        child = l;
    return tree.variations[static_cast<std::size_t>(child)].from;
}

struct Scoped {
    const GameTree& tree;
    CleanScope scope;
    std::vector<bool> path;
    Scoped(const GameTree& t, CleanScope s) : tree(t), scope(s), path(pathOf(t, s.line)) {}
    [[nodiscard]] bool whole() const { return scope.from_ply < 0; }
    // A move (its line, the position it leads to) in the scope.
    [[nodiscard]] bool move(int line, int ply) const {
        if (whole()) return true;
        if (ply <= scope.from_ply) return false;
        const int fork = forkOnPath(tree, path, line);
        return fork < 0 || fork >= scope.from_ply;
    }
    // A variation removed whole: one that leaves the path at the scope's position or later.
    [[nodiscard]] bool variation(int line) const {
        if (whole()) return true;
        if (path[static_cast<std::size_t>(line)]) return false;
        return forkOnPath(tree, path, line) >= scope.from_ply;
    }
};

void countMove(const ReplayMove& m, CleanCount& c) {
    const auto add = [&](CleanPart part, int n) { c.of[static_cast<std::size_t>(part)] += n; };
    // A comment counts once, whatever its languages (#190).
    add(CleanPart::Comments, (study::hasText(m.notes.before, m.notes.before_langs) ? 1 : 0) +
                                 (study::hasText(m.notes.after, m.notes.after_langs) ? 1 : 0));
    add(CleanPart::Assistant, study::hasText(m.notes.assistant, m.notes.assistant_langs) ? 1 : 0);
    add(CleanPart::Symbols, static_cast<int>(m.notes.nags.size()));
    add(CleanPart::Marks, static_cast<int>(m.notes.arrows.size() + m.notes.squares.size()));
    add(CleanPart::Evals, m.score || !m.pv.empty() || !m.engine_comment.empty() ? 1 : 0);
    add(CleanPart::Clocks, (m.clock_ms ? 1 : 0) + (m.notes.emt_ms ? 1 : 0));
    add(CleanPart::Questions,
        static_cast<int>(std::count_if(m.notes.commands.begin(), m.notes.commands.end(), question)));
    add(CleanPart::Critical,
        static_cast<int>(std::count_if(m.notes.commands.begin(), m.notes.commands.end(), critical)));
}

bool has(unsigned parts, CleanPart part) { return (parts >> static_cast<unsigned>(part)) & 1U; }

void cleanMove(ReplayMove& m, unsigned parts) {
    if (has(parts, CleanPart::Comments)) {
        m.notes.before.clear();
        m.notes.after.clear();
        m.notes.before_langs.clear();
        m.notes.after_langs.clear();
    }
    if (has(parts, CleanPart::Assistant)) {
        m.notes.assistant.clear();
        m.notes.assistant_langs.clear();
    }
    if (has(parts, CleanPart::Symbols)) m.notes.nags.clear();
    if (has(parts, CleanPart::Marks)) {
        m.notes.arrows.clear();
        m.notes.squares.clear();
    }
    if (has(parts, CleanPart::Evals)) {
        m.score.reset();
        m.depth   = 0;
        m.time_ms = -1;
        m.nps     = 0;
        m.wdl.reset();
        m.nodes    = 0;
        m.seldepth = 0;
        m.tbhits   = 0;
        m.pv.clear();
        m.decision_ms.reset();
        m.engine_comment.clear();
        m.fields         = 0;
        m.notes.eval_tag = false;
    }
    if (has(parts, CleanPart::Clocks)) {
        m.clock_ms.reset();
        m.notes.emt_ms.reset();
    }
    if (has(parts, CleanPart::Questions)) std::erase_if(m.notes.commands, question);
    if (has(parts, CleanPart::Critical)) std::erase_if(m.notes.commands, critical);
}

template <typename Tree, typename Visit>
void eachMove(Tree& tree, Visit&& visit) {
    for (std::size_t k = 0; k < tree.main.moves.size(); ++k) visit(-1, static_cast<int>(k) + 1, tree.main.moves[k]);
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        auto& var = tree.variations[v];
        for (std::size_t k = 0; k < var.moves.size(); ++k)
            visit(static_cast<int>(v), var.from + static_cast<int>(k) + 1, var.moves[k]);
    }
}

// The variations that go: those of the scope, and those branching from them.
std::vector<bool> goingVariations(const GameTree& tree, const Scoped& scoped) {
    std::vector<bool> going(tree.variations.size(), false);
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        bool gone = false;
        for (int l = static_cast<int>(v); l >= 0 && !gone; l = tree.variations[static_cast<std::size_t>(l)].parent)
            gone = scoped.variation(l);
        going[v] = gone;
    }
    return going;
}

// The long variations' cut (#183): those of the scope longer than its length cut after it, and those that leave them
// after the cut gone (with theirs).
struct Cut {
    std::vector<bool> cut, gone;
};

Cut longVariations(const GameTree& tree, const Scoped& scoped) {
    const auto n      = tree.variations.size();
    const int plies   = std::clamp(scoped.scope.cut_plies, CUT_PLIES_MIN, CUT_PLIES_MAX);
    const auto inside = goingVariations(tree, scoped);
    Cut out{std::vector<bool>(n, false), std::vector<bool>(n, false)};
    for (std::size_t v = 0; v < n; ++v)
        out.cut[v] = inside[v] && static_cast<int>(tree.variations[v].moves.size()) > plies;
    for (bool more = true; more;) {
        more = false;
        for (std::size_t v = 0; v < n; ++v) {
            const int p = tree.variations[v].parent;
            if (out.gone[v] || p < 0) continue;
            const auto& parent = tree.variations[static_cast<std::size_t>(p)];
            if (out.gone[static_cast<std::size_t>(p)] ||
                (out.cut[static_cast<std::size_t>(p)] && tree.variations[v].from >= parent.from + plies))
                out.gone[v] = more = true;
        }
    }
    for (std::size_t v = 0; v < n; ++v)
        if (out.gone[v]) out.cut[v] = false;
    return out;
}

// The variations a cleaning takes away: those of the scope with the variations, those after a cut with the long ones.
std::vector<bool> removed(const GameTree& tree, unsigned parts, const Scoped& scoped) {
    if (has(parts, CleanPart::Variations)) return goingVariations(tree, scoped);
    if (has(parts, CleanPart::LongVariations)) return longVariations(tree, scoped).gone;
    return std::vector<bool>(tree.variations.size(), false);
}

// The variations not marked gone kept, renumbered.
void keepVariations(GameTree& tree, const std::vector<bool>& going) {
    std::vector<int> number(tree.variations.size(), -1);
    std::vector<Variation> kept;
    for (std::size_t v = 0; v < tree.variations.size(); ++v)
        if (!going[v]) {
            number[v] = static_cast<int>(kept.size());
            kept.push_back(std::move(tree.variations[v]));
        }
    for (auto& v : kept)
        if (v.parent >= 0) v.parent = number[static_cast<std::size_t>(v.parent)];
    tree.variations = std::move(kept);
}

}  // namespace

CleanCount cleanCount(const GameTree& tree, CleanScope scope) {
    CleanCount c;
    const Scoped scoped(tree, scope);
    const auto going = goingVariations(tree, scoped);
    eachMove(tree, [&](int line, int ply, const ReplayMove& m) {
        if (scoped.move(line, ply)) countMove(m, c);
    });
    for (std::size_t v = 0; v < tree.variations.size(); ++v)
        if (going[v]) {
            if (scoped.variation(static_cast<int>(v))) c.of[static_cast<std::size_t>(CleanPart::Variations)] += 1;
            c.variation_moves += static_cast<int>(tree.variations[v].moves.size());
        }
    // The long ones cut, and the first of them in the notation's order.
    const auto cut  = longVariations(tree, scoped);
    const int plies = std::clamp(scope.cut_plies, CUT_PLIES_MIN, CUT_PLIES_MAX);
    for (std::size_t v = 0; v < tree.variations.size(); ++v) {
        const int size = static_cast<int>(tree.variations[v].moves.size());
        if (cut.gone[v]) {
            c.cut_moves += size;
        } else if (cut.cut[v]) {
            c.of[static_cast<std::size_t>(CleanPart::LongVariations)] += 1;
            c.cut_moves += size - plies;
        }
    }
    if (c[CleanPart::LongVariations] > 0)
        for (const auto& [line, ply] : treeOrder(tree))
            if (line >= 0 && cut.cut[static_cast<std::size_t>(line)]) {
                c.cut_example = line;
                break;
            }
    return c;
}

int cleanedLine(const GameTree& before, unsigned parts, CleanScope scope, int line) {
    if (line < 0) return line;
    const Scoped scoped(before, scope);
    const auto going = removed(before, parts, scoped);
    if (going[static_cast<std::size_t>(line)]) return -1;
    int n = 0;
    for (int v = 0; v < line; ++v) n += going[static_cast<std::size_t>(v)] ? 0 : 1;
    return n;
}

CleanCount cleanTree(GameTree& tree, unsigned parts, CleanScope scope) {
    const auto counted = cleanCount(tree, scope);
    CleanCount went;
    for (std::size_t p = 0; p < CLEAN_PARTS; ++p)
        if (has(parts, static_cast<CleanPart>(p))) went.of[p] = counted.of[p];
    if (has(parts, CleanPart::Variations)) went.variation_moves = counted.variation_moves;
    // The variations gone whole leave nothing to cut.
    const bool cutting = has(parts, CleanPart::LongVariations) && !has(parts, CleanPart::Variations);
    if (cutting) {
        went.cut_moves   = counted.cut_moves;
        went.cut_example = counted.cut_example;
    } else {
        went.of[static_cast<std::size_t>(CleanPart::LongVariations)] = 0;
    }
    {
        const Scoped scoped(tree, scope);
        eachMove(tree, [&](int line, int ply, ReplayMove& m) {
            if (scoped.move(line, ply)) cleanMove(m, parts);
        });
    }
    if (has(parts, CleanPart::Variations)) {
        const Scoped scoped(tree, scope);
        keepVariations(tree, goingVariations(tree, scoped));
    } else if (cutting) {
        const Scoped scoped(tree, scope);
        const auto cut  = longVariations(tree, scoped);
        const int plies = std::clamp(scope.cut_plies, CUT_PLIES_MIN, CUT_PLIES_MAX);
        for (std::size_t v = 0; v < tree.variations.size(); ++v)
            if (cut.cut[v]) {
                tree.variations[v].moves.resize(static_cast<std::size_t>(plies));
                tree.variations[v].pending.clear();  // they waited after moves now gone
            }
        keepVariations(tree, cut.gone);
    }
    return went;
}

}  // namespace fcg
