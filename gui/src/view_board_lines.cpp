// The analysis's lines beyond its search, in the study Board's Analysis tab (#198, mockup M22, board 1): an engine kept
// on a position while the game is gone through (Alt+P for the first), the moves left out of its search to see the
// next one ("Without this move", searchmoves), every legal move evaluated at once with what each does (Alt+E), the
// lines copied as text; and how hard the position is to play by its lines (#202).

#include <algorithm>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include "app.hpp"
#include "board_text.hpp"
#include "engine_lines.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "practical.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

bool isAllMoves(const std::optional<BoardPage::AllMoves>& all, const std::string& engine,
                const AnalysisPosition& target) {
    return all && all->searching && all->engine == engine && all->position == target;
}

int legalCount(const chess::Board& board) {
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    return static_cast<int>(legal.size());
}

// "after 7…Nfd7, White to move", "the start, White to move".
std::string keptSaid(const AnalysisPosition& kept) {
    auto before = kept;
    std::string last;
    if (!before.moves.empty()) {
        before.moves.pop_back();
        const auto board = positionBoard(before);
        const auto move  = chess::uci::uciToMove(board, kept.moves.back());
        if (move != chess::Move::NO_MOVE) last = ui::numbered(board, move);
    }
    const bool white = positionBoard(kept).sideToMove() == chess::Color::WHITE;
    if (last.empty())
        return white ? TR("the starting position, White to move") : TR("the starting position, Black to move");
    return white ? trf("after {}, White to move", last) : trf("after {}, Black to move", last);
}

}  // namespace

AnalysisPosition App::engineTarget(const std::string& engine, const AnalysisPosition& shown) const {
    const auto it = board_.holds.find(engine);
    return it != board_.holds.end() && it->second.kept ? *it->second.kept : shown;
}

std::vector<std::string> App::engineExcluded(const std::string& engine, const AnalysisPosition& target) const {
    const auto it = board_.holds.find(engine);
    if (it == board_.holds.end() || !(it->second.excluded_at == target)) return {};
    return it->second.excluded;
}

SearchLimit App::engineLimit(const std::string& engine, const AnalysisPosition& target) const {
    SearchLimit limit;
    if (isAllMoves(board_.all_moves, engine, target)) {
        limit.movetime_ms = board_.all_moves->movetime_ms;
        return limit;
    }
    if (const auto out = engineExcluded(engine, target); !out.empty())
        limit.searchmoves = searchMovesWithout(positionBoard(target), out);
    return limit;
}

AnalysisSettings App::withAllMoves(const std::string& engine, const AnalysisPosition& target,
                                   AnalysisSettings settings) const {
    if (isAllMoves(board_.all_moves, engine, target)) settings.multipv = std::max(1, legalCount(positionBoard(target)));
    return settings;
}

void App::keepEngine(std::size_t index) {
    if (variantRefuses(VariantOff::Analysis)) return;  // a variant's game (#215)
    auto& b         = board_;
    const auto list = analysisEngines(b.settings);
    if (index >= list.size()) return;
    const auto& name = list[index].engine;
    auto& h          = b.holds[name];
    if (h.kept) {
        h.kept.reset();
        boardToast(trf("{} follows the board again", name));
        return;
    }
    if (aidsLocked()) {  // fair play (#48)
        b.message       = TR("Locked while one of your games is played on Lichess.");
        b.message_error = false;
        return;
    }
    h.kept      = analysisPosition(b.game, b.chess960, b.ply);
    h.kept_line = b.line;
    h.kept_ply  = b.ply;
    if (!b.analysing) setBoardAnalysis(true);
    boardToast(index == 0 ? trf("{} stays on this position · Alt+P lets it go", name)
                          : trf("{} stays on this position · its card lets it go", name));
}

void App::backToKept(std::size_t index) {
    auto& b         = board_;
    const auto list = analysisEngines(b.settings);
    if (index >= list.size()) return;
    auto& h = b.holds[list[index].engine];
    if (!h.kept) return;
    const auto kept = *h.kept;
    h.kept.reset();  // back there, it follows the board again
    // The game still has it where it was: the board goes there.
    if (h.kept_line >= -1 && h.kept_line < static_cast<int>(b.tree.variations.size()) &&
        analysisPosition(lineOf(b.tree, h.kept_line), b.chess960, h.kept_ply) == kept) {
        showBoardLine(h.kept_line, h.kept_ply);
        b.preview.reset();
        return;
    }
    // Another game since: the position opened on the board, the game kept in its history.
    openPositionOnBoard(positionBoard(kept).getFen(), kept.chess960, TR("The position kept"), true);
}

void App::excludeMove(std::size_t index, const std::string& uci) {
    auto& b         = board_;
    const auto list = analysisEngines(b.settings);
    if (index >= list.size() || uci.empty()) return;
    const auto& name  = list[index].engine;
    const auto target = engineTarget(name, analysisPosition(b.game, b.chess960, b.ply));
    auto& h           = b.holds[name];
    if (!(h.excluded_at == target)) {
        h.excluded.clear();
        h.best_score.reset();
        h.excluded_at = target;
    }
    if (std::find(h.excluded.begin(), h.excluded.end(), uci) != h.excluded.end()) return;
    if (static_cast<int>(h.excluded.size()) + 1 >= legalCount(positionBoard(target))) {
        boardToast(TR("The last move left cannot be left out"));
        return;
    }
    if (h.excluded.empty())
        if (const auto* a = sideAnalyser(index); a && a->position() == target && !a->lines().empty())
            h.best_score = a->lines().front().score;
    h.excluded.push_back(uci);
    if (!b.analysing) setBoardAnalysis(true);
}

void App::putBackMove(std::size_t index, const std::string& uci) {
    const auto list = analysisEngines(board_.settings);
    if (index >= list.size()) return;
    auto& h = board_.holds[list[index].engine];
    h.excluded.erase(std::remove(h.excluded.begin(), h.excluded.end(), uci), h.excluded.end());
    if (h.excluded.empty()) h.best_score.reset();
}

void App::allMoves(std::size_t index) {
    if (variantRefuses(VariantOff::Analysis)) return;  // a variant's game (#215)
    auto& b         = board_;
    const auto list = analysisEngines(b.settings);
    if (index >= list.size()) return;
    const auto& name = list[index].engine;
    if (b.all_moves && b.all_moves->engine == name) {
        b.all_moves.reset();
        return;
    }
    if (aidsLocked()) {  // fair play (#48)
        b.message       = TR("Locked while one of your games is played on Lichess.");
        b.message_error = false;
        return;
    }
    const auto target = engineTarget(name, analysisPosition(b.game, b.chess960, b.ply));
    const int n       = legalCount(positionBoard(target));
    if (n == 0) {
        boardToast(TR("No legal move here"));
        return;
    }
    if (const auto* a = sideAnalyser(index); a && a->state() != Analyser::State::Starting && a->engine() == name &&
                                             a->active() && !a->hasOption("MultiPV")) {
        boardToast(trf("{} gives one line only: it cannot weigh every move at once", name));
        return;
    }
    BoardPage::AllMoves all;
    all.engine   = name;
    all.position = target;
    // A quarter of a second a move, 3 to 20 seconds: a shallower search of each than the analysis's.
    all.movetime_ms = std::clamp<int64_t>(int64_t{250} * n, 3000, 20000);
    b.all_moves     = std::move(all);
    if (!b.analysing) setBoardAnalysis(true);
}

void App::takeAllMoves(const AnalysisPosition& shown) {
    auto& b   = board_;
    auto& all = b.all_moves;
    if (!all) return;
    const auto list = analysisEngines(b.settings);
    std::optional<std::size_t> index;
    for (std::size_t i = 0; i < list.size(); ++i)
        if (list[i].engine == all->engine) index = i;
    // Its engine gone, or the board moved on from its position: the table goes.
    if (!index || !(engineTarget(all->engine, shown) == all->position)) {
        all.reset();
        return;
    }
    if (!all->searching) return;
    const auto* a = sideAnalyser(*index);
    if (!a || a->state() == Analyser::State::Failed) {
        all.reset();
        return;
    }
    if (a->engine() == all->engine && a->position() == all->position && a->finished() &&
        a->limit().movetime_ms == all->movetime_ms && a->whole()) {
        all->lines = a->lines();
        // By their evaluation: an engine's ranks are its own, a shallow search leaves some out of order.
        std::stable_sort(all->lines.begin(), all->lines.end(), [](const AnalysisLine& x, const AnalysisLine& y) {
            return (x.score ? scoreCp(*x.score) : -100000) > (y.score ? scoreCp(*y.score) : -100000);
        });
        all->depths      = a->depthScores();
        all->seconds     = a->lines().empty() ? 0 : a->lines().front().time_ms / 1000.0;
        all->searching   = false;
        const auto board = positionBoard(all->position);
        const int best   = all->lines.empty() || !all->lines.front().score ? 0 : scoreCp(*all->lines.front().score);
        for (const auto& l : all->lines)
            all->does.push_back(moveDoes(board, l, l.score ? std::max(0, best - scoreCp(*l.score)) : 0));
    }
}

void App::copyEngineLines(std::size_t index, bool english) {
    auto& b         = board_;
    const auto list = analysisEngines(b.settings);
    if (index >= list.size()) return;
    const auto& name  = list[index].engine;
    const auto target = engineTarget(name, analysisPosition(b.game, b.chess960, b.ply));
    const auto* a     = sideAnalyser(index);
    if (!a || a->engine() != name || !(a->position() == target) || a->lines().empty()) {
        boardToast(trf("{} has no lines here yet: Alt+A first", name));
        return;
    }
    const auto text = linesText(name, positionBoard(target), a->lines(), engineExcluded(name, target), english);
    ImGui::SetClipboardText(text.c_str());
    boardToast(english ? trf("{}'s lines copied, in English", name) : trf("{}'s lines copied", name));
}

void App::drawEngineHold(std::size_t index, const chess::Board& board, const AnalysisPosition& target) {
    auto& b          = board_;
    const auto list  = analysisEngines(b.settings);
    const auto& name = list[index].engine;
    const auto shown = analysisPosition(b.game, b.chess960, b.ply);
    const auto& h    = b.holds[name];
    const bool first = index == 0;
    const ImVec4 blue(0.18f, 0.44f, 0.87f, 1.0f);

    // Its three gestures.
    {
        const ui::TopicRegion topic(guide::topics::KeepNextEvery);
        const auto keep = h.kept
                              ? (first ? std::string(TR("Kept · Alt+P lets it go")) : std::string(TR("Kept · let go")))
                              : (first ? std::string(TR("Keep here · Alt+P")) : std::string(TR("Keep here")));
        if (ImGui::SmallButton((keep + "###keep").c_str())) keepEngine(index);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The engine stays on this position while you go through the game; its card "
                                       "says where it is, Go back brings the board there. The other engines follow "
                                       "the board."));
        const bool all_on = b.all_moves && b.all_moves->engine == name;
        const auto all    = all_on ? std::string(first ? TR("Close every move · Alt+E") : TR("Close every move"))
                                   : std::string(first ? TR("Every move · Alt+E") : TR("Every move"));
        ui::sameLineOrWrap(all.c_str());
        if (ImGui::SmallButton((all + "###all").c_str())) allMoves(index);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Every legal move searched at once, a little less deep than the analysis, "
                                       "with what each does; then the engine goes back to its lines."));
        const char* copy = TR("Copy the lines");
        ui::sameLineOrWrap(copy);
        if (ImGui::SmallButton(copy)) copyEngineLines(index, false);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Its lines as text, with the engine, the depth and the FEN, in the interface's "
                                       "piece letters; in English from its menu."));
    }

    // Where it is kept.
    if (h.kept) {
        ImGui::PushStyleColor(ImGuiCol_Text, blue);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(trf("Kept on {}", keptSaid(*h.kept)).c_str());
        ImGui::PopStyleColor();
        if (!(*h.kept == shown)) {
            const char* tail = list.size() > 1 ? TR("· the board is elsewhere; the other engines follow it")
                                               : TR("· the board is elsewhere");
            ui::sameLineOrWrap(tail);
            ImGui::TextDisabled("%s", tail);
            const char* back = TR("Go back");
            ui::sameLineOrWrap(back);
            if (ImGui::SmallButton(back)) backToKept(index);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("The board back on the position it is kept on; there it follows the board "
                                           "again."));
        }
    }

    // The moves left out, each given back by a click.
    if (const auto out = engineExcluded(name, target); !out.empty()) {
        for (const auto& u : out) {
            const auto m = chess::uci::uciToMove(board, u);
            if (m == chess::Move::NO_MOVE) continue;
            const auto chip = trf("without {} ×", ui::numbered(board, m));
            ImGui::PushID(u.c_str());
            ui::sameLineOrWrap(chip.c_str());
            if (ImGui::SmallButton(chip.c_str())) putBackMove(index, u);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("A click puts it back in the search."));
            ImGui::PopID();
        }
        const auto* a = sideAnalyser(index);
        if (a && a->engine() == name && a->position() == target && !a->lines().empty() &&
            !a->lines().front().pv.empty()) {
            const auto& next = a->lines().front();
            const auto m     = chess::uci::uciToMove(board, next.pv.front());
            if (m != chess::Move::NO_MOVE) {
                std::string said = trf("The next move: {}", ui::numbered(board, m));
                if (h.best_score && next.score && h.best_score->type == fastchess::ScoreType::CP &&
                    next.score->type == fastchess::ScoreType::CP)
                    said +=
                        " " + trf("({} behind the best)",
                                  fmt::format("{:.2f}",
                                              std::max<int64_t>(0, h.best_score->value - next.score->value) / 100.0));
                ImGui::TextDisabled("%s", said.c_str());
            }
        }
    }

    // How hard the position is, for the side to move (#202): by every move once they are weighed, else the lines.
    const auto* a = sideAnalyser(index);
    std::optional<commentary::Difficulty> d;
    bool every                             = false;
    const std::vector<AnalysisLine>* lines = nullptr;
    if (b.all_moves && !b.all_moves->searching && b.all_moves->engine == name && b.all_moves->position == target) {
        lines = &b.all_moves->lines;
        d     = linesDifficulty(board, b.all_moves->lines, b.all_moves->depths, true);
        every = true;
    } else if (a && a->engine() == name && a->position() == target && a->whole() && !a->lines().empty() &&
               a->lines().front().depth >= 8) {
        lines = &a->lines();
        d     = linesDifficulty(board, a->lines(), a->depthScores(), false);
        every = static_cast<int>(a->lines().size()) >= legalCount(board);
    }
    if (d && lines) {
        const ui::TopicRegion topic(guide::topics::Sharpness);
        const bool sharp = d->level == commentary::Sharpness::Sharp || d->level == commentary::Sharpness::VerySharp;
        const std::string label = sharpnessLabel(d->level);
        ImGui::PushStyleColor(ImGuiCol_Text,
                              sharp ? ImVec4(0.6f, 0.29f, 0.02f, 1.0f) : ImGui::GetStyleColorVec4(ImGuiCol_Text));
        ImGui::TextUnformatted(label.c_str());
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Calm: four moves or more hold, the evaluation still. Technical: two or three "
                                       "hold. Sharp: one only, or the evaluation moves 0.75 or more from one depth to "
                                       "the next. Very sharp: both. A move holds within 0.50 of the best, or keeping "
                                       "a win or the tables' verdict."));
        ImGui::SameLine(0, px(8));
        ImGui::PushTextWrapPos(0);
        ImGui::TextDisabled("%s", difficultySaid(board, *lines, *d, every).c_str());
        ImGui::PopTextWrapPos();
    }
}

void App::drawAllMoves(const AnalysisPosition& shown) {
    auto& b = board_;
    if (!b.all_moves) return;
    auto& all        = *b.all_moves;
    const auto board = positionBoard(all.position);
    const int n      = legalCount(board);
    ImGui::Spacing();
    ImGui::PushID("all_moves");
    if (all.searching) {
        const auto* a = [&]() -> const Analyser* {
            const auto list = analysisEngines(b.settings);
            for (std::size_t i = 0; i < list.size(); ++i)
                if (list[i].engine == all.engine) return sideAnalyser(i);
            return nullptr;
        }();
        const double done = a && a->position() == all.position ? a->searchSeconds() * 1000.0 / all.movetime_ms : 0.0;
        ImGui::TextUnformatted(
            trn("{} weighs the {} legal move…", "{} weighs the {} legal moves…", n, all.engine, n).c_str());
        ImGui::SameLine();
        ImGui::ProgressBar(static_cast<float>(std::clamp(done, 0.0, 1.0)), ImVec2(px(160), 0));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel"))) b.all_moves.reset();
        ImGui::PopID();
        return;
    }
    {
        const auto title = trn("The {} legal move", "The {} legal moves", n, n);
        ImGui::TextUnformatted(title.c_str());
        const int depth  = all.lines.empty() ? 0 : static_cast<int>(all.lines.front().depth);
        const auto about = trf("· {}, depth {} · {} s · then back to its lines", all.engine, depth,
                               fmt::format("{:.0f}", all.seconds));
        ui::sameLineOrWrap(about.c_str());
        ImGui::TextDisabled("%s", about.c_str());
        const char* close = TR("Close");
        ui::sameLineOrWrap(close);
        if (ImGui::SmallButton(close)) {
            b.all_moves.reset();
            ImGui::PopID();
            return;
        }
    }
    const bool here  = all.position == shown;
    const float rows = static_cast<float>(std::min<std::size_t>(all.lines.size(), 14) + 1);
    if (ImGui::BeginTable("##all_moves_table", 3,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp,
                          ImVec2(0, rows * ImGui::GetTextLineHeightWithSpacing() + px(6)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn(TR("Move"), ImGuiTableColumnFlags_WidthFixed, px(90));
        ImGui::TableSetupColumn(TR("Eval."), ImGuiTableColumnFlags_WidthFixed, px(64));
        ImGui::TableSetupColumn(TR("What it does"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        std::optional<std::string> play;
        for (std::size_t i = 0; i < all.lines.size(); ++i) {
            const auto& l = all.lines[i];
            if (!l.score || l.pv.empty()) continue;
            const auto m = chess::uci::uciToMove(board, l.pv.front());
            if (m == chess::Move::NO_MOVE) continue;
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(ui::numbered(board, m).c_str(), false, ImGuiSelectableFlags_SpanAllColumns))
                play = l.pv.front();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", here ? TR("A click plays it. Scores are White's.")
                                             : TR("A click goes back to the position kept and plays it. Scores are "
                                                  "White's."));
            ImGui::PopID();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(ui::formatScore(whiteScore(*l.score, board.sideToMove())).c_str());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", i < all.does.size() ? all.does[i].c_str() : "");
        }
        ImGui::EndTable();
        if (play) {
            const auto engine = all.engine;
            if (!here) {
                const auto list = analysisEngines(b.settings);
                for (std::size_t i = 0; i < list.size(); ++i)
                    if (list[i].engine == engine) backToKept(i);
            }
            const auto now = boardAt(b.game, b.chess960, b.ply);
            for (const auto& m : legalPrefix(now, {*play}, 1)) boardPlay(m);
        }
    }
    ImGui::PopID();
}

}  // namespace fcg
