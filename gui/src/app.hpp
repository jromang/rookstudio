#pragma once

#include <array>
#include <atomic>
#include <cfloat>
#include <chrono>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <unordered_set>
#include <vector>

#include <matchmaking/sprt/sprt.hpp>
#include <matchmaking/stats.hpp>

#include <commentary/earlier_games.hpp>
#include <commentary/openings.hpp>
#include <commentary/question.hpp>
#include <commentary/references.hpp>
#include <commentary/review.hpp>
#include <commentary/story.hpp>
#include <commentary/story_model.hpp>
#include <commentary/tablebase.hpp>
#include <study/copy_games.hpp>
#include <study/ctg.hpp>
#include <study/db_versions.hpp>
#include <study/duplicates.hpp>
#include <study/edit_games.hpp>
#include <study/event_games.hpp>
#include <study/fide_list.hpp>
#include <study/filter_tree.hpp>
#include <study/game_checks.hpp>
#include <study/game_clean.hpp>
#include <study/game_media.hpp>
#include <study/game_report.hpp>
#include <study/name_lists.hpp>
#include <study/names.hpp>
#include <study/opening_catalogue.hpp>
#include <study/places.hpp>
#include <study/problems.hpp>
#include <study/query.hpp>
#include <study/repertoire_games.hpp>
#include <study/repertoire_make.hpp>
#include <study/repertoire_tree.hpp>
#include <study/score_sheet.hpp>
#include <study/search.hpp>
#include <study/style.hpp>
#include <study/themes.hpp>
#include <study/training.hpp>
#include <tour/polyglot.hpp>
#include "assistant_notes.hpp"
#include "awake.hpp"
#include "board_3d.hpp"
#include "board_nav.hpp"
#include "board_page.hpp"
#include "board_symbols.hpp"
#include "board_variant.hpp"
#include "board_view.hpp"
#include "book_jobs.hpp"
#include "broadcaster.hpp"
#include "chesscom.hpp"
#include "chesscom_daily.hpp"
#include "chesscom_profile.hpp"
#include "console.hpp"
#include "crosstables.hpp"
#include "databases.hpp"
#include "db_text_doc.hpp"
#include "dialogs.hpp"
#include "dossier.hpp"
#include "earlier_games.hpp"
#include "endgame_check.hpp"
#include "engine_changes.hpp"
#include "engine_downloads.hpp"
#include "engine_import.hpp"
#include "engine_notes.hpp"
#include "engine_play.hpp"
#include "engine_versions.hpp"
#include "engines.hpp"
#include "exercise_hunt.hpp"
#include "explained.hpp"
#include "export_sheet.hpp"
#include "fast_games.hpp"
#include "fide_cards.hpp"
#include "fide_rating_list.hpp"
#include "game_compare.hpp"
#include "game_graph.hpp"
#include "game_queue.hpp"
#include "guide_view.hpp"
#include "hint_ladder.hpp"
#include "home.hpp"
#include "https.hpp"
#include "jobs.hpp"
#include "key_bindings.hpp"
#include "layout.hpp"
#include "lesson_recorder.hpp"
#include "lichess_account.hpp"
#include "lichess_board.hpp"
#include "lichess_broadcasts.hpp"
#include "lichess_engine.hpp"
#include "lichess_evals.hpp"
#include "lichess_games.hpp"
#include "lichess_links.hpp"
#include "lichess_month.hpp"
#include "lichess_months.hpp"
#include "lichess_players.hpp"
#include "lichess_playing.hpp"
#include "lichess_profile.hpp"
#include "lichess_settings.hpp"
#include "lichess_share.hpp"
#include "live.hpp"
#include "machine_jobs.hpp"
#include "machine_run.hpp"
#include "maia_play.hpp"
#include "model.hpp"
#include "move_quality.hpp"
#include "notice.hpp"
#include "novelty_searches.hpp"
#include "offline_evals.hpp"
#include "opening_report.hpp"
#include "opening_suite.hpp"
#include "pgn_store.hpp"
#include "play_rating.hpp"
#include "play_tournament.hpp"
#include "portable.hpp"
#include "practical.hpp"
#include "profiles.hpp"
#include "publish_game.hpp"
#include "publish_gif.hpp"
#include "publish_sheet.hpp"
#include "publish_video.hpp"
#include "qr.hpp"
#include "quality_job.hpp"
#include "rail.hpp"
#include "refreshing.hpp"
#include "remote_run.hpp"
#include "repairs.hpp"
#include "repertoire_watch.hpp"
#include "repertoires.hpp"
#include "review_tables.hpp"
#include "run.hpp"
#include "search_fields.hpp"
#include "spelling.hpp"
#include "stats.hpp"
#include "storage.hpp"
#include "striking_hunt.hpp"
#include "suite_run.hpp"
#include "syzygy_download.hpp"
#include "tablebases.hpp"
#include "theory_shelf.hpp"
#include "topology.hpp"
#include "twic.hpp"
#include "ui.hpp"
#include "update_ui.hpp"
#include "variation_checks.hpp"
#include "video_player.hpp"
#include "views.hpp"
#include "visit.hpp"
#include "voice.hpp"

#include <tour/book_scan.hpp>
#include <tour/by_opening.hpp>
#include <tour/game_db.hpp>
#include <tour/incidents.hpp>
#include <tour/ratinglist.hpp>
#include <tour/standings.hpp>
#include <tour/submission.hpp>
#include <tour/teams.hpp>

struct SDL_Window;

namespace fcg {

class AppContext;
struct EboardState;  // eboard_state.hpp
class AssistantService;
struct NotationItem;
class BoardSession;
class AchievementsPage;
class CoursesPage;
class CalculationPage;
class PlayedPositionsPage;
class EndgamesPage;
class EngineOracle;
class EngineWorkers;
class GuessPage;
class LichessArenasPage;
class LichessBotPage;
class LichessTvPage;
class LiveCounts;
class LiveGuesser;
class MistakesPage;
class PuzzlesPage;
class AnalysisProjectsPage;
class CollectionsPage;
class RepertoireTrainingPage;
class TrainingPage;
class VisionPage;
struct CommentaryReview;

class EngineHub;

// The Games tab's filter on the games whose opening was flagged unbalanced (the last of its list).
inline constexpr int UNBALANCED_FILTER = 11;
// The Openings tab's view of the openings with such a game.
inline constexpr int UNBALANCED_OPENINGS = 4;

// The date in the name of a tournament's folder: "20261109-185927_a_vs_b" -> "2026-11-09 18:59".
std::string folderDate(const std::filesystem::path& dir);

// The PgnField a chart reads from the move comments of a PGN: 0 for the evaluation, the time and the depth, which
// are always written.
constexpr uint8_t chartField(GraphChart chart) {
    switch (chart) {
        case GraphChart::Nodes:
            return PGN_NODES;
        case GraphChart::Speed:
            return PGN_NPS;
        case GraphChart::TbHits:
            return PGN_TBHITS;
        case GraphChart::Predicted:
            return PGN_PV;
        default:
            return 0;
    }
}
// The PgnField of its thinner line: the decision time beside the move time, the seldepth beside the depth.
constexpr uint8_t chartExtraField(GraphChart chart) {
    return chart == GraphChart::Time ? PGN_DECISION : chart == GraphChart::Depth ? PGN_SELDEPTH : 0;
}
// The name of the setup's PGN option that writes a PgnField.
const char* pgnFieldOption(uint8_t field);
// Whether a tournament's PGN options write a PgnField.
bool pgnFieldOn(const fastchess::config::Pgn& pgn, uint8_t field);
// Why a game's PGN lacks a PgnField: the option that writes it was off (`on` false), or it was on and the engines
// did not give what it needs (the decision time is only written when their info lines tell it); nullopt when the
// tournament's options are not known.
std::string missingPgnFieldTip(uint8_t field, std::optional<bool> on);

// "W 12 · D 80 · L 8 %" and a thin bar of the three, for a side's own win, draw, loss in permille.
void wdlLine(const std::array<int64_t, 3>& wdl);

// After a PGN file was added for the ratings: whether to show its players, for the user to say which library engine
// they are. Those that library engines may be (two of the same name, or one by a hint), that the user has not decided
// (an engine chosen, or a separate one) and that were not offered before the file was added: `before`, their names
// folded (tour::foldedName()).
[[nodiscard]] bool reviewPgnPlayers(const std::vector<tour::GameDb::Player>& players,
                                    const std::set<std::string>& before, const std::vector<std::string>& separate);

// The move the side to move in a live game thinks of and the reply it expects (the first two moves of its PV), each
// in the colour of the engine that would play it, the reply lighter; none between searches. `board`: the position.
[[nodiscard]] std::vector<BoardArrow> pvArrows(const SlotState& st, const chess::Board& board);

// What the assistant's checker refused, in words (view_board_assist.cpp).
[[nodiscard]] std::string assistantRefusalWords(const commentary::Refusal& refusal);

struct AppOptions {
    bool autostart = false;
    std::string focus_window;  // page or tab shown at startup (for screenshots)
    float ui_scale = 1.0f;     // DPI scale, to rebuild the style when the theme changes
    bool scripted  = false;    // scripted screenshots: nothing is asked from the internet
    std::filesystem::path program;  // this program's file, and what holds it: a new version replaces it (#233)
    update::InUse* in_use = nullptr;
};

// A game mark's name and colour (#161), in the list and its menus.
[[nodiscard]] const char* markName(std::size_t mark);
[[nodiscard]] ImU32 markColour(std::size_t mark);

class BookEditor;

class App {
    // Books › NAME › Edit (#181): the Books page's detail of a Polyglot book edited by hand (book_editor.hpp).
    friend class BookEditor;
    struct QualityView;  // #175: the quality of the moves read in a place, below

   public:
    App(SDL_Window* window, Storage storage, CpuTopology topology, AppOptions options);
    ~App();

    // Builds one frame of UI. Call between ImGui::NewFrame() and ImGui::Render().
    void frame();
    // Whether the window as it is drawn now is wanted (a problem's report, #228), and its picture then.
    [[nodiscard]] bool wantsWindowPicture() const noexcept { return problem_wait_ == 1; }
    void takeWindowPicture(publish::Image picture);

    // The window asked to close: confirm first if a match is running.
    void requestQuit();
    [[nodiscard]] bool shouldQuit() const noexcept { return quit_; }
    // Once it should: what is done with the program's files after the window (#233).
    [[nodiscard]] UpdateAtQuit updateAtQuit();
    // Frames wanted at a steadier pace than the usual 30 a second: a 3D board's camera moving.
    // 60 frames a second while a 3D board turns or a video plays (#186).
    [[nodiscard]] bool wantsSmoothFrames() const {
        return board3d_.moving() || (video_.player && video_.player->playing());
    }

    // Quits without asking (--shot, --quit-after): what this window started stops, the tournaments found playing at
    // launch play on.
    void forceQuit();
    // Quits, the tournaments playing on in their own processes (the quick test stops).
    void keepRunningAndQuit();

    // The window came back to the front: an engine may have been rebuilt or moved meanwhile.
    void onFocusGained() { refreshPrograms(); }

    // A file dropped on the window: a PGN file, or a FEN or EPD position, opens on the Board page.
    void dropFile(const std::string& path);

    // The window moved to a screen of another scale (or the screen's changed): fonts and sizes follow it.
    void onDisplayScale(float scale);

    // For scripted screenshots.
    void focusWindow(const std::string& name);
    bool debugSelectGame(int index);

    [[nodiscard]] bool initGraphics();

   private:
    struct OpenRun {
        std::unique_ptr<Run> run;
        double weight   = 1;  // its share of the machine against the other tournaments' (budget.hpp)
        bool quick_test = false;
        // Found playing at launch (it played before this window): forceQuit() lets it play on.
        bool found = false;
        std::string finish_message;
        std::vector<Fix> finish_fixes;
        std::string finish_fixes_for, stopped_by;
        bool user_stop = false, resume_guarded = false;
        std::size_t games_at_start = 0;
        uint64_t console_mark      = 0;
        // watchStartFailures(): the version of its StartFailures seen, and the participants told set aside.
        uint64_t start_failures_seen = ~uint64_t(0);
        std::set<int> start_failures_told;
        // Played on a remote machine (machine_run.hpp): which, what became of its process there, and its files
        // copied back. Empty and null for a tournament of this computer.
        std::string machine_id, machine_name;
        std::shared_ptr<LinkStatus> link_status;
        std::shared_ptr<MachineSync> sync;
        bool sync_finishing = false;
    };
    // One view per concurrent game, shared by the mosaic, the focus panel and detached windows.
    struct SlotView {
        SlotState state;
        chess::Board board;
        uint64_t board_version = ~0ULL;
        bool flip              = false;
        // The game whose board was turned to the seed's side (gauntlet).
        std::size_t turned_for = ~std::size_t{0};
        std::size_t followed   = 0;  // moves shown, to keep the move list scrolled to the end
        int follow_frames      = 0;
        bool last_capture      = false;  // the last move took a piece: its sound (hearMoves)
        // The position the board shows: the last, unless the user stepped back in the game (reset for each game).
        FollowedPly nav;
        std::size_t nav_game = ~std::size_t{0};
        int listed_ply       = -1;  // nav's ply the move list was last scrolled to
        // Its opening and the end of its book, read again when a move comes (liveOpening): for the game and the
        // number of moves it was read at.
        LiveOpening opening;
        std::pair<std::size_t, std::size_t> opening_at{~std::size_t{0}, ~std::size_t{0}};
        float cards_fixed = 0;  // what the two engine cards took besides their lines, the last frame
        // What each side's card, or its search lines in a narrow panel, has needed so far in this game (reset for
        // each game): they keep that height, so that the moves and the curve under them stay where they are (#193).
        std::array<int, 2> pv_rows{};
        std::array<float, 2> card_h{};
        std::array<float, 2> search_h{};
    };

    enum class Page {
        Home,
        NewMatch,
        Tournament,
        Engines,
        Books,
        Board,
        Suites,
        Ratings,
        Log,
        Settings,
        // The Chess space's own pages.
        ChessHome,
        Databases,
        Openings,
        Lichess,
        Training,  // #80
        Play,      // #83
        Analysis,  // analysis projects, #200
        Count      // none: the sheet of the views is shown in place of the page
    };
    enum class Tab { Overview, Standings, Bracket, Schedule, Live, Games, Openings, Broadcast };

    // The background jobs (jobs.hpp, #105): those of App's pages, the shelf's and the background readings', cancelled
    // at once by ~App, every window hidden; the futures of tasks whose result nobody wants (a pasted link put away, a
    // crosstable left, an endgame's questions, a token replaced to revoke), parked, let go of once a frame when they
    // ended and waited for at the end of ~App. Declared first: gone last, after every job, so that a job destroyed
    // with App parks its task here, and the group waits for it. The tasks hold what they use (their state, a
    // shared_ptr to the assistant), never App's members.
    JobGroup jobs_;
    // RookStudio's areas out of App, each a module of its own (#107), and what they ask of App (app_context.hpp),
    // answered by ModulesContext (app_chess.cpp). Made first, by initChessModules(); declared before the modules, gone
    // after them.
    class ModulesContext;
    std::unique_ptr<AppContext> modules_context_;

    // The views (#43, mockup M6; views.hpp, view_views.cpp): one to three sets of pages of the user's, switched at the
    // top of the rail (Ctrl+1 to Ctrl+3), each with its rail and the Board it shows, in place of the two spaces.
    std::vector<views::View> views_ = views::fromSpaces();
    int view_                       = 0;
    std::vector<Page> view_pages_;  // the page each view comes back to
    [[nodiscard]] const views::View& view() const { return views_[static_cast<std::size_t>(view_)]; }
    [[nodiscard]] static std::optional<views::PageId> rootOf(Page page);  // the page of the rail it belongs to
    [[nodiscard]] static Page pageFor(views::PageId id);                  // where a page of the rail opens
    [[nodiscard]] bool viewHolds(Page page) const;                        // the view shown holds it
    void switchView(int index);                                           // to another view, on the page it showed last
    void saveViews();
    // The view shown changed in place (its study Board's layout, #191): saved a second later, as a drag goes on.
    void replaceView(const views::View& v) {
        views_[static_cast<std::size_t>(view_)] = v;
        views_save_due_                         = std::chrono::steady_clock::now() + std::chrono::seconds(1);
    }
    // A page shown by a command or a notice that the view does not hold: the first view that holds it, else it stays
    // in the view shown (drawPageInNoView offers to add it).
    void followPage();
    void toStudyBoard();  // the Board, in a view that shows the study's
    void drawViewSwitch(float width);
    void drawViewRail(float width, float button);
    void drawPageInNoView();
    // The sheet where the views are made (M6, board 2), in place of the page while open.
    struct ViewsSheet {
        bool open    = false;
        int selected = 0;
        std::vector<views::View> before;             // Esc: back to them
        std::vector<std::vector<views::View>> undo;  // Ctrl+Z
    } views_sheet_;
    void openViewsSheet(int selected);
    void drawViewsSheet();
    void drawBoardRailButton(float width, float button);  // in both rails, with its analysis's dot
    // The rail folded away (#251, mockup M30; rail.hpp, view_views.cpp): a click on its logo, Ctrl+B or Ctrl+K fold it
    // into a strip with a small logo, whose click unfolds it. Kept in the profile for every view; the big screen has
    // no rail.
    bool rail_folded_ = false;
    void foldRail(bool folded);                         // and kept
    void drawRailLogo(float width);                     // the logo at the top of the rail, which folds it
    void drawFoldedRail(float width);                   // the strip in its place
    [[nodiscard]] rail::Activity railActivity() const;  // what runs that the rail's buttons show
    void drawChessHome();
    Page nav_page_ = Page::Home;  // the page ImGui's keyboard cursor was last hidden for (view_shell.cpp)
    void openBoardPgnDialog();    // Ctrl+O in the Chess space: a PGN file on the board
    void newBoardGame();  // Ctrl+N in the Chess space: the start position, the game shown among the recent ones //
                          // view_chess.cpp
    // The Databases page (view_databases.cpp): the databases of the profile, an import into one of them.
    void drawDatabases();
    DatabaseShelf& shelf();  // made at its first use
    // `file` imported into database `index`, or into a new database named after it for -1.
    // `pasted`: games of the clipboard written to a file of the program's, removed once imported.
    // `forget`: keys of damaged games, imported again from their file (the maintenance's check).
    void importIntoDatabase(int index, const std::filesystem::path& file, bool pasted = false,
                            std::vector<uint64_t> forget = {});
    void pasteGamesInto(int index);  // the clipboard's games imported into a database
    // The last import's outcome (mockup M1, board 4), said on its database until another starts or it is closed: what
    // happened, what was kept, and the gesture that mends it.
    struct ImportStart {
        std::filesystem::path folder;
        uint64_t games = 0, bytes = 0;  // the database's before it
        bool pasted  = false;
        bool created = false;  // the database was made for it: discarded when the file brings nothing
        // The file begins with an introduction (#163): a game without moves and a long comment, read before the import.
        std::optional<study::PgnIntroduction> intro;
    };
    std::optional<ImportStart> db_import_start_;
    struct ImportOutcome {
        std::filesystem::path folder, file;
        study::DatabaseImport report;
        bool pasted     = false;
        bool disk_full  = false;
        uint64_t needed = 0;  // the bytes the rest of the file would take, roughly, when the disk was full
        struct Damaged {
            study::GameId id = 0;
            std::string why;
            uint64_t line = 0;  // the line of the file its text starts on, 0 when not known
            std::string move;   // the move its moves stop at, as written; empty when none
        };
        std::vector<Damaged> damaged;  // the first few
        // The games already there from another source, the same game with its headers written differently (M13,
        // board 1): told here, merged on a click.
        std::vector<study::DuplicateGroup> duplicates;
        uint64_t games_before = 0;
        // The introduction the file begins with (#163), offered as the database's; the game without moves that held
        // it, when the import added it (its number), set aside once it is kept; what was done with it.
        std::optional<study::PgnIntroduction> intro;
        std::optional<study::GameId> intro_game;
        int intro_done = 0;  // 1 kept, 2 left as a game
    };
    std::optional<ImportOutcome> db_outcome_;
    void drawImportOutcome(std::size_t index);
    void drawImportIntroduction(std::size_t index);  // the introduction a PGN began with, offered (#163)
    // A ChessBase database dropped or chosen (#69, mockup M10, board 1), or a Scid database (#127, the same card):
    // what it brings and leaves, asked before its copy into a RookStudio database; an enciphered archive's password
    // (.cbz, .2cbz) asked there, not kept, and tried on the archive's first block before the copy starts: a wrong one
    // is said there, to be typed again.
    struct ChessBaseAsk {
        int index = -1;  // the database it goes into; -1, a new one named after it
        std::filesystem::path file;
        std::string format;  // "CBH" or "2CBH", empty for an archive (counted as it is read); "si4" or "si5"
        uint32_t records = 0;
        bool archive = false, enciphered = false;
        bool scid = false;  // a Scid database (#127), asked on the same card
        std::string error;
        std::array<char, 128> password{};
        bool wrong_password = false;  // the last one tried does not decipher the archive
        bool focus          = true;   // the password field takes the keyboard (when the card opens, after a wrong one)
    };
    std::optional<ChessBaseAsk> db_chessbase_;
    bool db_chessbase_go_ = false;
    std::string db_chessbase_password_;
    void drawChessBaseAsk();
    // Sources of games (#70, #71, mockup M10): the Databases page's "From a source…"; TWIC's sheet, its issues
    // downloaded then imported one after the other, its report; the weekly look for a new issue, off until ticked;
    // the followed sources under the list of databases, and a new issue on the Home page.
    void drawSourcesMenu();
    void drawTwicSheet();
    void drawTwicReport();
    void drawFollowedSources();
    void drawTwicHomeNotice();
    void startTwicIndex(bool weekly);
    void startTwicAdd(std::vector<twic::Issue> issues, int database);  // database: the shelf's index, -1 a new one
    bool twicImportEnded(const std::filesystem::path& file, const study::DatabaseImport& report,
                         const std::vector<study::DuplicateGroup>& others);
    void pollTwic();
    void loadTwic();
    void saveTwic();
    twic::State twic_;
    bool twic_loaded_ = false;
    bool twic_sheet_  = false;
    std::set<int> twic_ticked_;
    int twic_target_ = -2;  // the database chosen in the sheet: the shelf's index, -1 a new one, -2 not chosen yet
    struct TwicIndexJob {
        std::future<std::pair<std::vector<twic::Issue>, NetFailure>> done;
        bool weekly = false;
    };
    std::optional<TwicIndexJob> twic_index_job_;
    std::vector<twic::Issue> twic_issues_;  // the index's, this session
    // Why the page of issues gave none (#141): its kind (an outage, a status, the host's pause after a 429, a page the
    // program cannot read), worded where the sheet says it.
    NetFailure twic_error_;
    // A chess.com player's months to add (#74, #239): what is asked, then what came.
    struct ChesscomAsk {
        std::string player;
        chesscom::Choice choice;
        std::vector<std::string> months;
        bool follow = false;    // the followed player's months kept as they come
        bool news   = false;    // "Look for new games": a followed player's, in one click
        std::string list_etag;  // the list's, kept once every month is in
        std::future<chesscom::MonthAnswer> asked;
        chesscom::MonthAnswer answer;  // the month being imported
        chesscom::LeftOut left;
        std::size_t unchanged = 0;  // months chess.com said unchanged
        std::string newest;         // the report's: the last month asked
    };
    struct TwicAdd {
        std::string title;                          // what is added, said by the report: "TWIC 1671", "…broadcasts of…"
        std::vector<twic::Issue> issues;            // TWIC's; empty for another source
        std::vector<std::string> urls;              // the files to download, one after the other
        std::vector<std::filesystem::path> wanted;  // where each goes
        std::optional<ChesscomAsk> chesscom;        // a chess.com player's months, asked for as they are imported
        std::size_t index = 0;  // the database
        std::filesystem::path folder;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<DownloadProgress> progress;
        std::future<std::vector<std::pair<std::filesystem::path, NetFailure>>>
            downloads;  // each file, and why it stopped
        std::vector<std::filesystem::path> files;
        std::size_t next = 0;  // the next file to import
        bool downloaded  = false;
        bool importing   = false;
        uint64_t added = 0, duplicates = 0;
        study::GameId from = 0;  // the database's games before
        std::vector<study::DuplicateGroup> others;  // the games already there from another source (M13, board 1)
    };
    std::optional<TwicAdd> twic_add_;
    struct TwicDone {
        std::string title;
        std::vector<int> numbers;
        std::size_t index = 0;
        std::string database;
        uint64_t added = 0, duplicates = 0;
        twic::Report report;
        StoreFailure error;   // the database's (made, its import) with the store's code, or "Cancelled."
        NetFailure download;  // a download's (#141): its kind, the file beside its words
        // What a download that failed asked, for its Try again (#141): the same files into the same database.
        std::vector<twic::Issue> issues;
        std::vector<std::string> urls;
        std::vector<std::filesystem::path> wanted;
        std::optional<ChesscomAsk> chesscom;        // a chess.com player's: `months`, those that did not come
        bool cancelled = false;                     // chess.com's, by the user: what came stays
        std::vector<study::DuplicateGroup> others;  // the games already there from another source
        study::GameId from = 0;
        [[nodiscard]] bool failed() const noexcept { return !error.empty() || download.failed(); }
    };
    std::optional<TwicDone> twic_done_;
    // A month of Lichess's broadcasts (#73): its page of files asked for once, read for both kinds of months.
    void drawBroadcastSheet();
    void drawFileAddProgress();  // the downloads and imports under way, with Cancel
    void startLichessMonths();
    // The downloads, then the imports; `target`, the sheet's choice of database, set to the new one when it is made.
    void startFileAdd(TwicAdd add, int database, const std::string& new_name, int* target);
    bool readyFileAdd(TwicAdd& add, int database, const std::string& new_name, int* target);  // its database
    void drawOtherSources();  // the report's: the games already there from another source, merged on a click
    bool broadcast_sheet_ = false;
    int broadcast_pick_   = 0;
    int broadcast_target_ = -2;                                                           // as twic_target_
    std::optional<std::future<lichess::Answer<std::string>>> lichess_months_job_;         // the page, or why not
    std::vector<lichess::Month> lichess_broadcast_months_, lichess_standard_months_;
    lichess::Failure lichess_months_error_;  // Lichess's, or a page without a month the program reads
    // A chess.com player's games (#74, #239; view_chesscom.cpp): their months asked for, then each month's games,
    // imported as they come; a followed player under the list of databases, their new games asked for in one click.
    void drawChesscomSheet();
    void openChesscomSheet(const std::string& player);  // on the Databases page, the player looked up when given
    void startChesscomLookup(const std::string& player);
    void startChesscomNew(const std::string& player);  // a followed player's new games
    void startChesscomAdd(ChesscomAsk ask, int database, int* target);
    void chesscomMonthIn();  // the month asked is in the database
    void endChesscomAdd(NetFailure failure, bool cancelled);
    void pollChesscom();
    // The games on their way, with Cancel, of `player` or of any; false when there are none. `words`: a sentence.
    bool drawChesscomWork(const std::string& player, bool words);
    void drawChesscomReport();
    void loadChesscom();  // once
    void saveChesscom();
    [[nodiscard]] chesscom::Followed* chesscomFollowed(const std::string& player);
    // The record of a player's months whose games of `choice` are in the database of `folder`, followed or prepared.
    [[nodiscard]] chesscom::Followed* chesscomRecord(const std::string& player, const chesscom::Choice& choice,
                                                     const std::string& folder);
    [[nodiscard]] int databaseAt(const std::string& folder);  // the user's database there, -1 without
    bool chesscom_sheet_ = false;
    std::array<char, 64> chesscom_name_{};
    std::string chesscom_player_;       // the name looked up
    chesscom::Months chesscom_months_;  // theirs, or why they could not be had (#141)
    bool chesscom_asked_ = false;       // the lookup has its answer
    std::optional<std::future<chesscom::Months>> chesscom_job_;
    struct ChesscomNew {
        std::string player;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::future<chesscom::Months> months;
    };
    std::optional<ChesscomNew> chesscom_new_;  // a followed player's list being asked for, before what changed
    chesscom::Choice chesscom_choice_;
    int chesscom_target_  = -2;
    bool chesscom_follow_ = true;
    bool chesscom_loaded_ = false;
    std::vector<chesscom::Followed> chesscom_followed_;
    std::vector<chesscom::Followed> chesscom_prepared_;  // opponents prepared against, not followed (#236)
    // A month of Lichess's rated games (#72): read as it downloads, or from a file, filtered, into a database.
    void drawMonthSheet();
    void startMonthReading(const std::string& source);  // a URL, or a .pgn.zst on the disk
    void pollMonthReading();
    [[nodiscard]] bool monthReading() const { return month_reading_ && month_reading_->busy(); }
    bool month_sheet_ = false;
    bool lumbra_sheet_ = false;  // Lumbra's Gigabase (#75): downloaded on its site by the user, then imported
    void drawLumbraSheet();
    int month_pick_   = 0;
    int month_target_ = -2;
    lichess::MonthFilter month_filter_;
    std::unique_ptr<lichess::MonthReading> month_reading_;
    struct MonthRun {
        std::string source, title;
        std::size_t index  = 0;
        study::GameId from = 0;
        std::filesystem::path state;
        lichess::MonthFilter filter;
    };
    std::optional<MonthRun> month_run_;
    std::string month_stopped_;  // why the last reading stopped, before its end
    NetFailure month_failure_;   // the download's or the file's failure it says (#141): its kind, its file beside it
    // "Open the file at this line": a damaged game's text as the file has it, from the line it starts on, read in the
    // background, its move shown.
    struct FileLines {
        std::filesystem::path file;
        uint64_t line = 0;
        std::string move;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::future<std::vector<std::string>> reading;
        std::vector<std::string> lines;
        std::string error;
        bool ready = false;
    };
    std::optional<FileLines> db_lines_;
    void openFileLines(const std::filesystem::path& file, uint64_t line, std::string move);
    void closeFileLines();
    void drawFileLines();
    void drawEmptyDatabase(std::size_t index);  // a database of the user's with no game: what to put in it
    // The frame a name was given, or a ChessBase copy started, with Enter: not the list's Enter too.
    int db_named_frame_ = -1;
    void pollDatabases();  // each frame: an import's end said
    std::unique_ptr<DatabaseShelf> shelf_;
    int db_selected_ = -1;
    bool db_naming_  = false;  // a new database's name being typed
    std::array<char, 128> db_name_{};
    StoreFailure db_message_;    // the last import's outcome, a database's error with its code
    std::string db_linked_key_;  // the linked sources listed: the tournaments, the PGN file opened
    // The maintenance of a database (mockup M13, board 1; view_maintenance.cpp), in place of the Databases page while
    // open, from a database's ⋯, an import's report or Ctrl+K: its duplicate games, its players' names and FIDE's
    // rating list, its check and its compaction. Each long task runs in the background, one at a time; Ctrl+Z undoes
    // the merges and the names brought together; "Undo the compaction" puts its old files back until RookStudio closes.
    enum class CarePart { Duplicates, Names, Games, Checks };
    void openCare(int database, CarePart part);
    void drawCareItems(int database);  // the items that open it, in a database's context menu and its ⋯
    void drawCare();
    void drawCareDuplicates(std::size_t index);
    void drawCarePair(std::size_t index);
    void drawCareNames(std::size_t index);
    // What the games say (#160, M18, board 4): checked in the background, the findings with their fixes to tick.
    struct GamesCheck {
        std::filesystem::path folder;
        uint64_t generation = 0;
        std::vector<study::GameFinding> findings;
        std::vector<char> on;          // a finding's fix to apply
        std::array<bool, 4> closed{};  // its groups folded
        double seconds = 0;
    };
    std::optional<GamesCheck> care_games_;
    struct GamesCheckState : study::JobProgress {
        std::filesystem::path folder;
        uint64_t generation = 0;
        std::chrono::steady_clock::time_point started;
    };
    Job<std::vector<study::GameFinding>, GamesCheckState> care_games_job_{jobs_};
    void drawCareGames(std::size_t index);
    void drawFideListCard();
    void drawCareChecks(std::size_t index);
    void pollCare();  // each frame: a task that ended taken, a database whose snapshot changed looked at again
    void careUndo();
    struct Care {
        std::filesystem::path folder;  // the database's
        CarePart part = CarePart::Duplicates;
        int tab_shown = -1;  // the part its tab bar shows: another one asked for selects its tab
        // The duplicates found, of the snapshot `duplicates_of`; `since`: an import's games only.
        std::optional<study::Duplicates> duplicates;
        uint64_t duplicates_of = ~uint64_t{0};
        study::GameId since    = 0;
        int pair               = -1;  // the group compared, field by field
        std::vector<study::ImportedGame> pair_games;
        std::vector<std::string> pair_sources;
        study::MergeChoice choice{};
        std::string where, where_of;  // where the duplicates come from, counted for the result `where_of`
        // The players' names analysed, of the snapshot `names_of`, with the FIDE list of `names_list`.
        std::optional<study::NamesAnalysis> names;
        uint64_t names_of = ~uint64_t{0};
        std::string names_list;
        int names_shown     = 0;           // 0 to confirm, 1 brought together at once, 2 kept as they are, 3 done
        bool names_chosen   = false;       // the user chose which: kept even when there is nothing to confirm
        std::size_t confirm = 0;           // the proposal answered with ↑ ↓ Enter
        std::map<std::size_t, int> picks;  // a proposal's candidate chosen; -1: none of them, another player
        std::set<std::size_t> answered;    // the proposals confirmed or set aside this time
        // The check and the compaction. A segment that could not be read when the database was opened (#97) makes a
        // report at once, as a check's.
        std::optional<study::CheckReport> check;
        std::time_t checked = 0;
        std::optional<study::Compacted> compacted;
        bool disk_full = false;
        std::optional<study::CompactPlan> plan;  // what compacting gives back, for the snapshot `plan_of`
        uint64_t plan_of = ~uint64_t{0};
        std::shared_ptr<std::future<study::CompactPlan>> plan_job;
        std::string said;              // what was just done, and Ctrl+Z
        StoreFailure error;            // why it could not be done
        bool start_check     = false;  // Ctrl+K "Check the database": started once the page shows
        bool open_first_pair = false;  // the first group compared once found (a capture's)
        struct Undo {
            std::string what;
            std::vector<study::GameState> states;       // the games put back
            std::optional<study::PlayerTable> players;  // the table of names put back
            bool kept = false;                          // the damaged segments put back: Database::undoKeepReadable()
        };
        std::vector<Undo> undo;
    };
    std::optional<Care> care_;
    struct CareJob {
        // Keep: the segments that cannot be read written again, their games set aside (#97).
        enum class Kind { Duplicates, Names, Check, Compact, Merge, Players, Restore, Keep };
        Kind kind = Kind::Duplicates;
        std::filesystem::path folder;
        std::atomic<bool> cancel{false};
        study::DuplicateProgress duplicates_progress;
        study::NamesProgress names_progress;
        study::CheckProgress check_progress;
        study::CompactProgress compact_progress;
        std::chrono::steady_clock::time_point started;
        std::future<void> done;
        study::GameId since = 0;
        uint64_t generation = 0;  // the snapshot's it read
        bool one_at_a_time  = false;
        // What it gives.
        study::Duplicates duplicates;
        study::NamesAnalysis names;
        std::string names_list;
        study::CheckReport check;
        study::Compacted compacted;
        std::optional<Care::Undo> undo;  // a change's, pushed when it is done
        std::string said;
        StoreFailure error;
        std::size_t merged = 0;
        uint64_t set_aside = 0;      // Keep: the games set aside
        bool kept          = false;  // Restore: Keep what can be read undone, the damaged segments back
        bool crosstable    = false;  // asked from a tournament's crosstable (#92): its undo there
    };
    std::unique_ptr<CareJob> care_job_;
    [[nodiscard]] bool careBusy(const std::filesystem::path& folder) const;  // a compaction of that database runs
    // A change of the database in the background: merges, a table of names, an undoing.
    void startCareMerges(std::size_t index, std::vector<study::DuplicateGroup> groups,
                         std::vector<study::MergeChoice> choices, bool crosstable = false);
    void startCarePlayers(std::size_t index, study::PlayerTable table, std::string what, std::string said,
                          bool crosstable = false);
    // A change undone: the games and the table of names put back.
    void startCareRestore(std::size_t index, Care::Undo undo, bool crosstable);
    // "Keep what can be read" of a database with segments that cannot be read (#97): written again in the background,
    // their games and `damaged` set aside; undone until RookStudio closes.
    void startCareKeep(std::size_t index, std::vector<study::GameId> damaged);
    // FIDE's rating list (fide_rating_list.hpp): kept in the profile, read when needed, offered each month.
    [[nodiscard]] const fide::Kept* fideKept();
    [[nodiscard]] std::shared_ptr<const study::FideList> fideList();
    void startFideList(const std::filesystem::path& file = {});
    void pollFideList();
    void drawFideHomeNotice();
    void drawCareHomeNotice();
    std::optional<fide::Kept> fide_kept_;
    bool fide_kept_read_ = false;
    std::shared_ptr<const study::FideList> fide_list_;
    std::unique_ptr<fide::Job> fide_job_;
    std::optional<fide::Job::Outcome> fide_outcome_;  // the last one's, said on the list's card
    // The month before the list kept, in short (#225): for the change of a month and the rises; none before a second
    // list is downloaded.
    [[nodiscard]] std::shared_ptr<const study::FidePrevious> fidePrevious();
    std::shared_ptr<const study::FidePrevious> fide_previous_;
    bool fide_previous_read_ = false;
    // FIDE's list browsed (#225, mockup M32, board "Players"): from Maintenance › FIDE's rating list › Browse and
    // Ctrl+K "FIDE list", in place of the Databases page (Esc goes back); the month's list as it was downloaded, never
    // sent anywhere. Its rows made in the background at each change of a chip.
    struct FideBrowse {
        bool shown          = true;
        bool own_federation = true;  // the chip of the user's federation, else all federations
        bool women          = false;
        study::FideAge age  = study::FideAge::Any;
        bool rises          = false;
        int speed           = 0;  // 0 standard, 1 rapid, 2 blitz
        std::array<char, 64> find{};
        bool find_focus = false;
        std::vector<study::FideBrowseRow> rows;
        std::string rows_of;  // the query they answer
        std::future<std::vector<study::FideBrowseRow>> job;
        std::string job_of;
        std::shared_ptr<std::atomic<bool>> cancel;
        double seconds  = 0;  // the last rows' making
        std::size_t row = 0;
        std::string said;      // a key's outcome: "No game of theirs in your databases."
        int popup_frame = -1;  // the last frame a popup (the card) was open: its Esc is not the page's
    };
    std::optional<FideBrowse> fide_browse_;
    void openFideBrowse();
    void drawFideBrowse();
    // The user's federation, for the chip: the one chosen on the page (the profile's "fide_federation"), else that of
    // their names (Settings › Your names) on the list when one player has it, else none (empty: the chip asks).
    [[nodiscard]] std::string ownFederation();
    std::string own_federation_;        // as read or chosen; empty when none is known
    bool own_federation_read_ = false;  // own_federation_ looked for since the list or the choice changed
    // A player's dossier from the list: by their FIDE id in the tables of names or their name as the list writes it,
    // else by a name their FIDE card was confirmed for; false when no database has games of theirs.
    bool openFideDossier(int64_t id, const std::string& name, int born);
    // The chosen database's games (mockup M1, board 2), in place of the list of databases: a quick filter, a sort, the
    // view made in the background, the game chosen.
    void drawGameList();
    void openListedGame(std::size_t row);
    // A game of the list studied as a course on the Board (#130): its right click.
    void studyListedGameAsCourse(const std::shared_ptr<const study::Snapshot>& snapshot, uint64_t id);
    // The list a game on the board was opened from (mockup M2, board 4): the previous and next games of it
    // (Ctrl+Left, Ctrl+Right), opened at the same move when they pass through the position shown; Ctrl+S puts the
    // game back in its database, under its number.
    struct BoardOrigin {
        std::filesystem::path folder;  // the database's
        std::string name;
        bool linked = false;  // a tournament's or a file's: not written
        std::shared_ptr<study::View> view;  // none for a game kept from the session before: its list is not kept
        // The positions its search found its games at (sorted by game): a game opened there.
        std::shared_ptr<const std::vector<study::SearchHit>> found;
        std::size_t row  = 0;
        study::GameId id = 0;  // its number in the database: Ctrl+S puts it back there
        std::string filter;  // the quick filter it was made with
        // A list over several databases (a player's dossier, #90), in place of `view`: each game's database and
        // number; `folder`, `name` and `id` are then those of the game shown.
        struct Listed {
            std::filesystem::path folder;
            std::string name;
            std::shared_ptr<const study::Snapshot> snapshot;
            study::GameId id = 0;
        };
        std::shared_ptr<const std::vector<Listed>> listed;
        std::string list_name;  // what the strip calls that list
    };
    std::optional<BoardOrigin> board_origin_;
    void openListRow(std::size_t row);  // another game of the same list, at the same position when it has it
    bool saveBoardToDatabase();         // false when the game is not a database's to write
    // Where a game that is not a database's goes when saved (M2, board 8): a menu under the Save button; Ctrl+Shift+S
    // opens it for any game, a copy then.
    bool save_menu_ = false;  // to open
    bool save_copy_ = false;
    void boardSaveMenu(bool copy);
    void drawSaveMenu(ImVec2 under);
    // One more game there, the game that database's from then on; a copy leaves the game as it was.
    bool saveBoardInto(std::size_t database, bool copy = false);
    bool saveBoardInPgnFile();  // in place of itself in the PGN file it was read from
    void fillBoardEco();        // its ECO code from its moves, when it has none
    // The games the board showed before (mockup M2, board 4; R11): Ctrl+Tab and Ctrl+Shift+Tab through them, the one
    // chosen opened when Ctrl is let go, each with its changes and its place.
    struct RecentGame {
        std::string title;
        std::string where;  // its database, its file, or nothing
        GameTree tree;
        int line = -1, ply = 0;
        bool chess960          = false;
        study::Variant variant = study::Variant::Standard;  // its rules (#215), Chess960 with `chess960`
        GameChanges changes;  // since it was opened or saved
        std::optional<BoardOrigin> origin;
        std::optional<PgnSource> pgn;  // the file it was read from, its list of games
        MoveNotes start_notes;
        std::vector<BoardPage::Snapshot> undo, redo;  // its changes, still undone and redone
        std::optional<lichess::SentRecord> sent;      // sent to a Lichess study (#79)
        GameChanges since_sent;
    };
    std::deque<RecentGame> recent_games_;       // the newest first
    int recent_pick_ = -1;                      // the one chosen while Ctrl+Tab is held; -1 when the list is closed
    void rememberBoardGame();                   // the board's game, before another replaces it
    // The board's game and the recent ones, kept in the profile (recent.json) from one session to the next (M0's
    // Resume where you were, Recently): each with its tree, its move, its changes not saved and its database's number;
    // not their undo history nor their list.
    void saveRecentGames() const;
    void loadRecentGames();
    void restoreRecentGame(std::size_t index);  // on the board again, as it was left, the one shown remembered
    // The recent game that is game `id` of the database in `folder` with changes not saved, if there is one.
    [[nodiscard]] std::optional<std::size_t> changedCopyOf(const std::filesystem::path& folder, uint32_t id) const;
    void drawRecentGames();  // the list while Ctrl is held, and the game chosen opened
    // The strip over the column (mockup M2, board 1): the list's previous and next games, the recent games, the
    // game's changes or where it was saved, Save.
    void drawBoardStrip();
    void drawRecentPopup();                      // the recent games listed by the strip's button, a click opening one
    void boardSave();                            // Ctrl+S: into its database (the Chess space), else into a file
    void discardBoardChanges();                  // back to the game as saved or opened
    static bool discardAside(RecentGame& game);  // the same for a recent game; false when its history cannot
    bool forget_board_game_ = false;             // the next game opened does not remember the one shown
    bool db_list_ = false;
    std::array<char, 256> db_filter_{};
    study::SortBy db_sort_ = study::SortBy::Number;
    bool db_descending_    = false;
    std::shared_ptr<study::View> db_view_ = std::make_shared<study::View>();  // shared with board_origin_
    std::string db_view_of_;  // what db_view_ shows: the database, its snapshot, the filter and the sort
    struct ViewJob {
        std::string of;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::chrono::steady_clock::time_point started;
        std::future<study::View> done;
    };
    std::optional<ViewJob> db_view_job_;
    double db_view_ms_  = 0;
    std::size_t db_row_ = 0;
    // The search panel beside the list (M1, board 3; Ctrl+F): its header fields, and the Board page's position, whose
    // games a search finds in the background. The list follows them.
    void drawSearchPanel(const std::shared_ptr<const study::Snapshot>& snapshot);
    [[nodiscard]] study::Filter listFilter() const;  // the quick filter's words with the panel's fields
    bool db_search_open_ = false;
    // The games the maintenance shows in the list ("See in the list"): the others left out while it is set.
    std::optional<std::vector<study::GameId>> db_only_;
    std::string db_only_said_;
    bool db_sources_open_ = false;  // the menu of the sources to open on the Databases page (a dossier's way out)
    // The right button on a player's name in the game list: their dossier, their FIDE card.
    struct NameMenu {
        std::string name;
        int64_t fide     = 0;  // the FIDE id the game gives
        uint32_t name_id = 0;
        std::shared_ptr<const study::Snapshot> snapshot;
    };
    std::optional<NameMenu> db_name_menu_;
    bool db_name_menu_open_ = false;
    // The games chosen in the list (#156, mockup M18, board 1): their ids, sorted, in the database db_chosen_of_; the
    // anchor of Shift+click. An action takes them, else the game at the cursor (listTargets()).
    std::vector<study::GameId> db_chosen_;
    std::filesystem::path db_chosen_of_;
    std::optional<study::GameId> db_anchor_;
    bool db_show_deleted_ = false;  // the deleted games shown, greyed, among the others
    bool db_copy_moves_   = false;  // the menu of the chosen games moves them rather than copies them
    // The last change made from the list, undone by Ctrl+Z: the games' states before it in its database, and the games
    // a copy added to another.
    struct ListUndo {
        std::filesystem::path folder;
        std::vector<study::GameState> states;
        std::filesystem::path target;
        std::vector<std::pair<study::GameId, study::GameId>> added;
        std::string what;
        bool while_empty = false;  // games made empty (an event's, #166): taken back only while none has moves
    };
    std::optional<ListUndo> db_undo_;
    std::string db_notice_;  // what the last change did, said under the list for a while
    double db_notice_at_ = -100;
    // A copy or a move of games to another database, in the background (R18).
    struct ListCopyState : study::JobProgress {
        std::filesystem::path from, to;
        std::string to_name;
        bool move = false;
        std::vector<study::GameId> ids;
    };
    Job<study::CopyReport, ListCopyState> db_copy_job_{jobs_};
    [[nodiscard]] std::vector<study::GameId> listTargets(const std::vector<study::GameId>& view_ids) const;
    void chooseInList(const std::vector<study::GameId>& view_ids, std::size_t row, bool ctrl, bool shift);
    // True when the databases' list changed under it (the scratch database made): the page drawn again.
    bool drawListChosen(std::size_t index, const std::vector<study::GameId>& view_ids);
    void deleteListGames(std::size_t index, std::vector<study::GameId> ids, bool deleted);
    void startListCopy(std::size_t from, std::size_t to, std::vector<study::GameId> ids, bool move);
    void pollListCopy();
    void undoListChange();
    void sayListChange(std::string what);
    void drawListNotice();
    // Games of a database changed together in the background (#161 marks, #159 headers, #160 fixes): its database and
    // what it does, said and kept for Ctrl+Z.
    struct ListEditState : study::JobProgress {
        std::filesystem::path folder;
        std::string what;
    };
    Job<study::EditReport, ListEditState> db_edit_job_{jobs_};
    void startListEdit(std::size_t index, std::vector<study::GameId> ids,
                       std::function<bool(study::GameId, study::ImportedGame&)> edit, std::string what);
    void pollListEdit();
    // The game list's columns (#158): one to show or hide asked (applied in the table), those shown last frame (a bit
    // a column), the widths fitted to their content once.
    int db_column_toggle_   = -1;
    uint64_t db_columns_on_ = 0;
    bool db_fit_columns_    = false;
    // Kept per database in the profile (list-columns.json), the page's window keeping no ImGui settings: the columns
    // shown on demand and each column's width, applied when its table is first drawn, saved when they change.
    struct ListColumns {
        uint64_t shown = 0;
        std::vector<float> widths;  // by column; 0 for one never resized
    };
    std::map<std::string, ListColumns> db_list_columns_;  // by the database's folder
    bool db_list_columns_read_ = false;
    std::string db_columns_applied_;  // the table whose kept columns were applied
    int db_columns_applied_frame_ = -10;  // the frame they were: what the table says is settled two frames later
    double db_columns_saved_at_ = 0;
    bool db_list_wide_          = false;  // the list's event last drawn at a fixed width (columns shown on demand)
    ListColumns& listColumnsOf(const std::string& folder);
    void saveListColumns();
    bool db_mark_asked_    = false;  // Ctrl+K asked the marks' menu
    bool db_headers_asked_ = false;  // Ctrl+K asked the headers' sheet
    // The databases' own gestures (#157, mockup M18, board 5): renamed in place (F2), its description edited, its
    // deletion previewed in place (Del), sent to the trash or, the trash refusing, deleted for good after a second
    // confirmation; backed up to one .zip and a backup restored, in the background; databases found in a folder.
    bool db_renaming_   = false;
    bool db_describing_ = false;
    std::array<char, 256> db_rename_{};
    std::array<char, 1024> db_description_{};
    bool db_deleting_ = false;     // the chosen database's deletion previewed
    std::string db_shelf_notice_;  // what the last of these gestures did, said for a while under the actions
    double db_shelf_notice_at_ = -100;
    struct TrashRefused {
        DatabaseEntry entry;
        std::string why;
    };
    std::optional<TrashRefused> db_trash_refused_;
    struct FolderJobState : study::JobProgress {
        std::filesystem::path from, to;
        std::string name;  // the database's (a backup), or the new one's (a restore)
        bool restore = false;
    };
    Job<study::FolderCopy, FolderJobState> db_folder_job_{jobs_};
    void askBackup(std::size_t index);  // its .zip asked for, then written in the background
    void startBackup(std::size_t index, const std::filesystem::path& zip);
    void startRestore(const std::filesystem::path& zip);
    void pollFolderJob();
    void drawFolderJob();
    struct FoundDatabase {
        std::filesystem::path folder;
        uint64_t bytes = 0;
        bool listed    = false;  // in the list already
        bool chosen    = true;
    };
    struct FindState {
        std::atomic<uint64_t> folders{0};
        std::filesystem::path root;
    };
    struct FindResult {
        std::vector<FoundDatabase> found;
        double seconds = 0;
    };
    Job<FindResult, FindState> db_find_job_{jobs_};
    std::optional<FindResult> db_found_;
    bool db_finding_ = false;
    void startFindDatabases(const std::filesystem::path& root);
    void drawFindDatabases();
    // The report on a database or on the list's filter (#165, mockup M18, board 3): a page in the list's place,
    // read in the background, exported as a PDF or an HTML page.
    struct ListReport {
        std::filesystem::path folder;
        std::string name;    // the database's
        std::string filter;  // the quick filter's text; empty: the whole database
        bool from_list = false;
        std::optional<study::GameReport> report;
        // The quality of the moves of its most present players (#175): read once the report is made, from its games
        // (the filter's, else the database's).
        std::shared_ptr<const study::Snapshot> snapshot;
        std::shared_ptr<const std::vector<study::GameId>> ids;
        std::unique_ptr<QualityView> quality;
        bool quality_start = false;  // Ctrl+K "Analyse the games of this filter": started once they are read
    };
    std::optional<ListReport> db_report_;
    Job<study::GameReport, study::JobProgress> db_report_job_{jobs_};
    void openListReport(bool filter);
    void drawListReport();
    void openListReportExport(bool html);
    void drawDatabaseShelfList();
    // A database's folder renamed: what names it elsewhere follows (the sources followed, the studies imported, its
    // list's columns, the Board's game).
    void databaseMoved(const std::filesystem::path& from, const std::filesystem::path& to);
    // A file given on the command line or by the file manager (#227).
   public:
    void openGivenFile(const std::string& path);

   private:
    std::filesystem::path given_pgn_;         // a PGN given: on the Databases page once read, when it has several games
    std::filesystem::path db_select_source_;  // the linked source the Databases page chooses once listed
    std::optional<std::set<std::string>> file_types_;  // the types opened from the file manager, as Settings shows
    std::string file_types_error_;
    void drawDatabaseHead(std::size_t index);
    void drawDatabaseDelete(std::size_t index);
    void drawDatabaseVersions(std::size_t index);
    void drawAddDatabaseMenu();
    // The names' tabs beside the games (#159, #165): 2 players, 3 annotators, 4 sources, 5 teams (0: none), listed in
    // the background; the line chosen, two spellings to merge, the filter.
    int db_names_tab_ = 0;
    struct NamesResult {
        std::vector<study::NameLine> names;
        std::vector<study::PlayerLine> players;
    };
    struct NamesKept : NamesResult {
        std::filesystem::path folder;
        uint64_t generation = 0;
        int tab             = 0;
    };
    std::optional<NamesKept> db_names_;
    struct NamesState : study::JobProgress {
        std::filesystem::path folder;
        uint64_t generation = 0;
        int tab             = 0;
    };
    Job<NamesResult, NamesState> db_names_job_{jobs_};
    std::size_t db_name_row_ = 0;
    std::vector<std::size_t> db_name_pair_;
    bool db_name_keep_first_ = true;
    std::array<char, 96> db_name_filter_{};
    void drawNameTab(std::size_t index);
    void pollNames();
    // The themes of a database's games (#162, mockup M32, Main): the list's seventh tab (Alt+7, db_names_tab_
    // THEMES_TAB, view_game_list_themes.cpp). The themes found in the background (study::ThemeFinder), one database at
    // a time: the first time the tab opens on a database whose games were not all looked at, and after an import into
    // one that has them; what it found shown as it goes, committed beside the database at its end (or when cancelled).
    // The tallies made in the background. The user's own tree of themes, kept in the database.
    static constexpr int THEMES_TAB = 6;
    struct ThemesRun {
        std::filesystem::path folder;
        std::string name;                            // the database's
        std::shared_ptr<study::ThemeFinder> finder;  // shared with the job that reads what it found
    };
    std::unique_ptr<ThemesRun> themes_run_;
    std::vector<std::filesystem::path> themes_wanted_;  // databases whose games wait for the run before
    std::filesystem::path themes_import_;               // the database an import runs into
    std::string themes_said_;                           // how the last run ended
    bool themes_pause_start_ = false;                   // the next run paused at once (a capture's)
    // What the tab shows: the games' themes (the run's as it goes), their tallies, the user's themes' own.
    struct OwnTally {
        uint32_t id    = 0;
        uint64_t games = 0;
        study::ThemeScore white;
    };
    struct ThemesMade {
        std::shared_ptr<const std::vector<uint64_t>> words;
        study::ThemeStats stats;
        std::vector<OwnTally> own;
    };
    struct ThemesShown : ThemesMade {
        std::filesystem::path folder;
        uint64_t generation = 0;
        uint64_t looked     = 0;  // the run's, when made from it
    };
    std::optional<ThemesShown> themes_shown_;
    struct ThemesMadeState {
        std::filesystem::path folder;
        uint64_t generation = 0;
        uint64_t looked     = 0;
    };
    Job<ThemesMade, ThemesMadeState> themes_made_job_{jobs_};
    double themes_made_at_ = 0;
    // The line chosen in the tree: a found theme (its number), or one of the user's (THEMES_OWN + its id).
    static constexpr int THEMES_OWN = 1000;
    int themes_row_                 = 0;
    bool themes_open_               = false;  // a line opened by a double click
    std::string themes_opened_;               // the database and generation the tab last opened on
    // A theme of the user's named (new: under `themes_parent_`) or renamed (F2), its removal shown before (Del), and
    // what Ctrl+Z puts back.
    enum class ThemeNaming { None, New, Rename };
    ThemeNaming themes_naming_ = ThemeNaming::None;
    uint32_t themes_parent_    = 0;
    std::array<char, 96> themes_name_{};
    bool themes_name_focus_   = false;
    uint32_t themes_removing_ = 0;
    struct ThemesUndo {
        std::filesystem::path folder;
        study::OwnThemes before;
        std::string what;
    };
    std::optional<ThemesUndo> themes_undo_;
    double themes_undo_at_    = -1;     // the notice it said: Ctrl+Z in the list undoes it while it is the last
    bool themes_tree_pending_ = false;  // "Tree of these games": the Board's tree once the list shows them
    // A theme of the user's that follows a kept search: its games found again in the background once the database
    // has new games.
    struct RuleState {
        std::filesystem::path folder;
        uint32_t id    = 0;
        uint64_t games = 0;  // what it was found for: the database's games, and those whose themes it kept
    };
    Job<std::vector<study::GameId>, RuleState> themes_rule_job_{jobs_};
    bool themes_rule_menu_ = false;
    // Ctrl+T: the chosen games (or the Board's game) filed in a theme of the user's chosen by typing.
    struct FileTheme {
        std::filesystem::path folder;
        std::vector<study::GameId> ids;
        std::array<char, 96> text{};
        int row     = 0;
        bool focus  = true;
        bool opened = false;
    };
    std::optional<FileTheme> file_theme_;
    bool db_file_theme_asked_ = false;  // Ctrl+K asked it
    void drawThemesTab(std::size_t index);
    void drawThemesTree(std::size_t index, const study::Snapshot& snapshot);
    void drawThemeChosen(std::size_t index, const std::shared_ptr<const study::Snapshot>& snapshot);
    void drawThemesRun(std::size_t index, const study::Snapshot& snapshot);
    void pollThemes();
    // The themes of a database found in the background (the run started, or queued after the one going on).
    void findThemes(std::size_t index);
    // The database's games' themes as the list shows them: the run's while it goes, else those kept that still hold.
    [[nodiscard]] const ThemesShown* themesShown(const std::filesystem::path& folder) const;
    // The user's themes of the database shown, by id (sorted): what the search's criterion names.
    [[nodiscard]] std::vector<uint32_t> ownThemeIds() const;
    // The user's tree changed in one commit, what Ctrl+Z puts back kept; false when it could not be (said).
    bool changeOwnThemes(std::size_t index, const std::function<bool(study::OwnThemes&)>& change, std::string what);
    void undoOwnThemes();
    void openFileTheme(std::size_t index, std::vector<study::GameId> ids);
    bool drawFileTheme();  // true the frame it took Enter or Escape: the page then leaves them alone
    // The ECO codes and opening names filled in (#162, Maintenance › What the games say): the games without them
    // counted and named in the background, then written into their headers by startListEdit (a version kept before,
    // Ctrl+Z).
    struct EcoState : study::JobProgress {
        std::filesystem::path folder;
        uint64_t generation = 0;
    };
    Job<study::EcoPlan, EcoState> care_eco_job_{jobs_};
    struct EcoShown {
        std::filesystem::path folder;
        uint64_t generation = 0;
        study::EcoPlan plan;
    };
    std::optional<EcoShown> care_eco_;
    bool care_eco_open_ = false;
    void drawCareEco(std::size_t index);
    // A database's texts (#163, mockup M32, Texts; view_database_texts.cpp): kept in its folder (study/db_texts.hpp),
    // listed on its card, read and edited in place of the page (Esc back), the introduction folded above its list.
    struct TextsShown {  // the chosen database's, read again when it changes or one is saved
        std::filesystem::path folder;
        study::DbTexts texts;
        std::vector<std::string> bodies;  // by text
    };
    std::optional<TextsShown> db_texts_;
    int db_text_row_ = -1;  // the text chosen on the card (↑ ↓): Enter reads it; -1 none, Enter opens the list
    std::array<char, 128> db_text_find_{};  // words looked for across its texts
    std::string db_texts_said_;             // what the last gesture on them did, said a while on the card
    double db_texts_said_at_ = -100;
    // Where a link of a text leads: the database (the shelf's index) and the game; none found, "game removed".
    struct TextLinkTarget {
        int database     = -1;
        study::GameId id = 0;
    };
    struct TextReader {
        std::filesystem::path folder;
        std::string name;  // the database's
        std::string id, title, body;
        TextDoc doc;
        std::vector<std::optional<TextLinkTarget>> targets;  // by token, its games' places (none for the others)
        uint64_t targets_of = ~uint64_t{0};                  // the database's generation they were found at
        std::array<char, 128> find{};                        // Ctrl+F in the text
        bool finding = false, find_focus = false;
        int match = 0, matches = 0;  // the match shown (its block brought into view), and how many
        bool scroll_match = false;
    };
    std::optional<TextReader> db_reader_;
    struct TextEditor {
        std::filesystem::path folder;
        std::string name;    // the database's
        study::DbText text;  // its id, title and whether it is the introduction
        bool fresh = false;  // not saved yet
        std::string body, saved_body;
        std::array<char, 160> title{};
        std::string saved_title;
        bool saved_intro = false;
        std::string insert;   // put at the cursor at the next frame, the source then having the keys (undone by Ctrl+Z)
        int insert_kind = 0;  // 0 in the line, 1 on a line of its own, 2 at the line's start
        int cursor      = 0;  // the source's cursor, as last seen
        int restore     = -1;  // put back as the source takes the keys again
        bool focus      = true;
        bool leaving    = false;  // Esc with changes: asked in place
        bool deleting   = false;  // its deletion shown before
        std::string said;
        bool said_error = false;
        TextDoc preview;
        std::string preview_of;
    };
    std::optional<TextEditor> db_editor_;
    struct TextRemoved {  // what Ctrl+Z on the card puts back
        std::filesystem::path folder;
        study::DbText text;
        std::string body;
        std::size_t place = 0;
    };
    std::optional<TextRemoved> db_text_removed_;
    // The databases whose introduction the list no longer shows ("Do not show it again"), by folder, in the profile's
    // intro-hidden.json; the one unfolded ("Read more").
    std::set<std::string> intro_hidden_;
    bool intro_hidden_read_ = false;
    std::string intro_unfolded_;
    std::string intro_doc_of_;  // the introduction unfolded, read, and its links' games
    TextDoc intro_doc_;
    std::vector<std::optional<TextLinkTarget>> intro_targets_;
    // Ctrl+N on the Databases page is a new text of the database chosen, not a new game on the Board (#163).
    [[nodiscard]] bool textsTakeNew() const;
    std::map<std::string, std::pair<ImTextureID, ImVec2>> text_pictures_;  // the texts' pictures, by file
    TextsShown* databaseTexts(std::size_t index, bool again = false);
    [[nodiscard]] bool introHidden(const std::filesystem::path& folder);
    void setIntroHidden(const std::filesystem::path& folder, bool hidden);
    void drawDatabaseTexts(std::size_t index);
    void drawListIntroduction(std::size_t index);
    void openTextReader(std::size_t index, std::size_t text, const std::string& find = {});
    void openTextEditor(std::size_t index, std::optional<std::size_t> text);
    bool drawTextReader();  // false when none is shown
    bool drawTextEditor();
    // A text's blocks drawn `width` wide, its game links found in database `index`: a click follows a link or opens a
    // diagram on the Board. The words of `highlight` marked; `match_block`, when given, gets the first block of the
    // match `match` (its top, for scrolling) and the matches counted.
    void drawTextDoc(const TextDoc& doc, std::size_t index, const std::vector<std::optional<TextLinkTarget>>* targets,
                     float width, const std::vector<std::u32string>& highlight, int match = -1,
                     float* match_y = nullptr, int* matches = nullptr);
    [[nodiscard]] std::optional<TextLinkTarget> textLinkTarget(std::size_t index, const study::GameLink& link);
    void followTextGame(const TextLinkTarget& target, const study::GameLink& link);
    void openTextPosition(std::size_t index, const std::string& fen, const std::string& title);
    void openTextsExport(std::size_t index, std::optional<std::size_t> one, bool html, bool print = false);
    bool saveTextEditor();  // false and said when it could not be written
    ImTextureID textPicture(const std::filesystem::path& file, ImVec2& size);
    std::filesystem::path tree_database_request_;  // the database the Board's tree shows once drawn (a text's diagram)
    // The headers of many games edited (#159, M18, board 2), in the list's place: each kept, replaced or cleared, the
    // ratings from the table of names; the first games read for the preview.
    struct HeadersSheet {
        std::filesystem::path folder;
        std::vector<study::GameId> ids;
        std::string scope;
        struct Field {
            std::string tag;
            bool settable = true;
            int mode      = 0;  // 0 keep, 1 replace, 2 clear
            std::array<char, 128> value{};
        };
        std::vector<Field> fields{{"Event"},           {"Site"},   {"Round", false},
                                  {"Annotator"},       {"Source"}, {"WhiteTeam", false},
                                  {"BlackTeam", false}};
        int ratings = 0;  // 0 keep, 1 from the table of names, 2 clear
        study::RatingAt rating;
        std::string preview_of;
        std::size_t read = 0, changing = 0;
        std::vector<std::tuple<study::GameId, std::string, std::string, std::string>> preview;
    };
    std::optional<HeadersSheet> db_headers_;
    // Games of a database cleaned (#184, mockup M19, board 2): the chosen ones, the filter's or the whole database's;
    // what they hold counted in the background, the parts ticked taken out by startListEdit (Ctrl+Z).
    struct CleanSheet {
        std::filesystem::path folder;
        std::vector<study::GameId> chosen, filter;
        int scope         = 0;  // 0 the chosen games, 1 the filter, 2 the whole database
        int counted_scope = -1;
        int counted_plies = -1;  // the length of the cut they were counted with (#183)
    };
    std::optional<CleanSheet> db_clean_;
    struct CleanCountState : study::JobProgress {};
    Job<CleanCount, CleanCountState> db_clean_job_{jobs_};
    std::optional<CleanCount> db_clean_count_;
    void openCleanSheet(std::size_t index, std::vector<study::GameId> chosen);
    bool drawCleanSheet(std::size_t index);  // true while it is shown
    bool db_clean_asked_ = false;            // Ctrl+K asked it
    // Games of a database annotated with earlier games (#188, point 12), in the list's place: the chosen ones, the
    // filter's or the whole database's, with the Board's settings (Lichess aside); startListEdit() writes them.
    struct EarlierListSheet {
        std::filesystem::path folder;
        std::vector<study::GameId> chosen, filter;
        int scope = 0;  // 0 the chosen games, 1 the filter, 2 the whole database
    };
    std::optional<EarlierListSheet> db_earlier_;
    bool db_earlier_asked_ = false;  // Ctrl+K asked it
    // The chosen games merged into the Board's game, the one chosen compared with it (#189): Ctrl+K asked it.
    bool db_merge_asked_   = false;
    bool db_compare_asked_ = false;
    void mergeChosenGames(std::size_t index, const std::vector<study::GameId>& chosen);
    void compareChosenGame(std::size_t index, const std::vector<study::GameId>& chosen);
    void openEarlierListSheet(std::size_t index, std::vector<study::GameId> chosen);
    bool drawEarlierListSheet(std::size_t index);  // true while it is shown
    // An event's games prepared, then typed one after the other (#166, mockup M24, board 2; view_event_sheet.cpp):
    // the events made, kept in the profile (events.json) with their players, rounds and games' numbers; the sheet in
    // place of the list that makes them (or a Swiss's next round); the strip and the grid of rounds on the Board.
    struct EventRecord {
        std::filesystem::path folder;  // the database's
        std::string database;          // its name when it was made
        study::EventSpec spec;
        bool swiss = false;
        std::vector<study::EventRound> rounds;
        std::vector<std::vector<study::GameId>> ids;  // each round's games, by board
    };
    std::vector<EventRecord> events_;
    bool events_loaded_ = false;
    void loadEvents();
    void saveEvents() const;
    struct EventSheet {
        std::filesystem::path folder;
        std::optional<std::size_t> next_round_of;  // a Swiss's next round: the event's index in events_
        std::array<char, 128> event{}, site{}, date{}, time_control{};
        int interval = 2;  // 0 all on one day, 1 every day, 2 every week
        std::array<char, 4096> players{};
        bool swiss  = false;
        bool listed = false;      // a Swiss's round as the players are listed, else by Elo
        study::EventRound round;  // a Swiss's round, its boards changed by clicks
        std::string round_of;     // what it was made from: the players, the way
        int picked        = -1;   // a player clicked (board × 2 + side), swapped with the next one clicked
        int preview_round = 0;
        bool focus        = true;
        std::string suggest_base;  // the name being completed by Tab
    };
    std::optional<EventSheet> event_sheet_;
    void openEventSheet(std::optional<std::size_t> next_round_of = std::nullopt);
    bool drawEventSheet(std::size_t index);  // true while it is shown
    void createEventGames(std::size_t index);
    [[nodiscard]] std::vector<std::string> eventNameSuggestions(std::size_t index, std::string_view typed);
    // The event and the place in it of the Board's game (round, board), when it is one of an event's.
    struct EventPlace {
        std::size_t event = 0;
        std::size_t round = 0, board = 0;
    };
    [[nodiscard]] std::optional<EventPlace> boardEventPlace() const;
    // An event's game on the Board: its database's, under its number; the strip says where it is in the event.
    void openEventGame(std::size_t event, std::size_t round, std::size_t board);
    bool typeNextEventGame(std::size_t event, bool after_board);  // the first game without moves; false: none left
    void drawEventStrip();  // above the notation while an event's game is on the Board, its grid unfolded under it
    bool event_grid_open_ = false;
    void eventKeys();  // Ctrl+Enter, Ctrl+← Ctrl+→ while an event's game is on the Board
    void openHeadersSheet(std::size_t index, std::vector<study::GameId> ids, std::string scope);
    bool drawHeadersSheet(std::size_t index);  // true while it is shown
    int db_copy_asked_    = 0;      // Ctrl+K asked the copy menu: 1 to copy, 2 to move
    bool db_delete_asked_ = false;  // Ctrl+K asked the chosen games deleted
    // The Board's game put into the session's scratch database (#156, Ctrl+K).
    void boardToScratch();
    using SearchFields      = fcg::SearchFields;  // the panel's (search_fields.hpp)
    using KeptSearch        = fcg::KeptSearch;
    std::vector<KeptSearch> kept_searches_;
    bool keep_naming_ = false;  // the name of the search to keep being written
    std::array<char, 96> keep_name_{};
    int kept_renaming_ = -1;
    std::array<char, 96> kept_rename_{};
    void loadKeptSearches();
    void saveKeptSearches();
    [[nodiscard]] std::string keptSearchName(const SearchFields& fields) const;  // made of its criteria
    void applyKeptSearch(std::size_t index);
    SearchFields db_search_;
    enum SearchTab {
        TabHeaders,
        TabPosition,
        TabMaterial,
        TabPattern,
        TabRoute,
        TabStructure,
        TabCharacter,  // #168
        SearchTabs
    };
    int search_tab_    = 0;   // a SearchTab
    int search_select_ = -1;  // a tab to select at the next frame (Ctrl+PageDown, a command)
    int pattern_brush_ = 5;  // the man a click puts on the pattern: a white king
    // A search of the database in the background (study::Search): the games it found as it goes, all of them once it
    // is done; a search cancelled kept for its resumption.
    struct SearchJob {
        std::string of;  // what it searches: the database, its snapshot, the query; empty for nothing
        std::unique_ptr<study::Search> search;
        std::unique_ptr<study::Search> cancelled;  // the search cancelled, its parts kept for "Resume"
        double ms  = 0;  // how long it took
        bool ready = false;
        std::vector<study::GameId> ids;  // sorted: those found so far, all once ready
        std::shared_ptr<std::vector<study::SearchHit>> hits = std::make_shared<std::vector<study::SearchHit>>();
        std::size_t next_part                               = 0;  // the search's parts read into `hits`
        double read_at = 0;  // when they were last read (ImGui's time): a few times a second
        study::SearchStats stats;
        uint64_t searched = 0;      // games looked at, when cancelled
        bool broad_kept   = false;  // "Keep it as it is": the broad search no longer said
    };
    SearchJob db_position_job_, db_material_job_, db_pattern_job_, db_route_job_, db_structure_job_;
    // Batch 4 (#167, #168): the comments' words and what a game holds, the final material, the character.
    SearchJob db_text_job_, db_end_job_, db_character_job_;
    [[nodiscard]] std::optional<study::TextQuery> textQuery() const;
    [[nodiscard]] std::optional<study::SearchQuery> endQuery() const;
    [[nodiscard]] study::CharacterQuery characterQuery() const;
    [[nodiscard]] study::PlyRange searchRange(bool pattern) const;
    void drawHeadersMore(float label_w);
    void drawRangeRow(const char* id, std::array<char, 4>& from, std::array<char, 4>& to, bool& variations);
    void drawCharacterTab();
    // The searches made again when what they search changed: the position when the panel shows it or the filter has
    // it, the material and the pattern when they ask for something, the route once it has a move, the structure when
    // its tab shows or the filter has it. While the database is imported into, a search keeps the games of when it
    // started and is made again at the end.
    void pollSearches(const std::shared_ptr<const study::Snapshot>& snapshot, const std::string& folder);
    // A search started at the lowest priority (its threads in the background), resuming `resume` when given.
    [[nodiscard]] static std::unique_ptr<study::Search> startSearch(std::shared_ptr<const study::Snapshot> snapshot,
                                                                    study::SearchQuery query,
                                                                    const study::Search* resume = nullptr);
    [[nodiscard]] std::optional<study::MaterialQuery> materialQuery() const;
    [[nodiscard]] std::optional<study::PatternQuery> patternQuery() const;
    // The advanced searches (#89, mockup M13, board 2; view_search_advanced.cpp).
    [[nodiscard]] std::optional<study::SearchQuery> languageQuery() const;        // the language's, beyond the men
    [[nodiscard]] std::optional<study::ManoeuvreQuery> routeQuery();
    [[nodiscard]] std::optional<study::StructureQuery> structureQuery() const;
    void patternChanged();    // the builder or the small board changed it: the text written again
    void drawPatternTab();    // the men on squares (preview 1), the builder, the line, the presets, the text
    void drawRouteTab();      // a man and its route clicked on the board
    void drawStructureTab();  // the pawns, exactly or near
    // A search's state below its tab: its progress and Cancel, its games and time, the broad search, the search
    // cancelled and its resumption, no game, the import going on.
    void drawSearchState(SearchJob& job, const char* nothing, const char* how);
    void drawFoundGame(const SearchJob& job, float size);  // one of the games found, at the position found
    void applyPatternPreset(std::size_t index, bool open_panel = true);
    [[nodiscard]] static const char* presetName(std::string_view key);
    void searchThisManoeuvre();  // Ctrl+K on the Board page: the man under the mouse and its moves in the game
    void searchThisStructure();  // Ctrl+K on the Board page: the games at its pawn structure
    void openSearchOn(int tab);  // the Databases page, the list of the database chosen (or the board's), its panel
    [[nodiscard]] const SearchJob* foundJob() const;    // the search whose positions the list shows: the most precise
    std::string pattern_text_;                          // the text under the builder, as typed
    std::optional<study::PatternError> pattern_error_;  // why it does not read; the builder keeps the last that did
    bool pattern_text_open_   = false;                  // Alt+T
    bool pattern_text_active_ = false;                  // typed in: Esc leaves the text, not the panel
    double pattern_typed_at_  = 0;                      // when it was last typed in, not read yet
    int pattern_gap_          = 3;                      // "within N plies"
    bool step_by_board_       = false;                  // the next step played on the small board
    int step_from_            = -1;                     // its first click
    bool route_editing_       = true;                   // clicks on the Manoeuvre tab's board set the route
    bool structure_editing_   = false;                  // clicks on the Structure tab's board set its pawns
    std::optional<chess::Square> board_hover_;          // the Board page's square under the mouse, this frame
    std::optional<chess::Square> palette_square_;       // that square when Ctrl+K was pressed
    // The list's "Found at": each game's move at the position found, by the search it was found by.
    std::map<study::GameId, std::string> found_moves_;
    std::string found_moves_of_;
    [[nodiscard]] std::string foundMove(const std::shared_ptr<const study::Snapshot>& snapshot, study::GameId id,
                                        uint32_t ply);
    void drawOpeningsPage();  // the repertoires (the tournament's Openings tab is drawOpenings)
    // The repertoires (repertoires.hpp): the star of the Board page's tree, the Openings page (view_openings.cpp).
    RepertoireShelf& repertoires();
    std::unique_ptr<RepertoireShelf> repertoires_;
    struct StarUndo {
        std::size_t index = 0;
        GameTree lines;
        std::string said;
        double at  = 0;
        bool added = false;  // the move added rather than taken out: Train from here offered beside (#180)
    };
    std::optional<StarUndo> star_undo_;  // the last star's change, undone by its toast
    struct CoverageJob {
        std::string of;
        std::future<study::Coverage> done;
        // The databases it is measured on, by the shelf's index, and the one whose tree it was reading
        // (study::treeMoves()): the database a damaged tree is (#149).
        std::vector<std::size_t> databases;
        std::shared_ptr<std::size_t> reading = std::make_shared<std::size_t>(SIZE_MAX);
    };
    std::optional<CoverageJob> coverage_job_;
    std::optional<study::Coverage> coverage_;
    std::string coverage_of_;
    StoreFailure coverage_error_;  // why the coverage of coverage_of_ could not be measured, with the store's code
    int coverage_database_ = -1;   // the database whose tree could not be read, by the shelf's index; -1: not known
    int coverage_depth_ = 0;  // 0 the ends of the lines, 1 move 10, 2 move 15
    std::set<std::filesystem::path> coverage_left_;  // the databases the coverage is not measured on (folders)
    std::array<char, 64> rep_name_{};
    int rep_side_ = 0;  // the new repertoire's colour: 0 White, 1 Black
    // A new repertoire (#177, mockup M23, board 3; view_new_repertoire.cpp, study/repertoire_make.hpp): a sheet in the
    // Openings page's place, four ways: proposed from the databases (a side, a style, a depth, the trees and Lichess's
    // masters when the account is linked), read from the user's games (their databases, Settings › Your names), a
    // starter one (six, embedded), or empty. Enter makes it, Escape goes back, Ctrl+Z on the page undoes it.
    struct NewRepertoire {
        bool open = false;
        int way   = 0;  // 0 proposed, 1 read from the user's games, 2 a starter one, 3 empty
        std::array<char, 64> name{};
        std::string name_of;  // the name proposed for what the sheet shows: replaced while the user has not typed one
        bool focus_name = false;
        int opened      = 0;  // the frame it was opened at: the Enter that chose it in Ctrl+K makes nothing
        // Proposed.
        int side = 0, style = 2, from = 0;  // White; RepertoireStyle::Main; the style's choice of first moves
        int last_move = 8, least_games = 200;
        bool masters = false;  // Lichess's masters too
        std::string asked;     // what the proposal shown or being made is for
        std::optional<study::Proposal> proposal;
        std::string masters_said;  // why the masters' games were left out of some positions
        // Read from the user's games.
        int own_side = 1, own_last_move = 8, own_least = 5;
        std::set<std::filesystem::path> own_left;  // the databases not read (folders)
        std::string own_counted_of, own_counting;  // what the counts are of, and what is being counted
        std::vector<std::pair<std::size_t, study::OwnGames>> own_counts;  // by the shelf's index
        std::string own_asked;
        std::optional<study::OwnRepertoire> own;
        // A starter one.
        int starter = 0;
        // Made: the file of the repertoire made, Ctrl+Z on the page takes it away; what was said.
        std::filesystem::path made;
        std::string said;
        double said_at = -100;
    };
    NewRepertoire new_rep_;
    // The Lichess masters' moves asked for proposals this session, by position (FEN); `paused` once Lichess refused one
    // (a pause asked, no answer): the rest of that proposal goes without them.
    struct MastersCache {
        std::mutex mutex;
        std::map<std::string, std::vector<study::ExtraMove>> moves;
    };
    std::shared_ptr<MastersCache> masters_cache_ = std::make_shared<MastersCache>();
    struct ProposalProgress {
        std::atomic<uint64_t> asked{0};
        std::atomic<uint64_t> masters_asked{0};
        std::atomic<bool> masters_failed{false};
        lichess::Failure masters_error;  // the task's, read once it ended
    };
    Job<study::Proposal, ProposalProgress> rep_proposal_job_{jobs_};
    Job<study::OwnRepertoire, study::JobProgress> rep_own_job_{jobs_};
    Job<std::vector<std::pair<std::size_t, study::OwnGames>>> rep_own_count_job_{jobs_};
    void openNewRepertoire(int way = -1);  // the sheet, on the Openings page; a way chosen (-1: as it was)
    void drawNewRepertoire();
    void drawNewProposed(bool wide);
    void drawNewOwn(bool wide);
    void drawNewStarter();
    void drawNewEmpty();
    // Its name, proposed until the user types one, and the button that makes it (Enter in the field too).
    void drawNewName(const std::string& proposed, const char* button, bool can, bool& make);
    void pollNewRepertoire();  // each frame the sheet is shown: its jobs, started again when what they are for changed
    void makeNewRepertoire();  // Enter, "Create it": the way shown's repertoire made and shown on the page
    void undoNewRepertoire();  // Ctrl+Z: the repertoire made taken away, its file deleted
    void repertoireRemoved(std::size_t index);  // the undos that name repertoires by their index, moved or dropped
    // The chosen repertoire's tabs (#180, mockup M23, board 4): its tree, its coverage, its training.
    enum class RepertoireTab { Tree, Coverage, Training, Lines };
    RepertoireTab rep_tab_ = RepertoireTab::Tree;
    int rep_tab_shown_     = -1;  // the tab bar's, to select the one asked for (Ctrl+K, Ctrl+Page Down)
    void drawRepertoireCoverage(std::size_t index);  // the coverage of the databases' games, its gaps
    // The repertoire's tree (#180; view_repertoire_tree.cpp, study/repertoire_tree.hpp): its lines as rows, ← → fold
    // and unfold a branch, ↑ ↓ choose, Enter shows it on the Board, I (or the row's star) marks the user's move
    // important, written as [%imp] in its PGN (Ctrl+Z takes it back); Train from here beside it: this variation N
    // times, the whole branch once, its important moves first, started as a session of the repertoire's training.
    struct RepertoireTree {
        std::filesystem::path file;  // the repertoire the rows are of
        uint64_t revision = UINT64_MAX;
        std::vector<study::RepertoireRow> rows;
        std::vector<study::RowTraining> training;   // each row's positions due and new
        std::string training_of;                    // what they were counted for (the revision, the minute)
        std::set<std::vector<std::string>> folded;  // the rows folded, by their line
        std::vector<std::string> chosen;            // the row chosen, by its line
        std::size_t row  = 0;                       // its place among the rows
        std::size_t from = 0;  // from its move `from` on (a position of the Board's inside it); 0: its start
        bool scroll      = false;
        // Train from here: the way (study::DrillWay), a variation's times; the panel has the keys (Enter starts)
        // rather than the tree.
        int way         = 0;
        int times       = 5;
        bool panel_keys = false;
        int keys_from = -10;  // the frame a command gave the panel the keys at: the Enter that chose it starts nothing
        // The last mark, which Ctrl+Z takes back: the repertoire's lines before it.
        std::optional<std::pair<std::size_t, GameTree>> undo;
        std::string said;
        double said_at = -100;
    };
    RepertoireTree rep_tree_;
    // The rows of the repertoire `index`, made again when its lines changed; the row chosen found again among them.
    const std::vector<study::RepertoireRow>& repertoireRows(std::size_t index);
    void drawRepertoireTree(std::size_t index, bool panel);  // the Tree tab, Train from here beside it when `panel`
    void drawTrainFromHere(std::size_t index, bool keys);    // the panel; its keys when `keys`
    void drawRepertoireTraining(std::size_t index);          // the Training tab: the Train card, Train from here
    void chooseRepertoireRow(std::size_t row, std::size_t from = 0);
    // The chosen row's move of the user's marked important, or no longer; said, Ctrl+Z taking it back.
    void markRepertoireRow(std::size_t index);
    void undoRepertoireMark();
    // Train from here's exercise of the chosen row, from its move `from` on; started on the Board.
    [[nodiscard]] study::Drill repertoireDrill(std::size_t index);
    void startTrainFromHere(std::size_t index);
    // The Board's position in a repertoire (#180): the active one's, else the first of another that has it; the
    // repertoire and the position. None when no repertoire has it, or the Board's game starts elsewhere.
    [[nodiscard]] std::optional<std::pair<std::size_t, uint64_t>> boardRepertoirePosition();
    // Ctrl+K "Train the line from here": the Openings page, the repertoire's tree at the Board's position, Train from
    // here with `way` chosen and the keys (Enter starts). False when no repertoire has the position.
    bool trainFromBoard(int way);
    // The same from a position of the repertoire `index` (the Board's, a --focus word's): its tree at the row that
    // shows it first; Train from here with the keys when `way` is given.
    bool showRepertoireTreeAt(std::size_t index, uint64_t key, std::optional<int> way);
    // The Board's last move, when it is the user's in the active repertoire: the position it is played from, its SAN,
    // whether it is marked important.
    struct BoardRepertoireMove {
        std::size_t repertoire = 0;
        uint64_t from          = 0;
        std::string san;
        bool important = false;
    };
    [[nodiscard]] std::optional<BoardRepertoireMove> boardRepertoireMove();
    // The Board page's line to a position: from the start (the repertoires' start), none when it starts elsewhere.
    [[nodiscard]] std::optional<std::vector<chess::Move>> boardPath() const;
    // A line of moves from the start (SAN) shown on the board, at its end, the tree beside it.
    void showLineOnBoard(const std::vector<std::string>& line, const std::string& title);

    // A game into a repertoire in one gesture (#178, mockup M23, board 5; view_to_repertoire.cpp,
    // study/repertoire_games.hpp): Alt+R on the Board page opens a panel above its tabs: the repertoire it goes in (the
    // active one, or another), up to which move (− and +; at first the move where the game leaves the databases'
    // theory), and what it adds. Enter adds it, the side's moves the user's, the opponent's prepared replies; a move of
    // the user's that differs stays, and the panel says so. Ctrl+Z (or Undo) takes it back while the panel shows;
    // Escape closes it. Also a notation move's right button ("To the repertoire up to here") and Ctrl+K.
    struct ToRepertoire {
        bool open  = false;
        int opened = -10;               // the frame it was opened at: the Enter that chose it in Ctrl+K adds nothing
        std::vector<chess::Move> game;  // the line shown, from the standard start
        std::vector<std::string> sans;
        std::string title;      // "Kowalski – Haddad"; empty for a game without its players
        int repertoire   = -1;  // the shelf's index; NEW_WHITE, NEW_BLACK: one made for that side
        std::size_t upto = 0;
        bool upto_chosen = false;  // by the user (− +, a move's right button): the theory's end does not move it
        std::optional<std::size_t> theory;  // the index of the move that leaves the theory, once measured
        bool theory_known = false;
        std::string theory_of;    // the trees and the game it was measured for
        std::string theory_said;  // the databases it read
        std::string plan_of;      // what the plan is of: the repertoire, its revision, the moves
        study::Addition plan;
        // The last addition: the repertoire's lines before it, which Ctrl+Z puts back while the panel shows; the
        // repertoire taken away when it was made for it.
        struct Undo {
            std::size_t index = 0;
            GameTree lines;
            bool made = false;
        };
        std::optional<Undo> undo;
        std::string said;
    };
    static constexpr int NEW_WHITE = -2, NEW_BLACK = -3;
    ToRepertoire to_rep_;
    bool to_rep_open_asked_ = false;  // a focus word's: the panel opened once the game is on the board
    Job<std::optional<std::size_t>> to_rep_theory_job_{jobs_};
    // The panel for the line the Board shows: up to its first `upto` moves (a move's right button), else up to where
    // it leaves theory.
    void openToRepertoire(std::optional<std::size_t> upto = std::nullopt);
    void drawToRepertoire();                                              // the panel, above the Board column's tabs
    void addToRepertoire();                                               // Enter, "Add"
    void undoToRepertoire();                                              // Ctrl+Z, "Undo"
    [[nodiscard]] bool toRepertoireKeys() const { return to_rep_.open; }  // the panel has Enter and Escape

    // In your lines (#178, mockup M23, board 5; view_in_your_lines.cpp): the Openings page's fourth tab, for the active
    // repertoire: the games arrived since the user's last visit (repertoire_watch.hpp) that passed through its lines,
    // by the line they leave it in, and where they leave it (a gap in orange, prepared, to the end of the lines). Its
    // sources as chips: each database with new games (an import, the user's Lichess games, a round kept in
    // "Broadcasts"), and Live, the followed rounds' games. Measured in the background whenever a database grew and no
    // import runs, and at each visit; without any network.
    struct LinesSourceInfo {
        std::filesystem::path folder;
        std::string name;
        std::time_t changed = 0;
        uint64_t from = 0, games = 0;  // its new games, by their numbers
    };
    struct LinesResult {
        std::string of;
        std::filesystem::path repertoire;
        std::vector<LinesSourceInfo> sources;
        study::LinesMeasure measure;
        double ms = 0;
    };
    Job<LinesResult, study::JobProgress> lines_job_{jobs_};
    std::string lines_job_of_;
    std::string lines_cancelled_;  // what the measure cancelled was of: not started again by itself
    std::optional<LinesResult> lines_;
    struct LinesVisit {
        bool on       = false;
        double since  = 0;
        int frame     = -10;    // the frame the tab was drawn last
        bool previous = false;  // the last ones again: the games since the visit before
    };
    LinesVisit lines_visit_;
    std::optional<LinesSeen> lines_seen_;
    double lines_checked_ = -100;  // when the databases were last looked at for new games
    int lines_source_     = 0;     // the chip: 0 all, then each source, then Live
    // The followed rounds' games along the active repertoire's lines: the Live source.
    struct LiveLine {
        std::string round;       // its followed round's key
        std::string round_name;  // "Round 4"
        std::string white, black;
        uint64_t version = 0;
        std::vector<chess::Move> moves;
        study::Passage passage;
    };
    std::map<std::string, LiveLine> live_lines_;  // by the game's address
    std::filesystem::path live_lines_of_;         // the repertoire they are measured on, and its revision
    uint64_t live_lines_revision_ = UINT64_MAX;
    std::map<std::string, uint64_t> live_round_changes_;  // each followed round's changes looked at
    uint64_t live_lines_changes_ = 0;                     // grows when a passage changes
    std::vector<std::string> live_order_;                 // the Live games' addresses, by their GameRef id
    std::vector<study::LineGroup> lines_live_groups_, lines_all_groups_;  // Live's, and All with Live
    std::string lines_groups_of_;
    void pollRepertoireGames();  // each frame: the measure, the live games, the followed positions
    // The databases' new games measured for the active repertoire when what they are changed; now when `visit`.
    void startLinesMeasure(bool visit);
    void endLinesVisit();
    void drawYourLines(std::size_t index);  // the tab
    // The games of a line in the list of the database holding most of them; Live's in the broadcast mosaic.
    void openLineGames(const study::LineGroup& group);
    // A position followed (#178): the Tree tab's bell, Ctrl+K "Follow this position", or every position of a
    // repertoire; a notice at the window's corner when a game of a followed round reaches one, or leaves a followed
    // repertoire's lines, with "See it"; the mosaic marks the game. During one of the user's live games on Lichess,
    // the notices wait (fair play), and those of a position of the user's game in progress are dropped.
    std::optional<FollowedPositions> followed_;
    FollowedPositions& followed();
    void saveFollowed();
    std::unique_ptr<study::PositionWatch> follow_watch_;  // the positions followed, made again when they change
    struct FollowedRepertoire {
        uint64_t revision = 0;
        std::unique_ptr<study::PositionWatch> watch;
    };
    std::map<std::string, FollowedRepertoire> follow_reps_;  // the repertoires followed whole, by name
    struct FollowNotice {
        std::string url, round;  // the game, its followed round's key
        std::string text, detail;
        std::vector<std::string> line;  // to the position it is about
    };
    std::vector<FollowNotice> follow_notices_;          // waiting, the oldest first
    std::map<std::string, std::string> follow_marked_;  // the games marked in the mosaic: what they did
    [[nodiscard]] std::optional<std::vector<std::string>> boardLine() const;  // the Board's line, in SAN
    [[nodiscard]] bool boardFollowed();                                       // the Board's position followed
    void toggleFollowBoard();
    void followRepertoire(const std::string& name, bool on);
    void drawFollowBell();    // in the Tree tab's line of the summary
    void drawFollowNotice();  // at the window's corner, wherever the user is

    // The Training page (#80, mockup M12, boards 1 to 3): a module of its own (training_page.hpp, #107), made by
    // initChessModules() with the kinds of training below, which plug into it (training_kind.hpp): its parts, the day's
    // review across the kinds, its lines on the Home page, the page offered once, the training's settings
    // (training.json), why a session cannot start now, its palette commands and --focus words; it answers
    // context::Training, and holds which session holds the Board. Declared before the kinds, gone after them. Its
    // hooks in fastchess-gui's pages, which do not include its header: the page (view_shell.cpp), the guide's section
    // of the part shown (view_palette.cpp).
    std::unique_ptr<TrainingPage> training_;
    void drawTraining();
    [[nodiscard]] const char* trainingGuideTopic() const;

    // The repertoires' training (#76, mockup M11, board 1): a module of its own (repertoire_training_page.hpp, #107),
    // made by initChessModules(): each repertoire's cards and memories counted for the day, the Openings page's
    // training card, a session on the Board page (a training session, below), the day's review of the positions due,
    // the Home page's line, Ctrl+K. The Openings page reaches it directly, the Training page as a kind of training.
    std::unique_ptr<RepertoireTrainingPage> rep_training_;

    // Puzzles (#80, mockup M12, board 1): a module of its own (puzzles_page.hpp, #107), made by initChessModules():
    // Lichess's database offline, the batch online, the user's puzzles and their results by theme, the Training page's
    // Puzzles part, a series on the Board page (a training session, below). The Training page reaches it as a kind of
    // training, the endgames' mates through context::Puzzles.
    std::unique_ptr<PuzzlesPage> puzzles_;
    std::unique_ptr<CollectionsPage> collections_;  // its collections are the puzzles' (#128): gone first
    std::unique_ptr<AnalysisProjectsPage> analysis_projects_;  // #200
    // Queues of games left to the engines for a night (#199, mockup M22, board 3; view_game_queue.cpp): kept in the
    // profile, one more kind of analysis project; each game's review on threads of its own, a few games at once.
    std::unique_ptr<GameQueues> game_queues_;
    struct QueueRun {
        std::string queue;
        std::string folder, pgn;  // the game it reviews, as its queue holds it
        uint32_t id = 0;
        ReplayGame game;
        std::unique_ptr<ReviewRunner> runner;
        ReviewRunner::State state;
        uint64_t version = 0;
    };
    std::vector<QueueRun> queue_runs_;
    // A position judged by fast games (#201, view_fast_games.cpp), in place of the Board's tabs.
    std::unique_ptr<FastGames> fast_games_;
    bool fast_open_ = false;
    std::string fast_engine_;  // the engine against itself; empty: the analysis's first
    int fast_count_ = 2;       // 100 games
    int fast_time_  = 1;       // 1 s + 0.1 s
    // Mates and problems solved (#203, view_problems.cpp), in place of the Board's tabs too.
    struct ProblemResult {
        std::optional<study::DirectMate> direct;
        std::optional<study::LineSolutions> lines;
        bool cancelled = false;
    };
    struct ProblemJob {
        study::Stipulation stipulation;
        chess::Board board;
        std::shared_ptr<study::SolveProgress> progress;
        std::future<ProblemResult> result;
        double started = 0;
    };
    struct ProblemDone {
        study::Stipulation stipulation;
        chess::Board board;
        ProblemResult result;
        uint64_t nodes = 0;
        double seconds = 0;
    };
    std::optional<ProblemJob> problem_job_;
    std::optional<ProblemDone> problem_done_;
    bool problem_open_        = false;
    std::string problem_text_ = "#2";
    void openProblems();
    void solveProblem();
    void writeProblem();
    void drawProblemsPanel();
    void openFastGames();
    void startFastGames();
    void drawFastGamesPanel();
    std::string queue_preview_said_;
    [[nodiscard]] GameQueues& gameQueues();
    void queueGames(std::string name, std::vector<QueueGame> games);  // a new queue, shown, to be started
    void queueListGames();                                            // the list's chosen games, else its filter
    void queueBoardGame();  // the Board's game, added to the last queue not done
    void pollGameQueues();
    void writeQueueGames(GameQueue& q);  // its games reviewed, into their database
    [[nodiscard]] std::vector<GameQueueEntry> gameQueueEntries();
    void drawGameQueue(const std::string& id);
    [[nodiscard]] std::pair<int, int> queueCores() const;  // games at once, engine processes each
    // Novelties looked for along a line (#179, mockup M23, board 6; view_novelties.cpp, novelty_searches.hpp,
    // study/novelties.hpp): one more kind of analysis project, listed beside the projects and the queues. Its sheet in
    // the Analysis projects page's place (the Board's line, or a repertoire's branch: the side's positions, the
    // engine, the sources of the games, the time); then each position's candidates, On the Board, To the repertoire
    // as a variation (Ctrl+Z takes it back), Deepen. Its thread reads the program through copies made in
    // pollNovelties(): the library's engines, the databases' trees, Lichess's token (novelties_ comes after them: its
    // thread ends before they go).
    struct NoveltySheet {
        NoveltySearch search;  // its positions made again from what follows when the choices change
        chess::Board start;
        std::vector<chess::Move> line;      // the Board's line, to its position shown
        std::optional<std::size_t> branch;  // the repertoire of a branch, its row and the row's move below
        std::size_t row = 0, from = 0;
        bool board_side = true;  // the side chosen (a line's), else the repertoire's
        int opened_at   = 0;     // the frame it opened at: the Enter that chose the command starts nothing
        std::string error;
    };
    std::optional<NoveltySheet> novelty_sheet_;
    // What the page shows of a search, made again when it changes: a card for each position.
    struct NoveltyRow {
        std::string uci, san, eval, games, games_tip, note, deeper;
        bool in_window = false, waiting_deeper = false;
    };
    struct NoveltyCard {
        std::size_t position = 0;
        std::string title, main;
        std::string line;  // the moves from the start to it, its title's tooltip
        NoveltyPosition::State state = NoveltyPosition::State::Waiting;
        std::string error;
        std::vector<NoveltyRow> rows;
    };
    struct NoveltyShown {
        std::string id;
        uint64_t version = 0;
        NoveltySearch search;
        NoveltyCounts counts;
        double left = 0;
        std::vector<NoveltyCard> cards;
        std::size_t pick_position = SIZE_MAX;  // the candidate chosen: its position, its move
        std::string pick_uci;
        bool scroll = false;
        // The last candidate put into a repertoire, which Ctrl+Z takes back: the repertoire's lines before, or it made.
        struct Undo {
            std::size_t index = 0;
            GameTree lines;
            bool made = false;
        };
        std::optional<Undo> undo;
        std::string said;
        double said_at = -100;
    };
    NoveltyShown novelty_shown_;
    std::vector<GameQueueEntry> novelty_entries_;  // the list's, made again when the searches change
    std::vector<float> novelty_progress_;          // each one's share of its positions searched
    uint64_t novelty_entries_of_ = 0;
    // What the searches' thread reads of the program, copied every few seconds.
    std::mutex novelty_mutex_;
    std::vector<EngineEntry> novelty_engines_;
    study::MovesAt novelty_games_;
    std::string novelty_token_;
    std::atomic<bool> novelty_linked_{false};
    double novelty_copied_at_  = -100;
    std::size_t novelty_trees_ = 0;  // the databases with an opening tree, as last counted
    std::unique_ptr<NoveltySearches> novelties_;
    [[nodiscard]] NoveltySearches& novelties();
    void pollNovelties();
    [[nodiscard]] std::vector<GameQueueEntry> noveltyEntries();
    [[nodiscard]] int noveltyThreads() const { return novelties_ ? novelties_->threadsUsed() : 0; }
    void openNoveltiesFromBoard();                    // the sheet, from the Board's line to its position shown
    bool openNoveltiesFromBranch(std::size_t index);  // the sheet, from the row chosen in the repertoire's tree
    void makeNoveltyPositions();                      // the sheet's positions, from its choices
    bool drawNoveltySheet();                          // the sheet, in the page's place; false when none is open
    void drawNoveltySearch(const std::string& id);    // a search, in the page's middle
    void drawNoveltySettings(const NoveltySearch& s, bool sheet);
    void drawNoveltyCandidates(const std::string& id, float height);
    void refreshNoveltyShown(const std::string& id);
    void noveltyOnBoard();       // the candidate chosen, on the Board
    void noveltyToRepertoire();  // as a variation
    void undoNoveltyToRepertoire();
    void deepenNovelty();
    void drawNoveltiesHome();  // the running searches, in the Home page's In progress

    // Your mistakes as exercises and guessing the moves (#81, mockup M12, board 2), each a module of its own
    // (mistakes_page.hpp, guess_page.hpp, #107), made by initChessModules(): the exercises the user's reviewed games
    // give, looked for in the background, their games without a review reviewed in the background, the Training page's
    // part "My mistakes", a session of exercises on the Board page; a game guessed on the Board page, the part "Guess
    // the moves". The Training page reaches them as kinds of training; the endgames of the user's games, a guided
    // visit's card (#94) and the Play page's games directly.
    std::unique_ptr<MistakesPage> mistakes_;
    std::unique_ptr<GuessPage> guessing_;
    // The courses (#130, courses_page.hpp): annotated games asking "What would you play?" on the Board, the endgame
    // lessons, the Training page's part "Courses"; the Endgames part, the Board's palette and a database's games reach
    // them directly.
    std::unique_ptr<CoursesPage> courses_;
    // Calculation (#211, calculation_page.hpp): candidate moves, then whole lines typed without moving the pieces,
    // checked by the analysis engine; the Training page's part "Calculation", right after the puzzles.
    std::unique_ptr<CalculationPage> calculation_;
    // The achievements (#213, achievements_page.hpp): eleven milestones counted from the training's records in the
    // background; the Training page's part "Achievements", last, its card under the Today part's, Home's line the day
    // a level is earned.
    std::unique_ptr<AchievementsPage> achievements_;
    // The positions played with a goal that come back in the day's review (#208, played_positions.hpp), and the Today
    // part's card "Play a position"; the game against an engine makes and grades their cards.
    std::unique_ptr<PlayedPositionsPage> played_;

    // The training sessions on the Board page (board_session.hpp, #107): one at a time holds the Board, whatever its
    // kind, and App's hooks in fastchess-gui's Board page (view_board.cpp) and the guide's section of the page ask it.
    // Each kind is a module of its own and its own session (the repertoires' training, the puzzles', the mistakes', a
    // game guessed, an endgame, a vision exercise), which takes the Board through context::SessionBoard
    // (app_context.hpp); the Training page knows which holds it.
    [[nodiscard]] BoardSession* boardSession() const;  // the session that holds the Board; none when none does
    // Its hooks: the Board page drawn by it (false when no session holds the Board); a move played or typed, its answer
    // (false when no session took it); another game on the Board, the session left there; the guide's section of its
    // page (none when no session holds the Board); a question asked: the tree, the engines, the notes hidden. A guided
    // visit (#94) ends when a session takes the Board, and does not start while one holds it (#137).
    bool drawBoardSession();
    bool boardSessionMove(chess::Move move);
    void leaveBoardSession();
    [[nodiscard]] const char* sessionGuideTopic() const;
    [[nodiscard]] bool trainingHidesAids() const;

    // The user's names (Settings › Your names, their Lichess and chess.com accounts', #81, #235; view_names.cpp): a
    // game where one of them plays is the user's (the mistakes' exercises, a player's dossier, an opening report, the
    // Play page).
    std::vector<std::string> player_names_;  // settings.json "player_names"
    std::array<char, 96> player_name_input_{};
    std::vector<std::string> chesscom_names_;  // settings.json "chesscom_names": their accounts there
    std::array<char, 64> chesscom_mine_input_{};
    [[nodiscard]] UserNames userNames() const;  // the user's, with their accounts'
    [[nodiscard]] bool chesscomMine(const std::string& player) const;
    void setChesscomMine(const std::string& player, bool mine);  // "It is me", in the sheet and in Settings
    // Their ratings on the Home page (#237, mockup M38; view_chesscom_home.cpp): one account's at a time, asked of
    // chess.com from the user's first click on, when the page shows and what was read is ten minutes old; their curves
    // from the account's games in the user's databases.
    std::string chesscom_shown_;  // settings.json "chesscom_ratings": the account shown; empty before the first click
    std::optional<chesscom::Stats> chesscom_stats_;
    NetFailure chesscom_stats_failure_;  // why the last request gave nothing
    std::future<chesscom::StatsAnswer> chesscom_stats_job_;
    std::string chesscom_stats_of_;  // the account asked for, or whose kept copy was read
    std::chrono::steady_clock::time_point chesscom_stats_asked_{};
    bool chesscom_stats_again_ = false;  // a game ended: asked for again at once
    int chesscom_speed_        = 1;      // the speed whose figures show: blitz
    std::optional<chesscom::RatingCurves> chesscom_curves_;
    std::future<chesscom::RatingCurves> chesscom_curves_job_;
    std::string chesscom_curves_of_;  // the account, the database, its generation and the bests they were read for
    void pollChesscomStats();
    [[nodiscard]] int chesscomBase(const std::string& player);  // the database of their games, -1 without
    void drawChesscomHomeCard();
    void drawChesscomRatings(const std::string& player);
    void drawChesscomFigures(const std::string& player);
    void setPlayerNames(std::vector<std::string> names);
    void drawPlayerNames(const char* id);  // the names as chips, a field that adds one (Settings, the Training page)

    // The Syzygy tables of the disk (#82; view_disk_tables.cpp): the setup's folders (Settings, the tournaments'), with
    // the profile's own once it holds tables (the download); the most pieces they cover, read off the interface's
    // thread. The Board's Endgames tab, its questions, a tournament's endgame check and the endgames
    // (context::DiskTables) probe them.
    [[nodiscard]] std::string endgameTablesPaths();
    [[nodiscard]] int diskTablesPieces();
    std::string disk_tables_of_;  // the paths diskTablesPieces() checked itself, before the checks in the background
    int disk_tables_pieces_ = 0;
    [[nodiscard]] bool diskTablesLocked() const;  // a tournament plays in this process: its tables, not to be probed
    // The tables of 3 to 5 pieces downloaded into the profile on the user's click (syzygy_download.hpp), the Endgames
    // part's: what the folder holds, read again now and then; the tables loaded again as a piece count's files are all
    // there; why the download last stopped; its end, polled each frame, the set offered to the tournaments once whole.
    std::unique_ptr<SyzygyDownload> syzygy_download_;
    std::optional<SyzygyDownload::State> syzygy_state_;
    std::chrono::steady_clock::time_point syzygy_state_at_{};
    uint64_t syzygy_generation_ = 0;
    std::string syzygy_error_;
    NetFailure syzygy_failure_;  // the failure it says (#141): its kind, the file beside the words
    const SyzygyDownload::State& syzygyState();
    void pollTablesDownload();
    // Endgames against the tablebases and the mates (#82, mockup M12, board 3), a module of its own
    // (endgames_page.hpp, #107), made by initChessModules(): the Training page's part "Endgames" (what answers, the
    // catalogue, the endgames of the user's games, the mates of Lichess's puzzles), an endgame on the Board page, the
    // endgames missed in the day's review. The Training page reaches it as a kind of training.
    std::unique_ptr<EndgamesPage> endgames_;
    // Board vision (#82, mockup M12, board 3), a module of its own (vision_page.hpp, #107), made by
    // initChessModules(): the Training page's part "Vision", the coordinates, a game played blindfold against the Play
    // page's opponent, a line read in one's head, each a session on the Board page; the records in vision.json. The
    // Training page reaches it as a kind of training.
    std::unique_ptr<VisionPage> vision_;

    // Playing against an engine (#83, mockup M12, board 4; engine_play.hpp, view_play.cpp): the Play page's choice
    // (play.json: the engine, its strength, its openings, the user's colour and clock, a handicap); the game on the
    // Board page through board_.match, its aids hidden until its end ("Show them" marks it), its takebacks and hints
    // counted; at its end, the game saved into "My games against engines" with its settings in its tags, its review,
    // a rematch, the user's games against that engine at that level (play/games.jsonl). A game RookStudio closed
    // during is kept (play/current.json) and comes back at the next launch, its clocks waiting for Resume.
    std::optional<PlaySettings> play_settings_;
    PlaySettings& playSettings();
    void savePlaySettings();
    [[nodiscard]] std::filesystem::path playFolder() const { return storage_.root() / "play"; }
    std::optional<std::vector<PlayedGame>> played_games_;
    const std::vector<PlayedGame>& playedGames();
    struct EngineGame {
        KeptGame kept;              // as it was started: its settings, engine, strength, colour, start and clocks
        std::string openings_text;  // "your repertoire “Najdorf”"
        bool waiting   = false;     // kept when RookStudio closed: on the board, its clocks waiting for Resume
        int hints_used = 0;         // positions where the ladder of hints was opened (#209)
        // The analysis engine's search at the user's move: the ladder's, a second long, and the warning's, every move
        // weighed (MultiPV) while the user thinks; `search_ply` the ply it searches, -1 none.
        std::unique_ptr<Analyser> hint;
        int search_ply  = -1;
        bool search_all = false;     // every move weighed, for the warning
        HintLadder ladder;           // the ladder of hints of the position `hint_ply`, once its search said enough
        bool ladder_wanted = false;  // opened, its search not long enough yet
        int hint_ply       = -1;
        // The warning before a losing move (#209): the user's move weighed before the engine sees it (`pending`, its
        // ply, since when; `check`: searched alone, `check_best` the best move's score then), held when it loses (the
        // band over the board), counted; the plies played despite it, written in the game.
        std::optional<chess::Move> pending;
        int pending_ply   = -1;
        double pending_at = 0;
        bool check        = false;
        int check_best    = 0;
        std::vector<std::string> check_best_pv;
        struct Held {
            chess::Move move;
            int ply = -1;
            std::string text;  // "12.Bg5 loses a piece: 12…hxg5."
        };
        std::optional<Held> held;
        int warnings = 0;
        std::vector<int> despite;
        std::optional<int> before_cp;  // the score of the user's last move, as weighed: the opponent's mistake shows
        AnalysisLine check_best_line;  // the best line when the move is searched alone
        // A position played with a goal (#208): the goal followed and the moves graded are the kept game's
        // (kept.goal, kept.graded); the grade of the move weighed, given once it is played; what each move changed,
        // by ply (the user's and the engine's); the game stopped once the goal was decided; the user's moves a
        // --focus word plays, each once the search has looked a second.
        std::optional<GradedMove> grade_pending;
        std::map<int, std::vector<MoveChange>> changes;
        bool goal_stop = false;
        int accounted  = -1;  // the ply of the user's last move the goal counted
        int takebacks  = 0;   // the match's takebacks seen
        std::deque<std::string> script;
        // Its end: the accuracy, the summary of what changed, the cards it made for the day's review.
        std::optional<double> accuracy;
        std::string summary;
        int cards_made   = 0;
        bool aids        = false;  // shown during the game: the game is marked "with aids"
        double resign_at = -100;   // "Resign…" clicked: confirmed by Enter, or a second click, a few seconds long
        uint64_t kept_at = 0;      // the match state's version last written to play/current.json
        bool over        = false;
        std::string result, reason;  // as it ended
        std::string saved_in;        // the database it went into
        std::string save_error;      // why it did not, and where it went instead
        bool reviewed = false;       // Review it clicked
        PlayedGame record;
        ReplayGame final_game;              // as it ended, its tags written
        std::vector<Variation> final_variations;  // its variations: the tactics missed (#216)
        std::optional<BoardOrigin> origin;  // where it was saved
        std::string me;                     // the user's name in it
        // Against an engine leaving tactics (#216): those it left and what became of them; the end's row chosen (↓,
        // Enter opens it on the board), -1 none; the cards of the day's review the missed ones made.
        std::vector<TacticOutcome> tactics;
        int tactic_row   = -1;
        int tactic_cards = 0;
        // The opponent's remarks (#220): the moves they have read so far, -1 none yet (the remarks themselves are the
        // kept game's, kept.remarks).
        int remark_ply = -1;
    };
    std::unique_ptr<EngineGame> engine_game_;
    std::string play_error_;  // why the last game could not start
    int play_offer_ = -1;     // the Play page offered to a view made before it: -1 not known yet, 0 to offer, 1 done
    int analysis_offer_ = -1;     // the same, for the analysis projects' view (#200)
    void drawPlay();
    void drawPlayEngine();
    void drawPlayOpponent(PlaySettings& s, bool& changed);
    void drawPlayStrength(PlaySettings& s, const EngineEntry& engine, bool& changed);
    // The human-like opponent (#129, mockup M28; Maia-3 since #252, mockup M31; view_play_human.cpp): the way of
    // playing's chips on the opponent's card; its rating's card in place of the strength (the slider from 600 to 2600
    // by 50, ← → by 50, "At your level"), its thinking time's; Maia-3 offered in place while the profile has none
    // (Enter downloads the 5M, then plays); the rating a game is played at (the one chosen, else the one proposed from
    // the user's ratings) and the user's as Maia-3 is told it; the download, from there or the engine picker's card;
    // Maia 1's networks there, no longer used, moved to the trash once shown.
    void drawPlayWay(PlaySettings& s, bool& changed);
    void drawPlayHumanRating(PlaySettings& s, bool& changed);
    void drawPlayHumanTime(const PlaySettings& s);
    void drawMaiaOffer(bool enter);
    // An engine playing for practical chances (#129, point 5; view_play_human.cpp): the strength card says it plays at
    // full strength, how the user's replies are weighed and its time. Its game's setup: Maia-3 at the user's rating
    // when it is in the profile, the disk's tables when there are some (`chances_tables_off_` set while a tournament of
    // this process holds them).
    // Without Maia-3, it is offered there in place (Enter downloads it, `enter`).
    void drawPlayChances(const EngineEntry& engine, bool enter);
    void chancesSetup(BoardMatchSetup& setup);
    // An engine leaving the user tactics (#216, mockup M28, Chances; view_play_tactics.cpp): the way's chips (the kind,
    // how many) on the opponent's card; its game's checker (the analysis engine, else the opponent's program); the
    // end's part, the tactics left, a row opened on the board (a click, or ↓ then Enter); its keys there.
    void drawPlayTactics(PlaySettings& s, bool& changed);
    void tacticsSetup(BoardMatchSetup& setup, const KeptGame& kept, const EngineEntry& engine);
    void drawTacticsEnd();
    void openTactic(int row);
    bool tacticsEndKeys(bool enter);
    // A finished game against it, made for a capture from a file (play-tactics-end=FILE, a JSON of its start, its
    // moves and the tactics left): its end as a game's, saved, recorded and its cards made.
    void tacticsDemoEnd(const std::string& file);
    std::shared_ptr<std::atomic<bool>> chances_tables_off_ = std::make_shared<std::atomic<bool>>(false);
    [[nodiscard]] std::optional<int> lichessRapidRating() const;
    // Maia-3's rating on the Play page (chosen, else proposed), and the user's as it is told it (point 5).
    [[nodiscard]] int humanRating();
    [[nodiscard]] int humanOpponentRating();
    // Maia-3 in the profile (a model), and the catalogue's set (the profile's catalogue, else the program's).
    [[nodiscard]] bool maia3Present();
    [[nodiscard]] const catalogue::NetworkSet* maia3Catalogue();
    // The model that plays ("5M"): the catalogue's name of the file used, else the network's own; the default model
    // while there is none, the one the Play page offers (#253: what a game against it counts for depends on it).
    [[nodiscard]] std::string maia3Model();
    void downloadMaia3Model(const catalogue::NetworkFile& file);
    void pollMaiaDownload();
    // The download of `file` offered (none: only what follows): its button (Enter with `enter`, said beside it), its
    // progress and how it ended.
    void drawMaia3Download(const catalogue::NetworkFile* file, bool enter);
    void drawMaiaPickerCard();
    void drawMaia1Removal();
    struct MaiaState {
        std::shared_ptr<DownloadProgress> progress;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::future<NetworksDownload> job;
        std::string downloading;  // the model being downloaded ("5M")
        std::string result;       // how the last download (or removal) ended
        bool result_error = false;
        std::filesystem::path result_file;
        std::optional<std::vector<std::string>> models;  // the models in the profile, read again after a change
        std::optional<std::filesystem::path> used;       // the file that plays
        // Maia 1's networks (point 7): those in the profile, read again after a change; "Remove them…" clicked, the
        // files shown with Move them to the trash or Keep them.
        std::optional<std::vector<OldNetwork>> maia1;
        bool removing   = false;
        int show_remove = 0;  // the frames the preview is brought into view
        int scroll      = 0;  // the frames the picker is brought to the card (--focus engines-maia)
    } maia_;
    void drawPlayOpenings(PlaySettings& s, bool& changed);
    void drawPlayYou(PlaySettings& s, bool& changed);
    // The time control's chips (#218): the presets, the one set with "Other…" first, "Other…" opening its editor in
    // place (`which`: 0 the clock, 1 the engine's).
    void drawPlayClock(PlaySettings& s, GameClock& clock, int which, bool& changed);
    void drawPlayClockOther(PlaySettings& s, GameClock& clock, bool& changed);
    int play_other_ = -1;  // the row whose "Other…" is open, -1 none
    void drawPlayHandicap(PlaySettings& s, bool& changed, bool counting = false);  // `counting`: its aids greyed (#217)
    [[nodiscard]] std::string playLock() const;  // why a game cannot start now, empty when it can
    // Where a game of the choice starts, a handicap taken (`chess960`: Chess960's position drawn, as playStart()).
    [[nodiscard]] std::string playStartFen(const PlaySettings& s, chess::Color engine_side, std::string* why,
                                           int chess960 = -1);
    // The rules (#215, mockup M28, Main and Variants; play_rules.hpp): where a game of the choice starts before a
    // handicap, under which rules (Chess960's position `chess960` when the choice draws one at random, -1: the usual
    // one, for what the page says before Play), and why it cannot.
    struct PlayStart {
        std::string fen;
        bool chess960          = false;
        study::Variant variant = study::Variant::Standard;  // one of Lichess's, else Standard
    };
    [[nodiscard]] PlayStart playStart(const PlaySettings& s, std::string* why, int chess960 = -1);
    // "The rules" chips of the You card, with their sentence; Chess960's number; the pawn games of "From".
    void drawPlayRules(PlaySettings& s, bool& changed);
    // The rules chosen from elsewhere (Ctrl+K "Play three-check against an engine"): the Play page shown with them.
    void choosePlayRules(study::Variant rules);
    // The engine that plays the rules chosen: the one chosen when it does, else the first of the library that does;
    // none when none does (the offer below says how to get one).
    [[nodiscard]] const EngineEntry* playRulesEngine(const PlaySettings& s);
    // Fairy-Stockfish (the catalogue's engine for a variant) offered in place where no engine of the library plays the
    // variant: its size and licence, Enter downloading it with the engine picker's download (progress, cancel,
    // checked), then the game's opponent (`play`) or the Board's analysis engine. True while it is drawn.
    bool drawVariantEngineOffer(study::Variant rules, bool enter, bool for_play);
    // The library engine installed from the catalogue entry `id`, none when it is not there.
    [[nodiscard]] const EngineEntry* catalogueEngineInLibrary(const std::string& id) const;
    // The engine's openings as the choice says: their source, what the game says of them, their tag; none for the
    // engine's own, or when the source is not there (`note` says so).
    OpeningBook::Source openingSource(const PlaySettings& s, chess::Color engine_side, std::string& text,
                                      std::string& tag, std::string& note, uint64_t& least, bool build = true);
    // Where a game starts other than the choice says (#208): a position played again with its goal ("Play again from
    // here", a card of the day's review).
    struct PositionStart {
        std::string fen;
        bool white    = true;
        PlayGoal goal = PlayGoal::None;
        int moves     = GOAL_MOVES;
        std::optional<int> start_cp;
        std::string card;  // the card of the day's review it plays again
    };
    // A game of a tournament of the user's own (#219): its settings (tourPlaySettings()), the user's colour, the
    // tournament and the game.
    struct TourStart {
        std::string id, name;
        std::size_t game = 0;
        int round        = 0;
        PlaySettings settings;
        bool white = true;
    };
    // A rematch's colour, else the choice's; from `start` when given; a tournament's game (`tour`) with its own
    // settings.
    bool startEngineGame(std::optional<chess::Color> colour = std::nullopt, const PositionStart* start = nullptr,
                         const TourStart* tour = nullptr);
    // A position played with a goal (#208): the Play page's sheet with the Board's position, the user the side to move,
    // the goal proposed once the analysis engine has evaluated it (Ctrl+K, the Training page's card); the starting
    // evaluation searched for the sheet (a second, one thread, while it shows), the side to move's point of view, none
    // until known; the goal given up (Esc); the position of a game ended played again; the tables' verdict of a
    // position for its side to move, when the tables at hand know it.
    void playBoardPosition();
    [[nodiscard]] std::optional<int> goalStartCp(const std::string& fen);
    void giveUpGoal();
    void playPositionAgain();
    [[nodiscard]] std::optional<int> goalTablesSay(const chess::Board& board);
    void drawPlayGoal(PlaySettings& s, bool& changed);
    // The user's move played at `ply`: its grade when the search gave one, the goal counted.
    void engineGameGraded(int ply, chess::Move move, std::optional<GradedMove> graded);
    void engineGameChanges(const ReplayGame& game);  // what each of its moves changed, once
    void pollEngineGameGoal();                       // the engine's replies, takebacks, the stop
    void engineGameScript();                         // the user's moves a --focus word plays (play-script=)
    void drawGradedMoves();
    void drawGoalEnd(bool& close, bool& again);  // `again`: Play again from here
    struct GoalProbe {
        std::unique_ptr<Analyser> search;
        std::string fen;
        std::optional<int> cp;  // the side to move's
        bool propose = false;   // the goal set from it once known
    };
    GoalProbe goal_probe_;
    // A card of the day's review to play next (#208): started at the next frame, the end that asked for it drawn out.
    std::optional<PositionStart> position_next_;
    // The game's setup: its players, clocks, start, the engine's nodes and openings, its tags; what the game says of
    // the openings and their tag, when asked.
    BoardMatchSetup engineGameSetup(const KeptGame& kept, const EngineEntry& engine, const std::string& me,
                                    std::string* openings_text = nullptr, std::string* openings_tag = nullptr);
    void takeBoardFor(const BoardMatchSetup& setup, bool remember = true);  // the board follows the game started
    void pollEngineGame();
    void finishEngineGame();
    void saveEngineGame(const GameTree& tree);           // into "My games against engines"
    // A game appended to "My games against engines" (made at the first): its index on the shelf and its number there;
    // none, with why, when it cannot be written.
    std::optional<std::pair<std::size_t, study::GameId>> appendPlayGame(const std::string& pgn, std::string& error);
    void endEngineGame(ReplayGame game, int takebacks);  // over: its tags, saved, recorded
    void stopKeptEngineGame();                           // a game kept, ended without a result
    void showEngineGameOnBoard();                        // the game ended, on the board again
    [[nodiscard]] bool engineGameRunning() const;        // being played, or kept waiting for Resume
    [[nodiscard]] bool engineGameHidesAids() const;      // its aids hidden: until its end, or Show them
    void showEngineGameAids();
    void engineGameTakeBack();
    void engineGameHint();
    // The warning before a losing move (#209): the user's move taken before the engine sees it, weighed (true: held
    // or weighing; false: it goes to the game); what the search says of it, each frame; the band's answers.
    bool engineGameWeighs(chess::Move move);
    void engineGameJudgeMove();
    void engineGamePlayMove(chess::Move move, std::optional<int> score);
    void engineGameThinkAgain();
    void engineGamePlayAnyway();
    void engineGameSearch();                          // the search at the user's move: started, or kept going
    [[nodiscard]] float engineWarningHeight() const;  // the band's over the board, 0 when none shows
    void drawEngineWarning(float size);
    // The pause (#218, point 21): P, Ctrl+K and the card's button; both clocks stopped, the band over the board, the
    // board hidden in a counted game; a game kept during one resumed by it. Move now (point 22): Alt+M, Ctrl+K and
    // the card's button while the engine searches.
    [[nodiscard]] bool engineGamePaused() const;  // paused, or kept paused waiting for Resume
    void engineGamePause();                       // paused, or resumed
    // The opponent's remarks (#220, mockup M28, Game and Main; view_play_remarks.cpp): the Play page's checkbox
    // (`counting`: locked by "Count this game"), and whether that lock applies to the next game; whether the game being
    // played makes them (asked for, not counted, no game of the user's on Lichess going on); those its new moves bring,
    // the analysis engine's lines read for the praise; the bar under the opponent's name over the board (its room kept
    // for the whole game, drawn after the strip of `side` when it is the opponent's; `shown` false while a line is
    // shown); the game card's last three; on or off (Ctrl+K: the game's from its next move, and the Play page's); a
    // remark of a kind made from the mockup's examples for the captures (play-remark=KIND, play-remarks-demo).
    void drawPlayRemarks(PlaySettings& s, bool& changed, bool counting);
    [[nodiscard]] bool playRemarksLocked();
    [[nodiscard]] bool engineGameRemarksOn() const;
    void pollEngineGameRemarks();
    [[nodiscard]] float engineRemarkHeight() const;
    void drawEngineRemark(float size, chess::Color side, bool shown);
    void drawEngineGameRemarks();
    void toggleEngineRemarks();
    void engineRemarksDemo(const std::string& kind);
    void engineGameMoveNow();
    [[nodiscard]] bool engineGameSearching() const;  // the engine searches its move: Move now applies
    [[nodiscard]] float enginePauseHeight() const;   // the band's over the board, 0 when none shows
    void drawEnginePause(float size);
    // The line under the board in a game with periods or a delay (#218): its height, 0 when none shows.
    [[nodiscard]] std::string enginePeriodText() const;
    [[nodiscard]] float enginePeriodHeight() const;
    void drawEnginePeriod(float size);
    void engineGameResign();
    bool engineGameKeys();    // true when the keys were the game's
    void backToEngineGame();  // the board on the game again, after another was opened there
    void keepEngineGame(bool closing);
    void loadKeptEngineGame();  // at launch
    void resumeEngineGame();
    void closeEngineGame();  // the end's card closed: the game stays on the board as any game
    void drawEngineGameCard();
    void drawEngineGameEnd();
    void drawEngineGameBanner();  // in place of a tab hidden during the game
    // What a tab hidden during the game says when asked (a counted game's aids come back with the result only).
    [[nodiscard]] std::string engineGameHiddenText() const;
    [[nodiscard]] std::string engineGameTitle() const;
    // The user's rating against engines (#217, mockup M28, Rating and Main; play_rating.hpp, view_play_rating.cpp):
    // what play/games.jsonl's counted lines give, computed again when they change; none before a counted game. The
    // Play page's card above Play (the rating, "The history ›", "Count this game" with why a game would not count, the
    // aids it locks greyed); the history opened in place of the page's columns (Esc closes it): the chart over 30 days
    // or all, a mark or a row opening its game on the Board (a click, or the arrows then Enter), the last counted
    // games, what counts and the scale; "At your level" on the strength card, which the engine's Elo then follows; the
    // end of a counted game; Home's card; Ctrl+K "Play a counted game at your level".
    const EngineRating& engineRatingNow();
    std::optional<EngineRating> engine_rating_;
    std::size_t engine_rating_lines_ = 0;  // the lines it was computed from
    [[nodiscard]] std::optional<int> ratingAgainstEngines();
    [[nodiscard]] LevelRating playLevel();
    void syncPlayLevel(PlaySettings& s);  // "At your level" chosen: the Elo set to it
    [[nodiscard]] NotCounted playCountWhy(const PlaySettings& s, const EngineEntry* engine);
    [[nodiscard]] Strength playStrength(const PlaySettings& s, const EngineEntry* engine);
    void drawPlayRatingCard(PlaySettings& s, const EngineEntry* engine, bool& changed);
    void drawPlayLevelChip(PlaySettings& s, const EngineEntry& engine, bool& changed);
    void drawPlayHumanLevelChip(PlaySettings& s, bool& changed);
    void drawPlayHistory();
    void drawRatedEnd();  // the end of a game that counted, or was to count
    void openRatedGame(std::size_t index);
    void playCountedAtLevel();
    void drawEngineRatingTile(float width, float height);  // Home's card, among the Lichess ratings or alone
    void drawEngineRatingHome();
    bool play_history_     = false;
    int play_history_days_ = 0;      // the chart's and the list's span: RATING_DAYS, or 0 for all
    int play_history_row_  = -1;     // the counted game chosen (by its index), -1 none
    std::string play_history_said_;  // why the game chosen could not be opened
    // A tournament of the user's own among engines (#219, mockup M28, Tournament; play_tournament.hpp,
    // view_play_tournament.cpp): the Play page's "A tournament" part, its new tournament's card (the field proposed
    // around the user's rating, the form, the time control, the rules, the count) and the tournament shown (its next
    // game, standings, crosstable, rounds, giving it up in place with its preview); the user's games started as the
    // Play page's are (startEngineGame() with a TourStart), their end recorded and the next one offered; the engines'
    // games among themselves in the background (TourEngines), saved as the user's are; Home's line, Ctrl+K.
    struct TourDraft {
        bool proposed = false;  // the field proposed once (again when the rules change, until edited by hand)
        bool edited   = false;
        std::string name;
        TourForm form    = TourForm::RoundRobin;
        int swiss_rounds = 5;
        std::vector<TourPlayer> opponents;
        GameClock clock{900, 10};
        bool fixed_too       = false;
        study::Variant rules = study::Variant::Standard;
        int chess960_number  = -1;
        bool count           = true;
    };
    TourDraft tour_draft_;
    std::optional<std::vector<PlayTournament>> play_tournaments_;
    std::vector<std::filesystem::path> tour_set_aside_;  // the files that could not be read, said on the part
    std::string tour_shown_;                             // the tournament shown, by its id
    bool tour_new_       = false;                        // its new tournament's card shown instead
    bool tour_giving_up_ = false;                        // the preview of giving it up, in place
    std::string tour_error_;                             // why the last gesture could not be done
    std::string tour_play_next_;  // the next game asked from the end of the last one: started at the next frame
    std::unique_ptr<TourEngines> tour_engines_;
    std::mt19937 tour_rng_{std::random_device{}()};
    std::vector<PlayTournament>& playTournaments();
    PlayTournament* playTournament(const std::string& id);
    void savePlayTournament(const PlayTournament& t);
    // The tournament the part shows: the one chosen, else the last one not over, else the last one; none without any.
    PlayTournament* shownTournament();
    // The user's rating the field is proposed around (levelRating()).
    void proposeTournament();
    void drawPlayTournament();
    void drawTournamentNew(bool enter);
    void drawTournamentPlayers(bool& changed);
    void drawTournamentShown(PlayTournament& t, bool enter);
    void drawTournamentNext(PlayTournament& t, bool enter);
    void drawTournamentStandings(const PlayTournament& t, const tour::Table& table);
    void drawTournamentCrosstable(const PlayTournament& t, const tour::Table& table);
    void drawTournamentRounds(const PlayTournament& t);
    void drawTournamentGiveUp(PlayTournament& t, bool enter);
    // Why the draft cannot start, said plainly; empty when it can.
    [[nodiscard]] std::string tournamentDraftProblem();
    bool startTournament();
    // The user's next game of tournament `id` started on the Board; false, with why in tour_error_, when it cannot be.
    bool playTournamentGame(const std::string& id);
    void pollPlayTournaments();
    // The user's game of a tournament ended (endEngineGame()): its tags, then its result recorded.
    void tagTournamentGame(ReplayGame& game, std::optional<int> you_rating);
    void recordTournamentGame(const ReplayGame& game);
    // A game of the crosstable or of the rounds opened on the Board (from its database), the user's going on brought
    // back.
    void openTournamentGame(const PlayTournament& t, std::size_t game);
    // The tournament's line on the game's end, and on Home's "In progress" (`home`: Enter leads there).
    void drawTournamentEndLine();
    [[nodiscard]] bool tournamentsWaiting();
    void drawTournamentsHome(bool enter);
    [[nodiscard]] std::string tournamentLine(const PlayTournament& t);
    void showPlayTournament(const std::string& id);
    [[nodiscard]] bool playOffered() const;
    void answerPlayOffer(bool add);
    void drawPlayOffer();
    // The ready-made view of the analysis projects offered once (#200): added as a view of its own when there is room
    // for one, else its page added to the view shown.
    void drawAnalysisOffer();
    void answerAnalysisOffer(bool add);

    // Playing on Lichess (#84, mockup M12, board 5; lichess_board.hpp, view_play_lichess.cpp), through Lichess's Board
    // API once the token may play (board:play, asked at the first use): the Play page's "On Lichess" part (a seek in
    // the lobby, a challenge sent, the challenges received, the games in progress); the game played on the Board, its
    // moves sent as they are played (by correspondence on Enter), a move made during the opponent's turn waiting for
    // the user's; its stream opened again after a cut; the fair play's lock of #48 on it as on any game of the user's.
    // The event stream is the one of #48, shared: it tells the games' starts and the challenges.
    std::optional<lichess::OnlinePlaySettings> online_settings_;
    lichess::OnlinePlaySettings& onlineSettings();
    void saveOnlineSettings();
    int play_part_ = -1;  // the Play page's part: 0 against an engine, 1 on Lichess; -1 not read from play.json yet
    std::unique_ptr<lichess::Seek> online_seek_;
    std::string online_seek_said_;  // what became of the last seek
    std::unique_ptr<lichess::ChallengeOut> online_challenge_;
    std::optional<lichess::Challenge> online_declined_;  // the last challenge declined: another clock offered
    std::string online_challenge_said_;
    std::vector<lichess::Challenge> online_incoming_;  // received, not answered yet
    std::vector<std::string> online_noticed_;          // those the corner's notice said, or put aside
    std::vector<std::string> online_accepted_;         // accepted here: their game opens on the Board as it starts
    struct OnlineCall {
        std::string what;  // what it asks, as said if it fails
        std::future<lichess::Reply> reply;
    };
    std::vector<OnlineCall> online_calls_;  // under way
    // The last request refused, said where the user plays: what it asked, and Lichess's failure as it came (#141).
    std::string play_online_what_;
    lichess::Failure play_online_error_;
    std::array<char, 32> online_user_{};    // "Challenge a player": the name typed
    bool online_user_focus_     = false;    // the field takes the keys at the next frame (Ctrl+K)
    bool online_resume_checked_ = false;    // the game kept from the last session looked for among those in progress
    bool quit_online_open_      = false;    // closing during a live game: asked first
    bool quit_online_said_      = false;    // the user closes anyway
    struct OnlineGame {
        std::string id;
        bool white = true;  // the user's side
        std::unique_ptr<lichess::GameStream> stream;
        lichess::BoardState state;
        uint64_t version = 0;
        bool shown       = true;          // the Board follows it; another game opened there meanwhile: not
        bool flipped     = false;         // turned to the user's side once
        bool board_dirty = true;          // the Board to follow it again: its state, or the move sent or held, changed
        std::optional<chess::Move> sent;  // the user's move gone to Lichess, shown until its stream has it
        std::size_t sent_at = 0;          // the moves then
        std::future<lichess::Reply> move_job;
        std::optional<chess::Move> premove;  // live: played at the user's turn when it is legal then
        std::optional<chess::Move> held;     // by correspondence: sent on Enter, taken back on Escape
        bool offer_draw  = false;            // the draw offered goes with the next move
        double resign_at = -100;             // "Resign…" armed: Enter, or a second click, within a few seconds
        bool chat_open   = false;
        std::array<char, 141> chat_text{};
        std::size_t chat_seen = 0;     // the lines of the players' chat read
        lichess::PlayingGame playing;  // as the lock (#48) holds it among the games in progress
        bool ended        = false;     // its end handled: the lock let go, the game brought in (#49)
        int rating_diff   = 0;         // the user's, once a rated game ended (the event stream's)
        bool rating_known = false;
    };
    std::unique_ptr<OnlineGame> online_game_;
    [[nodiscard]] bool onlineScope() const;  // the token may play
    void askOnlineScope();
    void pollOnlinePlay();
    void onlineEvent(const lichess::GameEvent& e);  // from the event stream
    void startSeek();
    void cancelSeek();
    void sendChallenge(const lichess::ChallengeAsk& ask);
    void cancelChallenge();
    void answerChallenge(const std::string& id, bool accept, const std::string& reason = "generic");
    void onlineCall(std::string what, std::function<lichess::Reply(const std::string& token)> call);
    void openOnlineGame(const std::string& id, bool white);
    [[nodiscard]] bool onlineShown() const;  // the Board shows the online game, being played
    [[nodiscard]] bool onlineMyTurn() const;
    void showOnlineGame();  // the Board follows its state, the move sent or held
    void backToOnlineGame();
    void onlineMoveAsked(chess::Move move);  // a move made on the board or typed during the game
    void sendOnlineMove(chess::Move move);
    void onlineAction(const std::string& action);  // "resign", "abort", "draw/yes"...
    void onlineResign();
    bool onlineGameKeys();  // true when the keys were the game's
    void closeOnlineGame();
    void finishOnlineGame();  // its end: the lock let go, the game brought in (#49), kept no more
    // The position whose pieces the user may pick: during the opponent's turn in a live game, as if it were theirs (a
    // move made then waits for their turn).
    [[nodiscard]] chess::Board boardForPicking(const chess::Board& shown) const;
    // In the players' strips: a side's clock, running for the side to move, or the time left to move by correspondence.
    [[nodiscard]] std::optional<std::string> onlineStripClock(chess::Color side) const;
    [[nodiscard]] std::string onlineOpponent() const;  // "Partner_3 (1836)"
    void drawPlayLichess();
    void drawOnlineScopeCard();
    void drawSeekCard(bool& enter);
    void drawChallengeCard();
    void drawIncomingChallenges(bool compact);
    void drawOnlineGamesList();
    void drawOnlineGameCard();
    void drawOnlineGameEnd();
    void drawOnlineChat();
    void drawOnlineHome();    // the Home page's "In progress": the game being played, the challenges received
    void drawOnlineNotice();  // a challenge received, at the window's corner, wherever the user is
    void drawQuitOnline();    // closing RookStudio during a live game

    // Theory studies (#77, mockup M11, board 2; theory_shelf.hpp, view_theory.cpp): annotated PGN files read where they
    // are, Lichess studies' PGN, the repertoires' comments. The Openings page's Theory part, the Tree tab's Theory
    // column and "What your studies say" under its moves, the Notation tab's "Theory · N".
    std::unique_ptr<TheoryShelf> theory_;
    TheoryShelf& theory();          // made when first needed, its studies read in the background
    // The parts of the Openings page, in its title's line: the repertoires, the theory studies, the catalogue (#176).
    enum class OpeningsPart { Repertoires, Theory, Catalogue };
    OpeningsPart openings_part_ = OpeningsPart::Repertoires;
    int theory_chosen_          = 0;  // the study the part shows
    struct TheoryUndo {
        TheoryShelf::Removed removed;
        std::string said;
        double at = 0;
    };
    std::optional<TheoryUndo> theory_undo_;  // a study taken out, put back by its toast
    std::string theory_said_;                // what the last addition said
    double theory_said_at_ = -100;
    // What the notes say at the board's position, made again when it, the board's line or the notes change.
    struct TheoryHere {
        std::string of;
        TheoryAt at;
        std::map<std::string, chess::Move> moves;  // the moves the notes are on, as the board plays them
    };
    TheoryHere theory_here_;
    // The marks of the note under the mouse in the Tree tab, on the board while it shows their position.
    struct TheoryMarks {
        uint64_t position = 0;  // the board's hash()
        std::vector<BoardMark> arrows, squares;
        int frame = 0;  // drawn the frame they were set and the next only
    };
    std::optional<TheoryMarks> theory_marks_;
    std::chrono::steady_clock::time_point theory_synced_{};
    void pollTheory();                            // each frame: the readings, the files changed, the repertoires
    [[nodiscard]] const TheoryAt& boardTheory();  // at the Board page's position
    void drawOpeningsParts();                     // "Repertoires · Theory", in the Openings page's title line
    void drawTheoryPart();
    void drawTheoryStudy(std::size_t index, std::optional<std::size_t>& open, std::optional<std::size_t>& take_out);
    void drawTheoryUndo();
    void drawTreeTheoryCell(const std::string& san);  // a move's Theory column in the Tree tab
    // Under the Tree tab's moves, `height` high: the note under the mouse that is on a move gives it.
    std::optional<chess::Move> drawTreeTheory(float height);
    void drawTheoryChip();  // the Notation tab's, above its moves
    void addTheoryFile(const std::filesystem::path& file);
    void makeTheoryStudy(const std::string& id);  // a Lichess study's, read first when it never was on this machine
    void showTheoryPart(std::optional<std::size_t> chosen = std::nullopt);
    void openTheoryDialog();
    void openTheoryCopy(const TheorySource& source);  // its games on the Board, a copy
    void openTheoryNote(const TheoryFound& found);    // its game at its move, a copy

    // The catalogue of the named openings (#176, mockup M23, board 1; study/opening_catalogue.hpp, view_catalogue.cpp):
    // the Openings page's Catalogue part, Lichess's names by family (the families by ECO letter, the chosen one's
    // variations as a tree, the Games column from the databases' trees), a search by a name or by moves, the variation
    // chosen on its board and what it leads to: the Board, its games in the list, its report, the repertoire. Ctrl+K
    // finds each by its name ("Opening: …").
    struct CatalogueState {
        std::array<char, 128> query{};
        std::string query_of;  // the search `parsed` and `shown` are of
        study::CatalogueQuery parsed;
        // By family, the variations shown (those the search finds, and the ones they are under); by family, how many
        // it finds. Empty while nothing is searched.
        std::vector<std::vector<char>> shown;
        std::vector<std::size_t> found;
        int letter            = 0;  // the families of an ECO letter: 0 all, 1 A ... 5 E
        std::size_t family    = 0;  // the chosen one, and its variation (in the family's list)
        std::size_t variation = 0;
        bool in_variations    = false;    // ↑ ↓ move in the variations, else in the families
        bool focus_search     = false;    // the search takes the keys at the next frame (Ctrl+F)
        bool scroll           = false;    // the chosen family and variation scrolled to in this frame
        std::vector<std::size_t> listed;  // the families listed in this frame, in their order
        std::vector<std::size_t> rows;    // the chosen family's variations listed
        // The games of each line in the databases' trees (by base, then by line), and those bases, by the shelf's
        // index; made again once they change: what they were counted for, what is being counted, and the base read.
        std::string games_of, games_asked;
        std::vector<std::vector<uint64_t>> games;
        std::vector<std::size_t> bases, asked_bases;
        std::shared_ptr<std::size_t> reading = std::make_shared<std::size_t>(SIZE_MAX);
        StoreFailure games_error;  // a tree that could not be read: why, with its database's check
        int games_database = -1;   // that database, by the shelf's index
        std::string said;          // what "To the repertoire" did; Ctrl+Z puts the repertoire back
        std::optional<std::pair<std::size_t, GameTree>> undo;
        // Ctrl+K's "Opening: …": the variations its words find, made again when they change.
        std::string palette_of;
        std::vector<study::OpeningCatalogue::Place> palette_found;
        // The Board's opening: the moves it was found for, and its line in the table.
        std::vector<uint16_t> board_of;
        std::optional<std::size_t> board_named;
    };
    CatalogueState catalogue_;
    using CatalogueCounts = std::vector<std::vector<uint64_t>>;
    Job<CatalogueCounts> catalogue_job_{jobs_};
    void drawCataloguePart();
    void drawCatalogueFamilies(float width);
    void drawCatalogueVariations(float width);
    void drawCatalogueChosen(float width);
    void catalogueSearch();  // the search's matches made again when it changed
    void catalogueLists();   // the families listed, the chosen one's variations, a valid one chosen
    void pollCatalogueGames();
    // A variation's games in the databases' trees, all together; 0 while they are counted or without a tree.
    [[nodiscard]] uint64_t catalogueGames(std::size_t entry) const;
    // The Catalogue part with a variation chosen (none: as it was).
    void showCatalogue(std::optional<study::OpeningCatalogue::Place> chosen = std::nullopt);
    // The variation chosen in the catalogue, the search and the ECO letter cleared when they hide it.
    void catalogueChoose(study::OpeningCatalogue::Place place);
    // The variation on the study Board, its moves in the notation, the Tree tab beside it.
    void catalogueOnBoard(study::OpeningCatalogue::Place place);
    void catalogueInList(study::OpeningCatalogue::Place place, std::size_t database);
    void catalogueToRepertoire(study::OpeningCatalogue::Place place);
    // The name of the Board's opening (the last position of its line the table names; the position itself when the
    // game starts elsewhere), whatever the Tree tab's source: its line in the table.
    [[nodiscard]] std::optional<std::size_t> boardOpeningNamed();
    // Under the board (at the right of `width`), or in the Tree tab; a click shows it in the catalogue.
    void drawBoardOpeningName(float width, bool right);

    // shell
    void drawShell();
    void drawRail(float width);
    // Games in progress: of the tournament shown (beside the live view), or of every tournament (the rail).
    [[nodiscard]] int gamesPlaying(bool all = false) const;

    // The home page as a control room (view_home.cpp): Pause all, the cores in use, what needs action first, the card
    // of the running tournament, the queue and when it all ends, the last tournaments finished with their result,
    // the health of the last 24 hours, then every tournament.
    void drawHome();
    void drawHomeHeader();      // the title, Pause all (or Resume all), Open a folder… and New tournament
    void drawGettingStarted();  // the steps of the guide's Quick start, until a first tournament is started
    // The machine's resources and who uses them: the cores of the running games against the hardware threads. The
    // memory and the GPUs join them once tournaments have a budget of them.
    [[nodiscard]] std::vector<home::ResourceBar> resourceBars();
    // The cores of the games being played: for each, the Threads of its engine that has the most (the two engines
    // think in turn).
    [[nodiscard]] int coresInUse();
    // The card of the running tournament, made from the run: one per tournament once several run at once.
    [[nodiscard]] home::RunCard runCard();
    void drawRunCards();
    // An engine that cannot start, the tournament an error stopped (with the fixes of its message, and Resume), a
    // drive too full: each with its fix. True when anything was shown.
    bool drawNeedsAction();
    // The last run ended by an error or an engine that stopped it, and the card saying so was not hidden.
    [[nodiscard]] bool stoppedByError() const;
    // The card of the tournament that can be resumed, with the error that stopped it when `error`.
    void drawInterrupted(bool error);
    void drawLastFinished();    // the last tournaments finished, their result, Relaunch with… and Open
    void drawAllTournaments();  // the table of every tournament, folded
    // Delete… of that table: the confirmation, which says what goes, then the tournament moved to the trash, or
    // deleted for good when the trash did not take it and that is asked.
    void askDeleteTournament(const tour::Summary& summary);
    void drawDeleteTournament();
    void deleteTournament(bool for_good);
    void pollDiskSpace();       // the free space of the tournaments' drives, asked on a worker thread now and then
    // Pause all: the running tournament paused and the queue held (it starts no tournament until Resume all).
    [[nodiscard]] bool canPauseAll() const;
    [[nodiscard]] bool allPaused() const;
    void pauseAll();
    void resumeAll();
    void drawNewMatch();
    // The setup of the new tournament page: its engines chosen, its SPRT bounds the wrong way round, an engine of it
    // being read. Start and Add to the queue follow them: ready when chosen without bounds the wrong way round (the
    // buttons and Ctrl+K).
    [[nodiscard]] bool setupChosen() const;
    [[nodiscard]] bool setupBadSprt() const;
    [[nodiscard]] bool setupReady() const;
    [[nodiscard]] bool setupProbing() const;
    void drawWorkspace();
    void drawWorkspaceHeader();

    // The panels of the workspace (its views, docked in its dock space) and their layouts, see view_panels.cpp.
    [[nodiscard]] static ImGuiID workspaceDock();
    static void registerPanelSettings();  // what layout.ini keeps of them: which are open
    void loadPanels();                    // from layout.ini, once
    void drawWorkspaceDock();             // the dock space, under the header; the default layout if it has none
    void drawPanels();                    // every panel open, after the shell
    void drawPanelContent(const std::string& panel);
    void placeIfAsked(const std::string& panel);  // a panel floating alone in a layout built
    void drawLiveBadge();  // the number of games being played, on the tab (or the title) of the live view
    [[nodiscard]] bool panelAvailable(std::string_view panel) const;
    [[nodiscard]] bool panelOpen(std::string_view panel) const { return panels_open_.count(std::string(panel)) > 0; }
    void showPanel(const std::string& panel);  // opens it (docked again if it was closed) and brings it to the front
    void closePanel(const std::string& panel);
    void panelsChanged();  // panels_open_ changed: layout.ini saves it
    [[nodiscard]] std::vector<std::string> panelsAvailable() const;  // in the order of the menu and the palette
    void applyLayout(const layout::Layout& l);                       // on the next frame of the workspace
    bool applyLayout(const std::string& name);  // ready-made (by its key) or saved (by its name); false if none
    [[nodiscard]] layout::Layout currentLayout() const;
    bool saveLayoutAs(const std::string& name);  // trimmed; false without a name
    void deleteLayout(const std::string& name);
    void drawLayoutMenu();  // the Layout button of the tournament header
    void drawSaveLayout();  // Save the layout as…: its name

    void drawSettings();
    void drawRatings();
    void drawRatingFilters();
    void drawRatingList();
    void drawLibraryMatches();  // the players of the PGN files taken for library engines
    void drawPgnPlayers();      // the window where the user says which library engine a PGN player is
    void drawEngineCard();
    void drawHeadToHead();
    void drawProgress();
    void refreshRatings();
    [[nodiscard]] tour::GameFilter ratingFilter() const;
    [[nodiscard]] tour::RatingListInfo ratingInfo() const;  // rating_info_ with today's date and the version
    void showEngineCard(const std::string& name);
    void openGame(const tour::DbGame& game);  // opens its tournament on the Games tab, the game selected
    void applyThemeSetting();
    void handleZoomKeys();
    void refreshTournaments();
    void openTournament(const std::filesystem::path& dir);
    void importLegacyRuns();

    // views
    void drawSetup(bool two_columns, bool with_summary);
    void drawLive();
    void refreshSlot(int slot);
    // The parts of the game followed, each also a panel of its own: shown beside the mosaic when their panel is
    // closed, in a detached board all together.
    enum LivePart : unsigned {
        LiveBoard    = 1,
        LivePlayers  = 2,
        LiveSearches = 4,
        LiveMoves    = 8,
        LiveChart    = 16,
        LiveAll      = 31
    };
    static constexpr std::array<std::pair<unsigned, const char*>, 5> LIVE_PARTS{
        {{LiveBoard, layout::panel::BOARD},
         {LivePlayers, layout::panel::PLAYERS},
         {LiveSearches, layout::panel::SEARCHES},
         {LiveMoves, layout::panel::MOVES},
         {LiveChart, layout::panel::CHART}}};
    void drawLiveGame(SlotView& view, const char* id, unsigned parts, int slot, bool allow_detach = true);
    void drawLiveBoard(SlotView& view, float size);
    void drawLiveBoardFitted(SlotView& view);
    // The keys through the moves (navKeys) for the game of `view`, the window drawn having the focus.
    void liveNavKeys(SlotView& view);
    // The room the buttons take under a live board: none when the setting hides them.
    [[nodiscard]] float liveNavHeight() const;
    // The height its line took (in a card), `pv_room` at most.
    float drawLivePlayer(SlotView& view, chess::Color color, bool search, float pv_room = FLT_MAX);
    // The same in a large panel: a card with the logo as high as the name and the clock, and its search figure by
    // figure with the whole line, as much of it as `pv_room` holds.
    float drawLivePlayerCard(SlotView& view, chess::Color color, bool search, float width, float pv_room);
    void drawLiveGameLine(SlotView& view, int slot, bool allow_detach);
    // Above the moves: the game's opening, with where its book ended, and the tables' verdict once they know the
    // position shown.
    void drawLiveFacts(SlotView& view);
    void drawLiveMoves(SlotView& view, float height);
    // The score of a move or a search, from its mover's side, as the Live tab shows it: the mover's, or White's.
    [[nodiscard]] std::optional<fastchess::Score> liveScore(std::optional<fastchess::Score> score,
                                                            chess::Color mover) const;
    void drawLiveChart(SlotView& view);
    void drawLiveSide(SlotView& view, unsigned parts, int slot, bool allow_detach);
    [[nodiscard]] unsigned livePartsHere() const;  // the parts whose panel is closed
    void drawLivePart(unsigned part);              // in its own panel
    void drawDetachedBoard(int slot);
    void drawMosaic(int cols, float card);

    // Big screen (view_big_screen.cpp): one game filling the main window, or a detached board's window.
    struct BigView {
        int slot  = 0;                                   // the game shown
        int panel = -1;                                  // a detached board's: its slot; -1 in the main window
        std::chrono::steady_clock::time_point turned{};  // when it last turned to a game, to follow them
        bool controls_hovered = false;
    };
    void startBigScreen(int slot);  // in the main window
    void leaveBigScreen();
    // A detached board shown as a big screen in its own window, or, docked in the main one, the main window's.
    void startBigBoard(int slot);
    void leaveBigBoard(int slot);
    void toggleFullscreen(SDL_Window* window);
    void handleBigScreenKeys();  // F11, Esc, the arrows, + and -; the mouse moving shows the controls
    void drawBigScreen();        // the main window's, instead of the pages
    void drawBigGame(BigView& big, bool main_window);
    void drawBigControls(BigView& big, bool main_window, ImVec2 origin, int slots);
    void drawGames();
    void drawOpenings();
    void refreshOpenings();
    [[nodiscard]] std::vector<const tour::OpeningStats*> shownOpenings() const;  // filtered, in the shown order
    void drawResults();
    void drawCharts();
    // The search of the participants given by their indexes, a row each, by default in that order (a click on a column
    // sorts by it): in the overview of a match and, in the order of the standings, of a tournament.
    void drawSearchTable(const std::vector<std::size_t>& participants);
    void drawEngines();
    void drawConsole();
    // The engine console (view_engine_console.cpp), in the card of its engine.
    void openEngineConsole(int index);
    void closeEngineConsole();
    void pollEngineConsole();  // every frame, shown or not
    void drawEngineConsole(const EngineEntry& e);
    void saveConsoleLog(const std::string& path);

    // The Board page (view_board.cpp): a game or a position, and its analysis.
    // The first, previous, next or last position of the game, or of the line shown on the board instead (#208).
    void stepBoard(NavStep step, int total);
    void drawBoardPage();
    void drawBoardColumn(float size);  // the board, the buttons under it
    void drawBoardBackButton();        // back to the page, the mosaic, the dossier... the game came from
    void drawPromotionPopup(const chess::Board& board);  // the piece a pawn becomes, once its move is chosen
    // A game of one of Lichess's variants on the Board (#215, view_board_variant.cpp, mockup M28, board "Variants"):
    // its board drawn from its own (crazyhouse's reserves above and below it, the king of the hill's centre ringed,
    // racing kings' last rank), its moves made by a click, a drag or a drop, its rule and its end said under it; the
    // move typed in its letters ("C@d4", "@d6"); the promotion's choice, antichess's king among it. What of chess's
    // own is off for it, and why (board_variant.hpp).
    void drawVariantBoardColumn(float size);
    void variantBoardPointer(const study::VariantBoard& board, std::optional<chess::Square> press,
                             std::optional<chess::Square> hover, bool right);
    void variantBoardClick(const study::VariantBoard& board, chess::Square square);
    // A side's reserve, a row as wide as the board: each piece with its count, a click picking one up (its side's, at
    // its turn). Its height: none outside crazyhouse.
    void drawVariantReserve(const study::VariantBoard& board, int side, float size);
    [[nodiscard]] float variantReserveHeight() const;
    // Under the board: the variant's rule, its Lichess name at the cursor, and the end with its reason; the checks
    // given or the distances to the centre when the game has no players' names to show them beside.
    void drawVariantLine(const study::VariantBoard& board, float size);
    [[nodiscard]] float variantLineHeight() const;
    void drawVariantPromotionPopup(const study::VariantBoard& board);
    void drawVariantMoveField();
    // Whether the Board's game is a variant's, and if so said (a toast) why `what` is not for it: the gates of the
    // functions of chess's own.
    [[nodiscard]] bool variantRefuses(VariantOff what);
    // The analysis of a variant's game (#215, point 10; view_board_variant_analysis.cpp): an engine of the library that
    // announces the variant (its UCI_Variant) searches the position shown, told the variant; its lines in the variant's
    // SAN, in the interface's letters or figurines, its score, its best move on the board (a drop as its piece's mark
    // on the square). Without such an engine, the tab says how to get one (Fairy-Stockfish offered in place).
    [[nodiscard]] const EngineEntry* variantAnalysisEngine(study::Variant variant);
    [[nodiscard]] AnalysisPosition variantAnalysisPosition() const;
    void setVariantAnalysis(bool on);
    void pollVariantAnalysis();
    void drawVariantAnalysis();
    // Its best move laid on the board (an arrow, or a drop's piece on its square), once drawn at `origin`.
    void drawVariantAnalysisMark(const study::VariantBoard& board, ImVec2 origin, float size, const BoardDecor& decor);
    std::string variant_engine_;  // the engine chosen for the variants' analysis this session
    void drawBoardAnalysis();
    void drawBoardMoves(float height);
    void drawBoardTable();   // the Table tab: each move with its engine's score, depth and time
    void drawBoardReview();  // the Review tab: each side's accuracy and figures, the key moments, who saw them
    [[nodiscard]] std::string boardMoveLabel(int ply) const;  // "12…Qa5", the game's move leading to `ply`
    // A move's SAN as the board's space writes it: in the Chess space, the piece letters of the interface's language
    // (#66: "27.Txe8" in French and in German); in the Engines space, as the PGN has it.
    [[nodiscard]] std::string boardSan(std::string san) const;
    // The line shown on the board: the game (-1) or a variation, at its position `ply`.
    void showBoardLine(int line, int ply);
    // The position of the game the board's position is on, or leaves it at (a variation).
    [[nodiscard]] int boardMainPly() const;
    // The players above and below the board: name, evaluation of its last move, time, clock at the move shown.
    [[nodiscard]] bool boardStrips() const;  // the game has players to show
    void updateBoardTablebase();             // the tablebases' result of each position of the board's game
    [[nodiscard]] int boardTablebasePly() const;  // the first position they know, -1 none
    void drawPlayerStrip(chess::Color side, float size, const std::vector<std::optional<int64_t>>& clocks);
    void drawBoardGraph(float height);  // the game graph card, under the moves
    // How far the analysis of the game goes (#207), in time per position, 0 until stopped: the choices of the graph's
    // menu and of the command palette.
    static constexpr std::array<int64_t, 5> REVIEW_CEILINGS{320, 1280, 5120, 20480, 0};
    [[nodiscard]] std::string reviewCeilingText(int64_t ceiling) const;
    void setReviewCeiling(int64_t ceiling);
    [[nodiscard]] float boardGraphHeight() const;
    [[nodiscard]] std::string boardGraphTip(int ply) const;  // the graph's tooltip at a position
    void pollBoard();  // every frame: the analysis follows the board while the page is shown
    void loadBoardSettings();
    void saveBoardSettings();
    // Opens `game` on the Board page after `ply` moves, the page and tab shown kept to go back to; `analyse` starts
    // the analysis. `title` says what the game is.
    // A game of one of Lichess's variants (#215) with its `variant`, the Board replaying and editing it by its rules.
    void openOnBoard(ReplayGame game, int ply, bool chess960, std::string title, bool analyse,
                     study::Variant variant = study::Variant::Standard);
    // A line written on the Board (#200): a variation of its game when it shows the position after `moves` from
    // `start_fen`, else a game of its own opened there.
    void lineOnBoard(const std::string& start_fen, const std::vector<chess::Move>& moves,
                     const std::vector<chess::Move>& line, const std::string& title);
    // The Analysis tab's line for the position shown when the analyses kept know it (#200): its best move, value,
    // depth and age, its line written as a variation on a click.
    void drawBoardKept();
    void openPositionOnBoard(const std::string& fen, bool chess960, std::string title, bool analyse,
                             study::Variant variant = study::Variant::Standard);
    void setBoardAnalysis(bool on);
    void setBoardThreat(bool on);  // X: the opponent's best move were it to move again
    // Ends the analysis engines and the threat engine, the analysis and the threat off: stopped, an engine stays
    // started, its hash table (a GPU's memory) held, for the next search.
    void unloadBoardEngines();
    [[nodiscard]] std::optional<AnalysisPosition> threatPosition() const;  // the board's, the turn passed
    // The analysis's engine's settings as its process gets them: in the study Board, its share of the threads; the
    // threat's, one line.
    [[nodiscard]] AnalysisSettings firstEngineSettings() const;
    [[nodiscard]] AnalysisSettings threatSettings() const;
    // Several engines side by side in the study Board's Analysis tab (#78, mockup M11, board 3;
    // view_board_engines.cpp): each a card with its colour, its arrow on the board, the threads shared between them.
    void drawSideBySide();
    // Practical moves (#94, mockup M13, board 7, point 17), under the engines in the Analysis tab: "Against a human of
    // 1500, rapid" (practical.hpp). The level's games at the positions asked (the board's, then along the practical
    // move's line), by "FEN|level|speed|source": Lichess's explorer with a linked account, else the databases filtered
    // by rating, one question at a time; an engine of its own (one thread) counts the opponent's replies after each
    // candidate when no games are known, and judges the level's most played reply.
    struct PracticalState {
        std::map<std::string, std::vector<LevelMove>> level;
        std::set<std::string> level_failed;
        std::future<std::vector<LevelMove>> db_job;
        std::future<lichess::Answer<lichess::Explorer>> explorer_job;
        std::string job_key;
        lichess::Failure error;  // why the explorer gave nothing, as it came (#141)
        std::unique_ptr<Analyser> engine;
        std::string engine_name;
        std::string
            task;  // what the engine searches now: "replies|FEN after the candidate", "judge|FEN after the reply"
        std::map<std::string, std::pair<int, int>>
            holding;  // by the FEN after a candidate: replies holding, of how many
        struct Judged {
            std::string best;  // the engine's answer to the reply (UCI)
            int score_cp = 0;  // the position after the reply, for the side that answers
        };
        std::map<std::string, Judged> judged;  // by the FEN after the level's reply
        std::string seen;                      // the board's position, and since when: stepping through asks nothing
        double since = 0;
        // The human-like opponent's shares of the moves (#129): its network's evaluation of the position with its
        // history, for the band and the moves before it (`maia_key`).
        std::string maia_key;
        std::optional<study::MaiaEval> maia;
    };
    PracticalState practical_;
    // The arrows of the practical moves, while their card shows (a frame ago at most): the engine's best and the
    // practical move, on the position they are for.
    struct PracticalArrows {
        uint64_t position = 0;
        int frame         = 0;
        std::string best, practical;
    };
    std::optional<PracticalArrows> practical_arrows_;
    void drawPractical();
    // The level's games at `board` for the practical moves: kept, or asked (one question at a time) once `ask`.
    [[nodiscard]] const std::vector<LevelMove>* practicalLevelAt(const chess::Board& board, bool ask);
    struct SideGesture {  // asked of an engine's card, done once the cards are drawn
        std::optional<std::pair<std::size_t, std::size_t>> move;  // from, to (made first: to 0)
        std::optional<std::size_t> remove;
    };
    void drawSideEngineCard(std::size_t index, const std::vector<SideEngine>& list, const std::vector<int>& threads,
                            const chess::Board& board, const AnalysisPosition& position, SideGesture& gesture);
    // Its menu: lines, threads, hash, made first, removed. False when it closes.
    bool drawSideEngineMenu(std::size_t index, const std::vector<int>& threads, SideGesture& gesture);
    void drawAddEngineMenu();                     // "+ An engine": the library's engines, and the engine picker
    void drawAnalysisThreadsPopup();              // the analysis's threads, from its chip
    bool addSideEngine(const std::string& name);  // false when it cannot be (four already, locked, not there)
    void removeSideEngine(std::size_t index);
    void moveSideEngine(std::size_t from, std::size_t to);    // dragged, or made first
    void firstEngineChanged(const std::string& before);       // the threat, the review's curve follow the new first
    [[nodiscard]] Analyser* sideAnalyser(std::size_t index);  // the process of the engine at that place, 0 the first
    [[nodiscard]] std::vector<int> sideThreads() const;       // each engine's threads now, in the list's order
    // The analysis's threads, without the cores of the tournaments running on this computer (they keep them).
    [[nodiscard]] int analysisTotal() const;
    [[nodiscard]] int tournamentCores() const;  // what the tournaments running here keep: their games at once
    [[nodiscard]] const EngineEntry* engineNamed(const std::string& name) const;  // the library's, null when none
    // The engines' arrows on the board (one per move, its engines counted), their verdicts in words: the engines
    // whose search is of `position`.
    [[nodiscard]] std::vector<BoardArrow> sideBySideArrows(const chess::Board& board, const AnalysisPosition& position);
    [[nodiscard]] std::vector<EngineVerdict> sideVerdicts(const chess::Board& board, const AnalysisPosition& position);
    void keepSideTrails(const AnalysisPosition& position);  // each engine's evaluation of the game's position shown
    // An engine kept on a position, the moves left out of its search, every legal move evaluated (#198, mockup M22,
    // board 1; view_board_lines.cpp), each engine by its name.
    [[nodiscard]] AnalysisPosition engineTarget(const std::string& engine, const AnalysisPosition& shown) const;
    [[nodiscard]] SearchLimit engineLimit(const std::string& engine, const AnalysisPosition& target) const;
    [[nodiscard]] AnalysisSettings withAllMoves(const std::string& engine, const AnalysisPosition& target,
                                                AnalysisSettings settings) const;
    [[nodiscard]] std::vector<std::string> engineExcluded(const std::string& engine,
                                                          const AnalysisPosition& target) const;
    void keepEngine(std::size_t index);                           // kept on the position shown, or let go
    void backToKept(std::size_t index);                           // the board back on the position it is kept on
    void excludeMove(std::size_t index, const std::string& uci);  // "Without this move"
    void putBackMove(std::size_t index, const std::string& uci);
    void allMoves(std::size_t index);                  // every legal move evaluated, or the table closed
    void takeAllMoves(const AnalysisPosition& shown);  // their lines kept once the search ends
    void copyEngineLines(std::size_t index, bool english);
    void drawEngineHold(std::size_t index, const chess::Board& board, const AnalysisPosition& target);
    void drawAllMoves(const AnalysisPosition& shown);
    // The colour of an analysis of the game (the graph's curves, its arrows): in the study Board, an engine of the
    // analysis's own; else analysisColour's.
    [[nodiscard]] ImU32 reviewColour(std::size_t index, const std::string& engine) const;
    bool side_menu_open_    = false;                     // "+ An engine" opens at the next frame (Ctrl+K)
    char side_search_[128]{};
    int side_menu_pick_     = 0;                         // the engine Enter adds, among those the menu offers
    int side_engine_menu_   = -1;                        // that engine's menu opens at the next frame (Ctrl+K)
    bool side_threads_open_ = false;                     // the analysis's threads open at the next frame (Ctrl+K)
    std::set<std::string> side_unfolded_;                // the engines whose other lines are shown
    std::map<std::string, std::string> side_installed_;  // "installed …" by engine, read when the menu opens
    // Key A, pressed for a board now: once a frame, not while a text field or a popup has the keys.
    [[nodiscard]] bool boardKey();
    [[nodiscard]] std::string boardFen();  // the position of the Board page
    void boardPlay(chess::Move move);
    // A move the user makes on the board or types. In the Chess space, where the game went another way, it starts a
    // variation (boardPlay), unless Shift is held: it replaces the moves after; or Ctrl, or the setting: asked about.
    void boardPlayAsked(chess::Move move);
    // Lichess (mockup M4): the account, a player's games, the broadcasts, the online services of the analysis.
    LichessSettings lichess_;
    std::optional<lichess::Account> lichess_account_;
    lichess::Failure lichess_error_;  // why the last link failed
    std::filesystem::path lichess_unwritten_;  // the account's file a link could not write, said beside it (#146)
    struct LichessLink {
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<std::string> url;  // Lichess's page, as given to the browser
        std::shared_ptr<std::atomic<bool>> opened;
        std::future<lichess::Answer<lichess::Account>> result;
        std::string previous_token;                          // the token a link made again replaces: revoked once kept
        std::optional<lichess::BroadcastEntry> then_follow;  // the round to follow once the scope is granted
    };
    std::unique_ptr<LichessLink> lichess_link_;
    std::future<lichess::Failure> lichess_unlink_;
    // A token no longer used (replaced by a link made again, one the bot refused) revoked in the background: parked in
    // jobs_, a failure said in the console, waited for at quit.
    void revokeToken(std::string token);
    // A scope a feature needs and the token lacks (#45): asked on the Lichess page, the M4 way, before going on.
    struct LichessScopeAsk {
        std::string scope;
        std::optional<lichess::BroadcastEntry> follow;  // the round to follow with it (#44)
        lichess::Failure error;                         // why the last try gave nothing
        bool players = false;                           // the followed players' mosaic to open with it (#50)
        bool search  = false;                           // a search among the broadcasts to make with it (#55)
    };
    std::optional<LichessScopeAsk> lichess_scope_ask_;
    void drawLichessScopeAsk();
    // Chosen players followed live (#50, mockup M8, board "Prep"): those the account follows (follow:read, asked at the
    // first "Their games in the mosaic") and those added by name; their status asked while the Lichess page shows them,
    // their games in the mosaic, eight at most.
    std::vector<std::string> lichess_following_;  // the account's, read once a session
    std::future<lichess::Answer<std::vector<std::string>>> lichess_following_job_;
    std::string lichess_following_token_;  // the token they were read with
    std::vector<lichess::PlayerStatus> lichess_statuses_;
    std::future<lichess::Answer<std::vector<lichess::PlayerStatus>>> lichess_status_job_;
    std::chrono::steady_clock::time_point lichess_status_asked_{};
    lichess::Failure lichess_status_error_;     // why whom the account follows, or their status, was not read
    int lichess_players_drawn_        = -1000;  // the frame that drew their card last
    bool lichess_players_then_mosaic_ = false;  // the permission granted, their mosaic opens
    std::unique_ptr<lichess::PlayersFollower> players_follower_;
    std::size_t players_quota_ = 0;  // the game streams it may hold now, as Lichess TV shares them out (#86)
    std::array<char, 40> lichess_add_player_{};
    [[nodiscard]] std::vector<std::string> followedPlayers() const;  // once each, never the user's own account
    void pollFollowedPlayers();
    void drawFollowedPlayers();  // the Lichess page's card
    void openPlayersMosaic(bool asked = false);
    // Lichess TV (#86, mockup M12, board 7): a module of its own (lichess_tv_page.hpp, #107), made by
    // initChessModules(): its card on the Lichess page, a channel's games in the broadcasts' mosaic ("tv:<channel>"), a
    // game on the Board that goes on to the channel's next one, the games kept, the game streams it shares out.
    std::unique_ptr<LichessTvPage> tv_;
    // Its hooks in fastchess-gui's pages, which do not include its header (app_chess.cpp): the Board follows a game of
    // a channel, leaves it for another game; the Board's card; an engine's line.
    [[nodiscard]] bool tvOnBoard() const;
    void leaveTvBoard();
    void drawTvBoardCard();
    void drawTvEngineLine(const EngineEntry& e);  // on an engine's card: the Bots and Computer channels in the mosaic
    // A side as the tiles and the Board name it: Lichess's AI by its level, else as the PGN does.
    [[nodiscard]] static std::string tvName(const std::string& name);
    [[nodiscard]] std::vector<std::string> ownLichessIds();  // the user's account and their bot's, lowercase
    // Back to the mosaic the Board's game came from: its round, the followed players, a channel.
    void backToMosaic();
    [[nodiscard]] bool boardBackToMosaic() const;  // the Board's game came from a mosaic still there
    // Lichess's arenas and Swiss tournaments (#95, mockup M13, board 8): a module of its own (lichess_arenas_page.hpp,
    // #107), made by initChessModules(): the Lichess page's card, a tournament followed in the mosaic, one joined and
    // played from the Play page's "On Lichess" part under #48's lock, held between two games while the user is in the
    // arena (point 18) until Pause (Alt+P), a Swiss's rounds and their notice, a finished Swiss kept in a database.
    std::unique_ptr<LichessArenasPage> arenas_;
    // Its hooks in fastchess-gui's pages, which do not include its header (app_chess.cpp): in the arena, between two
    // games too, every aid locked (the question when closing, the reports); a Swiss's next round at the window's
    // corner.
    [[nodiscard]] bool arenaHoldsAids() const;
    void drawSwissNotice();
    int online_part_ = -1;  // the "On Lichess" part: 0 its games, 1 the tournaments; -1 not read yet
    // A tournament on the user's own Lichess broadcast (#51, mockup M8, board "Moteurs"): the sheet that makes it; the
    // account's token once it may create broadcasts (study:write, asked then), else the one pasted on the Broadcast
    // page.
    bool cast_sheet_ = false;
    std::array<char, 96> cast_name_{};
    bool cast_public_     = false;
    bool cast_after_link_ = false;  // the permission granted, the broadcast made
    [[nodiscard]] std::string broadcastToken() const;
    void openCastSheet();
    void startCast();
    void pollCast();
    void drawCastSheet();
    void drawCastBanner();
    // Preparing a game against an opponent (#52, mockup M8, board "Prep"): their games of the last year into "Lichess ·
    // opponent", their level; then, from that database's tree, what they play and the user's repertoires against it.
    struct Prep {
        std::string opponent;
        std::size_t index = SIZE_MAX;  // their database
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<lichess::SyncProgress> progress;
        std::future<lichess::SyncReport> sync;
        lichess::Failure error;  // why their games did not come: Lichess's, or the database's own words
        std::future<lichess::Answer<lichess::Profile>> profile_job;
        std::optional<lichess::Profile> profile;
        lichess::Failure profile_error;
        uint64_t synced = 0;    // the syncs ended: the dossier made again after each (#90)
        std::string last_sync;  // the day their database last took games ("2026-11-20"), empty when it never did
    };
    std::optional<Prep> prep_;
    std::array<char, 40> prep_name_{};
    bool prep_focus_     = false;
    bool prep_prefilled_ = false;
    // The same for an opponent who plays on chess.com (#236, mockup M38): their last twelve months without bullet into
    // "chess.com · opponent", their ratings.
    struct ChesscomPrep {
        std::string player;
        std::string folder;  // their database's
        bool made = false;   // for them: taken away again when nothing comes (no such player)
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<chesscom::PrepProgress> progress;
        std::future<chesscom::PrepReport> job;
        NetFailure error;     // why their games did not come
        std::string refused;  // the database's own words
        bool cancelled = false;
        std::future<chesscom::StatsAnswer> stats_job;
        std::optional<chesscom::Stats> stats;
        uint64_t synced = 0;  // the requests ended: the dossier made again after each
    };
    std::optional<ChesscomPrep> chesscom_prep_;
    std::array<char, 64> chesscom_prep_name_{};
    bool chesscom_prep_focus_ = false;
    void startChesscomPrep(const std::string& player);
    void takeChesscomPrep();                           // its games in the database: what came kept
    void openChesscomPrep(const std::string& player);  // and their dossier
    void drawChesscomPrepInput();                      // "Prepare a game against", their chess.com name
    void startPrep(const std::string& opponent);
    void pollPrep();
    void drawPrepCard();
    // A player's dossier (#90, mockup M13, board 3; view_dossier.cpp, dossier.hpp), in place of the page it is opened
    // from, Esc going back to it: from a name of the game list (its right button), a game's preview, a FIDE card, the
    // Lichess page's "Prepare a game against" (its Lichess source ticked) and Ctrl+K. Made again in the background at
    // each opening, from the databases as they are; kept while the Board page shows one of its games or lines.
    struct DossierState {
        study::DossierSubject subject;
        Page over     = Page::Databases;  // the page it shows in place of
        bool shown    = true;
        int tab       = 0;
        int tab_shown = -1;
        // Its sites ticked: their account's games there (#52's sync, #236's months), their level.
        bool lichess = false, chesscom = false;
        bool asking     = false;                // no one yet: the name of a chess.com player to type (Ctrl+K)
        bool more_lines = false;                // the Online tab's
        uint8_t speeds  = study::EVERY_SPEED;   // the online games' that show, a click on a speed changing them
        std::future<DossierOnline> online_job;  // what they say, made again for other speeds
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<study::DossierProgress> progress;
        std::future<DossierReport> job;
        std::optional<DossierReport> report;
        bool remake = false;                                                 // made again once the job running ends
        std::vector<std::pair<std::filesystem::path, std::string>> folders;  // the sources' databases, in order
        std::shared_ptr<const std::vector<BoardOrigin::Listed>> listed;      // its games as the Board's list
        // A choice kept for the next one: a namesake, an account; tables put back (Ctrl+Z).
        std::optional<DossierNamesake> keep_namesake;
        std::optional<std::pair<study::Site, std::string>> link;
        std::vector<std::pair<std::filesystem::path, study::PlayerTable>> restore;
        std::vector<std::pair<std::filesystem::path, study::PlayerTable>> undo;  // before the last choice kept
        std::optional<study::DossierSubject> undo_subject;
        int namesake         = 0;  // the namesake chosen with ↑ ↓
        bool namesakes_aside = false;
        std::optional<study::Site> typing;  // "+ Lichess…", "+ chess.com…": their account's name being typed
        bool typing_focus = false;
        std::array<char, 64> typed{};
        std::string said;     // the choice just kept, and Ctrl+Z
        uint64_t synced = 0, chesscom_synced = 0;  // the Lichess sync and the chess.com months it was last made after
        // Their style (#174, mockup M32, Style; view_dossier_style.cpp): made in the background once the dossier is,
        // from its games and a sample of its databases' games (study/style.hpp); none while it is made, or cancelled.
        std::optional<study::DossierStyle> style;
        std::string style_error;  // why it could not be made
        bool style_cancelled = false;
        // Their moves (#175, mockup M32, Quality; view_move_quality.cpp): read once the tab shows, from the games of
        // the databases (the online ones left out, as their style).
        std::unique_ptr<QualityView> quality;
        // A line's games in several databases: which one's list they go to (a menu at the cursor).
        std::vector<uint32_t> pick_games;
        std::string pick_said;
        bool pick_open = false;
        // The places played (#225): their games of the databases by country, read once the overview shows them.
        struct Places {
            const study::Dossier* of = nullptr;
            std::vector<std::pair<std::string, uint64_t>> countries;  // the most games first
            std::vector<std::vector<uint32_t>> games;                 // each country's, in Dossier::games
            uint64_t games_read = 0, without = 0;
        };
        Places places;
        bool places_focus = false;  // Ctrl+K "The places played": the card brought into sight
    };
    std::optional<DossierState> dossier_;
    // `lichess`, `chesscom`: the site ticked, its games asked for.
    void openDossier(study::DossierSubject subject, bool lichess = false, bool chesscom = false);
    void startDossier();
    void pollDossier();  // each frame: the job that ended, the Lichess source's games that came
    void drawDossier();
    void drawDossierOverview();
    void drawDossierOpenings();
    void drawDossierRating();
    void drawDossierStyle();
    void drawDossierMoves();  // #175
    void drawDossierOnline();
    [[nodiscard]] bool dossierLocked() const;  // the user plays them now, on Lichess or on chess.com (fair play)
    void drawDossierSite(study::Site site);  // a site among what it is made of
    [[nodiscard]] const ChesscomPrep* chesscomPrepOf(const std::string& player) const;
    // Their lines with a colour, `most` of them, a click opening one.
    void drawDossierLines(const study::DossierFigures& figures, bool white, std::size_t most);
    // Their style made in the background from the dossier just made; the sample of its databases' games kept for the
    // next dossier of the same databases (their folders and generations), as the tournaments' lists are.
    struct DossierStyleState : study::JobProgress {};
    Job<study::DossierStyle, DossierStyleState> dossier_style_job_{jobs_};
    struct StyleSampleKept {
        std::vector<std::pair<std::filesystem::path, uint64_t>> of;
        std::shared_ptr<const study::StyleSample> sample;
    };
    std::optional<StyleSampleKept> style_sample_;
    std::vector<std::pair<std::filesystem::path, uint64_t>> style_sample_of_;  // what the job running samples
    void startDossierStyle();
    // Games of the dossier (in its games) in the list of their database, or of the one chosen among theirs.
    void dossierGamesInList(const std::vector<uint32_t>& games, std::string said);
    void drawDossierPick();    // the menu of dossierGamesInList(), when the games are in several databases
    void drawDossierPlaces();  // the overview's card of the places played (#225)
    void drawDossierGaps(const std::vector<DossierGap>& gaps, const char* how);
    void openDossierGame(std::size_t index);                                  // on the Board, the dossier as its list
    void openDossierLine(const std::vector<std::string>& moves, bool white);  // the Tree tab on their games
    // Those of its games in the list of their database (`source`, in the dossier's sources), said "Only {said}"; Esc
    // on that list goes back to the dossier.
    void dossierInList(std::size_t source, std::vector<study::GameId> ids, std::string said);
    std::string dossier_list_said_;  // what the list the dossier opened says: while it shows them, Esc goes back
    // A name of the game list or of a game's preview: its dossier, the table's player when it is one.
    void openDossierOf(const study::Snapshot& snapshot, uint32_t name_id);
    // The quality of the moves over many games (#175, mockup M32, Quality; view_move_quality.cpp, move_quality.hpp,
    // quality_job.hpp), read in three places: a tournament's crosstable ("Their moves", a tab), the report on a
    // database or a filter (its most present players), a player's dossier ("Their moves", Alt+5). One analysis in
    // the background for the three, the reviews kept and the games' own [%eval] serving first.
    struct QualityRead {
        std::shared_ptr<const QualityAsk> ask;
        QualityTable table;
    };
    struct QualityView {
        std::string place;                      // what the analysis says it analyses: "the games of Spring Open 2025"
        std::vector<std::string> names;         // the subjects', as shown (a report's: once read)
        std::shared_ptr<const QualityAsk> ask;  // made at once (a crosstable, a dossier)
        std::function<QualityAsk(const std::atomic<bool>&)> make;  // else in the background (a report)
        std::unique_ptr<Job<QualityRead, study::JobProgress>> reading;
        std::optional<QualityRead> read;
        uint64_t version = ~uint64_t{0};  // quality_version_ when it was read
        double read_at   = -100;          // ImGui's time it was last asked
        double took      = 0;             // what that reading took, in seconds
        bool settings    = false;         // "Change the engine or the time…" open
        std::size_t row  = 0;             // the table's line chosen (↑ ↓; D opens the dossier)
        bool see_cost    = false;         // the dossier's "See them"
        std::string said;                 // why the analysis could not start
    };
    [[nodiscard]] std::unique_ptr<QualityView> qualityView(std::string place, std::vector<std::string> names,
                                                           QualityAsk ask);
    void readQuality(QualityView& v);      // its games read in the background
    void followQuality(QualityView& v);    // each frame it shows: read, read again as the analysis goes on
    void startQualityJob(QualityView& v);  // its games not analysed, to the analysis (one for the three places)
    void pollMoveQuality();                // each frame: the analysis
    // A table of the subjects in `order` (their places in the view's names), with their rank and points when given;
    // "Plays like" as a column when `plays_like` (else the legend says where it is): a click on a name, or D on the
    // line chosen, opens their dossier (`dossier`).
    struct QualityLine {
        uint32_t subject = 0;
        std::string rank, points;
    };
    void drawQualityTable(QualityView& v, const std::vector<QualityLine>& lines, const char* points_head,
                          bool plays_like, const std::function<void(uint32_t)>& dossier);
    void drawQualityJob(QualityView& v);         // "Their analysed games": what is analysed, the analysis's card
    void drawPlaysLike(const QualityPlayer& p);  // the dossier's estimate, its scale, its margin; else why not
    void drawCrosstableMoves();
    void drawReportQuality();
    std::unique_ptr<QualityJob> quality_job_;
    std::string quality_job_place_;  // what it analyses: the place it was started from
    uint64_t quality_version_  = 0;  // one more at each side read and each game analysed, whatever the analysis
    uint64_t quality_job_seen_ = 0;  // the analysis's own version last polled
    std::string quality_engine_;     // the engine chosen for it; empty: the Board's analysis engine
    int quality_budget_ = 0;         // QUALITY_BUDGETS
    // The 5M (study/plays_like.hpp: the calibration is the 5M's), read once; its identity as the sums kept name it.
    std::shared_ptr<const study::Maia3Net> plays_like_net_;
    std::string plays_like_net_id_;
    [[nodiscard]] std::shared_ptr<const study::Maia3Net> playsLikeNet(std::string& id);
    int tree_dossier_request_ = -1;  // a dossier's line opened: the Tree tab on their games with White (0), Black (1)
    // Ctrl+K's "Dossier: …": the players whose names have the words typed, looked for in the background.
    struct DossierNamesJob {
        std::string of;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::future<std::vector<DossierName>> done;
    };
    std::optional<DossierNamesJob> dossier_names_job_;
    std::string dossier_names_of_;
    std::vector<DossierName> dossier_names_;
    void lookForDossierNames(const std::string& query);
    // A tournament's crosstable and standings (#92, mockup M13, board 5; view_crosstable.cpp, crosstables.hpp): a
    // database's tournaments in place of its games ("Tournaments" beside "Games" above the list), a tournament's
    // crosstable in place of the list (Esc goes back), a followed broadcast's in place of its mosaic. The lists are
    // made in the background and kept for their snapshot; each crosstable's system, tie-breaks and results set by hand
    // are kept in the profile.
    bool db_tournaments_ = false;  // the game list shows the database's tournaments
    // A list being made: its database's folder and the snapshot it reads (App's), the games gone through.
    struct DbTournamentsState {
        std::filesystem::path folder;
        uint64_t generation = 0;
        std::shared_ptr<const study::Snapshot> snapshot;
        std::chrono::steady_clock::time_point started;
        study::TournamentProgress progress;
    };
    struct TournamentsKept {
        uint64_t generation = 0;
        std::shared_ptr<const study::Snapshot> snapshot;
        std::shared_ptr<const study::TournamentList> list;
    };
    std::map<std::filesystem::path, TournamentsKept> tournament_lists_;
    std::map<std::filesystem::path, uint64_t> tournaments_failed_;  // by database: the snapshot a list failed for
    Job<study::TournamentList, DbTournamentsState> db_tournaments_job_{jobs_};
    // The list being made, none when none is.
    [[nodiscard]] const DbTournamentsState* dbTournamentsJob() const {
        return db_tournaments_job_.idle() ? nullptr : &db_tournaments_job_.state();
    }
    std::vector<std::filesystem::path> tournaments_wanted_;  // lists asked for (Ctrl+K), made one after another
    std::size_t tournament_row_ = 0;
    std::array<char, 128> tournament_filter_{};
    int tournament_sort_        = -1;  // a column; -1: by mean Elo
    bool tournament_descending_ = true;
    std::vector<std::size_t> tournaments_shown_;  // the list's rows, filtered and sorted
    std::string tournaments_shown_of_;
    // A database's list of tournaments: the one kept for its snapshot, else none and, with `start`, made in the
    // background.
    const TournamentsKept* tournamentsOf(std::size_t database, bool start);
    void pollTournaments();  // each frame: a list made, the next one asked for started
    void drawTournamentList(std::size_t database);
    // The places played (#225, mockup M32, board "Players"): the Tournaments' map, a database's games by country
    // (study/places.hpp), read in the background once for its snapshot; a click on a country, its games in the list.
    bool tournaments_map_ = false;  // the map in place of the list of tournaments
    struct PlacesState : study::JobProgress {
        std::filesystem::path folder;
        uint64_t generation = 0;
    };
    struct PlacesKept {
        std::filesystem::path folder;
        uint64_t generation = 0;
        std::shared_ptr<const study::Places> places;
    };
    std::optional<PlacesKept> db_places_;
    Job<study::Places, PlacesState> db_places_job_{jobs_};
    void pollPlaces();
    void drawTournamentsMap(std::size_t database);
    // A map of the countries played in, `games` by country code (study::WorldMap's), fitted to those with games (the
    // world when none), `size` large; the three with the most named on it, a tooltip under the mouse ("France · 812
    // games"). The code of a country with games clicked, if any.
    std::optional<std::string> drawPlacesMap(const char* id, const std::vector<std::pair<std::string, uint64_t>>& games,
                                             ImVec2 size);
    // What is chosen in a team event's or a knockout's crosstable (#164, mockup M32, Teams).
    struct EventView {
        int tab              = 0;      // a team event's Teams, Matches, Boards, Players; a knockout's Bracket, Players
        std::size_t team_row = 0;      // the standings' line chosen: its team's matches and players under them
        std::size_t game_row = 0;      // the Matches tab's game chosen
        std::size_t match    = 0;      // the bracket's match chosen (in the knockout's matches)
        bool scroll          = false;  // the line chosen brought into sight
    };
    // The crosstable shown, of a database's tournament.
    struct CrosstableView {
        std::filesystem::path folder;
        std::string database;
        study::TournamentEntry entry;
        std::string title;
        std::shared_ptr<const study::Snapshot> snapshot;  // its games'
        std::optional<study::TournamentInput> input;
        study::Crosstable table;
        CrosstableSettings settings;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::future<study::TournamentInput> job;
        uint64_t generation     = ~uint64_t{0};  // the snapshot it was read from
        bool all                = false;         // a Swiss's players all shown, not the first ten
        int tiebreak_menu       = -1;  // the tie-break whose menu is open (its place; the list's length: one more)
        bool tiebreak_menu_open = false;
        bool hand_open          = false;               // the games missing, their results set by hand
        int cell_menu_row = -1, cell_menu_entry = -1;  // a "?" clicked: its result set by hand
        bool cell_menu_open = false;
        // The games missing looked for in the user's other databases.
        std::shared_ptr<std::atomic<bool>> look_cancel;
        std::future<std::vector<FoundMissing>> looking;
        std::optional<std::vector<FoundMissing>> found;
        std::vector<MissingAsked> asked;
        std::string said;
        StoreFailure error;  // its database's, with the store's code: a damaged file offers its check (#146)
        // A team event's matches and standings, a knockout's bracket (#164), made with the crosstable.
        std::optional<study::TeamTable> teams;
        std::optional<study::KnockoutTable> knockout;
        EventView view;
        // "Their moves" (#175): the players' crosstable's tab (a team event's fifth, a knockout's third), read once
        // shown; `moves` the plain crosstable's segment chosen.
        bool moves = false;
        std::unique_ptr<QualityView> quality;
        bool quality_start = false;  // Ctrl+K "Analyse the games of this tournament": started once they are read
    };
    std::optional<CrosstableView> crosstable_;
    std::vector<Care::Undo> crosstable_undo_;  // its changes to the database, Ctrl+Z
    std::filesystem::path crosstable_undo_folder_;
    std::unique_ptr<CrosstableStore> crosstable_store_;
    CrosstableStore& crosstableStore();
    // A database's tournament (its key) shown as a crosstable: the database's list of tournaments under it.
    void openCrosstable(std::size_t database, const std::string& key);
    // The crosstable left: the reading of its games and the search for the missing ones cancelled, ending out of
    // sight (#98).
    void leaveCrosstable();
    void startCrosstable();
    void pollCrosstable();
    void remakeCrosstable();  // its settings changed: computed again from its games read
    [[nodiscard]] int crosstableDatabase();  // the shelf's index of its database, -1 when gone (its check, #146)
    void keepCrosstableSettings();
    void drawStudyCrosstable();
    void crosstableUndo();
    // The table of a crosstable, a database's or a broadcast's: a click on a game (`game` its place in the table's
    // games), on a player's name, on a game's "?" to set its result by hand.
    struct CrossClicks {
        std::optional<uint32_t> game;
        std::optional<uint32_t> player;
        std::optional<std::pair<int, int>> unknown;  // row, entry
        std::optional<int> tiebreak;                 // a heading: its place
    };
    // `teams`: a team event's, each player's team in a column of its own.
    CrossClicks drawCrossTable(const study::Crosstable& table, bool all, bool live,
                               const study::TeamTable* teams = nullptr);
    // A team event's tabs (#164, M32, Teams): its standings (a team chosen, its matches and players under them), its
    // matches board by board, each board's players, its players' crosstable; Alt+1 to Alt+4. A click on a game, a
    // player.
    CrossClicks drawTeamEvent(const study::TeamTable& teams, const study::Crosstable& table, EventView& view,
                              bool live);
    // A knockout's bracket (a column a round, a card a match, its player qualified in green) and the match chosen
    // part by part with its games; its players' crosstable; Alt+1, Alt+2.
    CrossClicks drawKnockout(const study::KnockoutTable& knockout, const study::Crosstable& table, EventView& view,
                             bool live);
    // The tabs of a team event or a knockout: true when another was chosen.
    bool drawEventTabs(EventView& view, bool team, bool moves);
    // "Their moves" (#175): a team event's fifth tab, a knockout's third.
    static constexpr int TEAM_MOVES_TAB     = 4;
    static constexpr int KNOCKOUT_MOVES_TAB = 2;
    // Ctrl+K "Crosstable of this tournament": the tournament of the list's chosen game, else of the Board's; its
    // database's list made first when it is not.
    [[nodiscard]] std::optional<std::pair<std::size_t, study::GameId>> gameForCrosstable();
    void openCrosstableOfGame(std::size_t database, study::GameId id);
    std::optional<std::pair<std::filesystem::path, study::GameId>> crosstable_of_game_;  // waiting for its list
    int crosstable_tab_request_ = -1;  // --focus crosstable-tab=N: the tab a crosstable opens on
    // The menu of a tie-break heading: put first, moved, replaced, removed, FIDE's again. True when changed.
    bool crossTiebreakMenu(std::vector<study::Tiebreak>& order, int index, const study::Crosstable& table, bool custom,
                           bool& reset);
    void drawCrossTiebreakLine(const study::Crosstable& table, bool& open, int& index);
    // A followed broadcast's crosstable (#92), in place of its mosaic: its games, those being played among them, and
    // the rounds it kept in the "Broadcasts" database.
    bool broadcast_crosstable_ = false;
    struct LiveCrosstableState {
        std::string key;  // the followed round's
        uint64_t changes          = ~uint64_t{0};
        uint64_t saved_generation = ~uint64_t{0};
        double made_at            = -100;  // ImGui's time
        LiveCrosstable input;
        study::Crosstable table;
        CrosstableSettings settings;
        int tiebreak_menu       = -1;
        bool tiebreak_menu_open = false;
        std::optional<study::TeamTable> teams;  // a team event's, a knockout's (#164)
        std::optional<study::KnockoutTable> knockout;
        EventView view;
    };
    LiveCrosstableState live_crosstable_;
    void drawBroadcastCrosstable();  // of the round the mosaic shows
    // Ctrl+K's "Crosstable: …": the tournaments of the user's databases whose names have the words typed.
    std::vector<CrosstableName> crosstable_names_;
    std::string crosstable_names_of_;  // the words and lists they were found for
    // --focus crosstable=WORDS[@DATABASE]: the tournament to open once its database's list is made.
    std::optional<std::pair<std::string, std::string>> crosstable_request_;
    void lookForCrosstableNames(const std::string& query);
    // "Games | Tournaments" above a database's list: true when changed.
    bool drawListSwitch();
    // The opening report of a position (#91, mockup M13, board 4; view_opening_report.cpp, opening_report.hpp), in
    // place of the page it is opened from (the Board page's Tree tab, a line of the Openings page, Ctrl+K), Esc going
    // back to the position. Made again in the background at each opening from the Tree tab's databases, section by
    // section: its moves and main lines, structures and plans, key games and novelties; then its moves' evaluations
    // (Lichess's kept offline, the analysis' engine) and its summary (the assistant's model held to the figures, the
    // templates otherwise). Lichess's sources are asked as the Tree tab asks them, when ticked.
    struct OpeningReportState {
        Page over  = Page::Board;
        bool shown = true;
        int tab = 0, tab_shown = -1;
        chess::Board board;             // its position
        std::vector<chess::Move> path;  // the moves from the start that lead there, when it comes from the start
        std::string fen;
        std::string opening;             // "D36 Queen's Gambit Declined: Exchange Variation", empty when not named
        std::vector<ReportBase> bases;   // the databases whose opening tree covers their games
        std::vector<std::size_t> stale;  // the user's databases whose tree does not (shelf indexes)
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<study::ReportProgress> progress;
        std::shared_ptr<ReportShared> shared;
        std::future<void> job;
        uint64_t serial = 0;
        std::optional<study::OpeningReport> report;
        bool cancelled = false;
        // Lichess's sources, ticked: the masters, Lichess's players (the Tree tab's speeds and ratings).
        bool masters = false, players = false;
        std::array<std::optional<lichess::Explorer>, 2> lichess;  // their answers, when they came
        std::array<int64_t, 2> lichess_when{};                    // an answer kept from before (offline): its date
        std::array<std::optional<lichess::Failure>, 2> lichess_failure;  // why Lichess did not answer, as it failed
        // The moves as shown: the databases', with Lichess's sources ticked.
        std::vector<ReportRow> rows;
        std::string rows_of;
        // The evaluations of the moves shown.
        std::shared_ptr<std::atomic<bool>> evals_cancel;
        std::shared_ptr<std::atomic<int>> evals_done;
        std::future<std::vector<std::optional<ReportEval>>> evals_job;
        std::string evals_of, evals_error, evals_engine;
        int evals_total = 0;
        std::vector<std::optional<ReportEval>> evals;
        bool evals_offline = false;  // Lichess's evaluations kept offline answered some
        // The summary.
        std::shared_ptr<std::atomic<bool>> summary_cancel;
        std::shared_ptr<std::atomic<int>> summary_done;
        std::future<ReportSummary> summary_job;
        std::optional<ReportSummary> summary;
        std::string summary_of;
        int summary_total    = 0;
        uint32_t round       = 0;
        bool templates_shown = false;
        // ↑ ↓ and Enter on the moves, as in the Tree tab.
        int row     = -1;
        bool scroll = false;
        // "To the repertoire": what was added, and Ctrl+Z.
        std::string said;
        std::optional<std::pair<std::size_t, GameTree>> undo;
        bool locked      = false;  // stopped by a live game on Lichess: made again at its end (R17)
        bool engine_card = false;  // the first-need card for an engine, opened from the state that lacks one
        bool drawn       = false;  // drawn since it was shown: the keyboard cursor of the page before hidden first
        int pieces_map   = 0;      // the Character tab's map: White's knights, bishops, then Black's (#173)
    };
    std::optional<OpeningReportState> opening_report_;
    int tree_online_source_ = -1;  // the Tree tab's Lichess source shown (0 the masters, 1 Lichess's players), -1 none
    // The report of the Board page's position, in place of `over`.
    void openOpeningReport(Page over);
    void startOpeningReport();
    void pollOpeningReport();  // each frame: the sections made, the evaluations, the summary, Lichess's answers
    void drawOpeningReport();
    void drawReportLines();
    void drawReportShapes();
    void drawReportKeyGames();
    void drawReportNovelties();
    void drawReportCharacter();
    void drawReportSummary();
    void drawReportStates();  // what the report lacks, and what fixes it
    // The report's Lichess source (0 the masters, 1 Lichess's players): its answer asked as the Tree tab asks it.
    void askReportLichess(int source);
    void reportToRepertoire();
    // Games of the report: on the Board page (one, at the report's position) or in the list of their database.
    void openReportGame(const study::ReportGame& game);
    void reportGamesInList(const std::vector<study::ReportGame>& games, std::string said);
    // The Export sheet (#93, mockup M13, board 6; view_export.cpp, export_sheet.hpp, publish_*.hpp), in place of the
    // page it is opened from (over a dossier or a report too), Esc going back and Enter saving: the preview on its left
    // as the file will be, the format chosen last time, each format's settings kept (export.json). The Board page's
    // game as a replayable HTML page, a diagram of its position (PNG or SVG; Ctrl+Shift+C copies it from anywhere on
    // the page), an animated GIF, a PDF; a database's game or its filter's games as a page or as PGN, the table's names
    // written in them on request; a repertoire, a dossier, an opening report or a crosstable printed, or as a page.
    // Nothing leaves the machine.
    struct ScoreSource;
    struct VideoExport;
    struct ExportSheet {
        enum class Subject { Board, Database, Repertoire, Dossier, Report, Crosstable, Exercises, ScoreSheets };
        Subject subject = Subject::Board;
        Page over       = Page::Board;
        std::string subject_text;  // "Moreau – Lindqvist, Autumn Open 2026, round 9"
        std::string stem;          // the files' name: "moreau-lindqvist-2026"
        std::vector<ExportFormat> formats;
        // A game: the Board page's, or the database's chosen one; the position the diagram and the GIF show.
        publish::HtmlGame game;
        // Its media folder when it has a video (#186): its page is then a folder, the video beside it.
        std::filesystem::path media_folder;
        bool video = false;
        std::vector<int> key_plies;
        // A database's games: its filter's, and the one chosen.
        std::filesystem::path folder;
        std::shared_ptr<const study::Snapshot> snapshot;
        std::vector<study::GameId> ids;
        study::GameId chosen = 0;
        bool all             = false;  // the filter's games, not the chosen one
        // With the filter's games (the page, PGN): what the sheet says of them, their file's name, the page's title.
        std::string all_text, all_stem, all_title;
        // The database's introduction (#163): a PGN of the filter's games begins with it, a game without moves.
        std::optional<study::PgnIntroduction> intro;
        int repertoire = -1;
        std::optional<publish::Document> document;  // a report's, made at the opening
        std::array<char, 160> caption{};
        int gif_from = 0, gif_to = -1;
        // The positions published together (#214, view_export_sheet.cpp): where they may come from, the one chosen for
        // a worksheet and for the diagrams, and what it gives: all of them, those left out, those kept in their order.
        struct PositionSource {
            enum class Kind { Shown, Found, Marked, Every, Collection, Mistakes };
            Kind kind = Kind::Shown;
            std::string id;  // a collection's
            std::string label;
            std::size_t count = 0;  // 0: said once read
        };
        std::vector<PositionSource> sources;
        std::size_t sheet_source = 0, diagram_source = 0;
        std::shared_ptr<const std::vector<study::SearchHit>> found;  // the positions the list's search found
        std::vector<publish::SheetPosition> positions, chosen_positions;
        std::set<std::size_t> left_out;
        std::string positions_of, order_of;
        uint32_t shuffle = 1;
        bool choosing    = false;  // the positions ticked, in place of the preview
        std::array<char, 120> sheet_title{};
        // An event's games for its score sheets (view_export_tables.cpp), a video being made (view_export_video.cpp).
        std::shared_ptr<ScoreSource> score;
        int qr = 0;                        // the diagram's QR code: 0 not shown, 1 the position's, 2 the game's
        std::optional<bool> page_details;  // the page's settings unfolded; at first for a document, not a worksheet
        std::array<char, 60> page_name{};  // the name a style is kept under
        bool naming = false;
        // The previews, made again when what they show changes.
        ImTextureID texture = ImTextureID_Invalid;
        int texture_w = 0, texture_h = 0;
        std::string texture_of;
        std::vector<publish::Page> pages;
        std::string pages_of;
        int page = 0;
        std::string text_preview, text_of;
        uint64_t estimate = 0;  // the file's weight, estimated
        std::string estimate_of, estimating;
        std::string gif_key;  // what the GIF's estimate is of
        std::future<uint64_t> estimate_job;
        // Saving in the background: a GIF, a page of many games or a folder of them, the PGN of many games.
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<std::atomic<int>> done, total;
        std::future<std::string> job;  // its error, empty when written
        std::filesystem::path saving;
        enum class Problem { None, Folder, Empty, NoReader };
        Problem problem = Problem::None;
        std::string said, error;
        std::filesystem::path saved, problem_path;  // the last file or folder written; the folder refused
        std::filesystem::path unwritten;            // the file `error` could not write: its folder offered (#146)
        int split        = 0;      // past MAX_GAMES_PER_PAGE games: 0 not chosen, 1 a page per game, 2 the first ones
        bool focus_range = false;  // "Only from … to …": the GIF's first move chosen
    };
    std::optional<ExportSheet> export_;
    std::vector<ImTextureID> export_old_textures_;  // freed at the next frame, its drawing done
    ExportSettings export_settings_;
    bool export_settings_loaded_ = false;
    std::shared_ptr<const publish::PieceShapes> export_pieces_;  // the pieces in use as shapes, made at their first use
    std::string export_pieces_of_;
    FileOpener open_file_ = openInSystem;  // a file in the system's program for it: the tests replace it
    ExportSettings& exportSettings();
    void keepExportSettings();
    std::shared_ptr<const publish::PieceShapes> exportPieces();
    publish::DocumentLook exportLook();
    void openBoardExport(int format = -1);
    // Its game's video, lesson or pictures (#186): its page is a folder.
    [[nodiscard]] static bool exportHasVideo(const ExportSheet& e) { return e.video; }
    [[nodiscard]] static bool mediaHasVideo(const std::filesystem::path& folder, const GameTree& tree);
    void openDatabaseExport(bool all, int format = -1);  // the Databases page's chosen game, or its filter's games
    void openRepertoirePrint(std::size_t index);
    void openDossierExport(bool html);
    void openReportExport(bool html);
    void openCrosstableExport(bool html);
    void showExport(ExportSheet sheet, int format);
    void closeExport();
    void drawExport();
    void drawExportPreview(float width);
    void drawExportOptions();
    void drawExportProblems();
    void pollExport();
    void exportSave();  // Enter, "Save…": the system's dialog, then exportTo()
    void exportTo(const std::filesystem::path& path);
    void openWorksheet(const std::string& collection);  // a collection's, or the user's mistakes' (empty)
    void findPositionSources(ExportSheet& sheet);
    [[nodiscard]] const ExportSheet::PositionSource* positionSource() const;  // the format's
    [[nodiscard]] bool exportSeries() const;  // the diagrams of several positions, not of the one shown
    void readExportPositions();
    [[nodiscard]] publish::SheetOptions sheetOptions(bool captions);
    [[nodiscard]] std::vector<publish::Page> exportPages();  // a worksheet's, or the document's
    [[nodiscard]] std::string exportTitle();
    [[nodiscard]] std::string exportPdf();
    void saveSeries(const std::filesystem::path& where);  // numbered pictures in a new folder there
    void saveSeriesPage();                                // one PDF of them: the dialog, then writeSeriesPage()
    void writeSeriesPage(const std::filesystem::path& file);
    void drawPositionSources();
    void drawPositionChoice(float width);
    void drawSeriesPreview(float width);
    void drawSheetOptions();
    // How the pages are laid out (#221, view_export_pages.cpp): each kind of document its own style, the header and
    // the paper everyone's.
    [[nodiscard]] std::string pageKind() const;
    [[nodiscard]] publish::PageSetup pageSetup(const std::string& title);
    [[nodiscard]] std::string pageStyleKey();  // what the preview was made with
    void drawPageStyle();
    // A game in words (#221, view_export_text.cpp): a Word file, what is pasted, plain text; its QR code.
    [[nodiscard]] publish::Document textDocument();
    void drawTextPreview(float width);
    void drawTextOptions();
    void copyText(bool formatted);
    [[nodiscard]] std::string qrAddress(bool game);  // empty: none can be made of it now
    void drawQrOptions();
    void saveQr();
    void writeQr(const std::filesystem::path& file);
    // A repertoire as tables, an event's score sheets (#221, view_export_tables.cpp).
    void drawTheoryOptions();
    void openScoreSheets(bool event);  // the crosstable's event, or blank ones
    void drawScoreOptions();
    [[nodiscard]] std::vector<publish::Page> scorePages();
    // A game as a video (#222, view_export_video.cpp).
    void drawVideoPreview(float width);
    void drawVideoOptions();
    void startVideo(const std::filesystem::path& file);
    // The video being made, or the last one: it goes on when the sheet closes, and waits while a tournament plays here.
    std::shared_ptr<VideoExport> video_making_;
    void pollVideoExport();
    [[nodiscard]] publish::VideoGame videoGame();
    [[nodiscard]] publish::VideoOptions videoOptions();
    void exportPrint();  // "Open to print": the PDF in the profile, opened in the system's reader
    void copyDiagram();  // Ctrl+Shift+C: the Board page's position as an image in the clipboard
    [[nodiscard]] publish::DiagramSpec exportDiagramSpec() const;
    [[nodiscard]] publish::GifOptions exportGifOptions() const;
    [[nodiscard]] publish::Document exportDocument();  // the PDF's: the game's, or the report's
    [[nodiscard]] std::string exportFileName(ExportFormat format) const;
    [[nodiscard]] bool exportAll() const;  // the filter's games, for the format chosen (the page, PGN)
    [[nodiscard]] std::vector<publish::HtmlGame> exportGames(std::size_t most) const;  // a database's, read
    // A Lichess link pasted (#47, mockup M8, board "Lien"): its card, then its games coming into a database.
    struct LinkCard {
        lichess::Link link;
        std::string url;       // as pasted
        bool to_base = false;  // into a database rather than on the board
        bool follow  = false;  // a round followed live
        int base     = -1;     // the database chosen; -1: the one by default, made when missing
        std::future<lichess::Answer<std::string>> pgn;  // a game's or a chapter's, asked at once
        std::shared_ptr<std::atomic<bool>> cancel = std::make_shared<std::atomic<bool>>(false);  // of `pgn`
        std::optional<lichess::Answer<std::string>> got;
    };
    std::optional<LinkCard> link_card_;
    void closeLinkCard();  // put away: its game no longer asked, the question ending out of sight (#98)
    struct LinkJob {
        lichess::Link link;
        std::size_t index = 0;  // the database's
        std::string name;
        std::shared_ptr<std::atomic<uint64_t>> games = std::make_shared<std::atomic<uint64_t>>(0);
        std::shared_ptr<std::atomic<bool>> cancel    = std::make_shared<std::atomic<bool>>(false);
        std::future<lichess::LinkImport> result;
        bool done = false;
        std::string said;  // its outcome
    };
    std::optional<LinkJob> link_job_;
    // The linked account on the Home page (#46, mockup M8): its profile, kept a day, read again when ten minutes old
    // (askLichessProfile(), #111); a speed's figures.
    Refreshing<lichess::Profile> lichess_profile_{jobs_, lichess::PROFILE_EVERY, Refresh::WhenStale};
    bool lichess_profile_loaded_ = false;
    int lichess_speed_           = 1;  // the speed whose figures show: blitz
    std::map<std::string, lichess::Answer<lichess::PerfFigures>> lichess_figures_;
    std::future<std::pair<std::string, lichess::Answer<lichess::PerfFigures>>> lichess_figures_job_;
    void pollLichessProfile();  // once a frame: the account changed, the copy kept on disk, an answer that came
    // The profile asked of Lichess when what is shown is ten minutes old, once in ten minutes at most: the Home page's
    // card, the Play page's line, the arenas' conditions and the puzzles' rating ask it alike.
    void askLichessProfile();
    void drawLichessAccountPanel();
    // Fair play (#48, mockup M8, board "Fairplay"): the user's games in progress on Lichess. A live one locks every
    // aid on every position; a correspondence game the engine, the cloud, the tables and the assistant on the whole of
    // a line that passes through its position.
    std::vector<lichess::PlayingGame> lichess_playing_;
    std::future<lichess::Answer<std::vector<lichess::PlayingGame>>> lichess_playing_job_;
    std::chrono::steady_clock::time_point lichess_playing_asked_{};
    bool lichess_playing_ask_now_   = false;  // the Home page showed: looked at again if it was a while ago
    int lichess_playing_home_frame_ = -10;    // the frame that drew the Home page's list last
    std::unique_ptr<lichess::EventListener> lichess_events_;  // with the right to read challenges, or to play (#84)
    std::chrono::steady_clock::time_point lichess_events_opened_{};  // when it opened last
    std::string lichess_playing_token_;                       // the token the games were asked with
    void pollLichessPlaying();
    // Those by correspondence on chess.com (#238, mockup M39; view_chesscom_daily.cpp), of every account of the user's
    // there: asked for once the ratings are shown (the same first click), when the Home page shows and every ten
    // minutes while one lasts; the last lists kept in the profile, and the lock with them.
    std::vector<chesscom::DailyGames> chesscom_daily_;
    std::future<std::vector<chesscom::DailyAnswer>> chesscom_daily_job_;
    std::chrono::steady_clock::time_point chesscom_daily_asked_{};
    bool chesscom_daily_ask_now_ = false;  // the Home page showed, or the user comes back from chess.com
    bool chesscom_visited_       = false;  // a game opened on chess.com from here: looked at again on the way back
    bool chesscom_left_          = false;  // and the window left for it
    int chesscom_daily_frame_    = -10;    // the frame that drew the Home page's list last
    bool chesscom_daily_all_     = false;  // every game in the list, not the first five
    NetFailure chesscom_daily_failure_;    // why the last request gave nothing
    std::map<std::string, int64_t> chesscom_ended_;  // the games that left the lists, not added yet: when, by account
    void loadChesscomDaily();
    void saveChesscomDaily();
    void pollChesscomDaily();
    void drawChesscomDaily();                             // the list, in the Home page's chess.com card
    void openDailyGame(const chesscom::DailyGame& game);  // on the Board, at its position
    void visitChesscom(const chesscom::DailyGame& game);  // its page, in the browser
    [[nodiscard]] bool playingOnChesscom(const std::string& opponent) const;
    // The user's games in progress on both sites, of the rules of a board: chess and Chess960, or one variant's.
    [[nodiscard]] std::vector<const lichess::PlayingGame*> gamesPlayed(
        study::Variant variant = study::Variant::Standard) const;
    [[nodiscard]] const chesscom::DailyGame* chesscomGame(const lichess::PlayingGame* game) const;  // when it is one
    [[nodiscard]] const lichess::PlayingGame* liveGameOn() const;
    // The last ply of `line`, up to `last`, whose position is a correspondence game's now, -1 when none; `game` set to
    // that game.
    [[nodiscard]] int correspondencePly(const ReplayGame& line, bool chess960, int last,
                                        const lichess::PlayingGame** game = nullptr) const;
    // The same of any game being played, live ones too.
    [[nodiscard]] int playingPly(const ReplayGame& line, bool chess960, int last, const lichess::PlayingGame** game,
                                 bool live_too) const;
    // The game whose line the board shows, for what leaves the machine (#54): any game being played, live or not,
    // whose position is on the line shown, or on the main line when the position shown is one of its; with
    // `whole_game`, anywhere on the main line. The rest stays possible during a live game.
    [[nodiscard]] const lichess::PlayingGame* toLichessLock(bool whole_game) const;
    // The game that locks the board: a live one; a correspondence game whose position is on the line shown, or on the
    // main line when the position shown is one of its; with `whole_game`, anywhere on the main line.
    [[nodiscard]] const lichess::PlayingGame* fairPlayLock(bool whole_game) const;
    [[nodiscard]] bool aidsLocked() const { return fairPlayLock(false) != nullptr; }  // on the board's position
    [[nodiscard]] bool gameLocked() const { return fairPlayLock(true) != nullptr; }   // on the whole game
    void drawFairPlayBanner(bool whole_game = false);
    // A Lichess bot for one of the user's engines (#85, mockup M12, board 6): a module of its own
    // (lichess_bot_page.hpp, #107), made by initChessModules(): on the Engines page, an engine's card gets "On Lichess,
    // as a bot" (the bot's account, its checks, the upgrade, its rules, online and offline); online, its own event
    // stream brings the challenges, its game is played by the engine, followed on the Board, and brought into "Lichess
    // · <bot>" at its end. The user's own account and games stay apart.
    std::unique_ptr<LichessBotPage> bot_;
    // Its hooks in fastchess-gui's pages, which do not include its header (app_chess.cpp): its part of an engine's card
    // (Enter the Lichess analysis part's when it shows a button of its own, #96); the Tournaments page's card; its
    // engine's threads while it plays, in the core budget; the Board following its game, ended or not (its card), the
    // game being played (its moves the engine's alone), its players' ratings and clocks on the strips, the Board left
    // for another game; its live game, which closing RookStudio would lose on time: asked first.
    void drawBotPart(const EngineEntry& e);
    void drawBotRunning(bool home);
    [[nodiscard]] int botThreads() const;
    [[nodiscard]] bool botOnBoard() const;
    [[nodiscard]] bool botShown() const;
    void drawBotGameCard();
    [[nodiscard]] const lichess::BoardState& botGame() const;
    [[nodiscard]] std::optional<std::string> botStripClock(chess::Color side) const;
    void leaveBotBoard();
    [[nodiscard]] bool botLive() const;
    bool quit_bot_open_ = false;  // closing during a live game of the bot's: asked first
    bool quit_bot_said_ = false;
    void drawQuitBot();
    // One of the user's engines offered to lichess.org's analysis board (#96, mockup M13, board 9; lichess_engine.hpp,
    // view_lichess_engine.cpp). On an engine's card, "On lichess.org, for the analysis": its name at Lichess, the
    // machine (this one, or one of Settings > Machines), its threads and memory at most; engine:read and engine:write
    // asked the first time (#45's way); then the engine registered (one request with the token, a secret drawn here and
    // kept in lichess-engines.json, readable by its owner alone) and served while RookStudio is open: the work host
    // asked with the secret alone, each request answered by the engine, its lines streamed. Each frame its guards: a
    // tournament's threads first, the bot's game's, the user's live game (paused), their correspondence games'
    // positions (answered empty). The Lichess page lists them ("Your engines on lichess.org"), the Home page and the
    // Tournaments page show them while they serve; the service resumes at the start if it served when RookStudio
    // closed.
    std::optional<std::vector<lichess::OfferedEngine>> offers_;
    std::vector<lichess::OfferedEngine>& offers();  // read once
    lichess::OfferedEngine* offerOf(const std::string& engine);
    void saveOffers();
    struct OfferForm {  // the card's fields while they are open
        std::string engine;
        std::array<char, 256> name{};
        std::string machine;
        int threads = 1, hash_mb = 256;
        bool asked = false;  // "Offer to Lichess…" pressed: the permissions asked, or the registration made
    };
    std::optional<OfferForm> offer_form_;
    std::string offer_after_link_;  // the engine registered once the account is linked with the permissions
    struct OfferCall {              // a request about a registration, under way
        std::string engine;
        enum class Kind { Register, Update, Withdraw } kind = Kind::Register;
        std::future<lichess::Answer<lichess::ExternalEngine>> result;
        std::future<lichess::Failure> withdrawn;
        lichess::OfferedEngine offer;  // what it registers, its secret drawn
    };
    std::vector<OfferCall> offer_calls_;
    // By engine: why the last request about it gave nothing, Lichess's failure or a problem of the program's own (kept
    // as such: worded where it is shown, lichess::gaveNothing()).
    std::map<std::string, lichess::Failure> offer_errors_;
    struct LichessService {
        std::unique_ptr<lichess::EngineService> service;
        lichess::ServiceStatus status;
        uint64_t version = 0;
        EngineEntry engine;  // as it runs: here, or on its machine
    };
    std::map<std::string, LichessService> services_;               // by engine, those in service
    std::map<std::string, lichess::ServiceStatus> service_ended_;  // why a service ended by itself, by engine
    bool offers_resumed_ = false;                                  // those in service at the last close, started
    bool offers_dirty_   = false;                                  // today's counts to write
    std::chrono::steady_clock::time_point offers_written_{};
    bool lichess_engine_enter_ = false;  // the card's form takes Enter this frame (not the bot's Put online)
    std::string service_stop_;           // "Stop the service" pressed while a card drew it: stopped at the next frame
    void pollLichessEngines();
    void openOfferForm(const EngineEntry& e);
    void offerEngine(const std::string& engine);  // the form's "Offer to Lichess…": the permissions, then the request
    void startService(const std::string& engine);
    void stopService(const std::string& engine);  // "Stop the service": not serving at the next start either
    void withdrawOffer(const std::string& engine);
    void registerAgain(const std::string& engine);    // a new secret, after Lichess refused the last one (401)
    [[nodiscard]] bool engineScopes() const;          // the linked account's token may register engines
    [[nodiscard]] int lichessServiceThreads() const;  // the threads its requests take now here, in the core budget
    // The engine as the service runs it: the library's, or its copy on the machine chosen (an empty error then).
    [[nodiscard]] std::optional<EngineEntry> serviceEngine(const lichess::OfferedEngine& o, std::string& error) const;
    [[nodiscard]] static bool knowsChess960(const EngineEntry& e);            // false only once its options say so
    [[nodiscard]] std::string serviceState(const std::string& engine) const;  // in a few words, for the lists
    void drawLichessEnginePart(const EngineEntry& e);                         // on the engine's card
    void drawLichessEngineLine(const EngineEntry& e);
    void drawLichessEngineForm(const EngineEntry& e);
    void drawLichessEngineService(const EngineEntry& e, lichess::OfferedEngine& o);
    void drawLichessEnginesCard();             // the Lichess page's "Your engines on lichess.org"
    void drawLichessEngineRunning(bool home);  // the Home page's "In progress", the Tournaments page's card
    // From the Board to lichess.org (#54, mockup M8, board "Lien"): the position opened on the analysis board, the
    // game shared, the position played out (an open challenge), a game of Lichess bookmarked; what each sends said
    // beside it, and nothing on the line of a game being played (R17).
    struct ToLichess {
        enum class Kind { Share, Challenge, Bookmark } kind = Kind::Share;
        bool busy                                           = false;
        std::string url;                                  // the game shared
        std::optional<lichess::OpenChallenge> challenge;  // its links
        lichess::ChallengeClock clock;
        lichess::Failure error;  // why Lichess did not do it, as it came (#141)
    };
    std::optional<ToLichess> to_lichess_;  // what was asked last, under the board until closed
    std::future<lichess::Answer<std::string>> lichess_share_job_;
    std::future<lichess::Answer<lichess::OpenChallenge>> lichess_challenge_job_;
    std::future<lichess::Answer<bool>> lichess_bookmark_job_;
    std::string lichess_bookmark_pending_;                 // a game to bookmark once preference:write is allowed
    bool open_to_lichess_ = false;                         // the menu opened from Ctrl+K
    std::string focus_next_;                               // --focus: the word after a lichess-api= one
    [[nodiscard]] std::string boardLichessGameId() const;  // the game's on Lichess, when it comes from there
    void openPositionOnLichess();
    void shareGameOnLichess();
    void playPositionOnLichess(const lichess::ChallengeClock& clock);
    void bookmarkGameOnLichess();
    void pollToLichess();
    void drawToLichessMenu();               // its button under the board, and its menu
    void drawToLichessActions();            // the menu's actions
    void drawToLichessResult(float width);  // what came, under the board, as wide as it
    // The user's Lichess studies (#79, mockup M11, board 4): the Lichess page's card (the account's studies, a study's
    // chapters, imported into a database, opened on the Board, followed); the followed ones asked whether they
    // changed when the page opens (a HEAD each, nothing downloaded); a game of the Board sent into one of them or a
    // new one (lichess.org… › To a Lichess study…), and later its changes, on request.
    lichess::StudiesState studies_;
    bool studies_loaded_ = false;
    std::optional<std::vector<lichess::StudyInfo>> studies_list_;  // the account's, asked once the card opens
    lichess::Failure studies_list_error_;                          // as it came (#141), worded where it is said
    std::string studies_list_of_;  // the account and the permission the list was asked with
    std::future<lichess::Answer<std::vector<lichess::StudyInfo>>> studies_list_job_;
    std::string study_shown_;                                                   // the study whose chapters show
    int study_chapter_ = 0;                                                     // its chapter chosen
    std::map<std::string, std::vector<lichess::StudyChapter>> study_chapters_;  // as last read, by study
    struct StudyRead {
        lichess::Answer<lichess::StudyText> text;
        std::vector<lichess::StudyChapter> chapters;
        std::optional<lichess::StudyImport> import;  // when it went into a database too
    };
    struct StudyJob {
        std::string id;
        std::size_t base = SIZE_MAX;  // into this database too
        std::string base_name;
        std::filesystem::path folder;  // that database's
        bool open_after = false;       // its chosen chapter opened on the Board once read
        bool theory_after = false;       // made a theory study once read (#77)
        std::future<StudyRead> done;
    };
    std::optional<StudyJob> study_job_;
    std::string study_said_;     // the outcome of the last reading or import
    std::string study_said_of_;  // the study it is about
    bool study_said_bad_ = false;
    int study_base_      = -1;  // the database an import goes into; -1: the one it went into before, else the default
    std::future<std::vector<std::pair<std::string, lichess::Answer<std::string>>>> study_checks_job_;
    std::chrono::steady_clock::time_point study_checked_{};
    int lichess_page_frame_  = -10;    // the frame that drew the Lichess page last: one more after a gap opens it again
    bool studies_after_link_ = false;  // the permission to read studies asked from the card: the list again after
    // The card on the Board that sends the game.
    struct StudySend {
        int where = 0;  // 0 one of the user's studies, 1 a new study
        std::string study;
        std::array<char, 104> name{};  // the new study's
        int visibility = 0;            // private, unlisted, public
        std::array<char, 104> chapter{};
        bool black      = false;
        bool assistant  = false;
        bool after_link = false;  // sent once Lichess gave the permission
        bool busy       = false;
        std::string error;         // the program's own words: a study to choose, a name, the day's quota, a lock
        lichess::Failure failure;  // Lichess's, or the link's, as it came (#146): said with its repair
        bool refused = false;      // the error: the permission refused on Lichess's page
        lichess::SentRecord going;                // what goes, while it goes
        uint64_t serial = 0;                      // the board's game then (board_game_serial_)
        int count       = 0;                      // and its changes
        std::optional<lichess::SentRecord> sent;  // what went, once it went
        int chapters = -1;                        // the study's then
        bool focus   = true;
    };
    std::optional<StudySend> study_send_;
    std::future<lichess::Answer<lichess::SendResult>> study_send_job_;
    std::future<lichess::Answer<bool>> study_update_job_;  // the changes sent
    lichess::SentRecord study_update_;                     // what they send
    uint64_t study_update_serial_ = 0;
    int study_update_count_       = 0;
    lichess::Failure study_update_error_;  // as it came (#141), worded where it is said
    bool study_update_after_link_ = false;
    std::string study_origin_seen_;  // the database game last looked for among the games sent
    int study_popup_frame_ = -10;    // the last frame a list was open over the send card: its Escape not the card's
    void loadStudiesState();
    void saveStudiesState();
    void pollStudies();
    void drawLichessStudies();  // the Lichess page's card
    void drawStudyDetail(const lichess::StudyInfo& study);
    void readStudy(const std::string& id, std::optional<std::size_t> base, bool open_after = false);
    void checkFollowedStudies();
    void openStudyChapter(const std::string& id, std::size_t chapter);
    [[nodiscard]] std::string studyToken(bool write) const;  // the account's when it may, else none
    void askStudyPermission(bool write);                     // Lichess's page, the permission added
    void openStudySend();                                    // lichess.org… › To a Lichess study…
    void drawStudySendCard();                                // in the Board's column
    void startStudySend();
    void sendStudyChanges();  // the strip's "Send the changes"
    void drawSentLine();      // under the strip
    [[nodiscard]] bool studySendTakesKeys() const { return study_send_ && !study_send_->sent && page_ == Page::Board; }
    void drawPlayingGames();   // the Home page's list
    void drawListenOffer();    // the Lichess page's offer of the right to read challenges
    // A game of the user's that ended (#49, mockup M8, board "Fairplay"): brought into "Lichess · account", made when
    // missing; a banner offers its review (Enter), which asks Lichess again for its analysis first.
    struct FinishedGame {
        lichess::PlayingGame game;  // as it was listed while played
        std::string base;           // the database it goes into
        std::size_t index = SIZE_MAX;
        std::future<lichess::Arrival> arrival;
        std::optional<lichess::Arrival> got;
        std::future<lichess::Arrival> again;  // "Review it": its PGN asked again, for Lichess's analysis
        bool automatic = false;               // reviewed at once, as chosen on the Lichess page
        bool done      = false;               // reviewed or put aside: forgotten once nothing waits for Lichess
        bool held      = false;               // an arena's game: its review offered at the arena's end (#95)
    };
    std::vector<FinishedGame> lichess_finished_;
    std::vector<std::string> lichess_finished_ids_;  // each game once, however it was heard ending
    bool lichess_playing_fresh_ = true;  // the list starts again (another token): what leaves it did not end
    void finishLichessGame(const lichess::PlayingGame& game);
    void pollLichessFinished();
    void reviewFinishedGame(FinishedGame& f);
    void openFinishedGame(FinishedGame& f, const std::string& pgn);
    [[nodiscard]] bool boardFree() const;  // nothing unsaved nor under way on the Board: a game may replace its own
    void drawFinishedBanner(bool home);
    [[nodiscard]] bool finishedCardTakesKeys() const {
        if (page_ != Page::Board || onlineShown()) return false;
        for (const auto& f : lichess_finished_)
            if (!f.done && !f.held && f.got && !f.got->pgn.empty() && !f.again.valid()) return true;
        return false;
    }
    int link_key_frame_ = -1;  // the frame whose Enter or Escape the card took
    // True when `text` is a Lichess address: its card shown, or said unknown. `databases`: pasted on the Databases
    // page, its games offered for the database chosen there.
    bool offerLichessLink(const std::string& text, bool databases = false);
    void pollLinkJob();
    void actOnLink();
    void drawLinkCard();
    [[nodiscard]] bool linkCardTakesKeys() const {
        return link_card_.has_value() || link_key_frame_ == ImGui::GetFrameCount() || finishedCardTakesKeys() ||
               studySendTakesKeys();
    }
    struct LichessSync {
        std::size_t index = 0;  // the database's
        std::string name;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<lichess::SyncProgress> progress;
        std::shared_ptr<study::Database> db;
        std::future<lichess::SyncReport> done;
    };
    std::unique_ptr<LichessSync> lichess_sync_;
    std::optional<lichess::SyncReport> lichess_sync_report_;
    std::array<char, 64> lichess_player_{};
    bool lichess_player_active_ = false;
    lichess::Answer<lichess::BroadcastList> lichess_broadcasts_;
    std::future<lichess::Answer<lichess::BroadcastList>> lichess_broadcasts_job_;
    std::chrono::steady_clock::time_point lichess_broadcasts_time_{};
    bool lichess_all_broadcasts_ = false;  // all the live ones listed, not the six best known
    struct FollowedRound {
        lichess::BroadcastEntry entry;
        std::unique_ptr<lichess::RoundFollower> follower;
        bool with_token = false;  // followed with a token allowed to read broadcasts
        bool whole      = false;  // the whole tournament, its rounds one after another (#55)
        // What tells it apart: its round, or its tournament followed whole.
        [[nodiscard]] std::string key() const { return whole ? "tour:" + entry.tour.id : entry.round.id; }
    };
    std::vector<FollowedRound> followed_rounds_;
    // A broadcast, more (#55, mockup M8, board "Prep"): the players' standings and a team event's, asked while its
    // mosaic shows (no token); a search among the broadcasts (study:read).
    struct BroadcastStandings {
        std::string tour;  // the tournament's id
        lichess::Answer<std::vector<lichess::BroadcastPlayer>> players;
        lichess::Answer<std::vector<lichess::BroadcastTeam>> teams;
        std::chrono::steady_clock::time_point asked{};
        std::future<std::pair<lichess::Answer<std::vector<lichess::BroadcastPlayer>>,
                              lichess::Answer<std::vector<lichess::BroadcastTeam>>>>
            job;
    };
    BroadcastStandings broadcast_standings_;
    std::string broadcast_tour_round_;  // a tournament followed whole: the round shown, chosen; empty: the newest live
    bool broadcast_all_players_ = false;  // all the players in the standings, not the first twelve
    std::array<char, 80> broadcast_search_{};
    std::string broadcast_searched_;  // the words of the answer shown
    std::future<lichess::Answer<std::vector<lichess::BroadcastEntry>>> broadcast_search_job_;
    std::optional<lichess::Answer<std::vector<lichess::BroadcastEntry>>> broadcast_found_;
    bool broadcast_search_after_link_ = false;  // asked again once the permission is given
    // A round followed from a link: its tournament and names asked of Lichess, once.
    std::future<std::pair<std::string, lichess::Answer<lichess::BroadcastEntry>>> broadcast_named_job_;
    std::set<std::string> broadcast_named_;
    void startBroadcastSearch();
    void followWholeTournament(const std::string& key);  // a round followed becomes its tournament followed whole
    void pollBroadcastStandings();
    void drawBroadcastStandings();
    // The filters of a player's games, as the user chose them; the home's count of the new ones, asked at most once an
    // hour when the user chose it (M4, board 3).
    [[nodiscard]] lichess::SyncFilters lichessFilters() const;
    std::future<lichess::Answer<uint64_t>> lichess_count_job_;
    std::shared_ptr<std::atomic<bool>> lichess_count_cancel_ = std::make_shared<std::atomic<bool>>(false);
    std::optional<uint64_t> lichess_new_games_;
    std::chrono::steady_clock::time_point lichess_counted_{};
    std::array<char, 16> lichess_date_{};
    // The broadcast mosaic (mockup M4, board 4; view_broadcast.cpp): a followed round's games side by side, each
    // analysed by an engine of the library while the mosaic shows; the board can follow one of them live.
    struct BroadcastBoard {
        std::string url;  // the game's address: its place in the round
        // The tables' verdict for a position of 7 pieces or fewer (Lichess's, asked when the user said « always »).
        std::string tb_fen;
        std::optional<lichess::Outcome> tb;
        uint64_t version = 0;
        ReplayGame game;  // its moves and clocks, as Lichess last sent them
        chess::Board board;
        std::string white, black, result;
        int white_elo = 0, black_elo = 0;
        std::string pgn;
        std::unique_ptr<Analyser> analyser;
        std::string round_id, round;  // its round's id and number: a tournament followed whole has several
    };
    std::vector<BroadcastBoard> broadcast_boards_;
    std::future<lichess::Answer<lichess::Tablebase>> broadcast_tb_job_;  // one question to the tables at a time
    std::string broadcast_tb_fen_;
    std::string broadcast_round_;     // the round the Lichess page shows as a mosaic (its id); empty: the page itself
    std::string broadcast_selected_;  // the game chosen in it, by its address
    std::string mosaic_round_;        // the round it showed last: its "Broadcasts" source (#86)
    std::set<std::string> broadcast_saved_;  // the rounds put in the « Broadcasts » database once they ended
    std::map<std::string, uint64_t> broadcast_checked_;  // each followed round's changes looked at, for its end
    int broadcast_drawn_ = -1000;  // the frame the mosaic was last drawn in: its engines stop unseen
    void openBroadcastMosaic(const std::string& round_id);
    void drawBroadcastMosaic();
    void pollBroadcastBoards();  // once a frame: the games read again when they change, their engines, the round kept
    void saveBroadcastRound(const FollowedRound& round, const std::string& round_id,
                            const std::vector<lichess::BroadcastGame>& games);
    // The game the Board page follows live, from a followed round: it moves on with each move received.
    struct BoardBroadcast {
        std::string round, url;
        uint64_t version = 0;
    };
    std::optional<BoardBroadcast> board_broadcast_;
    void followBroadcastOnBoard(const BroadcastBoard& game);
    void drawBoardBroadcastLine();  // « Live from Lichess », and Back to live when the board went back
    // Guessing the game's next move while the Board follows it (#210, live_guess.hpp, view_live_guess.cpp): the
    // guesses and their engine; the counts kept in the profile; why it cannot be on now (empty when it can: a
    // broadcast followed on the Board, the training's lock open); turned on or off (Alt+Shift+G, Ctrl+K); the user's
    // move taken as a guess (true: it was, or refused at another position than the game's last); its strip in the
    // Board's column and its marks on the board; each frame, the game followed given to it.
    std::unique_ptr<LiveGuesser> live_guess_;
    std::unique_ptr<LiveCounts> live_counts_;
    [[nodiscard]] std::string liveGuessLock() const;
    void toggleLiveGuess();
    bool liveGuessTakes(chess::Move move);
    void drawLiveGuessCard();
    void liveGuessDecor(BoardDecor& decor) const;
    void pollLiveGuess();
    // live-guess=FILE[@PLY] (--focus): FILE's first game on the Board as if followed live from a broadcast, up to PLY,
    // guessing on; live-arrive its next move as if received (a capture's local stand-in for a broadcast).
    std::optional<ReplayGame> live_fake_;
    int live_fake_ply_ = 0;
    void loadLichess();
    void saveLichessSettings();
    void pollLichess();
    void askBroadcasts();  // the list of broadcasts, asked again after ten minutes
    // The link, asking for `scopes`; `username`: the account Lichess offers, for a link made again with more scopes.
    void startLichessLink(std::vector<std::string> scopes = {}, std::string username = {},
                          std::optional<lichess::BroadcastEntry> then_follow = std::nullopt);
    void startLichessSync();  // the games of lichess_.player into "Lichess · player", made when it is missing
    [[nodiscard]] std::optional<std::size_t> lichessBase();  // that database
    void drawLichessHomeCard();
    // Lichess's answers for the board's position (M4, board 5): the tables online, the cloud's lines; each service
    // allowed at its first use, for a position or always; the answers kept in the profile's lichess-cache.
    struct OnlineTablebase {
        std::string fen;
        lichess::Answer<lichess::Tablebase> answer;
        int64_t when = 0;  // seconds since the epoch: when Lichess answered
    };
    struct OnlineCloud {
        std::string fen;
        lichess::Answer<lichess::CloudEval> answer;
        int64_t when = 0;
    };
    std::optional<OnlineTablebase> online_tb_;
    std::optional<OnlineCloud> online_cloud_;
    std::future<lichess::Answer<lichess::Tablebase>> online_tb_job_;
    std::future<lichess::Answer<lichess::CloudEval>> online_cloud_job_;
    std::string online_tb_asked_, online_cloud_asked_;
    std::set<std::string> online_once_;          // positions allowed once ("Ask for this position")
    std::set<std::string> online_not_in_cloud_;  // positions the cloud had nothing for, this session
    bool online_tb_not_now_ = false, online_cloud_not_now_ = false;
    std::string online_seen_;  // the position shown, since when: stepping through a game asks nothing on the way
    double online_since_ = 0;
    void drawBoardOnline();
    void drawOnlineTablebase(const chess::Board& board, int pieces);
    void drawOnlineCloud(const chess::Board& board);
    // The Endgames tab (#42, mockup M13, board 7, point 20): the tables' answer for the board's position, from the disk
    // or Lichess (board_tables.hpp), its moves in the order the tables play them; the main lines after its moves, by
    // the position each move leads to: the disk's computed at once, Lichess's asked one at a time and kept in the
    // profile.
    struct BoardTables {
        std::string fen;  // the position the tab shows, and since when: stepping through a game asks nothing
        double since = 0;
        std::optional<lichess::Tablebase> answer;
        bool online = false;
        // Lichess's answer without a verdict, why: a failure (an outage, a 429, a refusal), or none (the position is
        // unknown to the tables). Nothing more is asked for the position until "Try again" (a 429's pause aside).
        std::optional<lichess::Failure> nothing;
        std::future<lichess::Answer<lichess::Tablebase>> asking;
        std::string asking_fen;
        std::map<std::string, std::vector<std::string>> lines;
        std::set<std::string> lines_failed;
        std::future<lichess::Answer<std::vector<std::string>>> line_job;
        std::string line_job_fen;
        std::string hovered;  // the move under the mouse (UCI), and since when: its line asked once it stays
        double hovered_since = 0;
        int requests         = 0;  // sent to Lichess this session
    };
    BoardTables board_tables_;
    void drawBoardEndgames();
    // Whether the Endgames tab can speak of the board's position: seven pieces or fewer, or op1's eight; the tab is
    // dimmed otherwise.
    [[nodiscard]] bool boardTablesReach() const;
    // The main line after `move` of the tab's answer: the disk's at once, Lichess's when it came (asked when `ask`);
    // none yet.
    [[nodiscard]] const std::vector<std::string>* boardTablesLine(const lichess::TablebaseMove& move, bool ask);
    // `without_account`: anonymously, as Lichess lets it still (slowly), when the user chose not to give the scope.
    void followBroadcast(const lichess::BroadcastEntry& entry, bool without_account = false);
    void drawLichessPage();
    void drawLichessAccount();
    void drawLichessGames();
    void drawLichessBroadcasts();
    void drawLichessFollowed();
    void drawLichessOnline();
    // Lichess's evaluations kept offline (#58, mockup M11, board 6): the index in the profile; its card on the Lichess
    // page (what is kept, the preparation, Update, Remove them); the Analysis tab's line, the review's known positions
    // and the Tree tab's column.
    std::unique_ptr<OfflineEvals> offline_evals_;
    int offline_evals_choice_  = 0;      // what is kept: 0 every position, 1 the openings
    bool offline_evals_remove_ = false;  // Remove them asked: what it frees said, then the answer
    bool offline_evals_focus_  = false;  // the card to bring into view (Ctrl+K, --focus)
    bool offline_evals_keys_   = false;  // Enter is the card's: it was brought into view, not clicked away from
    float offline_evals_y_     = -1;     // where the card starts on the screen, for the page to scroll there
    std::string offline_evals_error_;    // why the last preparation stopped
    NetFailure offline_evals_failure_;   // the download's or the file's failure it says (#141), the file beside it
    std::future<EvalsSize> offline_evals_update_;                  // Update: the server's file asked for its date first
    std::string offline_evals_note_;                               // what Update found
    std::chrono::steady_clock::time_point offline_evals_since_{};  // the rate: since when, from how many bytes
    uint64_t offline_evals_from_ = 0;
    std::map<std::string, std::optional<study::OfflineEval>> offline_evals_seen_;  // looked up, by position
    uint64_t offline_evals_generation_ = 0;                                        // of what answered when they were
    int offline_evals_frame_           = -1;  // the frame whose lookups' time is counted, and that time
    double offline_evals_spent_        = 0;
    void pollOfflineEvals();
    void drawLichessOfflineEvals();
    void startOfflineEvals(std::string source, int min_men);
    // A position's offline evaluation when it may show (standard chess, nothing locked by fair play), kept for the
    // frames that ask again.
    [[nodiscard]] std::optional<study::OfflineEval> offlineEval(const chess::Board& board);
    void drawOfflineEvalLine(const chess::Board& board);  // the Analysis tab's line, above the engine
    // The review's known positions: those the evaluations have deep enough; empty without them.
    [[nodiscard]] std::function<std::optional<PositionEval>(const chess::Board&)> reviewKnown() const;
    // The game's headers, unfolded in place above the notation (M2, board 7): Alt+H.
    bool headers_open_ = false;
    std::map<std::string, std::array<char, 256>> header_edit_;  // a field's text while it is written
    std::string header_active_;                                 // the field being written
    std::array<char, 64> header_new_key_{};
    std::array<char, 256> header_new_value_{};
    std::string suggest_base_, suggest_typed_;  // what a name field holds; what the names were looked up for
    std::vector<std::string> suggest_names_;
    void drawGameHeaders();
    void setGameHeader(const std::string& key, const std::string& value);
    [[nodiscard]] std::optional<commentary::OpeningCode> boardOpening() const;
    // The names that start as `typed` does (from two letters), in the game's database or the one games were last
    // saved into: players, events, sites.
    [[nodiscard]] std::vector<std::string> nameSuggestions(std::string_view typed);
    enum class NewMove { Variation, MainLine, Replace };
    void boardPlayAs(chess::Move move, NewMove as);
    std::optional<chess::Move> new_move_;  // asked about, waiting for the answer
    ImVec2 new_move_at_;
    int new_move_frame_ = 0;
    void drawNewMoveQuestion();
    // A move made on the board with the mouse: the user's move in the game they play, else boardPlayAsked().
    void boardMove(chess::Move move);
    void boardClick(const chess::Board& board, chess::Square square);
    // The left button on the board (board_.drag): `press`, the square it went down on this frame; `hover`, the square
    // under the pointer; `right`, a right click. A press acts as a click (boardClick); a piece picked up and dragged
    // lands where it is released when it may go there, and else stays picked up; one pressed again without moving is
    // put down.
    // The Chess space's coordinates on the board's decor (#192).
    void chessBoardDisplay(BoardDecor& decor) const;
    // Settings > Appearance, the Chess space's boards and notation (#192): whether a value changed.
    bool drawChessDisplaySettings(appearance::Settings& s, float label);
    // Settings > Appearance, the Chess space's sounds (#193): whether a value changed.
    bool drawSoundTable(appearance::Settings& s, float label);
    // The move between the position shown last frame and `board`, sliding (#192): on `decor` while it slides.
    void boardSlide(const chess::Board& board, BoardDecor& decor);
    // The study Board's layout (#191): a handle dragged (the mouse's move along it this frame, 0 when not held), the
    // notation's share set for the view, the layout chosen; what the page shows this frame (Tabs when the window is
    // too narrow for the one chosen, narrowed then).
    float layoutHandle(const char* id, ImVec2 size, bool vertical);
    void setBoardSplit(float value);
    // The handle between the board and the panels held (#262): the width the mouse gives the board's column, and the
    // panel's on its left when the drag began.
    struct BoardDrag {
        float column = 0.0f;
        float left   = 0.0f;
    };
    std::optional<BoardDrag> board_drag_;
    void setBoardLayout(views::BoardLayout layout);
    void drawLayoutPopup();
    // Your keys (#226, view_keys.cpp): keys.json read and written, the keys given to commands of Ctrl+K run, a line at
    // the bottom of the window for what a key could not do, Settings > Keys; every setting or a section's back to its
    // default with what changes shown first, and yours given back once after.
    void loadKeys();
    void saveKeys();
    void keyToast(std::string text);
    void runPaletteKeys();
    void drawKeyToast();
    void drawKeysSettings(float label);
    struct KeyCapture {
        std::string id;  // a command's
        bool palette = false;
        std::string label, where;              // a command of Ctrl+K's
        std::optional<ImGuiKeyChord> pending;  // pressed, waiting for its conflict to be settled
        std::string said;                      // why the key pressed cannot be taken
    };
    std::optional<KeyCapture> keys_capture_;
    std::array<char, 64> keys_search_{};
    std::array<char, 96> keys_pick_{};
    bool keys_pick_open_ = false;
    bool scroll_to_keys_ = false;
    std::string keys_said_;
    std::string key_toast_;
    double key_toast_time_ = 0;
    enum class DefaultsScope { Appearance, Keys, All };
    struct SettingChange {
        std::string what, from, to;
    };
    [[nodiscard]] std::vector<SettingChange> defaultChanges(DefaultsScope scope) const;
    void resetToDefaults(DefaultsScope scope);
    void undoDefaults();
    void drawDefaultsCard(DefaultsScope scope);
    struct DefaultsUndo {
        appearance::Settings appearance;
        keys::Bindings keys;
        MatchSetup setup;
        BoardSettings board;
    };
    std::optional<DefaultsUndo> defaults_undo_;
    std::optional<DefaultsScope> defaults_open_;
    // A game replayed by itself and the display of a list (#196, view_board_replay.cpp).
    struct Display {
        std::vector<std::size_t> rows;  // the list's rows replayed, in their order
        std::size_t at  = 0;
        bool paused     = false;
        double game_end = -1;  // when the game shown reached its end, -1 before
    };
    std::optional<Display> display_;
    [[nodiscard]] bool replayAllowed() const;
    void setReplay(bool on);
    void pollReplay();
    void startDisplay();
    void nextDisplayGame();
    void endDisplay();
    void drawReplayControls();
    void drawDisplay();
    // The position editor's transformations and Chess960 starts (#197), the editor opened on the position when it is
    // not; n < 0: a start at random. The free board (#195): opened on the position shown, drawn in place of the game,
    // its placement as a FEN (White to move).
    enum class EditorTransform { Mirror, Flip, Swap };
    void editorTransform(EditorTransform t);
    void editorChess960(int n);
    void openFreeBoard();
    void drawFreeBoardColumn(float size);
    [[nodiscard]] std::string freeBoardFen() const;
    // The study Board's overlays (#194): their bar over the board (Alt+O), and their marks on its decor; off during an
    // online game (fair play).
    [[nodiscard]] bool overlaysLocked() const;
    void drawOverlayBar(float width);
    [[nodiscard]] static std::vector<std::string> overlayLabels();
    [[nodiscard]] static std::vector<int> overlayRows(float width);  // the row of each of its buttons
    void boardOverlays(const chess::Board& board, BoardDecor& decor, const std::vector<AnalysisLine>& lines,
                       bool fresh);
    // The evaluation bar beside the Chess space's Board (#246): shown, or hidden from its menu (a right click on it),
    // Ctrl+K or Settings › Appearance; hidden, its room goes to the board and a note under it, until the next move,
    // says how to bring it back. The Engines space's Board keeps its bar.
    [[nodiscard]] bool boardShowsBar() const;
    [[nodiscard]] float boardBarSpace(float size) const;  // its room beside the board: none when hidden
    void setEvalBar(bool shown);
    void drawEvalBarMenu();
    bool eval_bar_note_pending_ = false;
    std::optional<uint64_t> eval_bar_note_;  // the position where it was hidden: the note shown while it is there
    views::BoardLayout board_layout_shown_ = views::BoardLayout::Tabs;
    bool board_layout_narrowed_            = false;
    // The sounds of a game (#193): where the Board page's game is heard (a game against an engine, on Lichess, a
    // training session, the study); a move's, from the position after it; the clock running low and the end of a game
    // without a move; the study Board's analysis swinging.
    [[nodiscard]] appearance::SoundPlace boardSoundPlace() const;
    void playGameSound(appearance::SoundPlace place, const chess::Board& after, bool capture);
    void pollBoardSounds();
    void evalSwingSound(const std::vector<AnalysisLine>& lines, uint64_t position);
    std::string sounds_game_;
    bool low_heard_          = false;
    bool over_heard_         = false;
    uint64_t swing_position_ = 0;
    fastchess::Score swing_score_{};
    // The moves said aloud (#250, mockup M29; view_voice.cpp, voice.hpp, voice_pack.hpp). A move heard at `place`,
    // `before` the position it was played in: said where the voice's row is ticked, its sound played instead
    // (playGameSound) where it is not, for the user's own move unless both sides are said, a run of moves gone
    // through on the Board, and a variant's game on the Board. `ply`: the move's index in the Board page's game, -1
    // for another board's (Live, the big screen).
    void hearMove(appearance::SoundPlace place, const chess::Board& before, chess::Move move, const chess::Board& after,
                  int ply);
    [[nodiscard]] static const char* soundPlaceName(appearance::SoundPlace place);
    // The user's side at a place, none where nobody plays (Live, the study Board, a game watched): every move said.
    [[nodiscard]] std::optional<chess::Color> voiceUser(appearance::SoundPlace place) const;
    // The voice ticked at `place`, the sounds on, a device and a voice to speak with.
    [[nodiscard]] bool voiceOn(appearance::SoundPlace place) const;
    // `ids` said in the interface's language and the voice chosen: false when they cannot be.
    bool sayClips(const std::vector<std::string>& ids);
    void sayLastMove();                                          // Alt+S: the Board's last move, at once
    [[nodiscard]] appearance::SoundPlace voicePlaceNow() const;  // Ctrl+K's place: the page's, a game's
    void toggleVoiceHere();
    void setVoice(bool woman);
    bool drawVoiceRow(appearance::Settings& s);            // in the sounds' table
    bool drawVoiceCard(appearance::Settings& s);           // beside it
    void drawVoiceGameLine(appearance::SoundPlace place);  // the game's card: the voice ticked here (R8)
    void drawVoiceSaid();                                  // the electronic board's card: what was said, Alt+S
    [[nodiscard]] voice::Reason engineEndReason() const;
    voice::ClockCalls voice_clock_;
    double voice_step_at_ = -100;  // the study Board's last move forward
    struct VoiceSaid {
        int ply = -1;  // the Board's move said last, and its words
        chess::Move move;
        std::string text;
    } voice_said_;
    void boardPointer(const chess::Board& board, std::optional<chess::Square> press, std::optional<chess::Square> hover,
                      bool right);
    // The Board page as the Chess space has it (mockup M2): the notation written in place, the symbols typed, the
    // arrows and squares of the right button. The Engines space's stays as it was.
    [[nodiscard]] bool chessBoard() const { return !views_.empty() && view().study_board; }
    [[nodiscard]] BoardPage::Snapshot boardSnapshot() const;
    void boardChanged(BoardPage::Snapshot before);  // a change made: undone back to `before`
    void boardUndo(bool redo);
    [[nodiscard]] MoveNotes* boardNotes();  // those of the move shown, the start position's at its start
    void boardMark(chess::Square from, chess::Square to);
    void boardClearMarks();
    void boardEditKeys();
    void boardMoveKeys();  // a letter that begins a move opens the move field
    // A sign typed after the move shown (! ?, = + - / ~ ± ∓ ∞): its symbol set once the signs make one (#182).
    void boardTypeNag(unsigned int sign);
    void boardToggleCritical();  // Alt+K: the position marked critical, or no longer (#161)
    void boardSetNag(uint8_t nag);
    // A symbol of the bar on the move shown: a side's for the side that just moved (zugzwang: the side to move), the
    // other side's with `other` (Shift).
    void boardSetSymbol(const BarSymbol& symbol, bool other);
    // The field opened on the move shown: its comment before it, after it, or the assistant's after it (#60).
    void boardComment(bool before, bool assistant = false);
    void boardCommentDone();
    void boardToast(std::string text);
    void drawBoardNagBar();
    void drawBoardFindBar();  // above the moves: Ctrl+G's move number, Ctrl+F's search (#187)
    void drawBoardClean();    // the cleaning's sheet in place of the moves (#184)
    // The game annotated with earlier games (#188, mockup M24, board "References", point 12; view_board_earlier.cpp):
    // the sheet in place of the moves, its blue preview and its settings beside it; what the databases chosen (and
    // Lichess's masters when asked) know of the game's line, looked for in the background, again when the game, the
    // settings or the databases change; Enter writes it, one undo step.
    struct EarlierSources {
        std::vector<commentary::ReferenceBase> bases;
        std::vector<std::filesystem::path> folders;  // by base
        std::string label;                           // in the first comment: "My databases", a database's name
        uint64_t games             = 0;
        std::size_t user_databases = 0;  // the user's own, whether chosen or not
    };
    [[nodiscard]] EarlierSources earlierSources(const EarlierSettings& settings, bool with_masters);
    struct EarlierState {
        std::atomic<uint64_t> walked{0}, asked{0};
        uint64_t positions = 0;  // the owner's: the game's
    };
    struct EarlierResult {
        commentary::EarlierFindings findings;
        std::string error;         // a database that could not be read
        lichess::Failure masters;  // why Lichess stopped answering
    };
    Job<EarlierResult, EarlierState> earlier_job_{jobs_};
    std::string earlier_asked_;  // what the job looks for, or looked for
    std::optional<EarlierResult> earlier_found_;
    std::vector<std::string> earlier_names_;  // the databases of the findings, for the links
    std::string earlier_label_;
    bool earlier_pick_    = false;  // the list of databases to choose one from, open
    bool earlier_masters_ = false;  // Lichess's masters asked for the findings shown
    void openBoardEarlier();
    void closeBoardEarlier();
    void drawBoardEarlier();
    void drawEarlierSettings(EarlierSettings& settings, bool board);  // true: the Board's (Lichess offered)
    // Games merged into the Board's game, two games compared (#189, mockup M24, board "Merge", points 13 and 14;
    // view_board_merge.cpp). A game given to merge or compare: a recent game's (Ctrl+Tab's), a database's, the
    // clipboard's; the rows a sheet offers them in (the recent games, the game chosen in the list, the clipboard).
    struct OtherGame {
        std::string title, where;
        GameTree tree;
        bool chess960          = false;
        study::Variant variant = study::Variant::Standard;  // its rules (#215): a variant's game is merged with none
        std::optional<BoardOrigin> origin;
        std::string database;        // its database's name, for a copy's annotator
        std::optional<uint32_t> id;  // its number there
        bool recent = false;         // one of the recent games
    };
    struct GameRow {
        std::string label, where;
        std::vector<OtherGame> games;  // the clipboard's may be several
    };
    [[nodiscard]] std::vector<GameRow> otherGameRows(bool chosen_one);  // the chosen game in the list too
    // The merge's sheet in place of the moves: what is added in blue in the notation, the summary under it, Enter
    // merging in one undo step; from the Board, the games to choose from above it. A merge of more than 50 games runs
    // in the background, its progress shown, Escape cancelling.
    struct MergeSheet {
        std::vector<GameRow> rows;  // from the Board: the games to choose from; empty for games given
        int row = 0;
        std::vector<OtherGame> games;                     // given, or the row chosen's
        std::shared_ptr<const study::Snapshot> snapshot;  // or many games of a database, read in the background
        std::vector<study::GameId> ids;
        std::string database;     // their database's name
        std::string said;         // the first chosen game opened as the base, when the Board had none
        uint64_t serial = 0;      // the Board's game it is for
        bool cut        = false;  // each variation cut MERGE_CUT plies after its departure
        std::string key;          // what the preview shown was made of
    };
    struct MergeFound {
        study::MergeResult whole, cut;
        std::vector<std::string> names;  // the games as the summary names them
        std::string error;
    };
    struct MergeProgress {
        std::atomic<std::size_t> done{0};
        std::size_t total = 0;  // the owner's
    };
    std::optional<MergeSheet> merge_;
    std::optional<MergeFound> merge_found_;
    Job<MergeFound, MergeProgress> merge_job_{jobs_};
    bool merge_cut_ = false;  // the box, as last left in this session
    void openBoardMerge(std::vector<OtherGame> games = {}, std::string said = {});  // none given: the rows
    void closeBoardMerge();
    void drawBoardMerge();
    // Two games compared in place of the moves (point 14): the Board's game A beside B, aligned move by move, the
    // moves that differ in orange, a banner saying where they part; a click on B's move shows its position on the
    // board ("B" in the banner), A unchanged; ← → in the column chosen, F3 and Shift+F3 the differences.
    struct CompareView {
        OtherGame b;
        GameComparison cmp;
        std::string cmp_key;
        std::vector<std::size_t> stops;
        int column    = 0;  // 0 A's, 1 B's: the column ← → follow
        int b_ply     = 0;
        int scroll_to = -1;  // the ply to bring into sight
        std::string shown;   // the B position the board's preview was made for
        uint64_t serial = 0;
    };
    std::optional<CompareView> compare_;
    struct ComparePick {
        std::vector<GameRow> rows;
        int row         = 0;
        uint64_t serial = 0;
    };
    std::optional<ComparePick> compare_pick_;
    void openComparePick();
    void openCompare(OtherGame b);
    void closeCompare();
    void drawBoardCompare();
    void drawComparePick();
    void compareSwap();
    [[nodiscard]] bool compareShowsB() const;  // B's position on the board
    // The board's ↑ ↓ are a sheet's: a list of games to choose from, B's column (← → too there).
    [[nodiscard]] bool boardSheetTakesArrows() const;
    // A video made elsewhere, attached to the Board's game and played beside the board (#186, mockup M24, board
    // "Lesson", point 16; view_board_video.cpp). The game's media folder (study/game_media.hpp) is beside its
    // database, its PGN file's, or in the profile until the game is saved. "Attach a video…" (Ctrl+K, the notation's
    // menu) opens the system's file dialog, then a card in the page: the file copied beside the database, or linked
    // where it is. The panel above the column's tabs (16:9, about 40 % of the window at most, folded by its title), the
    // controls under the board, the marks in the notation ("▶ 6:40" before a move). R17: closed during the user's own
    // online game.
    struct VideoAttach {
        std::filesystem::path file;
        uint64_t bytes = 0;
        std::optional<video::Info> info;  // read in the background
        std::string error;                // why it cannot be played
        bool copy    = true;              // copied beside the database, else linked
        bool copying = false;
        std::filesystem::path folder;  // where it is copied
        std::string id;                // the game's media id once attached
        std::string game;              // the game it is for (attachKey())
    };
    struct VideoProbe {
        std::optional<video::Info> info;
        std::string error;
    };
    struct VideoCopying {
        std::atomic<uint64_t> done{0};
        uint64_t total = 0;  // the owner's
    };
    std::optional<VideoAttach> video_attach_;
    Job<VideoProbe> video_probe_{jobs_};
    Job<std::string, VideoCopying> video_copy_{jobs_};
    struct VideoPanel {
        std::string key;  // the media folder it shows (empty: the game has none)
        std::filesystem::path folder;
        study::GameMedia media;
        std::filesystem::path file;  // the video's
        std::unique_ptr<video::Player> player;
        std::string error;            // why it does not play: the file gone, a codec it does not decode
        bool missing        = false;  // its file is not where media.json says: "Find it…"
        bool closed         = false;  // closed for this game (×): Ctrl+K shows it again
        bool folded         = false;
        bool sync           = false;  // a click on a move, or →, marks it at the video's time
        ImTextureID texture = ImTextureID_Invalid;
        int tex_w = 0, tex_h = 0;
        uint64_t serial = 0;
        video::Frame frame;                                      // the picture shown
        std::vector<std::optional<std::pair<int, int>>> places;  // each mark's move in the game, as found
        std::size_t places_key = 0;                              // the game's moves they were found in
        int followed           = -1;                             // the mark the board went to last
        int menu_mark          = -1;                             // the mark a right click opened its menu for
        double dragging        = -1;                             // the time the timeline is dragged to
        int drawn              = -10;                            // the frame it was drawn last: paused when it is not
        std::vector<std::string> asked;  // --focus board-video's options, done once its video is open
        // A lesson recorded on the board (#186, part 2): the panel plays its voice, its picture area the chapters, the
        // board following its steps. With a video too, one at a time ("Lesson · Video").
        bool lesson_mode = false;
        std::vector<study::MediaMark> shown_marks;  // the video's marks, or each move's first time in the lesson
        int applied      = -1;                      // the lesson's step the board was put at last
        int applied_line = -1, applied_ply = 0;     // where it put it
        std::size_t applied_tree = 0;               // the game's moves then: a move played pauses it
        bool resume              = false;           // paused by a gesture: ▶ puts the board back at its step
        bool skipped_said        = false;           // a step's move no longer in the game, said once
        std::vector<bool>
            marks_shown;     // a lesson's: which of shown_marks the notation marks "▶ 6:40" (the others seek)
        float lesson_h = 0;  // the height its chapters took, as the last frame drew them
        // Its room in the column (layoutVideo()): the picture's height; the notation's help and symbol bars giving
        // way (compact), shown all the same (bars); folded by itself when even that leaves the moves too little
        // (auto_folded), shown at its smallest when unfolded then (forced). What the last frames measured: the
        // height below the panel, the notation card's and its list's at the same time, and in each mode (full,
        // compact) the card's height around its list and the symbol bar's.
        float height     = 0;
        bool compact     = false;
        bool bars        = false;
        bool auto_folded = false;
        bool forced      = false;
        float below      = 0;
        float card_h     = 0;
        float card_below = 0;
        float chrome[2]  = {0, 0};
        float bar_h[2]   = {0, 0};
        float toast_h    = 0;  // the toast's line under the bar this frame
        // Where each media folder was seen last, by its id (media/known.json in the profile): a game whose origin is
        // not known any more (a PGN file's game reopened in another session) finds its folder there.
        std::map<std::string, std::filesystem::path> known;
        bool known_loaded = false;
    };
    VideoPanel video_;
    [[nodiscard]] std::filesystem::path boardMediaRoot() const;
    [[nodiscard]] std::filesystem::path boardMediaFolder();  // empty when the game has no [Media]
    void rememberMediaFolder(const std::string& id, const std::filesystem::path& folder);
    [[nodiscard]] bool videoAllowed() const;  // the study Board, none of the user's games played online (R17)
    [[nodiscard]] bool videoShown() const;    // the panel is there, a video in it
    void askAttachVideo();
    void attachVideoFile(const std::filesystem::path& file);  // the card, the file read in the background
    void drawVideoAttachCard();
    void attachVideo();                           // the card's choice: copied (in the background) or linked
    [[nodiscard]] std::string attachKey() const;  // the Board's game, by where its media goes and its headers
    void pollVideo();  // each frame: the game's media followed, the board following the video
    void openVideoPanel(bool reopen);
    void closeVideoPanel();
    void drawVideoPanel();
    // The video's height in the column for the room left after its title (`rest`), and whether the notation's help and
    // bars give way or the panel folds by itself: the moves keep room for about 8 lines, a quarter of the window.
    void layoutVideo(float width, float rest);
    [[nodiscard]] bool videoCompact() const;  // the panel drawn this frame takes the notation's help and bars
    void drawBoardToast();                    // the toast under the symbol bar
    void drawVideoControls(float width);
    [[nodiscard]] float videoControlsHeight() const;
    void videoKeys();
    bool videoMoveClicked(int line, int ply);  // a move clicked: marked while syncing, its time sought when it has one
    void videoMarkMove(int line, int ply);
    void videoSeek(double seconds);
    void saveVideoMedia();
    void findVideoFile();  // a linked video moved: the file dialog, then linked where it is now
    void setVideoSync(bool on);
    [[nodiscard]] std::optional<std::size_t> videoMarkAt(int line, int ply) const;
    // The game's media taken along when it is saved into `root` (a database's or a PGN file's): moved there (an
    // unsaved game's, from the profile), or copied (a copy, which shares nothing; another id beside the same
    // database). The id the game written there is to have: another when its own was taken there; empty when it has
    // none. The Board's game is left as it is.
    [[nodiscard]] std::string carryBoardMedia(const std::filesystem::path& root, bool move);
    [[nodiscard]] bool boardMediaUnsaved() const;  // the game's media in the profile, the game saved nowhere yet
    [[nodiscard]] std::string boardPgnFor(const std::filesystem::path& file);  // its media copied beside `file`
    // A lesson recorded on the board (#186, part 2, mockup M24, board "Lesson"; view_board_lesson.cpp): Ctrl+R records
    // the voice (the microphone of Settings › Appearance › Microphone), the moves played (into the game), the arrows
    // and squares drawn and the going back and forth, each a step at its time of the voice, into the game's media
    // folder; the recording bar under the board; Alt+C a new chapter, typed in place. Played back in the video's panel,
    // the board following.
    struct LessonRecording {
        std::unique_ptr<lesson::Recorder> recorder;
        std::filesystem::path folder;
        study::LessonJournal journal;            // its head: the voice written, what it becomes, its start
        std::ofstream out;                       // the journal, written as it goes
        std::optional<study::BoardShown> shown;  // the board as last recorded
        std::size_t moves = 0;                   // the game's moves then: more, a move was played
        std::string game;                        // attachKey(): another game on the Board ends it
        bool continuing = false;
        int chapter     = 1;  // its number, its title, its time
        std::string title;
        double chapter_at = 0;
        bool naming       = false;  // a new chapter's title typed in place
        bool name_focus   = false;
        std::array<char, 128> name{};
        int steps = 0;
        BoardPage::Snapshot before;  // the game when it started: Ctrl+Z after it brings it back in one step
        int changes = 0;             // its changes counted then
        std::vector<study::LessonChapter> chapters;  // those recorded so far, listed in the panel meanwhile
        bool video_before = false;                   // the panel showed the video: it shows it again after
    };
    std::optional<LessonRecording> lesson_rec_;
    // A card in the column: no microphone (R6), a recording cut short (keep or remove, what goes said), a lesson's
    // removal previewed.
    struct LessonCard {
        enum class Kind { NoMicrophone, Interrupted, Remove } kind = Kind::NoMicrophone;
        std::string text;
        std::filesystem::path folder;
        study::LessonJournal journal;  // a recording cut short
        double cut = 0;                // where its voice ends
        study::GameMedia media;        // a lesson removed
        std::vector<std::filesystem::path> files;
        uint64_t bytes = 0;
    };
    std::optional<LessonCard> lesson_card_;
    // Settings › Appearance › Microphone: the microphones found, the one tested and its level (stopped once the page is
    // left).
    lesson::Meter mic_meter_;
    int mic_meter_drawn_ = -10;
    std::string mic_error_;
    std::vector<std::string> mic_list_;
    bool mic_listed_       = false;
    bool scroll_to_sounds_ = false;
    [[nodiscard]] bool lessonRecording() const { return lesson_rec_.has_value(); }
    void toggleLessonRecording();  // Ctrl+R
    void startLessonRecording();
    void stopLessonRecording();
    void pauseLessonRecording();
    void newLessonChapter();   // Alt+C while recording
    void nameLessonChapter();  // the title typed kept
    void pollLesson();         // each frame: the board's changes recorded, Settings' meter stopped off its page
    void drawLessonBar(float width);
    [[nodiscard]] float lessonBarHeight() const;
    void drawLessonCard();
    void offerInterruptedLesson(const std::filesystem::path& folder);
    void keepInterruptedLesson();
    void dropInterruptedLesson();
    // A journal's steps merged into media.json, the voice put in place, the journal removed; `recorded` the length when
    // the voice cannot be read.
    bool finishLessonJournal(const std::filesystem::path& folder, double recorded, std::string& error);
    void askRemoveLesson();
    void removeLesson();
    void openSoundsSettings();
    void applyLessonStep(std::size_t index);
    void followLesson();  // played back: the board at the step of the voice's time
    [[nodiscard]] const study::LessonStep* lessonStepShown() const;  // its arrows and squares on the board
    void lessonChapterStep(int delta);                               // Alt+→ Alt+←
    void setLessonMode(bool lesson);                                 // the panel's "Lesson · Video"
    void drawLessonChapters(float width);                            // in the panel, in place of a picture
    bool drawMicrophoneSetting(appearance::Settings& s, float label);
    // A picture in a comment (#186): Ctrl+L's "A picture…" copies a JPEG or PNG file into the game's media folder
    // ("pictures/"), the comment's command naming it; a thumbnail under the comment, decoded in the background and
    // kept; a click enlarges it over the notation, Escape or a click closing it; a missing file offers "Find it…".
    struct PictureDecoded {
        std::vector<uint8_t> rgba;
        int width = 0, height = 0;
        std::string error;
    };
    struct PictureView {
        ImTextureID texture = ImTextureID_Invalid;
        int width = 0, height = 0;
        bool missing = false;
        std::string error;
        std::shared_ptr<std::future<PictureDecoded>> job;
    };
    std::map<std::string, PictureView> picture_views_;  // by the file's absolute path
    struct PictureZoom {
        std::filesystem::path file;
        std::string caption;
    };
    std::optional<PictureZoom> picture_zoom_;
    std::pair<int, int> picture_menu_{-1, 0};  // the move whose picture a right click opened its menu for
    std::string picture_menu_file_;
    void askCommentPicture();  // the file dialog, from Ctrl+L's card
    // The file copied into "pictures/", its command in the comment; a picture missing, the file chosen put where the
    // comment names it.
    void insertCommentPicture(const std::filesystem::path& file);
    void findCommentPicture(const std::filesystem::path& wanted);
    [[nodiscard]] const PictureView& pictureView(const std::filesystem::path& file);
    // The picture enlarged over the notation; true while it is shown.
    bool drawPictureZoom();
    void focusMerge(const std::string& word, const std::string& file);  // --focus board-merge=FILE and the others
    // A link of a comment (#185): a web page opened in the browser, a quoted game on the Board (the game shown kept in
    // the recent ones), found again by its headers when its database no longer has it under its number.
    void openCommentLink(const CommentLink& link);
    void drawCommentLinkCard();  // Ctrl+L in a comment: a game or a web page to insert
    // A comment's language list (#190): "+ a language", Alt+L on the last tab, Ctrl+K; under the field when known.
    void openCommentLangCard();
    void drawCommentLangCard(std::optional<ImVec2> at);
    void boardFindHits();
    void drawMoveField();  // the move being typed, played by Enter (the Chess space)
    // A score sheet typed (#166, mockup M24, board 1; view_board_sheet.cpp). A move that cannot be played waits as
    // written (Tab) with the moves typed after it; the repair panel under the move field offers the moves most likely
    // meant for the first; times typed after a move ("Bd3 1:12", "+3:40"), a result typed ("1-0"); a pair inserted or
    // removed from the notation's menu, the rest replayed.
    [[nodiscard]] bool sheetBoard() const;  // the study Board with the user's own game (no session, no game played)
    [[nodiscard]] std::vector<PendingMove>* boardPending();  // the moves waiting after the line shown, null when none
    [[nodiscard]] bool repairShown() const;                  // the panel shows: the line has moves waiting
    [[nodiscard]] bool repairTakesKeys() const;              // it has Enter, 1 to 4 and Escape: no field has the keys
    [[nodiscard]] std::string typedMoveText() const;         // the move of the field, its times aside
    // The field's Enter (or Tab, `keep`) on the study Board: the result or a time typed, a move kept waiting, the move
    // for a repair or a pair inserted. True when it was taken here; the move to play in `play` otherwise.
    bool sheetFieldEnter(const std::string& typed, bool keep, std::optional<chess::Move>& play);
    // The times typed with the move just played put on it: one change with the move (`before`, the history's size
    // then), or a change of their own when the move was the line's already.
    void sheetMovePlayed(BoardPage::Snapshot before, std::size_t undos, std::optional<int64_t> clock,
                         std::optional<int64_t> emt);
    bool drawSheetFieldHint(const std::string& typed);  // beside the field: what Enter does with it; false: nothing
    void drawRepairPanel();
    void repairKeys();  // Enter, 1 to 4 and Escape, while the panel has them
    void takeRepair(std::size_t choice, std::optional<chess::Move> first = std::nullopt);
    void openMoveFieldFor(BoardPage::MoveFor what, int line, int ply, const std::string& text = {});
    // The moves waiting of `line` in the notation, after its last move (at: the position after it).
    void pendingItems(int line, chess::Board at, float indent, std::vector<NotationItem>& items, int depth);
    void drawPendingNote();  // under the notation: "Waiting, as typed: 14.Nd3 and the 46 moves after it"
    [[nodiscard]] std::optional<chess::Move> repairArrow(const chess::Board& board) const;
    void pairMenuItems(int line, int ply);  // the notation's menu: a pair inserted before a move or taken out
    void removePair(int line, int ply);
    // The annotator's tools (#183, mockup M24, board "Annotator", points 5 to 8; view_board_annotator.cpp): the
    // variations folded (a click on ▸ ▾, Alt+V, Alt+Shift+V, the buttons above the notation), a diagram marked (Ctrl+D,
    // ⊞) and drawn in the notation, a null move (Alt+0), the game started at a move, a variation's moves inserted
    // into the line it leaves.
    void annotatorKeys();
    void boardFoldVariation(int variation, bool folded);  // the cursor out of it when it was in it
    void boardFoldHere();                                 // Alt+V: the variation the cursor is in, or its first
    void boardFoldAll(bool folded);
    void boardFoldOthers();  // Alt+Shift+V: all but the line the cursor is on
    void drawFoldButtons();  // above the notation, when the game has variations
    void boardToggleDiagram();
    void boardNullMove();
    void boardStartHere(int ply);
    void boardInsertVariation(int variation);
    void annotatorMenuItems(int line, int ply);  // the notation's menu: insert the variation, the game starts here
    // The author's questions (#130, mockup M27, Course, point 8; view_board_course.cpp): a question on a move of the
    // game, written in its comment as [%rs question …] (study's course.hpp), marked by a blue "?" before the move;
    // asked from the notation's right click and Ctrl+K, edited in a box under the notation (its points, a hint, a
    // solution text, a clock): Enter keeps it, Esc leaves it as it was, Del takes it away, Ctrl+Z undoes it.
    struct QuestionEdit {
        int ply = 0;  // the game's move asked (from 1: the position after it is the game's position `ply`)
        std::array<char, 8> points{};
        std::array<char, 512> hint{};
        std::array<char, 1024> solution{};
        std::array<char, 8> seconds{};
        bool existed = false;  // the move had a question: Del takes it away
        bool focus   = false;  // the hint's field given the keys at the next frame
    };
    std::optional<QuestionEdit> question_edit_;
    void questionMenuItem(int ply);  // the notation's menu: "Ask a question here…", "Edit the question…"
    void openQuestionEditor(int ply);
    [[nodiscard]] float questionEditorHeight() const;  // 0 while it is closed
    void drawQuestionEditor();
    void keepQuestion(bool remove);
    // A variation's head in the notation: on a line of its own, its fold mark, and folded its first move and what it
    // hides ("18.Kg1? … (13 moves, 2 variations inside)"). True when it is folded: nothing more of it is shown.
    bool variationHead(std::vector<NotationItem>& items, int variation, const GamePosition& at, int depth, float indent,
                       bool letters);
    // The small diagram after a move (`after`, the position it leads to) when the appearance asks for one there:
    // marked $220, or a key moment of the review (`key`). True when one was added.
    bool diagramAfter(std::vector<NotationItem>& items, const chess::Board& after, const ReplayMove& move, bool key,
                      int id, float indent);
    // Spelling in the comment field (#183, point 9; view_board_spelling.cpp): its unknown words underlined in the
    // language of the tab written in (the interface's for a plain comment), a right click's close words, "Add to the
    // dictionary" and "Ignore here"; without a dictionary, a line under the field that offers it, downloaded only
    // when asked after its license and size are shown; Settings › Appearance › Notation lists them.
    void spellField(NotationItem& field, std::vector<NotationItem>& after, float indent);
    bool spellEvents(int clicked, int hovered, std::optional<std::size_t> right_click);  // true while they hold
    void drawSpellPopups();
    [[nodiscard]] bool spellHoldsKeys() const { return spell_.menu.has_value() || !spell_.card.empty(); }
    void drawSpellingSettings(float label);
    spelling::Dictionary* spellDictionary(const std::string& lang);  // loaded, or being loaded (null meanwhile)
    void startSpellDownload(const spelling::DictionaryInfo& info);
    void removeSpellDictionary(const spelling::DictionaryInfo& info);
    struct SpellState {
        std::map<std::string, std::shared_ptr<spelling::Dictionary>> loaded;  // by language
        std::set<std::string> failed;                                         // could not be read
        std::set<std::string> ignored;                                        // "Ignore here": this session
        std::set<std::string> put_off;  // the offer put away for this session, by language
        // The last check of the field: its language, text and the names skipped; what it found; how long it took.
        std::string lang, text;
        std::vector<std::string> skip;
        std::size_t generation = 0, checked_generation = SIZE_MAX;  // the words known changed
        std::vector<spelling::Word> unknown;
        double ms = 0;
        // A right click on an unknown word: its bytes in the field, the word, its language, the close words.
        struct Menu {
            std::size_t begin = 0, end = 0;
            std::string word, lang;
            std::vector<std::string> close;
        };
        std::optional<Menu> menu;
        bool menu_asked = false;
        std::string card;         // the language whose dictionary's card shows, before its download
        std::string downloading;  // the language being downloaded
        std::string download_error;
        bool refocus = false;  // the field given the keys back, its menu or card closed
    };
    SpellState spell_;
    Job<std::string, DownloadProgress> spell_job_{jobs_};
    std::map<std::string, Job<std::shared_ptr<spelling::Dictionary>>> spell_loads_;
    // The clock times of the game shown, small after each move, when it has some (typed or read).
    [[nodiscard]] bool notationClocks() const;
    [[nodiscard]] std::string clockTag(const ReplayMove& m) const;
    [[nodiscard]] std::string clockTip(const ReplayMove& m) const;  // its times named, and how to type one
    void keepPastedRest(const std::string& text);  // a pasted sheet that stops at a move: the rest waits
    struct SheetRepair {
        std::string key;  // what was searched: the line's end and its moves waiting
        chess::Board board;
        std::vector<PendingMove> pending;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::future<study::RepairSearch> job;
        std::optional<study::RepairSearch> found;
        double ms = 0;  // how long it took
        // A pair's moves of the side to move ordered: by the analysis engine (a short MultiPV search), else by the
        // databases' trees, else in SAN order.
        enum class Order : uint8_t { San, Trees, Engine, Searching };
        Order order = Order::San;
        std::shared_ptr<EngineWorkers> workers;
        uint64_t task = 0;
        std::string engine;  // its name
        std::chrono::steady_clock::time_point started;
    };
    SheetRepair sheet_repair_;
    void pollSheetRepair();  // the search done, the pair's order asked of the engine and read
    // The Chess space's column beside the board (mockups M2 and M3, view_board_tree.cpp): its tabs (Alt+1 to Alt+4),
    // the opening tree of the databases and books, the reference games of the position.
    void drawChessColumn();
    void drawChessTabs(bool notation = true);  // the tabs and the one chosen
    void drawBoardTree();
    // The Questions tab (Alt+5, mockup M5, board 2; view_board_questions.cpp): questions about the position, answered
    // by the assistant from what the engine, the databases and the tables establish; the first time, the card that
    // offers its model (board 1).
    void drawBoardQuestions();
    void drawAssistantFirstUse();
    // `text` as the user reads it; `asked`, when not empty, what the assistant is given (a suggestion, in its own
    // language).
    // `at_ply`: a position of the line shown other than the board's, where the question is asked.
    void askQuestion(const std::string& text, const std::string& asked = {}, std::optional<int> at_ply = std::nullopt);
    // The tables a question or a comment is answered with (#42): the board's position and the one before it, of seven
    // pieces or fewer, taught by the disk's tables or by the answers Lichess gave that the profile kept (nothing is
    // asked); none when they know neither.
    [[nodiscard]] std::shared_ptr<commentary::Tablebases> boardPositionTables();
    void pollQuestions();  // once a frame: the answers that came, the assistant's download and unloading
    // Settings › Assistant (M5, board 5): where it stands, its model, where it runs, when it unloads.
    void drawAssistantSettings(float label);
    // What the assistant is doing, for the home's « In progress »: its download, its model loaded; empty otherwise.
    [[nodiscard]] std::string assistantStatus() const;
    // The running tournament whose engines use the GPU, by its name; empty when none.
    [[nodiscard]] std::string gpuTournament() const;
    // An answer put in the notation, on the move it was asked after: the assistant's comment, beside the one the move
    // may have (#60), after the assistant's earlier one.
    void addAssistantComment(const std::string& text, int line, int ply, const std::string& fen,
                             const std::vector<std::string>& basis = {});
    // What the assistant's comments written in this session rest on, by their text: said when one is hovered (R9).
    std::map<std::string, std::vector<std::string>> assistant_basis_;
    [[nodiscard]] std::vector<std::string> commentBasis(bool from_review);
    // Shared with the tasks that ask it (a comment, a story, an answer), which may outlive App's other members.
    std::shared_ptr<AssistantService> assistant_;

    // The engine picker (#59, mockup M9; view_engine_picker.cpp): the strongest engines from their authors' GitHub
    // releases, the build this processor runs downloaded, checked, started and added to the library; the card that
    // offers Gaia where an engine is first needed; the new versions of the engines taken from it.
    struct PickerEngine {
        std::string id;
        bool asked = false;  // its releases are asked of GitHub (or read from the profile), or were
        std::optional<catalogue::Releases> releases;
        catalogue::Pick pick;
        std::shared_ptr<DownloadProgress> progress;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::future<catalogue::InstallResult> install;
        bool install_when_known = false;  // asked to install before its releases came
        bool keep_old           = false;  // an update keeps the version before as an engine of its own
        bool for_board          = false;  // from the first-need card: the analysis engine once installed
        bool for_play           = false;  // from a variant's offer on the Play page: its opponent once installed
        std::string result;               // how its last install ended
        bool result_error = false;
        std::filesystem::path result_file;  // the file a download that failed was for, out of `result` (#141)
    };
    struct EnginePicker {
        bool open = false;
        catalogue::Catalogue catalogue;
        bool catalogue_read    = false;
        bool catalogue_fetched = false;
        std::future<catalogue::Catalogue> catalogue_job;  // the repository's, once a day
        std::vector<PickerEngine> engines;                // in the catalogue's order
        std::deque<std::string> to_ask;                   // ids whose releases are to be asked, one at a time
        std::string asking;
        std::future<catalogue::Releases> answer;
        bool limited = false;                         // GitHub refused more requests: none asked again this session
        std::vector<catalogue::Installed> installed;  // installed.json, read again after an install
        bool installed_read = false;
        std::chrono::steady_clock::time_point updates_checked{};  // when the library's engines were last looked at
        bool updates_asked = false;
    } picker_;
    std::optional<CpuFeatures> cpu_;  // detected once
    [[nodiscard]] const CpuFeatures& cpu();
    // The kept or built-in catalogue, at once; with `fetch`, the repository's in the background, once a session.
    // The engines are made from it the first time only (syncPickerEngines): a PickerEngine& stays valid across it.
    void readPickerCatalogue(bool fetch);
    void syncPickerEngines();
    [[nodiscard]] PickerEngine* pickerEngine(std::string_view id);
    void askReleases(PickerEngine& e);  // queued; the profile's copy of the last day, else GitHub
    void openEnginePicker();
    void pollEnginePicker();  // every frame: the catalogue, the answers, the installs
    // An engine's old versions (#65, decided in M9, point 5; engine_versions.hpp, view_engine_versions.cpp): once an
    // update retired one, its folder is deleted when no tournament that is not over plays it, checked again at the end
    // of each tournament; "Keep … too" keeps one for good. The card lists the versions on the disk; a notice at the
    // window's corner says each one deleted.
    struct VersionCheck {
        std::future<std::vector<catalogue::Deleted>> result;
        std::string ended;     // the tournament whose end asked for it
        std::string replaced;  // the version an update brought, when an update asked for it
    };
    std::optional<VersionCheck> version_check_;
    bool version_check_again_ = false;  // asked while one ran: what it says next
    std::string version_check_ended_, version_check_replaced_;
    std::shared_ptr<tour::SummaryCache> version_summaries_ = std::make_shared<tour::SummaryCache>();
    struct VersionNotice {
        std::string text;
        bool warning = false;
        std::string engine;  // the library's engine whose card it opens
        std::chrono::steady_clock::time_point since;
    };
    std::vector<VersionNotice> version_notices_;
    struct VersionsShown {
        std::string id;
        std::vector<catalogue::DiskVersion> versions;
        std::chrono::steady_clock::time_point at;
    };
    std::optional<VersionsShown> versions_shown_;  // the card's list, read again every few seconds
    std::string version_armed_;                    // "Stop keeping it" or "Delete it" pressed once: its folder
    // A button of the card pressed: done at the next frame's start, the library changing (the card holds an engine of
    // it by reference while it draws).
    struct VersionAction {
        bool keep = true;  // "Keep … too"; else "Stop keeping it" or "Delete it"
        catalogue::DiskVersion version;
    };
    std::optional<VersionAction> version_action_;
    struct VersionDownload {
        std::string id, version;
        std::shared_ptr<DownloadProgress> progress = std::make_shared<DownloadProgress>();
        std::shared_ptr<std::atomic<bool>> cancel  = std::make_shared<std::atomic<bool>>(false);
        std::future<catalogue::InstallResult> result;
    };
    std::optional<VersionDownload> version_download_;
    std::string version_download_error_;
    std::filesystem::path version_download_file_;  // the file it was for, out of the words (#141)
    bool versions_checked_ = false;  // once at the start
    void checkVersions(std::string ended = {}, std::string replaced = {});
    void pollEngineVersions();
    [[nodiscard]] std::vector<catalogue::ProgramUser> programUsers() const;  // the tournaments not over
    void drawEngineVersions(const EngineEntry& e);      // on the card of an engine taken from the picker
    void drawVersionNotice();                           // a version deleted, at the window's corner
    void keepVersion(const catalogue::DiskVersion& v);  // "Keep … too": an engine of its own in the library
    void dropVersion(const catalogue::DiskVersion& v);  // "Stop keeping it", "Delete it"
    void drawEnginePicker();  // in place of the Engines page while open
    void installPicked(PickerEngine& e, bool keep_old = false);
    void pickerInstalled(PickerEngine& e, catalogue::InstallResult result);
    // An engine for what needs one (the analysis, the questions, the review), Gaia offered first (M9, board 2). `why`
    // says what needs it.
    void drawFirstEngineCard(const char* why);
    // The version installed of a library engine taken from the catalogue, and the newer one its releases offer: empty
    // when there is none, or it is not known yet.
    [[nodiscard]] std::string installedVersion(const EngineEntry& e);
    [[nodiscard]] std::string newerVersion(const EngineEntry& e);
    void checkEngineUpdates();  // the Engines page shown: the library's engines from the catalogue, once a day
    void drawEngineUpdates();   // their new versions, above the engine list
    std::shared_ptr<EngineOracle> oracle_;  // the engine that answers, the analysis's, kept while it is the same
    struct QuestionResult {
        std::variant<commentary::Answered, commentary::Problem> answer = commentary::Problem::NoEngine;
        std::string error;
        // Two moves compared: the position they are played from, and what the databases hold of it.
        std::optional<commentary::Position> from;
        std::optional<commentary::References> refs;
    };
    struct QuestionAsked {
        std::string question;
        std::string fen;  // the position it was asked in, on the move (line, ply) of the game
        int line = -1, ply = 0;
        std::string engine;                            // the engine that answered, for what the answer rests on
        std::vector<commentary::ReferenceBase> bases;  // the databases it looked in: a game it names opens from them
        std::future<QuestionResult> answer;
        // Its model refuses the next request once set: a question left stops there (#98).
        std::shared_ptr<std::atomic<bool>> cancel = std::make_shared<std::atomic<bool>>(false);
        std::optional<QuestionResult> done;
    };
    std::vector<QuestionAsked> questions_;                     // this game's, the oldest first
    void leaveQuestions();  // those being answered cancelled, ending out of sight (#98)
    // A question's card: the question, its answer, the comparison of two moves, what it rests on, its gestures;
    // `remove` set when "Remove" was clicked.
    void drawQuestionCard(std::size_t index, std::optional<std::size_t>& remove);
    std::array<char, 512> question_text_{};
    bool question_focus_ = false;  // the question's field takes the keys at its next drawing
    // The assistant's comments on the board (M5, boards 3 and 4; view_board_assist.cpp): Alt+C on the move shown, the
    // key moments of the reviewed game in the background, the game annotated from its review. Each one change.
    void commentBoardMove();
    void commentKeyMoments();
    void annotateBoardGame();
    // The annotation runs on a thread of its own while it asks the engine about tempting moves (#204); its result is
    // written once it ends, on the game it was made from. Its settings open under its button (#205).
    struct AnnotateJob {
        std::future<std::pair<GameTree, std::vector<int>>> result;
        std::string before;  // the game's PGN when it started
    };
    std::optional<AnnotateJob> annotate_job_;
    bool annotate_open_ = false;
    void pollAnnotate();
    void drawAnnotateSettings();
    void pollBoardComments();
    void drawCommentProgress();  // the key moments being commented: how many, Cancel
    void drawReviewAssistant();  // the review tab's story of the game and the assistant's gestures
    void drawReviewCurve();      // the review tab's head: White's chances, the key moments as dots (M5, board 4)
    // A tournament's game on the study Board (#87, mockup M12, board 8): the review tab's head is the curve of the two
    // engines that played it, from the game alone, the review's over it once done; their moves' times under it, their
    // figures and the moments that stand out. Drawn by drawGameCurve(), the review's alone when it is null.
    void drawEnginesCurve();
    void drawGameCurve(const EngineCurves* engines);
    void drawEngineMoveTip(int ply, const MoveReview& judged);  // a move's fields in full, under the mouse
    void drawEngineTagChips();             // what the notation shows beside the moves of engines: the setting
    void boardExpectedVariation(int ply);  // the line the engine of move `ply` expected after it, a variation
    [[nodiscard]] EngineTags engineTags() const;
    // The commentary's review of the board's game, from its judging analysis; made again when that changes.
    [[nodiscard]] std::shared_ptr<const CommentaryReview> boardCommentaryReview();
    struct CommentJob {
        std::vector<AssistantTarget> targets;
        int total                                 = 0;
        bool key_moments                          = false;
        uint64_t game                             = 0;  // the board's game it was asked for (board_game_serial_)
        std::shared_ptr<std::atomic<int>> done    = std::make_shared<std::atomic<int>>(0);
        std::shared_ptr<std::atomic<bool>> cancel = std::make_shared<std::atomic<bool>>(false);
        std::future<std::vector<std::string>> texts;  // one per target, empty when none
        std::vector<std::string> basis;               // what they rest on (commentBasis())
        std::string lang;                             // the language they are written in, marked so (#190)
    };
    std::optional<CommentJob> comment_job_;
    // Every move explained (#94, mockup M13, board 7, point 15): the board's game's explanations, kept with its review
    // (explained.hpp) and shown in the Explained tab beside the moves; made in the background, line by line, their
    // partial results shown while they come.
    struct ExplainJob {
        uint64_t game                     = 0;  // board_game_serial_
        std::shared_ptr<std::mutex> mutex = std::make_shared<std::mutex>();
        std::shared_ptr<Explained> made;  // under mutex
        std::shared_ptr<std::atomic<int>> done    = std::make_shared<std::atomic<int>>(0);
        std::shared_ptr<std::atomic<bool>> cancel = std::make_shared<std::atomic<bool>>(false);
        int total                                 = 0;
        std::future<void> finished;
    };
    std::optional<ExplainJob> explain_job_;
    std::optional<Explained> explained_;
    std::string explained_of_;           // the game and language the explanations were read for
    int explained_filter_      = 0;      // 0 every move, 1 the moves that matter, 2 the key moments
    bool explain_after_review_ = false;  // asked before the review: made once it is done
    // "Why not?" (#94, mockup M13, board 7, point 16): the Questions' Compare action asked with one key, wherever a
    // move is shown (Alt+Q after a variation tried, the right click on an engine's line or a move of the Tree tab, the
    // guided visit): `asked` against `reference`, both UCI moves of the position `at_ply` of the line shown.
    void whyNot(int at_ply, const std::string& asked, const std::string& reference);
    // The move a move is set against at a position: the game's move there, else the engine's best, else its second.
    [[nodiscard]] std::string whyNotReference(const chess::Board& before, const std::string& asked);
    void whyNotHere();  // Alt+Q: the variation's move against the game's, or the game's move against the review's best
    std::string why_not_move_;  // the engine's line right-clicked: its first move
    // The guided visit (#94, point 16, visit.hpp): the key moments of the review, "what would you have played?", the
    // answer judged as Guess the moves judges it, the engine's move and why; a wrong answer a card of the day's queue.
    struct VisitRun {
        using Phase = VisitPhase;
        std::vector<std::size_t> moments;  // the plies of the moves visited, in the game's order
        std::size_t current = 0;
        Phase phase         = Phase::Asking;
        std::shared_ptr<const CommentaryReview> review;
        GameReview analysis;  // the review's analysis it was made from
        std::string best;     // the engine's move at the moment (UCI)
        chess::Move answer{};
        bool answered = false, dont_know = false;
        Analyser engine;  // the analysis's, one thread, a second a move: the engine's move and the answer
        AnalysisPosition best_position, answer_position;
        std::optional<fastchess::Score> best_score, answer_score;  // the other side's, to move after each
        bool answer_asked = false;
        VisitVerdict verdict;
        bool card = false;  // the answer became a card of the day's queue
        std::string explanation;
        struct Result {
            std::size_t ply = 0;
            std::string answer;  // UCI, empty for "I don't know"
            int points = 0;
            bool card  = false;
        };
        std::vector<Result> results;
        std::optional<std::size_t> question;  // its "Why not?" question, in questions_
        int line = -1, ply = 0;               // the board as it was
        uint64_t game = 0;                    // board_game_serial_
    };
    std::unique_ptr<VisitRun> visit_;
    bool visit_when_read_ = false;  // --focus board-visit=FILE: started once the game's review is read

    // "Check the endgames against the tables" (#94 with #42, mockup M13, board 7, point 20): a finished tournament's
    // games that reached seven pieces or fewer against the tables, asked from its menu (the right button on its header
    // or its row on the Tournaments page) or Ctrl+K; its card under the tournament's header, nothing shown before.
    struct EndgameCheckRun {
        std::filesystem::path dir;
        std::string name;
        std::future<EndgameCheckGames> reading;  // its games and their checks
        std::vector<CheckedGame> games;
        std::vector<std::unique_ptr<EndgameGameCheck>> checks;
        std::size_t current = 0;  // the game being checked
        // The request out to Lichess's tables, one at a time: the game and the position it is for.
        std::future<lichess::Answer<lichess::Tablebase>> asking;
        std::size_t asking_game = 0, asking_ply = 0;
        std::shared_ptr<std::atomic<bool>> cancel = std::make_shared<std::atomic<bool>>(false);
        bool consent                              = false;  // a position waits for the user's word on Lichess's tables
        bool allowed = false, not_now = false;              // Lichess's tables for this check, or not now
        int from_disk = 0, from_profile = 0, from_lichess = 0;  // the positions each source told, Lichess's asked
        std::map<std::string, TablesSays> told;                 // by FEN: a position two games reached is asked once
        std::string error;                                      // why the games could not be read
        lichess::Failure failure;  // Lichess's tables', the check waiting for "Try again" (a 429's for the pause)
        std::optional<EndgameCheckSummary> summary;
    };
    std::unique_ptr<EndgameCheckRun> endgame_check_;
    void startEndgameCheck(const std::filesystem::path& dir);
    void closeEndgameCheck();
    void pollEndgameCheck();
    void drawEndgameCheck();
    // A finished tournament's menu, the right button on it: its page's header, its row on the Tournaments page.
    void drawTournamentMenu(const std::filesystem::path& dir);
    void drawRowMenu(const std::filesystem::path& dir);  // the same on its row of the Tournaments page
    void startVisit();
    void visitShowMoment();
    void visitAnswer(chess::Move move);
    void visitDontKnow();
    void visitJudged();
    void visitNext();
    void stopVisit();
    void pollVisit();
    void visitWhyNot();
    void drawVisitPage();
    void drawVisitColumn();              // the moments, the question, the answer and why
    void explainEveryMove();             // "Explain every move" (the review first when there is none)
    void startExplaining(bool rest);     // `rest`: the lines not written yet of those kept
    void pollExplained();
    void drawBoardExplained();      // the Explained tab beside the moves
    void writeExplainedIntoGame();  // "Write them into the game": the assistant's comments, one change
    std::shared_ptr<const CommentaryReview> board_commentary_;
    std::string board_commentary_of_;
    EngineCurves engine_curves_;    // the board's tournament game as its engines saw it (#87)
    std::string engine_curves_of_;  // the game it is of, and the language of its sentences
    // How far the board's game followed theory, against a database of the user's (the Tree tab's, else the first with
    // a tree): its book moves are not judged, its novelty is told. Looked for in the background.
    struct TheoryJob {
        std::string of;
        std::future<commentary::Opening> done;
    };
    std::optional<TheoryJob> theory_job_;
    std::string theory_of_;  // the game and database board_theory_ is of
    commentary::Opening board_theory_;
    commentary::Opening board_theory_used_;      // the same, ended before the first error the engine sees
    std::string board_theory_base_;              // the database's name, for what the review says
    [[nodiscard]] std::string boardTheoryKey();  // the game and the database its theory is looked for in; empty: none
    // The moves the review singles out, each with its template comment held to the boards (#64): the review tab's key
    // moments in words.
    std::vector<std::pair<std::size_t, std::string>> review_moments_;
    std::string review_moments_of_;
    // The story of the game as the templates tell it, held to the boards (commentary::heldStory()), and what each side
    // should work on, from the same review.
    std::vector<commentary::StoryPassage> review_story_;
    std::vector<commentary::WorkOn> review_work_on_;
    std::string review_story_of_;
    // The story told by the assistant's model (#62, mockup M11, board 5): written in the background once per review and
    // language when the model is there, again on "Write it again"; the templates' meanwhile, and without the model.
    struct StoryJob {
        std::string of;  // the review it is written for (review_story_of_)
        uint32_t round                            = 0;
        int total                                 = 0;  // its passages
        std::shared_ptr<std::atomic<int>> done    = std::make_shared<std::atomic<int>>(0);
        std::shared_ptr<std::atomic<bool>> cancel = std::make_shared<std::atomic<bool>>(false);
        std::vector<std::string> templ;  // the templates' passages it tells again
        // The passages, and why the model gave no answer when it gave none.
        std::future<std::pair<std::vector<commentary::StoryPassage>, std::string>> story;
    };
    std::optional<StoryJob> story_job_;
    // An opening report's jobs let go (a report made again, another opened): cancelled and parked in jobs_ until they
    // end (#91, #105).
    void leaveReportJobs();
    std::vector<commentary::StoryPassage> model_story_;
    std::string model_story_of_;      // the review it was written for
    std::string model_story_error_;   // why the model gave no answer
    std::string story_cancelled_of_;  // the review whose story was cancelled: the templates' until "Write it again"
    uint32_t model_story_round_ = 0;
    bool story_template_shown_  = false;  // "The template version" asked
    // Why the story stays the templates': the model is not there, it has not learnt RookStudio's comments, or a
    // tournament has the processor; empty when the model can write it.
    [[nodiscard]] std::string storyWithoutModel() const;
    void writeStory(bool again);  // the model writes the review's story, in the background; `again`: told otherwise
    void pollStory();             // once a frame: the story written
    void drawReviewStory(const CommentaryReview& review);  // the review tab's story, the model's or the templates'
    [[nodiscard]] std::string storyText() const;           // the story shown, as "Copy it" copies it
    // Lichess's tables for the review's endgame (#42, M5 board 4): the game's positions of seven men or fewer asked
    // once each, with « Always » for the tables on the Lichess page or for this game alone, in the background; taught
    // to tables the review is then held to (review_tables.hpp).
    struct ReviewTablesJob {
        std::string of;  // the game it asks for
        std::shared_ptr<std::atomic<bool>> cancel = std::make_shared<std::atomic<bool>>(false);
        std::shared_ptr<std::atomic<int>> done    = std::make_shared<std::atomic<int>>(0);
        int total                                 = 0;
        std::future<lichess::Failure> finished;  // why it stopped early, none when it went to the end
    };
    std::optional<ReviewTablesJob> review_tables_job_;
    std::shared_ptr<commentary::Tablebases> review_tables_;  // what they were taught, for review_tables_of_
    std::string review_tables_of_;                           // the game they are of
    int review_tables_taught_ = 0;  // positions dealt with when the review was last made: part of its key
    std::vector<TablePosition> review_tables_positions_;              // the game's positions they could be taught about
    std::shared_ptr<const commentary::MainLine> review_tables_line_;  // the game, as the tables read it
    bool review_tables_started_ = false;                              // asked for this game already
    bool review_tables_once_    = false;                              // asked for this game, without « Always »
    bool review_tables_not_now_ = false;                              // not asked for this game
    lichess::Failure review_tables_error_;
    void updateReviewTables();  // a new game's tables; the asking started when allowed, its end taken
    void drawReviewTables();    // the review's line about them: the question, the asking, what they judged
    [[nodiscard]] const commentary::Tablebases* reviewTables() const;  // when taught anything
    uint64_t board_game_serial_ = 0;  // one more at each game put on the board
    void drawBoardReferences();
    // 0 the notation, 1 the analysis, 2 the opening tree, 3 the reference games, 4 questions, 5 the endgames (#42)
    int board_side_tab_  = 0;
    int engine_menu_ply_ = -1;  // the tournament engine's move whose menu is open in the notation (#87)
    int move_menu_ply_   = -1;  // the move whose menu is open in the notation: its ply in its line (#178)
    struct TreeRow {
        std::string shares;  // My databases: each database's games, said over the Games column
        std::string san;
        chess::Move move;
        uint64_t games = 0;                           // or a book's weight, in thousandths
        double white = 0, draws = 0, black = 0;       // the shares of the games with a result
        int score = -1, elo = 0, perf = 0, last = 0;  // for the side to move; -1 or 0 when not known
        std::string months;  // Lichess's explorer: where its position's games month by month are kept (#56)
        int book           = 0;  // a CTG book's colour (#68): 1 its main move (green), -1 not for a tournament (red)
        uint8_t symbol     = 0;  // a CTG book's symbol of the move, and its evaluation of the position after it
        uint8_t evaluation = 0;
        // The list's tree (#172): its games year by year from the tree's first year, and its trend (study::Trend).
        std::vector<uint32_t> years;
        uint16_t first_year = 0;
        int trend           = 0;
    };
    std::vector<TreeRow> tree_rows_;
    std::string tree_rows_of_;  // the position and the source the rows are of
    int tree_db_      = -1;     // the database the Tree tab shows (the shelf's index); -1: My databases, or a book
    std::set<std::filesystem::path> tree_left_;  // the databases My databases leaves out (folders), by its menu
    int tree_row_     = -1;     // the row chosen with Up and Down: Enter plays it, * stars it; -1 none
    bool tree_scroll_ = false;  // the row chosen brought into view
    // A move to choose once the rows of the position `tree_pick_at_` (chess.hpp's key) are there: the gap a line of In
    // your lines is left by (#178).
    std::string tree_pick_;
    uint64_t tree_pick_at_ = 0;
    void drawTreeNovelty(std::size_t index);
    // The tree of the list shown on the Databases page (#172): made in the background, its rows in the band chosen.
    struct FilterTreeJob {
        std::string of;
        std::future<study::FilterTree> result;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<std::atomic<uint64_t>> done;
        uint64_t total = 0;
    };
    std::optional<FilterTreeJob> filter_tree_job_;
    std::optional<study::FilterTree> filter_tree_;
    std::string filter_tree_of_;        // what filter_tree_ is of
    std::string filter_rows_of_;        // and the rows made of it, with the band
    std::string filter_tree_said_;      // the main line overtaken, said
    int tree_band_            = -1;     // -1 every band, else study::ratingBand()'s
    bool tree_filter_request_ = false;  // the list's tree asked for from the Databases page
    void filterTreeRows(const std::string& fen);
    void drawFilterTreeHead();
    void drawFilterTreeOrders();
    void drawTreeYears(const TreeRow& row);
    // Striking games (#170, view_striking.cpp): the hunt over a list's games, its panel over the list, what it found
    // kept in the profile by database (striking/); the Board's game's sacrifices marked.
    std::unique_ptr<StrikingHunt> striking_;
    std::string striking_folder_;  // the database the hunt is of
    bool striking_open_ = false;
    int striking_kind_  = 0;  // 0 both, 1 sacrifices, 2 combinations
    std::string striking_said_;
    std::map<std::string, std::map<study::GameId, StrikingHunt::Found>> striking_kept_;  // by folder
    std::unique_ptr<StrikingHunt> board_striking_;
    int board_striking_line_ = -1;
    void startStrikingHunt();
    void pollStriking();
    void drawStrikingPanel();
    [[nodiscard]] const std::map<study::GameId, StrikingHunt::Found>& strikingOf(const std::string& folder);
    void saveStriking(const std::string& folder);
    void markBoardSacrifices();
    // Exercises drawn from a database's games (#212, view_exercise_hunt.cpp, exercise_hunt.hpp): one search at a time,
    // its panel under the list (what to look for, the engine, the estimate; then its progress, Pause, Cancel, Solve
    // those already found), its line in Home's In progress, its state in the profile (exercise-hunt.json) so that it
    // goes on where it was after a restart; what it finds fills a collection of the puzzles' (#128).
    std::unique_ptr<ExerciseHunt> hunt_;
    std::optional<HuntState> hunt_state_;  // the search kept: running, paused, or waiting for its database or engine
    bool hunt_read_         = false;       // the profile's state read once
    bool hunt_dirty_        = false;       // something to write since the last write
    double hunt_written_at_ = 0;
    double hunt_tick_       = 0;      // the time of the last frame it ran at
    double hunt_tried_at_   = -10;    // its last start that could not be (its database, its engine)
    std::string hunt_said_;           // why it does not run, said on its card
    bool hunt_panel_        = false;  // the panel under the list
    bool hunt_panel_closed_ = false;  // its running card folded by its ×
    int hunt_panel_frame_   = -1;     // the frame the panel opened at: its Enter starts nothing
    bool hunt_wins_ = true, hunt_saves_ = true, hunt_mine_ = false;
    int hunt_threads_   = 0;     // the processes asked for; 0: what the computer's share leaves now
    float hunt_panel_h_ = 0;     // its height at the last frame, kept under the list
    std::string hunt_mine_key_;  // the games the user's side was counted in (the estimate)
    uint64_t hunt_mine_games_ = 0;
    void openHuntPanel();
    void drawHuntPanel();
    void drawHuntStart(std::size_t index);
    void drawHuntRunning();
    [[nodiscard]] float huntPanelHeight() const;
    [[nodiscard]] bool huntTakesEnter() const;
    void startHunt();
    void pollHunt();
    void finishHunt();       // every game gone through: said, in the log, its state let go
    bool keepHuntResults();  // what its processes finished, into its collection; false when that is gone
    void flushHunt(bool now);
    void cancelHunt();
    void pauseHunt(bool paused);
    void solveHunt();
    void showHuntCollection();
    void drawHuntHome();
    void addHuntCommands(const std::function<void(std::string, std::string, std::function<void()>)>& add);
    void stopHuntAtQuit();
    [[nodiscard]] int huntAllowance() const;
    [[nodiscard]] bool huntWaits() const;
    // Games like the Board's (#169, view_alike.cpp): the likeness chosen, searched in each database of the user's, in
    // place of the Board's tabs.
    struct AlikeJob {
        std::filesystem::path folder;
        std::string name;
        std::shared_ptr<const study::Snapshot> snapshot;
        std::unique_ptr<study::Search> search;
        std::size_t part = 0;                // the search's parts read so far
        uint64_t found   = 0;                // the games found in them, the Board's own left out
        std::vector<study::SearchHit> hits;  // the first of them, those listed
    };
    // What a likeness asks of the databases: its query, or why there is none; the players a game must have.
    struct AlikeAsk {
        std::optional<study::SearchQuery> query;
        std::string said;
        std::vector<std::string> players;  // folded
    };
    struct AlikeRow {
        std::filesystem::path folder;
        std::string name;
        std::shared_ptr<const study::Snapshot> snapshot;
        study::GameId id = 0;
        uint32_t ply     = 0;
    };
    bool alike_open_ = false;
    int alike_kind_  = 0;
    std::vector<AlikeJob> alike_jobs_;
    std::vector<AlikeRow> alike_rows_;
    std::vector<std::string> alike_players_;  // folded
    std::string alike_said_;
    std::string alike_of_,
        alike_next_;  // what the list is of (alikeKey()); what the Board shows now, when not the same
    double alike_next_since_ = 0;
    void openAlike(int kind);
    [[nodiscard]] AlikeAsk alikeAsk(int kind) const;
    [[nodiscard]] std::string alikeKey() const;
    void followAlike();  // the Board moved: the likeness asked again
    void readAlike(AlikeJob& job);
    void drawAlikePanel();
    void openAlikeList(std::size_t count, std::size_t row);
    [[nodiscard]] std::string alikeShared(const study::HeaderRow& row, uint32_t ply) const;
    void drawTreeBookMark(const TreeRow& row);  // a CTG book's colour and symbols of a move (#68)  // where the game's
                                                // line leaves the database, under the tree's summary
    // The tree's move under the mouse or chosen, an arrow on the board the next frame, with the position it is of.
    struct TreeArrow {
        chess::Move move;
        uint64_t position = 0;
    };
    std::optional<TreeArrow> tree_arrow_;
    // Where the game's line leaves the database shown (M3): the first ply after which no game reaches its position,
    // confirmed by a position search, since the tree does not see a position a single game reaches.
    struct NoveltyJob {
        std::string of;  // the database, its snapshot, the line
        std::optional<uint32_t> ply;
        std::unique_ptr<study::Search> search;  // the games through the position after it
        bool confirmed = false;                 // none found
        uint64_t found = 0;
        StoreFailure error;  // why the tree could not tell it (#139: a damaged tree), said in its place
    };
    NoveltyJob tree_novelty_;
    std::string tree_summary_;
    // A tree of the rows that could not be read (#139), with the store's code: the summary says it, no novelty is
    // looked for.
    StoreFailure tree_unread_;
    bool tree_book_  = false;  // the rows are a book's weights
    std::string tree_book_path_;  // that book's file, for Ctrl+K "Edit the book…" (#181)
    int tree_source_ = 0;      // the databases with a tree, the library's Polyglot books, then Lichess's explorer
    // Lichess's explorer in the Tree tab (M3, board 2; M4): its answers this session, by position and source.
    std::map<std::string, lichess::Answer<lichess::Explorer>> explorer_answers_;
    std::future<lichess::Answer<lichess::Explorer>> explorer_job_;
    double explorer_job_since_ = 0;  // when it was asked
    std::map<std::string, double>
        explorer_failed_;  // a question Lichess did not answer, and when: asked again after a minute
    std::string explorer_asked_;
    void drawLichessTreeCard(bool linked);  // what the source needs: a linked account, the explorer allowed
    // The Tree tab's rows from Lichess's explorer (0 the masters, 1 Lichess's players, 2 the player), asked when the
    // position has stayed a moment; false when the card that source needs is drawn instead.
    bool lichessTreeRows(int source, const std::string& fen);
    // The tree, more (#56, mockup M8, board "Prep"): each move's games month by month for Lichess's players (a
    // request a move, when the user asks for it), and the games the explorer names, opened on the board by a click.
    std::future<lichess::Answer<lichess::Explorer>> explorer_month_job_;
    std::string explorer_month_asked_;
    std::vector<lichess::ExplorerGame> tree_games_;  // those of the answer shown
    int tree_games_source_ = -1;                     // 0 the masters', 1 Lichess's
    std::future<lichess::Answer<std::string>> explorer_game_job_;
    std::string explorer_game_title_, explorer_game_fen_;
    lichess::Failure explorer_game_error_;  // as it came (#141), worded where it is said
    void pollExplorerMonths();
    void drawTreeGames();
    void drawTreeMonths(const std::string& key);  // a move's months, as a line in its row
    // FIDE cards for the players of the databases (#57, mockup M8, board "Prep"): on demand only, kept in the profile.
    std::unique_ptr<lichess::FideCards> fide_cards_;
    [[nodiscard]] lichess::FideCards& fideCards();
    struct FideAsk {
        std::string name;  // as the database writes it
        int64_t id = 0;    // the FIDE id the game gives, 0 without
        std::future<lichess::Answer<lichess::FideCard>> card;
        std::future<lichess::Answer<std::vector<lichess::FideCard>>> search;
        std::optional<std::vector<lichess::FideCard>> choices;  // namesakes: the user chooses
        std::optional<lichess::FideCard> shown;
        lichess::Failure error;  // Lichess's as it came (#141); no namesake on the list, in its own words
        // Its photo and its rating month by month (#225): each asked once on a gesture, one request a player (the
        // card asked again first when it was FIDE's list's, for the photo's address).
        std::future<lichess::Answer<lichess::FideCard>> photo_card;
        std::future<lichess::Answer<std::string>> photo;
        std::future<lichess::Answer<study::FideHistory>> history;
        lichess::Failure photo_error, history_error;
        bool photo_none  = false;  // Lichess has no photo of them
        bool photo_tried = false;  // asked by the setting "always" already
        bool from_list   = false;  // the card is FIDE's list's (browsed), not Lichess's
    };
    std::optional<FideAsk> fide_ask_;
    bool fide_popup_ = false;  // opened the next frame
    void askFideCard(std::string name, int64_t id);
    // A card known already (FIDE's list browsed): shown, nothing asked.
    void showFideCard(lichess::FideCard card, std::string name);
    void pollFideCards();
    void drawFideCard(const lichess::FideCard& card);  // its lines
    void drawFidePopup();                              // the card asked for, or the namesakes, by the mouse
    void drawFideAsk(FideAsk& ask);                    // the popup's content
    // The photos: the setting on the card itself (R1, the profile's "fide_photos"), the pictures kept beside the
    // cards (lichess-cache/fide-photos/), made textures once shown.
    enum class FidePhotos : uint8_t { OnRequest, Always, Never };
    [[nodiscard]] FidePhotos fidePhotos();
    void setFidePhotos(FidePhotos photos);
    std::optional<FidePhotos> fide_photos_;
    [[nodiscard]] std::filesystem::path fidePhotoFolder() const;
    struct FidePicture {
        ImTextureID texture = ImTextureID_Invalid;
        int width = 0, height = 0;
        bool unreadable = false;  // kept, but not a picture this build decodes
    };
    std::map<int64_t, FidePicture> fide_pictures_;
    [[nodiscard]] const FidePicture* fidePicture(int64_t id);
    void askFidePhoto();    // of the card shown
    void askFideHistory();  // of the card shown
    // The rating histories kept (lichess-cache/fide-history.json).
    std::unique_ptr<study::FideHistories> fide_histories_;
    [[nodiscard]] study::FideHistories& fideHistories();
    // The months of a player's curve: Lichess's, the lists' kept, and the list kept now and its month before.
    [[nodiscard]] std::array<study::FideMonths, study::FIDE_SPEEDS> fideCurve(int64_t id);
    void drawFidePhoto(FideAsk& ask);
    void drawFideHistory(FideAsk& ask);
    std::string explorer_seen_;
    double explorer_since_ = 0;
    std::map<std::string, std::shared_ptr<tour::PolyglotBook>> tree_books_;
    std::map<std::string, std::shared_ptr<const study::CtgBook>> tree_ctg_books_;  // the CTG books shown (#68)
    std::string tree_book_request_;  // a book of the library the Tree tab is to show, asked by the Books page (#68)
    bool tree_ctg_ = false;          // the rows are a CTG book's
    struct ReferencesJob {
        std::string of;
        std::future<commentary::References> done;
        std::vector<DatabaseShelf::TreeSource> sources;
    };
    std::optional<ReferencesJob> references_job_;
    commentary::References references_;
    std::vector<DatabaseShelf::TreeSource> references_sources_;
    std::string references_of_;
    // The threads the running tournament's games use now, about: its games times the larger thread count of its
    // engines.
    [[nodiscard]] int tournamentThreads() const;
    // A, on the boards of the other pages: their position on the Board page, analysed.
    void analyseLiveGame(int slot);
    void analyseReplay();
    // Games and positions from elsewhere: a PGN file read in the background, the clipboard, a text.
    void openBoardPgn(const std::filesystem::path& file);
    void pollBoardPgn();
    void showPgnSource(PgnSource source);  // its first game on the board, its games listed
    // Game `index` of the board's PGN source, or of `fresh`, which becomes the board's source once the game shown has
    // been remembered with its own (openOnBoard, the recent games).
    void loadPgnGame(int index, std::optional<PgnSource> fresh = std::nullopt);
    void readOnBoard(const std::string& text, const std::string& name);  // a FEN, a PGN, moves
    void pasteOnBoard();
    void saveBoardPgn();  // asks where, then writes the game with its variations and notes
    void drawPgnGames();
    void openPositionEditor();
    void drawPositionEditor(float size);
    // A game analysed move by move, in the background, by the analysis engine (one line).
    [[nodiscard]] const EngineEntry* analysisEngine();  // the one chosen, or the first that works; null without any
    void startGameReview();
    void cancelGameReview();
    void pollGameReview();
    // How hard the game shown was to play (#202, mockup M22, board 2; view_board_difficulty.cpp): its short pass once
    // the game is analysed, in the background; the strips under the review's curve, the Review tab's figures.
    void pollGameDifficulty();
    void drawDifficultyStrips();
    void drawGameDifficulty();
    // A position's difficulty in words for a key moment ("very sharp: 1 move of 38 held"), empty when not known.
    [[nodiscard]] std::string momentDifficulty(int ply);
    std::unique_ptr<DifficultyRunner> difficulty_runner_;
    ReplayGame difficulty_game_;                      // the game it searches
    std::optional<GameDifficulty> board_difficulty_;  // the game shown's, once known
    std::string board_difficulty_key_;                // its reviewKey()
    bool difficulty_asked_ = false;                   // its pass started once for the game shown
    // The analysis shown with the board's game: the one running for it (its latest values), else the first kept.
    [[nodiscard]] const GameReview* shownReview() const;
    // Every analysis of the board's game, the judging one first: those running with their latest values.
    [[nodiscard]] std::vector<const GameReview*> shownReviews() const;
    // Another engine of the library analyses the board's game too; an analysis judges or goes.
    void addReviewEngine(const std::string& engine);
    void judgeWith(const std::string& engine);
    void removeReview(const std::string& engine);
    void startReviewTask(const EngineEntry& engine, const std::vector<GameReview>& kept);
    [[nodiscard]] std::string judgementTip(int ply, const MoveReview& judged) const;
    // The position after the next (1) or previous (-1) judged move from the board's; -1 when there is none.
    [[nodiscard]] int judgedPly(int direction) const;
    void drawThisMove();  // under the moves: what the engine that played the move said, and each analysis's verdict
    [[nodiscard]] float thisMoveHeight() const;
    // Games between two engines of the library from the board's position, played apart from any tournament.
    void startBoardGames();
    void pollBoardGames();  // every frame: the board follows the game being played
    void drawBoardPlay();   // their settings, then the games as they are played
    // The Board's position as the next tournament's openings, or its candidate moves one opening each (#153): the
    // New tournament page then shows it.
    void tournamentFromBoard(bool candidates);
    [[nodiscard]] int engineThreads(const std::string& name) const;  // a library engine's Threads, 1 without
    void drawQuitModal();

    // The command palette (Ctrl+K) and the guide (F1, the `?` of the page titles), see view_palette.cpp.
    struct PaletteEntry {
        std::string label;
        std::string where;  // the page, the tournament or the menu it belongs to, shown beside it, searched after it
        std::function<void()> run;
        bool fallback = false;  // the guide searched for what is typed: after every other match, which it always is
    };
    void drawPalette();
    [[nodiscard]] std::vector<PaletteEntry> paletteEntries();
    // RookStudio's entries, out of paletteEntries() (view_palette_chess.cpp, #108): made with its add(label, where,
    // run) and page(p), each where it was among fastchess-gui's.
    using PaletteAdd  = std::function<void(std::string, std::string, std::function<void()>)>;
    using PalettePage = std::function<std::function<void()>(Page)>;
    void addEndgameCheckCommands(const PaletteAdd& add, const tour::TournamentState* t, const std::string& name);
    void addAnalysisCommands(const PaletteAdd& add);
    void addVoiceCommands(const PaletteAdd& add);  // the moves said aloud (#250, view_voice.cpp)
    void addNotationCommands(const PaletteAdd& add);
    void addChessCommands(const PaletteAdd& add, const PalettePage& page);
    void addCatalogueCommands(const PaletteAdd& add);  // the catalogue's, and each named opening by its words (#176)
    void addRepertoireTreeCommands(const PaletteAdd& add);  // the repertoire's tree and Train from here (#180)
    void addNoveltyCommands(const PaletteAdd& add);         // novelties along a line, in a branch (#179)
    // A game into the repertoire, In your lines, a position followed (#178).
    void addRepertoireGamesCommands(const PaletteAdd& add);
    [[nodiscard]] const char* guideSection() const;  // the guide's topic of the page and tab shown
    void toggleGuide();                              // F1
    bool palette_request_ = false;                   // opens on the next frame (Ctrl+K, --focus palette)
    std::string palette_query_;
    int palette_selected_ = 0;  // in the matches, best first
    // The guide panel at the right of the page (guide_view.hpp), and the home page's Getting started card hidden.
    GuideView guide_;
    bool getting_started_hidden_ = false;

    // tournaments
    [[nodiscard]] bool isMatch() const;
    void refreshTable();
    void drawTournamentOverview();
    void drawStandings();
    void drawStandingsTable(bool compact);
    void copyStandings(ui::CopyAs as);  // to the clipboard, in the order shown
    void drawStandingsRow(std::size_t i, bool compact, bool swiss);
    void drawPgnOutError();  // when the PGN file of setup "Also append every game to" cannot be written
    // The games from unbalanced openings and the openings replaced, when the tournament looks for them.
    void drawUnbalancedCount();
    void showUnbalancedGames();  // the Games tab, filtered on them
    void drawCrosstable();
    void drawOpponents(int id);  // the games of a participant against each opponent, under the standings table
    void drawTeamScore();        // a team match: the teams' score, its Elo and LOS
    void drawTeamStandings();    // a team match: the score, then each team's engines against the other team's
    void drawSchedule();
    void drawBracket();
    void drawEditPanel();
    void applyTournamentEdit(const tour::Edit& edit);
    void undoTournamentEdit();
    // The Schedule tab's change panel, set to withdraw or replace `participant`: its impact shows before anything
    // changes.
    void openParticipantEdit(tour::Edit::Kind kind, int participant);
    void refreshAfterEdit();
    // A match's statistics and their history read again from its tournament, with the games its observer told since.
    void reloadHistory();
    // The context menu of a finished game (Games and Schedule tabs): play it again, void it, set its result.
    void drawGameMenu(uint32_t encounter, int game);
    // The context menu of a game being played (Live tab, detached boards): end it with a result.
    void drawEndGameMenu(int slot);
    // The result that counts of game `number` (its number()), nullptr when none does; asked of the tournament once
    // per change of it.
    [[nodiscard]] const tour::GameResult* gameResult(uint64_t number);

    // broadcast
    void updateBroadcast();
    void drawBroadcast();
    void drawLichess(bool& changed);
    void drawWebChat(bool& changed);   // under the web page: the chat link and the Discord widget
    void drawTunnel(bool& changed);    // under the web page
    void lichessTokenField();          // in the Broadcast tab and in Settings
    void saveLichessToken();           // to the profile, when it changed
    std::string lichess_token_;        // as typed
    std::string lichess_token_saved_;  // as the profile has it

    // setup sections
    void setupFormat();
    bool setupTeamOptions();  // a team match: the pairings and the teams' names; true when they changed
    // The participants, seeds first, each on a line wide enough for its name, with its reference Elo, what it plays
    // differently from the common settings, and ⋯ for its own settings. Ctrl and Shift select several; a drag moves
    // them; Delete removes them, Ctrl+Up and Ctrl+Down send them to the top or the bottom, Alt+Up and Alt+Down move
    // them by one.
    void setupParticipants();
    ImGuiSelectionBasicStorage participants_selected_;  // by index
    bool participants_focused_ = false;  // a participant had the keyboard at the last frame: the keys above apply
    int participant_menu_      = -1;     // the participant whose ⋯ menu opens on the next frame
    // A participant's own settings, its ⋯ menu: Hash, Threads, nodes or depth, time odds, its own book; then moves.
    enum class ParticipantAction { None, Again, Top, Up, Down, Remove };
    ParticipantAction participantMenu(ParticipantSetup& p, int index, bool open_book, bool& changed);
    // The library beside the participants (or beside A and B of a match): searched by name, group and notes, a group
    // chosen with its chip, sorted by name or reference Elo, the engines with a problem marked. Double-click or Enter
    // adds the engines selected (Ctrl and Shift select several), a drag drops them at a place in the participants;
    // opponents suggested around the first participant's rating. True when the setup changed.
    bool participantPicker();
    struct EngineLibrary {
        std::string search;
        std::string group;                    // the group whose chip is on, empty: every engine
        ImGuiSelectionBasicStorage selected;  // by ImHashStr of the engine's name
        bool focused = false;                 // one of its engines had the keyboard at the last frame: Enter adds
        int suggest  = 8;                     // opponents to suggest
        int range    = 150;                   // Elo, around the first participant's
        std::string message;                  // what the last suggestion found
    } library_;
    std::vector<std::string> library_drag_;  // the engines being dragged from the library to the participants
    float players_list_h_ = 0;               // the height of the participants' and the library's lists
    // Library engines added: A then B of a match, before participant `at` otherwise (-1: at the end).
    bool addParticipants(const std::vector<std::string>& names, int at = -1);
    int open_picker_ = 0;  // --focus setup-picker: 1 the library's search focused, 2 with opponents suggested
    // A participant's own book: a small button ("—", or the book's name) that opens the choice of the library's
    // Polyglot books and of the depth. True when `book` changed; `again` (when given) is set when the user asked
    // for the engine once more, with another book.
    bool ownBookButton(const char* id, OwnBook& book, float width, bool* again = nullptr, bool open = false);
    // Why a book cannot be a participant's own (ownBookProblem()), kept by path and read again when the file's size
    // or time changes; empty when it can, or when it is not found. Polyglot books only: a PGN book's problems are
    // those of its conversion (pgn_books_).
    const std::string& ownBookCheck(const std::string& path);
    // The participants' PGN books turned into Polyglot books, in the background.
    PgnBookJobs pgn_books_{jobs_};
    // At each frame: the PGN books of the setup are wanted (prepared as soon as chosen or loaded), the conversions
    // move on, and those that ended say so in the console.
    void pollOwnBooks();
    struct OwnBookCheck {
        uintmax_t size = 0;
        std::filesystem::file_time_type time{};
        std::string problem;
    };
    std::map<std::string, OwnBookCheck> own_book_checks_;
    int open_own_book_       = -1;     // the participant whose book popup opens: --focus setup-book, a copy just added
    bool open_own_book_list_ = false;  // --focus setup-book-list: with its list of books open
    void drawSetupSummary();
    // The actionable messages of the setup and their fixes, see view_notices.cpp: the summary's checks of the
    // threads, the option values, the opening book and the tablebases (read off the UI thread, tb_checks_).
    [[nodiscard]] std::vector<Notice> setupNotices();
    void drawSetupNotices(std::vector<Notice> notices, const char* id);  // with the fixes possible now
    void applyFix(const Fix& fix);
    void selectEngine(const std::string& name);  // on the Engines page, as the palette opens an engine
    // The Chess space's errors with what repairs them (#141, repairs.hpp): a notice drawn in place of an error's
    // line, its fix carried out by applyFix() through Repairs; a Try again during its host's pause queued in retries_,
    // sent by the page's own Try again once the pause is over (runDueRetries(), each frame).
    class Repairs;
    RetryQueue retries_;
    void runDueRetries();
    void retryNow(Retry what);
    void linkLichessFor(const std::string& scope);  // the account linked again, asking also for `scope`
    [[nodiscard]] RetryState retryState(Retry what, const std::string& host) const;
    [[nodiscard]] LichessAccess lichessAccess(const std::string& needs = {}) const;
    void drawRepairNotice(const Notice& notice, const char* id);
    std::string board_message_fix_for_;  // the Board's message that offers Choose an engine…
    // A game the Board could not write to `file` (#146): said on its message line, the file out of the words and its
    // folder a click away (board_message_file_for_: the message that offers it); the system's words in the log.
    void sayBoardUnwritten(const std::filesystem::path& file, const std::string& why);
    std::filesystem::path board_message_file_;
    std::string board_message_file_for_;
    TablebaseChecks tb_checks_;
    VariationChecks variation_checks_;  // the setup's PGN book, its variations counted (#154)
    void drawTemplates();
    void setupEngines();
    void setupEngineOptions();  // the settings forced on every engine
    void setupMatch();
    void drawSprtCalculator();
    void setupLimit();
    void setupConcurrency();
    void setupOpenings();
    void setupAdjudication();
    void setupPgn();

    // The rows of the setup's settings, each folded to a line: its profile, its summary, and ✎ that opens its
    // details in place. The five sections with a profile, then the concurrency and the PGN files of this tournament.
    enum SetupRow { RowFormat, RowTime, RowOpenings, RowAdjudication, RowEngines, RowConcurrency, RowPgn, ROW_COUNT };
    std::array<bool, ROW_COUNT> setup_open_{};         // the rows whose details are open
    std::array<float, ROW_COUNT> setup_details_h_{};  // their height at the last frame, for their background
    float setup_title_w_ = 0;                          // the column of their titles
    // The row of a name: "format", "time", "openings", "adjudication", "engines", "concurrency", "pgn".
    [[nodiscard]] static std::optional<SetupRow> setupRowOf(const std::string& key);
    int open_profile_list_ = -1;  // --focus setup-profiles=ROW: the row whose profile list opens
    // One row, then its details drawn by `details` under it when it is open. `section`: the profile's, none for the
    // rows without one; `more`: what the summary's tooltip adds to it.
    void setupRow(SetupRow row, const char* title, const std::string& summary, const std::string& more,
                  std::optional<SetupSection> section, void (App::*details)());
    // A section's row, its summary and its tooltip made from the setup.
    void sectionRow(SetupRow row, SetupSection section, void (App::*details)());
    void drawSetupRows();
    // The rule that chose the number of games played at once: one per hardware thread for a node count, physical
    // cores − 1 for a clock, or the user's; `brief` for the row's summary.
    [[nodiscard]] std::string concurrencyRule(bool brief) const;
    [[nodiscard]] std::string concurrencySummary() const;  // "15 games at a time · physical cores − 1, for a clock"
    [[nodiscard]] std::string pgnSummary() const;
    // The profile list of a section: a profile is applied when chosen; then Save as profile…, and Update, Revert and
    // Delete for the profile the section came from.
    void profileCombo(SetupSection section, float width);
    // Under the details of a section: Save as profile…, and Update the profile and Revert when it was changed for this
    // tournament only.
    void profileActions(SetupSection section);
    // The popups of Save as profile… (its name) and of Delete (the confirmation), once per frame.
    void drawProfilePopups();
    void applySetupProfile(SetupSection section, const SetupProfile& profile);  // to the setup, saved soon
    void saveSetupProfile(SetupSection section, const std::string& name);       // the section as profile `name`
    void saveProfiles() { storage_.saveProfiles(profiles_.toJson()); }
    std::string profile_name_;                        // Save as profile…: the name typed
    SetupSection profile_section_ = SetupSection::Format;  // the section it saves, or Delete removes from
    bool open_save_profile_       = false;                 // its popup opens on the next frame
    std::string profile_delete_;                           // the profile Delete asks to confirm, opened next frame

    // test suites
    void drawSuites();
    void drawSuiteGrid();
    void loadSuiteSetup();  // suite.json and its suite, once
    void saveSuiteSetup();  // to suite.json
    void loadSuite();
    void openSuite(const std::string& file);  // and shows the Suites page
    void startSuite();
    void exportSuiteCsv(const std::string& path);
    SuiteSetup suite_setup_;
    bool suite_loaded_ = false;  // suite.json read
    std::optional<tour::Suite> suite_;
    std::string suite_error_;
    SuiteRunner suite_runner_;
    bool suite_saved_run_ = true;                                            // the last run was kept
    std::vector<SuiteColumn> suite_saved_;                                   // saved runs added to the grid
    std::vector<std::pair<std::filesystem::path, std::string>> suite_runs_;  // the saved runs of this suite
    std::string suite_csv_;                                                  // waiting for its file name

    // books
    void drawBooks();
    void drawBookDetail(BookEntry& book);
    void drawBookPositions();
    // A CTG book of the library (#68, mockup M10, board 3): its numbers read once in the background, its lines
    // followed from the start when it is checked or copied as a Polyglot book for engines. One job at a time.
    enum class CtgJobKind { Summary, Check, Polyglot };
    void drawCtgDetail(const BookEntry& book);
    void startCtgJob(CtgJobKind kind, const std::string& path, const std::string& bin = {});
    void pollCtgJob();
    void openInTree(const std::string& book);  // the Board page's Tree tab, on that book of the library
    void addBook(const std::string& path);
    void startBookScan(int index);
    void pollBookScan();
    void cancelBookScan();
    // The Create menu of the list: books the program writes.
    void drawBookCreateMenu();
    // Where a book the program writes is offered to go, named `name`: next to the book chosen in the list, else the
    // last one of the library, else in <profile>/books (made now, for the dialog to open in).
    std::string newBookPath(const std::string& name);
    // A book the program wrote: added to the library and chosen, or read again when the library has it already.
    void addWrittenBook(const std::string& path, const std::string& description);
    // Asks where to write a Chess324 book, every position or the symmetrical ones (tour/chess324.hpp).
    void askChess324(bool symmetrical);
    void writeChess324Book(std::string path, bool symmetrical);
    bool open_book_create_ = false;  // --focus books-create: the Create menu open
    // Build a Polyglot book…: its form in the detail pane, the build in the background (tour/pgn_book.hpp).
    struct BookBuildForm {
        std::string pgn;
        int plies     = 20;
        int min_games = 3;
        bool by_score = true;
        bool rated    = false;
        int min_elo   = 2400;
    };
    void openBookBuild();  // shows the form, with the PGN book chosen in the list if it is one
    void drawBookBuild();
    void startBookBuild(std::string bin);
    void pollBookBuild();  // at each frame: the build that ended, added to the library
    [[nodiscard]] tour::PgnBookOptions bookBuildOptions() const;
    BookBuildForm book_build_form_;
    bool book_build_shown_ = false;  // the detail pane shows the form rather than the book chosen
    // A book of starting positions from Lichess's named openings (#53, mockup M8, board "Moteurs"): its form in the
    // detail pane too; what it would hold, worked out again when the options change.
    bool opening_suite_shown_ = false;
    OpeningSuiteOptions opening_suite_;
    std::optional<std::pair<OpeningSuiteOptions, std::vector<SuitePosition>>> opening_suite_preview_;
    void drawOpeningSuite();
    void writeOpeningSuiteBook(std::string path);
    // Its second source, the positions Lichess's players had analysed: Lichess's evaluations database read once,
    // while it downloads or from a file, for the positions of the named lines and one move off them, kept in the
    // profile; then the book made from them, out of an evaluation, a depth, the plies and a number.
    bool evaluated_suite_shown_ = false;
    EvaluatedSuiteOptions evaluated_suite_;
    EvalsReading evals_reading_{jobs_};
    std::optional<EvalsFolder> evals_folder_;  // what the profile holds, read again when a reading stops
    std::optional<std::vector<EvaluatedPosition>> evaluated_positions_;
    std::future<std::vector<EvaluatedPosition>> evaluated_job_;  // what the profile kept, read off the frame
    std::optional<std::pair<EvaluatedSuiteOptions, std::vector<SuitePosition>>> evaluated_suite_preview_;
    std::future<EvalsSize> evals_size_job_;
    std::optional<EvalsSize> evals_size_;
    std::string evals_stopped_;  // why the last reading stopped before its end
    NetFailure evals_failure_;   // the download's or the file's failure it says (#141), the file beside it
    [[nodiscard]] std::filesystem::path evalsFolderPath() const;
    void openEvaluatedSuite();
    void startEvalsReading(std::string source);
    void pollEvalsReading();  // at each frame: a reading that stopped, what it kept read
    void drawEvaluatedSuite();
    void writeEvaluatedSuiteBook(std::string path);
    std::string book_build_error_;   // why the last build failed, shown in the form
    PolyglotBuild book_build_{jobs_};

    // engines
    void refreshPrograms();
    void pollFingerprints();  // the CRCs refreshPrograms reads in the background
    // Reads the engine's options now, or first when another engine is being read.
    void startProbe(int index);
    void launchProbe(int index);  // reads it now: nothing else is being read
    // This engine's options are being read, or waiting to be.
    [[nodiscard]] bool probing(const std::string& name) const;
    void pollProbe();
    void applyProbe();  // the result of the read that ended
    // An engine of the setup: its read comes first.
    [[nodiscard]] bool inSetup(const std::string& name) const;
    // A start (of a run, a resume, the queue, a quick test) must not replace fastchess' configuration while a read or
    // a check reads it: it waits for the read of an engine it plays (`needs`), and interrupts the others, which are
    // done again later; it waits for a test suite to end, and for the PGN books it plays (`books`) to be turned into
    // Polyglot books (see startGate). Meanwhile no other read or check starts.
    // `key` names what it starts: asked again while it waits, nothing changes; asked while another start waits, it
    // is refused (see startAsked). `failed`, if any, is called instead of `start` when the read of an engine it needs
    // fails, or one of its books cannot be prepared. True when `start` was put off (or refused).
    bool startAfterReads(const std::string& key, std::vector<std::string> needs, std::vector<OwnBookNeed> books,
                         std::function<void()> start, std::function<void()> failed = {});
    // Moves a start put off on: true once it may start.
    bool advanceStart();
    void pollStart();
    [[nodiscard]] static std::string resumeKey(const std::filesystem::path& dir) { return "resume:" + dir.string(); }
    // The start put off under `key`, if any.
    [[nodiscard]] bool startPending(const std::string& key) const {
        return pending_start_ && pending_start_->key == key;
    }
    // Instead of the button that started it, the start put off under `key`: what it waits for, and Cancel. False when
    // there is none.
    bool drawStartWaiting(const char* id, const std::string& key, bool icon = true);
    // What the card of the tournament put off under `key` says it waits for; empty when there is nothing to say.
    [[nodiscard]] std::string startWaitingText(const std::string& key) const;
    void startCheck(int index);
    void startQuickTest(int index);
    // The quick test of the engine named so, put off: started once the engine is read, under its name then.
    std::function<void()> quickTestLater(const std::string& name);
    void finishQuickTest();
    void pollCheck();
    // Shows what an engine list or a folder holds, to choose the engines to add. `refreshed`: the remembered folder
    // looked in again, whose engines already in the library are left out. `list`: the engine list read, if it is one.
    void importEngines(const ImportResult& imported, const std::filesystem::path& refreshed = {},
                       const std::filesystem::path& list = {});
    void refreshEngineFolder();  // the new engines of the remembered folder, see Storage::engineFolder
    [[nodiscard]] const std::filesystem::path& engineFolder();
    void setInactive(const std::vector<std::string>& names, bool inactive);
    void drawImportPreview();
    void addImported();  // the engines chosen
    // A rating list (a list site's text or page, Ordo, CSV) whose ratings become the reference Elo of the library
    // engines it names, once seen in a preview.
    void openRatingImport(const std::string& text = {});
    void loadRatingList(const std::string& path);  // a file chosen, read into the preview
    void readRatingImport();                       // the text of the preview, read and matched again
    void drawRatingImport();
    void applyRatingImport();
    [[nodiscard]] bool engineInUse(const std::string& name) const;
    void addEngine(const std::string& path);
    std::string uniqueEngineName(const std::string& base, int ignore_index) const;
    // Renames the engine (made unique), and what refers to it by name follows: the setup and the queued tournaments,
    // the read and check queues, the quick test, the relaunch, the schedule's edit and the test suite.
    void renameEngine(int index, const std::string& name);
    void removeEngines(const std::vector<std::string>& names);
    void queueChecks(const std::vector<std::string>& names);          // checked one after the other, see pollCheck
    [[nodiscard]] std::vector<std::string> uncheckedEngines() const;  // what "Check those not checked" checks
    void askEngineList();                                             // Import > An engine list…: the file dialog

    // Programs rebuilt or replaced (view_changes.cpp).
    void showEngineChanges(const std::string& name);  // the engine's card, with what changed
    // The choice for every option of the engine's notice that waits for one; nullopt dismisses the notice. Saved.
    void settleEngineChanges(const std::string& name, std::optional<ValueChoice> choice);
    // What the new read of the engine's rebuilt program found, on its card, with the choices (disabled if `locked`).
    void drawProgramChanges(int index, bool locked);
    // The setup summary's warnings: the engines named whose program changed since their last tournament. A separate
    // function, so that the summary's other lines can change around it.
    void drawRebuiltSincePlayed(const std::vector<std::string>& names);
    // The header's notice of a resumed tournament whose participants' programs changed since they joined it.
    void drawResumedPrograms();
    std::map<std::string, PlayedProgram> played_programs_;  // by programKey(), from tournaments_
    std::vector<ParticipantProgram> resumed_programs_;      // of the tournament resumed, until Continue or Pause

    // run lifecycle
    void startRun();
    void resumeRun(bool at_launch = false);
    void resumeAtLaunch();           // the tournament running when the program ended, see RunningMarker
    void setRunPaused(bool paused);  // and the marker follows
    void setRunPaused(std::size_t index, bool paused);  // any open tournament; a resume takes back a stop once idle
    void stopRun(bool now);          // the user's stop: now, or once the running games are over
    [[nodiscard]] std::string runMarkerDir() const;  // the running tournament's folder, as the marker names it
    void enqueue();         // the current setup, to start after the running tournament
    // The first queued tournament, if any; with `go_on`, the next ones when it cannot start. One that cannot
    // start stays queued. `from`: the tournament it goes on from, named `label` (put off while an engine of it was
    // read, or the next after one that could not start); when the queue changed meanwhile, from the first.
    void startFromQueue(bool go_on = false, std::size_t from = 0, const std::string& label = {});
    void drawQueue();
    void drawHealth();  // the home page's: incidents of the last 24 hours, memory, engine processes
    // The engines of the open tournament that cannot start (tour::StartFailures): which one, the error, its engine
    // log, and Try again, Withdraw…, Replace…. A card of its own, under `title` when given; nothing when every engine
    // starts. The tournament header and the home page show it alike.
    bool drawStartFailures(const char* title = nullptr);
    // An engine set aside, back, or the tournament stopped for want of one: told once each, in the log, and on the
    // desktop when an engine is set aside.
    void watchStartFailures(OpenRun& open);
    // Starts the process playing the tournament in `dir` (created already, or to resume), in a new tab; an error
    // message, empty on success.
    std::string launchTournament(const std::filesystem::path& dir);
    // Those incidents by engine, the most first: what happened to it, with Open the engine and its tournament's folder.
    [[nodiscard]] std::vector<Notice> engineIncidentNotices(const tour::Incidents& incidents) const;
    // About how long the running tournament has left at its pace; nullopt without a game count or a pace yet.
    [[nodiscard]] std::optional<double> runSecondsLeft() const;
    // "Relaunch with…" of a finished match between `engine_a` and `engine_b`, played from the folder `from`: the
    // same match with another engine A. `open`: its popup opens now (the command palette).
    void drawRelaunch(const std::string& engine_a, const std::string& engine_b, const std::filesystem::path& from,
                      bool open = false);
    void resetRunView();  // forgets the games and statistics shown, before a run starts
    void clearRunView();  // the games, statistics and selections the views show, forgotten
    void pollRun();
    void onRunFinished();
    std::string runStatusText() const;
    std::string summaryText() const;
    // How the tournament's SPRT ended: H1, H0, or not by a decision (SPRT_CONTINUE: stopped, or its games over).
    // The LLR may be beyond a bound without one, before the minimum of games.
    [[nodiscard]] fastchess::SPRTResult sprtVerdict() const;

    // games
    void rebuildGameFilter();
    [[nodiscard]] bool gamesFiltered() const;  // some games of the Games tab are hidden
    void selectGame(int index);
    void exportGames(const std::string& path, bool all);
    // Export for a rating list: the dialog, then the files once their place is chosen (view_submission.cpp).
    void openSubmissionExport();
    void drawSubmissionExport();
    void writeSubmissionExport(const std::string& path);
    void drawSubmissionChecklist();  // in the overview of a finished tournament

    void handleDialogs();
    // RookStudio's parts of frame(), out of it (app_chess.cpp, #108): the polls of its pages and jobs; its --focus
    // words, tried before fastchess-gui's (false: the word is not one of them). The servers outside before the first
    // frame: none for scripted screenshots, a test's Lichess when the focus word names one. RookStudio's modules and
    // their context, made before anything else of the constructor (#107).
    void initChessServers();
    void initChessModules();
    void pollChess();
    [[nodiscard]] bool applyChessFocusWord(const std::string& w);
    // An electronic board (#132, mockup M25; view_eboard.cpp): the serial ports looked at while none is connected, a
    // DGT board offered at the window's corner, the one connected and its events; the Board page's game following
    // it; the pill on the Board's title line and its detail in the column, the banner of what to set right, the
    // squares to set right on the board, the notices at the corner, Settings › Electronic board, Ctrl+K.
    std::unique_ptr<EboardState> eboard_;
    void pollEboard();
    // What must not sleep (#245, awake.hpp): the display while a video, a lesson or a live game goes on, the machine
    // while the engines work through the night; followed once a frame (app_chess.cpp).
    Awake awake_;
    void pollAwake();
    void connectEboard(const std::string& port);
    void disconnectEboard();
    void connectSimulatedEboard(const std::string& scene);  // --focus eboard, eboard=<scene>: the scripted captures
    [[nodiscard]] bool eboardTakesMoves() const;
    [[nodiscard]] bool eboardShown() const;
    [[nodiscard]] bool eboardInGame() const;  // a game played against an engine or on Lichess follows the board
    [[nodiscard]] std::optional<chess::Move> eboardMoveToPlay() const;  // the opponent's move, not yet on the board
    [[nodiscard]] float eboardPillWidth();
    void drawEboardPill();
    void drawEboardBanner();
    void drawEboardPanel();
    void drawEboardNotice();
    void drawEboardSettings(float label);
    void eboardDecor(BoardDecor& decor);
    void takeEboardPosition();
    // The position editor following the board (M25, board 4): its source shown and chosen in the editor, the mouse
    // taking it back from the board when it edits.
    void drawEboardEditorSource();
    void eboardEditorTouched();
    void addEboardCommands(const PaletteAdd& add);
    void driveEboardClock();  // the game's clocks and the opponent's move on the DGT clock
    void eboardLever();       // its lever pressed: its time written into a game entered on the board
    void eboardHoldClock();   // the user's clock held until the engine's move is on the board
    // The time of the side the lever stopped (0 the clock's left, 1 its right, -1 not known: the mover's side then) on
    // the board's last move, unless it has one; false when it could not.
    bool eboardClockTimes(int left_s, int right_s, int side);
    // RookStudio's file dialogs opened from more than one place, or whose answer is long (app_chess.cpp): games
    // imported into the database selected; a GGUF file for the assistant; the Board page's game saved as a PGN file,
    // or after the games of one.
    void openGamesImport(const std::vector<std::pair<std::string, std::string>>& filters);
    void openAssistantModel();
    void saveBoardPgnAs(const std::string& path);
    void appendBoardPgnTo(const std::string& path);
    void saveSetupSoon() { setup_dirty_ = true; }

    SDL_Window* window_;
    Storage storage_;
    CpuTopology topology_;
    AppOptions options_;
    bool software_at_launch_ = false;  // the Settings page says that a change applies at the next launch

    std::vector<EngineEntry> engines_;
    MatchSetup setup_;
    // The profiles of the setup's sections (profiles.json), with the program's presets.
    ProfileStore profiles_;
    bool setup_dirty_ = false;
    std::chrono::steady_clock::time_point last_setup_save_{};

    // The tournaments open in the workspace, a tab each: those playing, each in a process of its own (RemoteRun), the
    // quick test (played here, RunController), and those opened to look at them. The views show `run_`, the tab
    // chosen; what they showed of another tab is kept with it (OpenRun) while it is not shown.
    std::vector<OpenRun> runs_;
    // A tab's run taken over during a frame (a stopped tournament resumed in its process): destroyed at the next frame,
    // so that what the frame drew from it so far stays valid to its end (#192).
    std::vector<std::unique_ptr<Run>> retired_runs_;
    std::size_t shown_run_ = 0;
    RunController idle_run_;  // what the views read while no tournament is open
    Run* run_ = &idle_run_;
    [[nodiscard]] OpenRun* shownRun() { return shown_run_ < runs_.size() ? &runs_[shown_run_] : nullptr; }
    // The tab of the tournament in `dir`, -1 when none.
    [[nodiscard]] int findRun(const std::filesystem::path& dir) const;
    [[nodiscard]] int runsPlaying() const;  // tournaments playing, the quick test included
    // A tournament plays in this program (the quick test): fastchess' globals are taken, and its engines must not be
    // ended by an engine read interrupted for a start.
    [[nodiscard]] bool localPlaying() const;
    // A new tab, shown at once (the views start over from it); returns its index.
    std::size_t addRun(OpenRun run);
    // The workspace shows tab `index`: what the views showed of the tab before is kept with it.
    void showRun(std::size_t index);
    // Closes the tab of a tournament that does not play.
    void closeRun(std::size_t index);
    void stashRunView();  // what the views show of the shown tab, into its OpenRun
    void loadRunView();   // and back, then the views start over from its tournament
    void drawRunTabs();   // the tabs, above the workspace's header
    // The home page's card of a tournament playing that is not shown: what its copy and its process tell.
    home::RunCard runCardOf(std::size_t index);
    // Who leads a match, from A's point of view (`stats`, `point`): the LLR of its SPRT with the Elo and the score, or
    // the Elo of the engine ahead with the score. For its card on the home page.
    static std::pair<std::string, std::string> matchLeader(const RunInfo& info, const fastchess::Stats& stats,
                                                           const StatPoint& point, const fastchess::SPRT* sprt);
    // The controls of tab `index` on the home page's card: pause or resume, stop, its weight against the others'.
    void drawRunControls(std::size_t index);
    // The machine's budget (Settings, MachineBudget): what the tournaments share, its defaults resolved.
    MachineBudget budget_setting_;
    uint64_t installed_mb_ = 0;  // the machine's memory, read once
    [[nodiscard]] tour::Budget machineBudget() const;
    // The engine threads of the window's own engines: the quick test's games, the analysis engine of the Board page.
    [[nodiscard]] int localThreads() const;
    // The engine threads of the Board page (its analysis, its games; boardThreads()), counted with the cores the
    // tournaments share.
    [[nodiscard]] int analysisThreads() const;
    // The share of each tournament playing, by weight (budget.hpp): their allowances, sent to their processes when
    // they change. Every frame: a tournament started, ended, paused, its weight changed, the budget changed.
    void arbitrate();
    // The cores of the budget no tournament playing can take (each at its concurrency), nor the window's engines.
    [[nodiscard]] int freeCores() const;
    // The queue may start its next tournament beside those playing (MachineBudget::queue_when_free).
    [[nodiscard]] bool queueBeside(std::size_t index) const;
    // What a tournament about to start gets (with the weight `weight`), beside those playing.
    [[nodiscard]] tour::Allowance allowanceFor(const tour::TournamentSpec& spec, double weight) const;
    // Settings: the machine's budget.
    void drawMachineBudget(float label);
    // Settings: the cores of the engines outside tournaments.
    void drawOutsideCores(float label);
    // The processors the engines may use (cores.hpp, #181): the choices this machine has as radio buttons, what the
    // choice gives under them, and with Chosen… the list and the map of the cores. True when `kind` or `list` changed.
    bool drawCoreChoice(const char* id, std::string& kind, std::string& list);
    // Settings' choice for the engines outside tournaments, given to them as they start.
    void applyOutsideCores();
    int tab_select_frames_ = 0;  // the tab bar selects the tab shown (showRun() from elsewhere) for a few frames
    // What runStatusText() says of tab `index`, shown or not.
    [[nodiscard]] std::string runStatusText(std::size_t index) const;
    // Connects to the process playing the tournament in `dir` without the window (detached), in a new tab, with that
    // weight; false when none listens there.
    bool attachTournament(const std::filesystem::path& dir, double weight);
    // Why the tournament in `dir` cannot be resumed (finished, a book that cannot be used, played elsewhere); empty
    // when it can.
    [[nodiscard]] std::string resumeCheck(const std::filesystem::path& dir);
    // A tournament of a tab not shown ended: told, its queue goes on, as onRunFinished() does for the shown one.
    void onBackgroundRunFinished(std::size_t index);
    Dialogs dialogs_;
    PieceAtlas atlas_;
    Board3d board3d_;  // the Board page's, when appearance::current().board3d.on

    // Data copied from the observer of the current (or last) run.
    std::vector<GameRecord> games_;
    std::vector<StatPoint> history_;
    fastchess::Stats stats_;
    StatPoint current_;
    std::optional<fastchess::SPRT> sprt_;
    std::vector<std::string> reasons_;
    std::vector<OpeningName> openings_;
    std::string opening_filter_;  // Games tab: ECO code, range or words of the opening name
    std::vector<EngineTotals> totals_;
    std::chrono::steady_clock::time_point last_totals_{};
    double games_per_hour_      = 0;
    std::size_t games_at_start_ = 0;           // games a resumed match already had
    std::optional<tour::Summary> unfinished_;  // the last match, if it can be resumed
    std::chrono::steady_clock::time_point last_rate_update_{};

    // Live view.
    int live_slot_ = 0;
    std::vector<int> live_shown_;  // the slots the live view shows this frame (shownSlots)
    std::vector<SlotView> slot_views_;
    bool live_mosaic_       = true;
    GraphView live_graph_;    // the Live view's graph: its tab, hidden curves, folded
    GraphView replay_graph_;  // the Games page's

    // Big screen.
    struct {
        bool on = false;  // in the main window
        BigView view;
        std::chrono::steady_clock::time_point moved{};  // the mouse moved: the controls show for a few seconds
        bool made_full = false;  // the main window went full screen with it, and leaves full screen with it
    } big_;
    std::map<int, BigView> big_boards_;             // the detached boards shown as a big screen, by their slot
    std::map<int, SDL_Window*> big_board_windows_;  // the window each is in (the main one when it is docked there)
    int big_board_focused_       = -1;              // the one focused last, which F11 and Esc are for while it is
    int big_board_focused_frame_ = -1;              // the frame it was seen focused

    // Schedule tab: its rows and what is shown with them, computed again when the tournament changes (its
    // version), not every frame.
    struct ScheduleGroup {
        std::size_t first = 0, last = 0;  // rows
        uint32_t number  = 0;             // cycle, or round
        int block        = 0;             // a cycle can come in two blocks
        std::size_t done = 0, total = 0;
        bool running = false;
    };
    struct ScheduleView {
        const tour::TournamentState* tournament = nullptr;
        uint64_t version                        = ~uint64_t(0);
        std::vector<tour::ScheduleRow> rows;
        std::vector<ScheduleGroup> groups;
        std::map<uint64_t, std::string> result_of;  // by game number
        std::map<uint32_t, std::string> openings;   // the names of the openings encounters started with
        std::map<std::pair<uint32_t, uint32_t>, std::string> round_openings;  // (cycle, round), one opening per round
        std::size_t done = 0, running = 0, pending = 0;
        uint32_t last_round = 0;
    } schedule_;
    void refreshSchedule();

    // SPRT calculator: its own copy of the bounds, applied to the setup on request.

    bool sprt_calc_open_  = false;
    bool open_statistics_ = false;  // --focus statistics: the match's Statistics section opens
    bool open_pgn_setup_  = false;  // --focus setup-pgn: the setup's PGN section opens
    MatchSetup sprt_calc_;
    // The running tournament's tablebase adjudication limit (see tablebasePieces), read once per tournament.
    int tbPieces();
    const tour::TournamentState* tb_tournament_ = nullptr;
    int tb_pieces_                              = 0;
    // The verdict of the tournament's Syzygy tables (its adjudication's, else those forced on its engines) on `board`,
    // once probed; nullptr until then, or when they say nothing of it. Each position is probed once, off the GUI
    // thread, one at a time (live_tables_).
    [[nodiscard]] const TableVerdict* liveVerdict(const chess::Board& board);
    struct LiveTables {
        std::string paths;
        bool ignore50 = false;
        std::map<std::string, std::optional<TableVerdict>> known;  // by FEN; nullopt: the tables do not know it
        std::future<std::optional<TableVerdict>> job;
        std::string job_fen;
    } live_tables_;

    // Games view.
    int games_filter_     = 0;
    int games_subject_    = -1;    // a tournament: participant index whose games are shown, -1 = all
    float eval_threshold_ = 2.0f;  // pawns, for the filters on what the evaluations tell
    std::vector<int> filtered_;
    std::size_t filtered_for_ = ~std::size_t(0);
    int selected_game_        = -1;
    std::optional<ReplayGame> replay_;
    std::string replay_error_;
    std::filesystem::path replay_log_;  // the engine log of the game shown, empty when it has none
    std::vector<std::pair<uint32_t, std::string>> replay_pv_;  // its PV warnings: (ply, warning)
    int replay_ply_   = 0;                                     // number of moves played on the replay board
    int replay_followed_ = -1;                                    // replay_ply_ the move list was last scrolled to
    bool flip_replay_ = false;

    // Openings view: results by starting position.
    std::vector<tour::OpeningStats> by_opening_;
    std::size_t by_opening_for_ = ~std::size_t(0);  // games_.size() they were computed for
    int opening_show_ = 0;  // 0 all, 1 a colour won both games, 2 drawn twice, 3 decisive, 4 flagged unbalanced
    bool export_balanced_only_ = true;     // Export as EPD… leaves out the openings flagged unbalanced
    std::vector<int> opening_order_;       // rows shown, sorted
    uint64_t openings_replaced_seen_ = 0;  // the tournament's openingsReplaced() the views were refreshed for
    uint64_t network_voids_seen_ = 0;  // games voided for a machine's broken connection, as last seen
    bool opening_order_dirty_ = true;
    int selected_opening_     = -1;  // index into by_opening_
    std::vector<int> opening_games_;  // indexes into games_ of the selected opening's games
    int opening_games_for_ = -1;      // the opening they are of, -1 when to find again

    // Books view: the library, and the book shown, read in the background.
    std::vector<BookEntry> books_;
    int selected_book_ = -1;
    struct BookReading {
        int index = -1;
        std::string path;
        std::future<std::shared_ptr<tour::BookScan>> result;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<std::atomic<std::size_t>> done;
    };
    std::optional<BookReading> book_reading_;
    struct CtgDone {
        study::CtgSummary summary;
        study::CtgWalk walk;
        uint64_t entries = 0, avoided = 0, lost = 0;  // the Polyglot copy's
        std::string error;
    };
    struct CtgJob {
        CtgJobKind kind = CtgJobKind::Summary;
        std::string path, bin;
        std::shared_ptr<std::atomic<bool>> cancel;
        std::shared_ptr<std::atomic<uint64_t>> reached;
        std::future<CtgDone> done;
    };
    std::optional<CtgJob> ctg_job_;
    std::map<std::string, study::CtgSummary> ctg_summaries_;  // by book, this session
    std::map<std::string, std::string> ctg_failed_;           // a book that could not be read, and why
    std::string ctg_said_, ctg_said_of_;                      // the last check's or copy's report, and its book
    std::shared_ptr<const tour::BookScan> book_scan_;         // of book book_scan_index_
    int book_scan_index_ = -1;
    std::string book_scan_error_;
    int book_show_ = 0;  // 0 every opening, 1 those with a problem
    std::string book_search_;
    std::vector<int> book_rows_;  // openings shown
    bool book_rows_dirty_  = true;
    int book_item_         = -1;     // opening shown on the board
    int book_item_request_ = -1;     // --focus books-item=N: that opening shown once the book is read
    bool drop_mirrored_    = false;  // the cleaned copy also leaves out mirrored positions

    // Engines view.
    bool quick_test_periodic_ = false;  // 40 moves in 20 seconds, repeating
    bool quick_test_self_     = false;  // captured when started, independent of the picker
    std::string quick_test_engine_;     // the engine of the quick test running, empty when none
    std::string quick_test_opponent_;   // empty: the engine itself
    int selected_engine_ = -1;
    // engines.json is saved once typing in the detail panel pauses, not at every key.
    std::optional<std::chrono::steady_clock::time_point> engines_save_due_;
    std::future<ProbeResult> probe_;
    int probe_index_ = -1;
    EngineEntry probe_entry_;   // the engine being read, as it was then: changed since, its result is stale
    bool probe_again_ = false;  // asked for again while it was read: its result is dropped, it is read again
    // A start put off, see startAfterReads.
    struct PendingStart : StartRequest {
        std::function<void()> start;
        std::function<void()> failed;  // instead, when the read of an engine it needs fails
        std::string waiting_for;       // the engine whose read it waits for; empty while reads are interrupted
        bool waiting_check = false;    // ... or whose check
        bool waiting_book  = false;    // ... or the participant whose book is being prepared
        bool waiting_suite = false;    // ... or the test suite
    };
    std::optional<PendingStart> pending_start_;
    std::function<void()> start_failed_;  // the `failed` of a start whose read failed, called at the next frame
    // Set to interrupt the read or the check in flight (its engine process ended too): it is done again later.
    std::shared_ptr<std::atomic_bool> probe_interrupted_, check_interrupted_;
    std::vector<std::string> probe_queue_;  // engine names waiting for a probe
    std::string probe_message_;
    std::string option_filter_;
    std::future<CheckResult> check_;
    int check_index_ = -1;
    std::vector<std::string> check_queue_;  // engine names waiting for a check
    std::atomic<bool> fingerprints_cancel_{false};
    std::future<std::vector<std::pair<std::string, tour::FileFingerprint>>> fingerprints_;  // by program
    bool refresh_programs_again_ = false;  // asked while the CRCs were read
    std::string engine_search_;
    bool engine_by_elo_ = false;
    std::string engine_group_;  // shown group, empty = all
    int engine_status_ = 0;     // shown: 0 all, 1 works, 2 failed or changed, 3 not checked, 4 missing, 5 WinBoard
    std::set<std::string> engine_marked_;    // several engines chosen (Ctrl or Shift click), by name
    std::vector<std::string> remove_names_;  // waiting for the removal to be confirmed
    std::string group_to_add_;
    std::string option_browse_;  // the UCI option a file dialog is open for
    struct ImportPreview {
        ImportResult result;
        std::string refreshed;     // the remembered folder, looked in again: only its new engines are shown
        std::string list;          // the engine list read, empty for a folder
        std::vector<char> known;   // by engine: already in the list, not added again
        std::vector<char> chosen;  // by engine: to add
    };
    std::optional<ImportPreview> import_preview_;
    std::optional<std::filesystem::path> engine_folder_;  // settings.json's, read once
    struct RatingImport {
        std::string text;  // as pasted or read from a file
        struct Row {
            std::string engine, listed;  // the library's name and the list's
            int elo_now = 0, elo = 0;
            bool chosen = true;
        };
        std::vector<Row> rows;               // the library engines the list names
        std::vector<std::string> unmatched;  // the names of the list that are no library engine
        std::size_t listed = 0;              // engines on the list
    };
    std::optional<RatingImport> rating_import_;
    bool open_rating_import_  = false;
    bool open_import_preview_ = false;

    // The engine console, while one is open.
    std::unique_ptr<EngineConsole> engine_console_;

    // The Board page, and where it was opened from (Back).
    BoardPage board_;
    struct BoardBack {
        Page page;
        std::optional<Tab> tab;
        bool dossier    = false;  // opened from a player's dossier: back to it (#90)
        bool crosstable = false;  // from a tournament's crosstable: back to it (#92)
        bool report     = false;  // from an opening report: back to it (#91)
        bool text       = false;  // from a database's text: back to it (#163)
    };
    std::optional<BoardBack> board_back_;
    bool board_key_taken_  = false;  // key A served a board this frame
    bool review_when_read_ = false;  // --focus board-review: the game analysed once its file is read
    int review_ply_        = -1;     // --focus board-review-PLY: the board at that ply then
    int ply_when_read_     = -1;     // --focus board-analysis=FILE@PLY: the board at that ply once FILE is read
    int report_when_read_  = -1;     // --focus opening-report=FILE@PLY@TAB: its report then, at that tab (#91)
    // --focus export…=: the Export sheet on a format once its subject is there (#93): the board's file read
    // (export_when_read_), the first database's list made (export_when_listed_, its filter's games when `all`), a
    // report made (export_when_made_: 0 a dossier, 1 an opening report, 2 a crosstable; and the format).
    int export_when_read_   = -1;
    int export_when_listed_ = -1;
    bool export_listed_all_ = false;
    std::pair<int, int> export_when_made_{-1, -1};
    bool export_series_ = false;  // on the diagrams of the game, every few moves
    std::string export_action_;  // then, once shown: "print" (Open to print), "save:PATH" (saved there, no dialog)

    // Console view.
    std::vector<Console::Line> console_lines_;
    uint64_t console_version_ = 0;
    std::string console_source_;                // the tournament whose lines are shown; empty: all; "-": the window's
    std::vector<std::string> console_sources_;  // the tournaments the lines come from
    std::vector<int> console_shown_;            // the lines shown, by index
    bool console_follow_ = true;

    // Standings of a round robin or gauntlet, recomputed when games arrive.
    tour::Table table_;
    tour::Table shown_;  // table_ in the order of the Standings tab, which its copies and export follow
    tour::TeamTable teams_;  // a team match: the teams' scores, computed with table_
    tour::Order standings_order_ = tour::Order::Points;
    std::size_t table_for_       = ~std::size_t(0);
    std::chrono::steady_clock::time_point table_next_{};  // a big table waits a while before it is computed again
    std::optional<tour::Anchor> anchor_;
    int crosstable_mode_ = 0;                             // 0 score, 1 wins/draws/losses, 2 Elo difference
    int standings_view_  = -1;  // 0 table, 1 crosstable, 2 teams (a team match), -1 as suits the tournament
    std::optional<std::pair<int, int>> crosstable_cell_;  // participant ids (row, column)
    std::optional<int> standings_engine_;  // participant id whose opponents are listed under the table
    struct SubmissionDialog {  // Export for a rating list, from the Games tab
        bool open = false;
        bool zip  = true;
        tour::SubmissionExport e;
    } submission_;
    tour::SubmissionFacts submission_facts_;  // of the checklist, for the tournament at this version()
    uint64_t submission_facts_for_ = ~uint64_t(0);
    int submission_tb_pieces_      = 0;  // the pieces of the first engine's SyzygyPath, read with submission_facts_
    std::string template_name_;
    std::vector<std::string> template_names_;  // the templates folder, listed now and then rather than every frame
    std::chrono::steady_clock::time_point templates_listed_{};
    std::string template_message_;  // why the last save or load failed
    std::string template_loaded_;   // the template the setup came from, named in the menu; empty: none
    bool open_save_template_ = false;  // Save the setup as a template… asked from the command palette
    // Templates loaded by name (the template menu, the command palette): the sections that played as their profile
    // take its values of today. False, with template_message_, when it cannot be read.
    bool loadTemplate(const std::string& name);
    void listTemplates();  // template_names_, listed again every few seconds

    // Clone: the New tournament page filled with the setup the tournament of `dir` started from, every value as it
    // played, to change before it starts. False when it has none (see readTournamentSetup).
    bool cloneTournament(const std::filesystem::path& dir);
    // Whether that setup is there, looked at once per folder: the buttons of a list ask it every frame.
    bool canClone(const std::filesystem::path& dir);
    // The Clone button of a tournament (`compact`: in a table's row), greyed with the reason when it cannot.
    void drawClone(const std::filesystem::path& dir, bool compact = false);
    std::map<std::string, bool> clone_sources_;  // canClone() by folder; cleared when the list is read again

    // Schedule tab and edits.
    int edit_kind_ = 0;        // tour::Edit::Kind
    std::string edit_engine_;  // engine list entry to add or bring in
    // Its settings of its own, when given (0, 100 %: the tournament's); otherwise the tournament's.
    bool edit_own_settings_ = false;
    ParticipantSetup edit_own_;
    std::string name_draft_of_;  // engine whose Name field is being edited, and the name typed so far
    std::string name_draft_;
    bool edit_catch_up_     = true;
    int edit_team_          = 0;   // a team match: the team a newcomer joins
    int edit_participant_   = -1;  // participant id
    bool edit_void_played_  = false;
    int edit_cycles_        = 0;
    int edit_replay_filter_ = 0;  // 0 losses on time and crashes, 1 every game of a participant
    std::string edit_message_;
    bool edit_error_ = false;
    // The games "Play games again" picks and the impact of the edit, computed again when they may have changed.
    struct EditPreview {
        std::string games_key;  // tournament version, filter, participant
        std::vector<std::pair<uint32_t, int>> games;
        std::string key;  // tournament version and the whole edit
        tour::Impact impact;
    } edit_preview_;
    // The game menu's "Set the result": the game it is open for (number()), the result chosen ("1-0", "1/2-1/2",
    // "0-1"), the reason typed, and the impact of the change, computed again when the choice or the tournament
    // changes.
    struct ResultMenu {
        uint64_t game = ~uint64_t{0};
        std::string result;
        std::string why;
        std::string key;
        tour::Impact impact;
    } result_menu_;
    // The live game menu's "End with result": the game it is open for (game_id), the result chosen, the reason, and
    // why the last try failed.
    struct EndMenu {
        std::size_t game = 0;
        std::string result;
        std::string why;
        std::string error;
    } end_menu_;
    uint64_t result_set_game_ = ~uint64_t{0};  // the game whose result was set last, while that can be undone
    uint64_t open_game_menu_  = 0;  // the game (game_id) whose menu opens in the Games tab (palette, --focus)
    int open_end_menu_        = 0;  // the slot + 1 whose board opens its "End with result" menu (palette)
    // The results of games asked for by the views (gameResult()), by number(); dropped when the tournament changes.
    std::map<uint64_t, std::optional<tour::GameResult>> result_cache_;
    uint64_t result_cache_version_ = ~uint64_t{0};
    const void* result_cache_of_   = nullptr;

    // Queue and relaunch.
    std::vector<QueuedTournament> queue_;
    std::chrono::steady_clock::time_point queue_checked_{};  // the queue looked at for cores free
    bool queue_held_    = false;  // Pause all: the queue starts no tournament until Resume all
    bool queue_blocked_ = false;  // a tournament ended while it was held: Resume all starts the next one
    std::string relaunch_engine_;
    std::filesystem::path relaunch_from_;     // the folder of the match whose Relaunch with… started last
    std::filesystem::path relaunch_request_;  // its popup opens on the home page (the command palette)

    // The home page's control room, computed again only when what it shows changed.
    struct CoresCache {
        const tour::TournamentState* of = nullptr;
        uint64_t version                = ~uint64_t(0);
        std::size_t names               = 0;
        std::vector<int> threads;  // by the observer's participant index
    } cores_cache_;
    struct LeaderCache {
        std::size_t games = ~std::size_t(0);
        Clock::time_point started{};
        std::string leader, detail;
        double games_per_hour = 0;  // the cards of the tournaments not shown
    } leader_cache_;
    // The same for the cards of the tournaments not shown, from their copy of the journal: by folder.
    std::map<std::string, LeaderCache> other_leaders_;
    std::string finish_hidden_;  // the finish message whose card under Needs action was hidden
    std::future<std::vector<home::DiskSpace>> disk_job_;
    std::vector<home::DiskSpace> disks_;
    std::chrono::steady_clock::time_point disk_asked_{};

    // Broadcast.
    Broadcaster broadcaster_;
    bool broadcast_editing_ = false;  // a folder, token or round field was being typed in at the last frame
    QrCode tunnel_qr_;                // of the tunnel's public address
    std::string tunnel_qr_text_;

    // Ratings page: every game of the profile, and what is computed from them, on a worker thread: a rating list
    // of thousands of engines takes a moment.
    struct RatingsResult {
        std::shared_ptr<const tour::GameDb> db;
        std::string anchor;  // the one used: the default when none was chosen
        double anchor_elo = 0;
        tour::RatingList list;
        tour::RatingListInfo info;  // how `list` was made
        std::string card_engine;
        tour::EngineRecord card;
        std::vector<tour::RatingPoint> card_history;
        std::string h2h_a, h2h_b;
        tour::HeadToHead h2h;
        std::set<std::string> progress_engines;
        std::map<std::string, std::vector<tour::RatingPoint>> progress;
    };
    std::future<RatingsResult> ratings_job_;
    std::shared_ptr<const tour::GameDb> game_db_ = std::make_shared<tour::GameDb>();
    bool game_db_dirty_ = true;  // read the tournaments again
    std::vector<std::string> game_db_library_;  // the library's names the PGN files' players were matched to
    tour::LibraryAliases game_db_aliases_;      // and the names the user gave to library engines
    bool open_pgn_players_ = false;
    // Open: the choices made in it are read with the games once it closes, not at each one.
    bool pgn_players_shown_ = false;
    // A PGN file added: 1, the games are to be read with it; 2, they are being read. Once read, the players that
    // two library engines may be, or one by a hint, are shown for the user to choose (see reviewPgnPlayers()).
    int review_pgn_players_ = 0;
    std::set<std::string> pgn_players_before_;  // the players offered before the file was added, folded
    std::optional<std::vector<std::string>> separate_players_;  // settings.json's, read once
    std::vector<std::string>& separatePlayers();
    std::string pgn_players_filter_;
    bool ratings_dirty_ = true;  // compute again, with other filters
    std::optional<std::vector<std::filesystem::path>> rating_pgns_;  // settings.json's, read once
    const std::vector<std::filesystem::path>& ratingPgns();
    void setRatingPgns(const std::vector<std::filesystem::path>& files);
    tour::RatingList rating_list_;
    tour::RatingListInfo rating_info_;  // how it was made, for the header of its exports
    bool rating_copy_header_ = false;   // the header on top of the copies too
    std::vector<int> rating_order_;  // the rows of the list as shown, sorted by a column
    bool rating_order_dirty_ = true;
    std::string rating_tc_;      // time control shown, empty = all
    std::string rating_anchor_;  // engine whose rating is fixed, empty = average 0
    double rating_anchor_elo_ = 0;
    std::string rating_group_;  // only the engines of this library group, empty = all
    int rating_period_    = 0;  // 0 every game, 1 the last 30 days, 2 the last 365 days
    int rating_min_games_ = 0;
    bool rating_external_ = true;  // with the games of the imported PGN files
    std::optional<int> ratings_tab_request_;
    std::string card_engine_;  // Engine tab
    tour::EngineRecord card_;
    std::vector<tour::RatingPoint> card_history_;
    struct SearchAverages {
        bool read      = false;
        uint64_t moves = 0;
        double depth = 0, nps = 0, time_ms = 0;
    } card_search_;
    std::string h2h_a_, h2h_b_;  // Head to head tab
    tour::HeadToHead h2h_;
    std::set<std::string> progress_engines_;  // Progress tab
    std::map<std::string, std::vector<tour::RatingPoint>> progress_;
    std::optional<uint64_t> select_game_id_;  // a game to show once its tournament is open
    std::optional<int> select_game_ply_;      // and the position of it shown (the endgames' check)

    // Shell.
    Page page_ = Page::Home;
    std::optional<Tab> tab_request_;  // tab to select on the next frame
    Tab shown_tab_ = Tab::Overview;   // the tab of the panel focused last, for the guide
    // The panels of the workspace (view_panels.cpp).
    std::set<std::string> panels_open_;
    bool panels_loaded_  = false;
    bool layout_checked_ = false;                   // the dock space was found usable, or got the default layout
    std::optional<layout::Layout> layout_request_;  // built on the next frame of the workspace
    std::set<std::string> redock_;                  // shown again after being closed: docked in the workspace
    std::optional<std::string> panel_request_;      // focused and brought to the front once shown
    int panel_request_frames_ = 0;                  // the frames it was shown without being in front
    std::set<std::string> fronts_;                  // to bring to the front of their dock node (a layout built)
    std::optional<layout::Layout> built_;           // the layout built last, its tabs put in order for a few frames
    int built_frames_ = 0;                          // the frames of the workspace since
    std::vector<layout::Placement> placements_;     // panels floating alone, placed at their next frame
    std::string panel_focused_;                     // the panel last focused, for the guide
    std::vector<layout::Layout> layouts_;           // the user's own, kept in layouts.json
    bool open_save_layout_ = false;
    bool open_layout_menu_ = false;  // --focus layout-menu
    std::string layout_name_;        // being typed in Save the layout as…

    std::vector<tour::Summary> tournaments_;
    bool tournaments_dirty_  = true;
    std::size_t legacy_runs_ = 0;
    // The list read on a worker thread, each journal again only when it changed.
    struct TournamentList {
        std::vector<tour::Summary> summaries;
        std::size_t legacy_runs = 0;
    };
    std::future<TournamentList> tournaments_job_;
    std::shared_ptr<tour::SummaryCache> summary_cache_ = std::make_shared<tour::SummaryCache>();
    bool tournaments_read_                             = false;  // once at least
    // The tournament Delete… waits on, what the confirmation says of it, and why it is still there.
    struct TournamentDeletion {
        std::filesystem::path dir;
        std::string name;
        uint64_t played = 0;
        std::string machine;  // the machine it was played on, whose copy stays there
        bool busy = false;    // another program plays it
        std::string refused;  // why the trash did not take it: Delete for good is offered
        std::string failed;   // why deleting it for good failed
    };
    std::optional<TournamentDeletion> deletion_;
    // The health panel's incidents, read on a worker thread now and then.
    std::shared_ptr<tour::IncidentScanner> incident_scanner_ = std::make_shared<tour::IncidentScanner>();
    std::future<tour::Incidents> incidents_job_;
    std::optional<tour::Incidents> incidents_;
    std::chrono::steady_clock::time_point incidents_asked_{};
    std::optional<ui::Theme> theme_applied_;
    int zoom_applied_ = 0;

    // Messages and state.
    std::string start_error_;
    std::string finish_message_;
    // What fixes them (an engine to open, a program to locate…), while they are the messages they were found for;
    // Open the log for any other start error. See drawMessage().
    std::vector<Fix> start_fixes_, finish_fixes_;
    std::string start_fixes_for_, finish_fixes_for_;
    // A start or end message as a notice (red when `error`), with its fixes when `fixes_for` is still `text`.
    void drawMessage(const std::string& text, const std::vector<Fix>& fixes, const std::string& fixes_for, bool error,
                     const char* id);
    void setStartFixes();        // the fixes of the setup's errors, after a start that failed
    void setFinishFixes();       // the engine that stopped the tournament, at its end
    std::string stopped_by_;     // that engine, as the tournament names it; empty when none did
    uint64_t console_mark_ = 0;  // the log's lines before the tournament started (Console::added())
    std::string window_title_;
    bool quit_            = false;
    bool quit_pending_    = false;
    bool open_quit_modal_ = false;
    bool focus_done_      = false;
    bool autostart_done_  = false;
    bool launch_checked_  = false;  // resumeAtLaunch() done
    bool user_stop_       = false;  // the user stopped the running tournament (not by quitting)
    bool resume_guarded_  = false;  // resumed at launch, the marker says so until it has played a while
    std::filesystem::path resume_crashed_;  // the tournament whose resume at launch ended the program

    // New versions (#233, view_update.cpp): looked for at launch, prepared in the background, told on the home pages
    // and in Settings, installed by main() once the window is closed.
    void startUpdates();
    void startUpdateCheck(bool asked);  // `asked`: by the user, its result told
    void pollUpdateCheck();
    [[nodiscard]] bool updateHeld() const;
    [[nodiscard]] UpdateStage updateStage() const;
    void prepareUpdate();
    void cancelUpdate();
    [[nodiscard]] std::string updateWaits();
    void restartForUpdate();
    void goBackVersion();
    void setUpdateMode(update::Mode mode);
    [[nodiscard]] bool updateQuestion() const;
    void drawUpdateQuestion();
    void drawUpdateNotice();
    void drawUpdateNotes();
    [[nodiscard]] std::string updateDot();
    void drawVersionSettings();
    void addUpdateCommands(const PaletteAdd& add);
    void copyVersion();
    update::Settings updates_;
    update::Checker update_checker_;
    bool update_asked_ = false;  // the check running was asked by the user
    std::string update_status_;  // what it found
    std::unique_ptr<ProgramUpdate> program_update_;
    bool scroll_to_version_ = false;  // asked from the command palette

    // "Report a problem…" (report.hpp): a new GitHub issue in the browser, filled with the version, the system and
    // the log; `seen`, when given, fills what went wrong.
    void reportProblem(const std::string& seen = {});
    // The sheet of a problem's report (#228, view_report_problem.cpp), in place of the page: the window's picture as it
    // was, marks drawn on it, the text of the issue; the user alone sends them.
    struct ProblemSheet;
    std::shared_ptr<ProblemSheet> problem_;
    int problem_wait_ = 0;  // the frames before its picture is taken: the menu that asked it gone
    void drawProblem();
    bool reportButton(const char* id, bool small = false, const std::string& seen = {});  // the button, its tooltip
    [[nodiscard]] std::string systemReport() const;

    // Appearance (view_appearance.cpp): the boards' colours, the pieces and the move sounds, in Settings; the
    // engines' logos, on their cards.
    void loadAppearance();  // at startup, from settings.json
    // `settings` in force and saved; the pieces made again at the start of the next frame when they changed.
    void applyAppearance(const appearance::Settings& settings);
    void rebuildPieces();  // between frames: the last frame may still draw the old atlas
    void drawAppearanceSettings(float label);
    void drawBoardPreview(ui::Theme theme, float size);
    // A sound for each new move of the game in `slot`, when it is the one followed (Live, the big screen).
    void hearMoves(int slot);
    bool pieces_dirty_ = false;
    std::string pieces_error_;  // why the folder's pieces are not those drawn, empty when they are
    // settings.json written a moment after the last change: not at every step of a colour dragged in its picker.
    std::optional<std::chrono::steady_clock::time_point> appearance_save_due_;
    std::optional<std::chrono::steady_clock::time_point> views_save_due_;  // a layout dragged (#191): saved after
    ui::Theme appearance_theme_ = ui::Theme::Light;  // the theme whose board the Settings page edits
    bool appearance_theme_set_  = false;             // chosen once, then left as the user put it
    bool scroll_to_appearance_  = false;             // asked from the command palette
    bool scroll_to_eval_bar_    = false;             // Settings › Appearance at the evaluation bar's line (#246)
    struct Heard {
        std::size_t game  = 0;
        std::size_t plies = 0;
        int frame         = -1;  // when: a game followed again after a while makes no sound for what it played since
    };
    std::map<int, Heard> heard_;  // by slot
    int heard_frame_ = -1;        // the frame a sound was last played: one at a time

    // The engines' logos, as textures made when first drawn; by file name in the logos folder. A small one too, for
    // SDL's renderer, which has no mipmaps to draw the large one small.
    struct LogoTexture {
        ImTextureID large = ImTextureID_Invalid;
        ImTextureID small = ImTextureID_Invalid;
        int width = 0, height = 0;  // the large one's: the proportions
        std::string error;          // why it cannot be shown, empty when it can
        [[nodiscard]] ImTextureID texture(float pixels) const;
    };
    [[nodiscard]] const LogoTexture* engineLogo(const std::string& engine);  // nullptr: none, or unreadable
    // The engine's logo as an item `height` high, its proportions kept; its width, 0 (and nothing drawn) without one.
    float drawEngineLogo(const std::string& engine, float height);
    void drawLogoRow(int index, float label);  // the engine card's row
    void setEngineLogo(int index, const std::string& picture);
    void removeEngineLogo(int index);
    void forgetLogoFile(const std::string& file);  // its texture freed, the file removed when no engine has it
    std::map<std::string, LogoTexture> logo_textures_;
    std::vector<ImTextureID> stale_textures_;  // freed at the start of the next frame: this one may draw them
    std::string logo_error_;      // the last choice of a logo that failed
    std::string logo_error_for_;  // the engine whose card shows it
    int logos_version_     = 0;   // changed with each logo set or removed
    int web_logos_version_ = -1;  // the version the web page's logos were made from

    // Remote machines (view_machines.cpp, machines.hpp): their cards in Settings, the jobs running on them, and the
    // passphrases of key files typed this session, in memory only.
    struct MachineActivity {
        std::unique_ptr<MachineJob> job;       // a test, Install, the engines' check, the files compared
        std::unique_ptr<MachineJob> transfer;  // books and tablebases copied, which may take hours, beside the others
        std::optional<JobResult> last;         // what the last job found, shown on the card
        MachineJob::Kind last_kind = MachineJob::Kind::Test;
        std::optional<JobResult> last_transfer;
        std::optional<FilesCheck> files;  // the last comparison, what a push sends
        std::string message;              // what keeps a job from starting (the machine incomplete, a key file)
        bool remove_asked = false;
        // An engine copied there (Copy to the machine, Replace with this computer's): the copy offered, its panel
        // open under the engines, then copied by the transfer job; and what the last copy said.
        std::optional<EngineCopy> copy;
        std::optional<JobResult> last_copy;
        bool open_engines  = false;  // the engines' list opened at the next frame (a copy asked from elsewhere)
        int scroll_to_copy = 0;      // and the page scrolled to the copy's panel, these frames (the card grows first)
    };
    void loadMachines();
    void saveMachines();
    void forgetPassphrases();  // wiped
    void pollMachines();
    void drawMachineSettings(float label);
    void drawMachineCard(std::size_t index);
    void drawMachineEngines(Machine& machine, MachineActivity& activity);
    void drawMachineFiles(Machine& machine, MachineActivity& activity);
    void drawEngineCopy(Machine& machine, MachineActivity& activity);
    // The copy of the library's engine `engine` to the machine `id` offered on its card (Settings opened there),
    // `build` the file chosen for the machine instead of the program known.
    void offerEngineCopy(const std::string& id, const std::string& engine, const std::filesystem::path& build = {});
    // This computer's program of each engine of the machine's list, for the builds' comparison.
    [[nodiscard]] std::map<std::string, std::filesystem::path> machinePrograms(const Machine& machine) const;
    // The format of a program of this computer, read again when the file changes.
    [[nodiscard]] const ProgramFormat& programFormatOf(const std::filesystem::path& program,
                                                       const tour::FileFingerprint& stamp);
    std::map<std::string, std::pair<tour::FileFingerprint, ProgramFormat>> program_formats_;
    float copy_panel_y_ = -1;  // where the copy's panel was drawn, the page scrolled there once (screen, -1: no)
    void drawPassphrasePrompt();
    // Starts a job on the machine `id`, its key's passphrase asked first when it has one not typed yet.
    void startMachineJob(const std::string& id, MachineJob::Kind kind);
    void addMachine();
    [[nodiscard]] Machine* machineById(const std::string& id);
    [[nodiscard]] const Machine* machineById(const std::string& id) const;
    // A machine's name as the window shows it (its host when it has none), or its id once removed from Settings.
    [[nodiscard]] std::string machineLabel(const std::string& id) const;
    // The engine threads the games playing take of the machine `id`: those of the tournaments there and of this
    // computer's whose engines run there.
    [[nodiscard]] int machineThreads(const std::string& id) const;
    [[nodiscard]] FilesRequest setupFiles() const;  // the setup's books and tablebases
    // Tournaments on a machine: the one in `dir` started (or resumed) there and shown in its tab, or the window
    // connected to the one playing there already. An error message, empty on success.
    std::string launchOnMachine(const std::filesystem::path& dir, const std::string& machine_id);
    bool attachOnMachine(const std::filesystem::path& dir, double weight);
    // The tab of a tournament on a machine, its process reached through `link`.
    std::string openMachineRun(const std::filesystem::path& dir, const Machine& machine, const std::string& remote_dir,
                               std::unique_ptr<SshLink> link, std::shared_ptr<LinkStatus> status, double weight);
    // The passphrase of a machine's key, empty when it needs none or it was not typed yet (`missing` then).
    [[nodiscard]] std::string machinePassphrase(const Machine& machine, bool& missing);
    void pollMachineRuns();       // their files' last copy once they end, what their start said
    // Each machine's budget shared by the tournaments that play there and those of this computer whose engines run
    // there; the latter's shares kept for arbitrate(), which sends them with the rest (call it first).
    void arbitrateMachines();
    // The tournaments that claim the machine `id`: those running there (true), those of this computer with engines
    // there (false), the heaviest first; and their claims on it.
    void machineClaims(const std::string& id, std::vector<std::pair<std::size_t, bool>>& who,
                       std::vector<tour::Claim>& claims) const;
    std::vector<std::vector<tour::MachineAllowance>> machine_shares_;  // by index in runs_, this frame
    void drawRunOn(float label);  // the setup's Run on, its label `label` wide
    std::vector<Machine> machines_;
    std::map<std::string, MachineActivity> machine_activity_;  // by machine id
    std::map<std::string, std::string> machine_passphrases_;   // by key file
    std::string machine_open_;        // the machine whose card is open
    std::string machine_dialog_for_;  // the machine a file dialog was opened for
    std::string machine_dialog_engine_;  // and the engine, for its build for the machine
    std::string passphrase_machine_;  // the machine whose key's passphrase is asked, and the job then started
    MachineJob::Kind passphrase_kind_ = MachineJob::Kind::Test;
    bool open_passphrase_             = false;
    std::array<char, 256> passphrase_input_{};
    std::function<void()> passphrase_then_;  // run once the passphrase is typed, instead of a machine job

    // The engines of the library that run on a machine (engine_hub.hpp): the window's hub, for their reading, checks,
    // console, quick test, analysis and games here; started with the first such engine.
    std::unique_ptr<EngineHub> hub_;
    std::string hub_signature_;  // the engines it was last told it may start
    void syncEngineHub();
    // Before an engine that runs on a machine starts: false when its key's passphrase must be typed first (asked
    // then, `then` run once it is).
    bool remoteReady(const EngineEntry& e, std::function<void()> then);
    // A passphrase typed or refused, for the machine jobs and the hub alike (empty: forgotten).
    void rememberPassphrase(const std::string& key_file, const std::string& passphrase);
    // Why a read or a check of `e` failed, told by the hub when its machine could not be reached.
    [[nodiscard]] std::string remoteFailure(const EngineEntry& e) const;
    // Under the home page's cores: the machines the running tournaments' engines run on, and how they do.
    void drawRemoteMachinesLine();
    // The library's engine of that name, -1 when there is none (any more).
    [[nodiscard]] int engineIndex(const std::string& name) const;
    // The passphrases a tournament's engines on machines need, by key file, as far as they were typed.
    [[nodiscard]] std::map<std::string, std::string> secretsFor(const tour::TournamentSpec& spec);
    // Before a start: false when a machine of the setup's engines needs its key's passphrase first (asked, and
    // `then` run once typed).
    bool remoteEnginesReady(const std::vector<std::string>& engines, std::function<void()> then);

    // The card's Runs on: this computer, or a machine; shown once there are machines (or the engine runs on one).
    // True when it changed the engine.
    bool drawRunsOn(EngineEntry& e, float label);
    // `e` moved to `machine` (empty: this computer): the program there, or this computer's, taken back.
    void moveEngine(EngineEntry& e, const std::string& machine);
    // The program of an engine that runs on a machine, written in that machine's list of engines.
    void mirrorOnMachine(const EngineEntry& e);
    // A new engine of the library: the program `path` on `machine`, read at once.
    void addRemoteEngine(const std::string& machine, const std::string& path);
    // What is known of a machine an engine runs on, in a few words, and their colour.
    struct MachineLine {
        std::string text;
        unsigned color = 0;
    };
    [[nodiscard]] MachineLine machineLine(const std::string& id) const;

    // The files of a machine, looked through over SFTP in the page: to add an engine there, choose its program, its
    // folder, a file its options name, or the program of the machine's list of engines.
    struct RemoteListing {
        std::string home;  // the user's home folder there, shown as ~
        std::string dir;   // where the server says it is
        std::string file;  // the path typed is a file: it is chosen
        std::vector<RemoteEntry> entries;
        std::string error;
    };
    struct RemotePicker {
        enum class Purpose { AddEngine, ImportFolder, Program, Folder, Option, OptionFolder, MachinePath };
        Purpose purpose = Purpose::AddEngine;
        std::string machine;  // its id
        std::string engine;   // the engine it chooses for
        std::string option;   // Option: its name
        bool folders = false;  // a folder is chosen, not a file
        bool shown   = false;
        bool untested = false;  // the machine's host key is not known yet
        bool hidden   = false;  // the files whose name starts with a dot shown
        std::string home;  // known after the first listing
        std::string dir;
        std::string selected;
        std::array<char, 1024> typed{};
        std::vector<RemoteEntry> entries;
        std::string error;
        std::future<RemoteListing> listing;
    };
    std::optional<RemotePicker> remote_picker_;
    // The SHA-256 of the programs of engines that run on machines, read there in the background: a program rebuilt
    // there is noticed as a local one is (ProgramState::Changed, read again).
    struct RemoteHash {
        std::string engine, machine, program, hash;
    };
    std::future<std::vector<RemoteHash>> remote_hashes_;
    std::vector<std::string> remote_hashes_next_;  // asked for while others are read
    void hashRemotePrograms(std::vector<std::string> names);
    void pollRemoteHashes();
    void openRemotePicker(RemotePicker::Purpose purpose, const std::string& machine, const std::string& engine = {},
                          const std::string& option = {}, const std::string& start = {});
    void listRemote(const std::string& dir);
    void drawRemotePicker();
    void chooseRemote(const std::string& path);
    bool scroll_to_machines_    = false;  // asked from the command palette
    int machines_scroll_frames_ = 0;      // the frames it was asked on

    // The editor of the library's Polyglot books, and their learning (#181). Last, so that it goes first: what it
    // still runs is left to jobs_.
    std::unique_ptr<BookEditor> book_editor_;
};

}  // namespace fcg
