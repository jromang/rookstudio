// The themes of a database's games (#162, mockup M32, Main): the list's seventh tab (Alt+7). The themes the program
// finds in the games, without an engine, in the background on the cores the machine leaves, kept beside the database
// and shown as they come; a theme chosen, its games, their share and how the side that had it did, and its rule; the
// user's own tree of themes kept in the database, games filed in it by hand (Ctrl+T, in the list and on the Board) or
// found by a kept search it follows.

#include <algorithm>
#include <chrono>
#include <cmath>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <study/background.hpp>
#include <study/themes.hpp>

#include "app.hpp"
#include "console.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "theme_labels.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

std::string percent(double share) {
    if (share > 0 && share < 0.001) return "< 0.1 %";
    return fmt::format("{:.1f} %", 100.0 * share);
}

// "+512 =401 −397, 54.4 %".
std::string scoreText(const study::ThemeScore& s) {
    return fmt::format("+{} ={} −{}, {}", ui::exactCount(s.wins), ui::exactCount(s.draws), ui::exactCount(s.losses),
                       percent(s.score()));
}

// What a theme that follows a kept search was found for: the database's games, and those whose themes it kept (the
// search may ask for one): found again once either changed.
uint64_t ruleKey(const study::Snapshot& snapshot) {
    return snapshot.games() + (static_cast<uint64_t>(snapshot.foundThemes()->games.size()) << 32);
}

// Whether games may have no themes kept, read at once: games past those kept, other rules, games replaced or put back
// since (a game not looked at by a run cancelled waits for "Look at the others").
bool themesMayBeMissing(const study::Snapshot& snapshot) {
    const auto& found = *snapshot.foundThemes();
    const auto& now   = snapshot.replacedVersions();
    return found.rules != study::THEME_RULES || found.games.size() < snapshot.games() ||
           found.versions.size() != now.size() ||
           !std::equal(
               now.begin(), now.end(), found.versions.begin(),
               [](const study::Snapshot::Version& a, const study::ThemeVersion& b) {
                   return a.id == b.id && a.segment == b.segment && a.local == b.local;
               });
}

std::size_t indexOfFolder(DatabaseShelf& s, const std::filesystem::path& folder) {
    for (std::size_t i = 0; i < s.entries().size(); ++i)
        if (s.entries()[i].folder == folder) return i;
    return s.entries().size();
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The finding, in the background

void App::findThemes(std::size_t index) {
    auto& s = shelf();
    if (index >= s.entries().size()) return;
    const auto folder = s.entries()[index].folder;
    if (themes_run_) {
        if (themes_run_->folder != folder &&
            std::find(themes_wanted_.begin(), themes_wanted_.end(), folder) == themes_wanted_.end())
            themes_wanted_.push_back(folder);
        return;
    }
    const auto db = s.open(index);
    if (!db) return;
    const auto snapshot = db->snapshot();
    if (snapshot->games() == 0) return;
    // The cores the others leave: the tournaments, the Board and the bot first, then the searches of novelties.
    const int threads = std::max(1, freeCores() - noveltyThreads());
    auto run          = std::make_unique<ThemesRun>();
    run->folder       = folder;
    run->name         = s.entries()[index].name;
    // Kept beside the database once found (a database another program writes keeps them for this session only).
    run->finder = std::make_shared<study::ThemeFinder>(snapshot, threads, [db](study::FoundThemes found) {
        if (!db->readOnly()) db->setFoundThemes(std::move(found));
    });
    if (std::exchange(themes_pause_start_, false)) run->finder->setPaused(true);  // --focus databases-themes=paused
    themes_run_ = std::move(run);
}

const App::ThemesShown* App::themesShown(const std::filesystem::path& folder) const {
    return themes_shown_ && themes_shown_->folder == folder ? &*themes_shown_ : nullptr;
}

std::vector<uint32_t> App::ownThemeIds() const {
    std::vector<uint32_t> ids;
    if (!shelf_ || db_selected_ < 0 || static_cast<std::size_t>(db_selected_) >= shelf_->entries().size()) return ids;
    if (db_view_ && db_view_->snapshot)
        for (const auto& t : db_view_->snapshot->ownThemes()->themes) ids.push_back(t.id);
    std::sort(ids.begin(), ids.end());
    return ids;
}

void App::pollThemes() {
    if (!shelf_) return;
    auto& s = *shelf_;
    // The run that ended: what it found committed by its last thread; the next database's then.
    if (themes_run_ && themes_run_->finder->done()) {
        const auto& f = *themes_run_->finder;
        if (const auto error = f.error()) {
            themes_said_ = trf("The themes of “{}” could not be kept: {}.", themes_run_->name, storeErrorText(error));
            Console::instance().add(themes_said_, true);
        } else if (f.looked() > 0) {
            const double sec = f.seconds();
            themes_said_ =
                trn("{} game looked at in {}.", "{} games looked at in {}.", f.looked(), ui::exactCount(f.looked()),
                    sec < 10 ? fmt::format("{:.1f} s", sec) : ui::formatDuration(sec));
            if (f.cancelled()) themes_said_ += " " + std::string(TR("Cancelled: what was found is kept."));
            Console::instance().add(trf("Themes of “{}”: {}", themes_run_->name, themes_said_));
        }
        themes_run_.reset();
    }
    while (!themes_run_ && !themes_wanted_.empty()) {
        const auto folder = themes_wanted_.front();
        themes_wanted_.erase(themes_wanted_.begin());
        if (const auto i = indexOfFolder(s, folder); i < s.entries().size()) findThemes(i);
    }
    // An import's new games, into a database whose themes were found: found too once it ended.
    if (const auto* import = s.import()) {
        if (import->index < s.entries().size()) themes_import_ = s.entries()[import->index].folder;
    } else if (!themes_import_.empty()) {
        const auto folder = std::exchange(themes_import_, {});
        if (const auto i = indexOfFolder(s, folder); i < s.entries().size())
            if (const auto db = s.open(i); db && !db->snapshot()->foundThemes()->empty()) findThemes(i);
    }
    // What the tab shows, made in the background.
    if (themes_made_job_.ready()) {
        const auto& st = themes_made_job_.state();
        try {
            ThemesShown shown;
            shown.folder                    = st.folder;
            shown.generation                = st.generation;
            shown.looked                    = st.looked;
            static_cast<ThemesMade&>(shown) = themes_made_job_.take();
            if (shown.words) themes_shown_ = std::move(shown);
        } catch (const std::exception& e) {
            themes_said_ = trf("The themes could not be read: {}.", storeErrorText(e));
        }
    }
    // The games of the user's themes that follow a kept search, found again once the database has new games.
    if (themes_rule_job_.ready()) {
        const auto& job = themes_rule_job_.state();
        const RuleState st{job.folder, job.id, job.games};
        try {
            auto found = themes_rule_job_.take();
            if (const auto i = indexOfFolder(s, st.folder); i < s.entries().size())
                if (const auto db = s.open(i); db && !db->readOnly()) {
                    auto own = *db->snapshot()->ownThemes();
                    if (auto* t = own.find(st.id); t && !t->rule.empty()) {
                        t->found    = std::move(found);
                        t->found_of = st.games;
                        db->setOwnThemes(std::move(own));
                    }
                }
        } catch (const std::exception& e) {
            Console::instance().add(trf("A theme's kept search could not be run: {}", storeErrorText(e)), true);
        }
    }
    // (Not while the database's themes are found: a kept search may ask for one.)
    if (themes_rule_job_.idle() && db_list_ && db_selected_ >= 0 &&
        static_cast<std::size_t>(db_selected_) < s.entries().size() && !s.import() &&
        !(themes_run_ && themes_run_->folder == s.entries()[static_cast<std::size_t>(db_selected_)].folder)) {
        const auto index = static_cast<std::size_t>(db_selected_);
        if (const auto db = s.open(index); db && !db->readOnly()) {
            const auto snapshot = db->snapshot();
            const auto key      = ruleKey(*snapshot);
            for (const auto& t : snapshot->ownThemes()->themes) {
                if (t.rule.empty() || t.found_of == key) continue;
                SearchFields fields;
                try {
                    fields = keptSearchFrom(nlohmann::json::parse(t.rule)).fields;
                } catch (const std::exception&) {
                    continue;
                }
                auto& st  = themes_rule_job_.start([snapshot, fields](TaskState<RuleState>& job) {
                    study::enterBackground();
                    return keptSearchGames(snapshot, fields, job.cancel);
                });
                st.folder = s.entries()[index].folder;
                st.id     = t.id;
                st.games  = key;
                break;
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The user's themes

bool App::changeOwnThemes(std::size_t index, const std::function<bool(study::OwnThemes&)>& change, std::string what) {
    auto& s       = shelf();
    const auto db = index < s.entries().size() ? s.open(index) : nullptr;
    if (!db) return false;
    if (db->readOnly() || s.entries()[index].source) {
        sayListChange(trf("“{}” is not written here: its themes stay as they are.", s.entries()[index].name));
        return false;
    }
    const auto before = *db->snapshot()->ownThemes();
    auto after        = before;
    if (!change(after)) return false;
    try {
        db->setOwnThemes(after);
    } catch (const std::exception& e) {
        sayListChange(trf("Not done: {}. The themes stay as they were.", storeErrorText(e)));
        return false;
    }
    sayListChange(what);
    themes_undo_    = ThemesUndo{s.entries()[index].folder, before, std::move(what)};
    themes_undo_at_ = db_notice_at_;
    return true;
}

void App::undoOwnThemes() {
    if (!themes_undo_) return;
    auto undo = std::move(*themes_undo_);
    themes_undo_.reset();
    auto& s = shelf();
    if (const auto i = indexOfFolder(s, undo.folder); i < s.entries().size())
        if (const auto db = s.open(i)) {
            try {
                db->setOwnThemes(undo.before);
                sayListChange(trf("Undone: {}", undo.what));
            } catch (const std::exception& e) {
                sayListChange(trf("Not undone: {}.", storeErrorText(e)));
            }
        }
}

void App::openFileTheme(std::size_t index, std::vector<study::GameId> ids) {
    auto& s = shelf();
    if (index >= s.entries().size() || ids.empty()) return;
    if (s.entries()[index].source) {
        sayListChange(
            trf("“{}” is not written here: its games are filed in a database of yours.", s.entries()[index].name));
        return;
    }
    FileTheme f;
    f.folder    = s.entries()[index].folder;
    f.ids       = std::move(ids);
    file_theme_ = std::move(f);
}

bool App::drawFileTheme() {
    if (!file_theme_) return false;
    auto& s          = shelf();
    const auto index = indexOfFolder(s, file_theme_->folder);
    const auto db    = index < s.entries().size() ? s.open(index) : nullptr;
    if (!db) {
        file_theme_.reset();
        return false;
    }
    auto& f = *file_theme_;
    if (!f.opened) {
        ImGui::OpenPopup("##file_theme");
        f.opened = true;
    }
    // In the middle of the window, whichever opened it, the mouse or a key (a popup opened by a key goes to the
    // keyboard's place, wherever that was).
    const auto* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(
        ImVec2(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f, viewport->WorkPos.y + viewport->WorkSize.y * 0.35f),
        ImGuiCond_Appearing, ImVec2(0.5f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(px(420), 0));
    if (!ImGui::BeginPopup("##file_theme")) {
        file_theme_.reset();
        return false;
    }
    bool done       = false;
    const auto& own = *db->snapshot()->ownThemes();
    ImGui::TextUnformatted(
        trn("File {} game in a theme", "File {} games in a theme", f.ids.size(), ui::exactCount(f.ids.size())).c_str());
    if (std::exchange(f.focus, false)) ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##file_theme_text", TR("A theme of yours, or a new one's name"), f.text.data(),
                             f.text.size());
    ui::topic(guide::topics::YourThemes);
    const std::string typed = study::foldText(f.text.data());
    std::vector<uint32_t> rows;
    for (const auto& t : own.themes)
        if (typed.empty() || study::foldText(own.path(t.id)).find(typed) != std::string::npos) rows.push_back(t.id);
    const bool fresh = rows.empty() && f.text[0];
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow) && !rows.empty())
        f.row = std::min(f.row + 1, static_cast<int>(rows.size()) - 1);
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && f.row > 0) --f.row;
    f.row       = std::clamp(f.row, 0, std::max(0, static_cast<int>(rows.size()) - 1));
    uint32_t to = 0;
    for (int r = 0; r < static_cast<int>(rows.size()) && r < 12; ++r) {
        const auto& path = own.path(rows[static_cast<std::size_t>(r)]);
        if (ImGui::Selectable(fmt::format("{}##ft{}", path, r).c_str(), r == f.row))
            to = rows[static_cast<std::size_t>(r)];
    }
    if (fresh) ImGui::TextDisabled("%s", trf("Enter: a new theme “{}”", f.text.data()).c_str());
    if (own.empty() && !fresh) ImGui::TextDisabled("%s", TR("No theme of yours yet: type its name, Enter makes it."));
    const bool enter = ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
    if (enter && !rows.empty()) to = rows[static_cast<std::size_t>(f.row)];
    ImGui::TextDisabled("%s", TR("↑↓ choose · Enter files · Escape leaves"));
    ui::topic(guide::topics::YourThemes);
    if (to != 0 || (enter && fresh)) {
        const auto ids  = f.ids;
        const auto name = std::string(f.text.data());
        uint32_t id     = to;
        const auto what = [&](const study::OwnThemes& tree) {
            return trn("{} game filed in “{}”", "{} games filed in “{}”", ids.size(), ui::exactCount(ids.size()),
                       tree.path(id));
        };
        changeOwnThemes(
            index,
            [&](study::OwnThemes& tree) {
                if (id == 0) id = tree.add(name);
                tree.file(id, ids);
                return true;
            },
            id ? what(own)
               : trn("{} game filed in “{}”", "{} games filed in “{}”", ids.size(), ui::exactCount(ids.size()), name));
        if (page_ == Page::Board) boardToast(db_notice_);
        ImGui::CloseCurrentPopup();
        file_theme_.reset();
        done = true;
    } else if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        ImGui::CloseCurrentPopup();
        file_theme_.reset();
        done = true;
    }
    ImGui::EndPopup();
    // This frame's Enter or Escape was the box's: nothing after it takes it (the list would open a game, the Board
    // write a comment, a corner notice answer it).
    if (done) {
        const auto owner = ImGui::GetID("##file_theme_done");
        for (const auto key : {ImGuiKey_Enter, ImGuiKey_KeypadEnter, ImGuiKey_Escape})
            ImGui::SetKeyOwner(key, owner, ImGuiInputFlags_LockUntilRelease);
    }
    return done;
}

// ---------------------------------------------------------------------------------------------------------------------
// The tab

void App::drawThemesTab(std::size_t index) {
    auto& s       = shelf();
    const auto db = s.open(index);
    if (!db) return;
    const auto snapshot = db->snapshot();
    const auto folder   = s.entries()[index].folder;
    const ui::TopicRegion topic(guide::topics::GameThemes);
    const bool naming = themes_naming_ != ThemeNaming::None;
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape, false) && keyboard::available() && !naming &&
                        themes_removing_ == 0 && !file_theme_;
    if (ui::iconButton("themes_back", ui::Icon::Back, TR("Databases")) || escape) {
        db_list_ = false;
        return;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("›");
    ImGui::SameLine();
    ImGui::TextUnformatted(s.entries()[index].name.c_str());
    ImGui::SameLine();
    const auto games = snapshot->games() - snapshot->deletedCount();
    ImGui::TextDisabled("%s", trn("{} game", "{} games", games, ui::exactCount(games)).c_str());
    ImGui::SameLine(0, px(14));
    if (drawListSwitch()) return;
    ImGui::SameLine(0, px(12));
    ui::guideLink("themes_help", guide::topics::GameThemes);

    // The first time the tab shows a database, its games not looked at yet found; once it changed, those added or
    // replaced, or all of them under new rules.
    const auto key = fmt::format("{}|{}", folder.string(), snapshot->generation());
    if (themes_opened_ != key) {
        const bool first = themes_opened_.rfind(folder.string() + "|", 0) != 0;
        themes_opened_   = key;
        if ((!themes_run_ || themes_run_->folder != folder) && (first || themesMayBeMissing(*snapshot)))
            findThemes(index);
    }
    // What is shown, made again in the background: from the run as it goes (a second apart), else from the database.
    const bool running = themes_run_ && themes_run_->folder == folder;
    const auto looked  = running ? themes_run_->finder->looked() : 0;
    const auto* shown  = themesShown(folder);
    const bool stale   = !shown || shown->generation != snapshot->generation() || (running && shown->looked != looked);
    const bool making  = !themes_made_job_.idle() && themes_made_job_.state().folder == folder;
    if (stale && !making && (!running || ImGui::GetTime() - themes_made_at_ > 1.0)) {
        themes_made_at_                            = ImGui::GetTime();
        std::shared_ptr<study::ThemeFinder> finder = running ? themes_run_->finder : nullptr;
        auto& st      = themes_made_job_.start([snapshot, finder](TaskState<ThemesMadeState>& job) {
            study::enterBackground();
            ThemesMade made;
            auto words = finder ? finder->words() : study::validThemes(*snapshot, *snapshot->foundThemes());
            made.stats = study::themeStats(*snapshot, words, &job.cancel);
            made.words = std::make_shared<const std::vector<uint64_t>>(std::move(words));
            for (const auto& t : snapshot->ownThemes()->themes) {
                const auto ids = study::ownThemeGames(*snapshot, t);
                made.own.push_back({t.id, ids.size(), study::whiteScore(*snapshot, ids)});
            }
            return made;
        });
        st.folder     = folder;
        st.generation = snapshot->generation();
        st.looked     = looked;
    }
    drawListNotice();
    if (!shown) {
        ImGui::TextDisabled("%s", TR("Reading the themes…"));
        return;
    }

    // The tree, the theme chosen and what can be done of it, the finding.
    const float tree_w  = std::min(px(330), ImGui::GetContentRegionAvail().x * 0.3f);
    const float right_w = std::min(px(360), ImGui::GetContentRegionAvail().x * 0.28f);
    ImGui::BeginChild("##themes_tree", ImVec2(tree_w, 0), ImGuiChildFlags_Borders);
    drawThemesTree(index, *snapshot);
    ImGui::EndChild();
    ImGui::SameLine(0, px(14));
    ImGui::BeginChild("##themes_chosen", ImVec2(ImGui::GetContentRegionAvail().x - right_w - px(14), 0));
    drawThemeChosen(index, snapshot);
    ImGui::EndChild();
    ImGui::SameLine(0, px(14));
    ImGui::BeginChild("##themes_run", ImVec2(0, 0));
    drawThemesRun(index, *snapshot);
    ImGui::EndChild();
}

void App::drawThemesTree(std::size_t index, const study::Snapshot& snapshot) {
    const auto& shown = *themesShown(shelf().entries()[index].folder);
    const auto& own   = *snapshot.ownThemes();
    // The lines in order, for the keys.
    std::vector<int> lines;
    for (std::size_t t = 0; t < study::THEME_COUNT; ++t) lines.push_back(static_cast<int>(t));
    for (const auto& t : own.themes) lines.push_back(THEMES_OWN + static_cast<int>(t.id));
    if (std::find(lines.begin(), lines.end(), themes_row_) == lines.end()) themes_row_ = 0;
    const bool keys =
        keyboard::available() && themes_naming_ == ThemeNaming::None && themes_removing_ == 0 && !file_theme_;
    if (keys) {
        const auto at = std::find(lines.begin(), lines.end(), themes_row_) - lines.begin();
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow) && at + 1 < static_cast<long>(lines.size()))
            themes_row_ = lines[static_cast<std::size_t>(at + 1)];
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && at > 0) themes_row_ = lines[static_cast<std::size_t>(at - 1)];
    }
    const auto count = [](uint64_t n) {
        const auto text = ui::exactCount(n);
        ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(text.c_str()).x);
        ImGui::TextDisabled("%s", text.c_str());
    };
    ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize());
    ImGui::TextUnformatted(TR("Found by the program"));
    ImGui::PopFont();
    for (std::size_t g = 0; g < study::THEME_GROUP_COUNT; ++g) {
        ImGui::Dummy(ImVec2(0, px(2)));
        ImGui::TextDisabled("%s", themeGroupName(static_cast<study::ThemeGroup>(g)));
        for (std::size_t t = 0; t < study::THEME_COUNT; ++t) {
            const auto theme = static_cast<study::Theme>(t);
            if (study::themeGroup(theme) != static_cast<study::ThemeGroup>(g)) continue;
            const bool on = themes_row_ == static_cast<int>(t);
            ImGui::Indent(px(8));
            if (ImGui::Selectable(fmt::format("{}##theme{}", themeName(theme), t).c_str(), on,
                                  ImGuiSelectableFlags_AllowDoubleClick)) {
                themes_row_ = static_cast<int>(t);
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) themes_open_ = true;
            }
            if (on && keys && (ImGui::IsKeyPressed(ImGuiKey_DownArrow) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)))
                ImGui::SetScrollHereY();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", themeRule(theme));
            ui::topic(guide::topics::GameThemes);
            count(shown.stats.themes[t].games);
            ImGui::Unindent(px(8));
        }
    }

    // The user's own.
    ImGui::Dummy(ImVec2(0, px(8)));
    ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize());
    ImGui::TextUnformatted(TR("Your themes"));
    ImGui::PopFont();
    // Dropped here: to the top.
    if (ImGui::BeginDragDropTarget()) {
        if (const auto* p = ImGui::AcceptDragDropPayload("RS_THEME")) {
            const auto id = *static_cast<const uint32_t*>(p->Data);
            changeOwnThemes(index, [id](study::OwnThemes& t) { return t.move(id, 0); }, TR("Theme moved to the top"));
        }
        ImGui::EndDragDropTarget();
    }
    ui::topic(guide::topics::YourThemes);
    for (const auto& t : own.themes) {
        const int line = THEMES_OWN + static_cast<int>(t.id);
        const bool on  = themes_row_ == line;
        ImGui::Indent(px(8) + px(14) * static_cast<float>(own.depth(t.id)));
        if (themes_naming_ == ThemeNaming::Rename && on) {
            if (std::exchange(themes_name_focus_, false)) ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(-1);
            if (ImGui::InputText("##theme_rename", themes_name_.data(), themes_name_.size(),
                                 ImGuiInputTextFlags_EnterReturnsTrue) &&
                themes_name_[0]) {
                const std::string name = themes_name_.data();
                const auto id          = t.id;
                themes_naming_         = ThemeNaming::None;
                changeOwnThemes(
                    index,
                    [&](study::OwnThemes& tree) {
                        auto* theme = tree.find(id);
                        if (!theme || theme->name == name) return false;
                        theme->name = name;
                        return true;
                    },
                    trf("Theme renamed “{}”", name));
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) themes_naming_ = ThemeNaming::None;
        } else {
            const auto* tally = [&]() -> const OwnTally* {
                for (const auto& o : shown.own)
                    if (o.id == t.id) return &o;
                return nullptr;
            }();
            if (ImGui::Selectable(fmt::format("{}##own{}", t.name, t.id).c_str(), on,
                                  ImGuiSelectableFlags_AllowDoubleClick)) {
                themes_row_ = line;
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) themes_open_ = true;
            }
            if (ImGui::BeginDragDropSource()) {
                ImGui::SetDragDropPayload("RS_THEME", &t.id, sizeof t.id);
                ImGui::TextUnformatted(t.name.c_str());
                ImGui::EndDragDropSource();
            }
            if (ImGui::BeginDragDropTarget()) {
                if (const auto* p = ImGui::AcceptDragDropPayload("RS_THEME")) {
                    const auto id = *static_cast<const uint32_t*>(p->Data);
                    const auto to = t.id;
                    changeOwnThemes(
                        index, [id, to](study::OwnThemes& tree) { return tree.move(id, to); },
                        trf("Theme moved into “{}”", t.name));
                }
                ImGui::EndDragDropTarget();
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", t.rule.empty() ? TR("Filed by hand: Ctrl+T in the list or on the Board. Drag "
                                                            "it onto another theme to put it in there.")
                                                       : trf("Its games: those the kept search “{}” finds, found "
                                                             "again at each import.",
                                                             t.rule_name)
                                                             .c_str());
            ui::topic(guide::topics::YourThemes);
            const auto n    = tally ? tally->games : t.all().size();
            const auto text = t.rule.empty() ? ui::exactCount(n) : trf("{} · rule", ui::exactCount(n));
            ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(text.c_str()).x);
            ImGui::TextDisabled("%s", text.c_str());
        }
        ImGui::Unindent(px(8) + px(14) * static_cast<float>(own.depth(t.id)));
    }
    // A new one, named in place.
    ImGui::Indent(px(8));
    if (themes_naming_ == ThemeNaming::New) {
        if (std::exchange(themes_name_focus_, false)) ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputTextWithHint("##theme_new", TR("Its name · Enter"), themes_name_.data(), themes_name_.size(),
                                     ImGuiInputTextFlags_EnterReturnsTrue) &&
            themes_name_[0]) {
            const std::string name = themes_name_.data();
            const auto parent      = themes_parent_;
            uint32_t made          = 0;
            themes_naming_         = ThemeNaming::None;
            if (changeOwnThemes(
                    index,
                    [&](study::OwnThemes& tree) {
                        made = tree.add(name, parent);
                        return true;
                    },
                    trf("Theme “{}” made: Ctrl+T in the list files games in it", name)))
                themes_row_ = THEMES_OWN + static_cast<int>(made);
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) themes_naming_ = ThemeNaming::None;
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(ui::ACCENT));
        const bool add = ImGui::Selectable(TR("+ New theme… (N)"), false);
        ImGui::PopStyleColor();
        if (add || (keys && keyboard::plain() && ImGui::IsKeyPressed(ImGuiKey_N, false))) {
            themes_naming_     = ThemeNaming::New;
            themes_parent_     = 0;
            themes_name_focus_ = true;
            themes_name_.fill(0);
        }
    }
    ImGui::Unindent(px(8));
    // F2 renames the chosen theme of the user's, Del removes it (shown first), Ctrl+Z undoes.
    if (keys && themes_row_ >= THEMES_OWN) {
        const auto* t = own.find(static_cast<uint32_t>(themes_row_ - THEMES_OWN));
        if (t && ImGui::IsKeyPressed(ImGuiKey_F2, false)) {
            themes_naming_     = ThemeNaming::Rename;
            themes_name_focus_ = true;
            themes_name_.fill(0);
            std::snprintf(themes_name_.data(), themes_name_.size(), "%s", t->name.c_str());
        }
        if (t && ImGui::IsKeyPressed(ImGuiKey_Delete, false)) themes_removing_ = t->id;
    }
    if (keys && !ImGui::GetIO().WantTextInput && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z) && themes_undo_)
        undoOwnThemes();
}

void App::drawThemeChosen(std::size_t index, const std::shared_ptr<const study::Snapshot>& snapshot) {
    const auto& shown = *themesShown(shelf().entries()[index].folder);
    const auto& own   = *snapshot->ownThemes();
    const bool keys   = keyboard::available() && themes_naming_ == ThemeNaming::None && !file_theme_;
    const auto games  = std::max<uint64_t>(shown.stats.games, 1);
    const bool found  = themes_row_ < THEMES_OWN;
    const auto* mine  = found ? nullptr : own.find(static_cast<uint32_t>(themes_row_ - THEMES_OWN));
    if (!found && !mine) return;
    const auto theme      = static_cast<study::Theme>(found ? themes_row_ : 0);
    const OwnTally* tally = nullptr;
    if (mine)
        for (const auto& o : shown.own)
            if (o.id == mine->id) tally = &o;

    ui::beginCard("theme_chosen");
    const std::string title = found ? themeName(theme) : own.path(mine->id);
    ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize() * 1.15f);
    ImGui::TextUnformatted(title.c_str());
    ImGui::PopFont();
    const uint64_t n = found ? shown.stats.themes[static_cast<std::size_t>(theme)].games : tally ? tally->games : 0;
    ImGui::SameLine(0, px(10));
    ImGui::TextDisabled("%s", trf("{} · {} of the database", trn("{} game", "{} games", n, ui::exactCount(n)),
                                  percent(static_cast<double>(n) / static_cast<double>(games)))
                                  .c_str());
    ImGui::PushTextWrapPos();
    const auto base = percent(shown.stats.white.score());
    if (found) {
        const auto& t = shown.stats.themes[static_cast<std::size_t>(theme)];
        if (t.side.games() == 0) {
            ImGui::TextDisabled("%s", TR("No game of the database has it with a result."));
        } else if (study::themeSided(theme)) {
            ImGui::TextUnformatted(trf("The side that had it: {} (the database: {} for White). As White {}, as "
                                       "Black {}.",
                                       scoreText(t.side), base,
                                       t.as_white.games() ? percent(t.as_white.score()) : std::string("—"),
                                       t.as_black.games() ? percent(t.as_black.score()) : std::string("—"))
                                       .c_str());
        } else {
            ImGui::TextUnformatted(
                trf("White in these games: {} (the database: {} for White).", scoreText(t.side), base).c_str());
        }
        ImGui::TextDisabled("%s",
                            trf("What the program looks at: {} No engine: the moves alone.", themeRule(theme)).c_str());
    } else {
        if (tally && tally->white.games())
            ImGui::TextUnformatted(
                trf("White in these games: {} (the database: {} for White).", scoreText(tally->white), base).c_str());
        if (!mine->rule.empty())
            ImGui::TextDisabled(
                "%s", trf("Its games: those the kept search “{}” finds, found again at each import "
                          "({} of them), and those filed by hand ({}).",
                          mine->rule_name, ui::exactCount(mine->found.size()), ui::exactCount(mine->games.size()))
                          .c_str());
        else
            ImGui::TextDisabled("%s", TR("Filed by hand: Ctrl+T in the list (the chosen games) or on the Board (the "
                                         "game shown)."));
    }
    ImGui::PopTextWrapPos();

    // Its games.
    const auto ids = [&] {
        return found ? study::gamesWithTheme(*snapshot, *shown.words, theme) : study::ownThemeGames(*snapshot, *mine);
    };
    const bool none = n == 0;
    ImGui::BeginDisabled(none);
    const bool open = ui::primaryButton(TR("Open these games · Enter")) ||
                      (keys && !none && themes_removing_ == 0 && keyboard::enterPressed()) ||
                      (std::exchange(themes_open_, false) && !none);
    // The buttons go on as many lines as the card's width needs (the guide open beside it narrows it).
    const auto sameLineIfFits = [](const char* label) {
        const auto& style = ImGui::GetStyle();
        const float width = ImGui::CalcTextSize(label, nullptr, true).x + style.FramePadding.x * 2;
        const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + width <= right) ImGui::SameLine();
    };
    sameLineIfFits(TR("Search with this theme · Ctrl+F"));
    const bool search = ImGui::Button(TR("Search with this theme · Ctrl+F")) ||
                        (keys && !none && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_F));
    sameLineIfFits(TR("Tree of these games"));
    const bool tree = ImGui::Button(TR("Tree of these games"));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("The Board's Tree tab on these games: the moves they play from its position, year "
                                   "by year and by rating."));
    ImGui::EndDisabled();
    if (open || tree) {
        db_only_             = ids();
        db_only_said_        = title;
        db_names_tab_        = 0;
        db_tournaments_      = false;
        db_row_              = 0;
        themes_tree_pending_ = tree;
    } else if (search) {
        db_search_.more.theme         = found ? std::string(study::themeKey(theme)) : fmt::format("own:{}", mine->id);
        db_search_.more.theme_outcome = 0;
        db_only_.reset();
        db_names_tab_   = 0;
        db_tournaments_ = false;
        db_search_open_ = true;
        search_tab_     = TabHeaders;
        search_select_  = TabHeaders;
        db_row_         = 0;
    }
    // One of the user's: renamed, moved, removed, a kept search followed.
    if (mine) {
        if (ImGui::SmallButton(TR("Rename · F2"))) {
            themes_naming_     = ThemeNaming::Rename;
            themes_name_focus_ = true;
            themes_name_.fill(0);
            std::snprintf(themes_name_.data(), themes_name_.size(), "%s", mine->name.c_str());
        }
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("A theme inside it"))) {
            themes_naming_     = ThemeNaming::New;
            themes_parent_     = mine->id;
            themes_name_focus_ = true;
            themes_name_.fill(0);
        }
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Follow a kept search…"))) ImGui::OpenPopup("##theme_rule");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Its games become those a search kept in the search panel finds, found again "
                                       "at each import; the games filed by hand stay."));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Remove · Del"))) themes_removing_ = mine->id;
        if (ImGui::BeginPopup("##theme_rule")) {
            if (kept_searches_.empty())
                ImGui::TextDisabled("%s", TR("No search kept yet: keep one in the search panel (Ctrl+F)."));
            for (std::size_t k = 0; k < kept_searches_.size(); ++k) {
                if (!ImGui::Selectable(fmt::format("{}##rule{}", kept_searches_[k].name, k).c_str())) continue;
                const auto id   = mine->id;
                const auto rule = keptSearchJson(kept_searches_[k]).dump();
                const auto name = kept_searches_[k].name;
                changeOwnThemes(
                    index,
                    [&](study::OwnThemes& tree) {
                        auto* t = tree.find(id);
                        if (!t) return false;
                        t->rule      = rule;
                        t->rule_name = name;
                        t->found.clear();
                        t->found_of = 0;  // found at the next frame, in the background
                        return true;
                    },
                    trf("“{}” follows the kept search “{}”", mine->name, name));
            }
            if (!mine->rule.empty() && ImGui::Selectable(TR("Stop following it"))) {
                const auto id = mine->id;
                changeOwnThemes(
                    index,
                    [&](study::OwnThemes& tree) {
                        auto* t = tree.find(id);
                        if (!t) return false;
                        t->rule.clear();
                        t->rule_name.clear();
                        t->found.clear();
                        t->found_of = 0;
                        return true;
                    },
                    trf("“{}” no longer follows a kept search", mine->name));
            }
            ImGui::EndPopup();
        }
        if (!themes_rule_job_.idle() && themes_rule_job_.state().id == mine->id)
            ImGui::TextDisabled("%s", TR("Its kept search runs…"));
    }
    // The removal, shown before it is done.
    if (themes_removing_ != 0) {
        if (const auto* gone = own.find(themes_removing_)) {
            std::size_t inside = 0;
            for (const auto& t : own.themes)
                if (t.id != gone->id && own.path(t.id).rfind(own.path(gone->id) + " › ", 0) == 0) ++inside;
            ImGui::Separator();
            ImGui::PushTextWrapPos();
            ImGui::TextColored(
                ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                (inside ? trn("Remove “{}” and the {} theme in it? ", "Remove “{}” and the {} themes in it? ", inside,
                              gone->name, ui::exactCount(inside))
                        : trf("Remove “{}”? ", gone->name))
                    .c_str());
            ImGui::TextDisabled("%s", TR("Its games stay in the database; Ctrl+Z puts the theme back."));
            ImGui::PopTextWrapPos();
            const bool confirm = ImGui::Button(TR("Remove · Enter")) || keyboard::enterPressed() ||
                                 ImGui::IsKeyPressed(ImGuiKey_Delete, false);
            ImGui::SameLine();
            const bool keep = ImGui::Button(TR("Keep it · Escape")) || ImGui::IsKeyPressed(ImGuiKey_Escape, false);
            if (confirm) {
                const auto id    = gone->id;
                const auto name  = gone->name;
                themes_removing_ = 0;
                if (changeOwnThemes(
                        index, [id](study::OwnThemes& tree) { return tree.remove(id); },
                        trf("Theme “{}” removed, its games kept", name)))
                    themes_row_ = 0;
            } else if (keep) {
                themes_removing_ = 0;
            }
        } else {
            themes_removing_ = 0;
        }
    }
    ui::endCard();

    // The user's own, said.
    ImGui::Dummy(ImVec2(0, px(8)));
    ui::beginCard("themes_yours");
    {
        const ui::TopicRegion yours(guide::topics::YourThemes);
        ImGui::PushTextWrapPos();
        ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize());
        ImGui::TextUnformatted(TR("Your themes: a tree of your own, in the database"));
        ImGui::PopFont();
        ImGui::TextUnformatted(
            TR("A game is filed by hand: Ctrl+T in the list or on the Board, the theme typed (several "
               "chosen games at once). A theme can also follow a kept search: its games are those the "
               "search finds, found again at each import (\"rule\")."));
        ImGui::TextUnformatted(
            TR("Dragging a theme puts it inside another; F2 renames it; Del removes it, its games stay "
               "in the database (shown first, Ctrl+Z)."));
        ImGui::TextDisabled("%s", TR("The marks (model, novelty, to look at…) stay what they are, a column and a "
                                     "criterion; a theme of yours is a folder, and a game can be in several."));
        ImGui::PopTextWrapPos();
    }
    ui::endCard();
}

void App::drawThemesRun(std::size_t index, const study::Snapshot& snapshot) {
    const auto& folder = shelf().entries()[index].folder;
    const auto& shown  = *themesShown(folder);
    ui::beginCard("themes_run");
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize());
    ImGui::TextUnformatted(TR("The games classified"));
    ImGui::PopFont();
    if (themes_run_ && themes_run_->folder == folder) {
        auto& f         = *themes_run_->finder;
        const auto done = f.looked(), total = std::max<uint64_t>(f.total(), 1);
        const double sec = f.seconds();
        ImGui::TextUnformatted(TR("In the background, without an engine, on the cores the machine leaves:"));
        ImGui::ProgressBar(static_cast<float>(done) / static_cast<float>(total), ImVec2(-1, px(8)), "");
        std::string left;
        if (done > 0 && done < total && sec > 0.5)
            left = trf(" · {} left",
                       ui::formatDuration(sec / static_cast<double>(done) * static_cast<double>(total - done)));
        ImGui::TextDisabled("%s", trf("{} / {} games{}", ui::exactCount(done), ui::exactCount(total), left).c_str());
        if (ImGui::SmallButton(f.paused() ? TR("Resume") : TR("Pause"))) f.setPaused(!f.paused());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel##themes"))) f.cancel();
        ImGui::TextDisabled("%s", TR("The themes already found show as they come."));
    } else {
        const auto looked = shown.stats.looked, games = shown.stats.games;
        if (looked >= games)
            ImGui::TextUnformatted(
                trn("Its {} game looked at.", "Its {} games looked at.", games, ui::exactCount(games)).c_str());
        else {
            ImGui::TextUnformatted(
                trf("{} of its {} games looked at.", ui::exactCount(looked), ui::exactCount(games)).c_str());
            if (ImGui::SmallButton(TR("Look at the others"))) findThemes(index);
        }
        if (!themes_said_.empty()) ImGui::TextDisabled("%s", themes_said_.c_str());
    }
    ImGui::TextDisabled("%s", TR("Kept beside the database, as its table of names: nothing is written into the "
                                 "games. An import classifies its new games; a change of the program's rules "
                                 "classifies them all again, in the background."));
    ImGui::PopTextWrapPos();
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(8)));
    ui::beginCard("themes_from");
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize());
    ImGui::TextUnformatted(TR("Where they come from"));
    ImGui::PopFont();
    ImGui::TextDisabled("%s", TR("What the program already knows how to search: the pawn structures and the character "
                                 "of the pawns and bishops, the sacrifices, the commentary's formations, the "
                                 "castlings and the kings, the material of the endgames. Each theme says its rule at "
                                 "the cursor (F1: the guide)."));
    ImGui::PopTextWrapPos();
    ui::endCard();
    (void)snapshot;
}

}  // namespace fcg
