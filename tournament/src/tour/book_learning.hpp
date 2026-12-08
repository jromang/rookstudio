#pragma once

// A book that learns from its games (#181): a Polyglot book of the library, ticked to learn, played as a tournament
// participant's own book (book_adapter.hpp) or by the Play page's engine. After each game, each move the book played
// loses or gains weight by the game's result: a loss takes 10 % off, a draw 2 %, a win adds 5 %.
//
// What it learnt is kept apart from the book, in a record of the profile (<profile>/book-learning/<name>-<hash>.json):
// the book file is never rewritten by learning, since the adapters of a tournament read it while their games run (and
// Windows cannot replace a file being read). Wherever RookStudio plays the book, the learnt weights replace the file's
// (PolyglotBook::setLearnt()), for the moves whose weight in the file is still the one learning began from: a weight
// changed by hand since replaces what was learnt.

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "model.hpp"
#include "polyglot.hpp"

namespace fcg::tour {

// The folder of the records: <profile>/book-learning, set at the program's start. Empty: no book learns.
inline std::filesystem::path book_learning_dir;

// What a book learnt of one of its moves.
struct LearntMove {
    uint64_t key    = 0;  // the position's
    uint16_t move   = 0;  // as the format writes it
    uint16_t before = 0;  // the file's weight when the book began to learn it
    // The weight now, its fraction kept so that a small weight learns too (5 after a loss is 4.5, then 4.05): played
    // rounded, between 1 and 65535 (playedWeight()).
    double now      = 0;
    uint32_t wins   = 0;  // the games it was played in, by their result for the book's side
    uint32_t draws  = 0;
    uint32_t losses = 0;
    std::string fen;  // the position it was played from, the first time (FEN)
    std::string san;  // the move there, numbered: "4.Nf3", "3...c5"

    [[nodiscard]] uint32_t games() const noexcept { return wins + draws + losses; }
};

// A book's record.
struct BookLearning {
    std::string book;  // the book's file, as the record was made for it
    std::vector<LearntMove> moves;

    // The learnt weights, as PolyglotBook::setLearnt() takes them.
    [[nodiscard]] LearntWeights weights() const;
    [[nodiscard]] const LearntMove* find(uint64_t key, uint16_t move) const;
};

// Where the record of `book` is kept: book_learning_dir / "<its name>-<a hash of its full path>.json". Empty when
// book_learning_dir is not set.
[[nodiscard]] std::filesystem::path learningRecordFile(const std::string& book);

// The record; none when there is none, or it cannot be read (a record damaged by hand starts over).
[[nodiscard]] std::optional<BookLearning> readBookLearning(const std::filesystem::path& record);
// Written whole to a temporary file renamed over the record, so that an adapter reading it never sees half of it.
// Throws std::runtime_error with the reason.
void writeBookLearning(const std::filesystem::path& record, const BookLearning& learning);
// The learnt weights of a record (none when there is none), for PolyglotBook::setLearnt().
[[nodiscard]] LearntWeights learntWeights(const std::filesystem::path& record);

// A learnt weight as the book plays it: rounded, between 1 and 65535.
[[nodiscard]] uint16_t playedWeight(double now) noexcept;
// `weight` after a game whose result for the book's side is `score` (1 a win, 0 a draw, -1 a loss): ×1.05, ×0.98,
// ×0.90, between 1 and 65535.
[[nodiscard]] double learntWeight(double weight, int score) noexcept;

// A game the book played moves of.
struct BookGame {
    std::string fen = std::string(chess::constants::STARTPOS);  // where it started
    std::vector<std::string> moves;                             // UCI
    std::vector<bool> by_book;  // for each ply, whether the book played it (the book's side's moves only)
    int score     = 0;          // its result for the book's side: 1 won, 0 drew, -1 lost
    bool chess960 = false;
};

// Learns from `game`: each move the book played, found among the moves the book gives its position (those that weigh
// something, with what it learnt), weighs what learntWeight() makes of it, and counts the game. The record is read and
// written again under a lock of the process, so that the games of a tournament that end together are all counted.
// Returns how many moves were learnt (0: the record is not written). Throws std::runtime_error when the book cannot be
// read or the record written.
int learnFromGame(const std::filesystem::path& record, const std::filesystem::path& book, const BookGame& game);

// The record of each participant's own book that `learns` says learns (a Polyglot book), in its book_learning; the
// others' cleared. Nothing when book_learning_dir is not set.
void markLearningBooks(TournamentSpec& spec, const std::function<bool(const std::string& book)>& learns);

}  // namespace fcg::tour
