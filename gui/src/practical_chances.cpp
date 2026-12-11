#include "practical_chances.hpp"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>

#include <commentary/attack.hpp>
#include <commentary/position.hpp>

#include "endgames.hpp"
#include "practical.hpp"

namespace fcg {

namespace {

// A man's exchange value, as the commentary's static exchange counts it.
int valueOf(chess::PieceType type) {
    if (type == chess::PieceType::PAWN) return 100;
    if (type == chess::PieceType::KNIGHT) return 320;
    if (type == chess::PieceType::BISHOP) return 330;
    if (type == chess::PieceType::ROOK) return 500;
    if (type == chess::PieceType::QUEEN) return 900;
    return 0;
}

// `side`'s men minus the other side's, in exchange values.
int balanceOf(const chess::Board& board, chess::Color side) {
    int out = 0;
    for (const auto type : {chess::PieceType::PAWN, chess::PieceType::KNIGHT, chess::PieceType::BISHOP,
                            chess::PieceType::ROOK, chess::PieceType::QUEEN})
        out += valueOf(type) * (board.pieces(type, side).count() - board.pieces(type, ~side).count());
    return out;
}

// The FEN with no castling rights: the static exchanges do not need them, and a Chess960 FEN names files.
std::string withoutCastling(const std::string& fen) {
    std::istringstream in(fen);
    std::string field, out;
    for (int i = 0; in >> field; ++i) {
        if (i == 2) field = "-";
        out += (out.empty() ? "" : " ") + field;
    }
    return out;
}

}  // namespace

ChanceChoice chanceCandidates(std::span<const ChanceMove> moves, std::span<const uint64_t> history, bool always) {
    ChanceChoice out;
    if (moves.empty()) return out;
    const auto& best = moves.front();
    bool worse = false, winning = false;
    std::vector<std::size_t> kept;
    if (best.result) {
        winning = *best.result > 0;
        worse   = *best.result < 0;
        for (std::size_t i = 0; i < moves.size(); ++i)
            if (moves[i].result == best.result) kept.push_back(i);
    } else if (best.cp) {
        winning = *best.cp >= CHANCES_DECISIVE_CP;
        worse   = *best.cp < CHANCES_WORSE_CP;
        for (std::size_t i = 0; i < moves.size(); ++i)
            if (moves[i].cp && *moves[i].cp >= *best.cp - CHANCES_WINDOW_CP) kept.push_back(i);
    } else {
        kept.push_back(0);
    }
    if (winning) {
        out.why        = ChanceWhy::Winning;
        out.candidates = {0};
        return out;
    }
    if (worse && !always) {
        out.why        = ChanceWhy::Worse;
        out.candidates = {0};
        return out;
    }
    if (!worse) {
        // No material given back for nothing: what the best keeps, within the slack.
        std::erase_if(
            kept, [&](std::size_t i) { return i != 0 && moves[i].material < best.material - CHANCES_MATERIAL_SLACK; });
        // No repetition while another candidate avoids it, no dead draw while another keeps chances.
        const auto drop = [&](auto&& bad) {
            if (std::any_of(kept.begin(), kept.end(), [&](std::size_t i) { return !bad(moves[i]); }))
                std::erase_if(kept, [&](std::size_t i) { return bad(moves[i]); });
        };
        drop([&](const ChanceMove& m) { return std::find(history.begin(), history.end(), m.key) != history.end(); });
        drop([](const ChanceMove& m) { return m.dead_draw; });
    }
    out.candidates = std::move(kept);
    out.index      = out.candidates.front();
    out.why        = out.candidates.size() == 1 ? ChanceWhy::Alone : ChanceWhy::Chances;
    return out;
}

std::vector<bool> losingReplies(std::span<const ChanceReply> replies) {
    std::optional<int> best_cp, best_result;
    for (const auto& r : replies) {
        if (r.cp) best_cp = std::max(best_cp.value_or(*r.cp), *r.cp);
        if (r.result) best_result = std::max(best_result.value_or(*r.result), *r.result);
    }
    std::vector<bool> out;
    out.reserve(replies.size());
    for (const auto& r : replies) {
        const bool by_tables = r.result && best_result && *r.result < *best_result;
        const bool by_engine = r.cp && best_cp && *r.cp <= *best_cp - CHANCES_LOSING_CP;
        out.push_back(by_tables || by_engine);
    }
    return out;
}

double losingWeight(std::span<const ChanceReply> replies) {
    const auto losing = losingReplies(replies);
    double out        = 0.0;
    for (std::size_t i = 0; i < replies.size(); ++i)
        if (losing[i]) out += replies[i].share >= 0.0f ? static_cast<double>(replies[i].share) : 1.0;
    return out;
}

void chooseChance(std::span<const ChanceMove> moves, ChanceChoice& choice) {
    if (choice.why != ChanceWhy::Chances || choice.candidates.empty()) {
        if (choice.index < moves.size()) {
            const auto& m         = moves[choice.index];
            const auto losing     = losingReplies(m.replies);
            choice.losing         = losingWeight(m.replies);
            choice.losing_replies = static_cast<int>(std::count(losing.begin(), losing.end(), true));
            choice.replies        = static_cast<int>(m.replies.size());
        }
        return;
    }
    std::optional<std::size_t> pick;
    double most = 0.0;
    for (const auto i : choice.candidates) {
        if (i >= moves.size() || !moves[i].weighed) continue;
        const double w = losingWeight(moves[i].replies);
        if (!pick || w > most) {
            pick = i;
            most = w;
        }
    }
    if (!pick || most <= 0.0) {
        choice.index = choice.candidates.front();
        choice.why   = ChanceWhy::Even;
    } else {
        choice.index = *pick;
    }
    const auto& m         = moves[choice.index];
    const auto losing     = losingReplies(m.replies);
    choice.losing         = losingWeight(m.replies);
    choice.losing_replies = static_cast<int>(std::count(losing.begin(), losing.end(), true));
    choice.replies        = static_cast<int>(m.replies.size());
}

int materialAfter(const chess::Board& board, chess::Move move) {
    const auto side = board.sideToMove();
    auto after      = board;
    after.makeMove<true>(move);
    int out        = balanceOf(after, side);
    const auto pos = commentary::Position::fromFen(withoutCastling(after.getFen()));
    if (!pos) return out;
    const auto mine = side == chess::Color::WHITE ? commentary::Color::White : commentary::Color::Black;
    int lost        = 0;
    for (int s = 0; s < 64; ++s) {
        const auto sq   = commentary::square(s);
        const auto role = pos->board().roleAt(sq);
        if (!role || *role == commentary::Role::King || pos->board().colorAt(sq) != mine) continue;
        lost = std::max(lost, static_cast<int>(commentary::see(pos->board(), sq, !mine)));
    }
    return out - lost;
}

bool drawnByRules(const chess::Board& board, chess::Move move) {
    auto after = board;
    after.makeMove<true>(move);
    const auto [why, result] = after.isGameOver();
    return result == chess::GameResult::DRAW;
}

std::vector<ChanceMove> chanceMovesOfLines(const chess::Board& board, const std::vector<AnalysisLine>& lines) {
    std::vector<ChanceMove> out;
    std::set<std::string> seen;
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    for (const auto& l : lines) {
        if (!l.score || l.pv.empty() || !seen.insert(l.pv.front()).second) continue;
        const auto move = chess::uci::uciToMove(board, l.pv.front());
        if (move == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), move) == legal.end()) continue;
        ChanceMove m;
        m.uci      = l.pv.front();
        m.cp       = scoreCp(*l.score);
        m.material = materialAfter(board, move);
        auto after = board;
        after.makeMove<true>(move);
        m.key       = after.hash();
        m.dead_draw = drawnByRules(board, move);
        out.push_back(std::move(m));
    }
    // A search stopped between two depths may leave its lines out of order: the best first, the engine's order kept
    // between equals.
    std::stable_sort(out.begin(), out.end(), [](const ChanceMove& a, const ChanceMove& b) { return *a.cp > *b.cp; });
    return out;
}

std::vector<ChanceReply> chanceRepliesOfLines(const std::vector<AnalysisLine>& lines) {
    std::vector<ChanceReply> out;
    std::set<std::string> seen;
    for (const auto& l : lines) {
        if (!l.score || l.pv.empty() || !seen.insert(l.pv.front()).second) continue;
        ChanceReply r;
        r.uci = l.pv.front();
        r.cp  = scoreCp(*l.score);
        out.push_back(std::move(r));
    }
    return out;
}

std::vector<ChanceMove> chanceMovesOfTables(const chess::Board& board, const lichess::Tablebase& answer) {
    std::vector<ChanceMove> out;
    for (const auto& t : answer.moves) {
        const auto move = chess::uci::uciToMove(board, t.uci);
        if (move == chess::Move::NO_MOVE) continue;
        ChanceMove m;
        m.uci      = t.uci;
        m.result   = moveResult(t);
        m.material = materialAfter(board, move);
        auto after = board;
        after.makeMove<true>(move);
        m.key       = after.hash();
        m.dead_draw = drawnByRules(board, move);
        out.push_back(std::move(m));
    }
    return out;
}

std::vector<ChanceReply> chanceRepliesOfTables(const lichess::Tablebase& answer) {
    std::vector<ChanceReply> out;
    for (const auto& t : answer.moves) {
        ChanceReply r;
        r.uci    = t.uci;
        r.result = moveResult(t);
        out.push_back(std::move(r));
    }
    return out;
}

void weighReplies(std::vector<ChanceReply>& replies, const study::MaiaEval& eval, const chess::Board& after) {
    std::map<std::string, float> shares;
    for (const auto& m : eval.moves) shares[chess::uci::moveToUci(m.move, after.chess960())] = m.share;
    for (auto& r : replies) {
        const auto it = shares.find(r.uci);
        r.share       = it == shares.end() ? 0.0f : it->second;
    }
}

std::optional<ChancePick> tablesChance(const chess::Board& board, std::span<const uint64_t> history,
                                       const lichess::Tablebase& answer, const TablesOracle& oracle,
                                       const RepliesShares& shares, bool always) {
    ChancePick out;
    out.moves = chanceMovesOfTables(board, answer);
    if (out.moves.empty()) return std::nullopt;
    out.choice = chanceCandidates(out.moves, history, always);
    if (out.choice.why == ChanceWhy::Chances) {
        for (const auto i : out.choice.candidates) {
            auto& m         = out.moves[i];
            const auto move = chess::uci::uciToMove(board, m.uci);
            auto after      = board;
            after.makeMove<true>(move);
            chess::Movelist replies;
            chess::movegen::legalmoves(replies, after);
            if (!replies.empty()) {
                const auto next = oracle ? oracle(after) : std::nullopt;
                if (!next) continue;  // not weighed: the tables did not answer there
                m.replies = chanceRepliesOfTables(*next);
                if (shares)
                    if (const auto eval = shares(move)) weighReplies(m.replies, *eval, after);
            }
            m.weighed = true;
        }
    }
    chooseChance(out.moves, out.choice);
    out.uci = out.moves[out.choice.index].uci;
    return out;
}

std::vector<uint64_t> positionKeys(chess::Board start, std::span<const chess::Move> moves) {
    std::vector<uint64_t> out{start.hash()};
    for (const auto m : moves) {
        start.makeMove<true>(m);
        out.push_back(start.hash());
    }
    return out;
}

}  // namespace fcg
