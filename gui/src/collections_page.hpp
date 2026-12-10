#pragma once

// The Training page's Collections part (#128, mockup M14, board 4): the user's collections of exercises
// (collections.hpp) listed with their results; a file of exercises read in the background (EPD, PGN, a list of FEN),
// what it read and the lines it left out said before anything is kept, Import then; a collection renamed, its misses
// sent to the day's review or not, given back as EPD or PGN, its results reset, deleted (said first, Ctrl+Z gives it
// back). Solving one is the Puzzles part's (PuzzlesPage::startCollection()), which holds the collections.
//
// A collection's own page (#212, mockup M27, Database): its exercises in a table (the game, the move, what it does,
// the best move's score and the next one's, the move played in the game, the themes as chips), Solve, only those
// missed in their games, the export; for a collection drawn from a database, the search filling it while it runs, and
// a game opened on the Board at the exercise's move by a click.

#include <array>
#include <atomic>
#include <filesystem>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "app_context.hpp"
#include "collections.hpp"
#include "focus_words.hpp"
#include "training_kind.hpp"
#include "woodpecker.hpp"

namespace fcg {

class PuzzlesPage;

class CollectionsPage final : public TrainingKind {
   public:
    CollectionsPage(CollectionsContext& app, PuzzlesPage& puzzles);
    ~CollectionsPage() override;
    CollectionsPage(const CollectionsPage&)            = delete;
    CollectionsPage& operator=(const CollectionsPage&) = delete;

    [[nodiscard]] Part part() const override;
    void drawPart() override;
    void drawTodayCards(TodayCards& cards) override;
    void addCommands(const PaletteAdd& add, const std::string& training_view) override;
    // collections-import=FILE: a file of exercises read, waiting for Import on the part.
    void addFocusWords(FocusWords& words, const std::string& word) override;

    // It never holds the Board: a collection is solved as the puzzles are.
    [[nodiscard]] bool onBoard() const override { return false; }
    void drawHomeLine() override {}
    void sessionMove(chess::Move) override {}
    void drawSessionPage() override {}
    void sessionDropped() override {}
    void closeSession(bool) override {}
    [[nodiscard]] bool hidesAids() const override { return false; }
    [[nodiscard]] bool keptAside() const override { return false; }
    [[nodiscard]] const char* guideTopic() const override;

    // A file of exercises (.epd, .pgn, .txt, .fen), and reading one in the background: what it read waits on the part.
    [[nodiscard]] static bool exerciseFile(const std::filesystem::path& file);
    void importFile(const std::filesystem::path& file);
    // Once a frame: a reading's end.
    void poll();

    // What the part shows of an import (the tests): reading, then waiting for Import.
    [[nodiscard]] bool reading() const { return reading_.has_value(); }
    [[nodiscard]] const ExerciseImport* pending() const { return pending_ ? &pending_->read : nullptr; }
    // Import of what was read: a new collection, or the new positions added to the one of the same file. False when
    // nothing waits.
    bool keepPending();
    // A collection deleted as its bar's Delete does, and given back as Ctrl+Z does.
    void deleteCollection(const std::string& id);
    bool undoDelete();

    // A collection's own page (#212): shown in place of the list, Esc back to it; the collection shown (empty: the
    // list). Only those missed in their games, or all of them: what the table and Solve take.
    void openCollection(const std::string& id);
    [[nodiscard]] const std::string& shownCollection() const { return open_; }
    void setOnlyMissed(bool only) { only_missed_ = only; }
    // Solve, as its button does: the collection's series, of those missed in their games when asked.
    bool solveShown();
    // The PGN of a collection, its database's exercises with their games up to the position when their database
    // still has them (the Export's).
    [[nodiscard]] std::string pgnOf(const Collection& c);
    // The game of an exercise opened on the Board at its move (a click on its row): its database's, else its position.
    void openExerciseGame(const Exercise& e);

   private:
    void drawImport();
    void drawRows();
    void drawCollection(Collection& c);
    void drawMenu(Collection& c);
    void drawSets();  // the Woodpecker sets: each one's cycles, Resume or Restart, Delete

    CollectionsContext& app_;
    PuzzlesPage& puzzles_;
    struct Reading {
        std::filesystem::path file;
        std::future<ExerciseImport> job;
        std::shared_ptr<std::atomic<bool>> stop;
        std::shared_ptr<std::atomic<uint64_t>> read;
        uint64_t size = 0;
    };
    std::optional<Reading> reading_;
    struct Pending {
        std::filesystem::path file;
        ExerciseImport read;
        std::array<char, 96> name{};
        bool review = false;
        std::string into;       // the collection of the same file, which gets the new positions
        std::size_t fresh = 0;  // of them, not in it yet
    };
    std::optional<Pending> pending_;
    std::string asked_delete_;           // the collection whose deletion its bar asks to confirm
    std::optional<Collection> deleted_;  // the last one deleted, given back by Ctrl+Z during the session
    std::string asked_delete_set_;       // the Woodpecker set whose deletion its bar asks to confirm
    std::optional<WoodpeckerSet> deleted_set_;  // the last one deleted, Ctrl+Z
    std::string renaming_;               // the collection renamed in place (F2)
    std::array<char, 96> rename_{};
    std::string chosen_;  // the row chosen (Del, F2)
    std::string open_;    // the collection shown on its page (#212)
    bool only_missed_ = false;
    int opened_frame_ = -1;  // the frame it opened at: its Enter solves nothing
};

// The places of a collection's exercises missed in their games (#212), in order.
[[nodiscard]] std::vector<std::size_t> missedInGames(const Collection& c);

}  // namespace fcg
