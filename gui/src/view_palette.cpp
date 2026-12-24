// The command palette (Ctrl+K): a page, a panel, an engine, a book, a tournament or an action, found by typing a few of
// its letters. And F1: the guide at the section of the page shown, as the `?` beside the page titles.

#include <algorithm>
#include <string_view>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include "analysis_projects_page.hpp"
#include "app.hpp"
#include "board_overlays.hpp"
#include "board_text.hpp"
#include "board_tournament.hpp"
#include "book_editor.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "layout.hpp"
#include "machines.hpp"
#include "palette.hpp"
#include "participants.hpp"
#include "review_stats.hpp"
#include "setup_checks.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// What a label shows, without its "##" or "###" id.
std::string shown(const char* label) {
    const std::string_view text(label);
    return std::string(text.substr(0, text.find("##")));
}

}  // namespace

const char* App::guideSection() const {
    using namespace guide::topics;
    // A player's dossier in place of the page (#90): its tabs are drawn in a child window, which a region around them
    // does not see under the mouse; their style (#174) and their moves (#175) have sections of their own.
    if (dossier_ && dossier_->shown && dossier_->over == page_ && !views_sheet_.open)
        return dossier_->tab == 3   ? guide::topics::DossierStyle
               : dossier_->tab == 4 ? guide::topics::MovesQuality
                                    : guide::topics::Dossier;
    switch (page_) {
        case Page::Home:
            return TournamentsPage;
        case Page::ChessHome:
            return Home;
        case Page::NewMatch:
            return NewTournament;
        case Page::Tournament:
            if (!run_->tournament()) return Running;
            switch (shown_tab_) {
                case Tab::Overview:
                    return Overview;
                case Tab::Standings:
                    return Standings;
                case Tab::Bracket:
                    return Schedule;
                case Tab::Schedule:
                    return Changing;
                case Tab::Live:
                    return Live;
                case Tab::Games:
                    return Games;
                case Tab::Openings:
                    return OpeningsTab;
                case Tab::Broadcast:
                    return Broadcast;
            }
            return Running;
        case Page::Engines:
            return Engines;
        case Page::Books:
            return Books;
        case Page::Board:
            // The opening report in place of the page (#91), its Character tab its own section (#173).
            if (opening_report_ && opening_report_->shown && opening_report_->over == Page::Board)
                return opening_report_->tab == 4 ? guide::topics::OpeningCharacter : guide::topics::OpeningReport;
            // A game against an engine (#83).
            if (engine_game_) return guide::topics::EngineGame;
            if (const char* topic = sessionGuideTopic()) return topic;  // a training session (#76, #80–#82)
            if (!chessBoard()) return Board;
            if (lesson_rec_) return guide::topics::LessonRecorded;  // a lesson being recorded (#186)
            switch (board_side_tab_) {
                case 0:
                    // A sheet in place of the moves: the earlier games (#188), a merge or a comparison (#189).
                    if (board_.earlier_open) return guide::topics::EarlierGames;
                    if (board_.merge_open || board_.compare_open) return guide::topics::MergeCompare;
                    return Notation;
                case 1:
                    return SideBySide;
                case 2:
                    return TreeTab;
                case 3:
                    return ReferenceGames;
                case 4:
                    return Questions;
                case 5:
                    return EndgamesTab;
                default:
                    return StudyBoard;
            }
        case Page::Databases:
            // What takes the place of the list (#162, #163, #164, #175, #225): its cards and tables are child windows,
            // which a region around them does not see under the mouse.
            if (fide_browse_ && fide_browse_->shown) return guide::topics::FideBrowse;
            if (db_editor_) return guide::topics::WritingText;
            if (db_reader_) return guide::topics::DatabaseTexts;
            if (!db_list_ || care_) return Databases;
            if (crosstable_) {
                const auto& c = *crosstable_;
                if (c.teams)
                    return c.view.tab == TEAM_MOVES_TAB ? guide::topics::MovesQuality : guide::topics::TeamEvents;
                if (c.knockout)
                    return c.view.tab == KNOCKOUT_MOVES_TAB ? guide::topics::MovesQuality : guide::topics::Knockouts;
                return c.moves ? guide::topics::MovesQuality : Crosstables;
            }
            if (db_tournaments_) return tournaments_map_ ? guide::topics::PlacesPlayed : Crosstables;
            return db_names_tab_ == THEMES_TAB ? guide::topics::GameThemes : Databases;
        case Page::Openings:
            // Its parts (#176), a new repertoire's sheet in its place (#177), the chosen repertoire's tab (#180).
            if (openings_part_ == OpeningsPart::Theory) return TheoryStudies;
            if (openings_part_ == OpeningsPart::Catalogue) return guide::topics::OpeningsCatalogue;
            if (new_rep_.open) return guide::topics::NewRepertoire;
            if (!repertoires_ || repertoires_->entries().empty()) return OpeningsPage;
            switch (rep_tab_) {
                case RepertoireTab::Tree:
                    return guide::topics::RepertoireTree;
                case RepertoireTab::Coverage:
                    return OpeningsPage;
                case RepertoireTab::Training:
                    return guide::topics::Training;
                case RepertoireTab::Lines:
                    return guide::topics::InYourLines;
            }
            return OpeningsPage;
        case Page::Lichess:
            return LichessPage;
        case Page::Training:
            return trainingGuideTopic();  // the part shown's (#80, the Training page's module, #107)
        case Page::Play:
            // A tournament of the user's own (#219), the history of the rating (#217): their cards are child windows,
            // which a region around them does not see under the mouse.
            if (play_part_ == 2) return guide::topics::TournamentOfYourOwn;
            if (play_part_ == 0 && play_history_) return guide::topics::RatingAgainstEngines;
            return PlayEngine;
        case Page::Analysis:
            return analysis_projects_->guideTopic();
        case Page::Count:  // the views' sheet
            return Views;
        case Page::Suites:
            return Suites;
        case Page::Ratings:
            return Ratings;
        case Page::Log:
            return Report;
        case Page::Settings:
            break;
    }
    return Window;
}

void App::toggleGuide() {
    // Over the panel itself, F1 closes it; else it opens at what is under the mouse, or at the page.
    if (guide_.isOpen() && guide_.hovered()) {
        guide_.close();
        return;
    }
    const char* topic = ui::hoveredTopic();
    guide_.toggle(topic ? topic : guideSection());
}

// The actions possible now first, then the pages, the panels of the tournament and the tabs of the ratings, the
// tournaments, the engines and the books.
std::vector<App::PaletteEntry> App::paletteEntries() {
    std::vector<PaletteEntry> out;
    const auto add = [&](std::string label, std::string where, std::function<void()> run) {
        out.push_back({std::move(label), std::move(where), std::move(run)});
    };
    const auto* t          = run_->tournament();
    const std::string name = t ? t->spec().name : std::string();

    // Actions, as their buttons allow them.
    if (run_->running()) {
        const auto offer = run_->pauseOffer();
        if (offer == Run::PauseOffer::Resume) {
            add(TR("Resume"), name, [this] { setRunPaused(false); });
        } else if (offer == Run::PauseOffer::Pause) {
            add(TR("Pause"), name, [this] { setRunPaused(true); });
        }
        if (run_->canStop()) {
            add(TR("Finish the running games, then stop"), name, [this] { stopRun(false); });
            add(TR("Stop now (running games are lost)"), name, [this] { stopRun(true); });
        }
    } else {
        if (unfinished_) add(TR("Resume"), unfinished_->spec.name, [this] { resumeRun(); });
        if (!queue_.empty()) add(TR("Start now"), queue_.front().label, [this] { startFromQueue(); });
    }
    // Pause all and Resume all, as the home page offers them.
    if (allPaused()) {
        add(TR("Resume all"), TR("Tournaments"), [this] { resumeAll(); });
    } else if (canPauseAll()) {
        add(TR("Pause all"), TR("Tournaments"), [this] { pauseAll(); });
    }
    // The last matches finished, relaunched with another engine A from their row of the home page.
    {
        const auto busy = run_->running() && t ? t->dir() : std::filesystem::path();
        for (const auto* s : home::lastFinished(tournaments_, home::LAST_FINISHED, busy)) {
            if (s->spec.format != tour::Format::Match || s->spec.participants.size() < 2) continue;
            add(trf("Relaunch {} with…", s->spec.name), TR("Last finished"), [this, dir = s->dir] {
                page_             = Page::Home;
                relaunch_request_ = dir;
            });
        }
    }
    // Clone: the tournament shown, and the last finished, as their headers and rows offer it.
    {
        std::vector<std::pair<std::filesystem::path, std::string>> sources;
        if (t) sources.emplace_back(t->dir(), name);
        const auto busy = run_->running() && t ? t->dir() : std::filesystem::path();
        for (const auto* s : home::lastFinished(tournaments_, home::LAST_FINISHED, busy)) {
            if (!t || s->dir != t->dir()) sources.emplace_back(s->dir, s->spec.name);
        }
        for (const auto& source : sources) {
            // Its date beside it: a tournament cloned is often named as the one it came from.
            if (canClone(source.first)) {
                add(trf("Clone {}", source.second), fmt::format("{} · {}", TR("Tournaments"), folderDate(source.first)),
                    [this, dir = source.first] { cloneTournament(dir); });
            }
        }
    }
    addEndgameCheckCommands(add, t, name);  // a finished tournament's endgames against the tables (#94)
    // The engines that cannot start, as their card offers.
    if (t) {
        const bool editable = t->spec().format == tour::Format::RoundRobin ||
                              t->spec().format == tour::Format::Gauntlet || t->spec().format == tour::Format::TeamMatch;
        for (const auto& e : t->startFailures().engines()) {
            const auto* p = t->spec().participant(e.participant);
            if (!p || !p->active) continue;
            if (run_->canTryEngineAgain() && !e.trying) {
                add(trf("Try again to start {}", e.name), name,
                    [this, id = e.participant] { run_->tryEngineAgain(id); });
            }
            if (editable) {
                add(trf("Withdraw {}…", e.name), name,
                    [this, id = e.participant] { openParticipantEdit(tour::Edit::Kind::Withdraw, id); });
                add(trf("Replace {}…", e.name), name,
                    [this, id = e.participant] { openParticipantEdit(tour::Edit::Kind::ReplaceParticipant, id); });
            }
        }
    }
    // The other tournaments open, a tab each: shown, or paused and resumed from here.
    for (std::size_t i = 0; i < runs_.size(); ++i) {
        if (i == shown_run_) continue;
        const auto* other = runs_[i].run->tournament();
        if (!other) continue;
        const auto& other_name = other->spec().name;
        add(trf("Show {}", other_name), TR("Tournaments"), [this, i] {
            showRun(i);
            page_ = Page::Tournament;
        });
        const auto offer = runs_[i].run->pauseOffer();
        if (offer == Run::PauseOffer::Resume) {
            add(TR("Resume"), other_name, [this, i] { setRunPaused(i, false); });
        } else if (offer == Run::PauseOffer::Pause) {
            add(TR("Pause"), other_name, [this, i] { setRunPaused(i, true); });
        }
    }
    const bool ready = setupReady();
    if (ready && !startPending("start")) add(TR("Start"), TR("New tournament"), [this] { startRun(); });
    if (ready) add(TR("Add to the queue"), TR("New tournament"), [this] { enqueue(); });
    // The tournament's cores and those of the engines outside tournaments (#181): the choices this machine has.
    {
        std::vector<std::pair<std::string, const char*>> choices{{"all", TR("All cores")}};
        if (topology_.hybrid() && AFFINITY_SUPPORTED) choices.emplace_back("p", TR("P-cores"));
        if (topology_.hybrid()) choices.emplace_back("e", TR("E-cores"));
        for (const auto& choice : choices) {
            const auto kind = choice.first;
            if (setup_.machine.empty() && setup_.cores != kind) {
                add(trf("Cores: {}", choice.second), TR("New tournament"), [this, kind] {
                    setup_.cores = kind;
                    saveSetupSoon();
                });
            }
            if (budget_setting_.outside_cores != kind) {
                add(trf("Cores outside tournaments: {}", choice.second), TR("Settings"), [this, kind] {
                    budget_setting_.outside_cores = kind;
                    storage_.setMachineBudget(budget_setting_);
                    applyOutsideCores();
                });
            }
        }
    }
    // The fixes the setup summary offers (Lower Threads, Lower to N pieces, Locate…), named after their engine. The
    // engines open from their own entries, below.
    {
        std::vector<Notice> notices = programNotices(setup_, engines_);
        if (auto book = bookNotice(setup_)) notices.push_back(std::move(*book));
        for (auto& n : setupNotices()) notices.push_back(std::move(n));
        std::vector<Fix> seen;
        for (const auto& n : notices) {
            for (const auto& f : n.fixes) {
                const bool generic =
                    f.kind == Fix::Kind::OpenEngine || f.kind == Fix::Kind::OpenLog || f.kind == Fix::Kind::OpenFolder;
                const bool setup = f.kind != Fix::Kind::LocateProgram && f.kind != Fix::Kind::LocateDir &&
                                   f.kind != Fix::Kind::LowerEngineThreads;
                if (generic || (!setup && engineInUse(f.engine)) ||
                    std::find(seen.begin(), seen.end(), f) != seen.end())
                    continue;
                seen.push_back(f);
                add(f.engine.empty() ? f.label : fmt::format("{}: {}", f.engine, f.label), TR("New tournament"),
                    [this, f] { applyFix(f); });
            }
        }
    }
    if (t && !games_.empty()) {
        add(TR("Export for a rating list…"), name, [this] {
            page_        = Page::Tournament;
            tab_request_ = Tab::Games;
            openSubmissionExport();
        });
    }
    // The games of the openings flagged unbalanced as they ended.
    if (t && t->spec().unbalanced_cp > 0 &&
        std::any_of(games_.begin(), games_.end(), [](const GameRecord& g) { return g.unbalanced != 0; })) {
        add(TR("Show the games from unbalanced openings"), TR("Games"), [this] { showUnbalancedGames(); });
        add(TR("Show the unbalanced openings"), TR("Openings"), [this] {
            page_                = Page::Tournament;
            tab_request_         = Tab::Openings;
            opening_show_        = UNBALANCED_OPENINGS;
            opening_order_dirty_ = true;
        });
    }
    // The big screen: the game followed, filling the window.
    if (t && run_->observer()) {
        if (big_.on) {
            add(TR("Leave the big screen"), TR("Live"), [this] { leaveBigScreen(); });
        } else {
            add(TR("Big screen"), TR("Live"), [this] { startBigScreen(live_slot_); });
        }
    }
    // The game shown in the Games tab, and the game followed in the Live tab: their result set by hand.
    if (t && selected_game_ >= 0 && selected_game_ < static_cast<int>(games_.size())) {
        const auto id = games_[static_cast<std::size_t>(selected_game_)].game_id;
        add(trf("Set the result of game {}…", id), TR("Games"), [this, id] {
            page_           = Page::Tournament;
            tab_request_    = Tab::Games;
            open_game_menu_ = id;
        });
    }
    if (t && run_->running() && live_slot_ >= 0 && live_slot_ < static_cast<int>(slot_views_.size()) &&
        slot_views_[static_cast<std::size_t>(live_slot_)].state.active) {
        const auto& st = slot_views_[static_cast<std::size_t>(live_slot_)].state;
        add(trf("End game {} with a result…", st.game_id), TR("Live"), [this, slot = live_slot_] {
            page_          = Page::Tournament;
            tab_request_   = Tab::Live;
            open_end_menu_ = slot + 1;
        });
    }
    if (t && !isMatch()) {
        const auto copy = [&](const char* how, ui::CopyAs as) {
            add(fmt::format("{}: {}", TR("Copy"), how), TR("Standings"), [this, as] { copyStandings(as); });
        };
        copy(TR("As text"), ui::CopyAs::Text);
        copy(TR("As BBCode, for a forum"), ui::CopyAs::Bbcode);
        if (t->spec().format == tour::Format::Gauntlet) {
            copy(TR("Gauntlet table as text"), ui::CopyAs::GauntletText);
            copy(TR("Gauntlet table as BBCode, for a forum"), ui::CopyAs::GauntletBbcode);
        }
    }
    const auto import       = fmt::format("{} · {}", TR("Engines"), TR("Import…"));
    const auto engines_page = [this](std::function<void()> then) {
        return [this, then = std::move(then)] {
            page_ = Page::Engines;
            then();
        };
    };
    add(TR("An engine list…"), import, engines_page([this] { askEngineList(); }));
    add(TR("Every engine of a folder…"), import,
        engines_page([this] { dialogs_.openFolder(Dialogs::Purpose::ImportEngineFolder); }));
    if (!engineFolder().empty())
        add(TR("Refresh: the new engines of the folder"), import, engines_page([this] { refreshEngineFolder(); }));
    add(TR("A rating list, for the reference Elo…"), import, engines_page([this] { openRatingImport(); }));
    // The engines of a machine, played from this computer.
    for (const auto& m : machines_) {
        const auto name = m.name.empty() ? m.host : m.name;
        add(trf("Add an engine from {}…", name), TR("Engines"), engines_page([this, id = m.id] {
                openRemotePicker(RemotePicker::Purpose::AddEngine, id);
            }));
        add(trf("Every engine of a folder on {}…", name), import, engines_page([this, id = m.id] {
                openRemotePicker(RemotePicker::Purpose::ImportFolder, id);
            }));
    }
    if (const auto unchecked = uncheckedEngines(); !unchecked.empty()) {
        add(trf("Check those not checked ({})", unchecked.size()), TR("Engines"),
            engines_page([this, unchecked] { queueChecks(unchecked); }));
    }
    // The engines whose rebuilt program's new read found changes: their card, the choices for all, the dismissal.
    for (const auto& e : engines_) {
        if (!e.changes) continue;
        const auto& n = e.name;
        add(trf("What changed: {}", n), TR("Engines"), [this, n] { showEngineChanges(n); });
        if (choicesLeft(*e.changes) > 0) {
            add(trf("Keep my values: {}", n), TR("Engines"), [this, n] { settleEngineChanges(n, ValueChoice::Keep); });
            add(trf("Use the new defaults: {}", n), TR("Engines"),
                [this, n] { settleEngineChanges(n, ValueChoice::NewDefault); });
        }
        add(trf("Dismiss what changed: {}", n), TR("Engines"), [this, n] { settleEngineChanges(n, std::nullopt); });
    }
    if (!resumed_programs_.empty() && run_->running())
        add(TR("Continue with the changed programs"), name, [this] { resumed_programs_.clear(); });
    // The console of the engine shown, or the one open.
    if (page_ == Page::Engines && selected_engine_ >= 0 && selected_engine_ < static_cast<int>(engines_.size())) {
        add(TR("Console…"), engines_[static_cast<std::size_t>(selected_engine_)].name,
            [this] { openEngineConsole(selected_engine_); });
    }
    if (engine_console_) add(TR("Close the console"), engine_console_->engine, [this] { closeEngineConsole(); });

    // Pages, the panels of the tournament open, and the tabs of the ratings.
    const auto page = [this](Page p) {
        return [this, p] {
            if (p == Page::Home) tournaments_dirty_ = true;
            if (p == Page::Ratings && page_ != Page::Ratings) game_db_dirty_ = true;
            page_ = p;
        };
    };
    add(TR("Tournaments"), "", page(Page::Home));
    add(TR("New tournament"), "", page(Page::NewMatch));
    // The profiles of each section, applied to the setup, and the templates, loaded.
    {
        for (const auto section : SETUP_SECTIONS) {
            for (const auto& p : profiles_.list(section)) {
                add(p.label(), fmt::format("{} · {}", TR("Profile"), sectionTitle(section)),
                    [this, section, name = p.name] {
                        page_ = Page::NewMatch;
                        if (const auto* profile = profiles_.find(section, name)) applySetupProfile(section, *profile);
                    });
            }
        }
        // Each row of the setup, opened in place.
        const auto row = [&](const char* title, SetupRow r) {
            add(title, TR("New tournament"), [this, r] {
                page_          = Page::NewMatch;
                setup_open_[r] = true;
            });
        };
        for (const auto section : SETUP_SECTIONS) row(sectionTitle(section), static_cast<SetupRow>(section));
        row(TR("Concurrency"), RowConcurrency);
        row(TR("PGN and misc"), RowPgn);
        // A team match: the participants selected to a team, or the halves of the list again.
        if (setup_.format == TournamentFormat::TeamMatch && !setup_.participants.empty()) {
            std::vector<int> picked;
            for (int i = 0; i < static_cast<int>(setup_.participants.size()); ++i) {
                if (participants_selected_.Contains(static_cast<ImGuiID>(i))) picked.push_back(i);
            }
            for (int team = 0; team < 2 && !picked.empty(); ++team) {
                add(team == 0 ? TR("Put the participants selected in team A.")
                              : TR("Put the participants selected in team B."),
                    TR("Team match"), [this, picked, team] {
                        page_ = Page::NewMatch;
                        setTeam(setup_, picked, team);
                        saveSetupSoon();
                    });
            }
            add(TR("The teams made again from the list: its upper half against its lower half."), TR("Team match"),
                [this] {
                    page_ = Page::NewMatch;
                    splitTeams(setup_);
                    saveSetupSoon();
                });
        }
        add(TR("Save the setup as a template…"), TR("New tournament"), [this] {
            page_               = Page::NewMatch;
            open_save_template_ = true;
        });
        listTemplates();
        for (const auto& name : template_names_) {
            add(name, TR("Template"), [this, name] {
                page_ = Page::NewMatch;
                loadTemplate(name);
            });
        }
    }
    if (t) {
        // Every panel of the workspace: shown (docked again if it was closed) and brought to the front. Then the
        // layouts, ready-made and saved.
        std::vector<std::string> saved;
        for (const auto& l : layouts_) saved.push_back(l.name);
        for (const auto& c : layout::commands(panelsAvailable(), saved)) {
            if (c.kind == layout::Command::Kind::Show) {
                add(c.label, name, [this, panel = c.target] {
                    page_ = Page::Tournament;
                    showPanel(panel);
                });
            } else if (c.kind == layout::Command::Kind::Preset) {
                add(c.label, TR("Layout"), [this, key = c.target] { applyLayout(key); });
            } else {
                // A layout of the user's, even if named as the key of a ready-made one.
                add(c.label, TR("Layout"), [this, name = c.target] {
                    for (const auto& l : layouts_)
                        if (l.name == name) applyLayout(l);
                });
            }
        }
        add(TR("Save the layout as…"), TR("Layout"), [this] {
            page_ = Page::Tournament;
            layout_name_.clear();
            open_save_layout_ = true;
        });
        add(TR("Default layout"), TR("Layout"), [this] { applyLayout(layout::preset(layout::Preset::Tabs)); });
    }
    add(TR("Engines"), "", page(Page::Engines));
    add(TR("Books"), "", page(Page::Books));
    for (const bool symmetrical : {false, true}) {
        add(fmt::format("{}: {}", TR("Generate Chess324 book"),
                        symmetrical ? TR("Only the 18 symmetrical ones…") : TR("All 324 positions…")),
            TR("Books"), [this, symmetrical] {
                page_ = Page::Books;
                askChess324(symmetrical);
            });
    }
    add(TR("Build a Polyglot book…"), TR("Books"), [this] {
        page_ = Page::Books;
        openBookBuild();
    });
    if (book_build_.busy()) {
        add(TR("Cancel the Polyglot book being built"), std::filesystem::path(book_build_.bin()).filename().string(),
            [this] { book_build_.cancel(); });
    }
    book_editor_->addCommands(add);  // a Polyglot book edited by hand (#181)
    add(TR("Board"), "", page(Page::Board));
    add(board_.analysing ? TR("Stop the analysis") : TR("Analyse"), TR("Board"), [this] {
        page_ = Page::Board;
        setBoardAnalysis(!board_.analysing);
    });
    if (board_.analyser->active() || board_.threat.active() ||
        std::any_of(board_.side.begin(), board_.side.end(), [](const auto& a) { return a && a->active(); }))
        add(chessBoard() && analysisEngines(board_.settings).size() > 1 ? TR("Unload the analysis's engines")
                                                                        : TR("Unload the engine"),
            TR("Board"), [this] { unloadBoardEngines(); });
    addAnalysisCommands(add);  // the engines side by side in the study Board's analysis (#78)
    add(TR("Copy FEN"), TR("Board"), [this] { ImGui::SetClipboardText(boardFen().c_str()); });
    add(TR("Open a PGN…"), TR("Board"), [this] {
        page_ = Page::Board;
        dialogs_.openFile(Dialogs::Purpose::BoardPgn, {{"PGN", "pgn"}}, storage_.runsDir().string());
    });
    add(TR("Paste"), TR("Board"), [this] {
        page_ = Page::Board;
        pasteOnBoard();
    });
    add(TR("Save the game as PGN…"), TR("Board"), [this] {
        page_ = Page::Board;
        saveBoardPgn();
    });
    add(TR("Edit the position"), TR("Board"), [this] {
        page_ = Page::Board;
        openPositionEditor();
    });
    // The editor's transformations and Chess960 starts (#197), the free board (#195): the Chess space's.
    if (chessBoard()) {
        const auto transform = [this](EditorTransform t) {
            return [this, t] {
                page_ = Page::Board;
                editorTransform(t);
            };
        };
        add(TR("Position: mirror left to right"), TR("Board"), transform(EditorTransform::Mirror));
        add(TR("Position: top to bottom, colours swapped"), TR("Board"), transform(EditorTransform::Flip));
        add(TR("Position: colours swapped"), TR("Board"), transform(EditorTransform::Swap));
        add(TR("Chess960 start at random"), TR("Board"), [this] {
            page_ = Page::Board;
            editorChess960(-1);
        });
        // A game replayed by itself, the display of a list (#196).
        if (replayAllowed())
            add(board_.replaying ? TR("Stop the replay") : TR("Replay the game by itself"), TR("Board"), [this] {
                page_ = Page::Board;
                setReplay(!board_.replaying);
            });
        if (page_ == Page::Databases && db_view_ && db_view_->snapshot && !db_view_->ids.empty())
            add(TR("Replay these games as a display"), TR("Databases"), [this] { startDisplay(); });
        // A queue of games for the engines (#199): the chosen ones, else the list as filtered; the Board's game.
        if (page_ == Page::Databases && db_view_ && db_view_->snapshot && !db_view_->ids.empty())
            add(TR("Analyse these games…"), TR("Databases"), [this] { queueListGames(); });
        if (!board_.tree.main.moves.empty())
            add(TR("Add the game to the analysis queue"), TR("Board"), [this] { queueBoardGame(); });
        add(TR("Solve as a problem (#2, h#3, s#4)"), TR("Board"), [this] {
            page_ = Page::Board;
            openProblems();
        });
        add(TR("Judge the position by fast games"), TR("Board"), [this] {
            page_ = Page::Board;
            openFastGames();
        });
        // The sacrifices and combinations of the list (#170), and the Board's game's marked.
        if (page_ == Page::Databases && db_view_ && db_view_->snapshot && !db_view_->ids.empty())
            add(striking_ ? TR("Show the search for sacrifices") : TR("Find the sacrifices and combinations…"),
                TR("Databases"), [this] {
                    if (!striking_) startStrikingHunt();
                    striking_open_ = true;
                });
        // Exercises drawn from a database's games (#212): the panel under the list; the search kept.
        addHuntCommands(add);
        add(TR("Games like this one"), TR("Board"), [this] {
            page_ = Page::Board;
            openAlike(alike_kind_);
        });
        if (!board_.game.moves.empty() && !board_striking_)
            add(TR("Mark the sacrifices of the game"), TR("Board"), [this] {
                page_ = Page::Board;
                markBoardSacrifices();
            });
        // The tree of the list shown, a filter or a search's (#172), in the Board's Tree tab.
        if (page_ == Page::Databases && db_view_ && db_view_->snapshot && !db_view_->ids.empty() &&
            db_view_->ids.size() < db_view_->snapshot->games())
            add(TR("The tree of this list"), TR("Databases"), [this] {
                toStudyBoard();
                board_side_tab_      = 2;
                tree_filter_request_ = true;
            });
        if (display_) add(TR("End the display"), TR("Board"), [this] { endDisplay(); });
        if (display_ || page_ == Page::Databases)
            add(board_.settings.display_loop ? TR("The display: stop after the last game")
                                             : TR("The display: start again after the last game"),
                TR("Databases"), [this] {
                    board_.settings.display_loop = !board_.settings.display_loop;
                    saveBoardSettings();
                });
        if (board_.free_board)
            add(TR("Leave the free board"), TR("Board"), [this] { board_.free_board.reset(); });
        else
            add(TR("Free board"), TR("Board"), [this] { openFreeBoard(); });
    }
    if (board_.match && board_.match_state.running) {
        add(TR("Stop the game"), TR("Board"), [this] { board_.match->stop(); });
    } else {
        add(TR("Play a game…"), TR("Board"), [this] {
            page_            = Page::Board;
            board_.play_open = true;
        });
    }
    // The Board's position as the next tournament's openings, or each of its candidate moves (#153).
    // Not a variant's (#215): fastchess plays chess and Chess960.
    if (!(chessBoard() && aidsLocked()) && !board_.editor && !board_.variantGame() &&
        positionProblem(boardFen(), board_.chess960).empty()) {
        add(TR("A tournament from the Board's position…"), TR("Board"), [this] { tournamentFromBoard(false); });
        if (const int n = boardCandidates(board_.game, board_.tree, board_.line, board_.ply); n > 1) {
            add(trn("A tournament of the {} move of the Board's position…",
                    "A tournament of the {} moves of the Board's position…", static_cast<uint64_t>(n), n),
                TR("Board"), [this] { tournamentFromBoard(true); });
        }
    }
    if (board_.reviewing()) {
        add(TR("Cancel the analysis of the game"), TR("Board"), [this] { cancelGameReview(); });
    } else if (!board_.game.moves.empty()) {
        add(TR("Analyse the game"), TR("Board"), [this] {
            page_ = Page::Board;
            startGameReview();
        });
    }
    if (!board_.game.moves.empty()) {
        for (const int64_t ceiling : REVIEW_CEILINGS) {
            if (ceiling == board_.settings.review_ceiling_ms) continue;
            add(std::string(TR("Refine the analysis of the game up to")) + " · " + reviewCeilingText(ceiling),
                TR("Board"), [this, ceiling] { setReviewCeiling(ceiling); });
        }
    }
    add(TR("Copy PGN"), TR("Board"), [this] { ImGui::SetClipboardText(gamePgn(board_.tree, board_.variant).c_str()); });
    add(board_.threat_on ? TR("Hide the threat") : TR("Show the threat"), TR("Board"), [this] {
        page_ = Page::Board;
        setBoardThreat(!board_.threat_on);
    });
    if (!board_.reviews.empty()) {
        add(TR("Next marked move"), TR("Board"), [this] {
            page_ = Page::Board;
            if (const int to = judgedPly(1); to >= 0) showBoardLine(-1, to);
        });
        add(TR("Previous marked move"), TR("Board"), [this] {
            page_ = Page::Board;
            if (const int to = judgedPly(-1); to >= 0) showBoardLine(-1, to);
        });
        add(TR("Copy PGN with the analysis"), TR("Board"), [this] {
            ImGui::SetClipboardText(
                pgnWithAnalysis(board_.tree, board_.chess960, board_.reviews.front(), board_.judged).c_str());
        });
    }
    add(TR("The game's review"), TR("Board"), [this] {
        page_           = Page::Board;
        board_.open_tab = 3;
    });
    addNotationCommands(add);  // what the notation shows beside a tournament engine's moves (#87)
    add(appearance::current().figurines ? TR("Letters in the notation") : TR("Figurines in the notation"), TR("Board"),
        [this] {
            auto s      = appearance::current();
            s.figurines = !s.figurines;
            applyAppearance(s);
        });
    if (board_.line >= 0) {
        add(TR("Back to the game"), TR("Board"), [this] { showBoardLine(-1, boardMainPly()); });
    }
    // The study Board's layout (#191): the others than the one in use.
    if (chessBoard()) {
        using views::BoardLayout;
        for (const auto l : {BoardLayout::Tabs, BoardLayout::Stack, BoardLayout::Side, BoardLayout::Middle}) {
            if (l == view().layout()) continue;
            add(trf("Layout: {}", views::layoutName(l)), TR("Board"), [this, l] {
                setBoardLayout(l);
                page_ = Page::Board;
            });
        }
        // The overlays (#194): their bar, and each, as their buttons allow them.
        add(board_.overlay_bar ? TR("Hide the overlays' bar") : TR("Show the overlays' bar"), TR("Board"), [this] {
            board_.overlay_bar = !board_.overlay_bar;
            page_              = Page::Board;
        });
        // The evaluation bar beside the board (#246), as its menu and Settings › Appearance change it.
        add(appearance::current().eval_bar ? TR("Hide the evaluation bar") : TR("Show the evaluation bar"), TR("Board"),
            [this] {
                setEvalBar(!appearance::current().eval_bar);
                page_ = Page::Board;
            });
        if (!overlaysLocked()) {
            const char* names[] = {TR("Attacked"),     TR("Undefended"), TR("Control"), TR("Mobility"),
                                   TR("Weak squares"), TR("Pawns"),      TR("Path"),    TR("Picked piece")};
            for (int i = 0; i < overlays::LAYERS; ++i) {
                const unsigned bit = 1u << i;
                if (bit == overlays::Verdict && (engine_game_ || sessionGuideTopic())) continue;
                const bool on = view().overlays & bit;
                add(on ? trf("Overlay off: {}", names[i]) : trf("Overlay: {}", names[i]), TR("Board"), [this, bit] {
                    auto v = view();
                    v.overlays ^= bit;
                    replaceView(v);
                    page_ = Page::Board;
                });
            }
        }
    }
    if (live_slot_ >= 0 && live_slot_ < static_cast<int>(slot_views_.size()) &&
        slot_views_[static_cast<std::size_t>(live_slot_)].state.has_game) {
        add(TR("Analyse the game followed"), name, [this] { analyseLiveGame(live_slot_); });
    }
    if (replay_) add(TR("Analyse the game shown"), name, [this] { analyseReplay(); });
    add(TR("Test suites"), "", page(Page::Suites));
    add(TR("Ratings"), "", page(Page::Ratings));
    addChessCommands(add, page);  // the views, the Chess space's pages, Lichess, the databases' searches
    const auto ratings_tab = [&](const char* label, int index) {
        add(shown(label), TR("Ratings"), [this, index, go = page(Page::Ratings)] {
            go();
            ratings_tab_request_ = index;
        });
    };
    ratings_tab(TR("Rating list###rt_list"), 0);
    ratings_tab(TR("Engine###rt_engine"), 1);
    ratings_tab(TR("Head to head###rt_h2h"), 2);
    ratings_tab(TR("Progress###rt_progress"), 3);
    add(TR("Log"), "", page(Page::Log));
    add(TR("Settings"), "", page(Page::Settings));
    add(TR("Copy the version"), TR("Settings"), [this] { copyVersion(); });
    add(TR("Report a problem…"), TR("Settings"), [this] { reportProblem(); });
    add(TR("Open the profile folder"), TR("Settings"), [this] { ui::openPath(storage_.root()); });
    add(TR("Open the tournaments folder"), TR("Settings"), [this] { ui::openPath(storage_.runsDir()); });
    add(TR("Change the tournaments folder…"), TR("Settings"), [this] { applyFix(changeTournamentsFolderFix()); });
    if (const auto* release = update::notice(updates_, FCG_VERSION)) {
        add(trf("Download page of RookStudio {}", release->version), TR("Settings"),
            [url = release->url] { SDL_OpenURL(url.c_str()); });
    }
    add(TR("Software rendering"), TR("Settings"), page(Page::Settings));  // the checkbox and what draws the window
    // Appearance: its section of Settings, then its choices made at once (the board of the theme in use).
    add(TR("Appearance: board colours, pieces, move sounds"), TR("Settings"), [this, go = page(Page::Settings)] {
        go();
        scroll_to_appearance_ = true;
    });
    for (const auto& p : appearance::boardPresets()) {
        add(trf("Board colours: {}", TR(p.name)), TR("Settings"), [this, &p] {
            auto s       = appearance::current();
            auto& board  = s.board(ui::currentTheme());
            board.preset = p.id;
            board.custom = p.colours;
            applyAppearance(s);
        });
    }
    for (const auto& p : appearance::pieceSets()) {
        add(trf("Pieces: {}", p.name), TR("Settings"), [this, id = p.id] {
            auto s   = appearance::current();
            s.pieces = id;
            applyAppearance(s);
        });
    }
    // The remote machines: their section of Settings, a new one, and each one's test.
    add(TR("Machines"), TR("Settings"), [this, go = page(Page::Settings)] {
        go();
        scroll_to_machines_ = true;
    });
    add(TR("Add a machine"), TR("Settings"), [this, go = page(Page::Settings)] {
        go();
        addMachine();
        scroll_to_machines_ = true;
    });
    for (const auto& m : machines_) {
        add(trf("Test the connection to {}", m.name), TR("Machines"), [this, go = page(Page::Settings), id = m.id] {
            go();
            machine_open_       = id;
            scroll_to_machines_ = true;
            startMachineJob(id, MachineJob::Kind::Test);
        });
        if (!m.engines.empty()) {
            add(trf("Check the engines on {}", m.name), TR("Machines"), [this, go = page(Page::Settings), id = m.id] {
                go();
                machine_open_                      = id;
                scroll_to_machines_                = true;
                machine_activity_[id].open_engines = true;
                startMachineJob(id, MachineJob::Kind::Engines);
            });
        }
        // The library's engines: copied to the machine when they have no path there, replaced when the build there
        // is another one.
        for (const auto& e : engines_) {
            if (e.inactive) continue;
            const auto* there = m.engine(e.name);
            if (!there || there->path.empty()) {
                add(trf("Copy {} to {}", e.name, m.name), TR("Machines"),
                    [this, id = m.id, name = e.name] { offerEngineCopy(id, name); });
            } else if (!there->remote_hash.empty() && there->remote_hash != there->local_hash) {
                add(trf("Replace {} on {} with this computer's build", e.name, m.name), TR("Machines"),
                    [this, id = m.id, name = e.name] { offerEngineCopy(id, name); });
            }
        }
    }
    add(TR("Pieces: your own folder…"), TR("Settings"),
        [this] { dialogs_.openFolder(Dialogs::Purpose::PieceFolder, appearance::current().piece_folder); });
    add(appearance::current().sounds ? TR("Turn the move sounds off") : TR("Turn the move sounds on"), TR("Settings"),
        [this] {
            auto s   = appearance::current();
            s.sounds = !s.sounds;
            applyAppearance(s);
        });
    add(appearance::current().engine_logos ? TR("Hide the engines' logos") : TR("Show the engines' logos"),
        TR("Settings"), [this] {
            auto s         = appearance::current();
            s.engine_logos = !s.engine_logos;
            applyAppearance(s);
        });
    // The logo of the engine whose card is open.
    if (page_ == Page::Engines && selected_engine_ >= 0 && selected_engine_ < static_cast<int>(engines_.size())) {
        add(trf("Choose a logo for {}…", engines_[static_cast<std::size_t>(selected_engine_)].name), TR("Engines"),
            [this] {
                dialogs_.openFile(Dialogs::Purpose::EngineLogo,
                                  {{TR("Pictures (PNG, JPEG, SVG)"), "png;jpg;jpeg;svg"}, {TR("All files"), "*"}});
            });
    }
    add(setup_.nav_buttons ? TR("Hide the navigation buttons under the boards")
                           : TR("Show the navigation buttons under the boards"),
        TR("Settings"), [this] {
            setup_.nav_buttons = !setup_.nav_buttons;
            saveSetupSoon();
        });

    // The tournaments of the home page: one opens as its Open button does.
    for (const auto& s : tournaments_) {
        add(s.spec.name, fmt::format("{} · {}", TR("Tournament"), folderDate(s.dir)), [this, dir = s.dir] {
            openTournament(dir);
            if (!start_error_.empty()) page_ = Page::Home;  // where the reason is shown
        });
    }
    // The engines, each on its card of the Engines page, and the books.
    for (std::size_t i = 0; i < engines_.size(); ++i) {
        const auto& e = engines_[i];
        add(e.name, e.inactive ? fmt::format("{} · {}", TR("Engines"), TR("Inactive")) : std::string(TR("Engines")),
            [this, i] {
                page_            = Page::Engines;
                selected_engine_ = static_cast<int>(i);
                engine_marked_.clear();
            });
    }
    for (std::size_t i = 0; i < books_.size(); ++i) {
        add(books_[i].name, TR("Books"), [this, i] {
            page_          = Page::Books;
            selected_book_ = static_cast<int>(i);
            book_item_     = -1;
        });
    }
    // The guide's sections, by their titles in the interface's language, and its search with what was typed.
    if (const auto* en = guide::doc("en")) {
        const auto code = guide::currentCode();
        for (std::size_t i = 1; i < en->headings.size(); ++i) {
            const auto s = guide::shown(code, i);
            if (!s.heading) continue;
            add(trf("Guide: {}", s.heading->title), TR("Guide"), [this, id = en->headings[i].id] { guide_.open(id); });
        }
    }
    if (!palette_query_.empty()) {
        add(trf("Search the guide for “{}”", palette_query_), TR("Guide"),
            [this, q = palette_query_] { guide_.search(q); });
        out.back().fallback = true;
    }
    return out;
}

void App::drawPalette() {
    // F1: the guide at what is under the mouse, or at the page shown, also from a text field (none uses it).
    if (ImGui::IsKeyPressed(ImGuiKey_F1, false)) toggleGuide();

    // Ctrl+K, but not while a text field has the keys, nor over another popup or dialog: opening this one would close
    // it.
    const bool ctrl_k = keys::pressedAnywhere("palette");
    if (ctrl_k && keyboard::available()) {
        palette_query_.clear();
        palette_request_ = true;
        palette_square_  = board_hover_;  // "This manoeuvre": the man under the mouse
    }
    if (palette_request_) {
        palette_request_   = false;
        palette_selected_  = 0;
        tournaments_dirty_ = true;  // the list of the home page, read again
        ImGui::OpenPopup("##palette");
    }

    // A column in the middle of the window, near its top.
    const auto* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(
        ImVec2(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f, viewport->WorkPos.y + viewport->WorkSize.y * 0.12f),
        ImGuiCond_Always, ImVec2(0.5f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(std::min(px(640), viewport->WorkSize.x - px(32)), 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(12), px(12)));
    const bool open = ImGui::BeginPopup("##palette", ImGuiWindowFlags_NoMove);
    ImGui::PopStyleVar();
    if (!open) return;
    refreshTournaments();

    std::function<void()> chosen;
    bool close = ImGui::IsKeyPressed(ImGuiKey_Escape, false) || (ctrl_k && !ImGui::IsWindowAppearing());

    // The search field keeps the keys: Up and Down move in the list (the history callback keeps them from the
    // navigation), Enter runs the line chosen.
    // Not while the mouse is down: it may be clicking a line, which needs the press and the release.
    if (ImGui::IsWindowAppearing() || (!ImGui::IsAnyItemActive() && !ImGui::IsMouseDown(ImGuiMouseButton_Left)))
        ImGui::SetKeyboardFocusHere();
    char buffer[256];
    const auto n = std::min(palette_query_.size(), sizeof(buffer) - 1);
    std::copy_n(palette_query_.data(), n, buffer);
    buffer[n] = 0;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputTextWithHint("##palette_search", TR("A page, an engine, a tournament, an action…"), buffer,
                                 sizeof(buffer), ImGuiInputTextFlags_CallbackHistory,
                                 [](ImGuiInputTextCallbackData*) { return 0; })) {
        palette_query_    = buffer;
        palette_selected_ = 0;
    }

    const auto entries = paletteEntries();
    std::vector<std::string> labels, wheres;
    labels.reserve(entries.size());
    wheres.reserve(entries.size());
    for (const auto& e : entries) {
        labels.push_back(e.label);
        wheres.push_back(e.where);
    }
    auto order = palette::rank(palette_query_, labels, &wheres);
    // The guide's search holds what is typed word for word, so it matches best: it goes after the entries that match,
    // so that Enter runs "Puzzles: Fork · 1400-1600" for "puzzles fork 1400-1600" rather than a search.
    std::stable_partition(order.begin(), order.end(),
                          [&](int i) { return !entries[static_cast<std::size_t>(i)].fallback; });
    const int matches = static_cast<int>(order.size());

    bool moved = false;
    if (matches > 0) {
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) palette_selected_++, moved = true;
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) palette_selected_--, moved = true;
        if (ImGui::IsKeyPressed(ImGuiKey_PageDown)) palette_selected_ += 10, moved = true;
        if (ImGui::IsKeyPressed(ImGuiKey_PageUp)) palette_selected_ -= 10, moved = true;
    }
    palette_selected_ = std::clamp(palette_selected_, 0, std::max(0, matches - 1));
    // Alt+Enter: a key for the command chosen (#226), on Settings > Keys.
    if (matches > 0 && chessBoard() && ImGui::GetIO().KeyAlt && keyboard::enterPressed()) {
        const auto& e = entries[static_cast<std::size_t>(order[static_cast<std::size_t>(palette_selected_)])];
        if (!e.fallback) {
            keys_capture_   = KeyCapture{{}, true, e.label, e.where, {}, {}};
            scroll_to_keys_ = true;
            page_           = Page::Settings;
            close           = true;
        }
    } else if (matches > 0 && keyboard::enterPressed()) {
        chosen = entries[static_cast<std::size_t>(order[static_cast<std::size_t>(palette_selected_)])].run;
    }

    ImGui::Spacing();
    if (matches == 0) {
        ImGui::TextDisabled("%s", TR("Nothing matches."));
    } else {
        // Twelve lines in sight, the others scrolled to.
        const float line = ImGui::GetTextLineHeightWithSpacing();
        ImGui::BeginChild("##palette_list", ImVec2(0, line * static_cast<float>(std::min(matches, 12))),
                          ImGuiChildFlags_None, ImGuiWindowFlags_NoNav);
        auto* dl          = ImGui::GetWindowDrawList();
        const ImU32 text  = ImGui::GetColorU32(ImGuiCol_Text);
        const ImU32 muted = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        const float gap   = px(16);
        ImGuiListClipper clipper;
        clipper.Begin(matches);
        if (moved) clipper.IncludeItemByIndex(palette_selected_);
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const auto& e = entries[static_cast<std::size_t>(order[static_cast<std::size_t>(row)])];
                ImGui::PushID(row);
                if (ImGui::Selectable("##line", row == palette_selected_)) chosen = e.run;
                if (moved && row == palette_selected_) ImGui::SetScrollHereY();
                ImGui::PopID();

                // The name on the left, where it belongs on the right; a long name stops before it.
                const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
                const float pad   = ImGui::GetStyle().FramePadding.x * 0.5f;
                // The key you gave it (#226), before where it belongs.
                std::string right = e.where;
                for (const auto& k : keys::current().palette)
                    if (k.label == e.label && k.where == e.where)
                        right = keyboard::name(k.chord) + (right.empty() ? "" : "  ·  " + right);
                const float where = right.empty() ? 0.0f : ImGui::CalcTextSize(right.c_str()).x;
                if (where > 0) dl->AddText(ImVec2(max.x - pad - where, min.y), muted, right.c_str());
                const ImVec4 clip(min.x, min.y, max.x - pad - where - (where > 0 ? gap : 0.0f), max.y);
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(min.x + pad, min.y), text, e.label.c_str(),
                            nullptr, 0.0f, &clip);
            }
        }
        ImGui::EndChild();
    }

    if (chosen) close = true;
    if (close) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
    // Once the palette is closed: an action may open a popup or a dialog of its own.
    if (chosen) chosen();
}

}  // namespace fcg
