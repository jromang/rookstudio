// The ECO codes and opening names filled in (#162, mockup M32, Main): Maintenance › What the games say, "Fill in the
// ECO and the opening…". The games without them counted and named by their positions in the background (Lichess's table
// of openings, CC0), a preview of what is found and what is left aside, then written into their headers in the
// background by startListEdit (a version of the database kept before, Ctrl+Z undoing it all).

#include <map>
#include <memory>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/background.hpp>
#include <study/imported_game.hpp>
#include <study/themes.hpp>

#include "app.hpp"
#include "dossier.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

}  // namespace

void App::drawCareEco(std::size_t index) {
    auto& s = shelf();
    if (index >= s.entries().size() || s.entries()[index].source) return;
    const auto db = s.open(index);
    if (!db) return;
    const auto snapshot = db->snapshot();
    const auto folder   = s.entries()[index].folder;
    const ui::TopicRegion topic(guide::topics::EcoFill);
    ui::beginCard("care_eco");
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize());
    ImGui::TextUnformatted(TR("The ECO and the opening name filled in"));
    ImGui::PopFont();
    ImGui::SameLine();
    ui::guideLink("care_eco_help", guide::topics::EcoFill);
    if (!care_eco_open_) {
        ImGui::TextDisabled("%s", TR("The games without an ECO code or an opening name, named by their positions with "
                                     "Lichess's table of openings: a preview first, nothing written before."));
        if (ImGui::Button(TR("Fill in the ECO and the opening…"))) care_eco_open_ = true;
        ImGui::PopTextWrapPos();
        ui::endCard();
        return;
    }
    // Written: its progress, and Cancel.
    if (!db_edit_job_.idle()) {
        const auto& job = db_edit_job_.state();
        const auto done = job.done.load(), total = std::max<uint64_t>(job.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(done) / static_cast<float>(total), ImVec2(px(260), 0),
                           fmt::format("{} / {}", ui::exactCount(done), ui::exactCount(total)).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel##eco_edit"))) db_edit_job_.cancel();
        ImGui::PopTextWrapPos();
        ui::endCard();
        return;
    }
    // The preview, made again in the background once the database changed.
    if (care_eco_job_.ready()) {
        const auto& st = care_eco_job_.state();
        EcoShown shown;
        shown.folder     = st.folder;
        shown.generation = st.generation;
        try {
            shown.plan = care_eco_job_.take();
            care_eco_  = std::move(shown);
        } catch (const std::exception& e) {
            care_->said = trf("The games could not be read: {}.", storeErrorText(e));
        }
    }
    const bool current = care_eco_ && care_eco_->folder == folder && care_eco_->generation == snapshot->generation();
    if (!current) {
        const bool running = !care_eco_job_.idle() && care_eco_job_.state().folder == folder &&
                             care_eco_job_.state().generation == snapshot->generation();
        if (!running) {
            auto& st      = care_eco_job_.start([snapshot](TaskState<EcoState>& job) {
                study::enterBackground();
                return study::planEco(*snapshot, dossierOpenings(), job, job.cancel);
            });
            st.folder     = folder;
            st.generation = snapshot->generation();
        }
        const auto& st   = care_eco_job_.state();
        const auto total = std::max<uint64_t>(st.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(st.done.load()) / static_cast<float>(total), ImVec2(px(260), 0),
                           TR("Reading the games…"));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel##eco_plan"))) {
            care_eco_job_.cancel();
            care_eco_open_ = false;
        }
        ImGui::PopTextWrapPos();
        ui::endCard();
        return;
    }
    const auto& plan = care_eco_->plan;
    const auto found = plan.found.size();
    const auto left  = plan.short_games + plan.set_up + plan.unnamed;
    ImGui::TextUnformatted(trn("{} game without an ECO code or an opening name",
                               "{} games without an ECO code or an opening name", plan.missing,
                               ui::exactCount(plan.missing))
                               .c_str());
    ImGui::TextColored(
        ImGui::ColorConvertU32ToFloat4(ui::GOOD), "%s",
        trf("{} found by their positions (Lichess's table of openings, CC0)", ui::exactCount(found)).c_str());
    if (left > 0)
        ImGui::TextDisabled(
            "%s", trf("{} left aside: fewer than four moves ({}), a set-up position ({}), no named position ({})",
                      ui::exactCount(left), ui::exactCount(plan.short_games), ui::exactCount(plan.set_up),
                      ui::exactCount(plan.unnamed))
                      .c_str());
    // A few of them, as they will read.
    const auto& names = dossierOpenings();
    for (std::size_t i = 0; i < found && i < 4; ++i) {
        const auto& f = plan.found[i];
        const auto& o = names[f.opening];
        ImGui::TextDisabled("%s", trf("Game {}: {}{}", ui::exactCount(f.id + 1), f.eco ? o.eco + " · " : std::string(),
                                      f.name ? o.name : std::string())
                                      .c_str());
    }
    const bool typing = ImGui::GetIO().WantTextInput;
    ImGui::BeginDisabled(found == 0 || db->readOnly());
    const bool write = ui::primaryButton(TR("Write into the headers · Enter")) ||
                       (found > 0 && !typing && !db->readOnly() && keyboard::enterPressed());
    ImGui::EndDisabled();
    ImGui::SameLine();
    const bool back = ImGui::Button(TR("Cancel · Escape"));
    ImGui::TextDisabled("%s", TR("Written in the background; a version of the database is kept before, and Ctrl+Z "
                                 "undoes it all at once."));
    if (write) {
        // What each game gets, read by the edit on its thread.
        auto fills = std::make_shared<std::map<study::GameId, std::pair<std::string, std::string>>>();
        std::vector<study::GameId> ids;
        for (const auto& f : plan.found) {
            const auto& o  = names[f.opening];
            (*fills)[f.id] = {f.eco ? o.eco : std::string(), f.name ? o.name : std::string()};
            ids.push_back(f.id);
        }
        const auto what = trn("ECO and opening of {} game filled in", "ECO and opening of {} games filled in", found,
                              ui::exactCount(found));
        // A version kept before (#157); startListEdit keeps one itself over 1,000 games.
        if (ids.size() <= 1000) (void)s.makeVersion(index, "headers", what);
        startListEdit(
            index, std::move(ids),
            [fills](study::GameId id, study::ImportedGame& g) {
                const auto it = fills->find(id);
                if (it == fills->end()) return false;
                bool changed = false;
                if (!it->second.first.empty()) changed |= study::setGameTag(g, "ECO", it->second.first);
                if (!it->second.second.empty()) changed |= study::setGameTag(g, "Opening", it->second.second);
                return changed;
            },
            what);
        care_eco_open_ = false;
        care_eco_.reset();
    } else if (back) {
        care_eco_job_.cancel();
        care_eco_open_ = false;
    }
    ImGui::PopTextWrapPos();
    ui::endCard();
}

}  // namespace fcg
