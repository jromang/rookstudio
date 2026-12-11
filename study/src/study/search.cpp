#include "search.hpp"

#include <algorithm>
#include <bit>
#include <cctype>

#include <chess.hpp>

#include "comment_langs.hpp"
#include "game_tree.hpp"
#include "parallel.hpp"
#include "pgn_reader.hpp"
#include "query.hpp"
#include "signature.hpp"

namespace fcg::study {

namespace {

// The games a thread takes at a time: their search takes far less than a twentieth of a second.
constexpr uint64_t PART = 4096;

// Calls at(ply, board) for the start and after each move, up to ply `last`, until it returns true: true then.
template <typename At>
bool replay(std::span<const uint8_t> codes, uint32_t plies, uint32_t last, ScanBoard& board, At&& at) {
    Cursor cursor(codes, plies);
    for (uint32_t ply = 0;; ++ply) {
        if (at(ply, static_cast<const ScanBoard&>(board))) return true;
        if (ply >= last) return false;
        const int code = cursor.next(board);
        if (code == Cursor::END) return false;
        board.play(board.decode(code));
    }
}

// An annotated game read again with its variations and comments; none for a game without text, or one that does not
// read.
std::optional<GameTree> annotatedTree(const Snapshot& snap, GameId id, uint16_t flags) {
    // A variant's game (#215): the searches are chess's, its text never read as chess.
    if (!(flags & GAME_ANNOTATED) || variantGame(flags)) return std::nullopt;
    try {
        auto read = readPgnGame(importedPgn(snap.game(id)));
        return std::move(read.tree);
    } catch (...) {
        return std::nullopt;  // a text that does not read is no hit: never an exception on a search's thread
    }
}

// The ply of the game a variation leaves it at: its first ancestor's.
uint32_t leavesAt(const GameTree& tree, int line) {
    while (tree.variations[static_cast<std::size_t>(line)].parent >= 0)
        line = tree.variations[static_cast<std::size_t>(line)].parent;
    return static_cast<uint32_t>(std::max(0, tree.variations[static_cast<std::size_t>(line)].from));
}

// Calls at(ply, board) for each position of an annotated game's variations, the ply of the game where its variation
// leaves it, until it returns true: true then.
template <typename At>
bool inVariations(const Snapshot& snap, GameId id, uint16_t flags, At&& at) {
    const auto tree = annotatedTree(snap, id, flags);
    if (!tree) return false;
    const bool chess960 = (flags & GAME_CHESS960) != 0;
    for (int v = 0; v < static_cast<int>(tree->variations.size()); ++v) {
        const auto line   = lineOf(*tree, v);
        const auto& own   = tree->variations[static_cast<std::size_t>(v)].moves;
        const auto before = static_cast<int>(line.moves.size() - std::min(line.moves.size(), own.size()));
        auto board        = boardAt(line, chess960, before);
        const auto ply    = leavesAt(*tree, v);
        for (std::size_t i = static_cast<std::size_t>(before); i < line.moves.size(); ++i) {
            board.makeMove(line.moves[i].move);
            ScanBoard scan;
            if (!scan.set(board)) break;
            if (at(ply, static_cast<const ScanBoard&>(scan))) return true;
        }
    }
    return false;
}

bool samePosition(const ScanBoard& a, const ScanBoard& b) noexcept {
    if (a.key() != b.key() || a.sideToMove() != b.sideToMove()) return false;
    for (int side = 0; side < 2; ++side)
        for (int kind = PAWN; kind <= KING; ++kind)
            if (a.pieces(side, kind) != b.pieces(side, kind)) return false;
    return true;  // castling and en passant are in the key
}

std::optional<uint32_t> findPosition(const Snapshot& snap, GameId id, const PositionQuery& q, bool use_signature) {
    const auto& target = q.position;
    const auto m       = snap.gameMoves(id);
    uint32_t from = q.range.from, to = std::min(m.plies, q.range.to);
    bool main = from <= to;
    if (use_signature && main) {
        if (const auto signature = snap.signature(id)) {
            const auto window = plyWindow(*signature, m.plies, target);
            if (!window) {
                main = false;  // the variations may still have it
            } else {
                from = std::max(from, window->from);
                to   = std::min({window->to, m.plies, to});
            }
        }
    }
    std::optional<uint32_t> hit;
    if (main) {
        ScanBoard board;
        if (!startOf(snap, id, m.flags, board)) return std::nullopt;
        const uint32_t parity = static_cast<uint32_t>((target.sideToMove() + 2 - board.sideToMove()) % 2);
        replay(m.codes, m.plies, to, board, [&](uint32_t ply, const ScanBoard& b) {
            if (ply < from || ply % 2 != parity || !samePosition(b, target)) return false;
            hit = ply;
            return true;
        });
    }
    if (!hit && q.range.variations)
        inVariations(snap, id, m.flags, [&](uint32_t ply, const ScanBoard& b) {
            if (ply < q.range.from || ply > q.range.to || !samePosition(b, target)) return false;
            hit = ply;
            return true;
        });
    return hit;
}

bool materialFits(const ScanBoard& b, const MaterialQuery& q) noexcept {
    if (q.minors)
        for (int side = 0; side < 2; ++side)
            if (!(b.pieces(side, KNIGHT) | b.pieces(side, BISHOP))) return false;
    for (int side = 0; side < 2; ++side) {
        for (int kind = PAWN; kind <= QUEEN; ++kind) {
            const int count = std::popcount(b.pieces(side, kind));
            const int i     = side * 5 + kind;
            if (count < q.low[i] || count > q.high[i]) return false;
        }
    }
    return true;
}

std::optional<uint32_t> findMaterial(const Snapshot& snap, GameId id, const MaterialQuery& q, bool use_signature) {
    const auto m = snap.gameMoves(id);
    // The last position's material: the signature has it, else the game is replayed to its end.
    if (q.at_end) {
        if (use_signature) {
            if (const auto signature = snap.signature(id)) {
                for (std::size_t i = 0; i < 10; ++i)
                    if (signature->material[i] < q.low[i] || signature->material[i] > q.high[i]) return std::nullopt;
                if (q.minors)
                    for (std::size_t side = 0; side < 2; ++side)
                        if (signature->material[side * 5 + KNIGHT] + signature->material[side * 5 + BISHOP] == 0)
                            return std::nullopt;
                return m.plies;
            }
        }
        ScanBoard board;
        if (!startOf(snap, id, m.flags, board)) return std::nullopt;
        uint32_t last = 0;
        ScanBoard end = board;
        replay(m.codes, m.plies, m.plies, board, [&](uint32_t ply, const ScanBoard& b) {
            last = ply;
            end  = b;
            return false;
        });
        return materialFits(end, q) ? std::optional<uint32_t>(last) : std::nullopt;
    }
    if (use_signature) {
        if (const auto signature = snap.signature(id)) {
            // A side's pawns and men all told, and without promotions each kind, never go below the end's.
            for (int side = 0; side < 2; ++side) {
                int ending = 0, most = 0;
                for (int kind = PAWN; kind <= QUEEN; ++kind) {
                    const int i = side * 5 + kind;
                    if ((kind == PAWN || !signature->promoted) && signature->material[i] > q.high[i])
                        return std::nullopt;
                    ending += signature->material[i];
                    most += q.high[i];
                }
                if (ending > most) return std::nullopt;
            }
        }
    }
    ScanBoard board;
    if (!startOf(snap, id, m.flags, board)) return std::nullopt;
    const uint32_t needed = std::max<uint32_t>(1, q.plies);
    uint32_t run = 0, first = 0;
    std::optional<uint32_t> hit;
    replay(m.codes, m.plies, m.plies, board, [&](uint32_t ply, const ScanBoard& b) {
        if (!materialFits(b, q)) {
            run = 0;
            return false;
        }
        if (run++ == 0) first = ply;
        if (run < needed) return false;
        hit = first;
        return true;
    });
    return hit;
}

bool patternFits(const ScanBoard& b, const PatternQuery& q) noexcept {
    if (q.side_to_move >= 0 && b.sideToMove() != q.side_to_move) return false;
    if (b.occupied() & q.empty) return false;
    for (int side = 0; side < 2; ++side) {
        for (int kind = PAWN; kind <= KING; ++kind) {
            const uint64_t wanted = q.men[side][kind];
            if ((b.pieces(side, kind) & wanted) != wanted) return false;
        }
        if (q.only_these_pawns[side] && b.pieces(side, PAWN) != q.men[side][PAWN]) return false;
    }
    return true;
}

// The plies at which a game may show a pattern, as its signature tells: its home pawns' squares, and its pawns when a
// side has only those given.
std::optional<PlyWindow> patternWindow(const GameSignature& game, uint32_t plies, const PatternQuery& q) {
    int64_t from = 0, to = plies;
    for (int e = 0; e < 16; ++e) {
        const int side      = e < 8 ? WHITE_SIDE : BLACK_SIDE;
        const uint64_t bit  = uint64_t{1} << GameSignature::square(e);
        const bool its_pawn = (q.men[side][PAWN] & bit) != 0;
        bool something_else = (q.empty & bit) != 0 || (q.only_these_pawns[side] && !its_pawn);
        for (int s = 0; s < 2; ++s)
            for (int kind = PAWN; kind <= KING; ++kind)
                if ((s != side || kind != PAWN) && (q.men[s][kind] & bit)) something_else = true;
        const uint8_t gone = game.home[e];
        if (its_pawn) {
            if (gone != GameSignature::STAYED) to = std::min<int64_t>(to, int64_t{gone} - 1);
        } else if (something_else) {
            from = std::max<int64_t>(from, gone);
        }
    }
    for (int side = 0; side < 2; ++side) {
        const uint8_t ending = game.material[side * 5 + PAWN];
        if (q.only_these_pawns[side] && ending < 15 && std::popcount(q.men[side][PAWN]) < ending) return std::nullopt;
    }
    if (from > to) return std::nullopt;
    return PlyWindow{static_cast<uint32_t>(from), static_cast<uint32_t>(to)};
}

std::optional<uint32_t> findPattern(const Snapshot& snap, GameId id, const PatternQuery& q, bool use_signature) {
    const auto m  = snap.gameMoves(id);
    uint32_t from = q.range.from, to = std::min(m.plies, q.range.to);
    bool main = from <= to;
    if (use_signature && main) {
        if (const auto signature = snap.signature(id)) {
            const auto window = patternWindow(*signature, m.plies, q);
            if (!window) {
                main = false;  // the variations may still have it
            } else {
                from = std::max(from, window->from);
                to   = std::min({window->to, m.plies, to});
            }
        }
    }
    std::optional<uint32_t> hit;
    if (main) {
        ScanBoard board;
        if (!startOf(snap, id, m.flags, board)) return std::nullopt;
        replay(m.codes, m.plies, to, board, [&](uint32_t ply, const ScanBoard& b) {
            if (ply < from || !patternFits(b, q)) return false;
            hit = ply;
            return true;
        });
    }
    if (!hit && q.range.variations)
        inVariations(snap, id, m.flags, [&](uint32_t ply, const ScanBoard& b) {
            if (ply < q.range.from || ply > q.range.to || !patternFits(b, q)) return false;
            hit = ply;
            return true;
        });
    return hit;
}

// ---------------------------------------------------------------------------------------------------------------
// Patterns of the language

// A name's man followed through a move: where it goes, or gone when the move takes it.
void follow(Binding& b, const ScanBoard& before, const CodedMove& move) noexcept {
    if (move.flags & MOVE_NULL) return;
    if (move.flags & (MOVE_SHORT_CASTLE | MOVE_LONG_CASTLE)) {
        const int rank    = before.sideToMove() == WHITE_SIDE ? 0 : 7;
        const bool short_ = (move.flags & MOVE_SHORT_CASTLE) != 0;
        const int king_to = rank * 8 + (short_ ? 6 : 2);
        const int rook_to = rank * 8 + (short_ ? 5 : 3);
        for (auto& s : b.square) {
            if (s == move.from)
                s = static_cast<int8_t>(king_to);
            else if (s == move.to)
                s = static_cast<int8_t>(rook_to);
        }
        return;
    }
    int taken = -1;
    if (move.flags & MOVE_EN_PASSANT)
        taken = move.to + (before.sideToMove() == WHITE_SIDE ? -8 : 8);
    else if (before.on(move.to) != 0)
        taken = move.to;
    for (auto& s : b.square) {
        if (s < 0) continue;
        if (s == taken) s = -1;
        if (s == move.from) s = static_cast<int8_t>(move.to);
    }
}

// The plies a game may show the first position of a pattern at, as its signature tells: the men it needs on their
// squares.
std::optional<PlyWindow> relationWindow(const GameSignature& game, uint32_t plies, const PatternMatcher& m) {
    const auto& needs = m.needs();
    PatternQuery q;
    q.men              = needs.men;
    q.empty            = needs.empty;
    q.only_these_pawns = needs.only_these_pawns;
    q.side_to_move     = needs.side_to_move;
    return patternWindow(game, plies, q);
}

// Whether the steps of a line from `k` on follow the position `board` at ply `ply`, the names bound as `binding`.
// `moves`: the game's moves as far as they were read; `plies`: its length, whose last position alone can be mate.
bool followLine(const PatternMatcher& m, std::size_t k, ScanBoard board, Binding binding, uint32_t ply,
                const std::vector<CodedMove>& moves, uint32_t plies) {
    const auto& steps = m.pattern().line;
    if (k == steps.size()) return true;
    const auto& step = steps[k];
    for (uint32_t gap = 0; gap <= step.max_gap; ++gap) {
        if (ply >= moves.size()) return false;
        const auto& move = moves[ply];
        ScanBoard after  = board;
        after.play(move);
        Binding followed = binding;
        follow(followed, board, move);
        if (gap >= step.min_gap && (!step.move || m.moveFits(*step.move, board, move, binding)) &&
            m.holds(step.conditions, after, followed, ply + 1 == plies) &&
            followLine(m, k + 1, after, followed, ply + 1, moves, plies))
            return true;
        board   = after;
        binding = followed;
        ++ply;
    }
    return false;
}

std::optional<uint32_t> findRelation(const Snapshot& snap, GameId id, const PatternMatcher& m, bool use_signature) {
    const auto g  = snap.gameMoves(id);
    uint32_t from = 0, to = g.plies;
    if (use_signature) {
        if (const auto signature = snap.signature(id)) {
            const auto window = relationWindow(*signature, g.plies, m);
            if (!window) return std::nullopt;
            from = window->from;
            to   = std::min(window->to, g.plies);
        }
    }
    ScanBoard board;
    if (!startOf(snap, id, g.flags, board)) return std::nullopt;
    const auto& steps = m.pattern().line;
    if (steps.empty()) {
        // Mate and stalemate: the last position only.
        if (m.asksMate() && (to < g.plies || from > g.plies)) return std::nullopt;
        if (m.asksMate()) from = g.plies;
        std::optional<uint32_t> hit;
        replay(g.codes, g.plies, to, board, [&](uint32_t ply, const ScanBoard& b) {
            if (ply < from || !m.first(b, ply == g.plies, [](const Binding&) { return true; })) return false;
            hit = ply;
            return true;
        });
        return hit;
    }
    // A line: the first positions that fit, with their bindings, then the steps after each, in order.
    uint32_t span = 0;
    for (const auto& s : steps) span += s.max_gap + 1;
    const uint32_t last = std::min<uint32_t>(g.plies, to + span);
    struct Candidate {
        uint32_t ply;
        ScanBoard board;
        Binding binding;
    };
    thread_local std::vector<CodedMove> moves;
    thread_local std::vector<Candidate> candidates;
    moves.clear();
    candidates.clear();
    Cursor cursor(g.codes, g.plies);
    for (uint32_t ply = 0;; ++ply) {
        if (ply >= from && ply <= to)
            m.first(board, ply == g.plies, [&](const Binding& b) {
                candidates.push_back({ply, board, b});
                return false;  // every binding
            });
        if (ply >= last) break;
        const int code = cursor.next(board);
        if (code == Cursor::END) break;
        const auto move = board.decode(code);
        moves.push_back(move);
        board.play(move);
    }
    for (const auto& c : candidates)
        if (followLine(m, 0, c.board, c.binding, c.ply, moves, g.plies)) return c.ply;
    return std::nullopt;
}

// ---------------------------------------------------------------------------------------------------------------
// A man's route

struct Found {
    std::optional<uint32_t> ply;
    uint8_t level    = 0;
    bool started     = false;
    int next         = -1;
    uint32_t variant = UINT32_MAX;
    std::vector<std::vector<uint8_t>> parted;
};

// Where a move takes the man on `square`, if it moves it: a castling moves the king and its rook.
int destinationOf(const ScanBoard& before, const CodedMove& move, int square) noexcept {
    if (move.flags & MOVE_NULL) return -1;
    if (move.flags & (MOVE_SHORT_CASTLE | MOVE_LONG_CASTLE)) {
        const int rank    = before.sideToMove() == WHITE_SIDE ? 0 : 7;
        const bool short_ = (move.flags & MOVE_SHORT_CASTLE) != 0;
        if (square == move.from) return rank * 8 + (short_ ? 6 : 2);
        if (square == move.to) return rank * 8 + (short_ ? 5 : 3);
        return -1;
    }
    return square == move.from ? move.to : -1;
}

// The square a move takes a man on, -1 for none.
int takenBy(const ScanBoard& before, const CodedMove& move) noexcept {
    if (move.flags & (MOVE_NULL | MOVE_SHORT_CASTLE | MOVE_LONG_CASTLE)) return -1;
    if (move.flags & MOVE_EN_PASSANT) return move.to + (before.sideToMove() == WHITE_SIDE ? -8 : 8);
    return before.on(move.to) != 0 ? move.to : -1;
}

Found findManoeuvre(const Snapshot& snap, GameId id, const ManoeuvreQuery& q, bool use_signature, bool stats) {
    Found found;
    if (q.route.size() < 2) return found;
    const auto g   = snap.gameMoves(id);
    uint32_t start = 0;
    if (q.from) {
        const auto at = findPosition(snap, id, PositionQuery{*q.from, {}}, use_signature);
        if (!at) return found;
        start = *at;
    }
    ScanBoard board;
    if (!startOf(snap, id, g.flags, board)) return found;
    const auto man = static_cast<uint8_t>(1 + q.kind + 6 * q.side);
    struct Attempt {
        int square;        // the man followed (same_man), else the last square reached
        std::size_t next;  // the route's square it goes to next
        uint32_t moves;    // the side's moves since it set off
    };
    std::vector<Attempt> attempts;
    std::vector<std::vector<uint8_t>> parted;
    int done_on = -1;  // the route done: the square of its man, whose next move is looked for
    Cursor cursor(g.codes, g.plies);
    for (uint32_t ply = 0;; ++ply) {
        const int code = cursor.next(board);
        if (code == Cursor::END) break;
        const auto move = board.decode(code);
        if (ply >= start) {
            const bool ours = board.sideToMove() == q.side;
            if (done_on >= 0) {
                // After the route: the man's next move, unless it is taken first.
                if (ours) {
                    const int to = destinationOf(board, move, done_on);
                    if (to >= 0) {
                        found.next = to;
                        break;
                    }
                } else if (takenBy(board, move) == done_on) {
                    break;
                }
            } else if (ours) {
                const bool moving_kind = board.on(move.from) == man && !(move.flags & MOVE_NULL);
                for (auto a = attempts.begin(); a != attempts.end();) {
                    bool keep = true;
                    ++a->moves;
                    int to = -1;
                    if (q.same_man)
                        to = destinationOf(board, move, a->square);
                    else if (moving_kind)
                        to = destinationOf(board, move, move.from);
                    if (to >= 0 && to == q.route[a->next]) {
                        a->square = to;
                        ++a->next;
                    } else if (q.same_man && to >= 0) {
                        if (stats) {  // the man left the route: a route parted from it
                            std::vector<uint8_t> r(q.route.begin(), q.route.begin() + static_cast<long>(a->next));
                            r.push_back(static_cast<uint8_t>(to));
                            if (std::find(parted.begin(), parted.end(), r) == parted.end())
                                parted.push_back(std::move(r));
                        }
                        keep = false;
                    } else if (!q.others_between) {
                        keep = false;
                    }
                    if (keep && a->moves > q.within) keep = false;
                    if (keep && a->next == q.route.size()) {
                        found.ply = ply + 1;
                        done_on   = a->square;
                        break;
                    }
                    a = keep ? a + 1 : attempts.erase(a);
                }
                // A man of that kind setting off along the route.
                if (!found.ply && moving_kind && move.from == q.route[0]) {
                    const int to = destinationOf(board, move, move.from);
                    if (to == q.route[1]) {
                        found.started = true;
                        if (q.route.size() == 2) {
                            found.ply = ply + 1;
                            done_on   = to;
                        } else {
                            attempts.push_back({to, 2, 1});
                        }
                    }
                }
                if (found.ply && !stats) break;
            } else if (q.same_man) {
                // The opponent's move: a man followed that it takes is gone.
                const int taken = takenBy(board, move);
                if (taken >= 0) std::erase_if(attempts, [&](const Attempt& a) { return a.square == taken; });
            }
        }
        board.play(move);
    }
    if (stats) found.parted = std::move(parted);
    return found;
}

// ---------------------------------------------------------------------------------------------------------------
// A pawn structure

inline uint64_t mirrored(uint64_t b) noexcept { return __builtin_bswap64(b); }  // the board turned: a2 to a7

inline int sideDistance(uint64_t wanted, uint64_t pawns) noexcept {
    return std::max(std::popcount(wanted & ~pawns), std::popcount(pawns & ~wanted));
}

// How near a position's pawns are to the structure: the pawns of difference, as asked or with the colours reversed.
struct Nearness {
    int level    = 99;
    bool reverse = false;  // the reversed colours are the nearer
};

Nearness nearness(const StructureQuery& q, uint64_t white, uint64_t black) noexcept {
    const auto as_is = [&](uint64_t w, uint64_t b) {
        if (q.both_sides) return sideDistance(q.pawns[0], w) + sideDistance(q.pawns[1], b);
        return q.side == WHITE_SIDE ? sideDistance(q.pawns[0], w) : sideDistance(q.pawns[1], b);
    };
    Nearness n{as_is(white, black), false};
    if (q.reversed) {
        const int r = as_is(mirrored(black), mirrored(white));
        if (r < n.level) n = {r, true};
    }
    return n;
}

// The plies a game may hold a structure at, as its signature tells: a pawn of the structure on its starting square
// is there until it leaves, a starting square the structure leaves empty holds its pawn until then; the end's pawns
// bound how few a position has.
std::optional<PlyWindow> structureWindow(const GameSignature& game, uint32_t plies, const StructureQuery& q) {
    std::optional<PlyWindow> window;
    for (const bool reverse : {false, true}) {
        if (reverse && !q.reversed) break;
        // The structure as the game's colours see it.
        const std::array<uint64_t, 2> wanted =
            reverse ? std::array<uint64_t, 2>{mirrored(q.pawns[1]), mirrored(q.pawns[0])} : q.pawns;
        // The bound changes where a pawn leaves its square, and after ply 254 (where a pawn told as staying may go).
        std::vector<uint32_t> cuts{0, plies + 1};
        for (const auto gone : game.home)
            if (gone != 0 && gone != GameSignature::STAYED) cuts.push_back(gone);
        if (plies >= 255) cuts.push_back(255);
        std::sort(cuts.begin(), cuts.end());
        cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
        for (std::size_t c = 0; c + 1 < cuts.size(); ++c) {
            const uint32_t ply = cuts[c];
            if (ply > plies) break;
            int bound = 0;
            for (int side = 0; side < 2; ++side) {
                const bool compared = q.both_sides || (reverse ? side != q.side : side == q.side);
                if (!compared) continue;
                int missing = 0, extra = 0;
                for (int e = side * 8; e < side * 8 + 8; ++e) {
                    const uint8_t gone = game.home[e];
                    if (gone == 0) continue;
                    const bool wants      = (wanted[static_cast<std::size_t>(side)] >> GameSignature::square(e)) & 1;
                    const bool there      = gone == GameSignature::STAYED ? ply <= 254 : ply < gone;
                    const bool known_gone = gone != GameSignature::STAYED && ply >= gone;
                    if (wants && known_gone) ++missing;
                    if (!wants && there) ++extra;
                }
                const int ending = game.material[static_cast<std::size_t>(side) * 5 + PAWN];
                const int fewest = ending < 15 ? ending - std::popcount(wanted[static_cast<std::size_t>(side)]) : 0;
                bound += std::max({missing, extra, fewest});
            }
            if (bound > q.distance) continue;
            const uint32_t last = cuts[c + 1] - 1;
            if (!window)
                window = PlyWindow{ply, last};
            else {
                window->from = std::min(window->from, ply);
                window->to   = std::max(window->to, last);
            }
        }
    }
    return window;
}

Found findStructure(const Snapshot& snap, GameId id, const StructureQuery& q, bool use_signature, bool stats) {
    Found found;
    const auto g  = snap.gameMoves(id);
    uint32_t from = 0, to = g.plies;
    if (use_signature) {
        if (const auto signature = snap.signature(id)) {
            const auto window = structureWindow(*signature, g.plies, q);
            if (!window) return found;
            from = window->from;
            to   = std::min(window->to, g.plies);
        }
    }
    ScanBoard board;
    if (!startOf(snap, id, g.flags, board)) return found;
    const uint32_t needed = std::max<uint32_t>(1, q.plies);
    // For each level up to the distance: the run of positions in a row at that level or nearer, and where it began.
    std::array<uint32_t, 3> run{}, began{};
    std::array<uint64_t, 3> first_white{}, first_black{};
    std::array<bool, 3> first_reverse{};
    int best = 99;
    replay(g.codes, g.plies, to, board, [&](uint32_t ply, const ScanBoard& b) {
        if (ply < from) return false;
        const uint64_t white = b.pieces(WHITE_SIDE, PAWN), black = b.pieces(BLACK_SIDE, PAWN);
        const auto n = nearness(q, white, black);
        for (int level = 0; level <= q.distance && level < best; ++level) {
            if (n.level > level) {
                run[static_cast<std::size_t>(level)] = 0;
                continue;
            }
            auto& r = run[static_cast<std::size_t>(level)];
            if (r++ == 0) {
                began[static_cast<std::size_t>(level)]         = ply;
                first_white[static_cast<std::size_t>(level)]   = white;
                first_black[static_cast<std::size_t>(level)]   = black;
                first_reverse[static_cast<std::size_t>(level)] = n.reverse;
            }
            if (r >= needed) {
                best      = level;
                found.ply = began[static_cast<std::size_t>(level)];
                break;
            }
        }
        return best == 0;
    });
    if (!found.ply) return found;
    found.level = static_cast<uint8_t>(best);
    if (stats && best == 1) {
        // What differs, in the structure's colours.
        const auto l   = static_cast<std::size_t>(best);
        const bool rev = first_reverse[l];
        const std::array<uint64_t, 2> pawns =
            rev ? std::array<uint64_t, 2>{mirrored(first_black[l]), mirrored(first_white[l])}
                : std::array<uint64_t, 2>{first_white[l], first_black[l]};
        for (int side = 0; side < 2; ++side) {
            const uint64_t gone  = q.pawns[static_cast<std::size_t>(side)] & ~pawns[static_cast<std::size_t>(side)];
            const uint64_t added = pawns[static_cast<std::size_t>(side)] & ~q.pawns[static_cast<std::size_t>(side)];
            if (!q.both_sides && side != q.side) continue;
            if (!gone && !added) continue;
            found.variant = variantKey(side, gone ? __builtin_ctzll(gone) : 64, added ? __builtin_ctzll(added) : 64);
        }
    }
    return found;
}

// ---------------------------------------------------------------------------------------------------------------
// The text of a game (#167)

// Whether `word` is in `text` (both folded), as a whole word when asked: no letter or figure on either side.
bool hasWord(std::string_view text, std::string_view word, bool whole) {
    if (word.empty()) return true;
    const auto letter = [](char c) {
        const auto u = static_cast<unsigned char>(c);
        return u >= 0x80 || std::isalnum(u);
    };
    for (std::size_t at = text.find(word); at != std::string_view::npos; at = text.find(word, at + 1)) {
        if (!whole) return true;
        const bool before = at > 0 && letter(text[at - 1]);
        const bool after  = at + word.size() < text.size() && letter(text[at + word.size()]);
        if (!before && !after) return true;
    }
    return false;
}

std::optional<uint32_t> findText(const Snapshot& snap, GameId id, const TextQuery& q) {
    const auto m    = snap.gameMoves(id);
    const auto tree = annotatedTree(snap, id, m.flags);
    if (!tree) return std::nullopt;
    if (q.variations && tree->variations.empty()) return std::nullopt;
    // The comments and the symbols, by the ply of the game they belong to.
    std::vector<std::pair<uint32_t, std::string>> comments;
    std::vector<std::pair<uint32_t, uint8_t>> nags;
    // Every language of a comment (#190): a word of one the reader does not see is found too.
    const auto take = [&](uint32_t ply, const MoveNotes& notes) {
        for (const auto place : {CommentPlace::Before, CommentPlace::After, CommentPlace::Assistant})
            if (hasText(untaggedOf(notes, place), langsOf(notes, place)))
                comments.emplace_back(ply, foldText(allText(untaggedOf(notes, place), langsOf(notes, place))));
        for (const auto n : notes.nags) nags.emplace_back(ply, n);
    };
    if (hasText(tree->main.pre_comment, tree->main.pre_langs))
        comments.emplace_back(0, foldText(allText(tree->main.pre_comment, tree->main.pre_langs)));
    for (std::size_t i = 0; i < tree->main.moves.size(); ++i)
        take(static_cast<uint32_t>(i + 1), tree->main.moves[i].notes);
    for (int v = 0; v < static_cast<int>(tree->variations.size()); ++v)
        for (const auto& move : tree->variations[static_cast<std::size_t>(v)].moves)
            take(leavesAt(*tree, v), move.notes);
    if (q.comments && comments.empty()) return std::nullopt;
    std::optional<uint32_t> first;
    const auto earliest = [&](uint32_t ply) { first = first ? std::min(*first, ply) : ply; };
    if (q.nag) {
        bool found = false;
        for (const auto& [ply, n] : nags)
            if (n == q.nag) {
                earliest(ply);
                found = true;
            }
        if (!found) return std::nullopt;
    }
    if (!q.words.empty()) {
        std::size_t found = 0;
        for (const auto& word : q.words) {
            std::optional<uint32_t> at;
            for (const auto& [ply, text] : comments)
                if (hasWord(text, word, q.whole) && (!at || ply < *at)) at = ply;
            if (at) {
                ++found;
                earliest(*at);
            }
        }
        if (q.any ? found == 0 : found < q.words.size()) return std::nullopt;
    }
    return first.value_or(0);
}

// ---------------------------------------------------------------------------------------------------------------
// The character of a position (#168)

constexpr uint64_t FILE_A = 0x0101010101010101ULL;
inline uint64_t fileMask(int file) noexcept { return FILE_A << file; }
constexpr uint64_t QUEEN_WING = 0x0F0F0F0F0F0F0F0FULL;  // files a to d
constexpr uint64_t KING_WING  = ~QUEEN_WING;            // e to h
constexpr uint64_t FAR_QUEEN  = 0x0707070707070707ULL;  // a to c
constexpr uint64_t FAR_KING   = 0xE0E0E0E0E0E0E0E0ULL;  // f to h
constexpr uint64_t LIGHT      = 0x55AA55AA55AA55AAULL;  // the light squares (a1 is dark)

// The squares in front of a pawn of `side` on `square`, on its file and the files beside (where it is passed).
uint64_t frontSpan(int side, int square) noexcept {
    const int file = square % 8, rank = square / 8;
    uint64_t files = fileMask(file);
    if (file > 0) files |= fileMask(file - 1);
    if (file < 7) files |= fileMask(file + 1);
    uint64_t ahead = 0;
    for (int r = 0; r < 8; ++r)
        if (side == WHITE_SIDE ? r > rank : r < rank) ahead |= 0xFFULL << (8 * r);
    return files & ahead;
}

bool sideWeakness(const ScanBoard& b, const CharacterQuery& q) noexcept {
    const int s = q.side, o = 1 - q.side;
    const uint64_t own = b.pieces(s, PAWN), theirs = b.pieces(o, PAWN);
    const auto isolatedOn = [&](int file) {
        if (!(own & fileMask(file))) return false;
        uint64_t beside = 0;
        if (file > 0) beside |= fileMask(file - 1);
        if (file < 7) beside |= fileMask(file + 1);
        return !(own & beside);
    };
    if (q.doubled) {
        bool any = false;
        for (int f = 0; f < 8; ++f) any = any || std::popcount(own & fileMask(f)) >= 2;
        if (!any) return false;
    }
    if (q.isolated) {
        bool any = false;
        for (int f = 0; f < 8; ++f) any = any || isolatedOn(f);
        if (!any) return false;
    }
    if (q.iqp && !isolatedOn(3)) return false;
    if (q.passed) {
        bool any = false;
        for (uint64_t p = own; p; p &= p - 1) any = any || !(theirs & frontSpan(s, std::countr_zero(p)));
        if (!any) return false;
    }
    if (q.queen_majority && std::popcount(own & QUEEN_WING) <= std::popcount(theirs & QUEEN_WING)) return false;
    if (q.king_majority && std::popcount(own & KING_WING) <= std::popcount(theirs & KING_WING)) return false;
    return true;
}

bool bishopsFit(const ScanBoard& b, const CharacterQuery& q) noexcept {
    using B              = CharacterQuery::Bishops;
    const uint64_t white = b.pieces(WHITE_SIDE, BISHOP), black = b.pieces(BLACK_SIDE, BISHOP);
    switch (q.bishops) {
        case B::Any:
            return true;
        case B::Opposite:
            return std::popcount(white) == 1 && std::popcount(black) == 1 &&
                   static_cast<bool>(white & LIGHT) != static_cast<bool>(black & LIGHT);
        case B::Pair: {
            const uint64_t pair = b.pieces(q.side, BISHOP);
            return (pair & LIGHT) && (pair & ~LIGHT) && b.pieces(1 - q.side, BISHOP) == 0 &&
                   b.pieces(1 - q.side, KNIGHT) != 0;
        }
        case B::Good:
        case B::Bad: {
            // One bishop; its own pawns on its colour: more than half, one of them blocked, a bad bishop; a third
            // at most, a good one.
            const uint64_t bishop = b.pieces(q.side, BISHOP);
            if (std::popcount(bishop) != 1) return false;
            const uint64_t colour = (bishop & LIGHT) ? LIGHT : ~LIGHT;
            const uint64_t pawns  = b.pieces(q.side, PAWN);
            const int all = std::popcount(pawns), on = std::popcount(pawns & colour);
            if (all == 0) return false;
            if (q.bishops == B::Good) return on * 3 <= all;
            const uint64_t in_front = q.side == WHITE_SIDE ? (pawns & colour) << 8 : (pawns & colour) >> 8;
            return on * 2 > all && (in_front & b.occupied());
        }
    }
    return true;
}

}  // namespace

bool hasCharacter(const ScanBoard& b, const CharacterQuery& q) noexcept {
    using W              = CharacterQuery::Wings;
    using C              = CharacterQuery::Centre;
    const uint64_t white = b.pieces(WHITE_SIDE, PAWN), black = b.pieces(BLACK_SIDE, PAWN), pawns = white | black;
    switch (q.wings) {
        case W::Any:
            break;
        case W::One:
            if (!pawns || ((pawns & QUEEN_WING) && (pawns & KING_WING))) return false;
            break;
        case W::Both:
            if (!(pawns & FAR_QUEEN) || !(pawns & FAR_KING)) return false;
            break;
        case W::Symmetric:
            if (!white || __builtin_bswap64(white) != black) return false;
            break;
    }
    const uint64_t centre_files = fileMask(3) | fileMask(4);
    switch (q.centre) {
        case C::Any:
            break;
        case C::Open:
            if (pawns & centre_files) return false;
            break;
        case C::Blocked:
        case C::Tension: {
            // Blocked: a white pawn of the d or e file with a black one just in front; tension: pawns of the c to f
            // files that can take each other.
            const uint64_t wide  = centre_files | fileMask(2) | fileMask(5);
            const uint64_t w     = white & wide;
            const uint64_t takes = ((w & ~fileMask(0)) << 7 | (w & ~fileMask(7)) << 9) & black;
            const bool blocked   = ((white & centre_files) << 8) & black;
            if (q.centre == C::Blocked && (!blocked || takes)) return false;
            if (q.centre == C::Tension && !takes) return false;
            break;
        }
    }
    const bool weakness = q.doubled || q.isolated || q.iqp || q.passed || q.queen_majority || q.king_majority;
    if (weakness && !sideWeakness(b, q)) return false;
    return bishopsFit(b, q);
}

namespace {

std::optional<uint32_t> findCharacter(const Snapshot& snap, GameId id, const CharacterQuery& q) {
    using When   = CharacterQuery::When;
    const auto m = snap.gameMoves(id);
    ScanBoard board;
    if (!startOf(snap, id, m.flags, board)) return std::nullopt;
    const uint32_t needed = q.when == When::Run ? std::max<uint32_t>(1, q.ply) : 1;
    uint32_t run = 0, first = 0, last = 0;
    std::optional<uint32_t> hit;
    bool end_fits = false;
    replay(m.codes, m.plies, m.plies, board, [&](uint32_t ply, const ScanBoard& b) {
        last = ply;
        if (q.when == When::AtPly && ply != q.ply) return ply > q.ply;
        const bool fits = hasCharacter(b, q);
        if (q.when == When::End) {
            end_fits = fits;
            return false;
        }
        if (!fits) {
            run = 0;
            return q.when == When::AtPly;
        }
        if (run++ == 0) first = ply;
        if (run < needed) return false;
        hit = first;
        return true;
    });
    if (q.when == When::End && end_fits) return last;
    return hit;
}

// ---------------------------------------------------------------------------------------------------------------
// Games like another (#169)

// The files of a king's wing: a to c, or f to h; -1 for the centre.
int kingWing(uint64_t king) noexcept {
    if (!king) return -1;
    const int file = std::countr_zero(king) % 8;
    return file <= 2 ? 0 : file >= 5 ? 1 : -1;
}

// `side`'s pawns gone up on `wing` (its fourth rank and beyond).
int stormers(const ScanBoard& b, int side, int wing) noexcept {
    const uint64_t files = wing == 0 ? 0x0707070707070707ULL : 0xE0E0E0E0E0E0E0E0ULL;
    int n                = 0;
    for (uint64_t p = b.pieces(side, PAWN) & files; p; p &= p - 1) {
        const int rank = std::countr_zero(p) / 8;
        if (side == WHITE_SIDE ? rank >= 3 : rank <= 4) ++n;
    }
    return n;
}

std::optional<uint32_t> findLike(const Snapshot& snap, GameId id, const LikeQuery& q) {
    const auto m = snap.gameMoves(id);
    ScanBoard board;
    if (!startOf(snap, id, m.flags, board)) return std::nullopt;
    std::optional<uint32_t> hit;
    replay(m.codes, m.plies, m.plies, board, [&](uint32_t ply, const ScanBoard& b) {
        if (!isLike(b, q)) return false;
        hit = ply;
        return true;
    });
    return hit;
}

std::optional<uint32_t> findCurve(const Snapshot& snap, GameId id, const CurveQuery& q) {
    const auto flags = snap.gameMoves(id).flags;
    if (!(flags & GAME_EVALS) || variantGame(flags)) return std::nullopt;  // a variant's evaluations (#215)
    const auto game = snap.game(id);
    std::vector<int> evals;
    for (const auto e : game.evals)
        if (e != ImportedGame::NO_EVAL) evals.push_back(e);
    const auto curve = curveOf(evals);
    if (!curve) return std::nullopt;
    int sum = 0;
    for (std::size_t i = 0; i < 10; ++i) sum += std::abs((*curve)[i] - q.curve[i]);
    if (sum / 10 > q.apart) return std::nullopt;
    return 0u;
}

Found find(const Snapshot& snapshot, GameId id, const SearchQuery& query, bool use_signature, bool stats) {
    Found f;
    if (const auto* p = std::get_if<PositionQuery>(&query))
        f.ply = findPosition(snapshot, id, *p, use_signature);
    else if (const auto* m = std::get_if<MaterialQuery>(&query))
        f.ply = findMaterial(snapshot, id, *m, use_signature);
    else if (const auto* t = std::get_if<PatternQuery>(&query))
        f.ply = findPattern(snapshot, id, *t, use_signature);
    else if (const auto* r = std::get_if<RelationQuery>(&query))
        f.ply = r->matcher ? findRelation(snapshot, id, *r->matcher, use_signature) : std::nullopt;
    else if (const auto* route = std::get_if<ManoeuvreQuery>(&query))
        f = findManoeuvre(snapshot, id, *route, use_signature, stats);
    else if (const auto* text = std::get_if<TextQuery>(&query))
        f.ply = findText(snapshot, id, *text);
    else if (const auto* character = std::get_if<CharacterQuery>(&query))
        f.ply = findCharacter(snapshot, id, *character);
    else if (const auto* like = std::get_if<LikeQuery>(&query))
        f.ply = findLike(snapshot, id, *like);
    else if (const auto* curve = std::get_if<CurveQuery>(&query))
        f.ply = findCurve(snapshot, id, *curve);
    else
        f = findStructure(snapshot, id, std::get<StructureQuery>(query), use_signature, stats);
    return f;
}

}  // namespace

void SearchStats::add(const SearchStats& o) {
    for (std::size_t i = 0; i < results.size(); ++i) results[i] += o.results[i];
    exact += o.exact;
    for (const auto& [eco, n] : o.ecos) ecos[eco] += n;
    for (const auto& [key, r] : o.variants) {
        auto& mine = variants[key];
        for (std::size_t i = 0; i < mine.size(); ++i) mine[i] += r[i];
    }
    started += o.started;
    for (std::size_t i = 0; i < next.size(); ++i) next[i] += o.next[i];
    for (const auto& [route, n] : o.parted) parted[route] += n;
}

std::optional<uint32_t> searchGame(const Snapshot& snapshot, GameId id, const SearchQuery& query, bool use_signature) {
    return find(snapshot, id, query, use_signature, false).ply;
}

std::optional<SearchHit> findInGame(const Snapshot& snapshot, GameId id, const SearchQuery& query, bool use_signature) {
    const auto f = find(snapshot, id, query, use_signature, false);
    if (!f.ply) return std::nullopt;
    return SearchHit{id, *f.ply, f.level};
}

Search::Search(std::shared_ptr<const Snapshot> snapshot, SearchQuery query, int threads, const Search* resume)
    : snapshot_(std::move(snapshot)), query_(std::move(query)) {
    parts_.resize((snapshot_->games() + PART - 1) / PART);
    stats_.resize(parts_.size());
    done_.assign(parts_.size(), 0);
    if (resume && resume->snapshot_ == snapshot_) {
        std::lock_guard lock(resume->mutex_);
        uint64_t kept = 0;
        for (std::size_t part = 0; part < parts_.size() && part < resume->done_.size(); ++part) {
            if (!resume->done_[part]) continue;
            parts_[part] = resume->parts_[part];
            stats_[part] = resume->stats_[part];
            done_[part]  = 1;
            kept += std::min<uint64_t>(snapshot_->games(), (part + 1) * PART) - part * PART;
        }
        searched_ = kept;
    }
    const auto count = std::min<std::size_t>(static_cast<std::size_t>(threadCount(threads)), parts_.size());
    planned_         = count;
    threads_.reserve(count);
    const Inherited inherited;
    try {
        for (std::size_t t = 0; t < count; ++t)
            threads_.emplace_back([this, inherited] {
                inherited.apply();
                run();
            });
    } catch (...) {
        // A thread that cannot be started: those started stopped and waited for before it goes on.
        cancel();
        wait();
        throw;
    }
}

Search::~Search() {
    cancel();
    wait();
}

void Search::cancel() noexcept { cancel_ = true; }

void Search::wait() {
    for (auto& t : threads_)
        if (t.joinable()) t.join();
}

std::exception_ptr Search::error() const {
    std::lock_guard lock(mutex_);
    return error_;
}

void Search::run() noexcept {
    try {
        work();
    } catch (...) {
        {
            std::lock_guard lock(mutex_);
            if (!error_) error_ = std::current_exception();
        }
        failed_ = true;
    }
    if (++finished_ == planned_)
        elapsed_us_ =
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started_).count();
}

void Search::work() {
    const uint64_t n = snapshot_->games();
    // What a route or a structure tells besides its games.
    const bool route     = std::holds_alternative<ManoeuvreQuery>(query_);
    const bool structure = std::holds_alternative<StructureQuery>(query_);
    for (;;) {
        const uint64_t part = next_++;
        if (cancel_ || failed_ || part >= parts_.size()) break;
        if (done_[part]) continue;  // kept from the search resumed
        std::vector<SearchHit> found;
        SearchStats stats;
        const uint64_t from = part * PART, to = std::min(n, from + PART);
        uint64_t looked = 0;
        for (GameId id = from; id < to && !cancel_ && !failed_; ++id, ++looked) {
            if (snapshot_->deleted(id)) continue;
            auto f = find(*snapshot_, id, query_, true, route || structure);
            if (route) {
                if (f.started || f.ply) ++stats.started;
                for (auto& r : f.parted) ++stats.parted[std::move(r)];
            }
            if (!f.ply) continue;
            found.push_back({id, *f.ply, f.level});
            const auto numbers       = snapshot_->numbers(id);
            const std::size_t result = numbers.result == '1'   ? 0
                                       : numbers.result == '=' ? 1
                                       : numbers.result == '0' ? 2
                                                               : 3;
            ++stats.results[result];
            if (route && f.next >= 0) ++stats.next[static_cast<std::size_t>(f.next)];
            if (structure) {
                if (f.level == 0) ++stats.exact;
                ++stats.ecos[numbers.eco];
                if (f.variant != UINT32_MAX) ++stats.variants[f.variant][result];
            }
        }
        if (looked < to - from) break;  // a part cut short (cancelled, failed): searched again when resumed
        searched_ += looked;
        std::lock_guard lock(mutex_);
        parts_[part] = std::move(found);
        stats_[part] = std::move(stats);
        done_[part]  = 1;
    }
}

std::vector<SearchHit> Search::hits() const {
    std::lock_guard lock(mutex_);
    std::vector<SearchHit> all;
    for (const auto& part : parts_) all.insert(all.end(), part.begin(), part.end());
    return all;
}

void Search::hitsFrom(std::size_t& part, std::vector<SearchHit>& out) const {
    std::lock_guard lock(mutex_);
    for (; part < parts_.size() && done_[part]; ++part) out.insert(out.end(), parts_[part].begin(), parts_[part].end());
}

SearchStats Search::stats() const {
    std::lock_guard lock(mutex_);
    SearchStats all;
    for (std::size_t part = 0; part < stats_.size(); ++part)
        if (done_[part]) all.add(stats_[part]);
    return all;
}

std::vector<SearchHit> searchAll(std::shared_ptr<const Snapshot> snapshot, const SearchQuery& query, int threads) {
    Search search(std::move(snapshot), query, threads);
    search.wait();
    if (const auto error = search.error()) std::rethrow_exception(error);
    return search.hits();
}

LikeQuery endgameOf(const ScanBoard& b) {
    LikeQuery q;
    q.kind = LikeQuery::Kind::Endgame;
    for (int side = 0; side < 2; ++side) {
        for (int kind = PAWN; kind <= QUEEN; ++kind)
            q.material[static_cast<std::size_t>(side * 5 + kind)] =
                static_cast<uint8_t>(std::popcount(b.pieces(side, kind)));
        q.pawns[static_cast<std::size_t>(side)] = b.pieces(side, PAWN);
    }
    return q;
}

std::optional<LikeQuery> attackOf(const ScanBoard& b) {
    const int white = kingWing(b.pieces(WHITE_SIDE, KING)), black = kingWing(b.pieces(BLACK_SIDE, KING));
    if (white < 0 || black < 0 || white == black) return std::nullopt;
    // The side whose pawns go up the more on the other king's wing.
    const int w = stormers(b, WHITE_SIDE, black), k = stormers(b, BLACK_SIDE, white);
    if (w == 0 && k == 0) return std::nullopt;
    LikeQuery q;
    q.kind     = LikeQuery::Kind::Attack;
    q.attacker = w >= k ? WHITE_SIDE : BLACK_SIDE;
    return q;
}

bool isLike(const ScanBoard& b, const LikeQuery& q) noexcept {
    if (q.kind == LikeQuery::Kind::Attack) {
        const int defender = 1 - q.attacker;
        const int wing = kingWing(b.pieces(defender, KING)), own = kingWing(b.pieces(q.attacker, KING));
        return wing >= 0 && own >= 0 && wing != own && stormers(b, q.attacker, wing) > 0;
    }
    for (int side = 0; side < 2; ++side)
        for (int kind = PAWN; kind <= QUEEN; ++kind)
            if (std::popcount(b.pieces(side, kind)) != q.material[static_cast<std::size_t>(side * 5 + kind)])
                return false;
    const int apart =
        std::popcount(b.pieces(WHITE_SIDE, PAWN) ^ q.pawns[0]) + std::popcount(b.pieces(BLACK_SIDE, PAWN) ^ q.pawns[1]);
    return apart <= q.pawns_apart;
}

std::optional<std::array<int, 10>> curveOf(const std::vector<int>& evals) {
    if (evals.size() < 10) return std::nullopt;
    std::array<int, 10> out{};
    for (std::size_t i = 0; i < 10; ++i) {
        const auto at = std::min(evals.size() - 1, (evals.size() - 1) * i / 9);
        out[i]        = std::clamp(evals[at], -500, 500);
    }
    return out;
}

}  // namespace fcg::study
