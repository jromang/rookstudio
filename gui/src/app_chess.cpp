// RookStudio's additions to App::frame() and App::handleDialogs(), out of those functions so that they stay as
// fastchess-gui writes them and its releases merge without conflicts (#108): the polls of RookStudio's pages and jobs,
// its --focus words, and what becomes of the files its dialogs chose.

#include "app.hpp"
#include "eboard_state.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <future>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <study/analysis_store.hpp>
#include <study/evals_index.hpp>
#include <study/game_tree.hpp>
#include <study/import.hpp>
#include <study/patterns.hpp>
#include <study/scan_board.hpp>
#include <tour/files.hpp>

#include "achievements_page.hpp"
#include "analysis_projects_page.hpp"
#include "app_context.hpp"
#include "assistant_service.hpp"
#include "board_session.hpp"
#include "board_text.hpp"
#include "board_view.hpp"
#include "calculation_page.hpp"
#include "chesscom.hpp"
#include "collections_page.hpp"
#include "courses_page.hpp"
#include "endgames_page.hpp"
#include "fide_rating_list.hpp"
#include "focus_words.hpp"
#include "guess_page.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "lichess_arenas_page.hpp"
#include "lichess_bot_page.hpp"
#include "lichess_months.hpp"
#include "lichess_tv_page.hpp"
#include "live_guess.hpp"
#include "mistakes_page.hpp"
#include "offline_evals.hpp"
#include "played_positions.hpp"
#include "puzzles_page.hpp"
#include "repertoire_training_page.hpp"
#include "review_bridge.hpp"
#include "review_runner.hpp"
#include "training.hpp"
#include "training_page.hpp"
#include "twic.hpp"
#include "vision_page.hpp"
#include "visit_cards.hpp"
#include "voice_pack.hpp"
#include "widgets.hpp"

namespace fcg {

// What RookStudio's modules ask of App (app_context.hpp, #107), answered with App's members.
class App::ModulesContext final : public AppContext {
   public:
    explicit ModulesContext(App& app) : app_(app) {}

    // The program.
    int frame() const override { return ImGui::GetFrameCount(); }
    double seconds() const override { return ImGui::GetTime(); }
    bool shortcutPressed(int chord) const override { return keyboard::shortcut(chord); }
    bool scripted() const override { return app_.options_.scripted; }
    std::filesystem::path profileDir() const override { return app_.storage_.root(); }
    DatabaseShelf& shelf() override { return app_.shelf(); }
    void toast(const std::string& text) override { app_.boardToast(text); }
    JobGroup& jobs() override { return app_.jobs_; }

    // The clock the training is scheduled by.
    int64_t now() const override { return epochNow(); }

    // The repairs of a module's errors (#146): its Try again its own, the other fixes as App's pages' (applyFix()).
    LichessAccess lichessAccess(const std::string& needs) const override { return app_.lichessAccess(needs); }
    std::chrono::milliseconds pausedFor(const std::string& host) const override {
        return HostGate::instance().pausedFor(host);
    }
    void repair(const Fix& fix) override { app_.applyFix(fix); }

    // The pages.
    void showLichessPage() override {
        app_.page_ = Page::Lichess;
        app_.broadcast_round_.clear();
    }
    void showBoardPage() override { app_.page_ = Page::Board; }
    void toStudyBoard() override { app_.toStudyBoard(); }
    void showPlayTournaments(bool kept) override {
        app_.online_part_ = 1;
        if (kept) {
            app_.onlineSettings().part = 1;
            app_.saveOnlineSettings();
        }
        app_.play_part_ = 1;
        if (kept) {
            app_.playSettings().part = 1;
            app_.savePlaySettings();
        }
        app_.page_ = Page::Play;
    }
    bool playTournamentsShown() const override {
        return app_.page_ == Page::Play && app_.play_part_ == 1 && app_.online_part_ == 1;
    }
    bool homeShown() const override { return app_.page_ == Page::ChessHome; }
    // The Home page, where a level of an achievement earned today says itself once (#213).
    void showHomePage() override {
        app_.page_ = Page::ChessHome;
        app_.followPage();
    }
    bool homePageShown() const override { return app_.page_ == Page::ChessHome; }

    // The databases' pages.
    CrosstableStore& crosstables() override { return app_.crosstableStore(); }
    void showDatabaseGames(std::size_t database, const std::string& filter) override {
        app_.db_selected_ = static_cast<int>(database);
        app_.db_list_     = true;
        std::snprintf(app_.db_filter_.data(), app_.db_filter_.size(), "%s", filter.c_str());
        app_.page_ = Page::Databases;
    }
    void openCrosstable(std::size_t database, const std::string& tournament, const std::string& base) override {
        app_.db_selected_        = static_cast<int>(database);
        app_.db_list_            = true;
        app_.db_tournaments_     = true;
        app_.page_               = Page::Databases;
        app_.crosstable_request_ = std::make_pair(tournament, base);
    }

    // The Board.
    std::string boardTitle() const override { return app_.board_.title; }
    std::string boardFollows() const override {
        return app_.board_broadcast_ ? app_.board_broadcast_->url : std::string();
    }
    void followOnBoard(ReplayGame game, std::string title, std::string mosaic, std::string url, uint64_t version,
                       bool in_place) override {
        const auto page = app_.page_;
        const auto back = app_.board_back_;
        const int ply   = static_cast<int>(game.moves.size());
        app_.openOnBoard(std::move(game), ply, false, std::move(title), false);
        BoardBroadcast follow;
        follow.round          = std::move(mosaic);
        follow.url            = std::move(url);
        follow.version        = version;
        app_.board_broadcast_ = std::move(follow);
        if (in_place) {  // the board changes its game where it is
            app_.page_       = page;
            app_.board_back_ = back;
        }
    }

    // The mosaic.
    const std::string& mosaicShown() const override { return app_.broadcast_round_; }
    int mosaicDrawn() const override { return app_.broadcast_drawn_; }
    void openMosaic(const std::string& key) override { app_.openBroadcastMosaic(key); }
    void closeMosaic() override {
        app_.broadcast_round_.clear();
        app_.broadcast_boards_.clear();
    }
    bool boardBackToMosaic() const override { return app_.boardBackToMosaic(); }
    void backToMosaic() override { app_.backToMosaic(); }
    void setMosaicEngine(const std::string& engine) override {
        if (app_.lichess_.broadcast_engine != engine) {
            app_.lichess_.broadcast_engine = engine;
            for (auto& b : app_.broadcast_boards_) b.analyser.reset();  // started again with it
            app_.saveLichessSettings();
        }
    }
    GameStreams gameStreams() const override {
        GameStreams streams;
        streams.rounds  = app_.followed_rounds_.size();
        streams.players = app_.players_follower_ ? app_.players_follower_->open() : 0;
        streams.tv      = app_.tv_->streams();
        streams.tour    = app_.arenas_->streams();
        return streams;
    }
    void setPlayersQuota(std::size_t streams) override { app_.players_quota_ = streams; }

    // Lichess's settings.
    LichessSettings& lichessSettings() override { return app_.lichess_; }
    void saveLichessSettings() override { app_.saveLichessSettings(); }
    std::vector<std::string> ownLichessIds() override { return app_.ownLichessIds(); }

    // The Lichess account.
    const lichess::Account* lichessAccount() const override {
        return app_.lichess_account_ ? &*app_.lichess_account_ : nullptr;
    }
    bool lichessLinking() const override { return app_.lichess_link_ != nullptr; }
    const lichess::Failure& lichessLinkError() const override { return app_.lichess_error_; }
    void startLichessLink(std::vector<std::string> scopes, std::string username) override {
        app_.startLichessLink(std::move(scopes), std::move(username));
    }
    std::string scopeAsked() const override {
        return app_.lichess_scope_ask_ ? app_.lichess_scope_ask_->scope : std::string();
    }
    void askScope(const std::string& scope) override {
        LichessScopeAsk ask;
        ask.scope               = scope;
        app_.lichess_scope_ask_ = ask;
    }
    void dropScopeAsk() override { app_.lichess_scope_ask_.reset(); }
    const lichess::Profile* lichessProfile() const override {
        return app_.lichess_profile_.value ? &*app_.lichess_profile_.value : nullptr;
    }
    void askLichessProfile() override { app_.askLichessProfile(); }

    // The user's games on Lichess.
    const std::vector<lichess::PlayingGame>& playingGames() const override { return app_.lichess_playing_; }
    std::optional<context::OnlineGame> onlineGame() const override {
        if (!app_.online_game_) return std::nullopt;
        const auto& g = *app_.online_game_;
        return context::OnlineGame{g.id, g.white, g.shown, g.ended, g.state};
    }
    void backToOnlineGame() override { app_.backToOnlineGame(); }
    std::string onlineOpponent() const override { return app_.onlineOpponent(); }
    void onlineCall(std::string what, std::function<lichess::Reply(const std::string& token)> call) override {
        app_.onlineCall(std::move(what), std::move(call));
    }
    lichess::OnlinePlaySettings& onlineSettings() override { return app_.onlineSettings(); }
    void saveOnlineSettings() override { app_.saveOnlineSettings(); }
    std::size_t heldGames(const std::string& tournament) const override { return held(tournament).size(); }
    bool lastHeldArrived(const std::string& tournament) const override {
        const auto games = held(tournament);
        return !games.empty() && games.back()->got && !games.back()->got->pgn.empty();
    }
    void reviewLastHeld(const std::string& tournament) override {
        const auto games = held(tournament);
        if (games.empty()) return;
        auto* last = games.back();
        for (auto* f : games) {
            f->held = false;
            if (f != last) f->done = true;
        }
        app_.reviewFinishedGame(*last);
    }
    void letGoHeld(const std::string& tournament) override {
        for (auto* f : held(tournament)) {
            f->held = false;
            f->done = true;
        }
    }
    void closeAnyway() override {
        app_.quit_online_said_ = true;
        app_.requestQuit();
    }

    // Fair play.
    bool liveGameOn() const override { return app_.liveGameOn() != nullptr; }

    // The engines.
    const std::vector<EngineEntry>& engines() const override { return app_.engines_; }
    const std::vector<BookEntry>& books() const override { return app_.books_; }
    std::string tournamentTables() const override { return app_.setup_.tb_paths; }
    bool tournamentPlaysHere() const override {
        return std::any_of(app_.runs_.begin(), app_.runs_.end(), [](const auto& r) {
            return r.run->remote() && r.run->running() && r.machine_id.empty() && r.run->tournament();
        });
    }
    int freeCores() const override { return app_.freeCores(); }
    const EngineEntry* engineShown() const override {
        const int i = app_.selected_engine_;
        if (app_.page_ != Page::Engines || i < 0 || i >= static_cast<int>(app_.engines_.size())) return nullptr;
        return &app_.engines_[static_cast<std::size_t>(i)];
    }
    void showEngineCard(std::optional<int> engine, bool alone) override {
        app_.page_ = Page::Engines;
        if (engine) app_.selected_engine_ = *engine;
        if (alone) app_.engine_marked_.clear();
    }

    // The Board taken by a game followed live.
    void takeBoard(const std::string& title) override {
        auto& b = app_.board_;
        app_.rememberBoardGame();
        app_.board_origin_.reset();
        b.undo.clear();
        b.redo.clear();
        b.start_notes = {};
        b.comment_edit.reset();
        b.changes  = {};
        b.watching = false;
        b.selected.reset();
        b.move_typed.reset();
        b.preview.reset();
        b.pgn.reset();
        if (b.analysing) app_.setBoardAnalysis(false);
        b.game           = ReplayGame{};
        b.game.start_fen = std::string(chess::constants::STARTPOS);
        b.tree           = GameTree{b.game, {}};
        b.line           = -1;
        b.ply            = INT32_MAX;
        b.chess960       = false;
        b.variant        = study::Variant::Standard;
        b.title          = title;
        b.message.clear();
        if (app_.online_game_) app_.online_game_->shown = false;
        ++app_.board_game_serial_;
    }
    void updateBoard(ReplayGame game, bool chess960, const std::string& title, std::optional<bool> flip) override {
        auto& b = app_.board_;
        // The board follows the game, unless the user went back in it.
        const bool at_end = b.line >= 0 || b.ply >= static_cast<int>(b.game.moves.size());
        b.game            = std::move(game);
        b.tree            = GameTree{b.game, {}};
        b.line            = -1;
        b.chess960        = chess960;
        b.variant         = boardVariant(chess960, study::Variant::Standard);
        if (at_end) b.ply = static_cast<int>(b.game.moves.size());
        b.ply = std::clamp(b.ply, 0, static_cast<int>(b.game.moves.size()));
        if (!title.empty()) b.title = title;
        if (flip) b.flip = *flip;
    }
    void showLiveBoard() override {
        if (!app_.views_.empty() && !app_.view().holds(views::PageId::Board))
            app_.toStudyBoard();
        else
            app_.page_ = Page::Board;
        app_.board_back_.reset();
    }
    std::string boardSan(std::string san) const override { return app_.boardSan(std::move(san)); }
    const PieceAtlas& pieces() const override { return app_.atlas_; }

    // The tokens given up.
    void revokeToken(std::string token) override { app_.revokeToken(std::move(token)); }

    // The window.
    void raiseWindow() override {
        if (app_.window_) SDL_RaiseWindow(app_.window_);
    }

    // The Board taken by a training session.
    std::string sessionLock() const override { return app_.training_->lock(); }
    BoardTaken takeBoard(const std::string& title, bool tree) override {
        app_.stopVisit();  // a guided visit under way ends: the Board is the session's now (#137)
        app_.training_->closeSessionForAnother();  // the session that holds it closed, the day's review going on (#80)
        auto& b = app_.board_;
        BoardTaken taken;
        taken.flip = b.flip;
        taken.tab  = app_.board_side_tab_;
        // The game on the board goes among the recent games (Ctrl+Tab), given back after the session.
        taken.aside = !b.game.moves.empty() || !b.tree.variations.empty() || !b.title.empty();
        app_.toStudyBoard();
        app_.openOnBoard(ReplayGame{}, 0, false, title, false);
        app_.board_back_.reset();
        if (tree && app_.board_side_tab_ == 0) app_.board_side_tab_ = 2;
        return taken;
    }
    void giveBoardBack(const BoardTaken& taken, bool to_training) override {
        app_.board_side_tab_    = taken.tab;
        app_.forget_board_game_ = true;  // the session's position is no game to remember
        if (taken.aside && !app_.recent_games_.empty())
            app_.restoreRecentGame(0);
        else
            app_.newBoardGame();
        app_.forget_board_game_ = false;
        app_.board_.flip        = taken.flip;
        app_.board_back_.reset();
        app_.page_ = to_training ? Page::Training : Page::Board;
    }
    void leaveBoard(const BoardTaken& taken) override {
        app_.board_.flip        = taken.flip;
        app_.board_side_tab_    = taken.tab;
        app_.forget_board_game_ = true;  // the game that comes takes the board; the one put aside stays a recent one
    }
    void showSession() override { app_.page_ = Page::Board; }
    const ReplayGame& sessionGame() const override { return app_.board_.game; }
    int sessionPly() const override { return app_.board_.ply; }
    void showSessionGame(ReplayGame game) override {
        auto& b    = app_.board_;
        b.game     = std::move(game);
        b.tree     = GameTree{b.game, {}};
        b.line     = -1;
        b.ply      = static_cast<int>(b.game.moves.size());
        b.chess960 = false;
        b.variant  = study::Variant::Standard;
        b.selected.reset();
        b.promotion.reset();
        b.preview.reset();
        b.drag.reset();
        b.drag_over.reset();
        b.move_typed.reset();
        b.move_error.clear();
        b.comment_edit.reset();
        b.undo.clear();
        b.redo.clear();
        b.changes     = {};
        b.start_notes = {};
        b.new_game    = true;
    }
    void playSessionMove(chess::Move move) override {
        auto& b = app_.board_;
        b.ply   = playOnGame(b.game, b.chess960, b.ply, move);
        b.tree  = GameTree{b.game, {}};
    }
    void replaySessionGame(ReplayGame game, int ply, bool chess960) override {
        auto& b    = app_.board_;
        b.game     = std::move(game);
        b.tree     = GameTree{b.game, {}};
        b.line     = -1;
        b.ply      = ply;
        b.chess960 = chess960;
        b.variant  = boardVariant(chess960, study::Variant::Standard);
        b.selected.reset();
        b.move_typed.reset();
        b.new_game = true;
    }
    void showSessionPly(int ply) override { app_.board_.ply = ply; }
    std::optional<chess::Square> drawFlatBoard(float size, const std::array<chess::Piece, 64>& pieces,
                                               const BoardDecor& marks, const chess::Board* moves) override {
        auto& b          = app_.board_;
        BoardDecor decor = marks;
        decor.flipped    = b.flip;
        decor.eval_white = -1.0f;
        if (b.ply > 0) decor.last_move = b.game.moves[static_cast<std::size_t>(b.ply - 1)].move;
        decor.selected = moves ? b.selected : std::nullopt;
        if (decor.selected)
            for (const auto& m : movesFrom(*moves, *decor.selected)) decor.targets.push_back(shownTarget(m));
        const ImVec2 top = ImGui::GetCursorScreenPos();
        drawBoard(app_.atlas_, pieces, size, decor);
        const auto hover = boardSquareAt(ImGui::GetMousePos(), top, size, decor);
        const bool left  = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        if (moves) {
            app_.boardPointer(*moves, left ? hover : std::nullopt, hover, ImGui::IsItemClicked(ImGuiMouseButton_Right));
            app_.drawPromotionPopup(*moves);
            return std::nullopt;
        }
        return left ? hover : std::nullopt;
    }
    void followSessionGame(ReplayGame game) override {
        auto& b = app_.board_;
        b.game  = std::move(game);
        b.tree  = GameTree{b.game, {}};
        b.line  = -1;
        b.ply   = static_cast<int>(b.game.moves.size());
        b.selected.reset();
    }
    bool typingMove() const override { return app_.board_.move_typed.has_value(); }
    // A calculation's candidates (#211): the move field opened by a click on its place, as by its first letter.
    void openMoveField() override {
        auto& b = app_.board_;
        if (b.move_typed) return;
        b.move_typed.emplace();
        b.move_focus = true;
        b.move_for   = BoardPage::MoveFor::Play;
        b.move_error.clear();
    }
    bool moveFieldOpen() const override { return app_.board_.move_typed.has_value(); }
    void setFlip(bool flip) override { app_.board_.flip = flip; }
    void dropPick() override { app_.board_.selected.reset(); }
    void dropTypedMove() override { app_.board_.move_typed.reset(); }
    void beginSessionPage() override {
        ui::pageTitle(TR("Board"), app_.guideSection());
        // The letters typed reach the move field whatever the keyboard's layout (see drawBoardPage).
        if (keyboard::available() && !SDL_TextInputActive(app_.window_)) SDL_StartTextInput(app_.window_);
    }
    void drawBoardMessage() override {
        const auto& b = app_.board_;
        if (b.message.empty()) return;
        ImGui::PushStyleColor(ImGuiCol_Text, b.message_error ? ui::BAD : ui::MUTED);
        ImGui::TextWrapped("%s", b.message.c_str());
        ImGui::PopStyleColor();
    }
    void drawSessionBoard(float size, const BoardDecor& marks, bool moves) override {
        auto& b          = app_.board_;
        const auto board = boardAt(b.game, b.chess960, b.ply);
        BoardDecor decor = marks;
        decor.flipped    = b.flip;
        decor.eval_white = -1.0f;  // no bar: no engine's word on the position
        if (b.ply > 0) decor.last_move = b.game.moves[static_cast<std::size_t>(b.ply - 1)].move;
        decor.selected = moves ? b.selected : std::nullopt;
        if (decor.selected)
            for (const auto& m : movesFrom(board, *decor.selected)) decor.targets.push_back(shownTarget(m));
        const bool dragging = moves && b.drag && b.drag->moved && b.selected == b.drag->from;
        if (dragging) {
            decor.lifted = b.drag->from;
            if (b.drag_over &&
                std::find(decor.targets.begin(), decor.targets.end(), *b.drag_over) != decor.targets.end())
                decor.drop = b.drag_over;
        }
        const ImVec2 top = ImGui::GetCursorScreenPos();
        if (appearance::current().board3d.on && app_.board3d_.available()) {
            app_.board3d_.setMarks(Board3d::Marks::Off);
            const auto input = app_.board3d_.draw(board, size, decor);
            if (moves) app_.boardPointer(board, input.clicked, input.hovered, input.right_click);
        } else {
            if (!appearance::current().board3d.on) app_.board3d_.release();
            drawBoard(app_.atlas_, board, size, decor);
            const auto hover = boardSquareAt(ImGui::GetMousePos(), top, size, decor);
            if (moves) {
                const bool left  = ImGui::IsItemClicked(ImGuiMouseButton_Left),
                           right = ImGui::IsItemClicked(ImGuiMouseButton_Right);
                app_.boardPointer(board, left ? hover : std::nullopt, hover, right);
                if (dragging && b.drag) drawDraggedPiece(app_.atlas_, board.at(b.drag->from), size);
            }
        }
        app_.drawPromotionPopup(board);
    }
    void drawMoveField() override { app_.drawMoveField(); }
    void moveKeys() override { app_.boardMoveKeys(); }
    void drawBoardTabs() override { app_.drawChessTabs(); }
    void drawFairPlayBanner() override { app_.drawFairPlayBanner(); }
    void analyse(bool on) override { app_.setBoardAnalysis(on); }
    bool analysisKey() override {
        if (!app_.boardKey()) return false;
        app_.setBoardAnalysis(!app_.board_.analysing);
        return true;
    }
    void pauseForAnalysis(bool on) override {
        if (on) {
            paused_tab_          = app_.board_side_tab_;
            paused_analysing_    = app_.board_.analysing;
            app_.board_side_tab_ = 1;  // the Analysis tab
            app_.setBoardAnalysis(true);
        } else {
            app_.board_side_tab_ = paused_tab_;
            app_.setBoardAnalysis(paused_analysing_);
        }
    }

    // The Training page and its day's review, the Training page module's.
    const TrainingSettings& trainingSettings() override { return app_.training_->trainingSettings(); }
    void setTrainingSettings(const TrainingSettings& settings) override {
        app_.training_->setTrainingSettings(settings);
    }
    void showTrainingPage(TrainingPart part) override { app_.training_->showTrainingPage(part); }
    bool trainingShown() const override { return app_.training_->trainingShown(); }
    void setEnterStartsPuzzles(bool puzzles) override { app_.training_->setEnterStartsPuzzles(puzzles); }
    void reviewOnly(ReviewKind kind) override { app_.training_->reviewOnly(kind); }
    bool reviewRunning() const override { return app_.training_->reviewRunning(); }
    bool nextReview() override { return app_.training_->nextReview(); }
    void stopReview() override { app_.training_->stopReview(); }
    void drawReviewNext(bool enter) override { app_.training_->drawReviewNext(enter); }

    // The command palette.
    std::string paletteQuery() const override { return app_.palette_query_; }

    // The user's mistakes, their module's.
    std::map<std::string, std::size_t> mistakeKinds(uint32_t since) override {
        return app_.mistakes_->mistakeKinds(since);
    }
    std::vector<const MistakeExercise*> mistakeExercises() override { return app_.mistakes_->mistakeExercises(); }
    // A move missed while guessing (#210): a card among the user's mistakes, as a guided visit's wrong answer.
    bool addMissedCard(MistakeExercise exercise) override {
        if (!addGuessCard(app_.mistakes_->mistakeRecord(), std::move(exercise), epochNow(), trainingScheduler()))
            return false;
        app_.mistakes_->saveMistakeRecord();
        return true;
    }

    // Lichess's puzzles, their module's.
    ThemeResults puzzleTheme(const std::string& theme) override {
        const auto& themes = app_.puzzles_->puzzleRecord().themes;
        const auto it      = themes.find(theme);
        return it == themes.end() ? ThemeResults{} : it->second;
    }
    bool startPuzzleTheme(const std::string& theme) override { return app_.puzzles_->startTheme(theme); }
    bool puzzlesOnDisk() const override { return app_.puzzles_->store() != nullptr; }
    bool puzzlesOnline() const override { return app_.puzzles_->puzzleScopes(); }
    // What calculation's exercises come from (#211): the puzzles' store and rating, the collections, theirs.
    std::shared_ptr<const study::PuzzleStore> puzzleStore() const override { return app_.puzzles_->store(); }
    int puzzleLevel() override { return static_cast<int>(std::lround(app_.puzzles_->puzzleRating().glicko.rating)); }
    const std::vector<Collection>& exerciseCollections() override { return app_.puzzles_->collections(); }
    // The search of exercises filling a collection (#212).
    std::optional<context::ExerciseSearchGlance> exerciseSearch(const std::string& collection) const override {
        const auto& st = app_.hunt_state_;
        if (!st || st->collection != collection) return std::nullopt;
        return context::ExerciseSearchGlance{std::min(st->done(), st->games.size()), st->games.size(), st->counts.found,
                                             st->paused};
    }

    // The file dialogs.
    void choosePuzzleFile() override {
        app_.dialogs_.openFile([&app = app_](const std::string& path) { app.puzzles_->startOffline(path); },
                               {{"zstd", "zst"}, {TR("All files"), "*"}});
    }

    void openWorksheet(const std::string& collection) override { app_.openWorksheet(collection); }  // #214
    // The collections' files (#128).
    void chooseExerciseFile(std::function<void(const std::string&)> chosen) override {
        app_.dialogs_.openFile(
            std::move(chosen),
            {{TR("Exercises"), "epd;pgn;txt;fen"}, {"EPD", "epd"}, {"PGN", "pgn"}, {TR("All files"), "*"}});
    }
    // What a course is studied from (#130).
    bool boardTree(GameTree& tree, std::string& title, bool& chess960) const override {
        const auto& b = app_.board_;
        if (b.tree.main.moves.empty() || app_.boardSession()) return false;
        tree     = b.tree;
        title    = b.title;
        chess960 = b.chess960;
        return true;
    }
    void chooseCourseFile(std::function<void(const std::string&)> chosen) override {
        app_.dialogs_.openFile(std::move(chosen), {{"PGN", "pgn"}, {TR("All files"), "*"}});
    }
    void showDatabasesPage() override {
        app_.page_ = Page::Databases;
        app_.followPage();
    }
    // The endgame lessons, the courses' (#130, point 9).
    bool hasLesson(const std::string& endgame) const override { return app_.courses_->hasLesson(endgame); }
    void startLesson(const std::string& endgame) override { (void)app_.courses_->startLesson(endgame); }
    std::string lessonState(const std::string& endgame) override { return app_.courses_->lessonState(endgame); }

    void saveExerciseFile(const std::string& suggested, const char* format, std::string text) override {
        const std::string ext = std::string(format) == "PGN" ? "pgn" : "epd";
        app_.dialogs_.saveFile(
            [text = std::move(text)](const std::string& path) {
                std::ofstream out(path, std::ios::binary);
                out << text;
                if (!out) Console::instance().add(trf("{}: could not be written", path), true);
            },
            {{format, ext}}, (app_.storage_.root() / suggested).string());
    }

    // The user's names.
    UserNames userNames() const override { return app_.userNames(); }
    void drawPlayerNames(const char* id) override { app_.drawPlayerNames(id); }
    void showNamesSettings() override { app_.page_ = Page::Settings; }

    // The Board page's analysis.
    const EngineEntry* analysisEngine() override { return app_.analysisEngine(); }
    const AnalysisSettings& analysisSettings() override {
        app_.loadBoardSettings();
        return app_.board_.settings.analysis;
    }

    // Games reviewed as the Board page reviews a game.
    const EngineEntry* engineNamed(const std::string& name) const override { return app_.engineNamed(name); }
    std::unique_ptr<ReviewRunner> reviewInBackground(const EngineEntry& engine, const ReplayGame& game,
                                                     int& processes) override {
        // As the Board page reviews a game in the Chess space (#61, #63): nodes, one thread, an empty table each
        // position, Lichess's evaluations kept offline taken as they are, the processes the tournaments leave.
        app_.loadBoardSettings();
        const auto& settings = app_.board_.settings;
        ReviewRunner::Setup setup;
        setup.engine       = engine;
        setup.settings     = settings.analysis;
        setup.game         = game;
        setup.ceiling_ms   = settings.review_ceiling_ms;
        setup.known        = app_.reviewKnown();
        setup.reproducible = true;
        processes          = reviewProcesses(std::max(1, settings.analysis.threads), app_.topology_.physical,
                                             app_.topology_.logical, app_.tournamentCores());
        setup.processes    = processes;
        setup.second_line  = secondLines(game, false);
        auto runner        = std::make_unique<ReviewRunner>();
        runner->start(std::move(setup));
        return runner;
    }
    int64_t reviewCeilingMs() override { return app_.board_.settings.review_ceiling_ms; }
    bool boardAnalysing() const override { return app_.board_.analysing || app_.board_.reviewing(); }

    // The repertoires' positions, their training module's.
    std::array<std::unordered_set<uint64_t>, 2> repertoirePositions() override {
        return app_.rep_training_->repertoirePositions();
    }

    // Games opened on the Board from a session.
    void openDatabaseGame(const std::string& pgn, const std::string& title, const std::filesystem::path& folder,
                          const std::string& name, uint64_t id, int ply) override {
        app_.readOnBoard(pgn, title);
        BoardOrigin origin;
        origin.folder      = folder;
        origin.name        = name;
        origin.id          = id;
        app_.board_origin_ = std::move(origin);
        app_.board_.ply    = std::min(ply, static_cast<int>(app_.board_.game.moves.size()));
    }
    void openGameOnBoard(ReplayGame game, int ply, std::string title) override {
        app_.openOnBoard(std::move(game), ply, false, std::move(title), false);
    }
    std::function<std::optional<double>(const chess::Board&)> offlineScores() const override {
        if (!app_.offline_evals_) return {};
        auto lookup = app_.offline_evals_->lookup();
        if (!lookup) return {};
        return [lookup = std::move(lookup)](const chess::Board& board) -> std::optional<double> {
            const auto e = findEval(*lookup, board);
            if (!e) return std::nullopt;
            const bool white = board.sideToMove() == chess::Color::WHITE;
            if (e->mate != 0) return (e->mate > 0) == white ? 1.0 : 0.0;
            return study::scoreOfCp(white ? e->cp : -e->cp);
        };
    }
    void lineOnBoard(const std::string& start_fen, const std::vector<chess::Move>& moves,
                     const std::vector<chess::Move>& line, const std::string& title) override {
        app_.lineOnBoard(start_fen, moves, line, title);
    }
    std::vector<std::string> gamesInProgress() const override {
        std::vector<std::string> out;
        for (const auto* g : app_.gamesPlayed())
            if (!g->fen.empty()) out.push_back(g->fen);
        return out;
    }
    void toAnalysisPage() override {
        app_.page_ = Page::Analysis;
        app_.followPage();
    }

    // The Board's own game.
    context::ShownGame shownGame() const override {
        const auto& b = app_.board_;
        std::optional<std::pair<std::filesystem::path, uint64_t>> origin;
        if (app_.board_origin_) origin = std::make_pair(app_.board_origin_->folder, app_.board_origin_->id);
        // As the guessing's part always asked (#81): an endgame's or a vision exercise's game counts as the Board's.
        const bool session = app_.rep_training_->onBoard() || app_.puzzles_->onBoard() || app_.mistakes_->onBoard() ||
                             app_.guessing_->onBoard() || app_.courses_->onBoard() || app_.calculation_->onBoard();
        return context::ShownGame{b.game,  b.ply,    b.chess960, b.title, std::move(origin), app_.page_ == Page::Board,
                                  session, b.variant};
    }
    int treeDatabase() const override { return app_.tree_db_; }

    // The Syzygy tables of the disk, and their download.
    std::string diskTablesPaths() override { return app_.endgameTablesPaths(); }
    std::vector<QueueEntry> gameQueueEntries() override { return app_.gameQueueEntries(); }
    void drawGameQueue(const std::string& id) override { app_.drawGameQueue(id); }
    std::vector<QueueEntry> noveltyEntries() override { return app_.noveltyEntries(); }
    void drawNoveltySearch(const std::string& id) override { app_.drawNoveltySearch(id); }
    bool drawNoveltySheet() override { return app_.drawNoveltySheet(); }
    void openNoveltiesFromBoard() override { app_.openNoveltiesFromBoard(); }
    int noveltyThreads() const override { return app_.noveltyThreads(); }
    std::string tablesSetting() const override { return app_.setup_.tb_paths; }
    int diskTablesPieces() override { return app_.diskTablesPieces(); }
    bool diskTablesLocked() const override { return app_.diskTablesLocked(); }
    SyzygyDownload* tablesDownload() override { return app_.syzygy_download_.get(); }
    const SyzygyDownload::State& tablesHeld() override { return app_.syzygyState(); }
    const std::string& tablesDownloadError() const override { return app_.syzygy_error_; }
    const NetFailure& tablesDownloadFailure() const override { return app_.syzygy_failure_; }
    void startTablesDownload() override {
        if (!app_.syzygy_download_ || app_.syzygy_download_->busy()) return;
        app_.syzygy_error_.clear();
        app_.syzygy_failure_ = {};
        app_.syzygy_download_->start();
    }
    void chooseTablesFolder() override { app_.dialogs_.openFolder(Dialogs::Purpose::Tablebases); }

    // The Play page's opponent.
    const PlaySettings& playSettings() override { return app_.playSettings(); }
    const EngineEntry* playEngine() override {
        const EngineEntry* engine = app_.engineNamed(app_.playSettings().engine);
        if (engine && engine->inactive) engine = nullptr;
        return engine ? engine : app_.analysisEngine();
    }
    std::string playOpenings(chess::Color engine_side) override {
        std::string text, tag, note;
        uint64_t least = 1;
        (void)app_.openingSource(app_.playSettings(), engine_side, text, tag, note, least, false);
        return text;
    }
    std::function<std::optional<std::string>(const chess::Board&)> playBook(chess::Color engine_side,
                                                                            std::mt19937& rng) override {
        std::string text, tag, note;
        uint64_t least   = 1;
        const auto& play = app_.playSettings();
        auto source      = app_.openingSource(play, engine_side, text, tag, note, least);
        if (!source) return {};
        auto book = std::make_shared<OpeningBook>(std::move(source), play.vary, least, rng());
        return [book](const chess::Board& board) { return book->move(board); };
    }
    void showPlayPage() override { app_.page_ = Page::Play; }
    int humanRating() override { return app_.humanRating(); }
    int humanOpponentRating() override { return app_.humanOpponentRating(); }

    // The positions played with a goal (#208): a card of the day's review played at the next frame (the end that asks
    // for it is being drawn), the Play page's sheet with the Board's position, the last game with a goal.
    bool playPositionCard(const PositionCard& card) override {
        app_.training_->closeSessionForAnother();
        App::PositionStart start;
        start.fen           = card.fen;
        start.white         = card.white;
        start.goal          = card.goal;
        start.moves         = GOAL_REVIEW_MOVES;
        start.start_cp      = card.cp;
        start.card          = card.fen;
        app_.position_next_ = std::move(start);
        app_.toStudyBoard();
        return true;
    }
    void playBoardPosition() override { app_.playBoardPosition(); }
    const GoalRecord* lastGoalGame() override {
        const auto& games = app_.playedGames();
        for (auto it = games.rbegin(); it != games.rend(); ++it)
            if (it->goal.goal != PlayGoal::None) return &it->goal;
        return nullptr;
    }

    // The Openings page and its repertoires.
    RepertoireShelf& repertoires() override { return app_.repertoires(); }
    bool measuredOn(const std::filesystem::path& folder) const override {
        return !app_.coverage_left_.contains(folder);
    }
    void showOpeningsPage() override { app_.page_ = Page::Openings; }

    // The user's correspondence games, on Lichess and on chess.com.
    bool playingOnline() const override { return !app_.gamesPlayed().empty(); }
    int correspondencePly(const ReplayGame& line) const override {
        return app_.correspondencePly(line, false, INT32_MAX);
    }

    // The Board as the repertoires' training asks on it.
    void askAgainAt(int ply) override {
        auto& b = app_.board_;
        if (b.game.moves.size() > static_cast<std::size_t>(ply)) {
            b.game.moves.resize(static_cast<std::size_t>(ply));
            b.tree = GameTree{b.game, {}};
        }
        b.line = -1;
        b.ply  = ply;
        b.selected.reset();
    }
    void showTreeAt(int ply) override {
        if (app_.board_.ply > ply) app_.board_.ply = ply;
        app_.board_side_tab_ = 2;
    }
    void sayOnBoard(const std::string& text) override {
        app_.board_.message       = text;
        app_.board_.message_error = true;
    }

    // The views and the pages offered once.
    bool hasViews() const override { return !app_.views_.empty(); }
    std::string viewName() const override { return app_.views_.empty() ? std::string() : app_.view().name; }
    bool viewHolds(views::PageId page) const override { return !app_.views_.empty() && app_.view().holds(page); }
    bool viewsHold(views::PageId page) const override {
        return std::any_of(app_.views_.begin(), app_.views_.end(), [&](const auto& v) { return v.holds(page); });
    }
    void addToView(views::PageId page, const std::vector<views::PageId>& after,
                   const std::vector<views::PageId>& before) override {
        if (app_.views_.empty()) return;
        auto& view  = app_.views_[static_cast<std::size_t>(app_.view_)];
        auto& pages = view.pages;
        auto at     = pages.end();
        for (const auto p : after)
            if (at == pages.end()) at = std::find(pages.begin(), pages.end(), p);
        if (at != pages.end()) {
            ++at;
        } else {
            for (const auto p : before)
                if (at == pages.end()) at = std::find(pages.begin(), pages.end(), p);
        }
        pages.insert(at, page);
        views::tidy(view);
        app_.saveViews();
    }
    std::vector<std::string> pagesOffered() const override { return app_.storage_.pagesOffered(); }
    void setPagesOffered(const std::vector<std::string>& pages) override { app_.storage_.setPagesOffered(pages); }

    // The Training page among the program's pages.
    void toTrainingPage() override { app_.page_ = Page::Training; }
    bool trainingPageShown() const override { return app_.page_ == Page::Training; }
    bool boardGamePlayed() const override {
        return (app_.board_.match && app_.board_.match_state.running) || app_.engineGameRunning();
    }

   private:
    // The user's games of a tournament kept with their review held until its end (#95), in the order they ended.
    std::vector<FinishedGame*> held(const std::string& tournament) const {
        std::vector<FinishedGame*> out;
        for (auto& f : app_.lichess_finished_)
            if (f.held && f.game.tournament == tournament) out.push_back(&f);
        return out;
    }

    App& app_;
    // The column's tab and the analysis before a pause to analyse (#210), given back after it.
    int paused_tab_        = 0;
    bool paused_analysing_ = false;
};

void App::initChessModules() {
    modules_context_ = std::make_unique<ModulesContext>(*this);
    tv_              = std::make_unique<LichessTvPage>(*modules_context_);
    arenas_          = std::make_unique<LichessArenasPage>(*modules_context_);
    bot_             = std::make_unique<LichessBotPage>(*modules_context_);
    puzzles_         = std::make_unique<PuzzlesPage>(*modules_context_);
    collections_     = std::make_unique<CollectionsPage>(*modules_context_, *puzzles_);
    mistakes_        = std::make_unique<MistakesPage>(*modules_context_);
    guessing_        = std::make_unique<GuessPage>(*modules_context_);
    courses_         = std::make_unique<CoursesPage>(*modules_context_);
    calculation_       = std::make_unique<CalculationPage>(*modules_context_);
    achievements_      = std::make_unique<AchievementsPage>(*modules_context_);
    played_            = std::make_unique<PlayedPositionsPage>(*modules_context_);
    endgames_        = std::make_unique<EndgamesPage>(*modules_context_);
    vision_          = std::make_unique<VisionPage>(*modules_context_);
    rep_training_    = std::make_unique<RepertoireTrainingPage>(*modules_context_);
    analysis_projects_ = std::make_unique<AnalysisProjectsPage>(*modules_context_);
    // The Training page and the kinds of training that plug into it, in the order the Board asks them which holds it.
    training_ = std::make_unique<TrainingPage>(
        *modules_context_,
        std::vector<TrainingKind*>{rep_training_.get(), puzzles_.get(), collections_.get(), mistakes_.get(),
                                   guessing_.get(), courses_.get(), calculation_.get(), endgames_.get(), vision_.get(),
                                   played_.get(), achievements_.get()});
}

void App::lineOnBoard(const std::string& start_fen, const std::vector<chess::Move>& moves,
                      const std::vector<chess::Move>& line, const std::string& title) {
    if (line.empty()) return;
    chess::Board want = start_fen.empty() ? chess::Board() : chess::Board(start_fen);
    for (const auto& m : moves) want.makeMove<true>(m);
    auto& b                  = board_;
    const chess::Board shown = boardAt(b.game, b.chess960, b.ply);
    const bool session       = rep_training_->onBoard() || puzzles_->onBoard() || mistakes_->onBoard() ||
                               guessing_->onBoard() || courses_->onBoard() || calculation_->onBoard();
    // A variant's game (#215) takes no chess line: the line opens as a game of its own.
    const bool same = shown.getFen(false) == want.getFen(false) && !session && !b.variantGame();
    if (same && page_ == Page::Board) {
        auto before = boardSnapshot();
        int at_line = b.line, at = b.ply;
        for (const auto& move : line) std::tie(at_line, at) = playInTree(b.tree, b.chess960, at_line, at, move);
        boardChanged(std::move(before));
        b.game = lineOf(b.tree, at_line);
        showBoardLine(at_line, b.ply + 1);
        boardToast(TR("The project's best line, a variation · Ctrl+Z takes it away"));
        return;
    }
    ReplayGame game;
    game.start_fen     = start_fen;
    chess::Board board = start_fen.empty() ? chess::Board() : chess::Board(start_fen);
    const auto add     = [&](chess::Move m) {
        ReplayMove r;
        r.move  = m;
        r.san   = chess::uci::moveToSan(board, m);
        r.mover = board.sideToMove();
        board.makeMove<true>(m);
        game.moves.push_back(std::move(r));
    };
    for (const auto& m : moves) add(m);
    for (const auto& m : line) add(m);
    openOnBoard(std::move(game), static_cast<int>(moves.size()), false, title, false);
}

void App::drawBoardKept() {
    if (aidsLocked() || board_.chess960 || engineGameHidesAids() || trainingHidesAids()) return;
    const auto& b    = board_;
    const auto board = boardAt(b.game, b.chess960, b.ply);
    const auto kept  = analysis_projects_->kept(board);
    if (!kept || kept->line.empty()) return;
    const bool white = board.sideToMove() == chess::Color::WHITE;
    const int cp     = white ? kept->cp : -kept->cp;
    const int mate   = white ? kept->mate : -kept->mate;
    const auto value = mate ? fmt::format("#{}", mate) : fmt::format("{:+.2f}", cp / 100.0);
    const auto days  = std::max<int64_t>(0, (std::time(nullptr) - kept->at) / 86400);
    const auto when  = days == 0 ? std::string(TR("today")) : trn("{} day ago", "{} days ago", days, days);
    ui::inlineIcon(ui::Icon::Tree, ui::ACCENT);
    ImGui::SameLine();
    ImGui::TextUnformatted(trf("Already analysed: {} {} · depth {} · {}", ui::numbered(board, kept->line.front()),
                               value, kept->depth, when)
                               .c_str());
    if (ImGui::IsItemHovered()) {
        std::string line;
        auto walk = board;
        for (const auto& m : kept->line) {
            if (!line.empty()) line += ' ';
            line += ui::numbered(walk, m);
            walk.makeMove(m);
        }
        ImGui::SetTooltip("%s", trf("{}, by {}, kept: found again by any move order. {}", line, kept->engine,
                                    TR("Scores are White's."))
                                    .c_str());
    }
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Insert the line"))) {
        std::vector<chess::Move> moves;
        for (int i = 0; i < b.ply && i < static_cast<int>(b.game.moves.size()); ++i)
            moves.push_back(b.game.moves[static_cast<std::size_t>(i)].move);
        lineOnBoard(b.game.start_fen, moves, kept->line, b.title);
    }
}

// The Training page's hooks in fastchess-gui's pages (#80), which do not include its module's header.
void App::drawTraining() { training_->draw(); }
const char* App::trainingGuideTopic() const { return training_->guideTopic(); }

// The training sessions on the Board page (board_session.hpp, #107): one at a time holds the Board, the Training page
// knows which.
BoardSession* App::boardSession() const { return training_->boardSession(); }

bool App::drawBoardSession() {
    auto* session = boardSession();
    if (!session) return false;
    session->drawSessionPage();
    return true;
}

bool App::boardSessionMove(chess::Move move) {
    auto* session = boardSession();
    if (!session) return false;
    session->sessionMove(move);
    return true;
}

void App::leaveBoardSession() {
    if (auto* session = boardSession()) session->sessionDropped();
}

const char* App::sessionGuideTopic() const {
    const auto* session = boardSession();
    return session ? session->guideTopic() : nullptr;
}

bool App::trainingHidesAids() const {
    // The question of the training session that holds the Board, whatever its kind (#76, #80–#82).
    const auto* session = boardSession();
    return session && session->hidesAids();
}

// The arenas' hooks in fastchess-gui's pages (#95), which do not include its module's header.
bool App::arenaHoldsAids() const { return arenas_->holdsAids(); }
void App::drawSwissNotice() { arenas_->drawSwissNotice(); }

// Lichess TV's hooks in fastchess-gui's pages (#86), which do not include its module's header.
bool App::tvOnBoard() const { return tv_->onBoard(); }
void App::leaveTvBoard() { tv_->leaveBoard(); }
void App::drawTvBoardCard() { tv_->drawBoardCard(); }
void App::drawTvEngineLine(const EngineEntry& e) { tv_->drawEngineLine(e.name); }
std::string App::tvName(const std::string& name) { return fcg::tvName(name); }

// The Lichess bot's hooks in fastchess-gui's pages (#85), which do not include its module's header.
void App::drawBotPart(const EngineEntry& e) { bot_->drawEnginePart(e, lichess_engine_enter_); }
void App::drawBotRunning(bool home) { bot_->drawRunning(home); }
int App::botThreads() const { return bot_->threads(); }
bool App::botOnBoard() const { return bot_->onBoard(); }
bool App::botShown() const { return bot_->shown(); }
void App::drawBotGameCard() { bot_->drawBoardCard(); }
const lichess::BoardState& App::botGame() const { return bot_->game(); }
std::optional<std::string> App::botStripClock(chess::Color side) const { return bot_->stripClock(side); }
void App::leaveBotBoard() { bot_->leaveBoard(); }
bool App::botLive() const { return bot_->live(); }
void App::drawQuitBot() {
    // Close anyway: RookStudio closes, the bot's question answered (requestQuit() asks the others first).
    if (bot_->drawQuitQuestion(std::exchange(quit_bot_open_, false))) {
        quit_bot_said_ = true;
        requestQuit();
    }
}

void App::initChessServers() {
    // Scripted screenshots ask nothing of the internet (AppOptions::scripted): Lichess, its database, TWIC, chess.com
    // and FIDE pointed at a port of this machine where nothing listens, before anything asks them; a focus word puts a
    // test's server in place of one (lichess-api=, lichess-database=, twic-server=, chesscom-server=, fide-server=).
    if (options_.scripted) {
        const std::string nowhere = "http://127.0.0.1:9";
        lichess::servers() = lichess::Servers{nowhere, nowhere + "/tb", nowhere + "/explorer", nowhere + "/engine"};
        lichess::setDatabaseServer(nowhere);
        twic::setServer(nowhere);
        chesscom::setServer(nowhere);
        fide::setServer(nowhere + "/players_list.zip");
    }
    // A test's Lichess (--focus lichess-api=http://127.0.0.1:PORT), in place before anything asks lichess.org: the
    // games in progress are asked at the first frame, before the focus words are read.
    if (const auto& w = options_.focus_window; w.rfind("lichess-api=http://127.0.0.1:", 0) == 0) {
        const auto comma   = w.find(',');
        const auto base    = w.substr(12, comma == std::string::npos ? std::string::npos : comma - 12);
        lichess::servers() = lichess::Servers{base, base + "/tb", base + "/explorer", base + "/engine"};
    }
}

void App::pollChess() {
    pollLichess();             // a link, a sync, the broadcasts: whatever page shows
    pollLichessProfile();      // the account's profile: its answer, the copy kept on disk, another account (#46)
    pollLinkJob();             // a Lichess link pasted: its game asked, its import
    pollLichessPlaying();      // the user's games in progress on Lichess, and what they lock (#48)
    pollChesscomDaily();       // those by correspondence on chess.com (#238)
    pollFollowedPlayers();     // the players followed live, their games in the mosaic (#50)
    pollCast();                // a tournament on the user's own Lichess broadcast, once allowed (#51)
    pollPrep();                // a game prepared against an opponent: their games (#52)
    pollDossier();             // a player's dossier: the job that ended, their Lichess games that came (#90)
    pollOpeningReport();       // an opening report: its sections, evaluations, summary, Lichess's answers (#91)
    pollExport();              // the Export sheet: a file written in the background, its weight estimated (#93)
    pollVideo();               // the Board game's video: its media folder followed, the board following it (#186)
    pollLesson();              // a lesson recorded: the board's changes as its steps (#186)
    pollEvalsReading();        // Lichess's evaluations database read for a book (#53)
    pollOfflineEvals();        // Lichess's evaluations kept offline: a preparation's runs, its end (#58)
    pollToLichess();           // a game shared, a position played out, a game bookmarked on Lichess (#54)
    pollStudies();             // the user's Lichess studies: read, imported, followed, a game sent (#79)
    pollTheory();              // the theory studies: read, read again when their files change (#77)
    pollRepertoireGames();     // In your lines, the live games through them, the positions followed (#178)
    rep_training_->poll();     // a repertoire's training: a session's cards prepared, its first question (#76)
    puzzles_->poll();
    collections_->poll();  // a file of exercises read (#128)          // Lichess's puzzles: a preparation's end, the
                           // batch online's requests (#80)
    mistakes_->poll();         // the user's mistakes: looked for, their games reviewed, a session's engine (#81)
    guessing_->poll();         // guessing the moves: a game drawn at random, the theory, the engine's searches (#81)
    courses_->poll();          // a course's question: its clock (#130)
    calculation_->poll();      // a calculation exercise: the engine's searches, its verdict (#211)
    achievements_->poll();     // the achievements: counted in the background as the pages come into sight (#213)
    pollHunt();                // exercises drawn from a database: what the search found, its state kept (#212)
    pollTablesDownload();      // the Syzygy tables' download: its end, the tables loaded again (#82)
    vision_->poll();           // board vision: the coordinates' thirty seconds, the blindfold game (#82)
    endgames_->poll();         // the endgames: the tables' answers and moves (#82)
    pollEndgameCheck();        // a finished tournament's endgames against the tables (#94)
    pollEngineGame();          // a game against an engine: kept at each move, its end, a hint (#83)
    pollPlayTournaments();     // a tournament of the user's own: the engines' games in the background (#219)
    pollOnlinePlay();          // playing on Lichess: a seek, the challenges, the game on the Board (#84)
    bot_->poll();              // a Lichess bot for an engine: its account, its challenges, its game (#85)
    pollLichessEngines();      // the engines offered to lichess.org: their registrations, guards, requests (#96)
    pollBroadcastStandings();  // a broadcast's standings, a search among the broadcasts (#55)
    pollFideCards();           // a FIDE card asked for (#57)
    pollEnginePicker();
    pollEngineVersions();  // an engine's old versions deleted once the tournaments that play them are over (#65)
    pollQuestions();       // the answers, the assistant's download, its model unloaded when unused
    analysis_projects_->poll();  // the analysis projects: their cores, the games in progress they keep away from (#200)
    pollNovelties();             // the searches of novelties, one more kind of them (#179)
    pollEboard();                // an electronic board: its ports, its events, the game following it (#132)
    pollAwake();                 // the display or the machine kept awake while it is needed (#245)
    voice::poll();               // the moves said aloud: the sentence waiting, its pack decoded (#250)
}

void App::pollAwake() {
    Awake::Wants wants;
    // Watched or played without the mouse or the keyboard: a video or a lesson playing (the panel plays a lesson's
    // voice), a lesson recorded, a live game: on Lichess, against an engine (not one waiting for Resume), on an
    // electronic board.
    wants.display = (video_.player && video_.player->playing()) || lessonRecording() || liveGameOn() != nullptr ||
                    (engine_game_ && !engine_game_->over && !engine_game_->waiting) || eboardInGame();
    // The engines working through the night.
    wants.machine = analysis_projects_->projects().anyRunning() || !queue_runs_.empty() || quality_job_ ||
                    (novelties_ && novelties_->anyRunning()) || (hunt_ && hunt_state_ && !hunt_state_->paused) ||
                    (tour_engines_ && tour_engines_->playingCount() > 0);  // a tournament's engines' games (#219)
    awake_.follow(wants);
}

bool App::applyChessFocusWord(const std::string& w) {
    // Tried in this order, before fastchess-gui's words: the first entry whose pattern matches the word is applied
    // (focus_words.hpp).
    FocusWords words(w);
    words.on({"chess-home"}, [&] { page_ = Page::ChessHome; });
    // rail-folded[,WORD]: the rail folded away (#251), for this run only (the profile keeps what it had); then WORD,
    // another of these words (rail-folded,board-analyse).
    words.on({"rail-folded", "rail-folded,*"}, [&] {
        rail_folded_ = true;
        if (const auto comma = w.find(','); comma != std::string::npos) focus_next_ = w.substr(comma + 1);
    });
    // An electronic board (#132): eboard, a simulated DGT board in the start position on the Board; eboard=SCENE:
    // play (a game begun on it, a move taken back and another played), impossible (a rook moved through its pawn),
    // knocked (pieces knocked over), detail (its detail open), editor (the position editor following it), game (a
    // game against the Play page's engine, 1.e4 made on the board), denied (its port refused).
    words.on({"eboard", "eboard=*"}, [&] {
        toStudyBoard();
        page_ = Page::Board;
        connectSimulatedEboard(w.size() > 7 ? w.substr(7) : std::string());
    });
    words.on({"databases"}, [&] { page_ = Page::Databases; });
    // Exercises drawn from a database (#212): databases-hunt, the first database's list with the panel under it (the
    // search's card when one is kept for it); databases-hunt=WORDS, through that quick filter.
    words.on({"databases-hunt", "databases-hunt=*"}, [&] {
        db_selected_ = 0;
        if (w.size() > 15) std::snprintf(db_filter_.data(), db_filter_.size(), "%s", w.substr(15).c_str());
        openHuntPanel();
    });
    // The themes of the games (#162): databases-themes[=KEY], the first database's Themes tab (its games classified
    // in the background), a theme found chosen by its key ("isolated-d-pawn"), `mine` the first of the user's, or
    // `paused` its run paused as it starts; databases-file-theme, the list with Ctrl+T's box open on its first game.
    words.on({"databases-themes", "databases-themes=*"}, [&] {
        page_           = Page::Databases;
        db_selected_    = 0;
        db_list_        = true;
        db_tournaments_ = false;
        db_names_tab_   = THEMES_TAB;
        const auto key  = w.size() > 17 ? w.substr(17) : std::string();
        if (const auto t = study::themeOfKey(key)) themes_row_ = static_cast<int>(*t);
        themes_pause_start_ = key == "paused";  // the run shown as it starts
        if (key == "mine" && !shelf().entries().empty())
            if (const auto db = shelf().open(0); db && !db->snapshot()->ownThemes()->empty())
                themes_row_ = THEMES_OWN + static_cast<int>(db->snapshot()->ownThemes()->themes.front().id);
    });
    // A database's texts (#163): databases-texts, the first database's card with its texts, the first one chosen;
    // databases-text[=N], its text N read (the first by default), databases-text-find=WORDS the first read with WORDS
    // found (the first text that has them); databases-text-edit[=N|new], text N written, or a new one;
    // databases-texts-export[=N], the Export sheet of its texts (text N alone); databases-intro[=open], the list with
    // its introduction folded, or unfolded.
    words.on({"databases-texts"}, [&] {
        page_        = Page::Databases;
        db_selected_ = 0;
        db_list_     = false;
        if (const auto* t = databaseTexts(0, true); t && !t->texts.empty()) db_text_row_ = 0;
    });
    words.on({"databases-text", "databases-text=*"}, [&] {
        const auto n = w.size() > 15 ? std::atoi(w.substr(15).c_str()) : 0;
        if (databaseTexts(0, true)) openTextReader(0, static_cast<std::size_t>(std::max(0, n)));
    });
    words.on({"databases-text-find=*"}, [&] {
        const auto* t = databaseTexts(0, true);
        if (!t) return;
        const auto words_found = w.substr(20);
        const auto hits        = searchTexts(t->bodies, words_found);
        openTextReader(0, hits.empty() ? 0 : hits.front().text, words_found);
    });
    words.on({"databases-texts-export", "databases-texts-export=*"}, [&] {  // =N: text N alone
        page_        = Page::Databases;
        db_selected_ = 0;
        if (!databaseTexts(0, true)) return;
        if (w.size() > 23)
            openTextsExport(0, static_cast<std::size_t>(std::max(0, std::atoi(w.substr(23).c_str()))), false);
        else
            openTextsExport(0, std::nullopt, false);
    });
    words.on({"databases-text-edit", "databases-text-edit=*"}, [&] {
        const auto what = w.size() > 20 ? w.substr(20) : std::string("0");
        if (!databaseTexts(0, true)) return;
        if (what == "new")
            openTextEditor(0, std::nullopt);
        else
            openTextEditor(0, static_cast<std::size_t>(std::max(0, std::atoi(what.c_str()))));
    });
    words.on({"databases-intro", "databases-intro=*"}, [&] {
        page_        = Page::Databases;
        db_selected_ = 0;
        db_list_     = true;
        if (const auto* t = databaseTexts(0, true); t && w == "databases-intro=open")
            intro_unfolded_ = t->folder.string();
    });
    words.on({"databases-file-theme"}, [&] {
        page_        = Page::Databases;
        db_selected_ = 0;
        db_list_     = true;
        if (!shelf().entries().empty()) openFileTheme(0, {0});
    });
    words.on({"databases-list", "databases-list=*"}, [&] {
        // The first database's games; databases-list=WORDS: through that quick filter.
        page_        = Page::Databases;
        db_selected_ = 0;
        db_list_     = true;
        if (w.size() > 15) std::snprintf(db_filter_.data(), db_filter_.size(), "%s", w.substr(15).c_str());
    });
    // A video attached to a game (#186): board-attach=VIDEO, the card attaching it to the Board's game;
    // board-video[-OPTIONS]=FILE, a PGN file's first game on the Board, its video then played (play), synced (sync),
    // folded (fold) or at a time (atSECONDS), the options joined by '-' ("board-video-sync-at400=game.pgn").
    words.on({"board-attach=*"}, [&] {
        toStudyBoard();
        const auto file = w.substr(13);
        attachVideoFile(std::filesystem::path(std::u8string(file.begin(), file.end())));
    });
    words.on({"board-video=*", "board-video-*=*"}, [&] {
        const auto eq = w.find('=');
        dropFile(w.substr(eq + 1));
        toStudyBoard();
        video_.asked.clear();
        std::istringstream in(eq > 12 ? w.substr(12, eq - 12) : std::string());
        for (std::string option; std::getline(in, option, '-');)
            if (!option.empty()) video_.asked.push_back(option);
    });
    words.on({"board-alike*"}, [&] {  // board-alike[=KIND]: games like the Board's (#169)
        toStudyBoard();
        openAlike(w.size() > 12 ? std::atoi(w.c_str() + 12) : 0);
    });
    words.on({"board-tree-list"}, [&] {  // the Tree tab on the list shown by the Databases page (#172)
        toStudyBoard();
        board_side_tab_      = 2;
        tree_filter_request_ = true;
    });
    words.on({"databases-search", "databases-search-position", "databases-search-character"}, [&] {
        // The first database's games with the search panel; its position searched.
        page_               = Page::Databases;
        db_selected_        = 0;
        db_list_            = true;
        db_search_open_     = true;
        db_search_.position = w == "databases-search-position";
        if (w == "databases-search-character") search_select_ = TabCharacter;  // #168
        std::snprintf(db_search_.year_from.data(), db_search_.year_from.size(), "2020");
    });
    words.on({"databases-search-pattern*", "databases-search-text*"}, [&] {
        // databases-search-pattern[=PRESET][,WORD], databases-search-text[=PRESET][,WORD]: the first database's
        // search panel on its Pattern tab (#89), a preset set (its key: knight-fork, h7-sacrifice…), its text
        // shown; then WORD, another of these (databases-import-into=FILE: an import going on).
        const auto comma = w.find(',');
        if (comma != std::string::npos) focus_next_ = w.substr(comma + 1);
        const auto word = w.substr(0, comma);
        page_           = Page::Databases;
        db_selected_    = 0;
        if (const auto eq = word.find('='); eq != std::string::npos) {
            const auto key = word.substr(eq + 1);
            for (std::size_t i = 0; i < study::patternPresets().size(); ++i)
                if (study::patternPresets()[i].key == key) applyPatternPreset(i);
        }
        openSearchOn(TabPattern);
        db_selected_       = 0;
        pattern_text_open_ = word.rfind("databases-search-text", 0) == 0;
    });
    words.on({"databases-search-route*"}, [&] {
        // databases-search-route[=b1,d2,f1,g3]: the Manoeuvre tab, the man of the first square on the Board page's
        // position going along that route.
        page_        = Page::Databases;
        db_selected_ = 0;
        openSearchOn(TabRoute);
        db_selected_ = 0;
        if (const auto eq = w.find('='); eq != std::string::npos) {
            auto& r = db_search_.route;
            r.squares.clear();
            for (std::size_t at = eq + 1; at + 1 < w.size() + 1;) {
                const auto comma = w.find(',', at);
                const auto item  = w.substr(at, comma == std::string::npos ? std::string::npos : comma - at);
                if (item.size() == 2 && item[0] >= 'a' && item[0] <= 'h' && item[1] >= '1' && item[1] <= '8')
                    r.squares.push_back(static_cast<uint8_t>((item[1] - '1') * 8 + (item[0] - 'a')));
                if (comma == std::string::npos) break;
                at = comma + 1;
            }
            const auto board = boardAt(board_.game, board_.chess960, board_.ply);
            if (!r.squares.empty()) {
                const auto piece = board.at(chess::Square(r.squares[0]));
                if (piece != chess::Piece::NONE) {
                    r.side = piece.color() == chess::Color::WHITE ? 0 : 1;
                    r.kind = static_cast<int>(piece.type());
                }
            }
        }
    });
    words.on({"databases-search-structure"}, [&] {
        // The Structure tab: the Board page's pawns, searched.
        page_        = Page::Databases;
        db_selected_ = 0;
        openSearchOn(TabStructure);
        db_selected_ = 0;
    });
    words.on({"databases-care", "databases-care=*"}, [&] {
        // databases-care[=names|games|eco|checks|check|pair]: the first database's maintenance (#88), at that part;
        // games: what the games say (#160); eco: there, the ECO and opening filled in, its preview (#162); check: its
        // check started; pair: its first group of duplicates compared.
        const auto part = w.size() > 15 ? w.substr(15) : std::string("duplicates");
        openCare(0, part == "names"                       ? CarePart::Names
                    : part == "games" || part == "eco"    ? CarePart::Games
                    : part == "checks" || part == "check" ? CarePart::Checks
                                                          : CarePart::Duplicates);
        care_eco_open_ = part == "eco";
        if (care_) {
            care_->start_check     = part == "check";
            care_->open_first_pair = part == "pair";
        }
    });
    words.on({"dossier=*", "dossier-lichess=*"}, [&] {
        // dossier=NAME[@TAB]: the dossier of NAME (as the databases write it) over the Databases page (#90), at
        // its tab (overview, openings, rating, style, moves, lichess); dossier-lichess=ACCOUNT[@TAB]: theirs from the
        // Lichess page's "Prepare a game against", its Lichess source ticked (with lichess-api= before it).
        const bool online = w[7] == '-';
        auto spec         = w.substr(w.find('=') + 1);
        std::string tab;
        if (const auto at = spec.rfind('@'); at != std::string::npos) {
            tab  = spec.substr(at + 1);
            spec = spec.substr(0, at);
        }
        page_ = online ? Page::Lichess : Page::Databases;
        study::DossierSubject subject;
        subject.name = spec;
        if (online) subject.lichess = spec;
        openDossier(std::move(subject), online);
        if (dossier_) {
            dossier_->tab = tab == "openings"  ? 1
                            : tab == "rating"  ? 2
                            : tab == "style"   ? 3
                            : tab == "moves"   ? 4
                            : tab == "lichess" ? 5
                                               : 0;
            dossier_->places_focus = tab == "places";  // the overview's card of the places played (#225)
        }
    });
    words.on({"fide-browse", "fide-browse=*"}, [&] {
        // fide-browse[=CHIP+CHIP…]: FIDE's list browsed (#225), its chips all, women, juniors, seniors50, seniors65,
        // rises, rapid, blitz.
        openFideBrowse();
        auto& b        = *fide_browse_;
        const auto has = [&](std::string_view chip) {
            const auto eq = w.find('=');
            if (eq == std::string::npos) return false;
            const auto spec = "+" + w.substr(eq + 1) + "+";
            return spec.find("+" + std::string(chip) + "+") != std::string::npos;
        };
        b.own_federation = !has("all");
        b.women          = has("women");
        b.age            = has("juniors")     ? study::FideAge::Juniors
                           : has("seniors50") ? study::FideAge::Seniors50
                           : has("seniors65") ? study::FideAge::Seniors65
                                              : study::FideAge::Any;
        b.rises          = has("rises");
        b.speed          = has("rapid") ? 1 : has("blitz") ? 2 : 0;
    });
    words.on({"fide-card=*"}, [&] {
        // fide-card=ID: the FIDE card of a player (#57, #225) over FIDE's list browsed, as Enter on its row opens it:
        // from the cards kept in the profile, else from the list kept there; nothing asked of Lichess.
        const auto id = std::atoll(w.substr(10).c_str());
        openFideBrowse();
        if (const auto* kept = fideCards().byId(id)) {
            showFideCard(*kept, kept->name);
        } else if (const auto list = fideList(); list && id > 0 && id <= UINT32_MAX) {
            if (const auto i = list->byId(static_cast<uint32_t>(id))) {
                const auto p = list->player(*i);
                lichess::FideCard c;
                c.id         = p.id;
                c.name       = std::string(p.name);
                c.title      = p.title;
                c.federation = p.federation;
                c.year       = p.born;
                c.standard   = p.standard;
                c.rapid      = p.rapid;
                c.blitz      = p.blitz;
                showFideCard(std::move(c), std::string(p.name));
            }
        }
    });
    words.on({"tournaments-map", "tournaments-map=*"}, [&] {
        // tournaments-map[=DATABASE]: the places played (#225), the Tournaments' map of the first database or of the
        // one of that name.
        page_            = Page::Databases;
        db_selected_     = 0;
        db_list_         = true;
        db_tournaments_  = true;
        tournaments_map_ = true;
        const auto eq    = w.find('=');
        auto& s          = shelf();
        for (std::size_t i = 0; i < s.entries().size(); ++i)
            if (eq != std::string::npos && s.entries()[i].name == w.substr(eq + 1)) db_selected_ = static_cast<int>(i);
    });
    words.on({"tournaments", "tournaments=*", "crosstable=*"}, [&] {
        // tournaments[=DATABASE]: the tournaments of the first database, or of the one of that name (#92);
        // crosstable=WORDS[@DATABASE]: the crosstable of its first tournament whose name holds WORDS, once listed.
        const bool table = w[0] == 'c';
        auto spec        = w.find('=') == std::string::npos ? std::string() : w.substr(w.find('=') + 1);
        std::string base = table ? std::string() : spec;
        if (table) {
            if (const auto at = spec.rfind('@'); at != std::string::npos) {
                base = spec.substr(at + 1);
                spec = spec.substr(0, at);
            }
            crosstable_request_ = std::make_pair(spec, base);
        }
        page_           = Page::Databases;
        db_selected_    = 0;
        db_list_        = true;
        db_tournaments_ = true;
        auto& s         = shelf();
        for (std::size_t i = 0; i < s.entries().size(); ++i)
            if (!base.empty() && s.entries()[i].name == base) db_selected_ = static_cast<int>(i);
    });
    words.on({"crosstable-tab=*"}, [&] {
        // crosstable-tab=N,WORD: the tab the next crosstable opens on (#164: a team event's 0 Teams, 1 Matches, 2
        // Boards, 3 Players, 4 Their moves; a knockout's 0 Bracket, 1 Players, 2 Their moves; a players' crosstable's
        // 0 Crosstable, 1 Their moves, #175), then WORD (crosstable=…).
        auto spec = w.substr(15);
        if (const auto comma = spec.find(','); comma != std::string::npos) {
            focus_next_ = spec.substr(comma + 1);
            spec        = spec.substr(0, comma);
        }
        crosstable_tab_request_ = std::atoi(spec.c_str());
    });
    words.on({"broadcast-follow=*"}, [&] {
        // broadcast-follow=ROUND@TOUR@NAME[@FORMAT][,WORD]: a broadcast's round followed (lichess-api= before it),
        // its mosaic shown (#92); then WORD, another of these (broadcast-crosstable).
        auto spec = w.substr(17);
        if (const auto comma = spec.find(','); comma != std::string::npos) {
            focus_next_ = spec.substr(comma + 1);
            spec        = spec.substr(0, comma);
        }
        std::vector<std::string> parts;
        for (std::size_t at = 0;;) {
            const auto end = spec.find('@', at);
            parts.push_back(spec.substr(at, end == std::string::npos ? std::string::npos : end - at));
            if (end == std::string::npos) break;
            at = end + 1;
        }
        lichess::BroadcastEntry entry;
        entry.round.id   = parts[0];
        entry.round.name = "Round";
        if (parts.size() > 1) entry.tour.id = parts[1];
        if (parts.size() > 2) entry.tour.name = parts[2];
        if (parts.size() > 3) entry.tour.format = parts[3];
        page_ = Page::Lichess;
        followBroadcast(entry, true);
    });
    words.on({"broadcast-crosstable"}, [&] {  // the followed round's crosstable in place of its mosaic (#92)
        broadcast_crosstable_ = true;
    });
    words.on({"fide-server=http://127.0.0.1:*"}, [&] {
        // fide-server=http://127.0.0.1:PORT[,WORD]: a test's server in place of ratings.fide.com (#88), on this
        // machine only; then WORD, another of these.
        const auto comma = w.find(',');
        const auto from  = std::string_view("fide-server=").size();
        fide::setServer(w.substr(from, comma == std::string::npos ? std::string::npos : comma - from));
        if (comma != std::string::npos) focus_next_ = w.substr(comma + 1);
    });
    words.on({"databases-report"}, [&] {  // the report on the first database (#165)
        page_        = Page::Databases;
        db_selected_ = 0;
        openListReport(false);
    });
    words.on({"databases-import-into=*"}, [&] {  // databases-import-into=FILE: into the first database
        page_        = Page::Databases;
        db_selected_ = 0;
        importIntoDatabase(0, std::filesystem::path(w.substr(22)));
    });
    words.on({"databases-import=*"}, [&] {  // databases-import=FILE: into a new database named after it
        page_ = Page::Databases;
        importIntoDatabase(-1, std::filesystem::path(w.substr(17)));
    });
    words.on({"openings", "openings-theory", "openings-catalogue"}, [&] {
        // The Openings page; its Theory part (#77), its Catalogue (#176).
        page_          = Page::Openings;
        openings_part_ = w == "openings-theory"      ? OpeningsPart::Theory
                         : w == "openings-catalogue" ? OpeningsPart::Catalogue
                                                     : OpeningsPart::Repertoires;
    });
    words.on({"openings-tree", "openings-coverage", "openings-training", "openings-lines"}, [&] {
        // The repertoire's tabs (#180); In your lines (#178).
        page_          = Page::Openings;
        openings_part_ = OpeningsPart::Repertoires;
        rep_tab_       = w == "openings-coverage"   ? RepertoireTab::Coverage
                         : w == "openings-training" ? RepertoireTab::Training
                         : w == "openings-lines"    ? RepertoireTab::Lines
                                                    : RepertoireTab::Tree;
    });
    words.on({"board-to-repertoire*"}, [&] {
        // board-to-repertoire[=FILE[@PLY]]: FILE on the study Board (at that ply once read), the panel that puts it
        // into a repertoire open (#178); board-to-repertoire-up=N: up to its move N (a move's right button).
        toStudyBoard();
        auto rest = w.size() > 20 ? w.substr(20) : std::string();
        if (w.rfind("board-to-repertoire-up=", 0) == 0) {
            openToRepertoire(static_cast<std::size_t>(std::atoi(w.c_str() + 23)));
            return;
        }
        if (!rest.empty()) {
            if (const auto at = rest.rfind('@'); at != std::string::npos && at > 1) {
                ply_when_read_ = std::atoi(rest.c_str() + at + 1);
                rest           = rest.substr(0, at);
            }
            dropFile(rest);
        }
        to_rep_open_asked_ = true;  // once the file is read, at the next frames
    });
    words.on({"openings-tree=*", "openings-drill=*"}, [&] {
        // openings-tree=e4,e6,d4[@WAY]: the active repertoire's tree at the position after those moves, Train from
        // here at WAY (0 this variation, 1 the branch, 2 the important moves first) with the keys when given;
        // openings-drill=…: started (#180).
        const bool drill = w.rfind("openings-drill=", 0) == 0;
        auto rest        = w.substr(w.find('=') + 1);
        std::optional<int> way;
        if (const auto at = rest.find('@'); at != std::string::npos) {
            way  = std::atoi(rest.c_str() + at + 1);
            rest = rest.substr(0, at);
        }
        chess::Board board;
        for (std::size_t at = 0; at < rest.size();) {
            auto end = rest.find(',', at);
            if (end == std::string::npos) end = rest.size();
            chess::Move move = chess::Move::NO_MOVE;
            try {
                move = chess::uci::parseSan(board, rest.substr(at, end - at));
            } catch (...) {
            }
            if (move == chess::Move::NO_MOVE) return;
            board.makeMove<false>(move);
            at = end + 1;
        }
        study::ScanBoard scan;
        auto& r = repertoires();
        if (!scan.set(board) || r.active() < 0) return;
        const auto index = static_cast<std::size_t>(r.active());
        if (!showRepertoireTreeAt(index, scan.key(), drill ? std::optional(way.value_or(0)) : way)) return;
        if (drill) startTrainFromHere(index);
    });
    words.on({"novelties", "novelties-night", "novelties-branch", "novelties=*"}, [&] {
        // novelties: the sheet that looks for novelties along the Board's line (#179); novelties-night, its night
        // chosen; novelties-branch: in the branch of the row chosen in the active repertoire's tree (its first row,
        // the whole repertoire, unless a word chose another); novelties=N: the Nth search shown (from 1).
        if (w == "novelties" || w == "novelties-night") {
            openNoveltiesFromBoard();
            if (novelty_sheet_ && w == "novelties-night") novelty_sheet_->search.night = true;
            return;
        }
        if (w == "novelties-branch") {
            if (repertoires().active() >= 0)
                (void)openNoveltiesFromBranch(static_cast<std::size_t>(repertoires().active()));
            return;
        }
        const int n    = std::atoi(w.c_str() + 10);
        const auto all = novelties().all();
        if (n < 1 || n > static_cast<int>(all.size())) return;
        analysis_projects_->show(all[static_cast<std::size_t>(n - 1)].id);
        page_ = Page::Analysis;
        followPage();
    });
    words.on({"openings-catalogue=*"}, [&] {
        // openings-catalogue=TEXT: the Catalogue searching TEXT, its first variation found chosen.
        const auto text = w.substr(19);
        catalogue_.query.fill(0);
        std::copy_n(text.begin(), std::min(text.size(), catalogue_.query.size() - 1), catalogue_.query.begin());
        catalogue_.in_variations = true;
        showCatalogue();
    });
    words.on({"theory-add=*"}, [&] {
        // theory-add=FILE[,WORD]: FILE added to the theory (the profile left as it was in a run for captures);
        // then WORD, another of these.
        const auto comma = w.find(',');
        addTheoryFile(std::filesystem::path(w.substr(11, comma == std::string::npos ? std::string::npos : comma - 11)));
        if (comma != std::string::npos) focus_next_ = w.substr(comma + 1);
    });
    // The Training page, its parts and the day's review, then each kind's words (a repertoire's session, the puzzles'
    // database, the user's mistakes, guessing the moves, the endgames, board vision): their modules' (#76, #80–#82,
    // #107).
    training_->addFocusWords(words, w);
    analysis_projects_->addFocusWords(words, w);
    words.on({"board-analysis*"}, [&] {
        // The study Board's Analysis tab (#78); board-analysis=FILE[@PLY]: FILE on the board (at that ply once
        // read), analysed; board-analysis-menu[=FILE[@PLY]]: its "+ An engine" open too.
        toStudyBoard();
        board_side_tab_ = 1;
        if (const auto eq = w.find('='); eq != std::string::npos) {
            auto file = w.substr(eq + 1);
            if (const auto at = file.rfind('@'); at != std::string::npos && at > 1) {
                ply_when_read_ = std::atoi(file.c_str() + at + 1);
                file           = file.substr(0, at);
            }
            dropFile(file);
            setBoardAnalysis(true);
        }
        if (w.rfind("board-analysis-menu", 0) == 0) side_menu_open_ = true;
    });
    // A variant's game on the Board (#215): board-variant-drop=KIND, a piece of crazyhouse's reserve picked up (p, n,
    // b, r or q), its squares shown; board-variant-type=TEXT, a move being typed ("C@d4", or "C_d4": a --shot's word
    // holds no '@').
    words.on({"board-variant-drop=*"}, [&] {
        toStudyBoard();
        board_side_tab_      = 0;
        const auto kinds     = std::string_view("pnbrq");
        const auto at        = w.size() > 19 ? kinds.find(static_cast<char>(std::tolower(w[19]))) : std::string::npos;
        board_.selected_drop = at == std::string::npos ? std::nullopt : std::optional<int>(static_cast<int>(at));
        board_.selected.reset();
    });
    // The analysis of the Board's variant game by an engine that knows it (#215), its tab shown.
    words.on({"board-variant-analysis"}, [&] {
        toStudyBoard();
        board_side_tab_ = 1;
        setVariantAnalysis(true);
    });
    words.on({"board-variant-type=*"}, [&] {
        toStudyBoard();
        auto text = w.substr(19);
        std::replace(text.begin(), text.end(), '_', '@');
        board_.move_typed.emplace();
        std::snprintf(board_.move_typed->data(), board_.move_typed->size(), "%s", text.c_str());
        board_.move_focus = true;
    });
    // The first database's list with its Variant column shown (#215); databases-variant=NAME: its filter on that
    // variant (a Variant tag's name: crazyhouse, atomic…), the search panel open on it.
    words.on({"databases-variant", "databases-variant=*"}, [&] {
        page_        = Page::Databases;
        db_selected_ = 0;
        db_list_     = true;
        if (!shelf().entries().empty())
            listColumnsOf(shelf().entries().front().folder.string()).shown |= uint64_t{1} << 9;  // the Variant column
        if (w.size() > 18)
            if (const auto v = study::variantOfTag(w.substr(18))) {
                db_search_.variant = static_cast<int>(*v);
                openSearchOn(TabHeaders);
            }
    });
    words.on({"board-question=*"}, [&] {  // the author's question's editor at the game's move PLY (#130)
        toStudyBoard();
        board_side_tab_ = 0;
        openQuestionEditor(std::atoi(w.c_str() + 15));
    });
    words.on({"board-tree", "board-references", "board-tree=*", "board-notation=*"}, [&] {
        // The Chess space's column at that tab; board-tree=FILE[@PLY], board-notation=FILE[@PLY]: FILE on the
        // board (at that ply once read).
        toStudyBoard();
        board_side_tab_ = w.rfind("board-tree", 0) == 0 ? 2 : w.rfind("board-notation", 0) == 0 ? 0 : 3;
        if (const auto eq = w.find('='); eq != std::string::npos) {
            auto file = w.substr(eq + 1);
            if (const auto at = file.rfind('@'); at != std::string::npos && at > 1) {
                ply_when_read_ = std::atoi(file.c_str() + at + 1);
                file           = file.substr(0, at);
            }
            dropFile(file);
        }
    });
    words.on({"score-sheets"}, [&] { openScoreSheets(false); });  // blank ones (#221)
    words.on({"report-problem"}, [&] { reportProblem(); });       // the sheet of a problem's report (#228)
    words.on({"export*=*"}, [&] {
        // The Export sheet (#93) on a format (html, diagram, diagrams for a game's
        // every few moves, sheet, gif, pdf, pgn): export=FILE[@PLY]@FORMAT, FILE on the
        // study Board at PLY once read; export-db=FORMAT[@all], the first database's chosen game, or its filter's
        // games; export-repertoire=N[@FORMAT], the Openings page's repertoire N printed;
        // export-dossier=NAME@FORMAT, export-report=FILE@PLY@FORMAT, export-crosstable=WORDS@FORMAT, once the
        // report is made.
        auto spec       = w.substr(w.find('=') + 1);
        const auto kind = w.substr(0, w.find('='));
        int format      = static_cast<int>(ExportFormat::Html);
        // A gesture once the sheet shows: @print, or @save:PATH.
        if (spec.size() > 6 && spec.substr(spec.size() - 6) == "@print") {
            export_action_ = "print";
            spec.resize(spec.size() - 6);
        } else if (const auto save = spec.find("@save:"); save != std::string::npos) {
            export_action_ = "save:" + spec.substr(save + 6);
            spec.resize(save);
        }
        bool all        = false;
        const auto take = [&] {
            const auto at = spec.rfind('@');
            if (at == std::string::npos) return;
            const auto name = spec.substr(at + 1);
            if (name == "all") {
                all  = true;
                spec = spec.substr(0, at);
                return;
            }
            format         = name == "diagram"    ? static_cast<int>(ExportFormat::Diagram)
                             : name == "diagrams" ? static_cast<int>(ExportFormat::Diagram)
                             : name == "sheet"    ? static_cast<int>(ExportFormat::Sheet)
                             : name == "text"     ? static_cast<int>(ExportFormat::Text)
                             : name == "gif"      ? static_cast<int>(ExportFormat::Gif)
                             : name == "pdf"      ? static_cast<int>(ExportFormat::Pdf)
                             : name == "pgn"      ? static_cast<int>(ExportFormat::Pgn)
                                                  : static_cast<int>(ExportFormat::Html);
            export_series_ = name == "diagrams";
            spec           = spec.substr(0, at);
        };
        if (kind == "export-worksheet") {  // =NAME: the collection of that name, or "mistakes"
            page_ = Page::Training;
            std::string id;
            for (const auto& c : puzzles_->collections())
                if (c.name == spec || c.id == spec) id = c.id;
            openWorksheet(id);
        } else if (kind == "export-db") {
            if (spec.size() > 4 && spec.substr(spec.size() - 4) == "@all") {
                all = true;
                spec.resize(spec.size() - 4);
            }
            spec = "x@" + spec;
            take();
            page_               = Page::Databases;
            db_selected_        = 0;
            db_list_            = true;
            export_when_listed_ = format;
            export_listed_all_  = all;
        } else if (kind == "export-repertoire") {
            take();
            page_ = Page::Openings;
            repertoires().setActive(std::atoi(spec.c_str()));
            openRepertoirePrint(static_cast<std::size_t>(std::max(0, std::atoi(spec.c_str()))));
        } else if (kind == "export-dossier") {
            take();
            page_ = Page::Databases;
            study::DossierSubject subject;
            subject.name = spec;
            openDossier(std::move(subject), false);
            export_when_made_ = {0, format};
        } else if (kind == "export-crosstable") {
            take();
            const auto at       = spec.rfind('@');
            crosstable_request_ = std::make_pair(at == std::string::npos ? spec : spec.substr(0, at),
                                                 at == std::string::npos ? std::string() : spec.substr(at + 1));
            page_               = Page::Databases;
            db_selected_        = 0;
            db_list_            = true;
            db_tournaments_     = true;
            export_when_made_   = {2, format};
        } else if (kind == "export-report") {
            take();
            toStudyBoard();
            if (const auto at = spec.rfind('@'); at != std::string::npos && at > 1) {
                ply_when_read_ = std::atoi(spec.c_str() + at + 1);
                spec           = spec.substr(0, at);
            }
            report_when_read_ = 0;
            export_when_made_ = {1, format};
            dropFile(spec);
        } else {
            take();
            toStudyBoard();
            if (const auto at = spec.rfind('@'); at != std::string::npos && at > 1) {
                ply_when_read_ = std::atoi(spec.c_str() + at + 1);
                spec           = spec.substr(0, at);
            }
            export_when_read_ = format;
            dropFile(spec);
        }
    });
    words.on({"opening-report", "opening-report=*"}, [&] {
        // opening-report[=FILE@PLY[@TAB]]: the report of the Board page's position (#91); FILE on the board first,
        // at PLY once read, the report then at TAB (lines, plans, games, novelties, character, summary).
        toStudyBoard();
        if (const auto eq = w.find('='); eq != std::string::npos) {
            auto spec         = w.substr(eq + 1);
            int tab           = 0;
            const auto tab_at = spec.rfind('@');
            if (tab_at != std::string::npos && tab_at + 1 < spec.size() &&
                !std::isdigit(static_cast<unsigned char>(spec[tab_at + 1]))) {
                const auto name = spec.substr(tab_at + 1);
                tab             = name == "plans"       ? 1
                                  : name == "games"     ? 2
                                  : name == "novelties" ? 3
                                  : name == "character" ? 4
                                  : name == "summary"   ? 5
                                                        : 0;
                spec = spec.substr(0, tab_at);
            }
            if (const auto at = spec.rfind('@'); at != std::string::npos && at > 1) {
                ply_when_read_ = std::atoi(spec.c_str() + at + 1);
                spec           = spec.substr(0, at);
            }
            report_when_read_ = tab;
            dropFile(spec);
        } else {
            openOpeningReport(Page::Board);
        }
    });
    words.on({"lichess-finished=*"}, [&] {
        // lichess-finished=FILE: a game of the user's that ended, as Lichess would send it (#49), its PGN read
        // from FILE; nothing asked of Lichess.
        std::ifstream in(w.substr(17), std::ios::binary);
        lichess::Arrival a;
        a.pgn.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        study::ImportedGame g;
        if (study::readImportedGame(a.pgn, g)) {
            a.plies  = g.plies;
            a.result = g.result;
        }
        a.analysed = a.pgn.find("[%eval ") != std::string::npos;
        a.added    = true;
        FinishedGame f;
        f.game.id              = "abcd1234";
        f.game.full_id         = "abcd1234wxyz";
        f.game.opponent        = "Partner_3";
        f.game.opponent_rating = 2016;
        f.game.speed           = "blitz";
        f.base                 = "Lichess · rs_sample_0000";
        std::promise<lichess::Arrival> came;  // as if Lichess had just sent it
        came.set_value(std::move(a));
        f.arrival = came.get_future();
        lichess_finished_.push_back(std::move(f));
    });
    words.on({"lichess-api=http://127.0.0.1:*"}, [&] {
        // lichess-api=http://127.0.0.1:PORT[,WORD]: a test's server in place of lichess.org's API, explorer
        // (under /explorer), tablebase (under /tb) and external engines' work host (under /engine), on this
        // machine only; then WORD, another of these.
        const auto comma   = w.find(',');
        const auto base    = w.substr(12, comma == std::string::npos ? std::string::npos : comma - 12);
        lichess::servers() = lichess::Servers{base, base + "/tb", base + "/explorer", base + "/engine"};
        if (comma != std::string::npos) focus_next_ = w.substr(comma + 1);
    });
    words.on({"lichess-playing=*"}, [&] {
        // lichess-playing=live|correspondence[@FILE[@PLY]][,WORD]: a game of the user's in progress, as Lichess
        // would list it (#48): live, or by correspondence at the position of the Board page's game at PLY (where
        // it is, without PLY); FILE (.txt, .fen) read on the board first; then WORD, another of these.
        auto spec = w.substr(16);
        if (const auto comma = spec.find(','); comma != std::string::npos) {
            focus_next_ = spec.substr(comma + 1);
            spec        = spec.substr(0, comma);
        }
        const auto at = spec.find('@');
        int ply       = -1;
        if (at != std::string::npos) {
            auto file       = spec.substr(at + 1);
            const auto last = file.rfind('@');
            if (last != std::string::npos) {
                ply  = std::atoi(file.c_str() + last + 1);
                file = file.substr(0, last);
            }
            page_ = Page::Board;
            dropFile(file);
        }
        lichess::PlayingGame g;
        g.id              = "abcd1234";
        g.full_id         = "abcd1234wxyz";
        g.opponent        = "Partner_3";
        g.opponent_rating = 2016;
        const bool live   = spec.substr(0, at) == "live";
        g.speed           = live ? "blitz" : "correspondence";
        g.my_turn         = !live;
        g.seconds_left    = live ? 161 : 100800;
        g.fen = ply >= 0 ? boardAt(board_.game, board_.chess960, std::min<int>(ply, board_.game.moves.size())).getFen()
                         : boardFen();
        lichess_playing_.push_back(g);
    });
    words.on({"lichess", "lichess-studies"}, [&] {  // the Lichess page; its Studies card open (#79)
        page_ = Page::Lichess;
        if (w == "lichess-studies") {
            loadStudiesState();
            studies_.shown = studies_.opened = true;
        }
    });
    // Lichess TV's, its module's (#86): lichess-tv, tv-mosaic=CHANNEL, tv-board=CHANNEL:ID.
    tv_->addFocusWords(words, w);
    // The arenas', their module's (#95): lichess-tournaments, arena-mosaic=, swiss-mosaic=, play-arena=, play-swiss=,
    // play-tournaments.
    arenas_->addFocusWords(words, w);
    words.on({"board-to-study=*"}, [&] {  // board-to-study=FILE: on the Board, sent to a study (#79)
        std::ifstream in(w.substr(15), std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        toStudyBoard();
        readOnBoard(text, std::filesystem::path(w.substr(15)).filename().string());
        openStudySend();
    });
    words.on({"link=*"}, [&] {  // link=URL: a Lichess link, as pasted on the Board page (#47)
        page_ = Page::Board;
        (void)offerLichessLink(w.substr(5));
    });
    words.on({"board-explain=*"}, [&] {
        // board-explain=FILE: its first game on the study Board, reviewed once read, then every move explained, the
        // Explained tab shown (#94).
        toStudyBoard();
        board_side_tab_       = 0;
        board_.open_tab       = 4;
        review_when_read_     = true;
        explain_after_review_ = true;
        dropFile(w.substr(14));
    });
    words.on({"endgame-check=*"}, [&] {
        // endgame-check=DIR: that finished tournament's endgames checked against the tables, as its menu does
        // (#94).
        startEndgameCheck(w.substr(14));
    });
    words.on({"board-visit=*"}, [&] {
        // board-visit=FILE: its first game on the study Board, its guided visit started once its review is read
        // (#94).
        toStudyBoard();
        visit_when_read_ = true;
        dropFile(w.substr(12));
    });
    words.on({"board-tab=explained"}, [&] {  // the Board page's moves card on its Explained tab (#94)
        board_.open_tab = 4;
    });
    words.on({"play", "play-start"}, [&] {  // the Play page (#83); a game against an engine started
        page_      = Page::Play;
        play_part_ = 0;
        if (w == "play-start") startEngineGame();
    });
    words.on({"play-warning", "play-warning=*"}, [&] {
        // play-warning[=FEN]: a game against the library's engine from FEN (the mockup's Italian position by default),
        // the user White, the warning before a losing move and the hints on (#209); play-move=UCI plays a move then.
        ReplayGame start;
        start.start_fen = w.size() > 13
                              ? w.substr(13)
                              : std::string("r2qr1k1/bpp2pp1/p1npbn1p/4p3/4P3/1BPP1N1P/PP3PP1/R1BQRNK1 w - - 4 12");
        openOnBoard(start, 0, false, "–", false);
        auto& s      = playSettings();
        s.from_board = true;
        s.warn       = true;
        s.hints      = true;
        s.colour     = 0;
        s.handicap   = Handicap::None;
        s.openings   = Openings::Own;
        if (!engineNamed(s.engine))
            for (const auto& e : engines_)
                if (!e.inactive) {
                    s.engine = e.name;
                    break;
                }
        startEngineGame();
    });
    words.on({"play-position=*"}, [&] {
        // play-position=FEN: FEN on the Board, then the Play page's sheet with the Board's position and the goal
        // proposed, as Ctrl+K "Play this position against the engine" opens it (#208); the library's first engine
        // chosen when none is.
        ReplayGame start;
        start.start_fen = w.substr(14);
        openOnBoard(start, 0, false, "–", false);
        auto& s    = playSettings();
        s.openings = Openings::Own;
        if (!engineNamed(s.engine))
            for (const auto& e : engines_)
                if (!e.inactive) {
                    s.engine = e.name;
                    break;
                }
        playBoardPosition();
    });
    words.on({"play-board-start*"}, [&] {
        // play-board-start[,WORD]: the Board's position played on against the library's engine, as Ctrl+K "Play this
        // position against the engine" then Play, without a goal; a variant's game with its variant (#215). Then WORD.
        auto& s    = playSettings();
        s.openings = Openings::Own;
        if (!engineNamed(s.engine))
            for (const auto& e : engines_)
                if (!e.inactive) {
                    s.engine = e.name;
                    break;
                }
        playBoardPosition();
        s.goal              = PlayGoal::None;
        goal_probe_.propose = false;
        if (!startEngineGame()) Console::instance().add(play_error_, true);
        if (const auto comma = w.find(','); comma != std::string::npos) focus_next_ = w.substr(comma + 1);
    });
    words.on({"play-goal=*"}, [&] {
        // play-goal=win|hold|keep|none[,MOVES]: the sheet's goal and span, the proposal set aside (#208).
        auto spec        = w.substr(10);
        const auto comma = spec.find(',');
        auto& s          = playSettings();
        if (comma != std::string::npos) s.goal_moves = std::atoi(spec.c_str() + comma + 1);
        spec                = spec.substr(0, comma);
        s.goal              = spec == "win"    ? PlayGoal::Win
                              : spec == "hold" ? PlayGoal::Hold
                              : spec == "keep" ? PlayGoal::Keep
                                               : PlayGoal::None;
        goal_probe_.propose = false;
    });
    words.on({"play-script=*"}, [&] {
        // play-script=UCI[,UCI…]: the user's moves in the game against an engine, each played once the search has
        // looked a second at its position (#208).
        if (!engine_game_) return;
        std::stringstream in(w.substr(12));
        for (std::string uci; std::getline(in, uci, ',');)
            if (!uci.empty()) engine_game_->script.push_back(uci);
    });
    words.on({"play-clock=*"}, [&] {
        // play-clock=TIMECONTROL[;DELAY]: the Play page's time control as a PGN TimeControl says it (40/5400:1800+30,
        // 1/10, 900+10), the delay as TimeDelay (#218); the same for both, the one of "Other…" when it is no chip.
        const auto spec = w.substr(11);
        const auto semi = spec.find(';');
        const auto tc = parseTimeControl(spec.substr(0, semi), semi == std::string::npos ? "" : spec.substr(semi + 1));
        if (!tc) return;
        auto& s      = playSettings();
        s.clock      = *tc;
        s.same_clock = true;
        if (std::none_of(clockPresets().begin(), clockPresets().end(), [&](const GameClock& c) { return c == *tc; }))
            s.other = {*tc};
        page_      = Page::Play;
        play_part_ = 0;
    });
    words.on({"play-clock-other"}, [&] {  // the time control's "Other…" open on the Play page (#218)
        auto& s = playSettings();
        if (s.other.empty() || !(s.other.front() == s.clock)) s.other = {s.clock};
        play_other_ = 0;
        page_       = Page::Play;
        play_part_  = 0;
    });
    words.on({"play-ponder"}, [&] { playSettings().ponder = true; });  // the engine thinks on the user's time (#218)
    words.on({"play-human", "play-human-start"}, [&] {
        // The Play page with "Like a human" chosen (#129), Maia-3 present or offered (#252); play-human-start: a game
        // against it started (Maia-3 present).
        playSettings().way = PlayWay::Human;
        page_              = Page::Play;
        play_part_         = 0;
        if (w == "play-human-start") startEngineGame();
    });
    words.on({"play-practical", "play-practical-start"}, [&] {
        // The Play page with "For practical chances" chosen (#129); play-practical-start: a game against it started.
        playSettings().way = PlayWay::Practical;
        page_              = Page::Play;
        play_part_         = 0;
        if (w == "play-practical-start") startEngineGame();
    });
    words.on({"play-practical=*"}, [&] {
        // play-practical=FEN: a game against the engine playing for practical chances (#129) from FEN, the engine to
        // move there, the user the other side, without a goal.
        ReplayGame start;
        start.start_fen = w.substr(15);
        openOnBoard(start, 0, false, "–", false);
        auto& s      = playSettings();
        s.way        = PlayWay::Practical;
        s.from_board = true;
        s.goal       = PlayGoal::None;
        s.handicap   = Handicap::None;
        s.colour     = chess::Board(start.start_fen).sideToMove() == chess::Color::WHITE ? 1 : 0;
        if (!engineNamed(s.engine))
            for (const auto& e : engines_)
                if (!e.inactive) {
                    s.engine = e.name;
                    break;
                }
        page_      = Page::Play;
        play_part_ = 0;
        startEngineGame();
    });
    words.on({"play-tactics", "play-tactics-start"}, [&] {
        // The Play page with "Leaving you tactics" chosen and its chips (#216); play-tactics-start: a game against it
        // started.
        playSettings().way = PlayWay::Tactics;
        page_              = Page::Play;
        play_part_         = 0;
        if (w == "play-tactics-start") startEngineGame();
    });
    words.on({"play-tactics-kind=*"}, [&] {  // play-tactics-kind=easy|medium|hard: the kind of tactic (#216)
        const auto kind             = w.substr(18);
        playSettings().tactics_kind = kind == "easy"   ? TacticKind::Easy
                                      : kind == "hard" ? TacticKind::Hard
                                                       : TacticKind::Medium;
    });
    words.on({"play-tactics-often"}, [&] { playSettings().tactics_often = true; });  // whenever it can (#216)
    words.on({"play-tactics=*"}, [&] {
        // play-tactics=FEN: a game against the engine leaving tactics (#216) from FEN, the engine to move there, the
        // user the other side, without a goal: a FEN where a chance exists shows a game just after one was left.
        ReplayGame start;
        start.start_fen = w.substr(13);
        openOnBoard(start, 0, false, "–", false);
        auto& s      = playSettings();
        s.way        = PlayWay::Tactics;
        s.from_board = true;
        s.goal       = PlayGoal::None;
        s.handicap   = Handicap::None;
        s.colour     = chess::Board(start.start_fen).sideToMove() == chess::Color::WHITE ? 1 : 0;
        if (!engineNamed(s.engine))
            for (const auto& e : engines_)
                if (!e.inactive) {
                    s.engine = e.name;
                    break;
                }
        page_      = Page::Play;
        play_part_ = 0;
        startEngineGame();
    });
    words.on({"play-tactics-end=*"}, [&] { tacticsDemoEnd(w.substr(17)); });  // a game's end from a file (#216)
    words.on({"play-tactic-open=*"}, [&] { openTactic(std::atoi(w.c_str() + 17)); });     // a row of that end opened
    // The user's rating against engines (#217): its history open on the Play page (play-rating-history=30: over the
    // last 30 days, and play-rating-row=N a counted game chosen there); "At your level" chosen on the strength card; a
    // counted game at the user's level started as Ctrl+K does; the game resigned at once (no Enter asked), for the
    // capture of a counted game's end.
    words.on({"play-rating-history", "play-rating-history=30"}, [&] {
        page_              = Page::Play;
        play_part_         = 0;
        play_history_      = true;
        play_history_days_ = w.size() > 19 ? RATING_DAYS : 0;
    });
    words.on({"play-rating-row=*"}, [&] { play_history_row_ = std::atoi(w.c_str() + 16); });
    words.on({"play-at-level"}, [&] {
        auto& s    = playSettings();
        s.at_level = true;
        s.full     = false;
        page_      = Page::Play;
        play_part_ = 0;
    });
    words.on({"play-counted-level"}, [&] { playCountedAtLevel(); });
    words.on({"play-resign"}, [&] {
        if (engineGameRunning() && board_.match) board_.match->resign();
    });
    // Maia-3's rating chosen (#252), play-maia=RATING[,WORD] (then WORD: play-human, play-human-start), or a band as
    // Maia 1's were (#129).
    words.on({"play-maia=*", "play-band=*"}, [&] {
        playSettings().band = std::atoi(w.c_str() + 10);
        if (const auto comma = w.find(','); comma != std::string::npos) focus_next_ = w.substr(comma + 1);
    });
    words.on({"play-engine-way"}, [&] { playSettings().way = PlayWay::Engine; });         // an engine again (#129)
    words.on({"engines-maia", "engines-maia-remove"}, [&] {
        // The engine picker of the Engines page at Maia-3's card (#129, #252), the catalogue the profile keeps or the
        // program's: nothing asked of GitHub for a capture, the engines' cards waiting for their releases;
        // engines-maia-remove: Maia 1's networks' removal asked, its files shown.
        page_ = Page::Engines;
        readPickerCatalogue(false);
        picker_.open = true;
        maia_.scroll = 10;
        if (w == "engines-maia-remove") {
            maia_.removing    = true;
            maia_.show_remove = 30;
        }
    });
    words.on({"board-practical"}, [&] {  // the practical moves of the Board's Analysis tab on (#94; its column #129)
        board_.settings.practical = true;
    });
    // The opponent's remarks (#220): on, "Count this game" unticked so that they apply (play-remarks), or with it
    // ticked, the checkbox then locked (play-remarks-counted); in a game being played, a remark of a kind made from the
    // mockup's examples (play-remark=opening|praise|mood|warning), or its three (play-remarks-demo), for the captures.
    words.on({"play-remarks", "play-remarks-counted"}, [&] {
        auto& s    = playSettings();
        s.remarks  = true;
        s.count    = w == "play-remarks-counted";
        page_      = Page::Play;
        play_part_ = 0;
    });
    words.on({"play-remark=*"}, [&] { engineRemarksDemo(w.substr(12)); });
    words.on({"play-remarks-demo"}, [&] { engineRemarksDemo({}); });
    // The rules (#215): play-rules=NAME (chess, chess960, 3check, kingofthehill, racingkings, horde, antichess, atomic,
    // crazyhouse) chosen on the Play page; play-960=N Chess960's start by its number (-1 at random); play-pawns=ID a
    // pawn game of "From" (eight, six-open, three, four-three, outside).
    words.on({"play-rules=*"}, [&] { choosePlayRules(nlohmann::json(w.substr(11)).get<study::Variant>()); });
    words.on({"play-960=*"}, [&] {
        choosePlayRules(study::Variant::Chess960);
        playSettings().chess960_number = std::clamp(std::atoi(w.c_str() + 9), -1, 959);
    });
    words.on({"play-pawns=*"}, [&] {
        choosePlayRules(study::Variant::Standard);
        playSettings().from_board = false;
        playSettings().pawn_game  = w.substr(11);
    });
    words.on({"play-pause"}, [&] { engineGamePause(); });              // the game paused, or resumed (#218)
    words.on({"play-move-now"}, [&] { engineGameMoveNow(); });         // the engine plays at once (#218)
    words.on({"play-give-up"}, [&] { giveUpGoal(); });   // the goal given up (#208)
    words.on({"play-hint"}, [&] { engineGameHint(); });  // the ladder of hints of the game against an engine (#209)
    words.on({"play-move=*"}, [&] {  // play-move=UCI: the user's move in the game against an engine, as if played
        if (!engine_game_ || !board_.match) return;
        const auto& game = board_.match_state.current;
        // A variant's game (#215): its UCI, a drop "P_d6" (a --shot's word holds no '@').
        if (board_.variantGame()) {
            auto uci = w.substr(10);
            std::replace(uci.begin(), uci.end(), '_', '@');
            const auto at = boardPosition(game, board_.variant, static_cast<int>(game.moves.size()));
            if (const auto move = study::parseVariantUci(at, uci)) boardMove(*move);
            return;
        }
        const auto board = boardAt(game, board_.chess960, static_cast<int>(game.moves.size()));
        try {
            const auto move = chess::uci::uciToMove(board, w.substr(10));
            if (move != chess::Move::NO_MOVE) boardMove(move);
        } catch (const std::exception&) {
        }
    });
    words.on({"live-guess=*"}, [&] {
        // live-guess=FILE[@PLY][,UCI]: FILE's first game on the study Board up to PLY (its last move by default), as if
        // a broadcast's game were followed there, guessing its next move on (#210), UCI guessed; live-guess-move=UCI a
        // guess as if played on the board, live-arrive the game's next move as if received. A capture's local
        // stand-in for a broadcast: nothing is asked of Lichess.
        auto file        = w.substr(11);
        const auto comma = file.find(',');
        const auto guess = comma == std::string::npos ? std::string() : file.substr(comma + 1);
        file             = file.substr(0, comma);
        int ply          = -1;
        if (const auto at = file.rfind('@'); at != std::string::npos && at > 1) {
            ply  = std::atoi(file.c_str() + at + 1);
            file = file.substr(0, at);
        }
        std::ifstream in(file, std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::string error;
        auto game = readPgnGame(text, error);
        if (!game) return;
        const int n    = static_cast<int>(game->moves.size());
        live_fake_ply_ = ply < 0 ? n : std::clamp(ply, 0, n);
        auto shown     = *game;
        shown.moves.resize(static_cast<std::size_t>(live_fake_ply_));
        shown.result = "*";
        live_fake_   = std::move(*game);
        toStudyBoard();
        openOnBoard(shown, live_fake_ply_, false, fmt::format("{} – {}", shown.header("White"), shown.header("Black")),
                    false);
        board_broadcast_ = BoardBroadcast{"local", "local:" + file, 1};
        if (!live_guess_ || !live_guess_->on()) toggleLiveGuess();
        if (!guess.empty()) focus_next_ = "live-guess-move=" + guess;
    });
    words.on({"live-guess-move=*"}, [&] {
        const auto& main = board_.tree.main;
        const auto board = boardAt(main, board_.chess960, static_cast<int>(main.moves.size()));
        try {
            const auto move = chess::uci::uciToMove(board, w.substr(16));
            if (move != chess::Move::NO_MOVE) boardPlayAsked(move);
        } catch (const std::exception&) {
        }
    });
    words.on({"live-arrive"}, [&] {
        // The stand-in's next move, as the Board takes a broadcast's move (pollBroadcastBoards()).
        if (!live_fake_ || !board_broadcast_ || live_fake_ply_ >= static_cast<int>(live_fake_->moves.size())) return;
        ++live_fake_ply_;
        auto& b         = board_;
        const bool last = b.ply >= static_cast<int>(b.game.moves.size());
        b.game          = *live_fake_;
        b.game.moves.resize(static_cast<std::size_t>(live_fake_ply_));
        b.game.result = "*";
        b.tree        = GameTree{b.game, {}};
        b.line        = -1;
        if (last) b.ply = static_cast<int>(b.game.moves.size());
        board_broadcast_->version += 1;
    });
    // A tournament of the user's own (#219): the Play page's "A tournament" part (play-tournament: the one shown, else
    // the new tournament's card), its new tournament's card with the field proposed (play-tournament-new), the user's
    // next game of the tournament shown started on the Board (play-tournament-play), the preview of giving it up
    // (play-tournament-give-up), a game of its crosstable opened by its index (play-tournament-game=N), a tournament's
    // file copied into the profile and shown (play-tournament-file=FILE: a state written by a test helper, never played
    // during a capture).
    words.on({"play-tournament", "play-tournament-new"}, [&] {
        if (w == "play-tournament-new") {
            tour_new_   = true;
            tour_draft_ = {};
        }
        showPlayTournament({});
    });
    words.on({"play-tournament-file=*"}, [&] {
        const std::filesystem::path file = w.substr(21);
        std::error_code ec;
        std::filesystem::create_directories(tournamentsFolder(playFolder()), ec);
        std::filesystem::copy_file(file, tournamentsFolder(playFolder()) / file.filename(),
                                   std::filesystem::copy_options::overwrite_existing, ec);
        play_tournaments_.reset();
        showPlayTournament(file.stem().string());
    });
    words.on({"play-tournament-play"}, [&] {
        if (const auto* t = shownTournament()) (void)playTournamentGame(t->id);
    });
    words.on({"play-tournament-give-up"}, [&] {
        if (const auto* t = shownTournament()) {
            showPlayTournament(t->id);
            tour_giving_up_ = true;
        }
    });
    words.on({"play-tournament-game=*"}, [&] {
        if (const auto* t = shownTournament())
            openTournamentGame(*t, static_cast<std::size_t>(std::atoi(w.c_str() + 21)));
    });
    words.on({"play-lichess"}, [&] {  // the Play page's "On Lichess" part (#84)
        page_      = Page::Play;
        play_part_ = 1;
    });
    // The Lichess bot's, its module's (#85): engines-bot, bot-online.
    bot_->addFocusWords(words, w);
    words.on({"lichess-game=*"}, [&] {
        // lichess-game=ID[@black]: a game of the user's on Lichess played on the Board (#84), its stream asked of
        // the server --focus lichess-api= named.
        const auto spec = w.substr(13);
        const auto at   = spec.find('@');
        openOnlineGame(spec.substr(0, at), at == std::string::npos || spec.substr(at + 1) != "black");
    });
    words.on({"books-openings=*"}, [&] {  // books-openings=FILE: Lichess's named openings book there
        page_ = Page::Books;
        writeOpeningSuiteBook(w.substr(15));
    });
    words.on({"twic-server=http://127.0.0.1:*"}, [&] {
        // twic-server=http://127.0.0.1:PORT[,WORD]: a test's server in place of theweekinchess.com (#71), on
        // this machine only; then WORD, another of these.
        const auto comma = w.find(',');
        const auto from  = std::string_view("twic-server=").size();
        twic::setServer(w.substr(from, comma == std::string::npos ? std::string::npos : comma - from));
        if (comma != std::string::npos) focus_next_ = w.substr(comma + 1);
    });
    words.on({"lichess-database=http://127.0.0.1:*"}, [&] {
        // lichess-database=http://127.0.0.1:PORT[,WORD]: a test's server in place of database.lichess.org (#73).
        const auto comma = w.find(',');
        const auto from  = std::string_view("lichess-database=").size();
        lichess::setDatabaseServer(w.substr(from, comma == std::string::npos ? std::string::npos : comma - from));
        if (comma != std::string::npos) focus_next_ = w.substr(comma + 1);
    });
    words.on({"chesscom-server=http://127.0.0.1:*"}, [&] {
        // chesscom-server=http://127.0.0.1:PORT[,WORD]: a test's server in place of api.chess.com (#74).
        const auto comma = w.find(',');
        const auto from  = std::string_view("chesscom-server=").size();
        chesscom::setServer(w.substr(from, comma == std::string::npos ? std::string::npos : comma - from));
        if (comma != std::string::npos) focus_next_ = w.substr(comma + 1);
    });
    words.on({"lichess-evals"}, [&] {  // the card of Lichess's evaluations kept offline (#58)
        page_                = Page::Lichess;
        offline_evals_focus_ = true;
    });
    words.on({"lichess-evals=*"}, [&] {
        // lichess-evals=FILE[@openings]: their preparation from that file (a .jsonl.zst), every position or the
        // openings only.
        page_                = Page::Lichess;
        offline_evals_focus_ = true;
        auto file            = w.substr(14);
        const bool openings  = file.size() > 9 && file.substr(file.size() - 9) == "@openings";
        if (openings) file.resize(file.size() - 9);
        offline_evals_choice_ = openings ? 1 : 0;
        startOfflineEvals(file, openings ? study::EVALS_OPENING_MEN : 0);
    });
    words.on({"databases-chesscom"}, [&] {  // the sheet of a chess.com player's games
        page_           = Page::Databases;
        chesscom_sheet_ = true;
    });
    words.on({"chesscom-player=*"}, [&] {  // the sheet, that player looked up
        openChesscomSheet(chesscom::playerKey(w.substr(16)));
    });
    words.on({"databases-broadcasts"}, [&] {  // the sheet of Lichess's broadcasts by month
        page_            = Page::Databases;
        broadcast_sheet_ = true;
    });
    words.on({"databases-twic"}, [&] {  // TWIC's sheet on the Databases page
        page_       = Page::Databases;
        twic_sheet_ = true;
    });
    words.on({"books-evaluated"}, [&] {  // the form of Lichess's evaluated positions
        page_ = Page::Books;
        openEvaluatedSuite();
    });
    words.on({"books-evaluated=*"}, [&] {
        // books-evaluated=FILE.zst: Lichess's evaluations database read from that file; =FILE.epd: the book
        // written there from what the profile kept.
        page_ = Page::Books;
        openEvaluatedSuite();
        const auto file = w.substr(16);
        if (file.size() > 4 && file.substr(file.size() - 4) == ".epd") {
            writeEvaluatedSuiteBook(file);
        } else {
            startEvalsReading(file);
        }
    });
    return words.applied();
}

void App::openGamesImport(const std::vector<std::pair<std::string, std::string>>& filters) {
    dialogs_.openFile(
        [this](const std::string& path) { importIntoDatabase(db_selected_, std::filesystem::path(path)); }, filters);
}

void App::openAssistantModel() {
    dialogs_.openFile(
        [this](const std::string& path) {
            // A GGUF file in place of the catalogue's model: loaded at the next question.
            auto settings       = assistant_->settings();
            settings.model_file = path;
            settings.not_now    = false;
            assistant_->setSettings(settings);
            assistant_->unload();  // after: a request that starts meanwhile loads the file chosen
            assistant_->saveSettings();
        },
        {{"GGUF", "gguf"}});
}

// The Board's game as a PGN file takes it, its media folder copied beside the file (#186).
std::string App::boardPgnFor(const std::filesystem::path& file) {
    auto tree = board_.tree;
    study::setMediaId(tree.main, carryBoardMedia(study::mediaRoot(file), false));
    return gamePgn(tree, board_.variant);  // a variant's with its Variant tag (#215)
}

void App::saveBoardPgnAs(const std::string& path) {
    try {
        if (chessBoard()) fillBoardEco();
        tour::replaceFile(std::filesystem::path(path), boardPgnFor(std::filesystem::path(path)));
        board_.changes.saved(std::filesystem::path(path).filename().string());
        board_.message       = trf("Saved in {}", path);
        board_.message_error = false;
    } catch (const std::exception& e) {
        sayBoardUnwritten(std::filesystem::path(path), e.what());
    }
}

void App::appendBoardPgnTo(const std::string& path) {
    try {
        // After the file's games, a blank line between.
        if (chessBoard()) fillBoardEco();
        std::string text;
        {
            std::ifstream in(std::filesystem::path(path), std::ios::binary);
            text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' ')) text.pop_back();
        if (!text.empty()) text += "\n\n";
        text += boardPgnFor(std::filesystem::path(path));
        tour::replaceFile(std::filesystem::path(path), text);
        board_.changes.saved(std::filesystem::path(path).filename().string());
        boardToast(trf("Saved at the end of “{}”", std::filesystem::path(path).filename().string()));
    } catch (const std::exception& e) {
        sayBoardUnwritten(std::filesystem::path(path), e.what());
    }
}

void App::sayBoardUnwritten(const std::filesystem::path& file, const std::string& why) {
    Console::instance().add(trf("The game could not be saved: {}", why), true);
    NetFailure unwritable;
    unwritable.kind         = NetFailure::Kind::Unwritable;
    board_.message          = trf("“{}” could not be saved: {}.", file.filename().string(), describe(unwritable));
    board_.message_error    = true;
    board_message_file_     = file;
    board_message_file_for_ = board_.message;
}

}  // namespace fcg
