#pragma once

// A tournament of the user's own among engines (#219, mockup M28, Tournament; decided points 23 and 24), without ImGui:
// its players (the user, and opponents of a declared strength: an engine of the library at a UCI_Elo, or at full
// strength when it has none; Maia-3 at a rating, #252), its form (a round robin, single or double, or a Swiss of N
// rounds), its time control and rules, whether the user's games count for their rating; the field proposed around the
// user's rating; the pairings (FIDE's Berger tables, the Swiss's Dutch pairing of tour::swissPairing() with the colours
// given here, one game a pairing); the standings and tie-breaks of the Engines space (tour::computeTable()); the round
// shown, the user's next game and what a round waits for; its file under play/tournaments; giving it up.
//
// The user's games are the Play page's games (view_play.cpp), started with the settings tourPlaySettings() gives. The
// engines' games among themselves are played in the background by the Play page's game loop (BoardMatch), not by
// fastchess: TourEngines below, one thread each, within the core budget.
//
// The rounds start one after the other as the user plays: a round's games are shown once the user's game of the round
// before is over (currentRound()). The engines may play their games of the next round ahead, while the user plays
// theirs, so that it is ready when they finish; those results wait until it starts.

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <vector>

#include <json.hpp>
#include <study/variant.hpp>
#include <tour/standings.hpp>

#include "board_game.hpp"
#include "engine_play.hpp"
#include "play_rating.hpp"

namespace fcg {

// The forms (point 23): a round robin, a double round robin (the return games with colours reversed), a Swiss.
enum class TourForm { RoundRobin, Double, Swiss };
NLOHMANN_JSON_SERIALIZE_ENUM(TourForm, {{TourForm::RoundRobin, "round_robin"},
                                        {TourForm::Double, "double"},
                                        {TourForm::Swiss, "swiss"}})

// A player: the user, an engine of the library (by its name) at an Elo set by UCI_Elo or at full strength, or Maia-3,
// the human-like opponent, at a rating (#252).
struct TourPlayer {
    bool you = false;
    std::string engine;  // empty for the user and for Maia
    int elo  = 0;        // the engine's UCI_Elo, 0 at full strength; the user's rating when the tournament began
    // Maia-3's rating, 600 to 2600 (#252). The key keeps its name from Maia 1's bands, which read as those ratings: a
    // tournament begun with Maia 1 goes on with Maia-3 (point 9).
    int band                                 = 0;
    bool operator==(const TourPlayer&) const = default;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TourPlayer, you, engine, elo, band)

// Its declared strength: an engine's Elo, Maia's rating; the user's rating at the start; 0 for an engine at full
// strength.
[[nodiscard]] int declaredStrength(const TourPlayer& player);
// As the tables say it: "You", "Gaia 4.5.1 at 1450", "Gaia 4.5.1 at full strength", "Maia-3 1400".
[[nodiscard]] std::string playerText(const TourPlayer& player);
// Short, as the rounds' lines say it: "You", "Gaia 1450", "Gaia 4.5.1", "Maia-3 1400" (the engine's first word and its
// Elo).
[[nodiscard]] std::string playerShort(const TourPlayer& player);
// Its name in the games' PGN: the engine's own ("Gaia 4.5.1"), "Maia-3 1400", the user's name `you`.
[[nodiscard]] std::string playerPgnName(const TourPlayer& player, const std::string& you);
// What the Play page's loop is told of its strength (Maia's rating, an Elo, full strength); Maia-3's model when it is
// known (`maia_model`, #253: what a game against it counts for), else the game's start says it.
[[nodiscard]] Strength tourStrength(const TourPlayer& player, const std::string& maia_model = {});

// A game of the tournament, in the order its rounds were paired. A bye (a Swiss with an odd number of players) is a
// game of `white` alone, worth one point.
struct TourGame {
    int round = 0;               // from 1
    int white = -1, black = -1;  // the players, by index; black -1 for a bye
    std::string result;          // "1-0", "0-1", "1/2-1/2", "bye"; empty while not played
    std::string reason;          // how it ended, as its Termination says it; "given up" for a game given up
    bool forfeit = false;        // lost unplayed, the tournament given up
    bool fault   = false;        // lost by an engine that crashed, did not start or stopped answering
    int chess960 = -1;           // a Chess960 tournament: the round's start, by its number
    std::string database;        // where it was saved, and its number there; its reviewKey(), to find it again
    int64_t id = -1;
    std::string key;
    int64_t at = 0;  // when it ended, seconds since the epoch
    [[nodiscard]] bool bye() const noexcept { return black < 0; }
    [[nodiscard]] bool played() const noexcept { return !result.empty(); }
    [[nodiscard]] bool has(int player) const noexcept { return white == player || black == player; }
    bool operator==(const TourGame&) const = default;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TourGame, round, white, black, result, reason, forfeit, fault, chess960,
                                                database, id, key, at)

struct PlayTournament {
    int version = 1;
    std::string id;  // its file's name (tournament-<time>), never reused
    std::string name;
    TourForm form    = TourForm::RoundRobin;
    int swiss_rounds = 5;
    std::vector<TourPlayer> players;  // the user first (a file with the user elsewhere is not read)
    GameClock clock{900, 10};         // the user's games' time control (the engines' games: TOUR_ENGINE_CLOCK)
    bool fixed_too       = false;     // at a fixed time a move, the user with that time too (else without a clock)
    study::Variant rules = study::Variant::Standard;
    int chess960_number  = -1;    // Chess960: a start by its number, -1 one at random each round
    bool count           = true;  // the user's games counted for their rating, when the rule allows it
    int64_t started      = 0;
    std::vector<TourGame> games;  // paired so far
    bool given_up = false;
    int64_t ended = 0;  // when its last game ended, or it was given up; 0 while it goes on
    // Begun with Maia-3 (#252): a file without it was begun with Maia 1, whose players now play as Maia-3 at the same
    // ratings, which its card says (maiaNowMaia3()).
    bool maia3 = false;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PlayTournament, version, id, name, form, swiss_rounds, players, clock,
                                                fixed_too, rules, chess960_number, count, started, games, given_up,
                                                ended, maia3)

// Whether its card says that its Maia players now play as Maia-3 (#252, point 9): begun with Maia 1, it has some, and
// it goes on.
[[nodiscard]] bool maiaNowMaia3(const PlayTournament& tournament);

// Between 3 and 12 players: a round robin of 12 asks 11 games of the user (22 double) and 55 games of the engines, and
// its crosstable still fits the Play page's width.
inline constexpr int TOUR_MIN_PLAYERS = 3;
inline constexpr int TOUR_MAX_PLAYERS = 12;
inline constexpr int TOUR_OPPONENTS   = 5;    // proposed: the user and five
inline constexpr int TOUR_SPREAD      = 150;  // around the user's rating, from -150 to +150
// The engines' games among themselves: 1 minute + 1 second (point 24), four at most at once, one thread each, within
// the core budget: a round of 12 players has five of them, ready well before a game of the user's at 15 + 10.
inline const GameClock TOUR_ENGINE_CLOCK{60, 1};
inline constexpr int TOUR_PARALLEL = 4;

// ---------------------------------------------------------------------------
// The field

// An engine of the library with UCI_Elo, as the field may take it: its name and range.
struct FieldEngine {
    std::string name;
    int min = 0, max = 0;
};
// The opponents proposed around `rating` (point 23): `count` strengths spread from rating - TOUR_SPREAD to rating +
// TOUR_SPREAD, given in turn to an engine set by its Elo (the engines taken in turn, one twice at two strengths when
// there are fewer than the places; its Elo rounded to 50 and kept in its range) and, with `maia` (Maia-3 in the
// profile, #252), to Maia-3 at that strength (rounded to 50, from 600 to 2600; each rating once). The weakest first.
// Fewer when neither can fill a place.
[[nodiscard]] std::vector<TourPlayer> proposeField(int rating, std::span<const FieldEngine> engines, bool maia,
                                                   int count = TOUR_OPPONENTS);

// "Tournament of December": the month of `when` (seconds since the epoch, local time), in the interface's language.
[[nodiscard]] std::string proposedTourName(int64_t when);

// The Swiss's rounds: proposed (5 for 6 players: the players less one, three at least), and the most (the players less
// one, as many as players when they are odd, so that no two meet twice).
[[nodiscard]] int proposedSwissRounds(int players);
[[nodiscard]] int maxSwissRounds(int players);
// The rounds a tournament has: a round robin's (the players less one, as many as players when they are odd), twice for
// a double one, a Swiss's own.
[[nodiscard]] int plannedRounds(const PlayTournament& t);
// The user's games in it.
[[nodiscard]] int userGames(const PlayTournament& t);

// ---------------------------------------------------------------------------
// The pairings

// A round robin's games: FIDE's Berger tables, the players numbered as listed, colours balanced (each has White at most
// one game more than Black); a double one's second cycle the same rounds with colours reversed. With an odd number,
// each player rests once a cycle, without a point. Each pairing is one game.
[[nodiscard]] std::vector<TourGame> roundRobinGames(int players, bool twice);
// The colours of a Swiss round's pairs (tour::swissPairing() gives them the higher placed first): both preferences
// granted when they differ; the stronger otherwise (a player with more Whites than Blacks wants Black, and the
// reverse; equal counts, the colour other than their last); the higher placed's when they are as strong; in the first
// round, the higher placed has White on the first board, then the boards alternate. `games` the tournament's games so
// far.
[[nodiscard]] std::vector<TourGame> swissColours(const std::vector<std::pair<int, int>>& pairs, int round,
                                                 const std::vector<TourGame>& games);
// The pairings made at the start: a round robin's every round, a Swiss's first (the players seeded by their declared
// strength, the user by their rating). Chess960 (`rng` draws a round's start when none is chosen): each round's start.
void pairStart(PlayTournament& t, std::mt19937& rng);
// A Swiss's next round, once every game of the last one is over: paired, true; false when there is none to pair (the
// last one goes on, or the rounds are all paired). A bye with an odd number of players, worth one point, to the
// lowest placed player without one so far.
bool pairNext(PlayTournament& t, std::mt19937& rng);

// ---------------------------------------------------------------------------
// Where it stands

// The round the tournament is at: that of the user's next game (a game of theirs not played, a bye aside); in a Swiss
// whose next round is not paired yet, that round; past the last once the user has no game left (or gave it up).
[[nodiscard]] int currentRound(const PlayTournament& t);
// The user's next game, by index: the first of theirs not played (byes aside); none when they have none paired.
[[nodiscard]] std::optional<std::size_t> nextUserGame(const PlayTournament& t);
// Whether a game's result is shown: its round has started (currentRound() or before).
[[nodiscard]] bool shownGame(const PlayTournament& t, const TourGame& game);
// Over: every round paired and every game played, or given up.
[[nodiscard]] bool tourOver(const PlayTournament& t);
// The engines' games that may be played now, by index, the earliest round first: those not played between two
// opponents of the user's, of the rounds up to the one after currentRound() (the next one played ahead); all of them
// once the user has no game left. None once it is over or given up.
[[nodiscard]] std::vector<std::size_t> engineGamesDue(const PlayTournament& t);

// The standings of the games shown, by the Engines space's table (tour::computeTable()): points, then
// Sonneborn-Berger (a Swiss: Buchholz first), then the points among those tied, then wins; a Swiss's bye one point.
// The rows' ids are the players' indices, their names playerText().
[[nodiscard]] tour::Table tourTable(const PlayTournament& t);
// The place of player `p` in it, from 1.
[[nodiscard]] int placeOf(const tour::Table& table, int p);

// A game's result from the point of view of player `p`: "1", "½", "0"; "" while not played.
[[nodiscard]] std::string resultFor(const TourGame& game, int p);
// A result as the rounds' lines write it: "1-0", "0-1", "½-½".
[[nodiscard]] std::string resultText(const std::string& result);
// An ordinal of a round, as the crosstable marks the user's game to play: "1st", "2nd", "3rd", "4th".
[[nodiscard]] std::string roundOrdinal(int round);

// What round `round` waits for, the user's game aside, as the tournament's card says it: "the two other games of the
// round are finished (0-1, ½-½)", "one of the round's other games is being played, one waits for a free core";
// `playing` says whether a game is being played now. Empty when the round has no other game.
[[nodiscard]] std::string roundWaitText(const PlayTournament& t, int round,
                                        const std::function<bool(std::size_t)>& playing);

// ---------------------------------------------------------------------------
// The user's games

// The settings the Play page starts the user's game `game` with: the Play page's own (`play`) for what the tournament
// leaves to it (its aids: takebacks, hints, the warning, the remarks, pondering), the tournament's for the rest (the
// opponent and its strength, the user's colour, the time control, the rules and their start, the count); the engine's
// own openings, no goal, no handicap, from the start position.
[[nodiscard]] PlaySettings tourPlaySettings(const PlayTournament& t, const TourGame& game, const PlaySettings& play);
// Whether the user's game `game` counts for their rating, by the Play page's rule (whyNotCounted()), "Count your
// games" ticked or not; Maia-3's model that would play, when known (`maia_model`, #253).
[[nodiscard]] NotCounted tourCountWhy(const PlayTournament& t, const TourGame& game,
                                      const std::string& maia_model = {});
// Its opponent, and whether the user has White.
[[nodiscard]] int opponentOf(const TourGame& game, int you);

// The tags of a game of the tournament: Event its name, Round its round, WhiteElo and BlackElo the declared strengths
// (the user's rating before the game, `you_rating`, when there is one; none at full strength). Replaced when there.
void setTourTags(ReplayGame& game, const PlayTournament& t, const TourGame& g, std::optional<int> you_rating);

// A game's result recorded: its result, how it ended, where it was saved; a Swiss's next round paired when the round
// is over (`rng` its Chess960 start), the tournament ended with its last game. Nothing for a game without a result
// ("*": played again).
void recordTourGame(PlayTournament& t, std::size_t game, const std::string& result, const std::string& reason,
                    bool fault, int64_t now, std::mt19937& rng);

// Giving it up (R5): the user's games paired and not played, lost (the opponents win them unplayed); the engines'
// games not played yet are not played; the tournament ends there. The preview says it before.
struct GiveUpPreview {
    std::vector<std::size_t> lost;      // the user's games, by index
    std::vector<std::size_t> unplayed;  // the engines' games left unplayed
    int unpaired = 0;                   // a Swiss's rounds not paired, which are not played
    tour::Table after;                  // the standings then
};
[[nodiscard]] GiveUpPreview giveUpPreview(const PlayTournament& t);
void giveUp(PlayTournament& t, int64_t now);

// ---------------------------------------------------------------------------
// Its file

// <play>/tournaments, each tournament a file of its own (<id>.json), written whole and atomically (writeJson()); a
// version before #219 does not look there.
[[nodiscard]] std::filesystem::path tournamentsFolder(const std::filesystem::path& play);
bool writePlayTournament(const std::filesystem::path& play, const PlayTournament& t, std::string* error = nullptr);
struct TournamentsRead {
    std::vector<PlayTournament> tournaments;  // the oldest first
    // The files that could not be read (cut short, written by hand, of a version to come), set aside as
    // <file>.unreadable so that the Play page never stumbles on them again: what they are now.
    std::vector<std::filesystem::path> set_aside;
};
[[nodiscard]] TournamentsRead readPlayTournaments(const std::filesystem::path& play);
// A new tournament's id, from the time: tournament-20261209-143005, a number after it when taken.
[[nodiscard]] std::string newTournamentId(const std::filesystem::path& play, int64_t now);

// ---------------------------------------------------------------------------
// The engines' games among themselves (point 24)

// Played in the background by the Play page's game loop (BoardMatch), each on a thread of its own and its engines
// with one thread, counted in the core budget as the Board's games are (CoreClaim); Maia-3 computed as the Play page's
// human-like opponent is. A game ends with its result, or lost by the engine that crashed, would not start or
// stopped answering (said in its reason); its PGN tags those of setTourTags(). Stopped (RookStudio closing, a game on
// Lichess), a game is played again from its start later: nothing of it is kept.
class TourEngines {
   public:
    // A player as a game needs it: an engine's entry (its strength applied, one thread), or a computed player.
    struct Seat {
        EngineEntry entry;
        std::function<std::optional<BoardMatchSetup::InProcessMove>(const chess::Board&, std::span<const chess::Move>)>
            computed;
        std::string error;  // why it cannot play (no longer in the library, its network missing)
    };
    using Resolve = std::function<Seat(const PlayTournament&, const TourPlayer&)>;

    struct Finished {
        std::string tournament;
        std::size_t game = 0;
        ReplayGame pgn;  // as played, its tags set; no moves when a player could not start
        std::string result, reason;
        bool fault = false;
        std::string error;  // a game that could not start for something else than an engine: why (it is not counted)
    };

    TourEngines() = default;
    ~TourEngines() { stopAll(); }
    TourEngines(const TourEngines&)            = delete;
    TourEngines& operator=(const TourEngines&) = delete;

    // The games that ended since the last poll; then, unless `hold` (a game on Lichess: those being played are
    // stopped, none started), the games due (engineGamesDue()) started, the earliest first, while `free` threads of
    // the core budget are left and fewer than TOUR_PARALLEL are played.
    std::vector<Finished> poll(const std::vector<PlayTournament>& tournaments, const Resolve& resolve, int free,
                               bool hold);
    // Those of a tournament stopped (given up), or all (RookStudio closing).
    void stop(const std::string& tournament);
    void stopAll();
    [[nodiscard]] bool playing(const std::string& tournament, std::size_t game) const;
    [[nodiscard]] int playingCount(const std::string& tournament = {}) const;
    // The games due that wait for a free core of the budget, at the last poll.
    [[nodiscard]] int waitingCount(const std::string& tournament = {}) const;
    // Stopped by a game on Lichess at the last poll.
    [[nodiscard]] bool held() const noexcept { return held_; }

   private:
    struct Running {
        std::string tournament;
        std::size_t game = 0;
        TourGame paired;
        std::unique_ptr<BoardMatch> match;
        uint64_t version = 0;
        BoardMatch::State state;
        ReplayGame tagged;  // its tags, set once at the start
    };
    std::vector<Running> running_;
    std::vector<std::pair<std::string, int>> waiting_;  // by tournament
    bool held_ = false;
};

// The setup of an engines' game: its players' seats, its start (its rules, Chess960's start of its round), the clock
// TOUR_ENGINE_CLOCK for both, no user.
[[nodiscard]] BoardMatchSetup tourEngineSetup(const PlayTournament& t, const TourGame& game,
                                              const TourEngines::Seat& white, const TourEngines::Seat& black);
// An engine's entry as such a game plays it: its strength (UCI_Elo, or full), one thread (its Threads option when it
// has one), a hash of 64 MB at most.
[[nodiscard]] EngineEntry tourEngineEntry(EngineEntry engine, const TourPlayer& player);

}  // namespace fcg
