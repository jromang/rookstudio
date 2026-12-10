#pragma once

// The user's collections of exercises (#128, mockup M14, board 4): positions of their own, imported from an EPD file
// (bm, the moves to find; am, the move to avoid; id and c0, the name and the comment), a PGN file (each game an
// exercise, its FEN its position, its moves the solution, a variation another move admitted) or a list of FEN (no
// solution: the analysis engine judges). They live in the profile beside the puzzles (puzzles/collections/<id>.json),
// with their results: not in a game database, whose lists and searches have no use for them.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>
#include <json.hpp>
#include <study/fsrs.hpp>

namespace fcg {

// The game of a database an exercise was drawn from (#212): where it is, so that it opens on the Board at the move,
// and its players, said when the database is gone.
struct ExerciseGame {
    std::string folder;                             // its database's folder
    std::string database;                           // that database's name
    uint64_t id = 0;                                // its number there, from 0
    int ply     = 0;                                // the moves played before the exercise's position
    std::string white, black, event, date, result;  // its headers ("2013.01.07", "1-0")
    bool operator==(const ExerciseGame&) const = default;
};

// An engine's score of a move, the solver's point of view: centipawns, or a mate in `mate` moves (negative: mated).
struct ExerciseScore {
    int cp                                      = 0;
    int mate                                    = 0;
    bool operator==(const ExerciseScore&) const = default;
};

// An exercise: a position, the solver to move, and what says it is solved.
struct Exercise {
    std::string fen;
    std::string name;                // EPD's id, a PGN game's Event (and Round)
    std::string comment;             // EPD's c0, a PGN game's first comment
    std::vector<std::string> best;   // bm: the moves to find, any of them (UCI)
    std::vector<std::string> avoid;  // am: the moves to avoid (UCI)
    // A PGN game's: its moves from the position, then each variation as a line from the position (UCI); the solver's
    // moves at even places, the opponent's replies at odd ones.
    std::vector<std::vector<std::string>> lines;
    std::size_t line = 0;  // where it starts in its file (1 the first line)

    // Drawn from a database's game (#212); kept in the file only when there. The game, how its move decides ("wins",
    // "saves"), the best move's score and the next move's with that move (UCI), the move played in the game (UCI), the
    // engine's line from the position (UCI, the best move first) and its themes (puzzleThemeName()'s keys, and
    // exerciseThemeName()'s).
    std::optional<ExerciseGame> game;
    std::string kind;
    std::optional<ExerciseScore> best_score, next_score;
    std::string next, played;
    std::vector<std::string> solution;
    std::vector<std::string> themes;

    // Missed in its game: the move played was not the best one.
    [[nodiscard]] bool missedInGame() const { return game && !played.empty() && !best.empty() && played != best[0]; }

    // How it is judged: by a PGN's lines, by bm's moves, by am's (any other move that loses 0.5 pawn at most, the
    // engine says), or by the engine alone (any move within 0.3 pawn of the best).
    enum class Judge { Lines, Best, Avoid, Engine };
    [[nodiscard]] Judge judge() const;
    bool operator==(const Exercise&) const = default;
};

inline constexpr int EXERCISE_ENGINE_CP = 30;    // a move without a solution: right within 0.3 pawn of the best
inline constexpr int EXERCISE_AVOID_CP  = 50;    // am: any other move losing 0.5 pawn at most
inline constexpr int EXERCISE_ENGINE_MS = 2000;  // the engine's time for each search

// A position that is not one (a king missing or doubled, a pawn on a last rank, the side not to move in check), as the
// import says it: "the position has no white king"; empty for a position.
[[nodiscard]] std::string positionProblem(const std::string& fen);

// A line of a file left out by the import, and why.
struct RefusedLine {
    std::size_t line = 0;
    std::string why;
    bool operator==(const RefusedLine&) const = default;
};
// What an import read.
struct ExerciseImport {
    std::string format;  // "EPD", "PGN", "FEN"
    std::vector<Exercise> exercises;
    std::vector<RefusedLine> refused;
    [[nodiscard]] std::size_t count(Exercise::Judge judge) const;
};
// The exercises of a text: PGN for "PGN"; else a line each, EPD (with its operations) or a FEN (4 or 6 fields).
[[nodiscard]] ExerciseImport readExercisesText(std::string_view text, std::string_view format);
// Of a file: its format from its name (.pgn PGN, .epd EPD, otherwise a line each: EPD when a line has operations, FEN
// otherwise). `stop` cuts it short (what was read is given); `progress` counts the bytes read of `size`.
[[nodiscard]] ExerciseImport readExercisesFile(const std::filesystem::path& file,
                                               const std::atomic<bool>* stop   = nullptr,
                                               std::atomic<uint64_t>* progress = nullptr);

// An exercise's results: the first answer kept, and the tries.
struct ExerciseResult {
    int tries                                    = 0;
    bool first_right                             = false;
    int64_t last                                 = 0;  // seconds since the epoch
    bool operator==(const ExerciseResult&) const = default;
};

struct Collection {
    std::string id;  // its file's name in the profile
    std::string name;
    std::string origin;  // the file it was imported from (its name)
    std::string format;
    int64_t imported = 0;
    bool review      = false;  // its missed exercises go to the day's review (asked for it, unchecked first)
    std::size_t next = 0;      // where its series goes on
    std::vector<Exercise> exercises;
    std::vector<ExerciseResult> results;             // as many as the exercises
    std::map<std::size_t, study::fsrs::Card> cards;  // the missed ones' cards of the day's review, by exercise

    [[nodiscard]] std::size_t done() const;   // exercises answered at least once
    [[nodiscard]] std::size_t right() const;  // of them, right at the first answer
    [[nodiscard]] std::size_t count(Exercise::Judge judge) const;
    bool operator==(const Collection&) const = default;
};

// An exercise as the collections' files keep it, and back (none for a position that is not one).
[[nodiscard]] nlohmann::json exerciseJson(const Exercise& exercise);
[[nodiscard]] std::optional<Exercise> exerciseOf(const nlohmann::json& j);

// A name that makes a file's name: lower case letters, digits and dashes, from `name`, different from those `taken`.
[[nodiscard]] std::string collectionId(std::string_view name, const std::vector<std::string>& taken);

// The collections of the profile's puzzles/collections/ folder, by name; one that does not read is said and left out.
[[nodiscard]] std::vector<Collection> readCollections(const std::filesystem::path& folder);
bool writeCollection(const std::filesystem::path& folder, const Collection& collection);
bool removeCollection(const std::filesystem::path& folder, const std::string& id);

// The game an exercise was drawn from, up to its position, as its database gives it back (the PGN export's): its tags,
// its start (empty: the standard one), its moves (UCI).
struct ExerciseGameText {
    std::vector<std::pair<std::string, std::string>> tags;
    std::string start_fen;
    std::vector<std::string> moves;
};
// The game of an exercise drawn from a database, when its database still has it; none otherwise.
using ExerciseGames = std::function<std::optional<ExerciseGameText>(const Exercise&)>;

// A collection as EPD (bm, am, id, c0) or as PGN (a game each, its lines as moves and variations). An exercise drawn
// from a database's game (#212) gets its themes in c0 (c1 when it has a comment); in PGN, its game up to the position
// (`games`), the move played there and the engine's solution as its variation, else its position as the others.
[[nodiscard]] std::string collectionEpd(const Collection& collection);
[[nodiscard]] std::string collectionPgn(const Collection& collection, const ExerciseGames& games = {});

}  // namespace fcg
