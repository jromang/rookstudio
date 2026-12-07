// A database's names beside its games (#159, #165; mockup M18, board 3): its players, annotators, sources and teams,
// listed in the background, each a click away from its games; two spellings of a name merged; and the headers of many
// games edited at once (board 2), in the list's place, with a preview, in the background, undone by Ctrl+Z.

#include <algorithm>
#include <filesystem>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/name_lists.hpp>

#include "app.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The tag each names' tab lists and merges.
const char* tabTag(int tab) { return tab == 3 ? "Annotator" : tab == 4 ? "Source" : "Team"; }

}  // namespace

void App::pollNames() {
    if (!db_names_job_.ready()) return;
    const auto folder     = db_names_job_.state().folder;
    const auto generation = db_names_job_.state().generation;
    const int tab         = db_names_job_.state().tab;
    try {
        auto result = db_names_job_.take();
        NamesKept kept;
        kept.folder     = folder;
        kept.generation = generation;
        kept.tab        = tab;
        kept.names      = std::move(result.names);
        kept.players    = std::move(result.players);
        db_names_       = std::move(kept);
    } catch (const std::exception& e) {
        sayListChange(trf("The names could not be listed: {}.", storeErrorText(e)));
    }
}

void App::drawNameTab(std::size_t index) {
    auto& s       = shelf();
    const auto db = s.open(index);
    if (!db) return;
    const auto snapshot = db->snapshot();
    const auto& folder  = s.entries()[index].folder;
    const int tab       = db_names_tab_;
    const bool escape   = ImGui::IsKeyPressed(ImGuiKey_Escape, false) && keyboard::available();
    if (ui::iconButton("names_back", ui::Icon::Back, TR("Databases")) || (escape && db_name_pair_.empty())) {
        db_list_ = false;
        return;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("›");
    ImGui::SameLine();
    ImGui::TextUnformatted(s.entries()[index].name.c_str());
    ImGui::SameLine(0, px(14));
    if (drawListSwitch()) return;

    // The list, made again in the background when the database changed.
    const bool current = db_names_ && db_names_->folder == folder && db_names_->tab == tab &&
                         db_names_->generation == snapshot->generation();
    if (!current) {
        const bool running = !db_names_job_.idle() && db_names_job_.state().folder == folder &&
                             db_names_job_.state().tab == tab &&
                             db_names_job_.state().generation == snapshot->generation();
        if (!running) {
            auto& state      = db_names_job_.start([snapshot, tab](TaskState<NamesState>& job) {
                study::enterBackground();
                NamesResult r;
                if (tab == 2)
                    r.players = study::listPlayers(*snapshot, job, job.cancel);
                else
                    r.names = study::listNames(*snapshot,
                                               tab == 3   ? study::NameKind::Annotator
                                               : tab == 4 ? study::NameKind::Source
                                                          : study::NameKind::Team,
                                               job, job.cancel);
                return r;
            });
            state.folder     = folder;
            state.generation = snapshot->generation();
            state.tab        = tab;
        }
        const auto& job  = db_names_job_.state();
        const auto total = std::max<uint64_t>(job.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(job.done.load()) / static_cast<float>(total), ImVec2(px(260), 0),
                           TR("Reading the games…"));
        if (!db_names_ || db_names_->folder != folder || db_names_->tab != tab) return;
    }

    // The filter, the count.
    ImGui::SetNextItemWidth(px(260));
    if (keys::pressedAnywhere("list_filter")) ImGui::SetKeyboardFocusHere();
    ImGui::InputTextWithHint("##names_filter", TR("Filter the names"), db_name_filter_.data(), db_name_filter_.size());
    const std::string filter = study::foldText(db_name_filter_.data());
    std::vector<std::size_t> rows;
    const std::size_t total = tab == 2 ? db_names_->players.size() : db_names_->names.size();
    for (std::size_t i = 0; i < total; ++i) {
        const auto& name = tab == 2 ? db_names_->players[i].name : db_names_->names[i].name;
        if (filter.empty() || study::foldText(name).find(filter) != std::string::npos) rows.push_back(i);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%s", trn("{} name", "{} names", rows.size(), ui::exactCount(rows.size())).c_str());
    if (!rows.empty()) db_name_row_ = std::min(db_name_row_, rows.size() - 1);

    // Two spellings chosen (Ctrl+click): the merge offered, its games said.
    const bool linked = s.entries()[index].source.has_value();
    std::erase_if(db_name_pair_, [&](std::size_t i) { return i >= total; });
    bool merge = false;
    if (tab != 2 && db_name_pair_.size() == 2 && !linked) {
        const auto& a    = db_names_->names[db_name_pair_[0]];
        const auto& b    = db_names_->names[db_name_pair_[1]];
        const auto& keep = db_name_keep_first_ ? a : b;
        const auto& gone = db_name_keep_first_ ? b : a;
        ImGui::TextColored(
            ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
            trn("“{}” merged into “{}”: {} game written again", "“{}” merged into “{}”: {} games written again",
                gone.games.size(), gone.name, keep.name, ui::exactCount(gone.games.size()))
                .c_str());
        ImGui::SameLine();
        merge = ImGui::SmallButton(TR("Merge · F"));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Keep the other spelling"))) db_name_keep_first_ = !db_name_keep_first_;
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Leave · Escape")) || escape) db_name_pair_.clear();
        if (keyboard::plain() && ImGui::IsKeyPressed(ImGuiKey_F, false)) merge = true;
        if (merge) {
            const std::string tag  = tabTag(tab);
            const std::string from = gone.name, to = keep.name;
            startListEdit(
                index, gone.games,
                [tag, from, to](study::GameId, study::ImportedGame& g) {
                    bool changed = false;
                    for (const auto& key : tag == "Team" ? std::vector<std::string>{"WhiteTeam", "BlackTeam"}
                                                         : std::vector<std::string>{tag}) {
                        for (const auto& [k, v] : g.tags)
                            if (k == key && v == from) {
                                changed |= study::setGameTag(g, key, to);
                                break;
                            }
                    }
                    return changed;
                },
                trf("“{}” merged into “{}”", from, to));
            db_name_pair_.clear();
        }
    }
    drawListNotice();

    // The table, beside the line chosen and what can be done of it.
    bool open                  = false;
    const float side_w         = std::min(px(320), ImGui::GetContentRegionAvail().x * 0.3f);
    constexpr auto table_flags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                                 ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit;
    const int columns          = tab == 2 ? 6 : 3;
    if (ImGui::BeginTable("##names", columns, table_flags,
                          ImVec2(ImGui::GetContentRegionAvail().x - side_w - px(14), 0))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        if (tab == 2) {
            ImGui::TableSetupColumn(TR("Player"), ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn(TR("Fed."), ImGuiTableColumnFlags_WidthFixed, px(48));
            ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(64));
            ImGui::TableSetupColumn(TR("Score"), ImGuiTableColumnFlags_WidthFixed, px(60));
            ImGui::TableSetupColumn(TR("Elo"), ImGuiTableColumnFlags_WidthFixed, px(110));
            ImGui::TableSetupColumn(TR("Years"), ImGuiTableColumnFlags_WidthFixed, px(100));
        } else {
            ImGui::TableSetupColumn(tab == 3   ? TR("Annotator")
                                    : tab == 4 ? TR("Source")
                                               : TR("Team"),
                                    ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn(TR("Games"), ImGuiTableColumnFlags_WidthFixed, px(64));
            ImGui::TableSetupColumn(TR("Latest"), ImGuiTableColumnFlags_WidthFixed, px(90));
        }
        ImGui::TableHeadersRow();
        const bool keys = keyboard::available() || ImGui::IsItemActive();
        if (!rows.empty() && keys) {
            if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) db_name_row_ = std::min(db_name_row_ + 1, rows.size() - 1);
            if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && db_name_row_ > 0) --db_name_row_;
            if (keyboard::enterPressed() && db_name_pair_.size() < 2) open = true;
            if (ImGui::IsKeyPressed(ImGuiKey_Space, false) && tab != 2) {
                const auto i  = rows[db_name_row_];
                const auto it = std::find(db_name_pair_.begin(), db_name_pair_.end(), i);
                if (it != db_name_pair_.end())
                    db_name_pair_.erase(it);
                else if (db_name_pair_.size() < 2)
                    db_name_pair_.push_back(i);
            }
        }
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(rows.size()));
        clipper.IncludeItemByIndex(static_cast<int>(db_name_row_));
        while (clipper.Step()) {
            for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
                const auto i = rows[static_cast<std::size_t>(r)];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::PushID(r);
                const bool chosen = static_cast<std::size_t>(r) == db_name_row_;
                const bool paired = std::find(db_name_pair_.begin(), db_name_pair_.end(), i) != db_name_pair_.end();
                const auto& label = tab == 2 ? db_names_->players[i].name : db_names_->names[i].name;
                if (ImGui::Selectable(label.c_str(), chosen || paired,
                                      ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
                    db_name_row_ = static_cast<std::size_t>(r);
                    if (ImGui::GetIO().KeyCtrl && tab != 2) {
                        if (paired)
                            db_name_pair_.erase(std::find(db_name_pair_.begin(), db_name_pair_.end(), i));
                        else if (db_name_pair_.size() < 2)
                            db_name_pair_.push_back(i);
                    } else if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        open = true;
                    }
                }
                if (chosen && (ImGui::IsKeyPressed(ImGuiKey_DownArrow) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)))
                    ImGui::SetScrollHereY();
                ImGui::PopID();
                if (tab == 2) {
                    const auto& p = db_names_->players[i];
                    ImGui::TableNextColumn();
                    ImGui::TextDisabled("%s", p.federation.c_str());
                    ImGui::TableNextColumn();
                    ImGui::Text("%llu", static_cast<unsigned long long>(p.games));
                    ImGui::TableNextColumn();
                    if (p.scored) ImGui::Text("%.0f %%", 100.0 * p.points / static_cast<double>(p.scored));
                    ImGui::TableNextColumn();
                    if (p.elo_max)
                        ImGui::TextUnformatted(p.elo_min == p.elo_max
                                                   ? std::to_string(p.elo_max).c_str()
                                                   : fmt::format("{} – {}", p.elo_min, p.elo_max).c_str());
                    ImGui::TableNextColumn();
                    if (p.last_year)
                        ImGui::TextUnformatted(p.first_year == p.last_year
                                                   ? std::to_string(p.last_year).c_str()
                                                   : fmt::format("{}–{}", p.first_year, p.last_year).c_str());
                } else {
                    const auto& n = db_names_->names[i];
                    ImGui::TableNextColumn();
                    ImGui::Text("%zu", n.games.size());
                    ImGui::TableNextColumn();
                    if (n.last) ImGui::TextDisabled("%s", study::dateText(n.last).c_str());
                }
            }
        }
        ImGui::EndTable();
    }
    ImGui::SameLine(0, px(14));

    // The line chosen: its games, and for a player their dossier, their FIDE card, their names brought together.
    ImGui::BeginChild("##names_side", ImVec2(0, 0), ImGuiChildFlags_Borders);
    if (!rows.empty()) {
        const auto i = rows[db_name_row_];
        ImGui::PushTextWrapPos();
        if (tab == 2) {
            const auto& p = db_names_->players[i];
            ImGui::TextUnformatted(p.name.c_str());
            ImGui::TextDisabled("%s", trn("{} game", "{} games", p.games, ui::exactCount(p.games)).c_str());
            if (ImGui::Button(TR("Their games · Enter"))) open = true;
            if (ImGui::Button(TR("Their dossier · D")) || (keyboard::plain() && ImGui::IsKeyPressed(ImGuiKey_D, false)))
                openDossierOf(*snapshot, p.name_id);
            if (ImGui::Button(TR("Their FIDE card · F")) ||
                (keyboard::plain() && ImGui::IsKeyPressed(ImGuiKey_F, false)))
                askFideCard(p.name, 0);
            if (!linked && (ImGui::Button(TR("Bring another spelling of their name · N")) ||
                            (keyboard::plain() && ImGui::IsKeyPressed(ImGuiKey_N, false))))
                openCare(static_cast<int>(index), CarePart::Names);
        } else {
            const auto& n = db_names_->names[i];
            ImGui::TextUnformatted(n.name.c_str());
            ImGui::TextDisabled("%s",
                                trn("{} game", "{} games", n.games.size(), ui::exactCount(n.games.size())).c_str());
            if (ImGui::Button(TR("Its games · Enter"))) open = true;
            ImGui::TextDisabled("%s", TR("Ctrl+click (or Space) a second line to merge two spellings of one name."));
        }
        ImGui::PopTextWrapPos();
    } else {
        ImGui::TextDisabled("%s", total == 0 ? TR("No game of this database names any.") : TR("No name matches."));
    }
    ImGui::EndChild();
    drawFidePopup();

    // A line opened: its games in the list, the others left out ("Only …").
    if (open && !rows.empty()) {
        const auto i    = rows[db_name_row_];
        auto ids        = tab == 2 ? db_names_->players[i].ids : db_names_->names[i].games;
        db_only_said_   = tab == 2 ? db_names_->players[i].name : db_names_->names[i].name;
        db_only_        = std::move(ids);
        db_names_tab_   = 0;
        db_tournaments_ = false;
        db_row_         = 0;
    }
}

void App::openHeadersSheet(std::size_t index, std::vector<study::GameId> ids, std::string scope) {
    auto& s = shelf();
    if (index >= s.entries().size() || ids.empty() || s.entries()[index].source) return;
    const auto db = s.open(index);
    if (!db) return;
    HeadersSheet sheet;
    sheet.folder = s.entries()[index].folder;
    sheet.ids    = std::move(ids);
    sheet.scope  = std::move(scope);
    sheet.rating = study::ratingsOf(*db->snapshot());
    db_headers_  = std::move(sheet);
}

bool App::drawHeadersSheet(std::size_t index) {
    if (!db_headers_) return false;
    auto& s = shelf();
    if (db_headers_->folder != s.entries()[index].folder) return false;
    auto& h       = *db_headers_;
    const auto db = s.open(index);
    if (!db) {
        db_headers_.reset();
        return false;
    }
    const auto n = h.ids.size();
    ImGui::TextUnformatted(TR("Edit the headers"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s",
                        trn("{} game · {} · Escape goes back without changing anything",
                            "{} games · {} · Escape goes back without changing anything", n, ui::exactCount(n), h.scope)
                            .c_str());
    // Each header: kept, set or cleared.
    const char* labels[] = {TR("Event"),  TR("Site"),         TR("Round"),       TR("Annotator"),
                            TR("Source"), TR("White's team"), TR("Black's team")};
    study::HeaderEdit edit;
    if (ImGui::BeginTable("##headers_sheet", 3, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, px(120));
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, px(260));
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
        for (std::size_t f = 0; f < h.fields.size(); ++f) {
            auto& field = h.fields[f];
            ImGui::PushID(static_cast<int>(f));
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(labels[f]);
            ImGui::TableNextColumn();
            if (ui::chip(TR("Keep"), field.mode == 0, "keep")) field.mode = 0;
            if (field.settable) {
                ImGui::SameLine();
                if (ui::chip(TR("Replace"), field.mode == 1, "set")) field.mode = 1;
            }
            ImGui::SameLine();
            if (ui::chip(TR("Clear"), field.mode == 2, "clear")) field.mode = 2;
            ImGui::TableNextColumn();
            if (field.mode == 1) {
                ImGui::SetNextItemWidth(-1);
                ImGui::InputText("##value", field.value.data(), field.value.size());
            } else {
                ImGui::TextDisabled(
                    "%s", field.mode == 0
                              ? TR("each game keeps its own")
                              : trn("cleared in {} game", "cleared in {} games", n, ui::exactCount(n)).c_str());
            }
            ImGui::PopID();
            edit.fields.push_back({field.tag,
                                   field.mode == 0   ? study::HeaderEdit::Mode::Keep
                                   : field.mode == 1 ? study::HeaderEdit::Mode::Set
                                                     : study::HeaderEdit::Mode::Clear,
                                   field.value.data()});
        }
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Elo"));
        ImGui::TableNextColumn();
        if (ui::chip(TR("Keep"), h.ratings == 0, "elo_keep")) h.ratings = 0;
        ImGui::SameLine();
        if (ui::chip(TR("FIDE list"), h.ratings == 1, "elo_fide")) h.ratings = 1;
        ImGui::SameLine();
        if (ui::chip(TR("Clear"), h.ratings == 2, "elo_clear")) h.ratings = 2;
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%s", h.ratings == 1 ? TR("each player's rating at the game's date, from the FIDE list the "
                                                      "database's names were matched with (Players' names)")
                                  : h.ratings == 2 ? TR("cleared")
                                                   : TR("each game keeps its own"));
        ImGui::EndTable();
    }
    edit.ratings = h.ratings == 1   ? study::HeaderEdit::Ratings::FromTable
                   : h.ratings == 2 ? study::HeaderEdit::Ratings::Clear
                                    : study::HeaderEdit::Ratings::Keep;

    // The preview: the first games read, what changes in them.
    const auto snap = db->snapshot();
    std::string key = std::to_string(h.ratings);
    for (const auto& f : edit.fields) key += "|" + std::to_string(static_cast<int>(f.mode)) + f.value;
    if (key != h.preview_of) {
        h.preview_of = key;
        h.preview.clear();
        h.changing = 0;
        h.read     = std::min<std::size_t>(h.ids.size(), 300);
        for (std::size_t k = 0; k < h.read; ++k) {
            const auto id = h.ids[k];
            if (id >= snap->games() || snap->deleted(id)) continue;
            auto game         = snap->game(id);
            const auto before = game;
            if (!study::applyHeaderEdit(game, edit, h.rating)) continue;
            ++h.changing;
            for (const auto& c : study::headerChanges(before, game))
                if (h.preview.size() < 12) h.preview.push_back({id, c.tag, c.before, c.after});
        }
    }
    ImGui::Separator();
    if (edit.empty())
        ImGui::TextDisabled("%s", TR("Nothing changes: choose what becomes of a header."));
    else if (h.read == h.ids.size())
        ImGui::TextUnformatted(trn("{} game changes, the others already so.", "{} games change, the others already so.",
                                   h.changing, ui::exactCount(h.changing))
                                   .c_str());
    else
        ImGui::TextUnformatted(
            trf("Of the first {} games, {} change.", ui::exactCount(h.read), ui::exactCount(h.changing)).c_str());
    if (!h.preview.empty() &&
        ImGui::BeginTable("##headers_preview", 4,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn(TR("Game"), ImGuiTableColumnFlags_WidthFixed, px(60));
        ImGui::TableSetupColumn(TR("Header"), ImGuiTableColumnFlags_WidthFixed, px(110));
        ImGui::TableSetupColumn(TR("Before"));
        ImGui::TableSetupColumn(TR("After"));
        ImGui::TableHeadersRow();
        for (const auto& [id, tag, before, after] : h.preview) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", ui::exactCount(id + 1).c_str());
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(tag.c_str());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", before.empty() ? "—" : before.c_str());
            ImGui::TableNextColumn();
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::GOOD), "%s", after.empty() ? "—" : after.c_str());
        }
        ImGui::EndTable();
    }
    const bool typing = ImGui::GetIO().WantTextInput;
    if (ui::primaryButton(trn("Apply to {} game · Enter", "Apply to {} games · Enter", n, ui::exactCount(n)).c_str(),
                          !edit.empty()) ||
        (!edit.empty() && !typing && keyboard::enterPressed())) {
        startListEdit(
            index, h.ids,
            [edit, rating = h.rating](study::GameId, study::ImportedGame& g) {
                return study::applyHeaderEdit(g, edit, rating);
            },
            trn("Headers of {} game edited", "Headers of {} games edited", n, ui::exactCount(n)));
        db_headers_.reset();
        return true;
    }
    ImGui::SameLine();
    if (ImGui::Button(TR("Cancel · Escape")) || (!typing && ImGui::IsKeyPressed(ImGuiKey_Escape, false)))
        db_headers_.reset();
    ImGui::TextDisabled("%s", TR("In the background for a large database, with its progress and Cancel; Ctrl+Z then "
                                 "undoes it all at once."));
    return true;
}

}  // namespace fcg
