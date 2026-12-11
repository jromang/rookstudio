// The Openings page of the Chess space (mockup M3, board 2): the repertoires, the active one's coverage of the
// databases' games and its gaps, the most often met first. Its Theory part is view_theory.cpp's (#77).

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "app.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "repairs.hpp"
#include "repertoire_training_page.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

}  // namespace

RepertoireShelf& App::repertoires() {
    if (!repertoires_) repertoires_ = std::make_unique<RepertoireShelf>(storage_.root());
    return *repertoires_;
}

std::optional<std::vector<chess::Move>> App::boardPath() const {
    const auto& b = board_;
    if (!b.game.start_fen.empty() && b.game.start_fen != chess::constants::STARTPOS) return std::nullopt;
    if (b.chess960 || b.variantGame()) return std::nullopt;  // a variant's game is no chess opening (#215)
    std::vector<chess::Move> path;
    for (int i = 0; i < b.ply && i < static_cast<int>(b.game.moves.size()); ++i)
        path.push_back(b.game.moves[static_cast<std::size_t>(i)].move);
    return path;
}

void App::showLineOnBoard(const std::vector<std::string>& line, const std::string& title) {
    readOnBoard(linePgn(line, title), title);
    board_.ply      = static_cast<int>(board_.game.moves.size());
    board_side_tab_ = 2;  // the tree beside it, its replies there
    page_           = Page::Board;
}

void App::drawOpeningsPage() {
    auto& r = repertoires();
    // The `?` opens the part's section; F1 the sheet's or the tab's (guideSection()).
    ui::pageTitle(TR("Openings"), openings_part_ == OpeningsPart::Theory      ? guide::topics::TheoryStudies
                                  : openings_part_ == OpeningsPart::Catalogue ? guide::topics::OpeningsCatalogue
                                                                              : guide::topics::OpeningsPage);
    // Its parts (M11, board 2; M23, board 1): the repertoires, the theory (view_theory.cpp), the catalogue of the named
    // openings (view_catalogue.cpp).
    drawOpeningsParts();
    if (openings_part_ == OpeningsPart::Theory) {
        drawTheoryPart();
        return;
    }
    if (openings_part_ == OpeningsPart::Catalogue) {
        drawCataloguePart();  // the named openings (#176)
        return;
    }
    // A new repertoire (#177): a sheet in the page's place, Escape back.
    if (new_rep_.open) {
        drawNewRepertoire();
        return;
    }
    // At the right, as wide as its label in the language of the interface.
    const char* new_label = TR("New repertoire…");
    const auto& style     = ImGui::GetStyle();
    const float new_w     = style.FramePadding.x * 2 + ImGui::GetFrameHeight() * 0.42f + style.ItemInnerSpacing.x +
                            ImGui::CalcTextSize(new_label).x;
    ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(20), ImGui::GetContentRegionMax().x - new_w));
    if (ui::iconButton("rep_new", ui::Icon::Plus, new_label)) openNewRepertoire();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("Proposed from your databases, read from your games, a starter one or empty "
                                   "(Ctrl+K: New repertoire…)"));
    ui::topic(guide::topics::NewRepertoire);
    ImGui::TextDisabled("%s", TR("Your lines, each repertoire a PGN the Board page edits like a game. The star of the "
                                 "Board page's Tree tab adds a move to the active one."));
    // Ctrl+Z: the last mark of an important move taken back (#180), else the repertoire just made taken away (#177).
    if (keyboard::shortcut(ImGuiMod_Ctrl | ImGuiKey_Z)) {
        if (rep_tree_.undo)
            undoRepertoireMark();
        else if (!new_rep_.made.empty())
            undoNewRepertoire();
    }
    if (!new_rep_.made.empty()) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", new_rep_.said.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Undo"))) undoNewRepertoire();
    } else if (!new_rep_.said.empty() && ImGui::GetTime() - new_rep_.said_at < 6) {
        ImGui::TextDisabled("%s", new_rep_.said.c_str());
    }
    ImGui::Dummy(ImVec2(0, px(6)));
    if (r.entries().empty()) {
        ui::beginCard("rep_empty");
        ImGui::TextUnformatted(TR("No repertoire yet."));
        ImGui::TextDisabled("%s", TR("A star in the Board page's Tree tab starts one; or make one here: proposed from "
                                     "your databases, read from your games, or a starter one."));
        ui::endCard();
        return;
    }

    // The repertoires, the active one chosen.
    const float list_w = std::min(px(300), ImGui::GetContentRegionAvail().x * 0.35f);
    ImGui::BeginChild("##rep_list", ImVec2(list_w, 0), ImGuiChildFlags_Borders);
    for (std::size_t i = 0; i < r.entries().size(); ++i) {
        const auto& e = r.entries()[i];
        ImGui::PushID(static_cast<int>(i));
        const auto start = ImGui::GetCursorPos();
        if (ImGui::Selectable("##rep", r.active() == static_cast<int>(i), 0,
                              ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 2.2f))) {
            r.setActive(static_cast<int>(i));
            coverage_of_.clear();
        }
        ImGui::SetCursorPos(ImVec2(start.x + px(6), start.y + px(3)));
        ImGui::TextUnformatted(e.name.c_str());
        // Its side at the right; under it, what its training has for today (#76) and its size.
        const char* side_name = e.side == chess::Color::WHITE ? TR("White") : TR("Black");
        ImGui::SameLine(std::max(ImGui::GetCursorPosX(),
                                 ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(side_name).x - px(6)));
        ImGui::TextDisabled("%s", side_name);
        ImGui::SetCursorPosX(start.x + px(6));
        ImGui::TextDisabled("%s", trf("{} · {}", rep_training_->listLine(i),
                                      trn("{} position", "{} positions", static_cast<int>(r.map(i).size()),
                                          ui::exactCount(r.map(i).size())))
                                      .c_str());
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::SameLine(0, px(14));

    ImGui::BeginChild("##rep_chosen", ImVec2(0, 0));
    const auto index = static_cast<std::size_t>(std::max(0, r.active()));
    const auto& e    = r.entries()[index];
    ui::pageTitle(e.name.c_str());
    if (ui::iconButton("rep_open", ui::Icon::Board, TR("Open its file on the board"))) openBoardPgn(e.file);
    ImGui::SameLine();
    // Printed (#93): each line under the one it leaves, a diagram at each branching, its coverage as an annex.
    if (ui::iconButton("rep_print", ui::Icon::Printer, TR("Print…"))) openRepertoirePrint(index);
    ImGui::SameLine(0, px(12));
    const auto cards = rep_training_->cardCount(index);
    ImGui::TextDisabled("%s", trf("{} · active · {}", e.side == chess::Color::WHITE ? TR("White") : TR("Black"),
                                  trn("{} position where it is your move", "{} positions where it is your move", cards,
                                      ui::exactCount(cards)))
                                  .c_str());

    // Its tabs (#180, M23, board 4): its tree, its coverage, its training (Ctrl+Page Down, Ctrl+Page Up); the new
    // games through its lines (#178, board 5), how many said in its label.
    std::string lines_tab = TR("In your lines");
    if (lines_ && lines_->repertoire == e.file && !lines_->measure.cancelled) {
        uint64_t games = 0;
        for (const auto& g : lines_->measure.all) games += g.games;
        for (const auto& g : lines_live_groups_) games += g.games;
        if (games > 0) lines_tab += " · " + ui::exactCount(games);
    }
    lines_tab += "###rep_lines";
    const char* tabs[]  = {TR("Tree"), TR("Coverage"), TR("Training"), lines_tab.c_str()};
    const char* tips[]  = {TR("Its lines as a tree: each row a branch, your move last; ★ an important move"),
                           TR("What it answers of your databases' games, and its gaps"),
                           TR("Spaced repetition (SRS): the positions due, the new ones, and Train from here"),
                           TR("The games arrived since your last visit that passed through your lines, by line, and "
                              "where they leave them; the live games of the rounds you follow")};
    constexpr int count = 4;
    auto tab            = static_cast<int>(rep_tab_);
    if (keyboard::shortcut(ImGuiMod_Ctrl | ImGuiKey_PageDown)) tab = (tab + 1) % count;
    if (keyboard::shortcut(ImGuiMod_Ctrl | ImGuiKey_PageUp)) tab = (tab + count - 1) % count;
    rep_tab_ = static_cast<RepertoireTab>(std::clamp(tab, 0, count - 1));
    if (ImGui::BeginTabBar("##rep_tabs")) {
        const int asked = rep_tab_shown_ != static_cast<int>(rep_tab_) ? static_cast<int>(rep_tab_) : -1;
        for (int i = 0; i < count; ++i) {
            const bool open = ImGui::BeginTabItem(tabs[i], nullptr, asked == i ? ImGuiTabItemFlags_SetSelected : 0);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tips[i]);
            if (open) {
                if (asked < 0) rep_tab_ = static_cast<RepertoireTab>(i);
                ImGui::EndTabItem();
            }
        }
        rep_tab_shown_ = static_cast<int>(rep_tab_);
        ImGui::EndTabBar();
    }
    switch (rep_tab_) {
        case RepertoireTab::Tree:
            drawRepertoireTree(index, true);
            break;
        case RepertoireTab::Coverage:
            drawRepertoireCoverage(index);
            break;
        case RepertoireTab::Training:
            drawRepertoireTraining(index);
            break;
        case RepertoireTab::Lines:
            drawYourLines(index);
            break;
    }
    ImGui::EndChild();
}

void App::drawRepertoireCoverage(std::size_t index) {
    auto& r       = repertoires();
    const auto& e = r.entries()[index];
    ImGui::BeginChild("##rep_coverage", ImVec2(0, 0));
    // Its coverage of the databases' games, measured in the background.
    auto& shelf_ = shelf();
    // Measured on (M3, board 2): the databases whose tree is built, each a chip that leaves it out or takes it back.
    std::vector<study::TreeBase> bases;
    std::vector<std::size_t> measured;  // their databases, by the shelf's index
    std::vector<std::pair<std::string, std::filesystem::path>> chips;
    for (std::size_t i = 0; i < shelf_.entries().size(); ++i) {
        if (shelf_.entries()[i].source) continue;
        if (const auto source = shelf_.treeSource(i); source && source->tree) {
            chips.push_back({source->name, shelf_.entries()[i].folder});
            if (!coverage_left_.count(shelf_.entries()[i].folder)) {
                bases.push_back({source->snapshot, source->tree});
                measured.push_back(i);
            }
        }
    }
    if (chips.empty()) {
        ImGui::TextDisabled("%s", TR("Its coverage is measured on the databases whose opening tree is built: import "
                                     "games on the Databases page."));
        ImGui::EndChild();
        return;
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("Measured on"));
    for (const auto& [name, folder] : chips) {
        ImGui::SameLine();
        const bool on = !coverage_left_.count(folder);
        if (on) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
        }
        if (ImGui::SmallButton(fmt::format("{}##cover_{}", name, folder.string()).c_str())) {
            if (on)
                coverage_left_.insert(folder);
            else
                coverage_left_.erase(folder);
        }
        if (on) ImGui::PopStyleColor(2);
    }
    if (bases.empty()) {
        ImGui::TextDisabled("%s", TR("No database chosen: a click on one measures the coverage on it."));
        ImGui::EndChild();
        return;
    }
    const char* depths[] = {TR("End of my lines"), TR("Move 10"), TR("Move 15")};
    for (int i = 0; i < 3; ++i) {
        if (i > 0) ImGui::SameLine();
        if (ImGui::RadioButton(depths[i], coverage_depth_ == i)) coverage_depth_ = i;
    }
    std::string of = fmt::format("{}|{}|{}", e.file.string(), coverage_depth_, r.map(index).size());
    for (const auto& base : bases) of += fmt::format("|{}", base.snapshot->generation());
    for (const auto& chip : chips) of += coverage_left_.count(chip.second) ? "-" : "+";  // which ones, not how many
    if (of != coverage_of_ && (!coverage_job_ || coverage_job_->of != of)) {
        CoverageJob job;
        job.of        = of;
        job.databases = measured;
        study::CoverageOptions options;
        options.until_ply = coverage_depth_ == 1 ? 20 : coverage_depth_ == 2 ? 30 : 0;
        job.done          = std::async(std::launch::async, [map = r.map(index), bases, options, reading = job.reading] {
            return study::coverage(map, study::treeMoves(bases, reading.get()), options);
        });
        coverage_job_     = std::move(job);
    }
    if (coverage_job_ && isReady(coverage_job_->done)) {
        coverage_error_    = {};
        coverage_database_ = -1;
        try {
            coverage_ = coverage_job_->done.get();
        } catch (const std::exception& e) {
            // A database's tree that cannot be read: not measured, why on its line, naming the database whose tree it
            // is, with its check (#149), and in the log; measured again once the repertoire or the databases change.
            coverage_.reset();
            auto failed        = coverageFailure(shelf_, coverage_job_->databases, *coverage_job_->reading, e);
            coverage_error_    = std::move(failed.error);
            coverage_database_ = failed.database;
        }
        coverage_of_ = coverage_job_->of;
        coverage_job_.reset();
    }
    if (!coverage_ || coverage_of_ != of) {
        if (coverage_of_ == of && !coverage_error_.empty()) {
            // A damaged tree with the check of its database (#149).
            const auto& entries = shelf_.entries();
            const bool one      = coverage_database_ >= 0 && coverage_database_ < static_cast<int>(entries.size());
            ImGui::PushTextWrapPos();
            drawRepairNotice(storeNotice(coverage_error_, one ? coverage_database_ : -1,
                                         one ? entries[static_cast<std::size_t>(coverage_database_)].folder
                                             : std::filesystem::path()),
                             "coverage_error");
            ImGui::PopTextWrapPos();
        } else {
            ImGui::TextDisabled("%s", TR("Measuring…"));
        }
        ImGui::EndChild();
        return;
    }
    const auto& c = *coverage_;
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 2.2f);
    ImGui::Text("%d %%", static_cast<int>(std::lround(100 * c.covered)));
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("of the games along the repertoire find an answer to the end of its lines"));
    ImGui::ProgressBar(static_cast<float>(c.covered), ImVec2(px(320), px(8)), "");
    ImGui::TextDisabled(
        "%s", trf("{} · {} in the databases · {}",
                  trn("{} position", "{} positions", static_cast<int>(c.positions), ui::exactCount(c.positions)),
                  ui::exactCount(c.known), trn("{} gap", "{} gaps", static_cast<int>(c.gaps.size()), c.gaps.size()))
                  .c_str());
    ImGui::Separator();
    ImGui::TextUnformatted(TR("Gaps, the most often met first"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("a click shows the position, the tree beside it"));
    for (std::size_t i = 0; i < c.gaps.size(); ++i) {
        const auto& g = c.gaps[i];
        ImGui::PushID(static_cast<int>(i));
        const auto missing = g.move.empty() ? std::string(TR("no move of yours here")) : "→ " + g.move;
        const auto label   = fmt::format("{:5.1f} %   {} {}", 100 * g.reach, lineMovetext(g.line), missing);
        if (ImGui::Selectable(label.c_str())) showLineOnBoard(g.line, e.name);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s",
                              trf("{} · the right button: its opening report",
                                  trn("{} game", "{} games", static_cast<int>(std::min<uint64_t>(g.games, 1000000000)),
                                      ui::exactCount(g.games)))
                                  .c_str());
        // The opening report of the line's position (#91), in place of the page, Esc going back to the position.
        if (ImGui::BeginPopupContextItem("##gap_menu")) {
            if (ImGui::MenuItem(TR("Show it on the board"))) showLineOnBoard(g.line, e.name);
            if (ImGui::MenuItem(TR("Opening report"))) {
                showLineOnBoard(g.line, e.name);
                openOpeningReport(Page::Board);
            }
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }
    if (c.gaps.empty()) ImGui::TextDisabled("%s", TR("None: every move played often enough has its answer."));
    ImGui::EndChild();
}

}  // namespace fcg
