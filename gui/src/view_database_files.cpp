// The databases themselves on the Databases page (#157, mockup M18, board 5): the list grouped by kind (a database
// dragged onto another group changes its kind), renamed in place (F2, its folder too), its description and kind, its
// deletion previewed in place (Del) and sent to the system's trash, a second confirmation when the trash refuses; its
// backup in one .zip and a backup restored as a new database, in the background; its versions, made before a big
// change, restored as a new database; databases found in a folder and added to the list.

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <span>
#include <string>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/background.hpp>
#include <study/db_versions.hpp>

#include "app.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "machines.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

fs::path homeFolder() {
#ifdef _WIN32
    const char* home = std::getenv("USERPROFILE");
#else
    const char* home = std::getenv("HOME");
#endif
    return home && *home ? fs::path(home) : fs::current_path();
}

// The kinds' names, in the order the list shows them.
const char* kindTitle(std::string_view kind) {
    if (kind == "scratch") return TR("Scratch");
    if (kind == "mine") return TR("My games");
    if (kind == "openings") return TR("Openings");
    if (kind == "training") return TR("Training");
    return TR("Games");
}

std::string dateOf(std::time_t t) {
    char text[32]{};
    std::strftime(text, sizeof text, "%Y-%m-%d %H:%M", std::localtime(&t));
    return text;
}

// What a version is before, as the list says it.
std::string versionText(const DatabaseShelf::Version& v) {
    const auto when = dateOf(v.at);
    if (v.why == "import")
        return v.what.empty() ? trf("Before an import, {}", when) : trf("Before the import of {}, {}", v.what, when);
    if (v.why == "compact") return trf("Before compacting, {}", when);
    if (v.why == "headers")
        return v.what.empty() ? trf("Before headers changed, {}", when) : trf("Before {}, {}", v.what, when);
    if (v.why == "daily") return trf("The day's version, {}", when);
    return when;
}

void copyName(std::array<char, 256>& to, const std::string& from) {
    to.fill(0);
    std::copy_n(from.begin(), std::min(from.size(), to.size() - 1), to.begin());
}

}  // namespace

// The list of databases, grouped by kind, then those read without a copy.
void App::drawDatabaseShelfList() {
    auto& s             = shelf();
    const auto& entries = s.entries();
    const auto row      = [&](std::size_t i) {
        ImGui::PushID(static_cast<int>(i));
        if (entries[i].source) s.refresh(i);  // once listed: its count comes
        const bool refreshing = entries[i].source && s.refreshing(i);
        const auto facts      = s.facts(i);
        const bool on         = db_selected_ == static_cast<int>(i);
        const auto start      = ImGui::GetCursorPos();
        if (ImGui::Selectable("##db", on, 0, ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 2.2f))) {
            if (db_selected_ != static_cast<int>(i)) db_renaming_ = db_describing_ = db_deleting_ = false;
            db_selected_ = static_cast<int>(i);
        }
        if (!entries[i].source) {
            if (ImGui::BeginPopupContextItem("##db_menu")) {
                drawCareItems(static_cast<int>(i));
                ImGui::EndPopup();
            }
            // Dragged onto another kind's group: its kind changed.
            if (ImGui::BeginDragDropSource()) {
                const int index = static_cast<int>(i);
                ImGui::SetDragDropPayload("FCG_DATABASE", &index, sizeof index);
                ImGui::TextUnformatted(entries[i].name.c_str());
                ImGui::EndDragDropSource();
            }
        }
        ImGui::SetCursorPos(ImVec2(start.x + px(6), start.y + px(3)));
        ImGui::TextUnformatted(entries[i].name.c_str());
        ImGui::SetCursorPosX(start.x + px(6));
        if (!facts.error.empty()) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s", TR("cannot be opened"));
        } else {
            auto line = trn("{} game", "{} games", static_cast<int>(std::min<uint64_t>(facts.games, 1000000000)),
                            ui::exactCount(facts.games));
            if (entries[i].source)
                line += entries[i].source->kind == study::LinkedSource::Kind::Tournament ? TR(" · tournament")
                                                                                         : TR(" · PGN file");
            if (refreshing) line += TR(" · bringing up to date…");
            if (!entries[i].source && facts.changed) line += " · " + trf("changed {}", ui::dayText(facts.changed));
            ImGui::TextDisabled("%s", line.c_str());
        }
        ImGui::PopID();
    };
    std::string kind_dropped;
    int dropped = -1;
    for (const auto& kind : DATABASE_KINDS) {
        const bool any = std::any_of(entries.begin(), entries.end(),
                                     [&](const DatabaseEntry& e) { return !e.source && e.kind == kind; });
        // A group with no database shows only while one is dragged: somewhere to drop it.
        const bool dragging = ImGui::GetDragDropPayload() && ImGui::GetDragDropPayload()->IsDataType("FCG_DATABASE");
        if (!any && !dragging) continue;
        ImGui::BeginGroup();
        ImGui::Dummy(ImVec2(0, px(4)));
        ImGui::TextDisabled("%s", kindTitle(kind));
        ImGui::Separator();
        for (std::size_t i = 0; i < entries.size(); ++i)
            if (!entries[i].source && entries[i].kind == kind) row(i);
        if (!any) ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing()));
        ImGui::EndGroup();
        if (ImGui::BeginDragDropTarget()) {
            if (const auto* payload = ImGui::AcceptDragDropPayload("FCG_DATABASE")) {
                dropped      = *static_cast<const int*>(payload->Data);
                kind_dropped = std::string(kind);
            }
            ImGui::EndDragDropTarget();
        }
    }
    bool linked_title = false;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (!entries[i].source) continue;
        if (!linked_title) {
            ImGui::Dummy(ImVec2(0, px(6)));
            ImGui::TextDisabled("%s", TR("Read without a copy"));
            ImGui::Separator();
            linked_title = true;
        }
        row(i);
    }
    if (dropped >= 0 && dropped < static_cast<int>(entries.size()) && entries[dropped].kind != kind_dropped) {
        // The scratch database stays the only one of its kind.
        if (kind_dropped == "scratch" || entries[dropped].kind == "scratch") {
            db_shelf_notice_    = TR("The scratch database stays the only one of its kind.");
            db_shelf_notice_at_ = ImGui::GetTime();
        } else {
            s.setKind(static_cast<std::size_t>(dropped), kind_dropped);
            db_shelf_notice_    = trf("“{}” is now under “{}”.", entries[dropped].name, kindTitle(kind_dropped));
            db_shelf_notice_at_ = ImGui::GetTime();
        }
    }
}

// The chosen database's name (renamed in place: F2), its description and its kind.
void App::drawDatabaseHead(std::size_t index) {
    auto& s           = shelf();
    const auto& entry = s.entries()[index];
    const bool typing = ImGui::GetIO().WantTextInput;
    if (!entry.source && !db_renaming_ && !db_describing_ && !typing && ImGui::IsKeyPressed(ImGuiKey_F2, false)) {
        db_renaming_ = true;
        copyName(db_rename_, entry.name);
    }
    if (db_renaming_) {
        ImGui::SetNextItemWidth(std::min(px(420), ImGui::GetContentRegionAvail().x));
        if (!ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
        const bool done = ImGui::InputTextWithHint("##db_rename", TR("The database's name"), db_rename_.data(),
                                                   db_rename_.size(), ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("Enter: its folder renamed too; Esc keeps the name"));
        if (done) {
            try {
                const auto before = entry.folder;
                s.rename(index, db_rename_.data());
                if (s.entries()[index].folder != before) databaseMoved(before, s.entries()[index].folder);
                db_shelf_notice_    = s.entries()[index].folder != before
                                          ? TR("Renamed, its folder too.")
                                          : TR("Renamed; its folder keeps its name (in use, or named so already).");
                db_shelf_notice_at_ = ImGui::GetTime();
            } catch (const std::exception& e) {
                db_message_ = {e.what(), study::StoreErrc::Other};
            }
            db_renaming_    = false;
            db_named_frame_ = ImGui::GetFrameCount();  // its Enter does not open the list
        } else if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            db_renaming_ = false;
        }
    } else {
        ui::pageTitle(entry.name.c_str());
        if (!entry.source) {
            ImGui::SameLine();
            if (ImGui::SmallButton(fmt::format("{} · F2##db_rename_button", TR("Rename")).c_str())) {
                db_renaming_ = true;
                copyName(db_rename_, entry.name);
            }
        }
    }
    if (entry.source) return;
    // Its description: a line of its own, edited in place.
    if (db_describing_) {
        ImGui::SetNextItemWidth(-1);
        if (!ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
        const bool done = ImGui::InputTextWithHint("##db_description", TR("What the database holds, in a line"),
                                                   db_description_.data(), db_description_.size(),
                                                   ImGuiInputTextFlags_EnterReturnsTrue);
        if (done) {
            s.setDescription(index, db_description_.data());
            db_describing_  = false;
            db_named_frame_ = ImGui::GetFrameCount();
        } else if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            db_describing_ = false;
        }
    } else {
        ImGui::PushTextWrapPos();
        if (entry.description.empty())
            ImGui::TextDisabled("%s", TR("No description."));
        else
            ImGui::TextUnformatted(entry.description.c_str());
        ImGui::PopTextWrapPos();
        ImGui::SameLine();
        if (ImGui::SmallButton(entry.description.empty() ? TR("Describe it") : TR("Change##db_description"))) {
            db_describing_ = true;
            db_description_.fill(0);
            std::copy_n(entry.description.begin(), std::min(entry.description.size(), db_description_.size() - 1),
                        db_description_.begin());
        }
    }
    // Its kind: the group it is listed in.
    if (entry.kind != "scratch") {
        ImGui::TextDisabled("%s", TR("Kind"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(160));
        if (ImGui::BeginCombo("##db_kind", kindTitle(entry.kind))) {
            for (const auto& kind : DATABASE_KINDS) {
                if (kind == "scratch") continue;
                if (ImGui::Selectable(kindTitle(kind), kind == entry.kind)) s.setKind(index, std::string(kind));
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The group it is listed in; a database dragged onto another group changes it "
                                       "too."));
    }
}

void App::databaseMoved(const fs::path& from, const fs::path& to) {
    const auto a = from.string(), b = to.string();
    if (!twic_loaded_) {
        loadTwic();
        twic_loaded_ = true;
    }
    bool twic = false;
    if (twic_.database == a) {
        twic_.database = b;
        twic           = true;
    }
    if (const auto it = twic_.added.find(a); it != twic_.added.end()) {
        auto issues = std::move(it->second);
        twic_.added.erase(it);
        twic_.added[b] = std::move(issues);
        twic           = true;
    }
    if (twic) saveTwic();
    if (!chesscom_loaded_) {
        loadChesscom();
        chesscom_loaded_ = true;
    }
    bool followed = false;
    for (auto& f : chesscom_followed_)
        if (f.database == a) {
            f.database = b;
            followed   = true;
        }
    if (followed) saveChesscom();
    loadStudiesState();
    bool studies = false;
    for (auto& r : studies_.studies)
        if (r.database == from) {
            r.database = to;
            studies    = true;
        }
    if (studies) saveStudiesState();
    (void)listColumnsOf(a);  // the kept columns read
    if (const auto it = db_list_columns_.find(a); it != db_list_columns_.end()) {
        auto columns = std::move(it->second);
        db_list_columns_.erase(it);
        db_list_columns_[b] = std::move(columns);
        saveListColumns();
    }
    if (board_origin_ && board_origin_->folder == from) board_origin_->folder = to;
    // Its texts went with it (#163): what names them follows.
    if (introHidden(from)) {
        setIntroHidden(from, false);
        setIntroHidden(to, true);
    }
    if (db_texts_ && db_texts_->folder == from) db_texts_.reset();
    if (db_reader_ && db_reader_->folder == from) db_reader_->folder = to;
    if (db_editor_ && db_editor_->folder == from) db_editor_->folder = to;
    if (db_text_removed_ && db_text_removed_->folder == from) db_text_removed_->folder = to;
}

// Its deletion, previewed in place (Del); the trash refusing, a second confirmation before it is deleted for good.
void App::drawDatabaseDelete(std::size_t index) {
    auto& s = shelf();
    if (db_trash_refused_) {
        // The database is listed again: found by its folder.
        std::optional<std::size_t> at;
        for (std::size_t i = 0; i < s.entries().size(); ++i)
            if (s.entries()[i].folder == db_trash_refused_->entry.folder) at = i;
        if (!at) {
            db_trash_refused_.reset();
            return;
        }
        ui::beginCard("db_trash_refused");
        ImGui::PushTextWrapPos();
        ImGui::TextColored(
            ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
            trf("The system's trash refused “{}”: {}", db_trash_refused_->entry.name, db_trash_refused_->why).c_str());
        ImGui::TextUnformatted(
            TR("It is still in the list, nothing lost. Deleted for good, its files leave the disk "
               "and cannot be brought back."));
        ImGui::PopTextWrapPos();
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(ui::BAD));
        const bool go = ImGui::Button(TR("Delete for good"));
        ImGui::PopStyleColor();
        ImGui::SameLine();
        const bool keep = ImGui::Button(fmt::format("{} · {}", TR("Keep it"), TR("Esc")).c_str()) ||
                          ImGui::IsKeyPressed(ImGuiKey_Escape);
        ui::endCard();
        if (go) {
            std::string error;
            const auto name = db_trash_refused_->entry.name;
            if (s.deleteForGood(*at, error)) {
                db_shelf_notice_ = trf("“{}” is deleted.", name);
            } else {
                db_message_ = {trf("“{}” could not be deleted: {}", name, error), study::StoreErrc::Other};
            }
            db_shelf_notice_at_ = ImGui::GetTime();
            db_selected_        = std::min<int>(db_selected_, static_cast<int>(s.entries().size()) - 1);
            db_trash_refused_.reset();
        } else if (keep) {
            db_trash_refused_.reset();
        }
        ImGui::Dummy(ImVec2(0, px(6)));
        return;
    }
    if (!db_deleting_) return;
    const auto entry = s.entries()[index];
    const auto facts = s.facts(index);
    ui::beginCard("db_delete");
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(trf("Delete “{}”?", entry.name).c_str());
    ImGui::TextDisabled(
        "%s", trn("Its {} game and its {} go to the system's trash, from where you can bring it back; it leaves the "
                  "list, and its versions are removed. Games copied into other databases stay there.",
                  "Its {} games and its {} go to the system's trash, from where you can bring it back; it leaves the "
                  "list, and its versions are removed. Games copied into other databases stay there.",
                  static_cast<int>(std::min<uint64_t>(facts.games, 1000000000)), ui::exactCount(facts.games),
                  formatBytes(facts.bytes))
                  .c_str());
    ImGui::TextDisabled("%s", TR("If the trash refuses (a network drive, a USB stick), you are told, and the database "
                                 "is deleted for good only after a second confirmation."));
    ImGui::PopTextWrapPos();
    const bool busy = (s.import() && s.import()->index == index) || !db_folder_job_.idle();
    ImGui::BeginDisabled(busy);
    const bool go = ImGui::Button(fmt::format("{} · {}", TR("Move to the trash"), TR("Enter")).c_str()) ||
                    (!busy && ImGui::IsKeyPressed(ImGuiKey_Enter, false));
    ImGui::EndDisabled();
    if (busy && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", TR("An import or a backup uses it: once it has ended."));
    ImGui::SameLine();
    const bool cancel =
        ImGui::Button(fmt::format("{} · {}", TR("Cancel"), TR("Esc")).c_str()) || ImGui::IsKeyPressed(ImGuiKey_Escape);
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(6)));
    if (go) {
        db_deleting_ = false;
        std::string why;
        if (s.trash(index, why)) {
            db_shelf_notice_ =
                trf("“{}” is in the system's trash: bring it back from there, then list it again "
                    "with Add a database….",
                    entry.name);
        } else {
            db_trash_refused_ = TrashRefused{entry, why};
        }
        db_shelf_notice_at_ = ImGui::GetTime();
        db_selected_    = std::clamp<int>(db_selected_, 0, std::max<int>(0, static_cast<int>(s.entries().size()) - 1));
        db_named_frame_ = ImGui::GetFrameCount();
    } else if (cancel) {
        db_deleting_ = false;
    }
}

// Its versions and its backup.
void App::drawDatabaseVersions(std::size_t index) {
    auto& s = shelf();
    if (s.entries()[index].source) return;
    ImGui::Dummy(ImVec2(0, px(10)));
    ImGui::TextUnformatted(TR("Backups and versions"));
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", TR("Kept in the profile: a version before each big change (an import, a compaction, "
                                 "headers changed over more than 1,000 games), the last three."));
    ImGui::PopTextWrapPos();
    const auto versions = s.versions(index);
    if (versions.empty()) {
        ImGui::TextDisabled(
            "%s", s.noLinks(index) ? TR("No version: its disk is not the profile's, where a version would be a whole "
                                        "copy. Back up… writes one.")
                                   : TR("No version yet: one is made before the next big change."));
    }
    if (!versions.empty() && ImGui::BeginTable("##db_versions", 3, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("what", ImGuiTableColumnFlags_WidthStretch);
        for (const auto& v : versions) {
            ImGui::PushID(v.folder.string().c_str());
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(versionText(v).c_str());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s",
                                trn("{} game", "{} games", static_cast<int>(std::min<uint64_t>(v.games, 1000000000)),
                                    ui::exactCount(v.games))
                                    .c_str());
            ImGui::TableNextColumn();
            if (ImGui::SmallButton(TR("Restore as a new database"))) {
                try {
                    const auto name  = trf("{} ({})", s.entries()[index].name, dateOf(v.at));
                    db_selected_     = static_cast<int>(s.restoreVersion(v, name));
                    db_shelf_notice_ = trf("“{}” is listed, the database itself untouched.", name);
                } catch (const std::exception& e) {
                    db_message_ = {e.what(), study::StoreErrc::Other};
                }
                db_shelf_notice_at_ = ImGui::GetTime();
                ImGui::PopID();
                break;  // the list changed
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    bool daily = s.dailyVersions();
    if (ImGui::Checkbox(TR("Also a version each day the database changes (the last seven days)"), &daily))
        s.setDailyVersions(daily);
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", TR("Back up… writes the database in one file (.zip), opened again elsewhere with Add a "
                                 "database…; restoring never touches the original database."));
    ImGui::PopTextWrapPos();
}

void App::askBackup(std::size_t index) {
    const auto& entries = shelf().entries();
    if (index >= entries.size() || entries[index].source || !db_folder_job_.idle()) return;
    char day[16]{};
    const auto now = std::time(nullptr);
    std::strftime(day, sizeof day, "%Y-%m-%d", std::localtime(&now));
    dialogs_.saveFile(
        [this, folder = entries[index].folder](const std::string& path) {
            auto zip = fs::path(path);
            if (zip.extension() != ".zip") zip += ".zip";
            const auto& all = shelf().entries();
            for (std::size_t i = 0; i < all.size(); ++i)
                if (all[i].folder == folder) startBackup(i, zip);
        },
        {{"Backup", "zip"}}, fmt::format("{} {}.zip", entries[index].name, day));
}

void App::startBackup(std::size_t index, const fs::path& zip) {
    auto& s = shelf();
    if (!db_folder_job_.idle() || index >= s.entries().size() || s.entries()[index].source) return;
    const auto folder = s.entries()[index].folder;
    // The database as it is now, its files linked aside: a commit meanwhile changes nothing in what is written.
    const auto still = storage_.root() / "versions" / fmt::format(".backup-{}", std::time(nullptr));
    std::error_code ec;
    fs::create_directories(still.parent_path(), ec);
    const auto linked = study::linkFolder(folder, still, false);
    const auto from   = linked.error.empty() ? still : folder;
    auto& state       = db_folder_job_.start([from, still, zip](TaskState<FolderJobState>& job) {
        study::enterBackground();
        auto out = study::zipFolder(from, zip, job, job.cancel);
        study::removeFolder(still);
        return out;
    });
    state.from        = folder;
    state.to          = zip;
    state.name        = s.entries()[index].name;
}

void App::startRestore(const fs::path& zip) {
    auto& s = shelf();
    if (!db_folder_job_.idle()) {
        db_shelf_notice_    = TR("A backup is being written or read: once it has ended.");
        db_shelf_notice_at_ = ImGui::GetTime();
        return;
    }
    const auto [name, folder] = s.freeName(zip.stem().string());
    auto& state               = db_folder_job_.start([zip, folder](TaskState<FolderJobState>& job) {
        study::enterBackground();
        return study::unzipFolder(zip, folder, job, job.cancel);
    });
    state.from                = zip;
    state.to                  = folder;
    state.name                = name;
    state.restore             = true;
    page_                     = Page::Databases;
    db_list_                  = false;
}

void App::pollFolderJob() {
    if (!db_folder_job_.ready()) return;
    const auto& state  = db_folder_job_.state();
    const auto to      = state.to;
    const auto name    = state.name;
    const bool restore = state.restore;
    const auto done    = db_folder_job_.take();
    if (done.cancelled) {
        db_shelf_notice_ = restore ? TR("The restore is cancelled: nothing kept.") : TR("The backup is cancelled.");
    } else if (!done.error.empty()) {
        db_message_ = {restore ? trf("The backup could not be read: {}", done.error)
                               : trf("“{}” could not be backed up: {}", name, done.error),
                       study::StoreErrc::Other};
    } else if (restore) {
        try {
            db_selected_     = static_cast<int>(shelf().addNamed(to, name));
            db_shelf_notice_ = trf("“{}” is restored from its backup, as a new database.", name);
        } catch (const std::exception& e) {
            db_message_ = {e.what(), study::StoreErrc::Other};
        }
    } else {
        db_shelf_notice_ = trf("“{}” is backed up: {} ({}).", name, to.filename().string(), formatBytes(done.bytes));
    }
    db_shelf_notice_at_ = ImGui::GetTime();
}

void App::drawFolderJob() {
    if (db_folder_job_.idle()) return;
    const auto& job  = db_folder_job_.state();
    const auto total = std::max<uint64_t>(job.total.load(), 1);
    ui::beginCard("db_folder_job");
    ImGui::TextUnformatted((job.restore ? trf("Restoring “{}” from {}", job.name, job.from.filename().string())
                                        : trf("Backing up “{}” to {}", job.name, job.to.filename().string()))
                               .c_str());
    ImGui::ProgressBar(static_cast<float>(job.done.load()) / static_cast<float>(total), ImVec2(-1, 0));
    if (ImGui::Button(TR("Cancel"))) db_folder_job_.cancel();
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(6)));
}

// "Add a database…": a database's folder, or a backup's .zip restored as a new database.
void App::drawAddDatabaseMenu() {
    if (!ImGui::BeginPopup("##db_add_menu")) return;
    if (ImGui::MenuItem(TR("A database folder (.fcgdb)…"))) {
        dialogs_.openFolder([this](const std::string& path) {
            try {
                db_selected_ = static_cast<int>(shelf().add(fs::path(path)));
            } catch (const std::exception& e) {
                db_message_ = {e.what(), study::errorCode(e)};
            }
        });
    }
    if (ImGui::MenuItem(TR("A backup (.zip)…")))
        dialogs_.openFile([this](const std::string& path) { startRestore(fs::path(path)); }, {{"Backup", "zip"}});
    ImGui::EndPopup();
}

void App::startFindDatabases(const fs::path& wanted) {
    const auto root = wanted.empty() ? homeFolder() : wanted;
    db_finding_     = true;
    db_found_.reset();
    const auto profile = storage_.root();
    auto& state        = db_find_job_.start([root, profile](TaskState<FindState>& job) {
        study::enterBackground();
        const auto started = std::chrono::steady_clock::now();
        FindResult out;
        std::error_code ec;
        fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
        for (; !ec && it != end && !job.cancel; it.increment(ec)) {
            if (!it->is_directory(ec)) continue;
            job.folders.fetch_add(1);
            const auto name = it->path().filename().string();
            // Hidden folders and the profile's own (its versions, its caches) passed over.
            if ((!name.empty() && name[0] == '.') || it->path() == profile) {
                it.disable_recursion_pending();
                continue;
            }
            if (it->path().extension() == ".fcgdb") {
                it.disable_recursion_pending();
                if (!fs::is_regular_file(it->path() / "manifest.json", ec)) continue;
                FoundDatabase f;
                f.folder = it->path();
                for (fs::recursive_directory_iterator in(it->path(), ec), stop; !ec && in != stop; in.increment(ec))
                    if (in->is_regular_file(ec)) f.bytes += in->file_size(ec);
                out.found.push_back(std::move(f));
            }
        }
        out.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        return out;
    });
    state.root         = root;
}

void App::drawFindDatabases() {
    if (!db_finding_) return;
    auto& s = shelf();
    if (db_find_job_.ready()) {
        db_found_ = db_find_job_.take();
        for (auto& f : db_found_->found) {
            std::error_code ec;
            for (const auto& e : s.entries())
                if (!e.source && fs::equivalent(e.folder, f.folder, ec)) f.listed = true;
            f.chosen = !f.listed;
        }
    }
    const auto& job = db_find_job_.state();
    ui::beginCard("db_find");
    std::error_code same;
    ImGui::TextUnformatted((fs::equivalent(job.root, homeFolder(), same)
                                ? std::string(TR("The databases found in your personal folder"))
                                : trf("The databases found in {}", job.root.string()))
                               .c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Another folder…")))
        dialogs_.openFolder([this](const std::string& path) { startFindDatabases(fs::path(path)); });
    if (!db_found_) {
        ImGui::TextDisabled("%s", trf("{} folders read, in the background · its subfolders included",
                                      ui::exactCount(job.folders.load()))
                                      .c_str());
        if (ImGui::SmallButton(TR("Stop"))) db_find_job_.cancel();
    } else {
        ImGui::TextDisabled("%s", trf("{} folders read in {} s, in the background · its subfolders included",
                                      ui::exactCount(job.folders.load()), static_cast<int>(db_found_->seconds + 0.5))
                                      .c_str());
        if (db_found_->found.empty()) ImGui::TextUnformatted(TR("No database in this folder."));
        int chosen = 0;
        for (std::size_t i = 0; i < db_found_->found.size(); ++i) {
            auto& f = db_found_->found[i];
            ImGui::PushID(static_cast<int>(i));
            ImGui::BeginDisabled(f.listed);
            ImGui::Checkbox("##found", &f.chosen);
            ImGui::EndDisabled();
            ImGui::SameLine();
            std::error_code ec;
            const auto rel = fs::relative(f.folder, job.root, ec);
            ImGui::TextUnformatted((ec || rel.empty() ? f.folder : rel).string().c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("%s", formatBytes(f.bytes).c_str());
            if (f.listed) {
                ImGui::SameLine();
                ImGui::TextDisabled("%s", TR("in the list already"));
            }
            chosen += f.chosen && !f.listed ? 1 : 0;
            ImGui::PopID();
        }
        ImGui::BeginDisabled(chosen == 0);
        const auto label = chosen == 0 ? std::string(TR("Nothing chosen"))
                                       : trn("Add the {} chosen", "Add the {} chosen", chosen, chosen);
        if (ImGui::Button(label.c_str())) {
            int added = 0;
            for (const auto& f : db_found_->found) {
                if (!f.chosen || f.listed) continue;
                try {
                    db_selected_ = static_cast<int>(s.add(f.folder));
                    ++added;
                } catch (const std::exception& e) {
                    db_message_ = {e.what(), study::errorCode(e)};
                }
            }
            db_shelf_notice_    = trn("{} database added to the list, read where it is.",
                                      "{} databases added to the list, read where they are.", added, added);
            db_shelf_notice_at_ = ImGui::GetTime();
            db_finding_         = false;
        }
        ImGui::EndDisabled();
    }
    ImGui::SameLine();
    if (ImGui::Button(fmt::format("{} · {}", TR("Close"), TR("Esc")).c_str()) ||
        (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape))) {
        db_find_job_.cancel();
        db_finding_ = false;
    }
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(6)));
}

}  // namespace fcg
