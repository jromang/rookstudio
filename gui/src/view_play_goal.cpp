// A position played out against the engine with a goal (#208, mockup M27, Position): the Play page's card "The goal"
// (the goal proposed from the starting evaluation, its span, one click to change either), the moves graded during the
// game with what each changed, the goal followed and the game stopped once it is decided, and the end (the goal
// reached or not, the evaluations, the accuracy, the grades, what changed, the positions that go to the day's review).
// The rules are position_goal.hpp's; the cards of the day's review played_positions.hpp's.

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <sstream>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "app.hpp"
#include "board_text.hpp"
#include "guide.hpp"
#include "hint_ladder.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "play_rules.hpp"
#include "played_positions.hpp"
#include "tablebases.hpp"
#include "training_page.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::chip;
using ui::wrapped;

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

ImU32 gradeColour(MoveGrade grade) {
    switch (grade) {
        case MoveGrade::Best:
        case MoveGrade::Excellent:
        case MoveGrade::Good:
            return ui::GOOD;
        case MoveGrade::Inaccuracy:
            return ImGui::GetColorU32(ImGuiCol_TextDisabled);
        case MoveGrade::Mistake:
            return ui::WARN;
        case MoveGrade::Blunder:
            return ui::BAD;
    }
    return ImGui::GetColorU32(ImGuiCol_Text);
}

// "excellent · −0.02": the grade and what it lost, when it lost something.
std::string gradeLabel(const GradedMove& g) {
    std::string out = gradeName(g.grade);
    if (g.grade != MoveGrade::Best && g.lossPawns() >= 0.005) out += fmt::format(" · {:+.2f}", -g.lossPawns());
    return out;
}

}  // namespace

// ---------------------------------------------------------------------------
// The sheet

void App::playBoardPosition() {
    auto& s = playSettings();
    // A variant's game (#215): the Play page with its variant and the Board's position, the user the side to move;
    // no goal (its grades are chess's).
    if (board_.variantGame()) {
        s.rules      = board_.variant;
        s.from_board = true;
        s.pawn_game.clear();
        s.handicap = Handicap::None;
        s.goal     = PlayGoal::None;
        s.colour   = boardPosition(board_.game, board_.variant, board_.ply).sideToMove() == study::WHITE_SIDE ? 0 : 1;
        s.part     = 0;
        play_part_ = 0;
        savePlaySettings();
        page_ = Page::Play;
        followPage();
        return;
    }
    if (study::lichessVariant(s.rules)) s.rules = study::Variant::Standard;  // a chess position: chess's rules
    s.pawn_game.clear();
    s.from_board = true;
    s.handicap   = Handicap::None;
    // The user plays the side to move, the goal proposed once the analysis engine has evaluated the position.
    chess::Board board;
    board.set960(board_.chess960);
    if (board.setFen(boardFen())) s.colour = board.sideToMove() == chess::Color::WHITE ? 0 : 1;
    if (s.goal == PlayGoal::None) s.goal = PlayGoal::Keep;  // shown at once, the proposal replacing it
    goal_probe_.propose = true;
    goal_probe_.cp.reset();
    goal_probe_.fen.clear();
    s.part     = 0;
    play_part_ = 0;
    savePlaySettings();
    page_ = Page::Play;
    followPage();
}

std::optional<int> App::goalStartCp(const std::string& fen) {
    auto& p = goal_probe_;
    if (p.fen == fen && p.cp) return p.cp;
    if (engineGameRunning()) return std::nullopt;  // never beside a game being played
    const auto* engine = analysisEngine();
    if (!engine) return std::nullopt;
    if (p.fen != fen || !p.search) {
        p.fen = fen;
        p.cp.reset();
        if (!p.search) p.search = std::make_unique<Analyser>();
        AnalysisSettings settings;
        settings.engine  = engine->name;
        settings.threads = 1;
        settings.multipv = 1;
        if (!p.search->active() || p.search->engine() != engine->name) p.search->start(*engine, settings);
        SearchLimit limit;
        limit.movetime_ms = 1000;
        p.search->analyse(AnalysisPosition{fen, {}, false}, limit, true);
        return std::nullopt;
    }
    p.search->poll();
    const auto& lines = p.search->lines();
    if (p.search->position().fen == fen && (p.search->finished() || p.search->searchSeconds() >= 1.0) &&
        !lines.empty() && lines.front().score)
        p.cp = warningCp(*lines.front().score);
    return p.cp;
}

void App::drawPlayGoal(PlaySettings& s, bool& changed) {
    const ui::TopicRegion topic(guide::topics::PlayingPosition);
    ui::beginCard("##play_goal");
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("The goal"));
    ImGui::PopFont();
    const auto* engine  = analysisEngine();
    // The rules (#215): no goal in a variant nor in Chess960, said with why.
    const auto rules_off = goalOff(s.rules);
    const bool chess960  = !rules_off.empty() || (s.from_board && board_.chess960);
    // The start, and its evaluation for the side the user plays (the side to move when at random).
    const auto fen = playStartFen(s, s.colour == 1 ? chess::Color::WHITE : chess::Color::BLACK, nullptr);
    std::optional<int> cp;
    const bool wanted = s.goal != PlayGoal::None || goal_probe_.propose;
    if (!fen.empty() && engine && !chess960 && wanted && !engineGameRunning()) {
        if (const auto at = goalStartCp(fen)) {
            const auto to_move    = chess::Board(fen).sideToMove();
            const bool user_white = s.colour == 2 ? to_move == chess::Color::WHITE : s.colour == 0;
            cp                    = (to_move == chess::Color::WHITE) == user_white ? *at : -*at;
        }
    }
    if (goal_probe_.propose && cp) {
        s.goal              = proposedGoal(*cp);
        s.goal_moves        = goalHasSpan(s.goal) ? GOAL_MOVES : s.goal_moves;
        goal_probe_.propose = false;
        changed             = true;
    }
    ImGui::BeginDisabled(!engine || chess960);
    bool first = true;
    for (const auto goal : {PlayGoal::None, PlayGoal::Win, PlayGoal::Hold, PlayGoal::Keep}) {
        const char* label = goalName(goal);
        if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(label).x + px(24), px(4));
        first = false;
        if (chip(label, s.goal == goal, fmt::format("play_goal{}", static_cast<int>(goal)).c_str()) && s.goal != goal) {
            s.goal              = goal;
            goal_probe_.propose = false;  // the user's choice stands
            changed             = true;
        }
        tip(goalRulesText());
    }
    ImGui::EndDisabled();
    if (!engine) {
        ImGui::PushTextWrapPos();
        wrapped(TR("A goal needs an engine for the analysis, which grades the moves: add one on the Engines page."),
                true);
        ImGui::PopTextWrapPos();
    } else if (chess960) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", rules_off.empty() ? TR("No goal in Chess960.") : rules_off.c_str());
        ImGui::PopTextWrapPos();
    } else if (s.goal != PlayGoal::None) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("Over"));
        ImGui::SameLine();
        if (goalHasSpan(s.goal)) {
            ImGui::SetNextItemWidth(px(150));
            if (ImGui::BeginCombo("##play_goal_span", spanText(s.goal_moves).c_str())) {
                for (const int moves : GOAL_SPANS)
                    if (ImGui::Selectable(spanText(moves).c_str(), s.goal_moves == moves)) {
                        s.goal_moves = moves;
                        changed      = true;
                    }
                ImGui::EndCombo();
            }
            tip(TR("Your moves the goal is played over; to the end, the game decides it."));
        } else {
            ImGui::TextUnformatted(TR("to the end: to the mate, or a win the tables confirm"));
        }
        ImGui::PushTextWrapPos();
        wrapped(trf("Each move graded at once against the engine's best, with what it changed; the hints, {} a game "
                    "(Alt+H).",
                    HINTS),
                true);
        if (cp)
            wrapped(trf("Proposed from the starting evaluation ({}): {}. One click changes it.", cpText(*cp),
                        goalName(proposedGoal(*cp))),
                    true);
        else if (!fen.empty() && !engineGameRunning())
            wrapped(TR("The analysis engine evaluates the start, a second, to propose the goal…"), true);
        ImGui::PopTextWrapPos();
    } else {
        ImGui::PushTextWrapPos();
        wrapped(TR("A game as before. With a goal, each of your moves is graded against the engine's best, and what "
                   "it changed said."),
                true);
        ImGui::PopTextWrapPos();
    }
    ui::endCard();
}

// ---------------------------------------------------------------------------
// The game

std::optional<int> App::goalTablesSay(const chess::Board& board) {
    const int pieces = static_cast<int>(board.occ().count());
    if (board.chess960() || !board.castlingRights().isEmpty() || diskTablesLocked() || pieces > diskTablesPieces())
        return std::nullopt;
    const auto paths = endgameTablesPaths();
    if (paths.empty()) return std::nullopt;
    const auto held = lockSyzygy();
    if (loadSyzygy(paths) <= 0) return std::nullopt;
    const auto verdict = probeTables(board, paths, false);
    if (!verdict) return std::nullopt;
    return verdict->rule50 ? 0 : verdict->result;
}

void App::engineGameGraded(int ply, chess::Move move, std::optional<GradedMove> graded) {
    auto& g    = *engine_game_;
    auto& goal = g.kept.goal;
    if (!goal.on() || goal.decided()) return;
    // What the tables say after the move, the engine to move then.
    std::optional<int> tables;
    auto board = boardAt(board_.match_state.current, board_.chess960, ply);
    board.makeMove<true>(move);
    if (const auto t = goalTablesSay(board)) tables = -*t;
    std::optional<int> cp;
    if (graded) {
        graded->ply = ply;
        cp          = graded->played_cp;
        if (!goal.start_cp && goal.played == 0) goal.start_cp = graded->best_cp;
        std::erase_if(g.kept.graded, [&](const GradedMove& m) { return m.ply >= ply; });
        g.kept.graded.push_back(std::move(*graded));
    }
    g.accounted = ply;
    goalAfterMove(goal, cp, tables);
    if (goal.decided()) boardToast(goalVerdictText(goal));
}

void App::engineGameChanges(const ReplayGame& game) {
    auto& g        = *engine_game_;
    const auto you = g.kept.white ? chess::Color::WHITE : chess::Color::BLACK;
    for (int p = 0; p < static_cast<int>(game.moves.size()); ++p) {
        if (g.changes.contains(p)) continue;
        const auto& m     = game.moves[static_cast<std::size_t>(p)];
        const auto before = boardAt(game, g.kept.chess960, p);
        const auto uci    = chess::uci::moveToUci(m.move, false);
        std::vector<std::string> line{uci};
        bool material = true;
        for (const auto& graded : g.kept.graded) {
            // The user's move: the line its grade searched, the engine's answers after it.
            if (m.mover == you && graded.ply == p && !graded.played_pv.empty() && graded.played_pv.front() == uci)
                line = graded.played_pv;
            // The engine's reply that line expected: its material was counted with the user's move.
            if (m.mover != you && graded.ply == p - 1 && graded.played_pv.size() > 1 && graded.played_pv[1] == uci)
                material = false;
        }
        g.changes[p] = moveChanges(before.getFen(), uci, line, material);
    }
}

void App::pollEngineGameGoal() {
    auto& g        = *engine_game_;
    auto& b        = board_;
    const auto& st = b.match_state;
    auto& goal     = g.kept.goal;
    if (!goal.on() || !b.match) return;
    const int plies = static_cast<int>(st.current.moves.size());
    const auto you  = g.kept.white ? chess::Color::WHITE : chess::Color::BLACK;
    // Moves taken back: their grades and what they changed gone, the goal counted again from the grades left.
    if (st.takebacks != g.takebacks) {
        g.takebacks = st.takebacks;
        std::erase_if(g.kept.graded, [&](const GradedMove& m) { return m.ply >= plies; });
        std::erase_if(g.changes, [&](const auto& c) { return c.first >= plies; });
        g.accounted = std::min(g.accounted, plies - 1);
        GoalTrack fresh;
        fresh.goal     = goal.goal;
        fresh.moves    = goal.moves;
        fresh.start_cp = goal.start_cp;
        for (const auto& m : g.kept.graded) goalAfterMove(fresh, m.played_cp);
        goal = fresh;
    }
    // A move played before the search could weigh it: counted, without an evaluation.
    for (int p = g.accounted + 1; p < plies && !goal.decided(); ++p) {
        if (st.current.moves[static_cast<std::size_t>(p)].mover != you) continue;
        g.accounted = p;
        goalAfterMove(goal, std::nullopt);
    }
    engineGameChanges(st.current);
    // The goal decided: the game stops once the move that decided it shows.
    if (goal.decided() && !g.goal_stop && st.running && plies > g.accounted) {
        g.goal_stop = true;
        b.match->stop();
        return;
    }
}

void App::engineGameScript() {
    auto& g         = *engine_game_;
    auto& b         = board_;
    const auto& st  = b.match_state;
    const int plies = static_cast<int>(st.current.moves.size());
    // A variant's game (#215): nothing searches while the user thinks; each move played at their turn, by its rules
    // ("P_d6" a drop: a --shot's word holds no '@').
    if (study::lichessVariant(g.kept.variant)) {
        if (g.script.empty() || !b.match || !st.running || !b.humanTurn()) return;
        auto uci = g.script.front();
        g.script.pop_front();
        std::replace(uci.begin(), uci.end(), '_', '@');
        if (const auto move = study::parseVariantUci(boardPosition(st.current, b.variant, plies), uci))
            boardMove(*move);
        return;
    }
    // The moves a --focus word plays, each once the search has looked a second at least: a goal's (#208), or the
    // opponent's remarks' praise (#220).
    if (!g.script.empty() && b.match && st.running && b.humanTurn() && !g.pending && !g.held && g.hint &&
        g.search_ply == plies && (g.hint->finished() || g.hint->searchSeconds() >= 1.2)) {
        const auto uci = g.script.front();
        g.script.pop_front();
        const auto board = boardAt(st.current, b.chess960, plies);
        try {
            // A move the game no longer allows (the engine answered otherwise) is left out.
            const auto move = chess::uci::uciToMove(board, uci);
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (move != chess::Move::NO_MOVE && std::find(legal.begin(), legal.end(), move) != legal.end())
                boardMove(move);
        } catch (const std::exception&) {
        }
    }
}

void App::giveUpGoal() {
    if (!engineGameRunning() || engine_game_->waiting) return;
    auto& g = *engine_game_;
    if (!g.kept.goal.on() || g.kept.goal.decided()) return;
    goalGivenUp(g.kept.goal);
    g.pending.reset();
    g.held.reset();
    g.grade_pending.reset();
    g.script.clear();
}

void App::playPositionAgain() {
    if (!engine_game_ || !engine_game_->over || !engine_game_->kept.goal.on()) return;
    const auto& g = *engine_game_;
    PositionStart start;
    start.fen      = g.kept.start_fen;
    start.white    = g.kept.white;
    start.goal     = g.kept.goal.goal;
    start.moves    = g.kept.goal.moves;
    start.start_cp = g.kept.goal.start_cp;
    closeEngineGame();
    if (!startEngineGame(std::nullopt, &start)) boardToast(play_error_);
}

void App::drawGradedMoves() {
    const ui::TopicRegion topic(guide::topics::PlayingPosition);
    auto& g          = *engine_game_;
    const auto& st   = board_.match_state;
    const auto& goal = g.kept.goal;
    const auto you   = g.kept.white ? chess::Color::WHITE : chess::Color::BLACK;
    // The goal, how far it is, where it started.
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.05f);
    ImGui::TextUnformatted(goalVerdictText(goal).c_str());
    ImGui::PopFont();
    tip(goalRulesText());
    {
        std::string line = goal.span() > 0 ? trf("{} of {} moves", goal.played, goal.span())
                                           : trn("{} move played, to the end", "{} moves played, to the end",
                                                 static_cast<uint64_t>(goal.played), goal.played);
        if (goal.start_cp) line += " · " + trf("at the start {}", cpText(*goal.start_cp));
        ImGui::TextDisabled("%s", line.c_str());
        if (goal.below > 0 && !goal.decided()) {
            ImGui::SameLine();
            ImGui::TextColored(
                ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                trf("· below {} for {} of {} moves", cpText(goalLine(goal.goal)), goal.below, GOAL_RUN).c_str());
        }
    }
    if (!g.kept.card.empty())
        ImGui::TextDisabled("%s", trf("From the day's review: a position where you went wrong, played out again over "
                                      "{} moves.",
                                      GOAL_REVIEW_MOVES)
                                      .c_str());
    ImGui::TextDisabled("%s", TR("Ctrl+Z takes a move back (counted) · Esc gives up the goal"));
    // The moves graded, the engine's answers after them.
    const auto& game = st.current;
    std::vector<int> mine;
    for (int p = 0; p < static_cast<int>(game.moves.size()); ++p)
        if (game.moves[static_cast<std::size_t>(p)].mover == you) mine.push_back(p);
    if (mine.empty()) {
        ui::wrapped(TR("Each of your moves is graded at once against the engine's best; a line says what it changed "
                       "only when it changes something: a king's safety, the pawns, the development, the pieces' "
                       "activity, a threat. The commentary's facts, without a language model."),
                    true);
        return;
    }
    // As high as its rows, a third of the window at most, then scrolled.
    ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0),
                                        ImVec2(FLT_MAX, std::max(px(120), ImGui::GetIO().DisplaySize.y * 0.3f)));
    ImGui::BeginChild("##graded_moves", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY);
    if (ImGui::BeginTable("##graded", 3, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("##move", ImGuiTableColumnFlags_WidthFixed, px(78));
        ImGui::TableSetupColumn("##grade", ImGuiTableColumnFlags_WidthFixed, px(128));
        ImGui::TableSetupColumn("##said", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        for (const int p : mine) {
            const auto& m            = game.moves[static_cast<std::size_t>(p)];
            const auto before        = boardAt(game, board_.chess960, p);
            const GradedMove* graded = nullptr;
            for (const auto& x : g.kept.graded)
                if (x.ply == p) graded = &x;
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
            ImGui::TextUnformatted(numberedSan(before, m.move).c_str());
            ImGui::PopFont();
            ImGui::TableNextColumn();
            if (graded)
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(gradeColour(graded->grade)), "%s",
                                   gradeLabel(*graded).c_str());
            else
                ImGui::TextDisabled("%s", TR("not graded"));
            if (!graded && ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("Played before the analysis engine could weigh it."));
            ImGui::TableNextColumn();
            std::string said;
            if (const auto it = g.changes.find(p); it != g.changes.end()) said = changesText(it->second);
            if (graded && graded->grade >= MoveGrade::Inaccuracy)
                said += (said.empty() ? "" : " ") + bestText(*graded) + ".";
            if (p + 1 < static_cast<int>(game.moves.size())) {
                const auto& reply = game.moves[static_cast<std::size_t>(p + 1)];
                said += (said.empty() ? "" : " · ") + numberedSan(boardAt(game, board_.chess960, p + 1), reply.move);
                if (const auto it = g.changes.find(p + 1); it != g.changes.end() && !it->second.empty())
                    said += ": " + changesText(it->second);
            }
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(said.c_str());
            ImGui::PopTextWrapPos();
        }
        ImGui::EndTable();
    }
    // The last row in sight as the game goes.
    if (g.changes.size() != static_cast<std::size_t>(ImGui::GetStateStorage()->GetInt(ImGui::GetID("##seen"), -1))) {
        ImGui::GetStateStorage()->SetInt(ImGui::GetID("##seen"), static_cast<int>(g.changes.size()));
        ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();
}

// ---------------------------------------------------------------------------
// The end

void App::drawGoalEnd(bool& close, bool& again) {
    auto& g          = *engine_game_;
    auto& b          = board_;
    const auto& goal = g.kept.goal;
    const auto& game = g.final_game;
    ui::beginTinted("##engine_game_end", ui::ACCENT);
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.25f);
    ui::wrapped(goalVerdictText(goal));
    ImGui::PopFont();
    if (const auto why = goalWhyText(goal); !why.empty()) ui::wrapped(why, true);
    // The evaluations at the start and the end, the accuracy.
    {
        std::string line;
        if (goal.start_cp) line = trf("{} at the start", cpText(*goal.start_cp));
        if (goal.last_cp)
            line += (line.empty() ? "" : ", ") + trn("{} after {} move", "{} after {} moves",
                                                     static_cast<uint64_t>(goal.played), cpText(*goal.last_cp),
                                                     goal.played);
        if (g.accuracy)
            line +=
                (line.empty() ? "" : " · ") + trf("accuracy {:.0f} % (as a game's review measures it)", *g.accuracy);
        if (!line.empty()) ui::wrapped(line);
    }
    // The grades, the hints and the takebacks.
    {
        const auto counts = gradeCounts(g.kept.graded);
        bool first        = true;
        for (const auto grade : ALL_GRADES) {
            const auto text = fmt::format("{}: {}", gradeName(grade), counts.of(grade));
            if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(text.c_str()).x, px(16));
            first = false;
            if (grade >= MoveGrade::Mistake && counts.of(grade) > 0)
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(gradeColour(grade)), "%s", text.c_str());
            else
                ImGui::TextDisabled("%s", text.c_str());
        }
        const auto extras = trf("hints: {} · takebacks: {}", g.hints_used, g.record.takebacks);
        ui::sameLineOrWrap(ImGui::CalcTextSize(extras.c_str()).x, px(16));
        ImGui::TextDisabled("%s", extras.c_str());
    }
    // What changed over the game.
    if (!g.summary.empty()) {
        ui::beginCard("##goal_summary");
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(TR("What changed, in short"));
        ImGui::PopFont();
        ui::wrapped(g.summary, true);
        ui::endCard();
    }
    // The positions that come back in the day's review.
    {
        ui::beginCard("##goal_to_review");
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ImGui::TextUnformatted(TR("To review"));
        ImGui::PopFont();
        std::string moves;
        int n = 0;
        for (const auto& m : g.kept.graded) {
            if (m.grade != MoveGrade::Mistake && m.grade != MoveGrade::Blunder) continue;
            chess::Board before;
            if (!before.setFen(m.fen)) continue;
            try {
                const auto move = chess::uci::uciToMove(before, m.move);
                moves += (moves.empty() ? "" : ", ") + numberedSan(before, move) +
                         (m.grade == MoveGrade::Blunder ? "??" : "?") + fmt::format(" ({:+.2f})", -m.lossPawns());
                ++n;
            } catch (const std::exception&) {
            }
        }
        if (n == 0)
            ui::wrapped(TR("No mistake: nothing goes to the day's review."), true);
        else
            ui::wrapped(trn("{} · the position before it goes to the day's review: it comes back on its day, to play "
                            "from there against the engine with the same goal over {} moves.",
                            "{} · the positions before them go to the day's review: each comes back on its day, to "
                            "play from there against the engine with the same goal over {} moves.",
                            static_cast<uint64_t>(n), moves, GOAL_REVIEW_MOVES),
                        true);
        if (g.cards_made < n && n > 0)
            ui::wrapped(TR("A position that already has its card keeps it, as it was."), true);
        ui::endCard();
    }
    // What comes next: the day's review going on, or the position played again.
    const bool reviewing = training_->reviewRunning() && !g.kept.card.empty();
    if (reviewing) {
        const bool enter = keyboard::available() && keyboard::enterPressed();
        training_->drawReviewNext(enter);
    } else if (ui::primaryButton((std::string(TR("Play again from here")) + " · " + TR("Enter")).c_str())) {
        again = true;
    }
    if (!reviewing) tip(TR("The same start, the same goal and span, against the same engine."));
    ImGui::SameLine();
    if (ImGui::Button(TR("Open the game on the Board"))) close = true;
    tip(TR("The end closes: the game stays on the board as any game, saved in its database."));
    ImGui::SameLine();
    ImGui::BeginDisabled(g.reviewed || b.reviewing() || game.moves.empty());
    if (ImGui::Button(TR("Review it##goal"))) {
        g.reviewed = true;
        startGameReview();
    }
    ImGui::EndDisabled();
    if (!g.saved_in.empty())
        ui::wrapped(trf("Kept with your other games against engines, in “{}”, marked “{}”.", g.saved_in,
                        goalRecordText(g.record.goal)),
                    true);
    else if (!g.save_error.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ui::wrapped(g.save_error);
        ImGui::PopStyleColor();
    }
    ImGui::PopTextWrapPos();
    ui::endTinted();
}

}  // namespace fcg
