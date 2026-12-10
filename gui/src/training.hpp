#pragma once

// The training of the repertoires (#76, mockup M11, board 1), kept in the profile beside each repertoire, so that its
// PGN never changes: <name>.training.json holds its cards' FSRS memories and the moves each was learnt with,
// <name>.reviews.jsonl one line per answer. The profile's training.json holds the training's settings. Nothing leaves
// the machine.
//
// A session runs on the Board page, whose column becomes the training's: TrainingRun is its state, kept by the
// repertoires' training module (repertoire_training_page.hpp, #107).

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <future>
#include <optional>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/game.hpp>
#include <study/training.hpp>

#include "hint_ladder.hpp"

namespace fcg {

struct TrainingFile {
    study::Memories memories;
    int64_t answer_ms = 0;  // how long an answer takes on average (a session's time foreseen); 0 before any
};

// Beside a repertoire's PGN (Najdorf.pgn): Najdorf.training.json, Najdorf.reviews.jsonl.
[[nodiscard]] std::filesystem::path trainingFileOf(const std::filesystem::path& repertoire);
[[nodiscard]] std::filesystem::path reviewsFileOf(const std::filesystem::path& repertoire);
// Empty when the file is missing. Read with its types checked (#136, profile_entries.hpp): an entry of another type
// than the one written (the average answer time, a card) is set aside and the readable ones kept, a file unreadable as
// a whole read as empty; either is said in the console, the file as it was kept beside it.
[[nodiscard]] TrainingFile readTrainingFile(const std::filesystem::path& repertoire);
bool writeTrainingFile(const std::filesystem::path& repertoire, const TrainingFile& file);
// An answer, at the end of the reviews: the position, when, its grade, how long it took, the move played ("" for
// "I don't know").
void appendReview(const std::filesystem::path& repertoire, uint64_t key, int64_t at, study::fsrs::Rating rating,
                  int64_t ms, const std::string& played);

struct TrainingSettings {
    int advance_ms  = 1000;  // after a right answer, the next position on its own after this; 0: on Enter only
    int new_per_day = 20;    // new positions a day at most
    bool guess_theory = true;  // guessing the moves (#81): the moves of theory pass by themselves
};
// The defaults when the file is missing; a setting of another type than the one written keeps its default, said as
// readTrainingFile() says it (#136).
[[nodiscard]] TrainingSettings readTrainingSettings(const std::filesystem::path& profile);
void writeTrainingSettings(const std::filesystem::path& profile, const TrainingSettings& settings);

// The end of the training day that holds `now` (seconds since the epoch), in local time: the next 4 a.m., so that a
// session after midnight still counts for the evening before.
[[nodiscard]] int64_t trainingDayEnd(int64_t now);
[[nodiscard]] study::TrainingDay trainingDay(int64_t now);
[[nodiscard]] int64_t epochNow();

// The training's scheduler: FSRS-6's parameters, a 90 % retention, one learning step and one relearning step of ten
// minutes, which the session turns into the card asked again a few positions later.
[[nodiscard]] study::fsrs::Scheduler trainingScheduler();

// A session on the Board page.
struct TrainingRun {
    // Due: the positions due, then today's new ones; Review: the positions due alone (the day's review, #80); Drill:
    // an exercise from a position of the repertoire's tree, its cards given (#180).
    enum class Kind { Due, New, Missed, Review, Drill };
    enum class Phase { Preparing, Asking, Right, Wrong, End };
    Kind kind = Kind::Due;
    std::filesystem::path file;  // the repertoire's PGN
    std::string name;
    chess::Color side = chess::Color::WHITE;
    std::string start_fen;
    std::optional<study::TrainingSession> session;
    Phase phase = Phase::Preparing;
    TrainingFile kept;  // as written after each answer
    TrainingSettings settings;
    std::size_t left_out = 0;  // positions not asked while a correspondence game on Lichess passes through them
    // An exercise from the tree (Drill): its cards in the order they are asked, and what it is ("this variation, 5
    // times"), said over the board.
    std::vector<study::TrainingCard> drill;
    std::string drill_label;

    // The question.
    std::size_t position = 0;      // its place in the session: "position 3 of 17"
    bool again           = false;  // answered earlier in the session, and asked again
    std::chrono::steady_clock::time_point started, asked, answered;
    // The ladder of hints of the position asked (#209), and the highest step climbed: 1–3 make the answer hard, 4
    // brings it back soon.
    HintLadder ladder;
    int hinted = 0;
    bool retry = false;  // played again after a wrong answer: not graded again
    bool shown = false;  // "I don't know": the move shown without one played
    std::string played;  // the move played, in SAN
    chess::Move played_move{};
    study::TrainingSession::Graded graded;
    study::fsrs::Rating rating = study::fsrs::Rating::Good;
    double seconds             = 0;
    int64_t graded_at          = 0;
    bool hovered               = false;  // the mouse over the answer: it does not go on by itself meanwhile

    // The board before the session, given back after it.
    bool aside = false;  // the game shown was put among the recent games
    bool flip  = false;
    int tab    = 0;  // the column's tab: the Tree's during the session rather than the notation's

    // The move added to the repertoire from a wrong answer, which Ctrl+Z takes back.
    struct Added {
        std::size_t repertoire = 0;
        GameTree lines;
        std::size_t card = 0;
        std::string san;
    };
    std::optional<Added> added;

    // The end.
    double took      = 0;  // seconds
    bool stopped     = false;
    int missed_shown = -1;  // the missed move whose position the board shows
};

}  // namespace fcg
