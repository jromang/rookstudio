// The games chosen in a database's list (#156, mockup M18, board 1): Ctrl+click, Shift+click, Space and Ctrl+A choose
// them; the bar above the list acts on them (copied or moved to another database, the scratch database included, or
// deleted and brought back), or on the game at the cursor when none is chosen. A change made here is undone by Ctrl+Z;
// a copy or a move runs in the background with its progress and Cancel (R18).

#include <algorithm>
#include <filesystem>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "app.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

}  // namespace

std::vector<study::GameId> App::listTargets(const std::vector<study::GameId>& view_ids) const {
    if (!db_chosen_.empty()) return db_chosen_;
    if (db_row_ < view_ids.size()) return {view_ids[db_row_]};
    return {};
}

void App::chooseInList(const std::vector<study::GameId>& view_ids, std::size_t row, bool ctrl, bool shift) {
    if (row >= view_ids.size()) return;
    const auto id = view_ids[row];
    if (shift && db_anchor_) {
        // From the anchor to this row, in the list's order, added to what is chosen.
        const auto anchor = std::find(view_ids.begin(), view_ids.end(), *db_anchor_);
        if (anchor != view_ids.end()) {
            auto a = static_cast<std::size_t>(anchor - view_ids.begin()), b = row;
            if (a > b) std::swap(a, b);
            for (auto r = a; r <= b; ++r) db_chosen_.push_back(view_ids[r]);
            std::sort(db_chosen_.begin(), db_chosen_.end());
            db_chosen_.erase(std::unique(db_chosen_.begin(), db_chosen_.end()), db_chosen_.end());
            return;
        }
    }
    if (ctrl || shift) {
        const auto it = std::lower_bound(db_chosen_.begin(), db_chosen_.end(), id);
        if (it != db_chosen_.end() && *it == id)
            db_chosen_.erase(it);
        else
            db_chosen_.insert(it, id);
        db_anchor_ = id;
        return;
    }
    db_chosen_.clear();
    db_anchor_ = id;
}

void App::sayListChange(std::string what) {
    db_notice_    = std::move(what);
    db_notice_at_ = ImGui::GetTime();
}

void App::deleteListGames(std::size_t index, std::vector<study::GameId> ids, bool deleted) {
    auto& s       = shelf();
    const auto db = s.open(index);
    if (!db || ids.empty()) return;
    const auto snap = db->snapshot();
    std::erase_if(ids, [&](study::GameId id) { return id >= snap->games() || snap->deleted(id) == deleted; });
    if (ids.empty()) return;
    ListUndo undo;
    undo.folder = s.entries()[index].folder;
    for (const auto id : ids) undo.states.push_back(snap->state(id));
    try {
        db->setDeleted(ids, deleted);
    } catch (const std::exception& e) {
        db_message_ = loggedStoreFailure(
            trf("The games of “{}” could not be changed: {}.", s.entries()[index].name, storeErrorText(e)), e);
        return;
    }
    const auto n = ids.size();
    undo.what    = deleted ? trn("{} game deleted", "{} games deleted", n, ui::exactCount(n))
                           : trn("{} game brought back", "{} games brought back", n, ui::exactCount(n));
    sayListChange(deleted ? trn("{} game deleted: greyed under “Deleted”, brought back at any time; Compact (in the "
                                "maintenance) removes it for good.",
                                "{} games deleted: greyed under “Deleted”, brought back at any time; Compact (in the "
                                "maintenance) removes them for good.",
                                n, ui::exactCount(n))
                          : undo.what + ".");
    db_undo_ = std::move(undo);
    db_chosen_.clear();
}

void App::startListCopy(std::size_t from, std::size_t to, std::vector<study::GameId> ids, bool move) {
    auto& s = shelf();
    if (!db_copy_job_.idle() || from >= s.entries().size() || to >= s.entries().size() || from == to) return;
    const auto source = s.open(from), target = s.open(to);
    if (!source || !target || ids.empty()) return;
    if (target->readOnly()) {
        sayListChange(trf("“{}” is written by another program: nothing copied into it.", s.entries()[to].name));
        return;
    }
    const auto snap = source->snapshot();
    auto& state     = db_copy_job_.start([snap, target, ids](TaskState<ListCopyState>& job) {
        study::enterBackground();
        return study::copyGames(*snap, ids, *target, job, job.cancel);
    });
    state.from      = s.entries()[from].folder;
    state.to        = s.entries()[to].folder;
    state.to_name   = s.entries()[to].name;
    state.move      = move;
    state.ids       = std::move(ids);
}

void App::pollListCopy() {
    if (!db_copy_job_.ready()) return;
    auto& s           = shelf();
    const auto st     = db_copy_job_.state().ids;
    const bool move   = db_copy_job_.state().move;
    const auto from   = db_copy_job_.state().from;
    const auto to     = db_copy_job_.state().to;
    const auto toName = db_copy_job_.state().to_name;
    study::CopyReport report;
    try {
        report = db_copy_job_.take();
    } catch (const std::exception& e) {
        sayListChange(trf("Not copied into “{}”: {}.", toName, storeErrorText(e)));
        return;
    }
    const auto find = [&](const std::filesystem::path& folder) -> std::optional<std::size_t> {
        for (std::size_t i = 0; i < s.entries().size(); ++i)
            if (s.entries()[i].folder == folder) return i;
        return std::nullopt;
    };
    ListUndo undo;
    undo.target = to;
    undo.added  = report.added;
    // A move: the games copied (or that the other database had) marked deleted here, unless it was cancelled.
    if (move && !report.cancelled) {
        if (const auto i = find(from)) {
            if (const auto db = s.open(*i)) {
                const auto snap = db->snapshot();
                std::vector<study::GameId> gone;
                for (const auto id : st)
                    if (id < snap->games() && !snap->deleted(id)) gone.push_back(id);
                undo.folder = from;
                for (const auto id : gone) undo.states.push_back(snap->state(id));
                try {
                    db->setDeleted(gone, true);
                } catch (const std::exception& e) {
                    undo.states.clear();
                    db_message_ = loggedStoreFailure(
                        trf("The games could not be taken out of “{}”: {}.", s.entries()[*i].name, storeErrorText(e)),
                        e);
                }
            }
        }
        db_chosen_.clear();
    }
    const auto n     = report.copied;
    std::string said = move ? trn("{} game moved to “{}”.", "{} games moved to “{}”.", n, ui::exactCount(n), toName)
                            : trn("{} game copied to “{}”.", "{} games copied to “{}”.", n, ui::exactCount(n), toName);
    if (report.duplicates > 0)
        said +=
            " " + trn("{} it already had.", "{} it already had.", report.duplicates, ui::exactCount(report.duplicates));
    if (report.cancelled) said += " " + std::string(TR("Cancelled: the games copied before stay."));
    undo.what = said;
    sayListChange(said);
    if (!undo.added.empty() || !undo.states.empty()) db_undo_ = std::move(undo);
}

void App::undoListChange() {
    if (!db_undo_) return;
    auto undo = std::move(*db_undo_);
    db_undo_.reset();
    auto& s = shelf();
    bool ok = true;
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        const auto& folder = s.entries()[i].folder;
        if (!undo.states.empty() && folder == undo.folder) {
            if (const auto db = s.open(i)) {
                try {
                    db->restore(undo.states);
                } catch (const std::exception& e) {
                    ok = false;
                    db_message_ =
                        loggedStoreFailure(trf("Not undone in “{}”: {}.", s.entries()[i].name, storeErrorText(e)), e);
                }
            }
        }
        if (!undo.added.empty() && folder == undo.target) {
            if (const auto db = s.open(i)) {
                std::vector<study::GameId> added;
                for (const auto& [a, b] : undo.added)
                    for (auto id = a; id < b; ++id) added.push_back(id);
                try {
                    db->setDeleted(added, true);
                } catch (const std::exception& e) {
                    ok = false;
                    db_message_ =
                        loggedStoreFailure(trf("Not undone in “{}”: {}.", s.entries()[i].name, storeErrorText(e)), e);
                }
            }
        }
    }
    if (ok) sayListChange(trf("Undone: {}.", undo.what));
}

void App::drawListNotice() {
    if (db_notice_.empty() || ImGui::GetTime() - db_notice_at_ > 8) return;
    ImGui::PushTextWrapPos(ImGui::GetContentRegionMax().x);
    ImGui::TextUnformatted(db_notice_.c_str());
    ImGui::PopTextWrapPos();
    if (db_undo_) {
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Undo · Ctrl+Z"))) undoListChange();
    }
}

bool App::drawListChosen(std::size_t index, const std::vector<study::GameId>& view_ids) {
    auto& s           = shelf();
    const auto folder = s.entries()[index].folder;  // a copy: making the scratch database moves the entries
    const bool linked = s.entries()[index].source.has_value();
    if (db_chosen_of_ != folder) {
        db_chosen_.clear();
        db_anchor_.reset();
        db_chosen_of_ = folder;
    }
    // A copy running: its progress and Cancel, in place of the bar.
    if (!db_copy_job_.idle()) {
        const auto& job = db_copy_job_.state();
        const auto done = job.done.load(), total = std::max<uint64_t>(job.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(done) / static_cast<float>(total), ImVec2(px(220), 0),
                           fmt::format("{} / {}", ui::exactCount(done), ui::exactCount(total)).c_str());
        ImGui::SameLine();
        ImGui::TextDisabled(
            "%s", (job.move ? trf("Moving to “{}”…", job.to_name) : trf("Copying to “{}”…", job.to_name)).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel"))) db_copy_job_.cancel();
        return false;
    }
    const auto targets = listTargets(view_ids);
    const bool keys    = keyboard::plain();
    // The keys of the list: Ctrl+A the whole filter, Escape leaves the chosen games, Space chooses the cursor's.
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_A) && !view_ids.empty()) {
        db_chosen_ = view_ids;
        std::sort(db_chosen_.begin(), db_chosen_.end());
    }
    if (keys && ImGui::IsKeyPressed(ImGuiKey_Space, false) && db_row_ < view_ids.size())
        chooseInList(view_ids, db_row_, true, false);
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z) && db_undo_)
        undoListChange();

    const auto snap = s.open(index) ? s.open(index)->snapshot() : nullptr;
    const auto deletedOnes =
        snap ? static_cast<std::size_t>(
                   std::count_if(targets.begin(), targets.end(), [&](study::GameId id) { return snap->deleted(id); }))
             : 0;
    bool copy_menu = false;
    if (!db_chosen_.empty()) {
        const auto n = db_chosen_.size();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                           trn("{} game chosen", "{} games chosen", n, ui::exactCount(n)).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("The whole filter · Ctrl+A"))) {
            db_chosen_ = view_ids;
            std::sort(db_chosen_.begin(), db_chosen_.end());
        }
        ImGui::SameLine(0, px(12));
    }
    if (!targets.empty() && !db_chosen_.empty()) {
        if (ui::iconButton("db_copy", ui::Icon::Copy, TR("Copy or move… · C · D"))) copy_menu = true;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("To another database, a new one or the session's scratch database: C copies, "
                                       "D moves (the games then leave this one)."));
        if (!linked) {
            ImGui::SameLine();
            if (deletedOnes == targets.size()) {
                if (ui::iconButton("db_bring_back", ui::Icon::Check, TR("Bring back · Enter")))
                    deleteListGames(index, targets, false);
            } else if (ui::iconButton("db_delete", ui::Icon::Close, TR("Delete · Del"))) {
                deleteListGames(index, targets, true);
            }
        }
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Leave · Escape"))) db_chosen_.clear();
    }
    if (keys && !targets.empty()) {
        if (ImGui::IsKeyPressed(ImGuiKey_C, false)) {
            db_copy_moves_ = false;
            copy_menu      = true;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_D, false) && !linked) {
            db_copy_moves_ = true;
            copy_menu      = true;
        }
        if (!linked && ImGui::IsKeyPressed(ImGuiKey_Delete, false)) deleteListGames(index, targets, true);
        if (!db_chosen_.empty() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) db_chosen_.clear();
    }
    if (db_copy_asked_ && !targets.empty()) {
        db_copy_moves_ = db_copy_asked_ == 2 && !linked;
        copy_menu      = true;
    }
    db_copy_asked_ = 0;
    if (std::exchange(db_delete_asked_, false) && !linked && !targets.empty()) deleteListGames(index, targets, true);
    if (copy_menu) ImGui::OpenPopup("##db_copy_menu");
    if (ImGui::BeginPopup("##db_copy_menu")) {
        const auto n = targets.size();
        ImGui::TextUnformatted((db_copy_moves_ ? trn("Move {} game to", "Move {} games to", n, ui::exactCount(n))
                                               : trn("Copy {} game to", "Copy {} games to", n, ui::exactCount(n)))
                                   .c_str());
        if (!linked) {
            ImGui::SameLine();
            if (ui::chip(TR("Copy · C"), !db_copy_moves_, "copy")) db_copy_moves_ = false;
            ImGui::SameLine();
            if (ui::chip(TR("Move · D"), db_copy_moves_, "move")) db_copy_moves_ = true;
        } else {
            db_copy_moves_ = false;  // a file read without a copy is never changed
        }
        ImGui::Separator();
        std::optional<std::size_t> chosen;
        bool scratch_listed = false;
        for (std::size_t i = 0; i < s.entries().size(); ++i) {
            const auto& e = s.entries()[i];
            if (i == index || e.source) continue;
            scratch_listed = scratch_listed || e.kind == "scratch";
            if (ImGui::Selectable(fmt::format("{}##to{}", e.name, i).c_str())) chosen = i;
        }
        if (!scratch_listed && ImGui::Selectable(TR("The session's scratch database"))) {
            try {
                chosen = s.scratch(TR("Scratch"));
            } catch (const std::exception& e) {
                sayListChange(trf("The scratch database could not be made: {}.", storeErrorText(e)));
            }
        }
        if (ImGui::Selectable(TR("A new database…"))) {
            try {
                chosen = s.create(TR("New database"));
            } catch (const std::exception& e) {
                sayListChange(trf("The database could not be made: {}.", storeErrorText(e)));
            }
        }
        ImGui::TextDisabled("%s", TR("↑ ↓ and Enter · large ones go in the background"));
        bool moved = false;
        if (chosen) {
            ImGui::CloseCurrentPopup();
            // The index of this database again: the scratch database, made, comes first.
            for (std::size_t i = 0; i < s.entries().size(); ++i)
                if (s.entries()[i].folder == folder) {
                    moved        = i != index;
                    index        = i;
                    db_selected_ = static_cast<int>(i);
                }
            startListCopy(index, *chosen, targets, db_copy_moves_ && !linked);
        }
        ImGui::EndPopup();
        return moved;
    }
    return false;
}

}  // namespace fcg

namespace fcg {

void App::boardToScratch() {
    auto& s           = shelf();
    std::size_t index = 0;
    try {
        index = s.scratch(TR("Scratch"));
    } catch (const std::exception& e) {
        boardToast(trf("The scratch database could not be made: {}.", storeErrorText(e)));
        return;
    }
    const auto db = s.open(index);
    if (!db) return;
    study::ImportedGame game;
    if (!study::readImportedGame(gamePgn(board_.tree, board_.chess960), game)) return;
    try {
        const auto added = db->append({std::move(game)});
        boardToast(added.added > 0 ? trf("Put into “{}”, to be sorted later.", s.entries()[index].name)
                                   : trf("“{}” already has this game.", s.entries()[index].name));
    } catch (const std::exception& e) {
        boardToast(trf("Not put into “{}”: {}.", s.entries()[index].name, storeErrorText(e)));
    }
}

}  // namespace fcg
