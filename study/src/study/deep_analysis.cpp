#include "deep_analysis.hpp"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace fcg::study {

namespace {

constexpr double PLY_COST = 0.0005;  // each ply away from the root, so that equal lines grow wide before deep

bool exactSearch(const EngineSearch& s) { return s.engine == EXACT_ENGINE && s.depth == EXACT_DEPTH; }

// A value from one search of the position (its side to move's).
NodeValue fromSearch(const EngineSearch& s) {
    NodeValue v;
    v.known = true;
    v.score = expectedScore(s);
    v.exact = exactSearch(s);
    v.depth = s.depth;
    if (v.exact && s.cp == MATED_CP) {
        v.mated = true;
        v.score = 0;
        v.cp    = MATED_CP;
    } else if (s.mate != 0) {
        v.mate = s.mate;
        v.cp   = s.mate > 0 ? 30000 - s.mate : -30000 - s.mate;
    } else {
        v.cp = s.cp;
    }
    return v;
}

// A child's value turned to its parent's side to move, through one move.
NodeValue turned(const NodeValue& c) {
    NodeValue v;
    v.known = true;
    v.score = 1.0 - c.score;
    v.exact = c.exact;
    v.depth = c.depth;
    if (c.mated)
        v.mate = 1;
    else if (c.mate > 0)
        v.mate = -c.mate;
    else if (c.mate < 0)
        v.mate = -c.mate + 1;
    v.cp = c.mated ? 30000 - 1 : (c.mate != 0 ? -c.cp : -c.cp);
    return v;
}

// Whether `a` is a better value than `b` for the side that chooses.
bool better(const NodeValue& a, const NodeValue& b) {
    if (std::abs(a.score - b.score) > 1e-9) return a.score > b.score;
    // Mates: the shorter win, the longer loss.
    if (a.mate != b.mate) {
        if (a.mate > 0 && b.mate > 0) return a.mate < b.mate;
        if (a.mate < 0 && b.mate < 0) return a.mate < b.mate;
    }
    if (a.exact != b.exact) return a.exact;
    return a.depth > b.depth;
}

struct Minimax {
    const AnalysisStore& store;
    GraphValues& out;
    std::unordered_set<uint64_t> on_path;

    // The value of the move `e` of `node`, the child evaluated first; none when it has none. `positions` grows by its
    // child's.
    std::optional<NodeValue> edgeValue(const AnalysisNode& node, const AnalysisEdge& e, uint64_t& positions) {
        if (on_path.count(e.child)) {  // back to a position of the line: a draw by repetition
            NodeValue v;
            v.known = true;
            return v;
        }
        if (const auto* c = eval(e.child)) {
            positions += c->positions;
            if (c->known) return turned(*c);
        }
        const auto* stat = node.best();
        if (stat && !stat->pv.empty() && stat->pv.front() == e.move) return fromSearch(*stat);
        if (e.search) return fromSearch(*e.search);
        return std::nullopt;
    }

    const NodeValue* eval(uint64_t key) {
        if (const auto it = out.find(key); it != out.end()) return &it->second;
        const AnalysisNode* node = store.find(key);
        if (!node) return nullptr;
        on_path.insert(key);
        NodeValue best;
        uint64_t positions = 1;
        for (const auto& e : node->edges) {
            auto v = edgeValue(*node, e, positions);
            if (!v) continue;
            v->best_move = e.move;
            if (!best.known || better(*v, best)) best = *v;
        }
        if (!best.known) {
            if (const auto* stat = node->best()) {
                best           = fromSearch(*stat);
                best.best_move = stat->pv.empty() ? 0 : stat->pv.front();
            }
        }
        best.positions = positions;
        on_path.erase(key);
        // Only now: a cycle's draw found on the way is the line's, not the position's for every line.
        return &out.insert_or_assign(key, best).first->second;
    }
};

double whiteScore(const NodeValue& v, chess::Color side) {
    return side == chess::Color::WHITE ? v.score : 1.0 - v.score;
}

}  // namespace

GraphValues minimax(const AnalysisStore& store, const std::vector<uint64_t>& roots) {
    GraphValues out;
    Minimax m{store, out, {}};
    for (const auto root : roots) m.eval(root);
    return out;
}

std::optional<double> moveValue(const AnalysisNode& node, const AnalysisEdge& edge, const GraphValues& values) {
    if (const auto it = values.find(edge.child); it != values.end() && it->second.known) return 1.0 - it->second.score;
    const auto* stat = node.best();
    if (stat && !stat->pv.empty() && stat->pv.front() == edge.move) return expectedScore(*stat);
    if (edge.search) return expectedScore(*edge.search);
    return std::nullopt;
}

std::vector<chess::Move> bestLine(const AnalysisStore& store, const GraphValues& values, const chess::Board& from,
                                  int plies) {
    std::vector<chess::Move> line;
    chess::Board board = from;
    uint64_t key       = analysisKey(board);
    std::unordered_set<uint64_t> seen{key};
    while (static_cast<int>(line.size()) < plies) {
        const auto it = values.find(key);
        if (it == values.end() || !it->second.best_move) break;
        const auto* node = store.find(key);
        if (!node) break;
        const chess::Move move(it->second.best_move);
        const auto* edge = node->edge(it->second.best_move);
        board.makeMove(move);
        line.push_back(move);
        key = edge ? edge->child : analysisKey(board);
        if (!seen.insert(key).second) break;
    }
    return line;
}

std::optional<EngineSearch> rulesResult(const chess::Board& board) {
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    EngineSearch s;
    s.engine = EXACT_ENGINE;
    s.depth  = EXACT_DEPTH;
    if (moves.empty()) {
        if (board.inCheck()) {
            s.cp  = MATED_CP;
            s.wdl = {0, 0, 1000};
        } else {
            s.wdl = {0, 1000, 0};
        }
        return s;
    }
    if (board.isInsufficientMaterial()) {
        s.wdl = {0, 1000, 0};
        return s;
    }
    return std::nullopt;
}

std::optional<chess::Move> parseThematic(const chess::Board& board, const std::string& text) {
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    for (const auto& m : moves) {
        if (chess::uci::moveToUci(m, board.chess960()) == text) return m;
    }
    try {
        const auto m = chess::uci::parseSan(board, text);
        for (const auto& legal : moves)
            if (legal == m) return m;
    } catch (...) {
    }
    return std::nullopt;
}

namespace {

struct Wisher {
    const AnalysisStore& store;
    const GraphValues& values;
    const WishOptions& opt;
    std::vector<TaskWish> out;
    std::unordered_map<uint64_t, double> visited;  // the cheapest cost each position was reached at
    std::unordered_set<uint64_t> wished;           // positions (or alternativeKey()) already wished

    double weight(chess::Color side) const {
        const auto pref = opt.shape.preferred;
        if (pref == PreferredSide::None) return 1.0;
        const bool mine = (pref == PreferredSide::White) == (side == chess::Color::WHITE);
        return mine ? 4.0 : 1.0;
    }
    bool pending(uint64_t key) const { return opt.pending && opt.pending->count(key); }

    void wish(TaskKind kind, uint64_t key, const chess::Board& board, const std::vector<chess::Move>& path,
              std::size_t root, double cost, std::vector<uint16_t> exclude = {}, uint16_t engine = 0,
              EdgeOrigin via = EdgeOrigin::Line) {
        const uint64_t mark = kind == TaskKind::Alternative ? alternativeKey(key) : key ^ (uint64_t(engine) << 48);
        if (pending(kind == TaskKind::Alternative ? alternativeKey(key) : key) || !wished.insert(mark).second) return;
        TaskWish w;
        w.kind    = kind;
        w.key     = key;
        w.board   = board;
        w.path    = path;
        w.root    = root;
        w.cost    = cost;
        w.exclude = std::move(exclude);
        w.engine  = engine;
        w.via     = via;
        out.push_back(std::move(w));
    }

    void visit(const chess::Board& board, uint64_t key, std::vector<chess::Move>& path, std::size_t root, double cost,
               EdgeOrigin via = EdgeOrigin::Line) {
        if (const auto it = visited.find(key); it != visited.end() && it->second <= cost) return;
        visited[key]      = cost;
        const auto& shape = opt.shape;
        const auto* node  = store.find(key);
        // A position not reached yet: the caller settles one the rules or the tablebases end without an engine.
        if (!node || (!node->best() && node->edges.empty())) {
            wish(TaskKind::Analyse, key, board, path, root, cost, {}, 0, via);
            return;
        }
        const auto vit = values.find(key);
        if (vit == values.end() || !vit->second.known) {
            wish(TaskKind::Analyse, key, board, path, root, cost, {}, 0, via);
            return;
        }
        const NodeValue& v = vit->second;
        if (v.exact) return;
        const auto side    = board.sideToMove();
        const double white = whiteScore(v, side);
        if (white < scoreOfCp(shape.lower_cp) || white > scoreOfCp(shape.upper_cp)) return;
        if (static_cast<int>(path.size()) >= shape.max_plies) return;
        const double w = weight(side);

        // A second opinion on the best lines.
        if (opt.engines.size() > 1 && cost <= shape.width / 4) {
            for (const auto e : opt.engines) {
                if (!node->of(e)) {
                    wish(TaskKind::Analyse, key, board, path, root, cost + shape.width / 4, {}, e);
                    break;
                }
            }
        }

        const bool follow = std::any_of(node->edges.begin(), node->edges.end(),
                                        [](const AnalysisEdge& e) { return e.mark == EdgeMark::Follow; });
        int counted       = 0;
        double worst      = v.score;
        for (const auto& e : node->edges) {
            if (e.mark == EdgeMark::Exclude || (follow && e.mark != EdgeMark::Follow)) continue;
            ++counted;
            chess::Board after = board;
            const chess::Move move(e.move);
            after.makeMove(move);
            double child_cost;
            if (const auto mv = moveValue(*node, e, values)) {
                worst      = std::min(worst, *mv);
                child_cost = cost + w * std::max(0.0, v.score - *mv) + PLY_COST;
            } else if (const auto prov = opt.provisional ? opt.provisional(after) : std::nullopt) {
                child_cost = cost + w * std::max(0.0, v.score - (1.0 - *prov)) + PLY_COST;
            } else {
                const bool engine_line = e.origin == EdgeOrigin::Best || e.origin == EdgeOrigin::Line ||
                                         e.origin == EdgeOrigin::User || e.origin == EdgeOrigin::Repertoire ||
                                         e.origin == EdgeOrigin::Thematic;
                // The moves people play come before the databases' (the replies the opponent will really play).
                const double unknown = e.origin == EdgeOrigin::Humans ? w * shape.width / 4 : w * shape.width / 2;
                child_cost           = cost + (engine_line ? 0.0 : unknown) + PLY_COST;
            }
            if (child_cost > shape.width) continue;
            path.push_back(move);
            visit(after, e.child, path, root, child_cost);
            path.pop_back();
        }
        if (follow) return;

        // The thematic moves, tried where they are legal and the graph does not have them.
        for (const auto& text : shape.thematic) {
            const auto m = parseThematic(board, text);
            if (!m || node->edge(m->move())) continue;
            chess::Board after = board;
            after.makeMove(*m);
            path.push_back(*m);
            visit(after, analysisKey(after), path, root, cost + PLY_COST, EdgeOrigin::Thematic);
            path.pop_back();
        }

        // A new alternative, while the position has fewer than its side's share and the moves known are close.
        const int limit = side == chess::Color::WHITE ? shape.alternatives_white : shape.alternatives_black;
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (counted < limit && static_cast<int>(node->edges.size()) < static_cast<int>(legal.size())) {
            // Even the preferred side needs a few of its moves before its best is known: its weight counts from the
            // third.
            const double gap = (counted >= 2 ? v.score - worst : 0.02) + 0.005 * counted;
            const double c   = cost + (counted < 3 ? 1.0 : w) * gap + PLY_COST;
            if (c <= shape.width) {
                std::vector<uint16_t> exclude;
                for (const auto& e : node->edges) exclude.push_back(e.move);
                wish(TaskKind::Alternative, key, board, path, root, c, std::move(exclude));
            }
        }
    }
};

}  // namespace

std::vector<TaskWish> wishes(const AnalysisStore& store, const std::vector<chess::Board>& roots,
                             const GraphValues& values, const WishOptions& options) {
    Wisher w{store, values, options, {}, {}, {}};
    for (std::size_t i = 0; i < roots.size(); ++i) {
        std::vector<chess::Move> path;
        w.visit(roots[i], analysisKey(roots[i]), path, i, 0.0);
    }
    std::stable_sort(w.out.begin(), w.out.end(), [](const TaskWish& a, const TaskWish& b) { return a.cost < b.cost; });
    if (w.out.size() > options.limit) w.out.resize(options.limit);
    return std::move(w.out);
}

}  // namespace fcg::study
