#pragma once

// Guessing a live game's next move (#210, mockup M27, Guess, point 17 of its decisions). While the Board follows a
// broadcast's game ("Follow on Board"), the user turns it on (Alt+Shift+G, Ctrl+K "Guess the next move"): the move they
// play on the board is a guess, shown in blue and kept apart from the game, which it never changes; they may change it
// until the game's next move arrives. That move scores it then as guessing the moves scores a guess (guessPoints():
// as played 3, as good 2, playable 1), the analysis engine searching about a second, on one thread, the position after
// each move; the scoring never holds the moves up: those that come faster than it are queued, four at most, the oldest
// left out beyond. A running count for the game and for the round, kept with the broadcast in the profile
// (guess/live.json). Without ImGui: App draws it (view_live_guess.cpp) and says when it may be on (a broadcast followed
// on the Board, no live game of the user's on Lichess).

#include <cstdint>
#include <deque>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>

#include <chess.hpp>
#include <study/game.hpp>
#include <types/score.hpp>

#include "analysis.hpp"

namespace fcg {

struct EngineEntry;

// A game's guesses, or a round's: how many were scored, how many were the move played, their points.
struct LiveCount {
    int guesses = 0, same = 0, points = 0;
    bool operator==(const LiveCount&) const = default;
};

// The counts kept in the profile: guess/live.json, {"rounds": {"<round>": {"<game>": {"guesses": 6, "same": 3,
// "points": 13}}}}, the round and the game as the broadcast names them (its round's key, the game's address). Read
// once, its types checked (#136); written at each guess scored, unless `scripted`.
class LiveCounts {
   public:
    explicit LiveCounts(std::filesystem::path file, bool scripted = false)
        : file_(std::move(file)), scripted_(scripted) {}
    [[nodiscard]] LiveCount game(const std::string& round, const std::string& game) const;
    [[nodiscard]] LiveCount round(const std::string& round) const;
    void add(const std::string& round, const std::string& game, int points, bool same);

   private:
    void load() const;
    std::filesystem::path file_;
    bool scripted_       = false;
    mutable bool loaded_ = false;
    mutable std::map<std::string, std::map<std::string, LiveCount>> rounds_;
};

// A guess scored once its move arrived.
struct LiveResult {
    std::string round, game;              // where: the broadcast's round, the game
    int ply = 0;                          // the position it was guessed at
    std::string played, guess;            // UCI
    std::string played_text, guess_text;  // numbered, in the interface's piece letters: "12.Ng3"
    bool same           = false;
    int points          = 0;
    bool scored         = true;  // false: the engine could not score it (none, or it failed): no point, not counted
    double played_pawns = 0, guess_pawns = 0;  // for the side that played
    chess::Color mover = chess::Color::WHITE;
};

class LiveGuesser {
   public:
    LiveGuesser();
    ~LiveGuesser();
    LiveGuesser(const LiveGuesser&)            = delete;
    LiveGuesser& operator=(const LiveGuesser&) = delete;

    // On or off; off forgets the guess waiting and ends the engine (the scorings queued are left out).
    void setOn(bool on);
    [[nodiscard]] bool on() const { return on_; }

    // The game the Board follows, each frame: its round, its address, its moves. Another game than before starts
    // afresh; a move more than when the guess was played scores it (queued); fewer moves (a correction) drop the guess.
    void follow(const std::string& round, const std::string& game, const ReplayGame& moves, bool chess960);
    // The user's guess at the game's last position (`ply`: the game's moves): false when it is not that position, or it
    // is off. A guess again replaces the one before.
    bool guess(int ply, chess::Move move);
    void dropGuess();
    [[nodiscard]] const std::optional<chess::Move>& guessMove() const { return guess_; }
    [[nodiscard]] int guessPly() const { return guess_ply_; }
    // The guess as the strip names it ("12.Bc2"), empty when there is none.
    [[nodiscard]] const std::string& guessText() const { return guess_text_; }

    // Each frame: the queue's searches by `engine` (the analysis engine; none: the guesses left unscored), the counts
    // given each guess scored. `hash`: the analysis's hash, MB.
    void poll(const EngineEntry* engine, int hash, LiveCounts& counts);

    // The last guess scored in the game followed; none before the first, nor after another game came.
    [[nodiscard]] const std::optional<LiveResult>& last() const { return last_; }
    // The guesses waiting for the engine, and those left out because the moves came faster.
    [[nodiscard]] std::size_t queued() const { return queue_.size(); }
    [[nodiscard]] int skipped() const { return skipped_; }
    [[nodiscard]] const std::string& round() const { return round_; }
    [[nodiscard]] const std::string& game() const { return game_; }

    // The queue's length, at most: a guess more leaves the oldest out.
    static constexpr std::size_t MOST_QUEUED = 4;
    static constexpr int64_t SEARCH_MS       = 1000;

   private:
    struct Item {
        std::string round, game;
        int ply = 0;
        chess::Board before;
        AnalysisPosition position;  // the position the guess was played at
        chess::Move played = chess::Move::NO_MOVE, guess = chess::Move::NO_MOVE;
        bool chess960 = false;
        std::optional<fastchess::Score> played_score, guess_score;  // for the side to move after each
        bool played_asked = false, guess_asked = false;
    };
    void finish(Item& item, LiveCounts& counts, bool scored);

    bool on_ = false;
    std::string round_, game_;
    std::size_t seen_ = 0;  // the game's moves when last followed
    bool chess960_    = false;
    chess::Board live_;  // its last position
    std::optional<chess::Move> guess_;
    int guess_ply_ = -1;
    std::string guess_text_;
    std::deque<Item> queue_;
    int skipped_ = 0;
    std::optional<LiveResult> last_;
    std::unique_ptr<Analyser> engine_;
};

}  // namespace fcg
