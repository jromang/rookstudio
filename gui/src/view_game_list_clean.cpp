// Games of a database cleaned in one gesture (#184, mockup M19, board 2): a sheet in the list's place, the chosen
// games, the filter's or the whole database's; what they hold counted in the background, the parts ticked (those of
// the Board's last cleaning) taken out in the background, Ctrl+Z undoing it.

#include <algorithm>
#include <numeric>
#include <string>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/background.hpp>
#include <study/game_clean.hpp>
#include <study/imported_game.hpp>
#include <study/pgn_reader.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "clean_labels.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// What a database's game holds: from its text when it kept one, else its clock times and evaluations. Its long
// variations as cut after `plies` (#183).
void countGame(const study::ImportedGame& g, CleanCount& c, int plies) {
    if (g.annotated && !g.text.empty()) {
        const auto read = study::readPgnGame(study::importedPgn(g), true);  // a variant's by its rules (#215)
        if (!read.tree) return;
        const auto one = cleanCount(*read.tree, CleanScope{-1, -1, plies});
        for (std::size_t p = 0; p < CLEAN_PARTS; ++p) c.of[p] += one.of[p];
        c.variation_moves += one.variation_moves;
        c.cut_moves += one.cut_moves;
        return;
    }
    c.of[static_cast<std::size_t>(CleanPart::Clocks)] +=
        static_cast<int>(std::count_if(g.clocks.begin(), g.clocks.end(), [](int32_t t) { return t >= 0; }));
    c.of[static_cast<std::size_t>(CleanPart::Evals)] += static_cast<int>(
        std::count_if(g.evals.begin(), g.evals.end(), [](int16_t e) { return e != study::ImportedGame::NO_EVAL; }));
}

}  // namespace

void App::openCleanSheet(std::size_t index, std::vector<study::GameId> chosen) {
    auto& s = shelf();
    if (index >= s.entries().size() || s.entries()[index].source) return;
    CleanSheet sheet;
    sheet.folder = s.entries()[index].folder;
    sheet.chosen = std::move(chosen);
    if (db_view_) sheet.filter = db_view_->ids;
    sheet.scope = sheet.chosen.empty() ? 1 : 0;
    db_clean_   = std::move(sheet);
    db_earlier_.reset();  // one sheet in the list's place
    db_clean_count_.reset();
    loadBoardSettings();
}

bool App::drawCleanSheet(std::size_t index) {
    if (!db_clean_) return false;
    auto& s = shelf();
    if (db_clean_->folder != s.entries()[index].folder) return false;
    auto& c       = *db_clean_;
    const auto db = s.open(index);
    if (!db) {
        db_clean_.reset();
        return false;
    }
    const auto snap = db->snapshot();

    ImGui::TextUnformatted(TR("Clean games"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("nothing changes before Clean · Escape goes back"));
    // The scope.
    const auto choice = [&](int value, const std::string& label, bool enabled) {
        ImGui::BeginDisabled(!enabled);
        if (ImGui::RadioButton(label.c_str(), c.scope == value)) c.scope = value;
        ImGui::EndDisabled();
        ImGui::SameLine();
    };
    choice(0, trn("The {} chosen", "The {} chosen", c.chosen.size(), ui::exactCount(c.chosen.size())),
           !c.chosen.empty());
    choice(1, trf("The filter · {}", ui::exactCount(c.filter.size())), !c.filter.empty());
    choice(2, trf("The whole database · {}", ui::exactCount(snap->games() - snap->deletedCount())), true);
    ImGui::NewLine();
    // The games of the scope, as chosen this frame.
    std::vector<study::GameId> all;
    if (c.scope == 2) {
        all.reserve(snap->games());
        for (study::GameId id = 0; id < snap->games(); ++id)
            if (!snap->deleted(id)) all.push_back(id);
    }
    const auto& ids = c.scope == 0 ? c.chosen : c.scope == 1 ? c.filter : all;

    // What they hold, counted in the background; again when the length of the cut changes (#183).
    loadBoardSettings();
    auto& plies = board_.settings.clean_plies;
    plies       = std::clamp(plies, CUT_PLIES_MIN, CUT_PLIES_MAX);
    if (c.counted_scope != c.scope || c.counted_plies != plies) {
        c.counted_scope = c.scope;
        c.counted_plies = plies;
        db_clean_count_.reset();
        db_clean_job_.start([snap, list = ids, plies](TaskState<CleanCountState>& job) {
            study::enterBackground();
            CleanCount count;
            job.total = list.size();
            for (const auto id : list) {
                if (job.cancel) break;
                countGame(snap->game(id), count, plies);
                job.done.fetch_add(1);
            }
            return count;
        });
    }
    if (db_clean_job_.ready()) db_clean_count_ = db_clean_job_.take();
    auto& parts = board_.settings.clean_parts;
    if (ImGui::BeginTable("##clean_db_parts", 2, ImGuiTableFlags_SizingStretchSame)) {
        for (std::size_t p = 0; p < CLEAN_PARTS; ++p) {
            const auto part = static_cast<CleanPart>(p);
            if (part == CleanPart::LongVariations) continue;  // a line of its own, under the others
            ImGui::TableNextColumn();
            bool on = (parts & cleanBit(part)) != 0;
            if (ImGui::Checkbox(fmt::format("{}##clean_db{}", cleanPartLabel(part), p).c_str(), &on)) {
                parts = on ? parts | cleanBit(part) : parts & ~cleanBit(part);
                saveBoardSettings();
            }
            if (db_clean_count_) {
                ImGui::SameLine();
                ImGui::TextDisabled("%s", ui::exactCount(static_cast<uint64_t>((*db_clean_count_)[part])).c_str());
            }
        }
        ImGui::EndTable();
    }
    if (drawCleanCut(parts, plies, db_clean_count_ ? &*db_clean_count_ : nullptr, {}, "##clean_db_cut"))
        saveBoardSettings();
    std::string going;
    if (!db_clean_count_) {
        const auto& job  = db_clean_job_.state();
        const auto total = std::max<uint64_t>(job.total.load(), 1);
        ImGui::ProgressBar(
            static_cast<float>(job.done.load()) / static_cast<float>(total), ImVec2(px(320), 0),
            trf("{} of {} games read", ui::exactCount(job.done.load()), ui::exactCount(job.total.load())).c_str());
    } else {
        going = cleanSummary(*db_clean_count_, parts);
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(going.empty() ? TR("Nothing ticked here: nothing goes.")
                                             : trf("Going: {}", going).c_str());
        ImGui::PopTextWrapPos();
    }
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s",
                        TR("In the background, with its progress and Cancel; Ctrl+Z undoes it in one gesture. Over "
                           "1,000 games, a version of the database is kept before."));
    ImGui::PopTextWrapPos();
    ImGui::BeginDisabled(going.empty() || !db_edit_job_.idle());
    const auto label = trn("Clean the {} game", "Clean the {} games", ids.size(), ui::exactCount(ids.size()));
    const bool go    = ImGui::Button(label.c_str()) || (!going.empty() && db_edit_job_.idle() &&
                                                        !ImGui::GetIO().WantTextInput && keyboard::enterPressed());
    ImGui::EndDisabled();
    ImGui::SameLine();
    const bool back = ImGui::Button(fmt::format("{} · {}", TR("Cancel"), TR("Esc")).c_str()) ||
                      (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape));
    if (go) {
        const unsigned taken = parts;
        const int cut        = plies;
        startListEdit(
            index, ids,
            [taken, cut](study::GameId, study::ImportedGame& g) {
                if (!g.annotated || g.text.empty()) {
                    // No text kept: only its clock times and evaluations may go.
                    bool changed = false;
                    if ((taken & cleanBit(CleanPart::Clocks)) && !g.clocks.empty()) {
                        g.clocks.clear();
                        changed = true;
                    }
                    if ((taken & cleanBit(CleanPart::Evals)) && !g.evals.empty()) {
                        g.evals.clear();
                        changed = true;
                    }
                    return changed;
                }
                bool any       = false;
                const auto pgn = cleanedPgn(study::importedPgn(g), taken, g.chess960, &any, cut);
                if (!any) return false;
                study::ImportedGame fresh;
                if (!study::readImportedGame(pgn, fresh)) return false;
                g = std::move(fresh);
                return true;
            },
            trn("{} game cleaned", "{} games cleaned", ids.size(), ui::exactCount(ids.size())));
        db_clean_job_.cancel();
        db_clean_.reset();
        return true;  // this frame's Enter was the sheet's: the list, drawn again next frame, does not open a game
    }
    if (back) {
        db_clean_job_.cancel();
        db_clean_.reset();
    }
    return true;
}

}  // namespace fcg
