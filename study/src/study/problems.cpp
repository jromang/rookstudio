#include "problems.hpp"

#include <algorithm>
#include <cctype>

namespace fcg::study {

namespace {

chess::Movelist legalMoves(const chess::Board& b) {
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, b);
    return moves;
}

bool givesMate(chess::Board& b, chess::Move m) {
    b.makeMove(m);
    const bool mate = b.inCheck() && legalMoves(b).empty();
    b.unmakeMove(m);
    return mate;
}

class Solver {
   public:
    explicit Solver(SolveProgress& p) : progress_(p) {}

    // The side to move mates within `n` moves, whatever the other does.
    bool mates(chess::Board& b, int n) {
        if (stopped()) return false;
        for (const auto m : legalMoves(b)) {
            if (n == 1) {
                if (givesMate(b, m)) return true;
                continue;
            }
            b.makeMove(m);
            const bool ok = forced(b, n);
            b.unmakeMove(m);
            if (ok) return true;
        }
        return false;
    }

    // After the attacker's move, the defender to move: the attacker mates within `n` moves counting the one just made.
    bool forced(chess::Board& b, int n) {
        progress_.nodes.fetch_add(1, std::memory_order_relaxed);
        const auto replies = legalMoves(b);
        if (replies.empty()) return b.inCheck();
        if (n <= 1) return false;
        for (const auto d : replies) {
            b.makeMove(d);
            const bool ok = mates(b, n - 1);
            b.unmakeMove(d);
            if (!ok) return false;
        }
        return true;
    }

    // The defences that refute the attacker's move just made (the attacker no longer mates within `n`), at most `most`.
    std::vector<chess::Move> refutations(chess::Board& b, int n, std::size_t most) {
        std::vector<chess::Move> out;
        const auto replies = legalMoves(b);
        if (replies.empty()) {
            if (!b.inCheck()) out.push_back(chess::Move::NO_MOVE);  // stalemate: refuted, by nothing to play
            return out;
        }
        if (n <= 1) {
            out.assign(replies.begin(), replies.begin() + std::min<std::size_t>(replies.size(), most + 1));
            return out;
        }
        for (const auto d : replies) {
            b.makeMove(d);
            const bool ok = mates(b, n - 1);
            b.unmakeMove(d);
            if (!ok) {
                out.push_back(d);
                if (out.size() > most) break;
            }
        }
        return out;
    }

    // The attacker's moves that mate within `n` (the first of them played now).
    std::vector<chess::Move> mating(chess::Board& b, int n) {
        std::vector<chess::Move> out;
        for (const auto m : legalMoves(b)) {
            if (n == 1) {
                if (givesMate(b, m)) out.push_back(m);
                continue;
            }
            b.makeMove(m);
            if (forced(b, n)) out.push_back(m);
            b.unmakeMove(m);
        }
        return out;
    }

    // Helpmate: the side to move plays, then the other; after the other's `n`-th move the first is mated.
    void help(chess::Board& b, int n, std::vector<chess::Move>& line, LineSolutions& out, std::size_t keep) {
        if (stopped()) return;
        progress_.nodes.fetch_add(1, std::memory_order_relaxed);
        for (const auto first : legalMoves(b)) {
            b.makeMove(first);
            line.push_back(first);
            for (const auto second : legalMoves(b)) {
                if (n == 1) {
                    if (givesMate(b, second)) {
                        ++out.count;
                        if (out.some.size() < keep) {
                            out.some.push_back(line);
                            out.some.back().push_back(second);
                        }
                    }
                    continue;
                }
                b.makeMove(second);
                line.push_back(second);
                help(b, n - 1, line, out, keep);
                line.pop_back();
                b.unmakeMove(second);
            }
            line.pop_back();
            b.unmakeMove(first);
        }
    }

    // Selfmate: after the side to move's move, every reply of the other leads to its mating within `n`: at its last,
    // every move it has mates.
    bool selfForced(chess::Board& b, int n) {
        progress_.nodes.fetch_add(1, std::memory_order_relaxed);
        if (stopped()) return false;
        const auto replies = legalMoves(b);
        if (replies.empty()) return false;  // it cannot mate: it has no move
        bool all_mate = true;
        for (const auto d : replies) {
            if (!givesMate(b, d)) {
                all_mate = false;
                break;
            }
        }
        if (all_mate) return true;
        if (n <= 1) return false;
        for (const auto d : replies) {
            if (givesMate(b, d)) continue;  // it mated earlier: done
            b.makeMove(d);
            bool ok = false;
            for (const auto m : legalMoves(b)) {
                b.makeMove(m);
                ok = selfForced(b, n - 1);
                b.unmakeMove(m);
                if (ok) break;
            }
            b.unmakeMove(d);
            if (!ok) return false;
        }
        return true;
    }

   private:
    bool stopped() const { return progress_.cancel.load(std::memory_order_relaxed); }
    SolveProgress& progress_;
};

}  // namespace

std::optional<Stipulation> parseStipulation(std::string_view text) {
    std::string t;
    for (const char c : text)
        if (!std::isspace(static_cast<unsigned char>(c)))
            t += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    Stipulation s;
    if (t.rfind("h#", 0) == 0) {
        s.kind = ProblemKind::Help;
        t      = t.substr(2);
    } else if (t.rfind("s#", 0) == 0) {
        s.kind = ProblemKind::Self;
        t      = t.substr(2);
    } else if (t.rfind('#', 0) == 0) {
        t = t.substr(1);
    } else {
        return std::nullopt;
    }
    if (t.empty() || t.size() > 1 || t[0] < '1' || t[0] > '8') return std::nullopt;
    s.moves = t[0] - '0';
    return s;
}

std::string stipulationText(const Stipulation& s) {
    const char* prefix = s.kind == ProblemKind::Help ? "h#" : s.kind == ProblemKind::Self ? "s#" : "#";
    return prefix + std::to_string(s.moves);
}

DirectMate solveDirect(chess::Board board, int moves, SolveProgress& progress, int tries_up_to) {
    DirectMate out;
    Solver solver(progress);
    const int n = std::max(1, moves);
    for (const auto m : legalMoves(board)) {
        if (progress.cancel) break;
        if (n == 1) {
            if (givesMate(board, m)) out.keys.push_back({m, false, {}, {}});
            continue;
        }
        board.makeMove(m);
        if (solver.forced(board, n)) {
            DirectMate::Key key;
            key.move = m;
            // Each defence, and the moves that keep the mate on.
            for (const auto d : legalMoves(board)) {
                board.makeMove(d);
                key.defences.push_back({d, solver.mating(board, n - 1)});
                board.unmakeMove(d);
            }
            out.keys.push_back(std::move(key));
        } else if (n <= tries_up_to) {
            // A try: one or two defences refute it.
            const auto refuted = solver.refutations(board, n, 2);
            if (!refuted.empty() && refuted.size() <= 2 && refuted.front() != chess::Move::NO_MOVE)
                out.tries.push_back({m, refuted});
        }
        board.unmakeMove(m);
    }
    // Each key's threat, were the defender to pass (none when the key gives check), and whether it is quiet.
    for (auto& key : out.keys) {
        key.quiet = !board.isCapture(key.move);
        board.makeMove(key.move);
        if (board.inCheck()) {
            key.quiet = false;
        } else if (n > 1) {
            board.makeNullMove();
            key.threats = solver.mating(board, n - 1);
            board.unmakeNullMove();
        }
        board.unmakeMove(key.move);
    }
    std::stable_sort(out.tries.begin(), out.tries.end(), [](const DirectMate::Try& a, const DirectMate::Try& b) {
        return a.refutations.size() < b.refutations.size();
    });
    return out;
}

LineSolutions solveHelp(chess::Board board, int moves, SolveProgress& progress, std::size_t keep) {
    LineSolutions out;
    Solver solver(progress);
    std::vector<chess::Move> line;
    solver.help(board, std::max(1, moves), line, out, keep);
    return out;
}

LineSolutions solveSelf(chess::Board board, int moves, SolveProgress& progress, std::size_t keep) {
    LineSolutions out;
    Solver solver(progress);
    for (const auto m : legalMoves(board)) {
        if (progress.cancel) break;
        board.makeMove(m);
        if (solver.selfForced(board, std::max(1, moves))) {
            ++out.count;
            if (out.some.size() < keep) out.some.push_back({m});
        }
        board.unmakeMove(m);
    }
    return out;
}

}  // namespace fcg::study
