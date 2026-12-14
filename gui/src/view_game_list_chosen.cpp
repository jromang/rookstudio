// The games chosen in a database's list (#156, mockup M18, board 1): Ctrl+click, Shift+click, Space and Ctrl+A choose
// them; the bar above the list acts on them (copied or moved to another database, the scratch database included, or
// deleted and brought back), or on the game at the cursor when none is chosen. A change made here is undone by Ctrl+Z;
// a copy or a move runs in the background with its progress and Cancel (R18).

#include <algorithm>
#include <filesystem>

#include <SDL3/SDL.h>
#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/game_marks.hpp>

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

namespace {

// A digit pressed, 1 to 9: its key, the keypad's, or the key where QWERTY has it (AZERTY's top row gives & é " '…
// without Shift, which ImGui names otherwise), told by its place on the keyboard (SDL's scancode), whatever the layout.
bool digitPressed(int digit) {
    // The key's place read once a frame: its edge from up to down, the same press never counted twice.
    static bool was[10]{};
    static int frame[10]{};
    static bool edge[10]{};
    if (frame[digit] != ImGui::GetFrameCount()) {
        frame[digit]    = ImGui::GetFrameCount();
        const bool down = SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_1 + digit - 1];
        edge[digit]     = down && !was[digit];
        was[digit]      = down;
    }
    return edge[digit] || ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_Keypad0 + digit), false) ||
           (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_0 + digit), false) && !was[digit]);
}

}  // namespace

// A mark's name, in the user's language (#161).
const char* markName(std::size_t mark) {
    switch (mark) {
        case 0:
            return TR("Best game");
        case 1:
            return TR("Decisive game");
        case 2:
            return TR("Model game");
        case 3:
            return TR("Novelty");
        case 4:
            return TR("Opening theory");
        case 5:
            return TR("Tactics");
        case 6:
            return TR("Strategy");
        case 7:
            return TR("Endgame");
        default:
            return TR("Orange flag");
    }
}

// A mark's colour, the same in the list and the menu.
ImU32 markColour(std::size_t mark) {
    static constexpr ImU32 colours[] = {
        IM_COL32(47, 111, 222, 255), IM_COL32(31, 85, 181, 255),  IM_COL32(61, 122, 58, 255),
        IM_COL32(163, 90, 0, 255),   IM_COL32(107, 79, 163, 255), IM_COL32(163, 52, 31, 255),
        IM_COL32(45, 107, 115, 255), IM_COL32(91, 98, 112, 255),  IM_COL32(217, 130, 43, 255)};
    return colours[std::min<std::size_t>(mark, 8)];
}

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
    // The games' media folders (#186) copied beside the other database under their ids, those it has already left.
    auto& state =
        db_copy_job_.start([snap, target, ids, from_root = study::mediaRoot(s.entries()[from].folder),
                            to_root = study::mediaRoot(s.entries()[to].folder)](TaskState<ListCopyState>& job) {
            study::enterBackground();
            auto report = study::copyGames(*snap, ids, *target, job, job.cancel);
            std::error_code ec;
            if (std::filesystem::is_directory(from_root, ec))
                for (const auto id : ids) {
                    if (id >= snap->games()) continue;
                    const auto media = snap->tag(id, study::MEDIA_TAG);
                    if (!study::validMediaId(media)) continue;
                    const auto folder = study::mediaFolder(from_root, media);
                    if (std::filesystem::is_directory(folder, ec) &&
                        !std::filesystem::exists(study::mediaFolder(to_root, media), ec))
                        (void)study::copyMediaFolder(folder, study::mediaFolder(to_root, media));
                }
            return report;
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

void App::startListEdit(std::size_t index, std::vector<study::GameId> ids,
                        std::function<bool(study::GameId, study::ImportedGame&)> edit, std::string what) {
    auto& s = shelf();
    if (!db_edit_job_.idle() || index >= s.entries().size() || ids.empty()) return;
    const auto db = s.open(index);
    if (!db) return;
    if (db->readOnly()) {
        sayListChange(trf("“{}” is written by another program: nothing changed in it.", s.entries()[index].name));
        return;
    }
    if (ids.size() > 1000) (void)s.makeVersion(index, "headers", what);  // #157: a big change, its version before
    const auto snap = db->snapshot();
    auto& state =
        db_edit_job_.start([db, snap, ids = std::move(ids), edit = std::move(edit)](TaskState<ListEditState>& job) {
            study::enterBackground();
            return study::editGames(*db, *snap, ids, edit, job, job.cancel);
        });
    state.folder = s.entries()[index].folder;
    state.what   = std::move(what);
}

void App::pollListEdit() {
    if (!db_edit_job_.ready()) return;
    const auto folder = db_edit_job_.state().folder;
    const auto what   = db_edit_job_.state().what;
    study::EditReport report;
    try {
        report = db_edit_job_.take();
    } catch (const std::exception& e) {
        sayListChange(trf("Not done: {}. What was done before stays.", storeErrorText(e)));
        return;
    }
    const auto n = report.changed;
    auto said    = trn("{}: {} game changed.", "{}: {} games changed.", n, what, ui::exactCount(n));
    if (n == 0) said = trf("{}: no game needed it.", what);
    if (report.cancelled) said += " " + std::string(TR("Cancelled: the games changed before stay."));
    sayListChange(said);
    if (!report.before.empty()) {
        ListUndo undo;
        undo.folder = folder;
        undo.states = std::move(report.before);
        undo.what   = what;
        db_undo_    = std::move(undo);
    }
}

void App::undoListChange() {
    if (!db_undo_) return;
    auto undo = std::move(*db_undo_);
    db_undo_.reset();
    auto& s = shelf();
    bool ok = true;
    // An event's games made empty (#166): taken back only while none has moves.
    if (undo.while_empty) {
        for (std::size_t i = 0; i < s.entries().size(); ++i) {
            if (s.entries()[i].folder != undo.target) continue;
            const auto db = s.open(i);
            if (!db) continue;
            const auto snap = db->snapshot();
            uint64_t typed  = 0;
            for (const auto& [a, b] : undo.added)
                for (auto id = a; id < b && id < snap->games(); ++id)
                    if (!snap->deleted(id) && snap->row(id).plies > 0) ++typed;
            if (typed > 0) {
                sayListChange(
                    trn("Not undone: {} of these games has moves now. Delete them from the list if they "
                        "must go.",
                        "Not undone: {} of these games have moves now. Delete them from the list if they "
                        "must go.",
                        typed, ui::exactCount(typed)));
                return;
            }
        }
    }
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
    } else if (themes_undo_ && themes_undo_at_ == db_notice_at_) {
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Undo · Ctrl+Z##themes"))) undoOwnThemes();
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
    if (!db_edit_job_.idle()) {
        const auto& job = db_edit_job_.state();
        const auto done = job.done.load(), total = std::max<uint64_t>(job.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(done) / static_cast<float>(total), ImVec2(px(220), 0),
                           fmt::format("{} / {}", ui::exactCount(done), ui::exactCount(total)).c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("%s", trf("{}…", job.what).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel##edit"))) db_edit_job_.cancel();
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
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z)) {
        // The last change: the user's themes (#162, the games just filed) or the games'.
        if (themes_undo_ && themes_undo_->folder == folder && themes_undo_at_ == db_notice_at_)
            undoOwnThemes();
        else if (db_undo_)
            undoListChange();
    }
    // The chosen games, else the cursor's, filed in a theme of the user's (#162): Ctrl+T, the theme typed.
    if (!linked && !file_theme_ && !targets.empty() &&
        (keys::pressedAnywhere("file_theme") || std::exchange(db_file_theme_asked_, false)))
        openFileTheme(index, targets);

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
    bool mark_menu = std::exchange(db_mark_asked_, false) && !targets.empty() && !linked;
    if (!targets.empty() && !db_chosen_.empty()) {
        if (!linked) {
            if (ui::iconButton("db_mark", ui::Icon::Star, TR("Mark… · K"))) mark_menu = true;
            ImGui::SameLine();
        }
        if (!linked) {
            if (ui::iconButton("db_headers", ui::Icon::Pencil, TR("Edit the headers… · E")))
                openHeadersSheet(index, targets,
                                 trn("{} chosen", "{} chosen", targets.size(), ui::exactCount(targets.size())));
            ImGui::SameLine();
        }
        if (!linked) {
            if (ui::iconButton("db_clean", ui::Icon::Edit, TR("Clean… · N"))) openCleanSheet(index, targets);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("Their comments, variations, symbols, arrows, evaluations or clock times "
                                           "taken out, with a preview of what goes."));
            ImGui::SameLine();
        }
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
        if (!linked && ImGui::IsKeyPressed(ImGuiKey_K, false)) mark_menu = true;
        if (!linked && ImGui::IsKeyPressed(ImGuiKey_E, false))
            openHeadersSheet(index, targets,
                             db_chosen_.empty()
                                 ? std::string(TR("the game at the cursor"))
                                 : trn("{} chosen", "{} chosen", targets.size(), ui::exactCount(targets.size())));
        if (!linked && ImGui::IsKeyPressed(ImGuiKey_N, false)) openCleanSheet(index, targets);
        if (!db_chosen_.empty() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) db_chosen_.clear();
    }
    if (std::exchange(db_clean_asked_, false) && !linked) openCleanSheet(index, targets);
    if (std::exchange(db_earlier_asked_, false) && !linked) openEarlierListSheet(index, targets);
    if (std::exchange(db_merge_asked_, false)) mergeChosenGames(index, targets);  // #189
    if (std::exchange(db_compare_asked_, false)) compareChosenGame(index, targets);
    if (db_copy_asked_ && !targets.empty()) {
        db_copy_moves_ = db_copy_asked_ == 2 && !linked;
        copy_menu      = true;
    }
    db_copy_asked_ = 0;
    if (std::exchange(db_delete_asked_, false) && !linked && !targets.empty()) deleteListGames(index, targets, true);
    if (std::exchange(db_headers_asked_, false) && !linked && !targets.empty())
        openHeadersSheet(index, targets, trn("{} chosen", "{} chosen", targets.size(), ui::exactCount(targets.size())));
    if (copy_menu) ImGui::OpenPopup("##db_copy_menu");
    if (mark_menu) ImGui::OpenPopup("##db_mark_menu");
    // The marks (#161): one toggled on the games, 1 to 9 its key; a game that has it loses it, the others take it.
    if (ImGui::BeginPopup("##db_mark_menu")) {
        const auto n = targets.size();
        ImGui::TextUnformatted(trn("Mark {} game", "Mark {} games", n, ui::exactCount(n)).c_str());
        ImGui::Separator();
        uint16_t common = 0xFFFF;  // the marks all of them have (checked)
        if (snap)
            for (std::size_t i = 0; i < std::min<std::size_t>(targets.size(), 200); ++i)
                common &= study::gameMarks(*snap, targets[i]);
        std::optional<std::size_t> pick;
        for (std::size_t m = 0; m < study::MARK_COUNT; ++m) {
            const bool has = common & (1u << m);
            if (ImGui::MenuItem(markName(m), fmt::format("{}", m + 1).c_str(), has)) pick = m;
            if (digitPressed(static_cast<int>(m) + 1)) pick = m;
        }
        ImGui::TextDisabled("%s", TR("Written in the games' PGN as a tag: they travel with them."));
        if (pick) {
            ImGui::CloseCurrentPopup();
            const auto bit = static_cast<uint16_t>(1u << *pick);
            const bool off = common & bit;
            startListEdit(
                index, targets,
                [bit, off](study::GameId, study::ImportedGame& g) {
                    const auto marks = study::gameMarks(g.tags);
                    return study::setGameMarks(
                        g, off ? static_cast<uint16_t>(marks & ~bit) : static_cast<uint16_t>(marks | bit));
                },
                off ? trf("“{}” taken off", markName(*pick)) : trf("Marked “{}”", markName(*pick)));
        }
        ImGui::EndPopup();
    }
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
    if (!study::readImportedGame(gamePgn(board_.tree, board_.variant), game)) return;
    try {
        const auto added = db->append({std::move(game)});
        boardToast(added.added > 0 ? trf("Put into “{}”, to be sorted later.", s.entries()[index].name)
                                   : trf("“{}” already has this game.", s.entries()[index].name));
    } catch (const std::exception& e) {
        boardToast(trf("Not put into “{}”: {}.", s.entries()[index].name, storeErrorText(e)));
    }
}

}  // namespace fcg
