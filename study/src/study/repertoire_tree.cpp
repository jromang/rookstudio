#include "repertoire_tree.hpp"

#include <functional>
#include <unordered_set>

namespace fcg::study {

std::vector<std::string> RepertoireRow::line() const { return lineTo(moves.size()); }

std::vector<std::string> RepertoireRow::lineTo(std::size_t at) const {
    auto out = before;
    for (std::size_t i = 0; i < at && i < moves.size(); ++i) out.push_back(moves[i].san);
    return out;
}

const RowMove* RepertoireRow::last() const {
    for (auto it = moves.rbegin(); it != moves.rend(); ++it)
        if (it->own) return &*it;
    return nullptr;
}

std::vector<RepertoireRow> repertoireRows(const Repertoire& repertoire) {
    std::vector<RepertoireRow> rows;
    const auto* top = repertoire.at(repertoire.start());
    if (!top) return rows;
    std::unordered_set<uint64_t> shown{top->key};  // the positions the tree has gone on from

    // A row: under `parent`, after `before`, with the moves `prefix` it shares with the row beside it, from the
    // position `at` by its move `first`; its moves along the single continuations, then its rows, then the rows beside
    // it (the side's other moves at one of its positions).
    struct Seed {
        std::size_t parent = NO_ROW;
        int depth          = 0;
        std::vector<std::string> before;
        std::vector<RowMove> prefix;
        uint64_t at       = 0;
        std::size_t first = 0;
    };
    const std::function<void(Seed)> grow = [&](Seed seed) {
        const auto r = rows.size();
        rows.emplace_back();
        rows[r].parent = seed.parent;
        rows[r].depth  = seed.depth;
        rows[r].before = std::move(seed.before);
        rows[r].moves  = std::move(seed.prefix);
        if (seed.parent != NO_ROW) rows[seed.parent].children.push_back(r);
        std::vector<Seed> beside;
        const RepertoirePosition* branching = nullptr;  // where the opponent has several replies, at its end
        const auto* pos                     = repertoire.at(seed.at);
        auto index                          = seed.first;
        while (pos && index < pos->moves.size()) {
            const auto& m = pos->moves[index];
            rows[r].moves.push_back({m.san, pos->key, pos->own, m.important});
            rows[r].end      = m.to;
            const auto* next = repertoire.at(m.to);
            if (!next) break;
            if (!shown.insert(m.to).second) {
                rows[r].joins = true;
                break;
            }
            if (next->moves.empty()) {
                rows[r].gap = next->own;  // the line ends on the opponent's move
                break;
            }
            if (next->own) {
                for (std::size_t i = 1; i < next->moves.size(); ++i)
                    beside.push_back({seed.parent, seed.depth, rows[r].before, rows[r].moves, next->key, i});
            } else if (next->moves.size() > 1) {
                branching = next;
                break;
            }
            pos   = next;
            index = 0;
        }
        if (branching) {
            for (std::size_t i = 0; i < branching->moves.size(); ++i)
                grow({r, rows[r].depth + 1, rows[r].line(), {}, branching->key, i});
        }
        for (auto& b : beside) grow(std::move(b));
    };
    for (std::size_t i = 0; i < top->moves.size(); ++i) grow({NO_ROW, 0, {}, {}, top->key, i});

    // Where each row coming back to a shown position goes on; how many positions of the side each branch holds.
    for (auto& row : rows) {
        if (!row.joins) continue;
        if (const auto at = rowAt(rows, row.end)) std::tie(row.joined, row.joined_at) = *at;
    }
    for (std::size_t r = 0; r < rows.size(); ++r) rows[r].positions = branchPositions(rows, r).size();
    return rows;
}

std::optional<std::pair<std::size_t, std::size_t>> rowAt(const std::vector<RepertoireRow>& rows, uint64_t key) {
    for (std::size_t r = 0; r < rows.size(); ++r) {
        const auto& row = rows[r];
        for (std::size_t i = 0; i < row.moves.size(); ++i)
            if (row.moves[i].from == key) return std::pair{r, i};
        if (row.end == key && !row.joins) return std::pair{r, row.moves.size()};
    }
    return std::nullopt;
}

namespace {

// The side's positions of `row` from its move `from` on, each once (`seen`), added to `out`.
void ownPositions(const RepertoireRow& row, std::size_t from, std::unordered_set<uint64_t>& seen,
                  std::vector<RowPosition>& out) {
    for (std::size_t i = from; i < row.moves.size(); ++i)
        if (row.moves[i].own && seen.insert(row.moves[i].from).second)
            out.push_back({row.moves[i].from, row.lineTo(i)});
}

}  // namespace

std::vector<RowPosition> branchPositions(const std::vector<RepertoireRow>& rows, std::size_t row, std::size_t from) {
    std::vector<RowPosition> out;
    if (row >= rows.size()) return out;
    std::unordered_set<uint64_t> seen;
    std::vector<std::pair<std::size_t, std::size_t>> stack{{row, from}};
    while (!stack.empty()) {
        const auto [r, at] = stack.back();
        stack.pop_back();
        ownPositions(rows[r], at, seen, out);
        const auto& children = rows[r].children;
        for (auto it = children.rbegin(); it != children.rend(); ++it) stack.emplace_back(*it, 0);
    }
    return out;
}

std::vector<RowPosition> variationPositions(const std::vector<RepertoireRow>& rows, std::size_t row, std::size_t from) {
    std::vector<RowPosition> out;
    std::unordered_set<uint64_t> seen;
    for (std::size_t r = row, at = from; r < rows.size(); at = 0) {
        ownPositions(rows[r], at, seen, out);
        if (rows[r].children.empty()) break;
        r = rows[r].children.front();
    }
    return out;
}

std::vector<std::string> variationLine(const std::vector<RepertoireRow>& rows, std::size_t row) {
    if (row >= rows.size()) return {};
    while (!rows[row].children.empty()) row = rows[row].children.front();
    return rows[row].line();
}

}  // namespace fcg::study
