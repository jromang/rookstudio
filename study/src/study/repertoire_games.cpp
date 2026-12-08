#include "repertoire_games.hpp"

#include <algorithm>
#include <map>
#include <tuple>
#include <utility>

namespace fcg::study {

namespace {

// The move a code names on the position of `fen`, in SAN; empty when none.
std::string sanOfCode(const std::string& fen, int code) {
    chess::Board board;
    board.setFen(fen);
    ScanBoard scan;
    if (!scan.setFen(fen, false)) return {};
    const auto move = moveOfCode(board, scan, code);
    return move ? chess::uci::moveToSan(board, *move) : std::string();
}

// The SAN of the move `ply` of a game from the standard start.
std::string sanAt(std::span<const chess::Move> moves, std::size_t ply) {
    chess::Board board;
    for (std::size_t i = 0; i < ply && i < moves.size(); ++i) board.makeMove<false>(moves[i]);
    return ply < moves.size() ? chess::uci::moveToSan(board, moves[ply]) : std::string();
}

// The row each position of the lines shows first in, as rowAt() finds it, for many games at once.
class RowIndex {
   public:
    explicit RowIndex(const std::vector<RepertoireRow>& rows) {
        for (std::size_t r = 0; r < rows.size(); ++r) {
            for (const auto& m : rows[r].moves) rows_.try_emplace(m.from, r);
            if (!rows[r].joins) rows_.try_emplace(rows[r].end, r);
        }
    }
    [[nodiscard]] std::size_t of(uint64_t key) const {
        const auto it = rows_.find(key);
        return it == rows_.end() ? NO_ROW : it->second;
    }

   private:
    std::unordered_map<uint64_t, std::size_t> rows_;
};

// What tells a line's exits apart: a gap by its move; the others by where they are.
using ExitKey = std::tuple<int, uint64_t, int>;  // leaves, at, code
ExitKey exitKey(const Passage& p) { return {static_cast<int>(p.leaves), p.at, p.leaves == Leaves::Gap ? p.code : -1}; }
ExitKey exitKey(const LineExit& e) { return {static_cast<int>(e.leaves), e.at, e.code}; }

void sortExits(std::vector<LineExit>& exits) {
    std::stable_sort(exits.begin(), exits.end(), [](const LineExit& a, const LineExit& b) {
        if (a.games != b.games) return a.games > b.games;
        return exitKey(a) < exitKey(b);
    });
}

// The moves to `at` along `row` when it shows the position (the move order its row is read in), else the shortest.
std::vector<std::string> lineAlong(const Repertoire& repertoire, const RepertoireRow* row, uint64_t at) {
    if (row) {
        for (std::size_t i = 0; i < row->moves.size(); ++i)
            if (row->moves[i].from == at) return row->lineTo(i);
        if (row->end == at) return row->line();
    }
    return repertoire.lineTo(at);
}

LineExit makeExit(const Repertoire& repertoire, const RepertoireRow* row, const ExitKey& key, uint64_t games) {
    LineExit e;
    e.leaves        = static_cast<Leaves>(std::get<0>(key));
    e.at            = std::get<1>(key);
    e.code          = std::get<2>(key);
    e.games         = games;
    e.line          = lineAlong(repertoire, row, e.at);
    const auto* pos = repertoire.at(e.at);
    if (!pos) return e;
    if (e.leaves == Leaves::Gap) {
        e.san = sanOfCode(pos->fen, e.code);
    } else if (e.leaves == Leaves::Missing || e.leaves == Leaves::Other) {
        e.san = e.line.empty() ? pos->via : e.line.back();
    }
    return e;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Where a game leaves theory

std::optional<std::size_t> theoryEnd(const MovesAt& moves, std::span<const chess::Move> game, uint64_t least) {
    const chess::Board start;
    ScanBoard scan;
    if (!scan.set(start)) return 0;
    for (std::size_t i = 0; i < game.size(); ++i) {
        const auto coded = codedMove(game[i]);
        const int code   = scan.encode(coded);
        uint64_t games   = 0;
        if (moves)
            if (const auto answer = moves(scan))
                for (const auto& m : answer->moves)
                    if (m.code == code) games = m.stats.games;
        if (games < least) return i;
        scan.play(coded);
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------------------------------------------------
// A game into the repertoire

std::size_t Addition::own() const noexcept {
    return static_cast<std::size_t>(
        std::count_if(moves.begin(), moves.end(), [](const AdditionMove& m) { return m.own; }));
}

Addition planAddition(const Repertoire& repertoire, std::span<const chess::Move> game, std::size_t upto) {
    Addition plan;
    plan.upto = std::min(upto, game.size());
    chess::Board board;
    ScanBoard scan;
    if (!scan.set(board)) return plan;
    const RepertoirePosition* pos = repertoire.at(scan.key());
    // The positions the lines do not reach, met on the way, and the side's move added at each: a game that comes back
    // to one (a repetition) plays the same, or the first stays.
    std::unordered_set<uint64_t> fresh;
    std::unordered_map<uint64_t, std::pair<int, std::string>> own_added;
    for (std::size_t i = 0; i < plan.upto; ++i) {
        const auto move  = game[i];
        const auto coded = codedMove(move);
        const int code   = scan.encode(coded);
        const auto san   = chess::uci::moveToSan(board, move);
        const bool own   = board.sideToMove() == repertoire.side();
        bool known       = false;
        if (pos) {
            known = std::any_of(pos->moves.begin(), pos->moves.end(),
                                [&](const RepertoireMove& m) { return m.code == code; });
            if (!known && own && !pos->moves.empty()) {
                Addition::Kept kept{i, san, {}};
                for (const auto& m : pos->moves) kept.yours.push_back(m.san);
                plan.kept = std::move(kept);
                break;
            }
        } else if (own) {
            if (const auto it = own_added.find(scan.key()); it != own_added.end()) {
                known = it->second.first == code;
                if (!known) {
                    plan.kept = Addition::Kept{i, san, {it->second.second}};
                    break;
                }
            }
        }
        if (!known) {
            plan.moves.push_back({i, san, own});
            if (own && !pos) own_added.try_emplace(scan.key(), code, san);
        }
        board.makeMove<false>(move);
        scan.play(coded);
        pos = repertoire.at(scan.key());
        if (!pos && !known) fresh.insert(scan.key());
    }
    plan.positions = fresh.size();
    // Ending on the opponent's move: a gap, unless the lines answer it there already (a transposition).
    if (!plan.moves.empty() && !plan.moves.back().own) {
        const auto last = plan.moves.back().ply;
        chess::Board after;
        for (std::size_t i = 0; i <= last; ++i) after.makeMove<false>(game[i]);
        ScanBoard at;
        const auto* there  = at.set(after) ? repertoire.at(at.key()) : nullptr;
        plan.ends_on_reply = !there || there->moves.empty();
    }
    return plan;
}

std::size_t applyAddition(GameTree& lines, std::span<const chess::Move> game, const Addition& plan) {
    std::size_t added = 0;
    for (const auto& m : plan.moves) {
        if (m.ply >= game.size() || !addMove(lines, false, game.first(m.ply), game[m.ply])) break;
        ++added;
    }
    return added;
}

// ---------------------------------------------------------------------------------------------------------------------
// A game along the lines

Passage passage(const Repertoire& repertoire, ScanBoard board, const std::function<int(const ScanBoard&)>& next) {
    Passage p;
    const auto* pos = repertoire.at(board.key());
    if (!pos) return p;
    while (pos) {
        p.at           = pos->key;
        const int code = next(board);
        if (code < 0) {
            p.leaves = Leaves::Ended;
            return p;
        }
        const auto it =
            std::find_if(pos->moves.begin(), pos->moves.end(), [&](const RepertoireMove& m) { return m.code == code; });
        if (it == pos->moves.end()) {
            p.code = code;
            if (pos->own)
                p.leaves = pos->moves.empty() ? Leaves::Missing : Leaves::Other;
            else
                p.leaves = pos->moves.empty() ? Leaves::LineEnd : Leaves::Gap;
            return p;
        }
        if (pos->own) ++p.own;
        ++p.plies;
        board.play(board.decode(code));
        pos = repertoire.at(board.key());
    }
    return p;  // never: a move of the lines leads to one of their positions
}

Passage passage(const Repertoire& repertoire, std::span<const chess::Move> moves) {
    const chess::Board start;
    ScanBoard scan;
    if (!scan.set(start)) return {};
    std::size_t i = 0;
    return passage(repertoire, scan, [&](const ScanBoard& board) {
        return i < moves.size() ? board.encode(codedMove(moves[i++])) : Cursor::END;
    });
}

Passage passage(const Repertoire& repertoire, const Snapshot& snapshot, GameId id) {
    if (id >= snapshot.games() || snapshot.deleted(id)) return {};
    const auto moves = snapshot.gameMoves(id);
    if (moves.flags & (GAME_FEN | GAME_CHESS960)) return {};
    ScanBoard board;
    if (!startOf(snapshot, id, moves.flags, board)) return {};
    Cursor cursor(moves.codes, moves.plies);
    return passage(repertoire, board, [&](const ScanBoard& b) { return cursor.next(b); });
}

std::vector<LineGroup> groupByLine(const Repertoire& repertoire, const std::vector<RepertoireRow>& rows,
                                   std::span<const GamePassage> games) {
    const RowIndex index(rows);
    struct Tally {
        uint64_t games = 0;
        std::map<ExitKey, uint64_t> exits;
        std::vector<GameRef> refs;
        uint64_t at = 0;  // a position of a game outside every row (none in practice): its line
    };
    std::map<std::size_t, Tally> by_row;  // in the rows' order
    for (const auto& g : games) {
        if (!g.passage.inLines()) continue;
        auto& t = by_row[index.of(g.passage.at)];
        ++t.games;
        ++t.exits[exitKey(g.passage)];
        t.refs.push_back(g.game);
        t.at = g.passage.at;
    }
    std::vector<LineGroup> out;
    for (auto& [row, t] : by_row) {
        LineGroup group;
        group.row         = row;
        group.line        = row < rows.size() ? rows[row].line() : repertoire.lineTo(t.at);
        group.games       = t.games;
        group.games_of    = std::move(t.refs);
        const auto* shown = row < rows.size() ? &rows[row] : nullptr;
        for (const auto& [key, count] : t.exits) group.exits.push_back(makeExit(repertoire, shown, key, count));
        sortExits(group.exits);
        out.push_back(std::move(group));
    }
    return out;
}

void mergeGroups(std::vector<LineGroup>& groups, const std::vector<LineGroup>& more) {
    for (const auto& m : more) {
        auto it = std::find_if(groups.begin(), groups.end(), [&](const LineGroup& g) {
            return g.row == m.row && (m.row != NO_ROW || g.line == m.line);
        });
        if (it == groups.end()) {
            const auto at =
                std::find_if(groups.begin(), groups.end(), [&](const LineGroup& g) { return g.row > m.row; });
            groups.insert(at, m);
            continue;
        }
        it->games += m.games;
        it->games_of.insert(it->games_of.end(), m.games_of.begin(), m.games_of.end());
        for (const auto& e : m.exits) {
            const auto same = std::find_if(it->exits.begin(), it->exits.end(),
                                           [&](const LineExit& x) { return exitKey(x) == exitKey(e); });
            if (same == it->exits.end())
                it->exits.push_back(e);
            else
                same->games += e.games;
        }
        sortExits(it->exits);
    }
}

LinesMeasure measureLines(const Repertoire& repertoire, const std::vector<RepertoireRow>& rows,
                          const std::vector<LinesSource>& sources, const std::atomic<bool>& cancel,
                          JobProgress* progress) {
    LinesMeasure out;
    out.read.assign(sources.size(), 0);
    out.in_lines.assign(sources.size(), 0);
    out.by_source.resize(sources.size());
    if (progress)
        for (const auto& s : sources)
            if (s.snapshot && s.snapshot->games() > s.from) progress->total += s.snapshot->games() - s.from;
    std::vector<GamePassage> all;
    uint64_t done = 0;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const auto& s = sources[i];
        if (!s.snapshot) continue;
        const auto& snap = *s.snapshot;
        std::vector<GamePassage> found;
        for (GameId id = s.from; id < snap.games(); ++id) {
            if ((id & 1023) == 0) {
                if (cancel) {
                    out.cancelled = true;
                    return out;
                }
                if (progress) progress->done = done;
            }
            ++done;
            if (snap.deleted(id)) continue;
            ++out.read[i];
            const auto p = passage(repertoire, snap, id);
            if (!p.inLines()) continue;
            ++out.in_lines[i];
            found.push_back({{static_cast<uint32_t>(i), id}, p});
        }
        out.by_source[i] = groupByLine(repertoire, rows, found);
        all.insert(all.end(), found.begin(), found.end());
    }
    out.all = groupByLine(repertoire, rows, all);
    if (progress) progress->done = done;
    return out;
}

// ---------------------------------------------------------------------------------------------------------------------
// Positions followed in live games

std::vector<WatchEvent> PositionWatch::update(const std::string& game, std::span<const chess::Move> moves) {
    std::vector<WatchEvent> out;
    auto [it, fresh] = seen_.try_emplace(game);
    auto& s          = it->second;
    // The moves told of: those after the ones seen (a game sent again shorter, a move taken back, from there).
    const std::size_t from = fresh ? moves.size() : std::min(s.plies, moves.size());
    if (!keys_.empty()) {
        chess::Board board;
        ScanBoard scan;
        if (scan.set(board)) {
            for (std::size_t i = 0; i < moves.size(); ++i) {
                const auto san = i >= from ? chess::uci::moveToSan(board, moves[i]) : std::string();
                const auto c   = codedMove(moves[i]);
                board.makeMove<false>(moves[i]);
                scan.play(c);
                if (!keys_.contains(scan.key())) continue;
                if (s.reached.insert(scan.key()).second && i >= from)
                    out.push_back({i, san, false, scan.key(), Leaves::Ended});
            }
        }
    }
    if (repertoire_ && !s.left) {
        const auto p = passage(*repertoire_, moves);
        if (p.inLines() && p.leaves != Leaves::Ended) {
            s.left         = true;
            const auto ply = static_cast<std::size_t>(p.plies);
            if (ply >= from) out.push_back({ply, sanAt(moves, ply), true, p.at, p.leaves});
        }
    }
    s.plies = moves.size();
    return out;
}

}  // namespace fcg::study
