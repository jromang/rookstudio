#pragma once

// "Your puzzles", the last card of the Training page's Puzzles part (#155, mockup M15), in the place of "Your results
// by theme": the figures of puzzle_stats.hpp over a period; the themes (or the openings) to work on and the strengths,
// a click choosing one for the next series; every theme; the period's puzzles, each shown again on a click. What it
// cannot do itself it asks of the page (PuzzlesPage::drawPart()): a theme chosen, a puzzle played again without
// counting or opened on the Board.
//
// The results written before they kept their puzzle (#155) find it once in the database, in the background: their
// openings and positions, kept in the profile's puzzles/past.json.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <study/puzzles.hpp>

#include "puzzle_stats.hpp"

namespace fcg {

class PuzzlesContext;
struct PuzzleRecord;
struct PuzzleResult;

// What the database told of a puzzle answered before results kept their puzzle; all empty: not in it.
struct PastPuzzle {
    std::vector<std::string> openings;
    std::string fen;
    std::vector<std::string> moves;
    std::string game;
    bool operator==(const PastPuzzle&) const = default;
};
[[nodiscard]] std::map<std::string, PastPuzzle> readPastPuzzles(const std::filesystem::path& folder);
bool writePastPuzzles(const std::filesystem::path& folder, const std::map<std::string, PastPuzzle>& past);

class PuzzleDashboard {
   public:
    // `folder`: the profile's puzzles/.
    PuzzleDashboard(PuzzlesContext& app, std::filesystem::path folder);
    ~PuzzleDashboard();
    PuzzleDashboard(const PuzzleDashboard&)            = delete;
    PuzzleDashboard& operator=(const PuzzleDashboard&) = delete;

    // What the card shows from.
    struct Inputs {
        const PuzzleRecord* record = nullptr;
        int rating                 = 0;                   // the user's RookStudio rating
        std::size_t to_review      = 0;                   // the day's review, due today
        std::shared_ptr<const study::PuzzleStore> store;  // where the past puzzles are found; null without it
        std::string chosen;                               // the chooser's theme ("opening:<key>" for an opening)
        std::string lock;  // why no puzzle can be played now (a live game), empty when one can
    };
    // What the user asked of the page.
    struct Asked {
        std::string choose;                    // a theme, or "opening:<family>", for the next series
        std::optional<study::Puzzle> replay;   // played again, without counting
        std::optional<study::Puzzle> analyse;  // opened on the Board, the engine on
        bool review = false;                   // the day's review
    };
    Asked draw(const Inputs& in);
    // Once a frame: what the search for the past puzzles found.
    void poll();

    [[nodiscard]] StatsPeriod period() const noexcept { return period_; }
    void setPeriod(StatsPeriod period) { period_ = period; }
    [[nodiscard]] bool byOpening() const noexcept { return by_opening_; }
    void setByOpening(bool on) { by_opening_ = on; }
    // The folded parts, and a puzzle of the history shown (its index in the results): what the focus words open.
    void showTable(bool on) { table_open_ = on; }
    void showHistory(bool on) { history_open_ = on; }
    void openPuzzle(std::optional<std::size_t> result) {
        open_        = result;
        scroll_open_ = result.has_value();
    }
    // The card brought into view at the next frame (Ctrl+K "Puzzles: your figures").
    void focus() { focus_ = true; }

    // The period's figures, kept until the results, the period or the day change.
    [[nodiscard]] const PuzzleStats& stats(const PuzzleRecord& record);
    // The theme of the period the furthest under `rating`, none when no theme is ranked under it.
    [[nodiscard]] std::optional<std::string> weakestTheme(const PuzzleRecord& record, int rating);
    // The puzzle of a result: kept with it, found in the database, or kept with its card of the day's review.
    [[nodiscard]] std::optional<study::Puzzle> puzzleOf(const PuzzleRecord& record, std::size_t result) const;

    // The search for the past puzzles: under way, what it found.
    [[nodiscard]] bool searching() const noexcept { return search_ != nullptr; }
    [[nodiscard]] const std::map<std::string, PastPuzzle>& past() const noexcept { return past_; }

   private:
    struct Search {
        std::atomic<bool> stop{false};
        std::atomic<uint32_t> walked{0};
        uint32_t size = 0;
        std::set<std::string> wanted;
        std::mutex mutex;
        std::map<std::string, PastPuzzle> found;  // under `mutex`, taken by poll()
    };
    // The results of the period that kept no puzzle and were not looked for yet.
    [[nodiscard]] std::set<std::string> wantedPast(const PuzzleRecord& record) const;
    void startSearch(const PuzzleRecord& record, std::shared_ptr<const study::PuzzleStore> store);
    void endSearch(bool finished);
    [[nodiscard]] int64_t todayStart() const;

    void drawFigures(const Inputs& in, const PuzzleStats& s, Asked& asked);
    void drawRanked(const Inputs& in, const PuzzleStats& s, Asked& asked);
    void drawTable(const Inputs& in, const PuzzleStats& s, Asked& asked);
    void drawHistory(const Inputs& in, const PuzzleStats& s, Asked& asked);
    void drawPuzzle(const Inputs& in, std::size_t result, Asked& asked);

    PuzzlesContext& app_;
    std::filesystem::path folder_;
    StatsPeriod period_ = StatsPeriod::Month;
    bool by_opening_    = false;
    bool table_open_ = false, history_open_ = false, missed_only_ = false, focus_ = false, scroll_open_ = false;
    std::optional<std::size_t> open_;  // the puzzle of the history shown, by its index in the results
    std::size_t history_shown_ = 50;   // the history's rows shown, 50 more on a click
    // The card's top on the screen, and where under it the page scrolls to at the next frame (a puzzle opened from a
    // focus word): the card grows with what it holds, the page scrolls.
    float card_top_ = 0;
    std::optional<float> scroll_offset_;

    // The figures and what they were computed for.
    PuzzleStats stats_;
    std::size_t stats_results_ = SIZE_MAX;
    StatsPeriod stats_period_  = StatsPeriod::Month;
    int64_t stats_today_       = 0;
    uint64_t stats_past_       = 0;
    // The every-theme table's order: its column (0 the name), descending; and its rows, sorted.
    int table_column_      = 1;
    bool table_descending_ = true;

    std::map<std::string, PastPuzzle> past_;
    bool past_read_        = false;
    uint64_t past_version_ = 0;
    std::shared_ptr<Search> search_;
    std::future<void> search_job_;
    bool search_stopped_ = false;  // cancelled: not started again by itself during the session
};

}  // namespace fcg
