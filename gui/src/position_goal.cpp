#include "position_goal.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <type_traits>

#include <fmt/include/fmt/format.h>
#include <commentary/eval.hpp>
#include <commentary/facts.hpp>
#include <commentary/line.hpp>
#include <commentary/material.hpp>
#include <commentary/review.hpp>
#include <commentary/structure.hpp>
#include <commentary/tactics.hpp>

#include "board_text.hpp"
#include "game_analysis.hpp"
#include "hint_ladder.hpp"
#include "i18n.hpp"
#include "review_bridge.hpp"

namespace fcg {

namespace {

namespace cf = commentary::fact;
using commentary::Color;
using commentary::Placed;
using commentary::Role;

// ---------------------------------------------------------------------------
// Words

std::string squareName(commentary::Square s) {
    const int i = commentary::index(s);
    return {static_cast<char>('a' + i % 8), static_cast<char>('1' + i / 8)};
}

char fileLetter(commentary::File f) { return static_cast<char>('a' + static_cast<int>(f)); }

// "the knight on f6".
std::string pieceText(const Placed& p) {
    const auto at = squareName(p.square);
    switch (p.role) {
        case Role::Pawn:
            return trf("the pawn on {}", at);
        case Role::Knight:
            return trf("the knight on {}", at);
        case Role::Bishop:
            return trf("the bishop on {}", at);
        case Role::Rook:
            return trf("the rook on {}", at);
        case Role::Queen:
            return trf("the queen on {}", at);
        case Role::King:
            return trf("the king on {}", at);
    }
    return at;
}

// ---------------------------------------------------------------------------
// Scores

// The score after the move, the side to move then (the engine) seeing it, from the move's own line's score (the user's
// point of view before it): centipawns negated, a mate in N for the user a mate in N−1 against the engine.
fastchess::Score afterScore(const fastchess::Score& s) {
    fastchess::Score out = s;
    if (s.type.value == fastchess::ScoreType::MATE)
        out.value = s.value > 0 ? -(s.value - 1) : -s.value;
    else
        out.value = -s.value;
    return out;
}

// An engine line from `pos` as the commentary reads it: White's point of view; its moves as far as they play.
commentary::EngineLine engineLine(const commentary::Position& pos, const fastchess::Score& score,
                                  const std::optional<std::array<int64_t, 3>>& wdl, int64_t depth,
                                  std::span<const std::string> moves) {
    const bool white = pos.turn() == Color::White;
    commentary::EngineLine l;
    const auto v = static_cast<int32_t>(white ? score.value : -score.value);
    l.score = score.type.value == fastchess::ScoreType::MATE ? commentary::Score::mate(v) : commentary::Score::cp(v);
    if (wdl) {
        const auto pm = [](int64_t x) { return static_cast<uint16_t>(std::clamp<int64_t>(x, 0, 1000)); };
        const auto& w = *wdl;
        l.wdl         = white ? std::array<uint16_t, 3>{pm(w[0]), pm(w[1]), pm(w[2])}
                              : std::array<uint16_t, 3>{pm(w[2]), pm(w[1]), pm(w[0])};
    }
    l.depth = static_cast<uint32_t>(std::max<int64_t>(0, depth));
    auto at = pos;
    for (const auto& u : moves) {
        const auto mv = at.parseUci(u);
        if (!mv) break;
        l.moves.push_back(*mv);
        at.playUnchecked(*mv);
    }
    return l;
}

bool usable(const std::optional<fastchess::Score>& s) { return s && s->type.value != fastchess::ScoreType::ERR; }

std::string joined(std::span<const std::string> moves, std::size_t from = 0) {
    std::string out;
    for (std::size_t i = from; i < moves.size(); ++i) out += (out.empty() ? "" : " ") + moves[i];
    return out;
}

// ---------------------------------------------------------------------------
// Facts

// Pins held by sliders to a piece worth more, or to the king: the commentary's shielded() for every piece but kings and
// pawns.
struct RelativePin {
    Placed pinner, pinned, behind;
    bool operator==(const RelativePin&) const = default;
};

std::vector<RelativePin> relativePins(const commentary::Board& board) {
    std::vector<RelativePin> out;
    for (const auto s : board.occupied() & ~board.kings() & ~board.pawns()) {
        const auto pinned = Placed::at(board, s);
        if (!pinned) continue;
        const auto shield = commentary::shielded(board, s);
        if (!shield) continue;
        const auto& [pinner, behind] = *shield;
        if (pinner.color == pinned->color || behind.color != pinned->color) continue;
        if (behind.role != Role::King && commentary::value(behind.role) <= commentary::value(pinned->role)) continue;
        out.push_back({pinner, *pinned, behind});
    }
    return out;
}

// The facts of a position the changes count, by kind and side.
enum class Static { Passed, Isolated, Doubled, Backward, RookOpen, RookSeventh, Outpost, Exposed, Lead, None };

struct StaticFact {
    Static kind = Static::None;
    Color side  = Color::White;
    Placed piece{};
    commentary::File file                    = commentary::File::A;
    bool operator==(const StaticFact&) const = default;
};

std::vector<StaticFact> staticFacts(const commentary::Position& pos) {
    std::vector<StaticFact> out;
    for (const auto& f : commentary::positionFacts(pos)) {
        std::visit(
            [&](const auto& x) {
                using T = std::decay_t<decltype(x)>;
                if constexpr (std::is_same_v<T, cf::PassedPawn>) out.push_back({Static::Passed, x.pawn.color, x.pawn});
                if constexpr (std::is_same_v<T, cf::IsolatedPawn>)
                    out.push_back({Static::Isolated, x.pawn.color, x.pawn});
                if constexpr (std::is_same_v<T, cf::DoubledPawns>)
                    out.push_back({Static::Doubled, x.color, {}, x.file});
                if constexpr (std::is_same_v<T, cf::BackwardPawn>)
                    out.push_back({Static::Backward, x.pawn.color, x.pawn});
                if constexpr (std::is_same_v<T, cf::RookOnOpenFile>)
                    out.push_back({Static::RookOpen, x.rook.color, x.rook, commentary::fileOf(x.rook.square)});
                if constexpr (std::is_same_v<T, cf::RookOnSeventh>)
                    out.push_back({Static::RookSeventh, x.rook.color, x.rook});
                if constexpr (std::is_same_v<T, cf::Outpost>)
                    out.push_back({Static::Outpost, x.knight.color, x.knight});
                if constexpr (std::is_same_v<T, cf::ExposedKing>)
                    out.push_back({Static::Exposed, x.king.color, x.king});
                if constexpr (std::is_same_v<T, cf::DevelopmentLead>) out.push_back({Static::Lead, x.side});
            },
            f);
    }
    return out;
}

int countOf(const std::vector<StaticFact>& facts, Static kind, Color side) {
    return static_cast<int>(std::count_if(facts.begin(), facts.end(),
                                          [&](const StaticFact& f) { return f.kind == kind && f.side == side; }));
}

}  // namespace

// ---------------------------------------------------------------------------
// The goal

PlayGoal proposedGoal(int cp) {
    if (cp >= GOAL_WIN_CP) return PlayGoal::Win;
    if (cp >= GOAL_KEEP_CP) return PlayGoal::Keep;
    return PlayGoal::Hold;
}

int proposedSpan(PlayGoal goal) { return goalHasSpan(goal) ? GOAL_MOVES : 0; }

int goalLine(PlayGoal goal) { return goal == PlayGoal::Hold ? GOAL_HOLD_CP : GOAL_KEEP_CP; }

int goalEndLine(PlayGoal goal) {
    return goal == PlayGoal::Win ? GOAL_WIN_CP : goal == PlayGoal::Hold ? GOAL_HOLD_CP : GOAL_KEEP_CP;
}

const char* goalName(PlayGoal goal) {
    switch (goal) {
        case PlayGoal::None:
            return TR("None: a game");
        case PlayGoal::Win:
            return TR("Win");
        case PlayGoal::Hold:
            return TR("Hold the draw");
        case PlayGoal::Keep:
            return TR("Keep the advantage");
    }
    return "";
}

std::string spanText(int moves) {
    if (moves <= 0) return TR("to the end");
    return trn("{} move", "{} moves", static_cast<uint64_t>(moves), moves);
}

std::string goalRulesText() {
    return trf(
        "Win: to the mate, or a win the tables at hand confirm; failed by a draw or a loss, or when the evaluation "
        "stays "
        "below +1 for {0} of your moves in a row.\nKeep the advantage: the moves played and the evaluation still +1 or "
        "more after the last (a win before reaches it too); failed below +1 for {0} moves in a row, below +1 at the "
        "end, or by a draw or a loss.\nHold the draw: a draw by rule or agreed, or the moves played and the evaluation "
        "still −1 or more after the last; failed by a loss, below −1 for {0} moves in a row, or below −1 at the end.\n"
        "The evaluation is the analysis engine's after each of your moves.",
        GOAL_RUN);
}

void goalAfterMove(GoalTrack& t, std::optional<int> cp, std::optional<int> tables) {
    if (!t.on() || t.decided()) return;
    ++t.played;
    if (cp) t.last_cp = cp;
    const auto decide = [&](GoalState state, GoalWhy why) {
        t.state   = state;
        t.why     = why;
        t.lost_at = t.played;
    };
    // A win the tables confirm.
    if (tables && *tables > 0 && t.goal != PlayGoal::None) return decide(GoalState::Reached, GoalWhy::Tables);
    if (tables && *tables < 0) return decide(GoalState::Failed, GoalWhy::Lost);
    if (t.goal == PlayGoal::Win && tables && *tables == 0) return decide(GoalState::Failed, GoalWhy::Drawn);
    const int line = goalLine(t.goal);
    if (cp) t.below = *cp < line ? t.below + 1 : 0;
    if (t.below >= GOAL_RUN) return decide(GoalState::Failed, GoalWhy::Below);
    if (t.span() > 0 && t.played >= t.span()) {
        if (t.last_cp && *t.last_cp < goalEndLine(t.goal)) return decide(GoalState::Failed, GoalWhy::EndBelow);
        return decide(GoalState::Reached, GoalWhy::Span);
    }
}

void goalAtEnd(GoalTrack& t, std::optional<int> score, bool resigned) {
    if (!t.on() || t.decided()) return;
    const auto decide = [&](GoalState state, GoalWhy why) {
        t.state = state;
        t.why   = why;
    };
    if (!score) return decide(GoalState::Failed, GoalWhy::Stopped);
    if (*score > 0) return decide(GoalState::Reached, resigned ? GoalWhy::Resigned : GoalWhy::Mate);
    if (*score < 0) return decide(GoalState::Failed, GoalWhy::Lost);
    // A draw: held, the goal of Hold; for the others, the advantage or the win let go.
    if (t.goal == PlayGoal::Hold) return decide(GoalState::Reached, GoalWhy::Drawn);
    decide(GoalState::Failed, GoalWhy::Drawn);
}

void goalGivenUp(GoalTrack& t) {
    if (!t.on() || t.decided()) return;
    t.state   = GoalState::Failed;
    t.why     = GoalWhy::GivenUp;
    t.lost_at = t.played;
}

std::string goalVerdictText(const GoalTrack& t) {
    const char* what = t.goal == PlayGoal::Win    ? TR("the win")
                       : t.goal == PlayGoal::Hold ? TR("the draw held")
                                                  : TR("the advantage kept");
    if (t.state == GoalState::Reached) return trf("Goal reached: {}", what);
    if (t.state == GoalState::Failed) {
        const char* missed = t.goal == PlayGoal::Win    ? TR("no win")
                             : t.goal == PlayGoal::Hold ? TR("the draw not held")
                                                        : TR("the advantage not kept");
        return trf("Goal not reached: {}", missed);
    }
    return trf("Goal: {}", goalName(t.goal));
}

std::string goalWhyText(const GoalTrack& t) {
    const auto line = cpText(goalLine(t.goal));
    switch (t.why) {
        case GoalWhy::None:
            return {};
        case GoalWhy::Mate:
            return TR("by mate");
        case GoalWhy::Tables:
            return TR("a win the tables confirm");
        case GoalWhy::Resigned:
            return TR("the engine resigned");
        case GoalWhy::Won:
            return TR("the game won");
        case GoalWhy::Drawn:
            return TR("the game drawn");
        case GoalWhy::Lost:
            return TR("the game lost");
        case GoalWhy::Below:
            return trf("below {} for {} of your moves in a row (moves {} to {} of the goal)", line, GOAL_RUN,
                       t.lost_at - GOAL_RUN + 1, t.lost_at);
        case GoalWhy::Span:
            return trn("{} move played, the evaluation {} or more after it",
                       "{} moves played, the evaluation {} or more after the last", static_cast<uint64_t>(t.played),
                       t.played, cpText(goalEndLine(t.goal)));
        case GoalWhy::EndBelow:
            return trf("below {} after the last of the {} moves", cpText(goalEndLine(t.goal)), t.played);
        case GoalWhy::GivenUp:
            return TR("given up");
        case GoalWhy::Stopped:
            return TR("the game stopped");
    }
    return {};
}

std::string goalTag(PlayGoal goal, int moves) {
    const char* name = goal == PlayGoal::Win    ? "win"
                       : goal == PlayGoal::Hold ? "hold the draw"
                       : goal == PlayGoal::Keep ? "keep the advantage"
                                                : "none";
    const int span   = goal == PlayGoal::None ? 0 : moves;
    return span > 0 ? fmt::format("{}, {} moves", name, span) : fmt::format("{}, to the end", name);
}

std::optional<std::pair<PlayGoal, int>> goalOfTag(std::string_view tag) {
    const auto comma = tag.find(", ");
    if (comma == std::string_view::npos) return std::nullopt;
    const auto name = tag.substr(0, comma);
    const auto rest = tag.substr(comma + 2);
    PlayGoal goal;
    if (name == "win")
        goal = PlayGoal::Win;
    else if (name == "hold the draw")
        goal = PlayGoal::Hold;
    else if (name == "keep the advantage")
        goal = PlayGoal::Keep;
    else
        return std::nullopt;
    if (rest == "to the end") return std::make_pair(goal, 0);
    int moves     = 0;
    std::size_t i = 0;
    while (i < rest.size() && rest[i] >= '0' && rest[i] <= '9') moves = moves * 10 + (rest[i++] - '0');
    if (i == 0 || rest.substr(i) != " moves") return std::nullopt;
    return std::make_pair(goal, moves);
}

std::string goalResultTag(GoalState state) {
    return state == GoalState::Reached ? "reached" : state == GoalState::Failed ? "not reached" : "*";
}

GoalState goalStateOfTag(std::string_view tag) {
    return tag == "reached" ? GoalState::Reached : tag == "not reached" ? GoalState::Failed : GoalState::Playing;
}

// ---------------------------------------------------------------------------
// The grades

const char* gradeName(MoveGrade grade) {
    switch (grade) {
        case MoveGrade::Best:
            return TR("the best");
        case MoveGrade::Excellent:
            return TR("excellent");
        case MoveGrade::Good:
            return TR("good");
        case MoveGrade::Inaccuracy:
            return TR("inaccuracy");
        case MoveGrade::Mistake:
            return TR("mistake");
        case MoveGrade::Blunder:
            return TR("blunder");
    }
    return "";
}

void to_json(nlohmann::json& j, const GradedMove& g) {
    const auto score = [](const std::optional<fastchess::Score>& s) -> nlohmann::json {
        if (!usable(s)) return nullptr;
        return {{"type", s->type.value == fastchess::ScoreType::MATE ? "mate" : "cp"}, {"value", s->value}};
    };
    j = {{"ply", g.ply},
         {"fen", g.fen},
         {"move", g.move},
         {"grade", g.grade},
         {"best_cp", g.best_cp},
         {"played_cp", g.played_cp},
         {"best_score", score(g.best_score)},
         {"played_score", score(g.played_score)},
         {"best_pv", g.best_pv},
         {"played_pv", g.played_pv},
         {"depth", g.depth},
         {"accuracy", g.accuracy},
         {"lost", g.lost}};
}

void from_json(const nlohmann::json& j, GradedMove& g) {
    const auto score = [](const nlohmann::json& s) -> std::optional<fastchess::Score> {
        if (!s.is_object()) return std::nullopt;
        fastchess::Score out;
        out.type  = s.value("type", std::string()) == "mate" ? fastchess::ScoreType::MATE : fastchess::ScoreType::CP;
        out.value = s.value("value", int64_t{0});
        return out;
    };
    g.ply          = j.value("ply", -1);
    g.fen          = j.value("fen", std::string());
    g.move         = j.value("move", std::string());
    g.grade        = j.value("grade", MoveGrade::Good);
    g.best_cp      = j.value("best_cp", 0);
    g.played_cp    = j.value("played_cp", 0);
    g.best_score   = score(j.value("best_score", nlohmann::json()));
    g.played_score = score(j.value("played_score", nlohmann::json()));
    g.best_pv      = j.value("best_pv", std::vector<std::string>{});
    g.played_pv    = j.value("played_pv", std::vector<std::string>{});
    g.depth        = j.value("depth", 0);
    g.accuracy     = j.value("accuracy", 100.0);
    g.lost         = j.value("lost", 0.0);
}

std::optional<GradedMove> gradeMove(const chess::Board& before, chess::Move move, const AnalysisLine& best,
                                    const AnalysisLine& played) {
    if (!usable(best.score) || !usable(played.score) || best.pv.empty() || played.pv.empty()) return std::nullopt;
    const auto uci = chess::uci::moveToUci(move, false);
    if (played.pv.front() != uci) return std::nullopt;
    const auto pos = commentary::Position::fromFen(before.getFen());
    if (!pos) return std::nullopt;
    const auto mv = pos->parseUci(uci);
    if (!mv) return std::nullopt;
    auto after = *pos;
    after.playUnchecked(*mv);

    commentary::PositionAnalysis a_before;
    a_before.lines.push_back(engineLine(*pos, *best.score, best.wdl, best.depth, best.pv));
    if (a_before.lines.front().moves.empty()) return std::nullopt;
    commentary::PositionAnalysis a_after;
    if (const auto end = commentary::gameEnd(after)) {
        a_after = commentary::PositionAnalysis::ended(*end);
    } else {
        std::optional<std::array<int64_t, 3>> wdl;
        if (played.wdl) wdl = std::array<int64_t, 3>{(*played.wdl)[2], (*played.wdl)[1], (*played.wdl)[0]};
        a_after.lines.push_back(engineLine(after, afterScore(*played.score), wdl, played.depth,
                                           std::span<const std::string>(played.pv).subspan(1)));
    }
    const auto weighed = commentary::weigh(a_before, a_after, pos->turn(), *mv);
    if (!weighed) return std::nullopt;

    GradedMove g;
    g.fen          = before.getFen();
    g.move         = uci;
    g.best_cp      = warningCp(*best.score);
    g.played_cp    = warningCp(*played.score);
    g.best_score   = best.score;
    g.played_score = played.score;
    g.best_pv      = best.pv;
    g.played_pv    = played.pv;
    g.depth        = static_cast<int>(std::min(best.depth, played.depth));
    g.accuracy     = weighed->accuracy;
    g.lost         = std::max(0.0, weighed->chances.first - weighed->chances.second);
    if (weighed->played_best || best.pv.front() == uci) {
        g.grade = MoveGrade::Best;
    } else if (weighed->judgment) {
        g.grade = *weighed->judgment == commentary::Judgment::Blunder   ? MoveGrade::Blunder
                  : *weighed->judgment == commentary::Judgment::Mistake ? MoveGrade::Mistake
                                                                        : MoveGrade::Inaccuracy;
    } else {
        g.grade = g.lost < EXCELLENT_LOSS ? MoveGrade::Excellent : MoveGrade::Good;
    }
    return g;
}

std::string numberedSan(const chess::Board& before, chess::Move move) {
    return fmt::format("{}{}{}", before.fullMoveNumber(), before.sideToMove() == chess::Color::WHITE ? "." : "…",
                       localSan(chess::uci::moveToSan(before, move)));
}

std::string cpText(int cp) { return fmt::format("{:+.2f}", cp / 100.0); }

namespace {

std::string scoreText(const std::optional<fastchess::Score>& s, int cp) {
    if (s && s->type.value == fastchess::ScoreType::MATE) return fmt::format("#{}", s->value);
    return cpText(cp);
}

}  // namespace

std::string bestText(const GradedMove& g) {
    if (g.best_pv.empty()) return {};
    chess::Board board;
    if (!board.setFen(g.fen)) return {};
    chess::Move m = chess::Move::NO_MOVE;
    try {
        m = chess::uci::uciToMove(board, g.best_pv.front());
    } catch (const std::exception&) {
    }
    if (m == chess::Move::NO_MOVE) return {};
    return trf("The best: {} ({})", numberedSan(board, m), scoreText(g.best_score, g.best_cp));
}

GradeCounts gradeCounts(std::span<const GradedMove> moves) {
    GradeCounts out;
    for (const auto& m : moves) ++out.by_grade[static_cast<std::size_t>(m.grade)];
    return out;
}

std::optional<double> gradedAccuracy(const ReplayGame& game, bool chess960, std::span<const GradedMove> moves) {
    if (moves.empty()) return std::nullopt;
    const auto mean = [&] {
        double sum = 0;
        for (const auto& m : moves) sum += m.accuracy;
        return sum / static_cast<double>(moves.size());
    };
    if (chess960) return mean();
    // The line from the first graded move to the last, each position analysed: before a user's move its search's best
    // line, after it the move's own line.
    const int first = moves.front().ply, last = moves.back().ply;
    if (first < 0 || last < first || last >= static_cast<int>(game.moves.size())) return mean();
    ReplayGame line;
    line.start_fen = moves.front().fen;
    for (int p = first; p <= last; ++p) {
        ReplayMove m = game.moves[static_cast<std::size_t>(p)];
        m.book       = false;
        line.moves.push_back(std::move(m));
    }
    GameReview review;
    review.positions.resize(line.moves.size() + 1);
    for (const auto& g : moves) {
        const int i = g.ply - first;
        if (i < 0 || i >= static_cast<int>(line.moves.size())) continue;
        auto& before = review.positions[static_cast<std::size_t>(i)];
        before.score = g.best_score;
        before.best  = g.best_pv.empty() ? std::string() : g.best_pv.front();
        before.pv    = joined(g.best_pv);
        before.depth = g.depth;
        auto& after  = review.positions[static_cast<std::size_t>(i + 1)];
        if (usable(g.played_score) && g.played_pv.size() > 1) {
            after.score = afterScore(*g.played_score);
            after.best  = g.played_pv[1];
            after.pv    = joined(g.played_pv, 1);
            after.depth = g.depth;
        }
    }
    const auto reviewed = commentaryReview(line, false, review);
    if (!reviewed) return mean();
    const auto mover =
        game.moves[static_cast<std::size_t>(first)].mover == chess::Color::WHITE ? Color::White : Color::Black;
    if (const auto a = reviewed->report.side(mover).accuracy) return *a;
    return mean();
}

// ---------------------------------------------------------------------------
// What a move changed

std::vector<MoveChange> moveChanges(const std::string& fen, const std::string& uci, std::span<const std::string> line,
                                    bool count_material) {
    const auto before = commentary::Position::fromFen(fen);
    if (!before) return {};
    const auto mv = before->parseUci(uci);
    if (!mv) return {};
    auto after = *before;
    after.playUnchecked(*mv);
    const Color mover = before->turn();
    std::vector<MoveChange> out;
    const auto add = [&](MoveChange c) {
        if (std::find(out.begin(), out.end(), c) == out.end()) out.push_back(c);
    };
    using K = MoveChange::Kind;

    // What the move does: castling, a fork, a threat.
    bool castled = false;
    for (const auto& f : commentary::moveFacts(*before, *mv)) {
        std::visit(
            [&](const auto& x) {
                using T = std::decay_t<decltype(x)>;
                if constexpr (std::is_same_v<T, cf::Castles>) {
                    castled = true;
                    add({.kind = K::Castles, .side = x.side, .rank = 3});
                } else if constexpr (std::is_same_v<T, cf::ThreatensMate>) {
                    add({.kind = K::MateThreat, .side = x.side, .rank = 0});
                } else if constexpr (std::is_same_v<T, cf::ThreatensCapture>) {
                    add({.kind = K::Threat, .side = x.side, .piece = x.target, .rank = 2});
                } else if constexpr (std::is_same_v<T, cf::Fork>) {
                    if (x.targets.size() >= 2)
                        add({.kind  = K::Fork,
                             .side  = x.attacker.color,
                             .piece = x.targets[0],
                             .by    = x.targets[1],
                             .rank  = 2});
                }
            },
            f);
    }
    // The material, once the captures settle along the line.
    if (count_material) {
        // The move, its answer and the exchanges that settle it (commentary::SETTLING_PLIES): later captures belong
        // to later moves.
        std::vector<commentary::Move> moves{*mv};
        auto at = after;
        for (std::size_t i = 1; i < line.size() && i < commentary::SETTLING_PLIES; ++i) {
            const auto next = at.parseUci(line[i]);
            if (!next) break;
            moves.push_back(*next);
            at.playUnchecked(*next);
        }
        if (const auto m = commentary::material(*before, moves))
            if (const auto* w = std::get_if<cf::WinsMaterial>(&*m); w && w->pawns > 0) {
                MoveChange c{.kind = w->side == mover ? K::WinsMaterial : K::GivesMaterial, .side = mover, .rank = 1};
                c.pawns = w->pawns;
                if (w->taken) {
                    c.piece     = *w->taken;
                    c.has_piece = true;
                }
                add(c);
            }
    }
    // Pins made or lifted: to the king, or to a piece worth more.
    const auto pins_before = relativePins(before->board()), pins_after = relativePins(after.board());
    for (const auto& p : pins_after) {
        if (std::find(pins_before.begin(), pins_before.end(), p) != pins_before.end()) continue;
        // The same piece pinned before, by the same pinner or to the same piece: not a new pin.
        const bool held = std::any_of(pins_before.begin(), pins_before.end(), [&](const RelativePin& b) {
            return b.pinned == p.pinned && (b.pinner.square == p.pinner.square || b.behind == p.behind);
        });
        if (held) continue;
        add({.kind   = p.pinner.color == mover ? K::PinMade : K::Pinned,
             .side   = p.pinner.color,
             .piece  = p.pinned,
             .by     = p.pinner,
             .behind = p.behind,
             .rank   = 2});
    }
    for (const auto& p : pins_before) {
        const bool still = std::any_of(pins_after.begin(), pins_after.end(),
                                       [&](const RelativePin& a) { return a.pinned.square == p.pinned.square; });
        // A piece pinned no longer, still on the board where it stood: not taken, the pin is lifted.
        const auto now = Placed::at(after.board(), p.pinned.square);
        if (still || !now || *now != p.pinned) continue;
        add({.kind = K::PinLifted, .side = p.pinner.color, .piece = p.pinned, .by = p.pinner, .rank = 2});
    }
    // The right to castle lost without castling.
    for (const auto c : {Color::White, Color::Black})
        if (before->castles().hasColor(c) && !after.castles().hasColor(c) && !(castled && c == mover))
            add({.kind = K::LosesCastling, .side = c, .rank = 3});
    // The lasting features the move brought, or took away.
    const auto was = staticFacts(*before), now = staticFacts(after);
    const auto added = [&](Static kind, Color side) -> std::optional<StaticFact> {
        if (countOf(now, kind, side) <= countOf(was, kind, side)) return std::nullopt;
        for (const auto& f : now)
            if (f.kind == kind && f.side == side && std::find(was.begin(), was.end(), f) == was.end()) return f;
        return std::nullopt;
    };
    const auto lost_castling = [&](Color side) {
        return std::any_of(out.begin(), out.end(),
                           [&](const MoveChange& c) { return c.kind == K::LosesCastling && c.side == side; });
    };
    for (const auto side : {mover, !mover}) {
        // A king that leaves its shelter as it loses the right to castle: the one fact says it.
        if (const auto f = added(Static::Exposed, side); f && !lost_castling(side))
            add({.kind = K::KingExposed, .side = side, .piece = f->piece, .rank = 3});
        if (!castled && countOf(now, Static::Exposed, side) < countOf(was, Static::Exposed, side))
            add({.kind = K::KingSheltered, .side = side, .rank = 4});
        if (const auto f = added(Static::Passed, side))
            add({.kind = K::PassedPawn, .side = side, .piece = f->piece, .rank = 4});
        if (const auto f = added(Static::Isolated, side))
            add({.kind = K::IsolatedPawn, .side = side, .piece = f->piece, .rank = 5});
        if (const auto f = added(Static::Doubled, side))
            add({.kind = K::DoubledPawns, .side = side, .file = f->file, .rank = 5});
        if (const auto f = added(Static::Backward, side))
            add({.kind = K::BackwardPawn, .side = side, .piece = f->piece, .rank = 5});
        if (added(Static::Lead, side)) add({.kind = K::DevelopmentLead, .side = side, .rank = 6});
        if (countOf(now, Static::Lead, side) < countOf(was, Static::Lead, side))
            add({.kind = K::LeadGone, .side = side, .rank = 6});
        if (const auto f = added(Static::RookOpen, side))
            add({.kind = K::RookOpenFile, .side = side, .piece = f->piece, .file = f->file, .rank = 6});
        if (const auto f = added(Static::RookSeventh, side))
            add({.kind = K::RookSeventh, .side = side, .piece = f->piece, .rank = 6});
        if (const auto f = added(Static::Outpost, side))
            add({.kind = K::Outpost, .side = side, .piece = f->piece, .rank = 6});
    }
    std::stable_sort(out.begin(), out.end(), [](const MoveChange& a, const MoveChange& b) { return a.rank < b.rank; });
    if (out.size() > CHANGES_SAID) out.resize(CHANGES_SAID);
    return out;
}

std::string changeText(const MoveChange& c) {
    using K           = MoveChange::Kind;
    const bool white  = c.side == Color::White;
    const auto file   = std::string(1, fileLetter(c.file));
    const auto square = squareName(c.piece.square);
    switch (c.kind) {
        case K::MateThreat:
            return TR("Threatens mate.");
        case K::WinsMaterial:
            if (c.has_piece) return trf("Wins {}.", pieceText(c.piece));
            return c.pawns == 1 ? std::string(TR("Wins a pawn.")) : trf("Wins material: {} pawns' worth.", c.pawns);
        case K::GivesMaterial:
            if (c.has_piece) return trf("Gives up {}.", pieceText(c.piece));
            return c.pawns == 1 ? std::string(TR("Gives up a pawn."))
                                : trf("Gives up material: {} pawns' worth.", c.pawns);
        case K::Fork:
            return trf("Forks {} and {}.", pieceText(c.piece), pieceText(c.by));
        case K::Threat:
            return trf("Threatens to win {}.", pieceText(c.piece));
        case K::PinMade:
            if (c.behind.role == Role::King) return trf("Pins {} to its king.", pieceText(c.piece));
            return trf("Pins {} to {}.", pieceText(c.piece), pieceText(c.behind));
        case K::Pinned:
            return trf("A pin on {}, held to {}.", pieceText(c.piece), pieceText(c.behind));
        case K::PinLifted:
            return trf("The pin on {} is lifted.", pieceText(c.piece));
        case K::Castles:
            return white ? TR("Castles: the white king in safety.") : TR("Castles: the black king in safety.");
        case K::LosesCastling:
            return white ? TR("The white king can no longer castle.") : TR("The black king can no longer castle.");
        case K::KingExposed:
            return white ? TR("The white king loses its shelter.") : TR("The black king loses its shelter.");
        case K::KingSheltered:
            return white ? TR("The white king is sheltered again.") : TR("The black king is sheltered again.");
        case K::PassedPawn:
            return white ? trf("A passed pawn for White on {}.", square)
                         : trf("A passed pawn for Black on {}.", square);
        case K::IsolatedPawn:
            return white ? trf("An isolated pawn for White on {}.", square)
                         : trf("An isolated pawn for Black on {}.", square);
        case K::DoubledPawns:
            return white ? trf("Doubled pawns for White on the {}-file.", file)
                         : trf("Doubled pawns for Black on the {}-file.", file);
        case K::BackwardPawn:
            return white ? trf("A backward pawn for White on {}.", square)
                         : trf("A backward pawn for Black on {}.", square);
        case K::DevelopmentLead:
            return white ? TR("White leads in development.") : TR("Black leads in development.");
        case K::LeadGone:
            return white ? TR("White's lead in development is gone.") : TR("Black's lead in development is gone.");
        case K::RookOpenFile:
            return trf("A rook on the open {}-file.", file);
        case K::RookSeventh:
            return trf("A rook on the seventh rank ({}).", square);
        case K::Outpost:
            return trf("A knight on an outpost on {}.", square);
    }
    return {};
}

std::string changesText(std::span<const MoveChange> changes) {
    std::string out;
    for (const auto& c : changes) out += (out.empty() ? "" : " ") + changeText(c);
    return out;
}

std::vector<SummaryItem> summaryItems(std::vector<SummaryItem> all) {
    // What cost something first, then the most telling, the game's order kept between equals; then back in the game's
    // order.
    std::vector<std::size_t> order(all.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const bool ca = all[a].cost > 0, cb = all[b].cost > 0;
        if (ca != cb) return ca;
        return all[a].change.rank < all[b].change.rank;
    });
    if (order.size() > SUMMARY_ITEMS) order.resize(SUMMARY_ITEMS);
    std::sort(order.begin(), order.end());
    std::vector<SummaryItem> out;
    for (const auto i : order) out.push_back(all[i]);
    return out;
}

std::string summaryText(std::span<const SummaryItem> items) {
    std::string out;
    for (const auto& item : items) {
        auto one = trf("{}: {}", item.move, changeText(item.change));
        if (item.cost > 0) one += " " + trf("It cost {:.2f}.", item.cost);
        out += (out.empty() ? "" : " ") + one;
    }
    return out;
}

// ---------------------------------------------------------------------------
// The kept game

void writeGoalRecord(nlohmann::json& line, const GoalRecord& r) {
    if (r.goal == PlayGoal::None) return;
    line["goal"]        = r.goal;
    line["goal_moves"]  = r.moves;
    line["goal_result"] = goalResultTag(r.state);
    if (r.accuracy) line["accuracy"] = std::round(*r.accuracy * 10.0) / 10.0;
    line["grades"] = r.grades;
    if (r.review) line["goal_review"] = true;
}

GoalRecord readGoalRecord(const nlohmann::json& line) {
    GoalRecord r;
    if (!line.is_object() || !line.contains("goal")) return r;
    try {
        r.goal  = line.at("goal").get<PlayGoal>();
        r.moves = line.value("goal_moves", 0);
        r.state = goalStateOfTag(line.value("goal_result", std::string()));
        if (const auto it = line.find("accuracy"); it != line.end() && it->is_number()) r.accuracy = it->get<double>();
        if (const auto it = line.find("grades"); it != line.end() && it->is_array() && it->size() == r.grades.size())
            for (std::size_t i = 0; i < r.grades.size(); ++i) r.grades[i] = (*it)[i].get<int>();
        r.review = line.value("goal_review", false);
    } catch (const std::exception&) {
        return {};
    }
    return r;
}

std::string goalRecordText(const GoalRecord& r) {
    if (r.goal == PlayGoal::None) return {};
    const char* result = r.state == GoalState::Reached  ? TR("reached")
                         : r.state == GoalState::Failed ? TR("not reached")
                                                        : TR("not decided");
    return trf("graded, goal: {}, {}", goalName(r.goal), result);
}

}  // namespace fcg
