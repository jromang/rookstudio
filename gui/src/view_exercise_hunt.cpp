// Exercises drawn from a database's games (#212, mockup M27, Database; points 20 and 21 of its decisions): the panel
// under the game list (the games, what to look for, where, the engine and its threads of the computer's share, what it
// takes, the collection it fills; Start, in the background · Enter), then the search running there (its progress,
// Pause, Cancel, Solve those already found), its line in Home's In progress, its commands in Ctrl+K. The search
// (exercise_hunt.hpp) runs on the analysis engine's processes, as many as the computer's share leaves once the
// tournaments, the Board, the bot, the analysis projects and the searches of novelties have theirs; it waits while the
// Board analyses and during a live game (R17); stopped when the program closes, it goes on where it was at the next
// start, its state in the profile (exercise-hunt.json), what it found already in its collection.

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <future>
#include <set>

#include <imgui.h>

#include <fmt/include/fmt/format.h>
#include <fmt/include/fmt/ranges.h>

#include "analysis_projects_page.hpp"
#include "app.hpp"
#include "collections_page.hpp"
#include "console.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "mistakes.hpp"
#include "puzzles_page.hpp"
#include "storage.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

std::filesystem::path huntFile(const std::filesystem::path& root) { return root / "exercise-hunt.json"; }

// The key of an exercise's game and position: one found again after a restart is not added twice.
std::string placeOf(const Exercise& e) {
    return e.game ? fmt::format("{}#{}#{}", e.game->folder, e.game->id, e.game->ply) : e.fen;
}

}  // namespace

// ---------------------------------------------------------------------------
// The search kept, running

int App::huntAllowance() const {
    if (!hunt_state_) return 0;
    // The computer's share the others leave: the tournaments, the Board and the bot first (freeCores()), the
    // searches of novelties and the analysis projects then.
    int free = freeCores() - noveltyThreads();
    if (analysis_projects_) free -= analysis_projects_->projects().threadsUsed();
    return std::clamp(free, 0, std::max(1, hunt_state_->threads));
}

bool App::huntWaits() const { return board_.analysing || board_.reviewing(); }

void App::finishHunt() {
    if (!hunt_state_) return;
    auto& st = *hunt_state_;
    flushHunt(true);
    // What it went through, in the log: the counts after each of its filters, its time.
    const auto& n = st.counts;
    Console::instance().add(
        trf("Exercises from “{}”: {} games, {} positions searched; one move decides in {}, {} without the recaptures "
            "nor the forced escapes, {} kept for the confirmation; {} exercises ({} wins, {} saves), {} missed in the "
            "game; {} s of the engine's processes, {} s on the clock",
            st.database, n.games, n.positions, n.decisive, n.filtered, n.kept, n.found, n.wins, n.saves, n.missed,
            static_cast<int64_t>(n.seconds), static_cast<int64_t>(st.running)) +
        (st.confirm_all ? trf("; confirmed: {} decisive, {} without the recaptures nor the forced escapes",
                              n.confirmed_decisive, n.confirmed_filtered)
                        : std::string()));
    const auto* c = puzzles_->collection(st.collection);
    boardToast(trn("The search of “{}” is done: {} exercise.", "The search of “{}” is done: {} exercises.", n.found,
                   st.database, ui::exactCount(n.found)) +
               (c ? " " + trf("They are in the collection “{}”.", c->name) : std::string()));
    if (!options_.scripted) {
        std::error_code ec;
        std::filesystem::remove(huntFile(storage_.root()), ec);
    }
    hunt_state_.reset();
    hunt_said_.clear();
}

void App::pollHunt() {
    if (!hunt_read_) {
        hunt_read_ = true;
        if (const auto j = readJson<nlohmann::json>(huntFile(storage_.root())))
            if (auto state = huntStateOf(*j)) hunt_state_ = std::move(*state);
    }
    if (!hunt_state_) return;
    auto& st         = *hunt_state_;
    const double now = ImGui::GetTime();
    // Fair play (#48): nothing during a live game; the Board's analysis has the machine first.
    const bool hold = liveGameOn() != nullptr || aidsLocked();
    const bool wait = huntWaits();
    if (hunt_) {
        // What the processes went through: into the collection, the place marked done.
        if (!keepHuntResults()) {
            // Deleted while the search filled it: the search stops there.
            hunt_said_.clear();
            boardToast(TR("The collection of the exercises was deleted: their search stopped."));
            cancelHunt();
            return;
        }
        const bool paused = st.paused || hold || wait;
        hunt_->setPaused(paused);
        hunt_->setAllowance(huntAllowance());
        if (!paused && hunt_tick_ > 0) st.running += std::max(0.0, std::min(1.0, now - hunt_tick_));
        hunt_tick_ = now;
        if (hunt_->ended()) {
            const auto error = hunt_->error();
            const bool all   = hunt_->finished();
            (void)keepHuntResults();  // the last ones, taken before its processes all ended
            hunt_.reset();            // they have: nothing waits
            if (all || st.finished()) {
                finishHunt();
                return;
            }
            // An engine that failed: paused, said, resumed by the user once mended.
            st.paused   = true;
            hunt_said_  = error.empty() ? std::string(TR("The engine stopped.")) : error;
            hunt_dirty_ = true;
        }
        flushHunt(false);
        return;
    }
    hunt_tick_ = 0;
    // Every game gone through before the program closed: done now.
    if (st.finished() && !options_.scripted) {
        finishHunt();
        return;
    }
    // Not running: started (at launch, after a pause) when it may.
    if (st.paused || options_.scripted || st.finished() || now - hunt_tried_at_ < 2.0) {
        flushHunt(false);
        return;
    }
    hunt_tried_at_ = now;
    std::shared_ptr<const study::Snapshot> snapshot;
    const auto& entries = shelf().entries();
    for (std::size_t i = 0; i < entries.size(); ++i)
        if (!entries[i].source && entries[i].folder.string() == st.folder)
            if (const auto db = shelf().open(i)) snapshot = db->snapshot();
    if (!snapshot) {
        hunt_said_ =
            trf("Its database, “{}”, is no longer on the Databases page: add it again (Add a database…), or "
                "cancel the search.",
                st.database);
        return;
    }
    const auto* engine = analysisEngine();
    if (!engine) {
        hunt_said_ = TR("The search needs an engine: choose the analysis's engine on the Board page (Analyse).");
        return;
    }
    if (!puzzles_->collection(st.collection)) {
        // Its collection gone while the program was closed: made again, empty, under its name.
        Collection c;
        c.id       = st.collection;
        c.name     = huntCollectionName(st.database, st.filter);
        c.origin   = st.database;
        c.format   = "database";
        c.imported = static_cast<int64_t>(std::time(nullptr));
        c.review   = true;
        puzzles_->saveCollection(c);
    }
    hunt_said_.clear();
    ExerciseHunt::Setup setup;
    setup.snapshot  = std::move(snapshot);
    setup.state     = st;
    setup.processes = std::max(1, st.threads);
    setup.searchers = [entry = *engine] { return engineHuntSearcher(entry); };
    hunt_           = std::make_unique<ExerciseHunt>(std::move(setup));
    hunt_->setPaused(hold || wait);
    hunt_->setAllowance(huntAllowance());
}

void App::flushHunt(bool now) {
    if (!hunt_state_ || !hunt_dirty_ || options_.scripted) return;
    const double t = ImGui::GetCurrentContext() ? ImGui::GetTime() : 0.0;
    if (!now && t - hunt_written_at_ < 3.0) return;
    hunt_written_at_ = t;
    hunt_dirty_      = false;
    // The collection first: a game counted done has its exercises kept.
    if (const auto* c = puzzles_->collection(hunt_state_->collection)) puzzles_->saveCollection(*c);
    (void)writeJson(huntFile(storage_.root()), huntStateJson(*hunt_state_));
}

void App::startHunt() {
    auto& s = shelf();
    if (db_selected_ < 0 || db_selected_ >= static_cast<int>(s.entries().size()) || hunt_state_) return;
    const auto index  = static_cast<std::size_t>(db_selected_);
    const auto& entry = s.entries()[index];
    const auto db     = s.open(index);
    if (!db) return;
    const auto snapshot = db->snapshot();
    // The games chosen in the list, else the list as filtered, else the whole database.
    HuntState st;
    std::string filter;
    if (db_list_ && db_view_ && db_view_->snapshot) {
        std::vector<study::GameId> ids;
        if (!db_chosen_.empty() && db_chosen_of_ == entry.folder) {
            ids    = db_chosen_;
            filter = trn("{} game chosen", "{} games chosen", ids.size(), ui::exactCount(ids.size()));
        } else if (db_view_->ids.size() < snapshot->games()) {
            ids    = db_view_->ids;
            filter = db_filter_[0] != 0 ? std::string(db_filter_.data())
                                        : trn("{} game", "{} games", ids.size(), ui::exactCount(ids.size()));
        }
        if (!ids.empty()) st.games = HuntGames::of(std::move(ids));
    }
    if (st.games.size() == 0) st.games = HuntGames::all(snapshot->games());
    if (st.games.size() == 0) return;
    // Its collection, made now: filled as the search goes.
    Collection c;
    std::vector<std::string> taken;
    for (const auto& other : puzzles_->collections()) taken.push_back(other.id);
    c.name     = huntCollectionName(entry.name, filter);
    c.id       = collectionId(c.name, taken);
    c.origin   = entry.name;
    c.format   = "database";
    c.imported = static_cast<int64_t>(std::time(nullptr));
    c.review   = true;  // exercises to learn from, not a suite of tests: its misses come back (its box unticks it)
    if (!options_.scripted) puzzles_->saveCollection(c);
    st.collection = c.id;
    st.database   = entry.name;
    st.folder     = entry.folder.string();
    st.filter     = filter;
    st.wins       = hunt_wins_;
    st.saves      = hunt_saves_;
    st.mine_only  = hunt_mine_;
    st.names      = userNames();
    st.threads    = hunt_threads_ > 0 ? hunt_threads_ : std::max(1, freeCores());
    st.started    = static_cast<int64_t>(std::time(nullptr));
    hunt_state_   = std::move(st);
    hunt_dirty_   = true;
    hunt_said_.clear();
    hunt_tried_at_     = -10;
    hunt_panel_closed_ = false;
    flushHunt(true);
}

void App::cancelHunt() {
    if (hunt_) {
        hunt_->cancel();
        (void)keepHuntResults();  // what was found stays
        // Its processes end in the background: the window never waits for an engine's search to stop.
        auto old = std::shared_ptr<ExerciseHunt>(std::move(hunt_));
        jobs_.park(std::async(std::launch::async, [old]() mutable { old.reset(); }));
    }
    if (hunt_state_) {
        hunt_dirty_ = true;
        flushHunt(true);  // what was found stays in its collection
        if (!options_.scripted) {
            std::error_code ec;
            std::filesystem::remove(huntFile(storage_.root()), ec);
        }
    }
    hunt_state_.reset();
    hunt_said_.clear();
}

void App::pauseHunt(bool paused) {
    if (!hunt_state_) return;
    hunt_state_->paused = paused;
    if (!paused) {
        hunt_said_.clear();
        hunt_tried_at_ = -10;
    }
    hunt_dirty_ = true;
    // Paused by the user: its engines let go (a game under way is gone through again on Resume), what they finished
    // kept. The waits of the Board's analysis and of a live game keep them, a moment.
    if (paused && hunt_) {
        hunt_->cancel();
        keepHuntResults();
        auto old = std::shared_ptr<ExerciseHunt>(std::move(hunt_));
        jobs_.park(std::async(std::launch::async, [old]() mutable { old.reset(); }));
    }
    flushHunt(true);
}

bool App::keepHuntResults() {
    if (!hunt_ || !hunt_state_) return true;
    auto results = hunt_->take();
    if (results.empty()) return true;
    auto& st = *hunt_state_;
    auto* c  = puzzles_->collection(st.collection);
    if (!c) return false;
    std::set<std::string> known;
    for (const auto& e : c->exercises) known.insert(placeOf(e));
    for (auto& r : results) {
        for (auto& e : r.exercises) {
            if (!known.insert(placeOf(e)).second) continue;
            c->exercises.push_back(std::move(e));
            c->results.emplace_back();
        }
        st.counts.add(r.counts);
        st.markDone(r.index);
    }
    hunt_dirty_ = true;
    return true;
}

void App::solveHunt() {
    if (!hunt_state_) return;
    flushHunt(true);
    const auto id = hunt_state_->collection;
    const auto* c = puzzles_->collection(id);
    if (!c || c->exercises.empty()) {
        boardToast(TR("None found yet: the search fills the collection as it goes."));
        return;
    }
    puzzles_->chooseCollection(id);
    puzzles_->startCollection(id);
}

void App::showHuntCollection() {
    if (!hunt_state_) return;
    collections_->openCollection(hunt_state_->collection);
    page_ = Page::Training;
    followPage();
}

void App::stopHuntAtQuit() {
    if (!hunt_) {
        flushHunt(true);
        return;
    }
    hunt_->cancel();
    // What the processes finished is kept; a game under way is gone through again at the next start.
    (void)keepHuntResults();
    flushHunt(true);
    hunt_.reset();
}

// ---------------------------------------------------------------------------
// The panel under the list

void App::openHuntPanel() {
    auto& s = shelf();
    if (s.entries().empty()) return;
    if (db_selected_ < 0 || db_selected_ >= static_cast<int>(s.entries().size())) db_selected_ = 0;
    if (s.entries()[static_cast<std::size_t>(db_selected_)].source) {
        boardToast(TR("Exercises are drawn from a database of yours: import these games into one first."));
        return;
    }
    page_ = Page::Databases;
    followPage();
    if (!db_list_) db_row_ = 0;
    db_list_           = true;
    hunt_panel_        = true;
    hunt_panel_closed_ = false;
    hunt_panel_frame_  = ImGui::GetFrameCount();
}

float App::huntPanelHeight() const {
    if (!shelf_) return 0;
    const auto& entries = shelf_->entries();
    if (db_selected_ < 0 || db_selected_ >= static_cast<int>(entries.size())) return 0;
    const bool ours = hunt_state_ && hunt_state_->folder == entries[static_cast<std::size_t>(db_selected_)].folder;
    if (!(hunt_panel_ || (ours && !hunt_panel_closed_))) return 0;
    return hunt_panel_h_ > 0 ? hunt_panel_h_ : px(ours ? 150 : 270);
}

bool App::huntTakesEnter() const {
    return hunt_panel_ && !hunt_state_ && !ImGui::GetIO().WantTextInput && hunt_panel_frame_ != ImGui::GetFrameCount();
}

void App::drawHuntPanel() {
    const auto& entries = shelf().entries();
    if (db_selected_ < 0 || db_selected_ >= static_cast<int>(entries.size())) return;
    const auto index = static_cast<std::size_t>(db_selected_);
    const bool ours  = hunt_state_ && hunt_state_->folder == entries[index].folder.string();
    if (!(hunt_panel_ || (ours && !hunt_panel_closed_))) {
        hunt_panel_h_ = 0;
        return;
    }
    const float top = ImGui::GetCursorPosY();
    ImGui::Dummy(ImVec2(0, px(4)));
    const ui::TopicRegion topic(guide::topics::DatabaseExercises);
    ui::beginTinted("##hunt_panel", ui::ACCENT, {0.05f, 0.45f, true, ImVec2(16, 12)});
    // Its ×: the panel folded, the search going on.
    {
        const float right = ImGui::GetContentRegionAvail().x;
        const auto at     = ImGui::GetCursorPos();
        ImGui::SetCursorPos(ImVec2(at.x + right - px(24), at.y));
        if (ImGui::SmallButton("×##hunt_close")) {
            hunt_panel_        = false;
            hunt_panel_closed_ = true;
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Close the panel · Esc (the search goes on)"));
        ImGui::SetCursorPos(at);
    }
    if (hunt_state_ && !ours) {
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(
            trf("Exercises are drawn from “{}” now: one search at a time. Cancel it, or wait for its end.",
                hunt_state_->database)
                .c_str());
        ImGui::PopTextWrapPos();
        if (ImGui::Button(TR("Its collection"))) showHuntCollection();
        ImGui::SameLine();
        if (ImGui::Button(TR("Cancel it (what is found stays)"))) cancelHunt();
    } else if (ours) {
        drawHuntRunning();
    } else {
        drawHuntStart(index);
    }
    ui::endTinted();
    hunt_panel_h_ = ImGui::GetCursorPosY() - top + ImGui::GetStyle().ItemSpacing.y;
}

void App::drawHuntStart(std::size_t index) {
    const auto& entry = shelf().entries()[index];
    const auto db     = shelf().open(index);
    if (!db) return;
    const auto snapshot = db->snapshot();
    // Which games: those chosen, the filter's, or all of the database.
    uint64_t games = snapshot->games() - snapshot->deletedCount();
    std::string which;
    if (db_view_ && db_view_->snapshot && !db_chosen_.empty() && db_chosen_of_ == entry.folder) {
        games = db_chosen_.size();
        which = trn("the {} game chosen", "the {} games chosen", games, ui::exactCount(games));
    } else if (db_view_ && db_view_->snapshot && db_view_->ids.size() < snapshot->games()) {
        games = db_view_->ids.size();
        which = trn("the {} game of the filter", "the {} games of the filter", games, ui::exactCount(games));
    } else {
        which = trn("all {} game of the database", "all {} games of the database", games, ui::exactCount(games));
    }
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.05f);
    ImGui::TextUnformatted(trf("Draw exercises · {}", which).c_str());
    ImGui::PopFont();
    ImGui::TextDisabled("%s", TR("Under the list, as the database's other jobs: the list stays yours meanwhile."));
    const auto* engine = analysisEngine();
    const auto names   = userNames();
    const int budget   = std::max(1, machineBudget().threads);
    const int share    = std::clamp(freeCores(), 1, budget);
    const int threads  = hunt_threads_ > 0 ? std::min(hunt_threads_, budget) : share;
    if (names.empty()) hunt_mine_ = false;
    if (ImGui::BeginTable("##hunt_form", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, px(120));
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
        const auto label = [](const char* text) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", text);
            ImGui::TableNextColumn();
        };
        label(TR("Which"));
        ImGui::PushTextWrapPos();
        ImGui::Checkbox(TR("One move wins clearly: the best +2 or more, the next +0.5 at most, just after a mistake "
                           "of the opponent's (2 pawns or more given)"),
                        &hunt_wins_);
        ImGui::Checkbox(TR("One move saves the game: the best −0.5 or more, the next −2 at most"), &hunt_saves_);
        ImGui::TextDisabled("%s", TR("Left out: a recapture on the square just taken; an escape from check with three "
                                     "legal moves or fewer."));
        ImGui::PopTextWrapPos();
        label(TR("In the games"));
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("From move 10 ·"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(220));
        if (ImGui::BeginCombo("##hunt_side", hunt_mine_ ? TR("your names' side") : TR("both sides"))) {
            if (ImGui::Selectable(TR("both sides"), !hunt_mine_)) hunt_mine_ = false;
            ImGui::BeginDisabled(names.empty());
            if (ImGui::Selectable(TR("your names' side"), hunt_mine_)) hunt_mine_ = true;
            ImGui::EndDisabled();
            if (names.empty()) ImGui::TextDisabled("%s", TR("Your names are set in Settings."));
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", names.empty() ? TR("Both sides: your names are not set (Settings › Your names).")
                                                  : trf("Your names: {}", fmt::join(names, ", ")).c_str());
        label(TR("Engine"));
        if (engine) {
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(trf("The analysis engine, {} ·", engine->name).c_str());
            ImGui::SameLine();
            ImGui::SetNextItemWidth(px(140));
            if (ImGui::BeginCombo("##hunt_threads", trn("{} thread", "{} threads", threads, threads).c_str())) {
                for (int n = 1; n <= budget; ++n)
                    if (ImGui::Selectable(trn("{} thread", "{} threads", n, n).c_str(), n == threads))
                        hunt_threads_ = n;
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            ImGui::PushTextWrapPos();
            ImGui::TextUnformatted(
                TR("of the computer's share · a screen at 100,000 nodes, then a confirmation at "
                   "1,000,000 of the positions it keeps"));
            ImGui::PopTextWrapPos();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("One thread a process. The tournaments, the Board, the analysis projects "
                                           "keep theirs first: the search takes what they leave, and waits while the "
                                           "Board analyses."));
        } else {
            ImGui::PushTextWrapPos();
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                               TR("The search needs an engine: choose the analysis's engine on the Board page "
                                  "(Analyse), then come back."));
            ImGui::PopTextWrapPos();
        }
        // What it takes, from the measure; only the user's games when only their side is asked.
        label(TR("What it takes"));
        uint64_t searched = games;
        if (hunt_mine_) {
            const auto key = fmt::format("{}|{}|{}|{}", entry.folder.string(), games, snapshot->generation(),
                                         fmt::join(names, "\n"));
            if (key != hunt_mine_key_) {
                hunt_mine_key_   = key;
                hunt_mine_games_ = 0;
                const auto count = [&](study::GameId id) {
                    const auto row = snapshot->row(id);
                    if (isUserName(row.white, names) || isUserName(row.black, names)) ++hunt_mine_games_;
                };
                if (games <= 200000) {
                    if (!db_chosen_.empty() && db_chosen_of_ == entry.folder)
                        for (const auto id : db_chosen_) count(id);
                    else if (db_view_ && db_view_->snapshot && db_view_->ids.size() < snapshot->games())
                        for (const auto id : db_view_->ids) count(id);
                    else
                        for (study::GameId id = 0; id < snapshot->games(); ++id) count(id);
                } else {
                    hunt_mine_games_ = games;
                }
            }
            searched = hunt_mine_games_;
        }
        auto estimate = huntEstimate(searched, threads, hunt_wins_, hunt_saves_);
        if (hunt_mine_) estimate.exercises /= 2;  // one side of each game
        ImGui::PushTextWrapPos();
        const auto per_100 = huntEstimate(100, 1, hunt_wins_, hunt_saves_).exercises;
        ImGui::TextUnformatted(
            trf("about {} on {} ({:.1f} s a game on one thread) · about {} ({} for 100 games)",
                ui::formatDuration(estimate.seconds), trn("{} thread", "{} threads", threads, threads),
                HUNT_SECONDS_A_GAME,
                trn("{} exercise", "{} exercises", estimate.exercises, ui::exactCount(estimate.exercises)), per_100)
                .c_str());
        ImGui::PopTextWrapPos();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", trf("Measured on the first 100 games of Lichess's database of January 2013 with "
                                        "Gaia 4.5.1: {:.1f} s a game on one thread, {} exercises.",
                                        HUNT_SECONDS_A_GAME, huntEstimate(100, 1, true, true).exercises)
                                        .c_str());
        label(TR("The result"));
        std::string filter;
        if (!db_chosen_.empty() && db_chosen_of_ == entry.folder)
            filter = trn("{} game chosen", "{} games chosen", games, ui::exactCount(games));
        else if (db_view_ && db_view_->snapshot && db_view_->ids.size() < snapshot->games())
            filter = db_filter_[0] != 0 ? std::string(db_filter_.data())
                                        : trn("{} game", "{} games", games, ui::exactCount(games));
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(trf("a collection “{}”, filled as the search goes; solved as puzzles are, your misses "
                                   "in the day's review",
                                   huntCollectionName(entry.name, filter))
                                   .c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndTable();
    }
    const bool can  = engine && (hunt_wins_ || hunt_saves_) && games > 0;
    const auto text = std::string(TR("Start, in the background")) + " · " + TR("Enter");
    if (ui::primaryButton(text.c_str(), can) || (can && huntTakesEnter() && keyboard::enterPressed())) {
        if (hunt_threads_ <= 0) hunt_threads_ = threads;
        startHunt();
        hunt_threads_ = 0;
    }
    ImGui::SameLine(0, px(10));
    ImGui::TextDisabled("%s", TR("Esc closes the panel"));
}

void App::drawHuntRunning() {
    auto& st          = *hunt_state_;
    const auto total  = st.games.size();
    const auto done   = std::min(st.done(), total);
    const bool live   = liveGameOn() != nullptr || aidsLocked();
    const bool wait   = huntWaits();
    const char* title = st.paused                       ? TR("The search for exercises is paused")
                        : live                          ? TR("The search for exercises waits: a game is played live")
                        : wait                          ? TR("The search for exercises waits while the Board analyses")
                        : hunt_ && huntAllowance() == 0 ? TR("The search for exercises waits for a free core")
                                                        : TR("The search for exercises runs");
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.05f);
    ImGui::TextUnformatted(title);
    ImGui::PopFont();
    ImGui::ProgressBar(total ? static_cast<float>(done) / static_cast<float>(total) : 0.0f, ImVec2(-px(36), px(10)),
                       "");
    const int threads = std::max(1, hunt_ ? std::max(1, huntAllowance()) : st.threads);
    std::string line  = trn("{} game of {}", "{} games of {}", done, ui::exactCount(done), ui::exactCount(total)) +
                        " · " + trn("{} exercise", "{} exercises", st.counts.found, ui::exactCount(st.counts.found));
    if (!st.paused && done < total)
        line += " · " + trf("about {} left", ui::formatDuration(huntSecondsLeft(st, threads)));
    ImGui::TextUnformatted(line.c_str());
    if (!hunt_said_.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", hunt_said_.c_str());
        ImGui::PopTextWrapPos();
    }
    if (ImGui::Button(st.paused ? TR("Resume") : TR("Pause"))) pauseHunt(!st.paused);
    ImGui::SameLine();
    if (ImGui::Button(TR("Cancel (what is found stays)"))) {
        cancelHunt();
        return;
    }
    ImGui::SameLine();
    if (ui::primaryButton(TR("Solve those already found"), st.counts.found > 0)) solveHunt();
    ImGui::SameLine();
    if (ImGui::Button(TR("The collection"))) showHuntCollection();
    ImGui::PushTextWrapPos();
    ImGui::TextDisabled("%s", TR("The engine's processes are shared with a tournament and with the analysis queue, as "
                                 "always; the search waits while the Board analyses. Stopped when the program closes, "
                                 "it goes on where it was at the next start."));
    ImGui::PopTextWrapPos();
}

// ---------------------------------------------------------------------------
// Home and Ctrl+K

void App::drawHuntHome() {
    if (!hunt_state_) return;
    const auto& st   = *hunt_state_;
    const auto total = st.games.size();
    const auto done  = std::min(st.done(), total);
    const ui::Id id("##hunt_home");
    ui::inlineIcon(ui::Icon::Search, ui::ACCENT);
    ImGui::SameLine();
    auto text = trf("Exercises from “{}”: {}, {} found", st.database,
                    trn("{} game of {}", "{} games of {}", done, ui::exactCount(done), ui::exactCount(total)),
                    ui::exactCount(st.counts.found));
    if (st.paused) text += " · " + std::string(TR("paused"));
    if (ImGui::Selectable(text.c_str(), false, 0, ImVec2(ImGui::CalcTextSize(text.c_str()).x, 0))) {
        // Its database's list, the search's card under it.
        const auto& entries = shelf().entries();
        for (std::size_t i = 0; i < entries.size(); ++i)
            if (entries[i].folder.string() == st.folder) db_selected_ = static_cast<int>(i);
        page_ = Page::Databases;
        followPage();
        db_list_           = true;
        hunt_panel_closed_ = false;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Its progress, under its database's list"));
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Cancel"))) cancelHunt();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("What is found stays in its collection."));
}

void App::addHuntCommands(const std::function<void(std::string, std::string, std::function<void()>)>& add) {
    if (page_ == Page::Databases && !shelf().entries().empty())
        add(TR("Draw exercises…"), TR("Databases"), [this] { openHuntPanel(); });
    if (!hunt_state_) return;
    add(hunt_state_->paused ? TR("The search for exercises: resume") : TR("The search for exercises: pause"),
        TR("Training"), [this] { pauseHunt(!hunt_state_->paused); });
    add(TR("The search for exercises: cancel"), TR("Training"), [this] { cancelHunt(); });
    add(TR("The search for exercises: solve those already found"), TR("Training"), [this] { solveHunt(); });
}

}  // namespace fcg
