#pragma once

// The "Analysis projects" page of the Chess space (#200, mockup M16): the projects on the left, the tree of the one
// chosen in the middle (its board, the moves of the position looked at with their values, the line it is at), its
// queue and engines on the right; the sheet that makes or changes a project in the page's place. Around it: the
// analyses kept, which the Board's Analysis and Tree tabs show (an analysis deep enough on the Board kept too), the
// Home page's line while a project runs, the commands of Ctrl+K and the focus words of the captures.

#include <atomic>
#include <cstdint>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include <chess.hpp>

#include <study/repertoire.hpp>

#include "analysis_projects.hpp"
#include "app_context.hpp"
#include "lichess_api.hpp"

namespace fcg {

class FocusWords;

class AnalysisProjectsPage {
   public:
    explicit AnalysisProjectsPage(AnalysisProjectsContext& app);
    ~AnalysisProjectsPage();
    AnalysisProjectsPage(const AnalysisProjectsPage&)            = delete;
    AnalysisProjectsPage& operator=(const AnalysisProjectsPage&) = delete;

    void draw();
    // Once a frame: the cores the projects may take, the games in progress they keep away from.
    void poll();
    [[nodiscard]] bool running() const;
    // Its line in the Home page's "In progress" card.
    void drawHome();
    [[nodiscard]] const char* guideTopic() const;
    void addCommands(const PaletteAdd& add, const std::string& where);
    void addFocusWords(FocusWords& words, const std::string& w);

    // A project, or a queue of games (#199), shown.
    void show(const std::string& id);
    // A new project from a position (the Board's, Ctrl+K), its sheet opened.
    void newProjectFrom(const std::string& start_fen, const std::vector<chess::Move>& moves);

    // What the analyses kept know of a position, for the Board: its best move, its value, the depth, when, the
    // project (none) that made it, the line.
    struct Kept {
        std::string engine;
        int cp = 0, mate = 0, depth = 0;
        int64_t at = 0;
        std::vector<chess::Move> line;
        double score = 0.5;  // the side to move's
    };
    [[nodiscard]] std::optional<Kept> kept(const chess::Board& board) const;
    // A move's value as the analyses kept know it, its mover's centipawns (none when they do not).
    [[nodiscard]] std::optional<int> keptMove(const chess::Board& board, chess::Move move) const;
    // Whether the analyses kept know a position (a search of it, or a move of it with a value).
    [[nodiscard]] bool knows(const chess::Board& board) const;
    // An analysis of the Board kept when it is deep enough (KEPT_DEPTH plies).
    void keep(const chess::Board& board, const std::string& engine, const AnalysisLine& line);
    static constexpr int KEPT_DEPTH = 20;

    [[nodiscard]] AnalysisProjects& projects() { return *projects_; }

   private:
    struct Sheet;
    void drawList();
    void drawProject(const AnalysisProject& p);
    void drawTree(const AnalysisProject& p, const ProjectView& v);
    void drawQueue(const AnalysisProject& p, const ProjectView& v);
    void drawSheet();
    void openSheet(std::optional<AnalysisProject> editing);
    void exportMenu(const AnalysisProject& p, const ProjectView& v);
    [[nodiscard]] chess::Board here(const AnalysisProject& p) const;  // the position looked at
    void toNotation(const AnalysisProject& p);
    void toRepertoire(const AnalysisProject& p);
    void toPolyglot(const AnalysisProject& p);
    void toEpd(const AnalysisProject& p);
    void say(std::string text);
    void pollHumans(double now);
    void drawHumans(const ProjectMove& m, const chess::Board& board);

    AnalysisProjectsContext& app_;
    std::unique_ptr<AnalysisProjects> projects_;
    std::unique_ptr<Sheet> sheet_;
    std::string chosen_;               // the project shown
    std::size_t root_ = 0;             // its root looked at
    std::vector<chess::Move> path_;    // from it, the position looked at
    std::vector<chess::Move> played_;  // moves played on the board beyond the tree, not sent yet
    std::size_t row_    = 0;           // the move chosen in the list
    uint64_t task_      = 0;           // the task shown in the queue
    bool disagree_only_ = false;
    std::optional<chess::Square> picked_;  // a piece picked up on the board
    std::string notice_;                   // the last export or request said
    double notice_at_   = -100;
    bool started_       = false;  // the projects' thread
    double snapshot_at_ = -100;
    std::unordered_map<std::string, uint64_t>
        kept_last_;  // by engine: the Board's last search kept (position and depth)
    // What the projects' thread reads of the program, copied by poll() every few seconds.
    mutable std::mutex engines_mutex_;
    std::vector<EngineEntry> engines_;
    std::function<std::optional<double>(const chess::Board&)> offline_;
    std::string tables_paths_;
    int tables_pieces_ = 0;
    std::atomic<bool> tables_locked_{false};
    std::map<std::string, std::shared_ptr<const std::unordered_map<uint64_t, std::vector<std::string>>>>
        repertoire_moves_;  // each repertoire's moves by position (Polyglot key), in SAN
    study::MovesAt db_moves_;  // the databases' trees, their numbers summed
    double drawn_at_ = -100;   // the page last drawn

    // Lichess's explorer, for the projects that take the moves people play: one request at a time, none while a live
    // game is played, a minute's wait after a failure; a position it refused for good is not asked again.
    std::future<lichess::Answer<lichess::Explorer>> human_job_;
    chess::Board human_board_;
    double human_next_ = 0;
    std::string human_error_;
    int humans_asked_ = 0;  // answers this session
    std::set<uint64_t> human_refused_;
    // The Humans column without an answer of the explorer kept: the databases' games of the position looked at, read
    // in the background.
    uint64_t db_share_key_ = 0;
    chess::Board db_share_board_;
    std::future<std::optional<study::TreeAnswer>> db_share_job_;
    std::optional<study::HumanMoves> db_share_;
};

}  // namespace fcg
