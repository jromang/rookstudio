// RookStudio's entries of the command palette (Ctrl+K), out of App::paletteEntries() so that it stays as fastchess-gui
// writes it and its releases merge without conflicts (#108). Each function is called where its entries were among
// fastchess-gui's, made with the same add() and page(): the palette lists the same entries, in the same order.

#include <algorithm>
#include <future>
#include <optional>
#include <string>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/course.hpp>

#include "analysis_projects_page.hpp"
#include "app.hpp"
#include "assistant_service.hpp"
#include "board_session.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "lichess_arenas_page.hpp"
#include "lichess_bot_page.hpp"
#include "lichess_months.hpp"
#include "lichess_tv_page.hpp"
#include "live_guess.hpp"
#include "notation_view.hpp"
#include "play_rules.hpp"
#include "repertoire_training_page.hpp"
#include "training_page.hpp"
#include "ui.hpp"

namespace fcg {

void App::addEndgameCheckCommands(const PaletteAdd& add, const tour::TournamentState* t, const std::string& name) {
    // The endgames of a finished tournament against the tables (#94), as its menu offers: the one shown, the last
    // finished.
    {
        std::vector<std::pair<std::filesystem::path, std::string>> sources;
        const bool shown_done = t && !run_->running() && !(unfinished_ && unfinished_->dir == t->dir());
        if (shown_done) sources.emplace_back(t->dir(), name);
        const auto busy = run_->running() && t ? t->dir() : std::filesystem::path();
        for (const auto* s : home::lastFinished(tournaments_, home::LAST_FINISHED, busy))
            if (!shown_done || s->dir != t->dir()) sources.emplace_back(s->dir, s->spec.name);
        for (const auto& source : sources)
            add(TR("Check the endgames against the tables"),
                fmt::format("{} · {}", source.second, folderDate(source.first)),
                [this, dir = source.first] { startEndgameCheck(dir); });
    }
}

void App::addAnalysisCommands(const PaletteAdd& add) {
    // Several engines side by side in the study Board's analysis (#78): each gesture of its tab. None for a variant's
    // game (#215), which no engine of chess's analyses.
    if (chessBoard() && !board_.variantGame()) {
        loadBoardSettings();
        const auto list   = analysisEngines(board_.settings);
        const auto at_tab = [this] {
            toStudyBoard();
            board_side_tab_ = 1;
        };
        const auto index = [this](const std::string& name) -> std::optional<std::size_t> {
            const auto now = analysisEngines(board_.settings);
            for (std::size_t i = 0; i < now.size(); ++i)
                if (now[i].engine == name) return i;
            return std::nullopt;
        };
        if (list.size() < MAX_SIDE_ENGINES) {
            add(TR("Add an engine to the analysis…"), TR("Board"), [this, at_tab] {
                at_tab();
                side_menu_open_ = true;
            });
            for (const auto& e : engines_) {
                if (e.inactive ||
                    std::any_of(list.begin(), list.end(), [&](const auto& s) { return s.engine == e.name; }))
                    continue;
                add(trf("Analyse with {} too", e.name), TR("Board"), [this, at_tab, name = e.name] {
                    at_tab();
                    (void)addSideEngine(name);
                });
            }
        }
        for (std::size_t k = 0; k < list.size(); ++k) {
            const auto& name = list[k].engine;
            if (k > 0) {
                add(trf("Make {} first in the analysis", name), TR("Board"), [this, at_tab, index, name] {
                    at_tab();
                    if (const auto i = index(name)) moveSideEngine(*i, 0);
                });
            }
            if (list.size() > 1) {
                add(trf("Remove {} from the analysis", name), TR("Board"), [this, index, name] {
                    if (const auto i = index(name)) removeSideEngine(*i);
                });
            }
            add(trf("{} in the analysis: lines, threads, hash…", name), TR("Board"), [this, at_tab, index, name] {
                at_tab();
                if (const auto i = index(name)) side_engine_menu_ = static_cast<int>(*i);
            });
        }
        add(TR("The analysis's threads…"), TR("Board"), [this, at_tab] {
            at_tab();
            side_threads_open_ = true;
        });
        // An engine kept on a position, the next move, every move, the lines copied (#198).
        if (!list.empty()) {
            const auto& first = list.front().engine;
            const auto it     = board_.holds.find(first);
            const bool kept   = it != board_.holds.end() && it->second.kept.has_value();
            add(kept ? trf("Let {} follow the board again", first) : trf("Keep {} on this position", first),
                TR("Board"), [this, at_tab] {
                    at_tab();
                    keepEngine(0);
                });
            for (std::size_t k = 0; k < list.size(); ++k) {
                const auto h = board_.holds.find(list[k].engine);
                if (h != board_.holds.end() && h->second.kept)
                    add(trf("Back to the position {} is kept on", list[k].engine), TR("Board"), [this, at_tab, k] {
                        at_tab();
                        backToKept(k);
                    });
            }
            add(TR("Without the best move"), TR("Board"), [this, at_tab] {
                at_tab();
                const auto shown  = analysisPosition(board_.game, board_.chess960, board_.ply);
                const auto* a     = sideAnalyser(0);
                const auto target = engineTarget(analysisEngines(board_.settings).front().engine, shown);
                if (a && a->position() == target && !a->lines().empty() && !a->lines().front().pv.empty())
                    excludeMove(0, a->lines().front().pv.front());
                else
                    boardToast(TR("No line yet: Alt+A first"));
            });
            add(TR("Every legal move evaluated"), TR("Board"), [this, at_tab] {
                at_tab();
                allMoves(0);
            });
            add(TR("Copy the lines"), TR("Board"), [this] { copyEngineLines(0, false); });
            add(TR("Copy the lines in English"), TR("Board"), [this] { copyEngineLines(0, true); });
        }
    }
}

void App::addNotationCommands(const PaletteAdd& add) {
    // What the study Board's notation shows beside a tournament engine's moves (#87, mockup M12, board 8).
    if (chessBoard() && hasPlayerEvaluations(board_.tree.main)) {
        const char* beside[] = {TR("Beside the moves: the engines' evaluation and depth"),
                                TR("Beside the moves: their evaluation, depth and time"),
                                TR("Beside the moves: nothing")};
        for (int i = 0; i < 3; ++i) {
            if (static_cast<int>(engineTags()) == i) continue;
            add(beside[i], TR("Notation"), [this, i] {
                board_.settings.engine_tags = i;
                saveBoardSettings();
            });
        }
    }
}

void App::addChessCommands(const PaletteAdd& add, const PalettePage& page) {
    addVoiceCommands(add);  // the moves said aloud (#250, view_voice.cpp)
    // The views, and the pages of every view: a page of another view takes it there (followPage).
    for (int i = 0; i < static_cast<int>(views_.size()); ++i)
        add(trf("View: {}", views_[static_cast<std::size_t>(i)].name), fmt::format("Ctrl+{}", i + 1),
            [this, i] { switchView(i); });
    add(TR("Edit the views…"), TR("Settings"), [this] { openViewsSheet(view_); });
    // The rail folded away, and back (#251): the one that applies; none on the big screen, which has no rail.
    if (!big_.on) {
        add(rail_folded_ ? TR("Unfold the rail") : TR("Fold the rail"), keys::name("rail"),
            [this] { foldRail(!rail_folded_); });
    }
    addEboardCommands(add);  // an electronic board (#132)
    // Each with the view it opens in: the view shown when it holds the page, else the first that does.
    const auto where = [this](Page p) -> std::string {
        const auto root = rootOf(p);
        if (!root || view().holds(*root)) return view().name;
        for (const auto& v : views_)
            if (v.holds(*root)) return v.name;
        return TR("in no view");
    };
    add(TR("Home"), where(Page::ChessHome), page(Page::ChessHome));
    add(TR("Databases"), where(Page::Databases), page(Page::Databases));
    // A database's maintenance (#88, M13, board 1): of the database chosen, else of the first of the user's.
    add(TR("Duplicate games"), where(Page::Databases), [this] { openCare(db_selected_, CarePart::Duplicates); });
    add(TR("Players' names"), where(Page::Databases), [this] { openCare(db_selected_, CarePart::Names); });
    add(TR("FIDE's rating list"), where(Page::Databases), [this] { openCare(db_selected_, CarePart::Names); });
    // FIDE's list browsed in place (#225): its players ranked by federation, women, juniors, seniors, rises.
    add(TR("FIDE list"), where(Page::Databases), [this] { openFideBrowse(); });
    add(TR("Check the database"), where(Page::Databases), [this] {
        openCare(db_selected_, CarePart::Checks);
        if (care_) care_->start_check = true;
    });
    add(TR("Compact the database"), where(Page::Databases), [this] { openCare(db_selected_, CarePart::Checks); });
    // The ECO codes and opening names filled in (#162): Maintenance › What the games say, its preview open.
    add(TR("Fill in the ECO and the opening…"), where(Page::Databases), [this] {
        openCare(db_selected_, CarePart::Games);
        care_eco_open_ = true;
    });
    // The themes of the games (#162): the list's Themes tab, of the database chosen, else of the first.
    add(TR("Themes of this database"), where(Page::Databases), [this] {
        page_ = Page::Databases;
        if (db_selected_ < 0 || db_selected_ >= static_cast<int>(shelf().entries().size())) db_selected_ = 0;
        if (shelf().entries().empty()) return;
        care_.reset();
        db_list_        = true;
        db_tournaments_ = false;
        db_names_tab_   = THEMES_TAB;
    });
    // A database's texts (#163): a new one, its introduction read; of the database chosen, else of the first.
    const auto textsOf = [this]() -> std::optional<std::size_t> {
        auto& dbs = shelf();
        if (dbs.entries().empty()) return std::nullopt;
        if (db_selected_ < 0 || db_selected_ >= static_cast<int>(dbs.entries().size())) db_selected_ = 0;
        const auto i = static_cast<std::size_t>(db_selected_);
        page_        = Page::Databases;
        if (dbs.entries()[i].source) {
            db_list_ = false;
            db_texts_said_ =
                TR("A tournament's games or a file read without a copy keep no text: import them "
                   "into a database of yours first.");
            db_texts_said_at_ = ImGui::GetTime();
            return std::nullopt;
        }
        return i;
    };
    add(TR("New text in this database"), where(Page::Databases), [this, textsOf] {
        if (const auto i = textsOf()) openTextEditor(*i, std::nullopt);
    });
    add(TR("Read the introduction"), where(Page::Databases), [this, textsOf] {
        const auto i = textsOf();
        if (!i) return;
        const auto* t = databaseTexts(*i, true);
        if (t && t->texts.intro()) {
            openTextReader(*i, *t->texts.intro());
        } else {
            db_list_          = false;
            db_texts_said_    = TR("This database has no introduction yet: New text… (Ctrl+N) writes one.");
            db_texts_said_at_ = ImGui::GetTime();
        }
    });
    // The database itself (#157, M18, board 5): of the database chosen.
    const bool own = db_selected_ >= 0 && db_selected_ < static_cast<int>(shelf().entries().size()) &&
                     !shelf().entries()[static_cast<std::size_t>(db_selected_)].source;
    if (own) {
        add(TR("Rename the database · F2"), where(Page::Databases), [this, go = page(Page::Databases)] {
            go();
            db_list_         = false;
            db_renaming_     = true;
            const auto& name = shelf().entries()[static_cast<std::size_t>(db_selected_)].name;
            db_rename_.fill(0);
            std::copy_n(name.begin(), std::min(name.size(), db_rename_.size() - 1), db_rename_.begin());
        });
        add(TR("Delete the database…"), where(Page::Databases), [this, go = page(Page::Databases)] {
            go();
            db_list_     = false;
            db_deleting_ = true;
        });
        add(TR("Back up the database…"), where(Page::Databases),
            [this] { askBackup(static_cast<std::size_t>(db_selected_)); });
        // The report (#165): on the list's filter while a filtered list is shown, else on the whole database.
        if (page_ == Page::Databases && db_list_ && db_filter_[0]) {
            add(TR("Report on this filter"), TR("Databases"), [this] { openListReport(true); });
            // The quality of the moves of its most present players (#175), analysed in the background.
            add(TR("Analyse the games of this filter"), TR("Databases"), [this] {
                openListReport(true);
                if (db_report_) db_report_->quality_start = true;
            });
        }
        add(TR("Report on this database"), where(Page::Databases), [this] { openListReport(false); });
    }
    add(TR("Restore a backup…"), where(Page::Databases), [this] {
        dialogs_.openFile([this](const std::string& path) { startRestore(std::filesystem::path(path)); },
                          {{"Backup", "zip"}});
    });
    add(TR("Find databases…"), where(Page::Databases), [this, go = page(Page::Databases)] {
        go();
        db_list_ = false;
        startFindDatabases({});
    });
    // A chess.com player's games (#239), and the new ones of those followed.
    add(TR("Games of a chess.com player…"), where(Page::Databases), [this] { openChesscomSheet({}); });
    loadChesscom();
    for (const auto& f : chesscom_followed_)
        add(trf("New chess.com games of {}", f.name), where(Page::Databases), [this, player = f.name] {
            page_    = Page::Databases;
            db_list_ = false;
            startChesscomNew(player);
        });
    // An event's games prepared, then typed one after the other (#166, M24, board 2).
    add(TR("Prepare an event's games…"), where(Page::Databases), [this, go = page(Page::Databases)] {
        go();
        openEventSheet();
    });
    loadEvents();
    for (std::size_t e = 0; e < events_.size(); ++e) {
        const bool present = std::any_of(shelf().entries().begin(), shelf().entries().end(),
                                         [&](const auto& entry) { return entry.folder == events_[e].folder; });
        if (!present) continue;
        add(trf("Type the next game of {}", events_[e].spec.event), events_[e].database, [this, e] {
            if (!typeNextEventGame(e, true)) boardToast(trf("Every game of “{}” has its moves", events_[e].spec.event));
        });
        if (events_[e].swiss)
            add(trf("Add a round to {}…", events_[e].spec.event), events_[e].database,
                [this, e, go = page(Page::Databases)] {
                    go();
                    openEventSheet(e);
                });
    }
    // The game list's chosen games (#156, M18, board 1), while a list is shown.
    if (page_ == Page::Databases && db_list_) {
        add(db_show_deleted_ ? TR("Hide the deleted games") : TR("Show the deleted games"), TR("Databases"),
            [this] { db_show_deleted_ = !db_show_deleted_; });
        add(TR("Copy the chosen games to another database…"), TR("Databases"), [this] { db_copy_asked_ = 1; });
        add(TR("Move the chosen games to another database…"), TR("Databases"), [this] { db_copy_asked_ = 2; });
        add(TR("Delete the chosen games"), TR("Databases"), [this] { db_delete_asked_ = true; });
        add(TR("Mark the chosen games…"), TR("Databases"), [this] { db_mark_asked_ = true; });
        add(TR("File in a theme… · Ctrl+T"), TR("Databases"), [this] {
            db_file_theme_asked_ = true;
            db_names_tab_        = 0;
        });
        add(TR("Edit the headers of the chosen games…"), TR("Databases"), [this] { db_headers_asked_ = true; });
        add(TR("Clean the chosen games… · N"), TR("Databases"), [this] { db_clean_asked_ = true; });
        // The chosen games, else the filter, annotated with earlier games (#188).
        add(TR("Annotate with earlier games…"), TR("Databases"), [this] { db_earlier_asked_ = true; });
        // The chosen games merged into the Board's game; the one chosen compared with it (#189).
        add(TR("Merge into the Board's game"), TR("Databases"), [this] { db_merge_asked_ = true; });
        add(TR("Compare with the Board's game"), TR("Databases"), [this] { db_compare_asked_ = true; });
        add(TR("The database's players"), TR("Databases"), [this] {
            db_names_tab_   = 2;
            db_tournaments_ = false;
        });
        add(TR("The database's annotators"), TR("Databases"), [this] {
            db_names_tab_   = 3;
            db_tournaments_ = false;
        });
        add(TR("The database's sources"), TR("Databases"), [this] {
            db_names_tab_   = 4;
            db_tournaments_ = false;
        });
        add(TR("The database's teams"), TR("Databases"), [this] {
            db_names_tab_   = 5;
            db_tournaments_ = false;
        });
        if (db_undo_) add(trf("Undo: {}", db_undo_->what), TR("Databases"), [this] { undoListChange(); });
    }
    add(TR("Put this game into the scratch database"), where(Page::Board), [this] { boardToScratch(); });
    add(TR("Mark this position critical · Alt+K"), where(Page::Board), [this] { boardToggleCritical(); });
    // The game shown filed in a theme of the user's (#162).
    if (page_ == Page::Board && board_origin_ && !board_origin_->linked)
        add(TR("File this game in a theme… · Ctrl+T"), TR("Board"), [this] {
            auto& dbs = shelf();
            for (std::size_t i = 0; i < dbs.entries().size(); ++i)
                if (dbs.entries()[i].folder == board_origin_->folder) openFileTheme(i, {board_origin_->id});
        });
    // Through a long game (#187).
    if (page_ == Page::Board && chessBoard()) {
        add(TR("Go to a move… · Ctrl+G"), TR("Board"), [this] {
            board_.go_open    = true;
            board_.find_open  = false;
            board_.find_focus = true;
            board_.go_text.fill(0);
        });
        add(TR("Find in the game… · Ctrl+F"), TR("Board"), [this] {
            board_.find_open  = true;
            board_.go_open    = false;
            board_.find_focus = true;
        });
        add(TR("Clean the game…"), TR("Board"), [this] {
            closeBoardMerge();
            closeCompare();
            board_.clean_open   = true;
            board_.earlier_open = false;
            board_.game_tab     = 0;
        });
        // The strongest earlier games of its line written into it, its novelty marked (#188).
        add(TR("Annotate with earlier games…"), TR("Board"), [this] { openBoardEarlier(); });
        // Other games merged into this one, or compared with it side by side (#189).
        add(TR("Merge a game…"), TR("Board"), [this] { openBoardMerge(); });
        add(TR("Compare with…"), TR("Board"), [this] { openComparePick(); });
        // A video made elsewhere, attached to the game and synced to its moves (#186).
        add(TR("Attach a video…"), TR("Board"), [this] { askAttachVideo(); });
        if (!video_.key.empty() && (video_.closed || video_.folded))
            add(TR("Show the video"), TR("Board"), [this] {
                if (video_.closed) openVideoPanel(true);
                video_.folded = false;
            });
        // A lesson recorded on the board (#186): recorded, paused, its chapters; played back chapter by chapter.
        add(lesson_rec_ ? TR("Stop recording the lesson") : TR("Record a lesson"), TR("Board"),
            [this] { toggleLessonRecording(); });
        if (lesson_rec_) {
            add(lesson_rec_->recorder->paused() ? TR("Resume the recording") : TR("Pause the recording"), TR("Board"),
                [this] { pauseLessonRecording(); });
            add(TR("A new chapter of the lesson"), TR("Board"), [this] { newLessonChapter(); });
        }
        if (videoShown() && video_.lesson_mode) {
            add(TR("Next chapter"), TR("Board"), [this] { lessonChapterStep(1); });
            add(TR("Previous chapter"), TR("Board"), [this] { lessonChapterStep(-1); });
        }
        if (video_.media.lesson && !lesson_rec_) {
            add(TR("Remove the lesson…"), TR("Board"), [this] { askRemoveLesson(); });
            if (video_.media.video)
                add(video_.lesson_mode ? TR("Play the video instead of the lesson")
                                       : TR("Play the lesson instead of the video"),
                    TR("Board"), [this] { setLessonMode(!video_.lesson_mode); });
        }
        if (videoShown() && !video_.lesson_mode) {
            add(video_.sync ? TR("Stop syncing the video to the moves") : TR("Sync the video to the moves"),
                TR("Board"), [this] { setVideoSync(!video_.sync); });
            add(TR("Play or pause the video · Space"), TR("Board"), [this] {
                auto& player = *video_.player;
                player.playing() ? player.pause() : player.play();
            });
        }
        // A score sheet typed (#166, M24, board 1).
        if (repairShown()) add(TR("Repair the waiting moves"), TR("Board"), [this] { board_.repair_hidden = false; });
        if (board_.ply > 0) {
            const int owner = ownerOf(board_.tree, board_.line, board_.ply - 1);
            // The move's comment in another language (#190): its editor, the language list open.
            add(TR("Comment in another language…"), TR("Board"), [this] {
                boardComment(false);
                openCommentLangCard();
            });
            add(TR("Insert two moves before this one"), TR("Board"), [this, owner] {
                const int ply = board_.ply;
                showBoardLine(board_.line, ply - 1);
                openMoveFieldFor(BoardPage::MoveFor::Insert, owner, ply - 1);
            });
            add(TR("Remove this move and its reply"), TR("Board"), [this, owner] { removePair(owner, board_.ply); });
            add(TR("Retype this move…"), TR("Board"), [this, owner] {
                const auto shown = lineOf(board_.tree, owner);
                const int ply    = board_.ply;
                if (ply >= 1 && ply <= static_cast<int>(shown.moves.size()))
                    openMoveFieldFor(BoardPage::MoveFor::Retype, owner, ply - 1,
                                     localSan(shown.moves[static_cast<std::size_t>(ply - 1)].san) + " ");
            });
        }
        add(TR("Into the variation · ↓"), TR("Board"), [this] {
            if (const auto into = enterVariation(board_.tree, board_.line, board_.ply))
                showBoardLine(into->first, into->second);
        });
        // The annotator's tools (#183, M24, board "Annotator").
        const auto key = [](const char* id) {
            const auto k = keys::name(id);
            return k.empty() ? std::string() : " · " + k;
        };
        if (!board_.tree.variations.empty()) {
            add(TR("Fold all variations"), TR("Board"), [this] { boardFoldAll(true); });
            add(TR("Fold all but this line") + key("fold_others"), TR("Board"), [this] { boardFoldOthers(); });
            add(TR("Unfold all variations"), TR("Board"), [this] { boardFoldAll(false); });
            add(TR("Fold or unfold this variation") + key("fold_variation"), TR("Board"), [this] { boardFoldHere(); });
        }
        if (sheetBoard()) add(TR("Play a null move") + key("null_move"), TR("Board"), [this] { boardNullMove(); });
        if (board_.ply > 0) {
            add(TR("Mark a diagram after this move") + key("diagram"), TR("Board"), [this] { boardToggleDiagram(); });
            const int owner = ownerOf(board_.tree, board_.line, board_.ply - 1);
            if (sheetBoard() && owner < 0)
                add(TR("The game starts here"), TR("Board"), [this] { boardStartHere(board_.ply); });
            // The author's question on this move of the game (#130).
            if (sheetBoard() && owner < 0)
                add(study::questionOf(board_.tree.main.moves[static_cast<std::size_t>(board_.ply - 1)].notes)
                        ? TR("Edit the question on this move…")
                        : TR("Ask a question here…"),
                    TR("Board"), [this] { openQuestionEditor(board_.ply); });
            if (sheetBoard() && owner >= 0)
                add(TR("Insert this variation's moves into the line it leaves"), TR("Board"),
                    [this, owner] { boardInsertVariation(owner); });
        }
    }
    // Each symbol of the bar by its name, on the move shown (#182).
    if (page_ == Page::Board && chessBoard() && board_.ply > 0)
        for (const auto& symbol : barSymbols())
            add(trf("Symbol: {} {}", TR(symbol.name), nagText(symbol.nag)), TR("Board"),
                [this, &symbol] { boardSetSymbol(symbol, false); });
    add(TR("Openings: repertoires"), where(Page::Openings), [this, go = page(Page::Openings)] {
        go();
        openings_part_ = OpeningsPart::Repertoires;
    });
    // A new repertoire (#177): the sheet, or one of its ways at once.
    add(TR("New repertoire…"), where(Page::Openings), [this, go = page(Page::Openings)] {
        go();
        openNewRepertoire();
    });
    add(TR("New repertoire: proposed from my databases"), where(Page::Openings), [this, go = page(Page::Openings)] {
        go();
        openNewRepertoire(0);
    });
    add(TR("New repertoire: read from my games"), where(Page::Openings), [this, go = page(Page::Openings)] {
        go();
        openNewRepertoire(1);
    });
    add(TR("New repertoire: a starter one"), where(Page::Openings), [this, go = page(Page::Openings)] {
        go();
        openNewRepertoire(2);
    });
    // The theory studies (#77): their part of the Openings page, a PGN added, what they say at the board's position.
    add(TR("Openings: theory studies"), where(Page::Openings), [this, go = page(Page::Openings)] {
        go();
        openings_part_ = OpeningsPart::Theory;
    });
    add(TR("Add a PGN to the theory…"), TR("Openings"), [this, go = page(Page::Openings)] {
        go();
        openings_part_ = OpeningsPart::Theory;
        openTheoryDialog();
    });
    // The catalogue of the named openings (#176): its part, and each opening by its name.
    add(TR("The openings catalogue"), where(Page::Openings), [this, go = page(Page::Openings)] {
        go();
        showCatalogue();
        catalogue_.focus_search = true;
    });
    addCatalogueCommands(add);
    if (chessBoard() && !liveGameOn() && !board_.variantGame())
        if (const auto n = boardTheory().found.size(); n > 0)
            add(trn("What my studies say here · {} note", "What my studies say here · {} notes", n, n), "Alt+3",
                [this] {
                    toStudyBoard();
                    board_side_tab_ = 2;
                });
    // The repertoires' training (#76), its module's (#107): a session of each, its new positions alone, its settings.
    rep_training_->addOpeningsCommands(add);
    // The repertoire's tree and Train from here (#180): from the Board's position, or the tree's row chosen.
    addRepertoireTreeCommands(add);
    addRepertoireGamesCommands(add);  // a game into the repertoire, In your lines, a position followed (#178)
    // The ladder of hints of the exercise holding the Board (#209): its next step.
    if (const auto* session = boardSession(); session && session->hintOffered())
        add(TR("The next hint"), "Alt+H", [this] {
            if (auto* s = boardSession()) s->sessionHint();
        });
    // A broadcast's game followed on the Board: guessing its next move, on or off (#210).
    if (board_broadcast_ && liveGuessLock().empty())
        add(live_guess_ && live_guess_->on() ? TR("Stop guessing the next move") : TR("Guess the next move"),
            keys::name("guess_next"), [this] { toggleLiveGuess(); });
    // Playing against an engine (#83): the Play page; a game's commands while it lasts, a rematch after it.
    add(TR("Play against an engine"), where(Page::Play), page(Page::Play));
    // A tournament of the user's own (#219): its new card on the Play page; the user's next game of each one waiting;
    // the tournament shown given up, its preview in place.
    add(TR("Start a tournament of your own"), where(Page::Play), [this] {
        tour_new_ = true;
        showPlayTournament({});
    });
    for (const auto& t : playTournaments()) {
        if (tourOver(t)) continue;
        if (const auto next = nextUserGame(t); next && playLock().empty())
            add(trf("Play your game of “{}”: round {}", t.name, t.games[*next].round), TR("Play"),
                [this, id = t.id] { (void)playTournamentGame(id); });
        add(trf("Give up “{}”…", t.name), TR("Play"), [this, id = t.id] {
            showPlayTournament(id);
            tour_giving_up_ = true;
        });
    }
    // The rules (#215): the Play page with Chess960 or one of Lichess's variants chosen.
    for (const auto rules : playRules()) {
        if (rules == study::Variant::Standard) continue;
        add(trf("Play {} against an engine", variantInSentence(rules)), where(Page::Play),
            [this, rules] { choosePlayRules(rules); });
    }
    // The human-like opponent (#129): the Play page, its way of playing "Like a human".
    add(TR("Play against a human-like opponent"), where(Page::Play), [this] {
        playSettings().way  = PlayWay::Human;
        playSettings().part = 0;
        play_part_          = 0;
        savePlaySettings();
        page_ = Page::Play;
    });
    // An engine playing for practical chances (#129): the Play page, its way of playing "For practical chances".
    add(TR("Play against an engine playing for practical chances"), where(Page::Play), [this] {
        playSettings().way  = PlayWay::Practical;
        playSettings().part = 0;
        play_part_          = 0;
        savePlaySettings();
        page_ = Page::Play;
    });
    // An engine leaving the user tactics to find (#216): the Play page, its way of playing "Leaving you tactics".
    add(TR("Play against an engine that leaves you tactics"), where(Page::Play), [this] {
        playSettings().way  = PlayWay::Tactics;
        playSettings().part = 0;
        play_part_          = 0;
        savePlaySettings();
        page_ = Page::Play;
    });
    // The user's rating against engines (#217): its history, on the Play page; a counted game at their level, started
    // at once when the choice can count (an engine set by its Elo; not Maia-3, which counts but tops out near 1600
    // against engines, #253), else the Play page saying why.
    add(TR("Your rating against engines"), where(Page::Play), [this] {
        page_             = Page::Play;
        play_part_        = 0;
        play_history_     = true;
        play_history_row_ = -1;
    });
    if (playLock().empty() && !engineGameRunning())
        add(TR("Play a counted game at your level"), TR("Play"), [this] { playCountedAtLevel(); });
    // A position played out with a goal (#208): the Board's position on the Play page's sheet, the goal proposed.
    if (playLock().empty() && !engineGameRunning())
        add(TR("Play this position against the engine"), TR("Board"), [this] { playBoardPosition(); });
    // The Play page's warning before a losing move (#209), for the next game; never while a live game is on Lichess.
    if (!liveGameOn())
        add(playSettings().warn ? TR("Stop warning me before a losing move") : TR("Warn me before a losing move"),
            TR("Play"), [this] {
                playSettings().warn = !playSettings().warn;
                savePlaySettings();
            });
    // The opponent's remarks (#220): the game's while one is played (from its next move), else the Play page's for the
    // next one; a counted game, or "Count this game" ticked, says it locks them; never while a game is on Lichess.
    if (!liveGameOn()) {
        const bool game   = engine_game_ && !engine_game_->over;
        const bool on     = game ? engine_game_->kept.settings.remarks : playSettings().remarks;
        const bool locked = game ? !aidLocked(engine_game_->kept, PlayAid::Remarks).empty() : playRemarksLocked();
        add(on ? TR("Turn its remarks off") : TR("Turn its remarks on"),
            locked ? TR("locked: a counted game") : TR("Play"), [this] { toggleEngineRemarks(); });
    }
    if (engine_game_ && !engine_game_->over && !engine_game_->waiting && board_.match && board_.match_state.running) {
        // The pause and Move now (#218), while they apply.
        add(board_.match_state.paused ? TR("Resume the game") : TR("Pause the game"), "P", [this] {
            toStudyBoard();
            engineGamePause();
        });
        if (engineGameSearching())
            add(TR("Make the engine move now"), keys::name("move_now"), [this] { engineGameMoveNow(); });
    }
    if (engine_game_ && !engine_game_->over && !engine_game_->waiting && board_.match && board_.match_state.running &&
        !board_.match_state.paused) {
        add(TR("Offer a draw"), TR("Play"), [this] { board_.match->offerDraw(); });
        add(TR("Resign the game…"), TR("Play"), [this] {
            toStudyBoard();
            engineGameResign();  // armed: Enter, or a second click, resigns
        });
        if (engine_game_->kept.counted) {
            // A counted game (#217): its aids said locked where they are looked for; chosen, they say why.
            const auto locked = std::string(TR("locked: a counted game"));
            add(TR("Take a move back"), locked, [this] { engineGameTakeBack(); });
            add(TR("A hint"), locked, [this] { engineGameHint(); });
            add(TR("Show the aids, the game marked “with aids”"), locked, [this] { showEngineGameAids(); });
        }
        if (engine_game_->kept.settings.takebacks)
            add(TR("Take a move back"), "Ctrl+Z", [this] { engineGameTakeBack(); });
        if (engine_game_->kept.settings.hints) add(TR("A hint"), "Alt+H", [this] { engineGameHint(); });
        // The move a warning holds (#209): think again, or play it.
        if (engine_game_->held) {
            add(TR("Think again: the move held taken back"), TR("Esc"), [this] { engineGameThinkAgain(); });
            add(TR("Play the move held anyway"), TR("Enter"), [this] { engineGamePlayAnyway(); });
        }
        if (!engine_game_->aids && !engine_game_->kept.counted)
            add(TR("Show the aids, the game marked “with aids”"), TR("Play"), [this] { showEngineGameAids(); });
        if (engine_game_->kept.goal.on() && !engine_game_->kept.goal.decided())
            add(TR("Give up the goal"), TR("Esc"), [this] { giveUpGoal(); });
    }
    if (engine_game_ && engine_game_->waiting)
        add(TR("Resume the game against the engine"), engine_game_->kept.paused ? "P" : TR("Play"),
            [this] { resumeEngineGame(); });
    if (engine_game_ && engine_game_->over && engine_game_->kept.goal.on())
        add(TR("Play the position again"), TR("Enter"), [this] { playPositionAgain(); });
    if (engine_game_ && engine_game_->over && engine_game_->kept.tournament.empty())  // a tournament's: its next (#219)
        add(TR("Rematch, colours reversed"), TR("Play"), [this] {
            const bool white = engine_game_->kept.white;
            closeEngineGame();
            startEngineGame(white ? chess::Color::BLACK : chess::Color::WHITE);
        });
    // Playing on Lichess (#84): the page's part, a seek with the last clock, a challenge; the challenges received; the
    // game's commands while it lasts.
    const auto lichess_part = [this] {
        play_part_          = 1;
        playSettings().part = 1;
        savePlaySettings();
        page_ = Page::Play;
    };
    add(TR("Play on Lichess"), where(Page::Play), lichess_part);
    if (onlineScope()) {
        const auto clock = onlineSettings().seekClock();
        if (!online_seek_ && lichess::seekAllowed(clock) && !liveGameOn())
            add(trf("Seek a game on Lichess · {}", lichess::clockText(clock)), TR("Play"), [this, lichess_part] {
                lichess_part();
                startSeek();
            });
        if (online_seek_) add(TR("Call the seek back"), TR("Play"), [this] { cancelSeek(); });
        add(TR("Challenge a player on Lichess…"), TR("Play"), [this, lichess_part] {
            lichess_part();
            online_user_focus_ = true;
        });
        if (online_challenge_) add(TR("Call the challenge back"), TR("Play"), [this] { cancelChallenge(); });
        for (const auto& c : online_incoming_) {
            const auto id = c.id;
            if (c.board && !liveGameOn())
                add(trf("Accept the challenge of {}", c.challenger), TR("Play"),
                    [this, id] { answerChallenge(id, true); });
            add(trf("Decline the challenge of {}", c.challenger), TR("Play"),
                [this, id] { answerChallenge(id, false, "generic"); });
        }
    } else if (lichess_account_) {
        add(TR("Allow RookStudio to play your Lichess games…"), TR("Play"), [this, lichess_part] {
            lichess_part();
            askOnlineScope();
        });
    }
    if (online_game_ && !online_game_->ended && !online_game_->state.over()) {
        add(TR("Back to the game on Lichess"), TR("Play"), [this] { backToOnlineGame(); });
        add(TR("Offer a draw on Lichess"), TR("Play"), [this] { onlineAction("draw/yes"); });
        add(TR("Resign the game on Lichess…"), TR("Play"), [this] {
            backToOnlineGame();
            onlineResign();  // armed: Enter, or a second click, resigns
        });
        add(TR("Ask for a takeback on Lichess"), TR("Play"), [this] { onlineAction("takeback/yes"); });
        if (online_game_->state.moves.size() < 2)
            add(TR("Abort the game on Lichess"), TR("Play"), [this] { onlineAction("abort"); });
        if (online_game_->state.opponent_gone)
            add(TR("Claim the victory on Lichess"), TR("Play"), [this] { onlineAction("claim-victory"); });
        add(TR("Open the game on lichess.org"), "Lichess",
            [this] { SDL_OpenURL(fmt::format("https://lichess.org/{}", online_game_->id).c_str()); });
    }
    // A Lichess bot for an engine, its module's (#85): online or offline, its game on the Board, its card; the engine
    // shown's setup.
    bot_->addCommands(add);
    // The engines offered to lichess.org's analysis board (#96): stop or resume each; the engine shown's offer.
    {
        std::vector<std::string> serving, stopped;
        for (const auto& [name, s] : services_) serving.push_back(name);
        for (const auto& o : offers())
            if (!o.id.empty() && !services_.count(o.engine) && engineIndex(o.engine) >= 0) stopped.push_back(o.engine);
        for (const auto& name : serving)
            add(trf("Stop the service of {} on lichess.org", name), "Lichess", [this, name] { stopService(name); });
        for (const auto& name : stopped)
            add(trf("Resume the service of {} on lichess.org", name), "Lichess", [this, name] { startService(name); });
        if (page_ == Page::Engines && selected_engine_ >= 0 && selected_engine_ < static_cast<int>(engines_.size())) {
            const auto& e = engines_[static_cast<std::size_t>(selected_engine_)];
            const auto* o = offerOf(e.name);
            if ((!o || o->id.empty()) && knowsChess960(e))
                add(trf("Offer {} to lichess.org…", e.name), TR("Engines"), [this, name = e.name] {
                    const int i = engineIndex(name);
                    if (i >= 0) openOfferForm(engines_[static_cast<std::size_t>(i)]);
                });
        }
    }
    // The Training page (#80), its module's (#107): the page, the day's review, then each kind's with its part (the
    // puzzles: each theme's, Lichess's database, the batch online; the user's mistakes: the day's review of them,
    // today's exercises, the games reviewed in the background, the user's names; guessing the moves: the Board page's
    // game, a random game; the endgames: each of the catalogue, the missed ones, those of the user's games, the tables'
    // download, the mates; board vision: the coordinates, blindfold, a line read in one's head).
    training_->addCommands(add, where(Page::Training));
    analysis_projects_->addCommands(add, where(Page::Analysis));
    addNoveltyCommands(add);  // novelties along a line, in a repertoire's branch (#179)
    add("Lichess", where(Page::Lichess), page(Page::Lichess));
    // The practical moves against a human of a level (#94), in the Analysis tab.
    add(board_.settings.practical ? TR("Practical moves: off") : TR("Practical moves against a human of a level"),
        TR("Board"), [this] {
            toStudyBoard();
            board_side_tab_           = 1;
            board_.settings.practical = !board_.settings.practical;
            saveBoardSettings();
        });
    // The tables' verdict and each move by its outcome (#42).
    add(TR("Endgames: what the tables say of the position"), "Alt+6", [this] {
        toStudyBoard();
        board_side_tab_ = 5;
    });
    // The assistant (M5): a question about the board's position, its model unloaded.
    add(TR("Ask the assistant about the position"), "Alt+5", [this] {
        toStudyBoard();
        board_side_tab_ = 4;
        question_focus_ = true;
    });
    if (board_.ply > 0) {
        add(TR("Comment this move"), "Alt+C", [this] {
            toStudyBoard();
            commentBoardMove();
        });
        add(TR("Why not? The move tried against the game's"), "Alt+Q", [this] {
            toStudyBoard();
            whyNotHere();
        });
    }
    if (!board_.reviews.empty()) {
        add(TR("Comment the key moments"), TR("Board"), [this] {
            toStudyBoard();
            commentKeyMoments();
        });
        add(TR("Annotate the game"), TR("Board"), [this] {
            toStudyBoard();
            annotateBoardGame();
        });
        add(TR("Explain every move"), TR("Board"), [this] {
            toStudyBoard();
            explainEveryMove();
        });
        add(TR("Guided visit of the key moments"), TR("Board"), [this] {
            toStudyBoard();
            startVisit();
        });
        // The story of the game (#62): written again by the model, told otherwise; copied as it is shown.
        if (!review_story_.empty()) {
            if (storyWithoutModel().empty())
                add(TR("Write the story of the game again"), TR("The assistant's model, held to the review's facts"),
                    [this] { writeStory(model_story_of_ == review_story_of_); });
            add(TR("Copy the story of the game"), TR("Board"), [this] {
                ImGui::SetClipboardText(storyText().c_str());
                boardToast(TR("The story is copied"));
            });
        }
    }
    if (board_.reviews.empty() && !board_.game.moves.empty())  // the review first, then every move (#94)
        add(TR("Explain every move"), TR("Board"), [this] {
            toStudyBoard();
            explainEveryMove();
        });
    if (assistant_ && assistant_->state() == AssistantService::State::Ready)
        add(TR("Unload the assistant's model"), TR("Its memory freed; loaded again at the next question"),
            [this] { assistant_->unload(); });
    if (!lichess_account_)
        add(TR("Link the Lichess account…"), "Lichess", [this, go = page(Page::Lichess)] {
            go();
            startLichessLink();
        });
    // Fair play (#48): hearing the user's games start and end, offered again after "Not now"; the right to play
    // opens the same stream (#84).
    if (lichess_account_ && !lichess_account_->has(lichess::SCOPE_CHALLENGE_READ) &&
        !lichess_account_->has(lichess::SCOPE_BOARD_PLAY))
        add(TR("Know when my Lichess games start and end…"), "Lichess", [this, go = page(Page::Lichess)] {
            go();
            lichess_.listen_declined = false;
            saveLichessSettings();
        });
    // The followed players' games, in the broadcasts' mosaic (#50).
    add(TR("Followed players' games in the mosaic"), "Lichess", [this] { openPlayersMosaic(); });
    // Lichess TV (#86): its card; each channel in the mosaic, its featured game on the Board once the card read them;
    // the Board's game (its module's, lichess_tv_page.cpp).
    tv_->addCommands(add, where(Page::Lichess));
    if (boardBackToMosaic()) add(TR("Back to the mosaic"), TR("Board"), [this] { backToMosaic(); });
    // Lichess's tournaments (#95): the card; an arena of its list followed or joined; the Play page's part; in an
    // arena, the pause and berserk; the user's teams' Swiss tournaments; a finished Swiss kept (their module's,
    // lichess_arenas_page.cpp).
    arenas_->addCommands(add, where(Page::Lichess), where(Page::Play));
    // To lichess.org, from the Board (#54).
    if (page_ == Page::Board) {
        if (!toLichessLock(false)) {
            add(TR("Open the position on lichess.org"), "Lichess", [this] { openPositionOnLichess(); });
            add(TR("Have the position played out on Lichess…"), "Lichess", [this] { open_to_lichess_ = true; });
        }
        if (!toLichessLock(true) && !board_.tree.main.moves.empty())
            add(TR("Share the game on Lichess"), "Lichess", [this] { shareGameOnLichess(); });
        if (lichess_account_ && !boardLichessGameId().empty())
            add(TR("Bookmark the game on Lichess"), "Lichess", [this] { bookmarkGameOnLichess(); });
    }
    // The user's studies (#79): their card, the game sent into one, its changes sent again.
    add(TR("Lichess studies"), "Lichess", [this, go = page(Page::Lichess)] {
        go();
        loadStudiesState();
        studies_.shown = studies_.opened = true;
        saveStudiesState();
    });
    if (chessBoard() && !toLichessLock(true) && !board_.tree.main.moves.empty())
        add(TR("Send the game to a Lichess study…"), "Lichess", [this] {
            toStudyBoard();
            openStudySend();
        });
    if (board_.sent && board_.since_sent.any() && !toLichessLock(true))
        add(TR("Send the changes to the Lichess study"), "Lichess", [this] { sendStudyChanges(); });
    // The books from Lichess's open data (#53).
    add(TR("From Lichess's named openings…"), TR("Books"), [this] {
        page_                  = Page::Books;
        opening_suite_shown_   = true;
        evaluated_suite_shown_ = false;
        book_build_shown_      = false;
    });
    add(TR("From Lichess's evaluated positions…"), TR("Books"), [this] {
        page_ = Page::Books;
        openEvaluatedSuite();
    });
    // Lichess's evaluations kept offline (#58): their card, and what it does.
    if (offline_evals_) {
        const auto show = [this, go = page(Page::Lichess)] {
            go();
            offline_evals_focus_ = true;
        };
        const auto st = offline_evals_->state();
        if (offline_evals_->busy()) {
            add(TR("Lichess's evaluations offline: the preparation"), "Lichess", show);
            add(TR("Cancel the preparation of Lichess's evaluations"), "Lichess", [this] { offline_evals_->cancel(); });
        } else if (st.ready) {
            add(TR("Lichess's evaluations offline"), "Lichess", show);
            add(TR("Update Lichess's evaluations offline"), "Lichess", [this, show] {
                show();
                offline_evals_note_.clear();
                if (!offline_evals_update_.valid())
                    offline_evals_update_ = std::async(std::launch::async, [stop = jobs_.cancelFlag()] {
                        return evalsSize(lichess::evalsUrl(), stop.get());
                    });
            });
            add(TR("Remove Lichess's evaluations offline…"), "Lichess", [this, show] {
                show();
                offline_evals_remove_ = true;
            });
        } else {
            add(TR("Lichess's evaluations offline: download and prepare…"), "Lichess", show);
        }
    }
    // A game prepared against an opponent (#52): their dossier, its Lichess source ticked (#90).
    add(TR("Prepare a game against…"), "Lichess", [this, go = page(Page::Lichess)] {
        go();
        prep_focus_ = true;
    });
    // The user's games in progress on chess.com (#238), the most pressing first.
    for (const auto* g : chesscom::byUrgency(chesscom_daily_))
        add(trf("Game in progress on chess.com against {}", g->opponent),
            g->my_turn ? TR("Your turn") : TR("Their turn"), [this, game = *g] { openDailyGame(game); });
    // The same on chess.com (#236): the name typed in the dossier's place.
    add(TR("Prepare a game against a chess.com player…"), "chess.com", [this] {
        chesscom_prep_focus_ = true;
        openDossier({});
    });
    // A player's dossier (#90): the players whose names have the words typed, found in the background.
    lookForDossierNames(palette_query_);
    for (const auto& n : dossier_names_)
        add(trf("Dossier: {}", n.name), TR("Databases"), [this, name = n.name] {
            study::DossierSubject subject;
            subject.name = name;
            openDossier(std::move(subject));
        });
    // A tournament's crosstable (#92): the tournaments of the user's databases whose names have the words typed.
    lookForCrosstableNames(palette_query_);
    for (const auto& n : crosstable_names_)
        add(trf("Crosstable: {}", n.label), n.database, [this, folder = n.folder, key = n.key] {
            auto& s = shelf();
            for (std::size_t i = 0; i < s.entries().size(); ++i)
                if (s.entries()[i].folder == folder) openCrosstable(i, key);
        });
    // The crosstable of the tournament of the list's chosen game, else of the Board's (#164): named when the
    // database's tournaments are listed, none for a game of no tournament.
    if (const auto game = gameForCrosstable()) {
        std::string label = TR("Crosstable of this tournament");
        if (const auto* kept = tournamentsOf(game->first, false)) {
            const auto db = shelf().open(game->first);
            if (const auto* e = study::tournamentOf(*kept->snapshot, *kept->list, game->second))
                label = trf("{}: {}", label, tournamentLabel(*kept->snapshot, *e));
            else if (db && kept->generation == db->snapshot()->generation())
                label.clear();
        }
        if (!label.empty())
            add(label, TR("Databases"), [this, game = *game] { openCrosstableOfGame(game.first, game.second); });
    }
    // The tournament on the user's own Lichess broadcast (#51).
    if (run_->running() && !setup_.broadcast_lichess)
        add(TR("Broadcast on Lichess…"), TR("Tournament"), [this] {
            page_ = Page::Tournament;
            openCastSheet();
        });
    // The presets of the patterns (#89, M13, board 2): on the database chosen, else the first of the user's.
    for (std::size_t i = 0; i < study::patternPresets().size(); ++i) {
        const char* name = presetName(study::patternPresets()[i].key);
        if (std::any_of(kept_searches_.begin(), kept_searches_.end(),
                        [&](const KeptSearch& k) { return k.name == name; }))
            continue;  // kept under that name: the kept search's entry
        add(trf("Pattern: {}", name), TR("Databases"), [this, i] { applyPatternPreset(i); });
    }
    // From the Board page: the man under the mouse and its route in the game; the games at its pawn structure (chess's
    // searches: not from a variant's game, #215).
    if (chessBoard() && !liveGameOn() && !board_.variantGame()) {
        add(TR("This manoeuvre"), TR("Board"), [this] { searchThisManoeuvre(); });
        add(TR("Games at this structure"), TR("Board"), [this] { searchThisStructure(); });
    }
    // The opening report of the Board page's position (#91), in place of the page; locked during a live game (R17).
    if (chessBoard() && !board_.chess960 && !board_.variantGame())
        add(TR("Opening report"), TR("Board"), [this] {
            toStudyBoard();
            openOpeningReport(Page::Board);
        });
    // Publishing (#93): the study Board's game exported, its diagram copied; the reports shown printed or made pages;
    // a repertoire printed.
    if (chessBoard()) {
        add(TR("Export…"), TR("Board"), [this] {
            toStudyBoard();
            openBoardExport();
        });
        add(TR("Copy the diagram"), "Ctrl+Shift+C", [this] { copyDiagram(); });
    }
    add(TR("Blank score sheets…"), TR("Print"), [this] { openScoreSheets(false); });
    if (crosstable_ && crosstable_->input)
        add(trf("Score sheets of {}…", crosstable_->title), TR("Print"), [this] { openScoreSheets(true); });
    if (dossier_ && dossier_->shown && !dossierLocked() && dossier_->report && dossier_->report->board.games > 0) {
        // Their style (#174): the dossier's fourth tab; their moves (#175), its fifth.
        add(trf("The style of {}", dossier_->subject.name), "Alt+4", [this] { dossier_->tab = 3; });
        add(trf("Their moves: {}", dossier_->subject.name), "Alt+5", [this] { dossier_->tab = 4; });
        add(trf("Print the dossier of {}…", dossier_->subject.name), TR("Dossier"),
            [this] { openDossierExport(false); });
        add(trf("The dossier of {} as an HTML page…", dossier_->subject.name), TR("Dossier"),
            [this] { openDossierExport(true); });
    }
    // The players (#225): a FIDE card not shown yet, its photo, the places played.
    if (dossier_ && dossier_->shown && !dossierLocked() && dossier_->report) {
        const auto& subject = dossier_->report->subject;
        if (subject.fide > 0 && !(fide_ask_ && fide_ask_->shown && fide_ask_->shown->id == subject.fide))
            add(trf("The FIDE card of {}", dossier_->subject.name), TR("Dossier"),
                [this, name = dossier_->subject.name, id = subject.fide] { askFideCard(name, id); });
        if (dossier_->report->board.games > 0)
            add(TR("The places played"), trf("{} · {}", TR("Dossier"), dossier_->subject.name), [this] {
                dossier_->tab          = 0;
                dossier_->places_focus = true;
            });
    }
    if (page_ == Page::Databases && db_list_ && db_selected_ >= 0 && !(dossier_ && dossier_->shown))
        add(TR("The places played"), TR("Tournaments · Map"), [this] {
            db_tournaments_  = true;
            tournaments_map_ = true;
            db_names_tab_    = 0;
        });
    if (fide_ask_ && fide_ask_->shown && !liveGameOn() && fidePhotos() != FidePhotos::Never &&
        !fidePicture(fide_ask_->shown->id))
        add(TR("Show the photo"), trf("{} · Lichess", fide_ask_->shown->name), [this] {
            fide_popup_ = true;  // the card shown again, its photo coming
            askFidePhoto();
        });
    if (db_report_ && db_report_->report && page_ == Page::Databases)
        add(TR("Analyse the games of this report's players"), TR("Databases"),
            [this] { db_report_->quality_start = true; });
    if (opening_report_ && opening_report_->shown && opening_report_->report) {
        add(TR("Print the opening report…"), TR("Board"), [this] { openReportExport(false); });
        add(TR("The opening report as an HTML page…"), TR("Board"), [this] { openReportExport(true); });
    }
    if (crosstable_ && crosstable_->input) {
        // Their moves (#175): the players' crosstable's tab, and its games analysed in the background.
        const auto movesTab = [this] {
            auto& c = *crosstable_;
            if (c.teams)
                c.view.tab = TEAM_MOVES_TAB;
            else if (c.knockout)
                c.view.tab = KNOCKOUT_MOVES_TAB;
            else
                c.moves = true;
        };
        add(trf("Their moves: {}", crosstable_->title), TR("Databases"), movesTab);
        add(TR("Analyse the games of this tournament"), TR("Databases"), [this, movesTab] {
            movesTab();
            crosstable_->quality_start = true;
        });
        add(trf("Print the crosstable of {}…", crosstable_->title), TR("Databases"),
            [this] { openCrosstableExport(false); });
        add(trf("The crosstable of {} as an HTML page…", crosstable_->title), TR("Databases"),
            [this] { openCrosstableExport(true); });
    }
    for (std::size_t i = 0; i < repertoires().entries().size(); ++i)
        add(trf("Print the repertoire “{}”…", repertoires().entries()[i].name), TR("Openings"), [this, i] {
            page_ = Page::Openings;
            openRepertoirePrint(i);
        });
    // The kept searches (M1, board 6): on the database chosen, else the first of the user's; a pattern alone said so.
    for (std::size_t i = 0; i < kept_searches_.size(); ++i) {
        const auto& f    = kept_searches_[i].fields;
        const bool heads = f.player[0] || f.opponent[0] || f.event[0] || f.year_from[0] || f.year_to[0] ||
                           f.eco_from[0] || f.eco_to[0] || f.elo_min[0] || f.result || f.damaged || f.position ||
                           std::any_of(f.material.begin(), f.material.end(), [](const auto& m) { return m[0] != 0; }) ||
                           f.route.squares.size() >= 2 || f.structure.set;
        const bool pattern_alone = !heads && (!f.language.empty() || std::any_of(f.pattern.begin(), f.pattern.end(),
                                                                                 [](int8_t v) { return v >= 0; }));
        add(pattern_alone ? trf("Pattern: {}", kept_searches_[i].name) : trf("Search: {}", kept_searches_[i].name),
            TR("Databases"), [this, i] {
                page_               = Page::Databases;
                const auto& entries = shelf().entries();
                if (db_selected_ < 0 || static_cast<std::size_t>(db_selected_) >= entries.size()) {
                    for (std::size_t e = 0; e < entries.size(); ++e)
                        if (!entries[e].source) {
                            db_selected_ = static_cast<int>(e);
                            break;
                        }
                }
                if (db_selected_ >= 0) applyKeptSearch(i);
            });
    }
}

}  // namespace fcg
