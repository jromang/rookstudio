#include "repertoire_make.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <span>
#include <stdexcept>
#include <unordered_map>
#include <utility>

#include "game_tree.hpp"
#include "scan_board.hpp"

namespace fcg::study {

namespace {

// The side's score in games of these results, 0 to 1; -1 without results.
double scoreOf(uint64_t white, uint64_t draws, uint64_t black, bool for_white) {
    const auto n = white + draws + black;
    if (n == 0) return -1;
    return (static_cast<double>(for_white ? white : black) + 0.5 * static_cast<double>(draws)) / static_cast<double>(n);
}

// The games that went on from a position: its moves', those that end there left out.
uint64_t goingOn(const TreeAnswer& answer) {
    uint64_t n = 0;
    for (const auto& m : answer.moves)
        if (m.code != TreeMove::END) n += m.stats.games;
    return n;
}

// The best-scoring of `among` (places in `c`), the most played of equal scores.
std::size_t bestOf(const std::vector<ProposalCandidate>& c, const std::vector<std::size_t>& among) {
    std::size_t best = among.front();
    for (const auto i : among)
        if (c[i].score > c[best].score || (c[i].score == c[best].score && c[i].games > c[best].games)) best = i;
    return best;
}

// The rule of Main: the most played that scores less than `margin` under the best.
std::size_t mainOf(const std::vector<ProposalCandidate>& c, double margin) {
    double best = 0;
    for (const auto& x : c) best = std::max(best, x.score);
    for (std::size_t i = 0; i < c.size(); ++i)
        if (best - c[i].score < margin - 1e-9) return i;
    return 0;  // never: the best itself is within it
}

// The side's move among the candidates (the most played first), and why.
std::pair<std::size_t, ProposalWhy> choose(const std::vector<ProposalCandidate>& c, const ProposalOptions& o) {
    if (c.size() == 1) return {0, ProposalWhy::Only};
    std::vector<std::size_t> all(c.size());
    std::iota(all.begin(), all.end(), std::size_t{0});
    switch (o.style) {
        case RepertoireStyle::Solid:
        case RepertoireStyle::Sharp: {
            const bool solid = o.style == RepertoireStyle::Solid;
            std::stable_sort(all.begin(), all.end(), [&](std::size_t a, std::size_t b) {
                return solid ? c[a].decisive < c[b].decisive : c[a].decisive > c[b].decisive;
            });
            all.resize((c.size() + 1) / 2);
            return {bestOf(c, all), ProposalWhy::Rule};
        }
        case RepertoireStyle::Main:
            return {mainOf(c, o.main_margin), ProposalWhy::Rule};
        case RepertoireStyle::Side: {
            std::vector<std::size_t> side;
            for (const auto i : all)
                if (c[i].share >= o.side_least - 1e-9 && c[i].share <= o.side_most + 1e-9) side.push_back(i);
            if (side.empty()) return {mainOf(c, o.main_margin), ProposalWhy::Fallback};
            return {bestOf(c, side), ProposalWhy::Rule};
        }
    }
    return {0, ProposalWhy::Rule};
}

// The walk of proposeRepertoire(): the side's positions and the opponent's, depth first.
struct ProposalWalk {
    ProposalWalk(const MovesAt& m, const ProposalOptions& options, const std::atomic<bool>& stop,
                 std::atomic<uint64_t>* counted)
        : moves(m), o(options), cancel(stop), asked(counted) {}
    const MovesAt& moves;
    const ProposalOptions& o;
    const std::atomic<bool>& cancel;
    std::atomic<uint64_t>* asked;
    bool white = true;
    Proposal out;
    std::size_t count = 0;
    // The line that first reached each position: the side's, and the opponent's.
    std::unordered_map<uint64_t, std::vector<std::string>> own_seen, their_seen;

    std::optional<TreeAnswer> ask(const ScanBoard& scan) {
        if (count >= o.most_positions) {
            out.cut = true;
            return std::nullopt;
        }
        ++count;
        if (asked) ++*asked;
        return moves(scan);
    }

    // The side moves, after the opponent's move at line[shown] (none at the start); `given`, the moves still given
    // (ProposalOptions::from), the first played here.
    void own(const chess::Board& board, const ScanBoard& scan, std::vector<std::string>& line, std::size_t shown,
             int depth, std::vector<MoveNode>& into, std::span<const chess::Move> given) {
        if (cancel || out.cut) return;
        ProposalRow row;
        row.line  = line;
        row.shown = shown;
        row.depth = depth;
        if (const auto seen = own_seen.find(scan.key()); seen != own_seen.end()) {
            row.why   = ProposalWhy::Joined;
            row.joins = seen->second;
            out.rows.push_back(std::move(row));
            return;
        }
        own_seen.emplace(scan.key(), line);
        const auto answer = ask(scan);
        if (out.cut) return;
        if (answer) row.games = goingOn(*answer);
        if (line.empty()) out.games = answer ? answer->total.games : 0;
        std::vector<chess::Move> played;
        std::vector<int> codes;
        if (answer)
            for (const auto& m : answer->moves) {
                if (m.code == TreeMove::END || m.stats.games < o.least_games) continue;
                const double score = scoreOf(m.stats.white, m.stats.draws, m.stats.black, white);
                if (score < 0) continue;
                const auto move = moveOfCode(board, scan, m.code);
                if (!move) continue;
                ProposalCandidate c;
                c.san   = chess::uci::moveToSan(board, *move);
                c.games = m.stats.games;
                c.share = row.games ? static_cast<double>(m.stats.games) / static_cast<double>(row.games) : 0;
                c.score = score;
                const auto results = m.stats.white + m.stats.draws + m.stats.black;
                c.decisive         = static_cast<double>(m.stats.white + m.stats.black) / static_cast<double>(results);
                row.candidates.push_back(std::move(c));
                played.push_back(*move);
                codes.push_back(m.code);
            }
        if (!given.empty()) {
            // The move given, whatever its games: among the candidates, or added with those it has.
            const auto san = chess::uci::moveToSan(board, given.front());
            const auto it  = std::find_if(row.candidates.begin(), row.candidates.end(),
                                          [&](const ProposalCandidate& c) { return c.san == san; });
            if (it == row.candidates.end()) {
                const int code = scan.encode(codedMove(given.front()));
                ProposalCandidate c;
                c.san   = san;
                c.score = -1;
                if (answer)
                    for (const auto& m : answer->moves)
                        if (m.code == code) {
                            c.games = m.stats.games;
                            c.share = row.games ? static_cast<double>(c.games) / static_cast<double>(row.games) : 0;
                            c.score = scoreOf(m.stats.white, m.stats.draws, m.stats.black, white);
                            if (const auto n = m.stats.white + m.stats.draws + m.stats.black)
                                c.decisive =
                                    static_cast<double>(m.stats.white + m.stats.black) / static_cast<double>(n);
                        }
                row.candidates.push_back(std::move(c));
                played.push_back(given.front());
                codes.push_back(code);
                row.chosen = row.candidates.size() - 1;
            } else {
                row.chosen = static_cast<std::size_t>(it - row.candidates.begin());
            }
            row.why = ProposalWhy::Given;
        } else if (row.candidates.empty()) {
            // None played often enough to be chosen: the most played whose results are known ends the line, when it has
            // the games the coverage asks of a gap; else the line ends on the opponent's move, a gap.
            if (answer)
                for (const auto& m : answer->moves) {
                    if (m.code == TreeMove::END) continue;
                    const auto results = m.stats.white + m.stats.draws + m.stats.black;
                    if (results == 0) continue;
                    const auto move = moveOfCode(board, scan, m.code);
                    if (m.stats.games >= o.thin_games && move) {
                        ProposalCandidate c;
                        c.san   = chess::uci::moveToSan(board, *move);
                        c.games = m.stats.games;
                        c.share = row.games ? static_cast<double>(m.stats.games) / static_cast<double>(row.games) : 0;
                        c.score = scoreOf(m.stats.white, m.stats.draws, m.stats.black, white);
                        c.decisive = static_cast<double>(m.stats.white + m.stats.black) / static_cast<double>(results);
                        row.candidates.push_back(std::move(c));
                        played.push_back(*move);
                        codes.push_back(m.code);
                    }
                    break;
                }
            if (row.candidates.empty()) {
                row.why = ProposalWhy::Gap;
                ++out.gaps;
                out.rows.push_back(std::move(row));
                return;
            }
            row.chosen = 0;
            row.why    = ProposalWhy::Thin;
            ++out.thin;
        } else {
            std::tie(row.chosen, row.why) = choose(row.candidates, o);
        }
        const auto move = played[row.chosen];
        auto next       = board;
        next.makeMove<false>(move);
        auto next_scan = scan;
        next_scan.play(scan.decode(codes[row.chosen]));
        line.push_back(row.candidates[row.chosen].san);
        row.line = line;
        into.push_back({move, {}});
        auto& node        = into.back();
        const bool deeper = scan.fullMove() < o.last_move && row.why != ProposalWhy::Thin;
        bool follow       = false;
        if (deeper) {
            if (const auto seen = their_seen.find(next_scan.key()); seen != their_seen.end()) {
                row.joins = seen->second;
            } else {
                their_seen.emplace(next_scan.key(), line);
                follow = true;
            }
        }
        out.rows.push_back(std::move(row));
        if (follow) theirs(next, next_scan, line, depth + 1, node.next, given.empty() ? given : given.subspan(1));
        line.pop_back();
    }

    // The opponent moves: its replies played often enough, each answered; the one given alone, when one is.
    void theirs(const chess::Board& board, const ScanBoard& scan, std::vector<std::string>& line, int depth,
                std::vector<MoveNode>& into, std::span<const chess::Move> given) {
        if (cancel || out.cut) return;
        const auto answer = ask(scan);
        if (line.empty()) out.games = answer ? answer->total.games : 0;
        if (!given.empty()) {
            auto next = board;
            line.push_back(chess::uci::moveToSan(board, given.front()));
            next.makeMove<false>(given.front());
            auto next_scan = scan;
            next_scan.play(codedMove(given.front()));
            into.push_back({given.front(), {}});
            own(next, next_scan, line, line.size() - 1, depth, into.back().next, given.subspan(1));
            line.pop_back();
            return;
        }
        if (!answer) return;
        const auto going = goingOn(*answer);
        if (going == 0) return;
        for (const auto& m : answer->moves) {
            if (cancel || out.cut) return;
            if (m.code == TreeMove::END ||
                static_cast<double>(m.stats.games) < o.reply_share * static_cast<double>(going) - 1e-9)
                continue;
            const auto move = moveOfCode(board, scan, m.code);
            if (!move) continue;
            auto next = board;
            line.push_back(chess::uci::moveToSan(board, *move));
            next.makeMove<false>(*move);
            auto next_scan = scan;
            next_scan.play(scan.decode(m.code));
            into.push_back({*move, {}});
            own(next, next_scan, line, line.size() - 1, depth, into.back().next, {});
            line.pop_back();
        }
    }
};

const char* sideName(chess::Color side) { return side == chess::Color::WHITE ? "White" : "Black"; }

}  // namespace

GameTree linesOf(const std::vector<MoveNode>& first, chess::Color side) {
    GameTree tree;
    tree.main.headers = {{"Event", "Repertoire"}, {"RepertoireSide", sideName(side)}};
    tree.main.result  = "*";
    // Depth first, each position's first move going on along its line and the others as variations from there.
    const std::function<void(const std::vector<MoveNode>&, int, int)> add = [&](const std::vector<MoveNode>& nodes,
                                                                                int line, int ply) {
        for (const auto& n : nodes) {
            const auto [l, p] = playInTree(tree, false, line, ply, n.move);
            add(n.next, l, p);
        }
    };
    add(first, -1, 0);
    return tree;
}

Proposal proposeRepertoire(const MovesAt& moves, const ProposalOptions& options, const std::atomic<bool>& cancel,
                           std::atomic<uint64_t>* asked) {
    ProposalWalk walk(moves, options, cancel, asked);
    walk.white = options.side == chess::Color::WHITE;
    chess::Board board;
    ScanBoard scan;
    std::vector<MoveNode> first;
    std::vector<std::string> line;
    // The moves given, as long as they are legal.
    std::vector<chess::Move> given;
    for (const auto& san : options.from) {
        chess::Move move = chess::Move::NO_MOVE;
        try {
            move = chess::uci::parseSan(board, san);
        } catch (const std::exception&) {
        }
        if (move == chess::Move::NO_MOVE) break;
        given.push_back(move);
        board.makeMove<false>(move);
    }
    board = chess::Board();
    if (scan.set(board)) {
        if (walk.white)
            walk.own(board, scan, line, 0, 0, first, given);
        else
            walk.theirs(board, scan, line, 0, first, given);
    }
    auto out      = std::move(walk.out);
    out.given     = given.size();
    out.cancelled = cancel;
    out.lines     = linesOf(first, options.side);
    out.positions = Repertoire(out.lines, options.side).size();
    return out;
}

MovesAt withExtraMoves(MovesAt moves, ExtraMovesAt extra) {
    return
        [moves = std::move(moves), extra = std::move(extra)](const ScanBoard& position) -> std::optional<TreeAnswer> {
            auto out = moves ? moves(position) : std::nullopt;
            if (!extra) return out;
            const auto fen  = position.fen();
            const auto more = extra(fen);
            if (!more || more->empty()) return out;
            chess::Board board;
            board.setFen(fen);
            std::map<int, TreeStats> by_code;
            if (out)
                for (const auto& m : out->moves) by_code[m.code].add(m.stats);
            TreeStats added;
            for (const auto& e : *more) {
                const int code = position.encode(codedMove(e.move));
                if (code < 0 || code >= position.codeCount()) continue;
                TreeStats s;
                s.white = e.white;
                s.draws = e.draws;
                s.black = e.black;
                s.games = e.white + e.draws + e.black;
                by_code[code].add(s);
                added.add(s);
            }
            if (added.games == 0) return out;
            if (!out) out.emplace();
            out->total.add(added);
            out->moves.clear();
            for (const auto& [code, stats] : by_code) out->moves.push_back({code, stats});
            std::stable_sort(out->moves.begin(), out->moves.end(), [](const TreeMove& a, const TreeMove& b) {
                if ((a.code == TreeMove::END) != (b.code == TreeMove::END)) return b.code == TreeMove::END;
                return a.stats.games > b.stats.games;
            });
            return out;
        };
}

// ---------------------------------------------------------------------------------------------------------------------
// Read from the user's games

namespace {

// What the user's games did at a position: how many went through it and how they ended, and their next moves.
struct OwnSeen {
    uint32_t games = 0, white = 0, draws = 0, black = 0;
    std::vector<std::pair<int, uint32_t>> next;  // a move's code and its games
};

using OwnMap = std::unordered_map<uint64_t, OwnSeen>;

// Whether each of the snapshot's names is the user's.
std::vector<char> userNames(const Snapshot& snapshot, const std::function<bool(std::string_view)>& user) {
    std::vector<char> out(snapshot.names(), 0);
    for (uint32_t i = 0; i < snapshot.names(); ++i) out[i] = user(snapshot.name(i)) ? 1 : 0;
    return out;
}

// The side the user had in a game: none when neither player, or both, is theirs.
std::optional<bool> userWhite(const Snapshot& snapshot, GameId id, const std::vector<char>& names) {
    const auto ids = snapshot.rowIds(id);
    const bool w   = ids.white < names.size() && names[ids.white];
    const bool b   = ids.black < names.size() && names[ids.black];
    if (w == b) return std::nullopt;
    return w;
}

uint64_t goingOn(const OwnSeen& seen) {
    uint64_t n = 0;
    for (const auto& [code, games] : seen.next) n += games;
    return n;
}

// The next moves the most played first.
std::vector<std::pair<int, uint32_t>> sortedNext(const OwnSeen& seen) {
    auto next = seen.next;
    std::stable_sort(next.begin(), next.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    return next;
}

struct OwnWalk {
    OwnWalk(const OwnMap& positions, const OwnOptions& options) : seen(positions), o(options) {}
    const OwnMap& seen;
    const OwnOptions& o;
    bool white = true;
    OwnRepertoire out;
    std::unordered_map<uint64_t, std::vector<std::string>> own_seen, their_seen;

    [[nodiscard]] const OwnSeen* at(uint64_t key) const {
        const auto it = seen.find(key);
        return it == seen.end() ? nullptr : &it->second;
    }

    void own(const chess::Board& board, const ScanBoard& scan, std::vector<std::string>& line, std::size_t shown,
             int depth, std::vector<MoveNode>& into) {
        OwnRow row;
        row.line  = line;
        row.shown = shown;
        row.depth = depth;
        if (const auto first = own_seen.find(scan.key()); first != own_seen.end()) {
            row.joins = first->second;
            out.rows.push_back(std::move(row));
            return;
        }
        own_seen.emplace(scan.key(), line);
        const auto* here = at(scan.key());
        if (!here) return;
        row.games = goingOn(*here);
        if (row.games < o.least_games) return;
        row.score = scoreOf(here->white, here->draws, here->black, white);
        std::vector<chess::Move> played;
        std::vector<int> codes;
        for (const auto& [code, games] : sortedNext(*here)) {
            const auto move = moveOfCode(board, scan, code);
            if (!move) continue;
            const double share = static_cast<double>(games) / static_cast<double>(row.games);
            if (!row.moves.empty() && share < o.listed - 1e-9) continue;
            row.moves.push_back({chess::uci::moveToSan(board, *move), games});
            played.push_back(*move);
            codes.push_back(code);
        }
        if (row.moves.empty()) return;
        const auto going = static_cast<double>(row.games);
        row.settled      = row.moves.size() == 1 || static_cast<double>(row.moves[0].games) >= o.settled * going - 1e-9;
        row.kept         = 1;
        if (row.moves.size() > 1 && row.moves[1].games >= o.least_games &&
            static_cast<double>(row.moves[1].games) >= o.kept * going - 1e-9)
            row.kept = 2;
        if (!row.settled) ++out.unsettled;
        const auto kept         = row.kept;
        const bool deeper       = scan.fullMove() < o.last_move;
        const std::size_t index = out.rows.size();
        out.rows.push_back(std::move(row));
        for (std::size_t i = 0; i < kept; ++i) {
            auto next = board;
            next.makeMove<false>(played[i]);
            auto next_scan = scan;
            next_scan.play(scan.decode(codes[i]));
            line.push_back(out.rows[index].moves[i].san);
            into.push_back({played[i], {}});
            if (deeper && their_seen.emplace(next_scan.key(), line).second)
                theirs(next, next_scan, line, depth + 1, into.back().next);
            line.pop_back();
        }
    }

    void theirs(const chess::Board& board, const ScanBoard& scan, std::vector<std::string>& line, int depth,
                std::vector<MoveNode>& into) {
        const auto* here = at(scan.key());
        if (!here) return;
        const auto going = static_cast<double>(goingOn(*here));
        for (const auto& [code, games] : sortedNext(*here)) {
            if (games < o.least_games || static_cast<double>(games) < o.reply_share * going - 1e-9) continue;
            const auto move = moveOfCode(board, scan, code);
            if (!move) continue;
            auto next = board;
            next.makeMove<false>(*move);
            auto next_scan = scan;
            next_scan.play(scan.decode(code));
            // Followed where the user's games go on from it often enough to read their move.
            const auto* after = at(next_scan.key());
            if (!after || goingOn(*after) < o.least_games) continue;
            line.push_back(chess::uci::moveToSan(board, *move));
            into.push_back({*move, {}});
            own(next, next_scan, line, line.size() - 1, depth, into.back().next);
            line.pop_back();
        }
    }
};

}  // namespace

OwnRepertoire readOwnRepertoire(const std::vector<std::shared_ptr<const Snapshot>>& bases,
                                const std::function<bool(std::string_view)>& user, const OwnOptions& options,
                                const std::atomic<bool>& cancel, JobProgress* progress) {
    OwnRepertoire out;
    const bool white = options.side == chess::Color::WHITE;
    // The last ply whose move is read: the user's move at options.last_move.
    const uint32_t last_ply = static_cast<uint32_t>(2 * (std::max(options.last_move, 1) - 1) + (white ? 0 : 1));
    if (progress)
        for (const auto& snapshot : bases)
            if (snapshot) progress->total += snapshot->games();
    OwnMap seen;
    std::vector<uint64_t> keys;  // a game's positions so far: it counts once at each
    uint64_t before = 0;         // the games of the databases read before
    for (const auto& snapshot : bases) {
        if (!snapshot) continue;
        const auto& snap = *snapshot;
        const auto names = userNames(snap, user);
        for (GameId id = 0; id < snap.games(); ++id) {
            if ((id & 1023) == 0) {
                if (cancel) {
                    out.cancelled = true;
                    return out;
                }
                if (progress) progress->done = before + id;
            }
            if (snap.deleted(id)) continue;
            const auto had_white = userWhite(snap, id, names);
            if (!had_white || *had_white != white) continue;
            const auto moves = snap.gameMoves(id);
            if (moves.flags & (GAME_FEN | GAME_CHESS960)) continue;
            ScanBoard board;
            if (!startOf(snap, id, moves.flags, board)) continue;
            const auto numbers = snap.numbers(id);
            ++out.games;
            Cursor cursor(moves.codes, moves.plies);
            keys.clear();
            for (uint32_t ply = 0; ply <= last_ply; ++ply) {
                const uint64_t key = board.key();
                const int code     = cursor.next(board);
                if (std::find(keys.begin(), keys.end(), key) == keys.end()) {
                    keys.push_back(key);
                    auto& s = seen[key];
                    ++s.games;
                    if (numbers.result == '1')
                        ++s.white;
                    else if (numbers.result == '=')
                        ++s.draws;
                    else if (numbers.result == '0')
                        ++s.black;
                    if (code != Cursor::END) {
                        const auto it =
                            std::find_if(s.next.begin(), s.next.end(), [&](const auto& n) { return n.first == code; });
                        if (it == s.next.end())
                            s.next.emplace_back(code, 1);
                        else
                            ++it->second;
                    }
                }
                if (code == Cursor::END) break;
                board.play(board.decode(code));
            }
        }
        before += snap.games();
        if (progress) progress->done = before;
    }

    OwnWalk walk(seen, options);
    walk.white = white;
    const chess::Board board;
    ScanBoard scan;
    std::vector<MoveNode> first;
    std::vector<std::string> line;
    if (scan.set(board)) {
        if (white)
            walk.own(board, scan, line, 0, 0, first);
        else
            walk.theirs(board, scan, line, 0, first);
        // The user's first move, whatever the opponent's before it, and its share.
        std::map<std::string, uint64_t> firsts;
        uint64_t all     = 0;
        const auto count = [&](const chess::Board& b, const ScanBoard& s) {
            if (const auto it = seen.find(s.key()); it != seen.end())
                for (const auto& [code, games] : it->second.next)
                    if (const auto move = moveOfCode(b, s, code)) {
                        firsts[chess::uci::moveToSan(b, *move)] += games;
                        all += games;
                    }
        };
        if (white) {
            count(board, scan);
        } else if (const auto it = seen.find(scan.key()); it != seen.end()) {
            for (const auto& [code, games] : it->second.next) {
                const auto move = moveOfCode(board, scan, code);
                if (!move) continue;
                auto b = board;
                b.makeMove<false>(*move);
                auto s = scan;
                s.play(scan.decode(code));
                count(b, s);
            }
        }
        for (const auto& [san, games] : firsts)
            if (out.first.empty() || games > firsts[out.first]) out.first = san;
        if (all > 0 && !out.first.empty())
            out.first_share = static_cast<double>(firsts[out.first]) / static_cast<double>(all);
    }
    out.rows      = std::move(walk.out.rows);
    out.unsettled = walk.out.unsettled;
    out.lines     = linesOf(first, options.side);
    out.positions = Repertoire(out.lines, options.side).size();
    return out;
}

OwnGames countOwnGames(const Snapshot& snapshot, const std::function<bool(std::string_view)>& user,
                       const std::atomic<bool>& cancel) {
    OwnGames out;
    const auto names = userNames(snapshot, user);
    if (std::none_of(names.begin(), names.end(), [](char c) { return c != 0; })) return out;
    for (GameId id = 0; id < snapshot.games(); ++id) {
        if ((id & 4095) == 0 && cancel) return out;
        if (snapshot.deleted(id)) continue;
        if (const auto w = userWhite(snapshot, id, names)) ++(*w ? out.white : out.black);
    }
    return out;
}

int lastMove(const Repertoire& repertoire) {
    int last = 0;
    for (const auto& [key, pos] : repertoire.positions()) {
        if (!pos.own || pos.moves.empty()) continue;
        ScanBoard scan;
        if (!scan.setFen(pos.fen, repertoire.chess960())) continue;
        last = std::max(last, scan.fullMove());
    }
    return last;
}

}  // namespace fcg::study
