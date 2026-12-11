// Striking games (#170, mockup M21, board 4): the sacrifices and combinations of a database's list (its chosen games,
// else its filter), confirmed by the analysis's engine in the background and ranked by how striking they are, in a
// panel over the list; what was found kept in the profile (striking/, a file per database) for the list's Striking
// column. And on the Board, the game's own sacrifices marked: a pill in front of each move and its symbol.

#include <algorithm>
#include <fstream>

#include <imgui.h>

#include <fmt/include/fmt/format.h>
#include <study/game_marks.hpp>
#include <study/nags.hpp>

#include "app.hpp"
#include "i18n.hpp"
#include "storage.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

std::filesystem::path strikingFile(const std::filesystem::path& root, const std::string& folder) {
    return root / "striking" / fmt::format("{:016x}.json", std::hash<std::string>{}(folder));
}

}  // namespace

const std::map<study::GameId, StrikingHunt::Found>& App::strikingOf(const std::string& folder) {
    auto [it, fresh] = striking_kept_.try_emplace(folder);
    if (fresh) {
        if (const auto j = readJson<nlohmann::json>(strikingFile(storage_.root(), folder)); j && j->is_object()) {
            for (const auto& [key, v] : j->items()) {
                if (!v.is_object()) continue;
                StrikingHunt::Found f;
                f.id                   = std::strtoull(key.c_str(), nullptr, 10);
                f.score                = v.value("score", 0);
                f.move                 = v.value("move", std::string());
                f.striking.ply         = v.value("ply", 0u);
                f.striking.combination = v.value("combination", false);
                f.striking.given       = v.value("given", 0);
                it->second[f.id]       = std::move(f);
            }
        }
    }
    return it->second;
}

void App::saveStriking(const std::string& folder) {
    nlohmann::json j = nlohmann::json::object();
    for (const auto& [id, f] : strikingOf(folder))
        j[std::to_string(id)] = {{"score", f.score},
                                 {"move", f.move},
                                 {"ply", f.striking.ply},
                                 {"combination", f.striking.combination},
                                 {"given", f.striking.given}};
    std::error_code ec;
    const auto file = strikingFile(storage_.root(), folder);
    std::filesystem::create_directories(file.parent_path(), ec);
    (void)writeJson(file, j);
}

void App::startStrikingHunt() {
    if (!db_view_ || !db_view_->snapshot || db_selected_ < 0) return;
    const auto& entry  = shelf().entries()[static_cast<std::size_t>(db_selected_)];
    striking_open_     = true;
    const auto* engine = analysisEngine();
    if (!engine) {
        striking_said_ =
            TR("The search for sacrifices needs an engine: choose the analysis's engine on the Board "
               "page (Analyse), then search again.");
        return;
    }
    // The games chosen in the list, else the list as filtered.
    std::vector<study::GameId> ids;
    if (!db_chosen_.empty() && db_chosen_of_ == entry.folder) {
        for (const auto id : db_view_->ids)
            if (std::binary_search(db_chosen_.begin(), db_chosen_.end(), id)) ids.push_back(id);
    }
    if (ids.empty()) ids = db_view_->ids;
    striking_said_.clear();
    striking_folder_ = entry.folder.string();
    striking_        = std::make_unique<StrikingHunt>(engineLaunch(*engine), db_view_->snapshot, std::move(ids), 2000);
}

void App::pollStriking() {
    if (striking_ && striking_->done()) {
        if (const auto why = striking_->error(); !why.empty()) striking_said_ = why;
        auto& kept = striking_kept_[striking_folder_];
        (void)strikingOf(striking_folder_);
        for (const auto& f : striking_->found()) {
            const auto it = kept.find(f.id);
            if (it == kept.end() || it->second.score < f.score) kept[f.id] = f;  // the game's most striking
        }
        saveStriking(striking_folder_);
        striking_.reset();
    }
    // The Board's game: its sacrifices marked once found.
    if (board_striking_ && board_striking_->done()) {
        auto& b         = board_;
        const auto why  = board_striking_->error();
        const auto list = board_striking_->found();
        board_striking_.reset();
        if (!why.empty()) {
            boardToast(why);
            return;
        }
        if (list.empty()) {
            boardToast(TR("No sacrifice nor combination in this game, as the engine sees it."));
            return;
        }
        auto before = boardSnapshot();
        for (const auto& f : list) {
            MoveNotes* notes = notesAt(b.tree, board_striking_line_, static_cast<int>(f.striking.ply) + 1);
            if (!notes) continue;
            auto& commands = notes->commands;
            if (std::find(commands.begin(), commands.end(), std::string(study::SACRIFICE_MARK)) == commands.end())
                commands.emplace_back(study::SACRIFICE_MARK);
            // Its symbol, when the move has none of its own: !! for the most striking, ! otherwise.
            if (std::none_of(notes->nags.begin(), notes->nags.end(), study::nagJudgesMove))
                notes->nags.push_back(f.score >= 70 ? 3 : 1);
        }
        boardChanged(std::move(before));
        b.game = lineOf(b.tree, b.line);
        boardToast(trn("{} move marked · Ctrl+Z takes the marks off", "{} moves marked · Ctrl+Z takes the marks off",
                       static_cast<int>(list.size()), list.size()));
    }
}

void App::markBoardSacrifices() {
    if (variantRefuses(VariantOff::Analysis)) return;  // an engine of chess's judges them (#215)
    auto& b            = board_;
    const auto* engine = analysisEngine();
    if (!engine) {
        boardToast(TR("Marking the sacrifices needs an engine: choose the analysis's engine (Analyse)."));
        return;
    }
    StrikingHunt::Game game;
    game.start = boardAt(b.game, b.chess960, 0);
    for (const auto& m : b.game.moves) game.moves.push_back(m.move);
    board_striking_line_ = b.line;
    board_striking_      = std::make_unique<StrikingHunt>(engineLaunch(*engine), std::move(game), 1000);
    boardToast(TR("Looking for the game's sacrifices and combinations…"));
}

void App::drawStrikingPanel() {
    if (!striking_open_) return;
    ui::beginCard("striking_panel");
    ImGui::TextUnformatted(TR("Sacrifices and combinations, the most striking first"));
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - px(30));
    if (ImGui::SmallButton("×##striking_close")) striking_open_ = false;
    ui::topic(guide::topics::Sacrifices);
    if (!striking_said_.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::TextWrapped("%s", striking_said_.c_str());
        ImGui::PopStyleColor();
    }
    // Its progress, while it goes.
    if (striking_) {
        const auto total = std::max<uint64_t>(1, striking_->total());
        ImGui::ProgressBar(static_cast<float>(striking_->looked()) / static_cast<float>(total), ImVec2(-px(90), 0),
                           trf("{} games of {} · {} found", ui::exactCount(striking_->looked()),
                               ui::exactCount(striking_->total()), striking_->found().size())
                               .c_str());
        ImGui::SameLine();
        if (ImGui::Button(TR("Cancel##striking"))) striking_->cancel();
        ImGui::TextDisabled("%s", TR("In the background, the analysis's engine two seconds a candidate: the page stays "
                                     "free."));
    }
    // What was found for this database, ranked; the kind chosen.
    if (db_selected_ >= 0) {
        const auto folder = shelf().entries()[static_cast<std::size_t>(db_selected_)].folder.string();
        std::vector<StrikingHunt::Found> rows;
        for (const auto& [id, f] : strikingOf(folder))
            if (striking_kind_ == 0 || (striking_kind_ == 2) == f.striking.combination) rows.push_back(f);
        if (striking_ && striking_folder_ == folder)
            for (const auto& f : striking_->found())
                if (striking_kind_ == 0 || (striking_kind_ == 2) == f.striking.combination) rows.push_back(f);
        std::stable_sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.score > b.score; });
        const char* kinds[] = {TR("Both"), TR("The sacrifices"), TR("The combinations")};
        for (int i = 0; i < 3; ++i) {
            if (i > 0) ImGui::SameLine();
            if (ImGui::RadioButton(kinds[i], striking_kind_ == i)) striking_kind_ = i;
        }
        const auto snapshot  = db_view_ ? db_view_->snapshot : nullptr;
        constexpr auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit;
        if (!rows.empty() && snapshot &&
            ImGui::BeginTable("##striking", 5, flags, ImVec2(0, std::min(px(220), px(24) * (rows.size() + 1.0f))))) {
            ImGui::TableSetupColumn(TR("Striking"));
            ImGui::TableSetupColumn(TR("Game"), ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn(TR("Move"));
            ImGui::TableSetupColumn(TR("Given"));
            ImGui::TableSetupColumn(TR("Kind"));
            ImGui::TableHeadersRow();
            for (std::size_t r = 0; r < rows.size() && r < 200; ++r) {
                const auto& f = rows[r];
                if (f.id >= snapshot->games()) continue;
                const auto row = snapshot->row(f.id);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::PushID(static_cast<int>(r));
                // A click opens the game at the move.
                if (ImGui::Selectable(fmt::format("{}", f.score).c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) {
                    const auto at = std::find(db_view_->ids.begin(), db_view_->ids.end(), f.id);
                    if (at != db_view_->ids.end()) {
                        openListedGame(static_cast<std::size_t>(at - db_view_->ids.begin()));
                        board_.ply =
                            std::min(static_cast<int>(f.striking.ply) + 1, static_cast<int>(board_.game.moves.size()));
                    }
                }
                ImGui::PopID();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(playersAndYear(row.white, row.black, row.date).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(f.move.c_str());
                ImGui::TableNextColumn();
                if (f.striking.given > 0) ImGui::Text("%d", f.striking.given);
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", f.striking.combination ? TR("combination") : TR("sacrifice"));
            }
            ImGui::EndTable();
        } else if (!striking_) {
            ImGui::TextDisabled("%s", TR("Nothing found yet in this database: Ctrl+K, Find the sacrifices and "
                                         "combinations."));
        }
    }
    ui::endCard();
}

}  // namespace fcg
