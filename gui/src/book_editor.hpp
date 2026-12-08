#pragma once

// Books › NAME › Edit (#181, mockup M23, board 7): a Polyglot book of the library edited by hand, in the Books page's
// place of its detail. The position on a board, the book's moves there with their weights typed, Main (twice the next
// one) and Never (0: no longer played, kept for reference); a line of the Board added, a branch removed, the book
// pruned or merged with games, a database or another book, each in a sheet of the page. Every change waits in a list,
// taken back one by one with Ctrl+Z, until Ctrl+S writes the book, the one before kept beside it (NAME.bin.1). A book
// used by a tournament running, or by the game against the engine, is written at its end. Beside it, the book that
// learns (tour/book_learning.hpp): ticked per book, what it learnt move by move, and forgotten on demand.
//
// A friend of App, as the Books page it draws in is App's: the library, the Board's line, the databases' trees, the
// tournaments running.

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <future>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <chess.hpp>

#include <study/repertoire.hpp>
#include <tour/book_learning.hpp>
#include <tour/polyglot_edit.hpp>

#include "app_context.hpp"

namespace fcg {

class App;
struct BookEntry;

class BookEditor {
   public:
    explicit BookEditor(App& app);
    ~BookEditor();
    BookEditor(const BookEditor&)            = delete;
    BookEditor& operator=(const BookEditor&) = delete;

    // The editor of the library's book `path`, at `line` (moves from the starting position), shown by the Books page;
    // its changes kept from before, if any.
    void open(const std::string& path, std::vector<chess::Move> line = {});
    // The same at the Board's position, when its game starts from the starting position (the Tree tab's book).
    void openAtBoard(const std::string& path);
    // Back to the book's detail (Esc); its changes kept while the program runs.
    void close() { shown_.clear(); }
    [[nodiscard]] bool shown(const std::string& path) const { return !shown_.empty() && shown_ == path; }
    // Changes of the book not written.
    [[nodiscard]] std::size_t unwritten(const std::string& path) const;

    // In place of the detail of `book`.
    void draw(BookEntry& book);
    // In the detail of a Polyglot book: Edit…, and the book that learns ticked.
    void drawDetailControls(BookEntry& book);
    // Once a frame: the books read, the work done in the background, a book written once what used it ended.
    void poll();
    void addCommands(const PaletteAdd& add);
    // --focus books-edit=NAME[@SAN,SAN,…]: the editor of that book of the library (its name or its file's), at that
    // line; books-edit-prune=NAME, books-edit-merge=NAME: with its sheet open.
    void focus(const std::string& word);

    // Why `path` cannot be written now: a tournament running or the game against the engine plays from it (R7); empty
    // when it can.
    [[nodiscard]] std::string inUse(const std::string& path) const;
    // The record of what the library's book `path` learnt, when it is ticked to learn; empty otherwise.
    [[nodiscard]] std::filesystem::path learningRecord(const std::string& path) const;

   private:
    struct Edit;
    struct Change;
    struct Job;
    struct JobDone;

    Edit& editOf(const std::string& path);
    [[nodiscard]] Edit* shownEdit();
    void pollRead(Edit& e);
    void pollJob(Edit& e);
    void readLearning(Edit& e);

    // The position after the first `at` moves of the line: for the book's keys (playForBook) and as a game has it.
    [[nodiscard]] static chess::Board bookBoard(const Edit& e);
    [[nodiscard]] static chess::Board gameBoard(const Edit& e);
    [[nodiscard]] std::vector<const tour::PolyglotEntry*> rows(const Edit& e) const;
    void games(Edit& e, const chess::Board& board);

    void drawHeader(Edit& e, const BookEntry& book);
    void drawPosition(Edit& e, float size);
    void drawMoves(Edit& e, const BookEntry& book);
    void drawTable(Edit& e, const BookEntry& book);
    void drawButtons(Edit& e);
    void drawPrune(Edit& e);
    void drawMerge(Edit& e);
    void drawPending(Edit& e, const BookEntry& book);
    void drawLearning(Edit& e, BookEntry& book);
    void keys(Edit& e, BookEntry& book);

    // The changes, each one in the list of those to write.
    void push(Edit& e, std::string text, std::vector<tour::EntryEdit> edits);
    void setWeight(Edit& e, std::size_t row, uint16_t weight, const char* what);
    void commitTyping(Edit& e);
    void main(Edit& e, std::size_t row);
    void never(Edit& e, std::size_t row);
    void playMove(Edit& e, chess::Move move);  // into it; added when the book does not have it
    void enter(Edit& e, std::size_t row);
    void back(Edit& e);
    void forward(Edit& e);
    void addBoardLine(Edit& e);
    void removeBranch(Edit& e);
    void countPrune(Edit& e);
    void countMerge(Edit& e);
    void applySheet(Edit& e);
    void undo(Edit& e);
    void write(Edit& e);
    void restore(Edit& e);
    void forget(Edit& e, const BookEntry& book);
    void say(Edit& e, std::string text, bool bad = false);

    App& app_;
    std::map<std::string, std::unique_ptr<Edit>> edits_;  // by the book's file
    std::string shown_;                                   // the book whose editor the Books page shows
    // The databases' opening trees, for the games of a move, made again when the databases change.
    study::MovesAt tree_moves_;
    std::string tree_of_;
};

}  // namespace fcg
