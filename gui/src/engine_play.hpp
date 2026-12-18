#pragma once

// Playing against an engine of the library (#83, mockup M12, board 4), without ImGui: the Play page's choice (the
// opponent, its strength, its openings, the user's colour and clock, a handicap), what a game takes of it, and what
// the profile keeps of the games played: play.json (the choice), play/games.jsonl (a line a game) and
// play/current.json (the game being played, resumed at the next launch when RookStudio closed during it).
//
// The engine's style is its openings (M12, board 9, point 6), never its own settings: the moves of the user's
// databases, of a player's games, the answers the user's repertoire prepared, or a book of the library, then the
// engine at the strength chosen.

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <chess.hpp>
#include <json.hpp>
#include <study/variant.hpp>
#include <tour/book_learning.hpp>
#include <types/score.hpp>

#include "board_game.hpp"
#include "engine_remarks.hpp"
#include "model.hpp"
#include "position_goal.hpp"
#include "tactics_left.hpp"

namespace fcg::study {
// The rules of a game against an engine as play.json keeps them (#215): Fairy-Stockfish's names of the variants, and
// "chess960"; a name it does not know reads as chess.
NLOHMANN_JSON_SERIALIZE_ENUM(Variant, {{Variant::Standard, "chess"},
                                       {Variant::Chess960, "chess960"},
                                       {Variant::ThreeCheck, "3check"},
                                       {Variant::KingOfTheHill, "kingofthehill"},
                                       {Variant::RacingKings, "racingkings"},
                                       {Variant::Horde, "horde"},
                                       {Variant::Antichess, "antichess"},
                                       {Variant::Atomic, "atomic"},
                                       {Variant::Crazyhouse, "crazyhouse"}})
}  // namespace fcg::study

namespace fcg {

// What the engine gives at the start: nothing, its f-pawn, its b-knight, its a-rook or its queen.
enum class Handicap { None, Pawn, Knight, Rook, Queen };
NLOHMANN_JSON_SERIALIZE_ENUM(Handicap, {{Handicap::None, "none"},
                                        {Handicap::Pawn, "pawn"},
                                        {Handicap::Knight, "knight"},
                                        {Handicap::Rook, "rook"},
                                        {Handicap::Queen, "queen"}})

// Where the engine's openings come from before its own moves.
enum class Openings { Own, Databases, Repertoire, Player, Book };
NLOHMANN_JSON_SERIALIZE_ENUM(Openings, {{Openings::Own, "own"},
                                        {Openings::Databases, "databases"},
                                        {Openings::Repertoire, "repertoire"},
                                        {Openings::Player, "player"},
                                        {Openings::Book, "book"}})

// The opponent's way of playing (#129, mockup M28, point 1): an engine at the strength chosen, as before; like a
// human, Maia-3 at a rating (#252, maia_play.hpp); an engine at full strength playing for practical chances
// (practical_chances.hpp); an engine at the strength chosen that now and then leaves the user a tactic to find (#216,
// tactics_left.hpp).
enum class PlayWay { Engine, Human, Practical, Tactics };
NLOHMANN_JSON_SERIALIZE_ENUM(PlayWay, {{PlayWay::Engine, "engine"},
                                       {PlayWay::Human, "human"},
                                       {PlayWay::Practical, "practical"},
                                       {PlayWay::Tactics, "tactics"}})

// A way of playing as the opponent's card offers it, its chip and the text under the chips (N_(): translated where
// they are drawn).
struct PlayWayInfo {
    PlayWay way;
    const char* label;
    const char* text;
};
// The ways of playing, in the order of their chips.
[[nodiscard]] std::span<const PlayWayInfo> playWays();
[[nodiscard]] const PlayWayInfo& playWayInfo(PlayWay way);

enum class StrengthMode { Auto, Elo, Level, Depth, Nodes, Time, Library };
NLOHMANN_JSON_SERIALIZE_ENUM(StrengthMode, {{StrengthMode::Auto, "auto"},
                                            {StrengthMode::Elo, "elo"},
                                            {StrengthMode::Level, "level"},
                                            {StrengthMode::Depth, "depth"},
                                            {StrengthMode::Nodes, "nodes"},
                                            {StrengthMode::Time, "time"},
                                            {StrengthMode::Library, "library"}})

// The Play page's choice, kept in play.json.
struct PlaySettings {
    std::string engine;         // a library engine, by name
    int elo           = 1500;   // the Elo aimed at, for an engine with UCI_Elo
    int nodes         = 1000;   // the nodes a move, for an engine without it
    bool full         = false;  // at its full strength
    StrengthMode method = StrengthMode::Auto;
    int depth           = 6;
    int move_ms         = 1000;
    int level           = 0;
    std::string level_engine, level_option;  // a value belongs to one option on one engine
    Openings openings = Openings::Own;
    std::string database;      // Openings::Databases: the database's folder; empty, every database with a tree
    std::string repertoire;    // Openings::Repertoire: its name
    std::string player;        // Openings::Player: the folder of the player's database ("Lichess · name")
    std::string book;          // Openings::Book: the library book's file
    bool vary  = true;         // at random among the moves played often enough, else the most played
    int colour = 0;            // the user's: 0 White, 1 Black, 2 at random
    GameClock clock{900, 10};  // the user's, and the engine's too with same_clock
    bool same_clock = true;
    GameClock engine_clock{900, 10};
    bool from_board   = false;  // from the Board page's position, else the start position
    Handicap handicap = Handicap::None;
    bool takebacks    = true;   // taking a move back allowed (counted)
    bool hints        = false;  // HINTS a game: the ladder of hints opened at HINTS positions at most (#209)
    // A warning before a losing move (#209): the analysis engine weighs the moves while the user thinks, a move losing
    // 2 pawns or more, or the expected result, held before the engine sees it. Never on Lichess (fair play).
    bool warn = false;
    std::string games_folder;  // the database the games go into ("My games against engines"), made at the first
    int part = 0;  // the page's part shown last: 0 against an engine, 1 on Lichess (#84), 2 a tournament (#219)
    // A position played out with a goal (#208): none for a game as before; with one, each of the user's moves graded
    // against the engine's best, the goal followed over `goal_moves` of them (0: to the end; Win always to the end).
    PlayGoal goal  = PlayGoal::None;
    int goal_moves = GOAL_MOVES;
    // The time control (#218, mockup M28, points 18 to 20): with the same for both at a fixed time a move, the user N
    // seconds a move too, else without a clock; the one set with "Other…", shown first among the chips (one at most).
    bool fixed_too = false;
    std::vector<GameClock> other;
    // The engine thinking on the user's time (#218, point 22): off by default.
    bool ponder = false;
    // The opponent's way of playing (#129): an engine as before, or like a human, Maia-3 at the rating `band` (#252:
    // 600 to 2600 by 50; 0: none chosen yet, the one proposed from the user's ratings, proposedMaiaRating()). The key
    // keeps its name from Maia 1's rating bands (1100 to 1900), which read as the same ratings.
    PlayWay way = PlayWay::Engine;
    int band    = 0;
    // Leaving the user tactics (#216, points 12 and 13): the kind of the winning move, medium proposed; at most one a
    // game, or whenever it can (one every TACTICS_GAP moves at most).
    TacticKind tactics_kind = TacticKind::Medium;
    bool tactics_often      = false;
    // The user's rating against engines (#217, points 15 and 17): "Count this game", ticked by default (it applies when
    // the game can count, play_rating.hpp); "At your level", the engine's Elo following that rating (`elo` kept in
    // step with it; a Maia band follows it as `band` 0 does).
    bool count    = true;
    bool at_level = false;
    // The opponent's remarks during the game (#220, point 25; engine_remarks.hpp): off by default; locked in a counted
    // game, never on Lichess.
    bool remarks = false;
    // The rules (#215, mockup M28, points 8 and 11; play_rules.hpp): chess, Chess960 or one of Lichess's seven
    // variants, chess for a file written before; Chess960's start by its number (0 to 959), -1 one at random; a pawn
    // game of "From" (pawnGames(), by its id; empty for none), chess's rules, `from_board` then false.
    study::Variant rules = study::Variant::Standard;
    int chess960_number  = -1;
    std::string pawn_game;
    // The opponent last chosen for a variant (#215): apart from `engine`, chess's, which a variant's choice leaves as
    // it was; empty, the library's first engine that plays the variant.
    std::string variant_engine;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PlaySettings, engine, elo, nodes, full, openings, database, repertoire,
                                                player, book, vary, colour, clock, same_clock, engine_clock, from_board,
                                                handicap, takebacks, hints, warn, games_folder, part, goal, goal_moves,
                                                fixed_too, other, ponder, way, band, tactics_kind, tactics_often, count,
                                                at_level, remarks, rules, chess960_number, pawn_game, variant_engine,
                                                method, depth, move_ms, level, level_engine, level_option)

// The time controls the Play page offers as chips (#218): 3 + 2, 5 + 3, 15 + 10, 90 + 30, 40 moves in 90 min then
// 30 min + 30 s, 10 s a move.
[[nodiscard]] const std::vector<GameClock>& clockPresets();
// A time control as its chip and the game's card say it: "15 + 10", "40 moves in 90 min, then 30 min + 30 s",
// "10 s a move", "15 min · delay 5 s", "no clock".
[[nodiscard]] std::string timeControlText(const GameClock& clock);
// The time control of the game's card and its end: a clock as before as before ("15+10"), the others as their chip.
[[nodiscard]] std::string playClockText(const GameClock& clock);
// White's and Black's time controls of a game, the user White or not: theirs, and the engine's (the same with
// same_clock); the same at a fixed time a move, the user without a clock unless fixed_too.
[[nodiscard]] std::array<GameClock, 2> playClocks(const PlaySettings& settings, bool white);
// The line under the board during a game with periods or a delay (#218), for a side that made `made` moves, its next
// move numbered `move`: "Period 1: 40 moves in 1 h 30 · move 12, 29 moves to go · then 30 min + 30 s a move"; empty
// for a clock as before, a fixed time a move, or none.
[[nodiscard]] std::string periodLine(const GameClock& clock, int made, int move);

inline constexpr int HINTS              = 3;  // positions a game where the ladder of hints opens, when allowed
inline constexpr uint64_t OPENING_LEAST = 5;  // a database's move played fewer times is left to the engine

[[nodiscard]] PlaySettings readPlaySettings(const std::filesystem::path& profile);
bool writePlaySettings(const std::filesystem::path& profile, const PlaySettings& settings);

// The UCI_Elo an engine accepts, from its options as the library read them; none without UCI_Elo.
struct EloRange {
    int min = 0, max = 0;
};
[[nodiscard]] std::optional<EloRange> eloRange(const EngineEntry& engine);

// The nodes a move the strength of an engine without UCI_Elo is chosen among: 1 to a million, by half decades.
[[nodiscard]] std::span<const int> nodeSteps();

struct LevelOption {
    std::string name;
    int min, max, value;
};
[[nodiscard]] std::optional<LevelOption> levelOption(const EngineEntry& engine, const UciOptionInfo& option);
[[nodiscard]] std::optional<LevelOption> strengthOption(const EngineEntry& engine);
[[nodiscard]] bool supportsNodes(const EngineEntry& engine);
[[nodiscard]] bool supportsDepth(const EngineEntry& engine);
[[nodiscard]] StrengthMode strengthMode(const PlaySettings& settings, const EngineEntry& engine);
[[nodiscard]] bool timedStrength(const PlaySettings& settings);

// What the engine is told of the strength chosen. A human-like opponent (#129) is Maia-3's rating instead (#252; a band
// of Maia 1 before it), and the model that plays; an engine playing for practical chances (#129) is at its full
// strength, `practical`.
struct Strength {
    int elo        = 0;
    uint64_t nodes = 0;
    int maia       = 0;  // the rating Maia plays at, 0 for an engine
    bool practical = false;
    std::string maia_model{};  // Maia-3's model that plays ("5M", "23M"); empty for Maia 1 (a game before #252)
    int depth   = 0;
    int move_ms = 0;
    std::string option{};
    int level    = 0;
    bool library = false;
    [[nodiscard]] bool full() const noexcept {
        return elo <= 0 && nodes == 0 && maia <= 0 && !depth && !move_ms && option.empty() && !library;
    }
    bool operator==(const Strength&) const = default;
};
[[nodiscard]] Strength strengthFor(const PlaySettings& settings, const EngineEntry& engine);
// Set only the game's copy. Library mode keeps even the engine's own UCI_LimitStrength.
void applyStrength(EngineEntry& engine, const Strength& strength);
// "Elo 1,800", "1,000 nodes a move", "full strength", "like a player of 1500", "full strength, for practical chances".
[[nodiscard]] std::string strengthText(const Strength& strength);
// As the game's Strength tag writes it: "UCI_Elo 1800", "nodes 1000", "full", "Maia-3 5M 1500" (#252: the model that
// played; "Maia 1500" was Maia 1's), "full, practical chances" (the way of playing said there, #129); the record's key
// for a level too.
[[nodiscard]] std::string strengthTag(const Strength& strength);
// The human-like opponent's name in its games (#252): "Maia-3 1500" (Maia 1's were "Maia 1500").
[[nodiscard]] std::string maiaName(int rating);
// A level's key in the record, the tally's: the Strength tag, Maia-3's model left out (its games at a rating counted
// together, whichever model played them).
[[nodiscard]] std::string levelKey(std::string_view strength_tag);

// `fen` with the man `handicap` names taken from `side`: its f-pawn (f2 or f7), its b-knight (b1 or b8), its a-rook
// (a1 or a8, castling on that side gone) or its queen (d1 or d8, else the only one it has). None when that man is not
// there, for Handicap::None, or for Chess960 (its castling rights name files).
[[nodiscard]] std::optional<std::string> handicapFen(const std::string& fen, Handicap handicap, chess::Color side,
                                                     bool chess960 = false);
// "a pawn (f)", "a knight (b)", "a rook (a)", "the queen", "nothing", in the interface's language.
[[nodiscard]] const char* handicapName(Handicap handicap);
// As the game's Handicap tag writes it: "pawn f7", "knight b1", "rook a8", "queen d1"; empty for none.
[[nodiscard]] std::string handicapTag(const std::string& fen, Handicap handicap, chess::Color side);

// A move the engine's openings give a position, with how often their source played it.
struct OpeningChoice {
    chess::Move move;
    uint64_t weight = 1;
    bool main       = false;  // the source's own first choice (a book's main move, a repertoire's first line)
};

// Of the choices played `least` times or more, the engine's move: the main one, else the most played; varying, one of
// them at random, as often as their source played them. None when no choice is played that often: the engine plays.
[[nodiscard]] std::optional<chess::Move> pickOpening(std::vector<OpeningChoice> choices, bool vary, uint64_t least,
                                                     std::mt19937& rng);

// The engine's openings as a game's thread asks them (BoardMatchSetup::book): the source's choices for a position,
// then pickOpening(). Used from one thread at a time.
class OpeningBook {
   public:
    using Source = std::function<std::vector<OpeningChoice>(const chess::Board&)>;
    OpeningBook(Source source, bool vary, uint64_t least, uint32_t seed)
        : source_(std::move(source)), vary_(vary), least_(least), rng_(seed) {}

    // The engine's move in UCI, none out of its openings.
    [[nodiscard]] std::optional<std::string> move(const chess::Board& board);

   private:
    Source source_;
    bool vary_      = true;
    uint64_t least_ = 1;
    std::mt19937 rng_;
};

// What the engine's book played in a game against it, for the book that learns (#181, tour/book_learning.hpp): its
// moves up to `last_book`, the ply of the last move its openings gave (each one before it came from them too: once out
// of them the engine plays on), and the game's result for its side. None for a game without a result, or without a
// move from the book.
[[nodiscard]] std::optional<tour::BookGame> bookGameOf(const ReplayGame& game, bool engine_white, int last_book,
                                                       bool chess960);

// A game against an engine leaving the user tactics (#216), as its line of play/games.jsonl says it: the kind and
// frequency chosen, the tactics left and those found. Not counted for the rating (#217 reads `on`).
struct TacticsRecord {
    bool on         = false;
    TacticKind kind = TacticKind::Medium;
    bool often      = false;
    int left = 0, found = 0;
    bool operator==(const TacticsRecord&) const = default;
};

// A game counted for the user's rating against engines (#217, point 16), as its line of play/games.jsonl says it: the
// opponent's declared strength (the UCI_Elo set, or the Maia band), the user's rating before and after it and its
// deviation after, the time control (both sides had it), and the game's number in the database it went into (-1 when
// none). The rating is what these lines give: recomputed from the first one's start, the opponents and the results
// (play_rating.hpp), the figures kept beside them for the history.
struct RatedRecord {
    bool on       = false;
    int opponent  = 0;
    double before = 0, after = 0, deviation = 0;
    GameClock clock;
    int64_t game                              = -1;
    bool operator==(const RatedRecord&) const = default;
};

// A game played against an engine, as play/games.jsonl keeps it: a line a game.
struct PlayedGame {
    int64_t at = 0;  // when it ended, seconds since the epoch
    std::string engine;
    std::string strength;  // strengthTag()
    std::string model;     // Maia-3's model that played (#252): "5M"; empty for any other opponent, Maia 1 too
    std::string openings;  // as its Openings tag
    bool white = true;     // the user's colour
    std::string result;    // "1-0", "0-1", "1/2-1/2", "*" for a game stopped
    std::string termination;
    int plies     = 0;
    int takebacks = 0;
    int hints     = 0;
    int warnings  = 0;      // losing moves held by the warning (#209): its result counted apart, as with aids
    bool aids     = false;  // shown during the game: its result is not counted
    std::string handicap;   // its Handicap tag
    std::string key;        // reviewKey(): the exercises of its mistakes found by it
    std::string final_fen;  // where it ended
    std::string database;   // where it was saved; empty when it was not
    GoalRecord goal;        // a position played with a goal (#208): its goal, result, accuracy and grades
    TacticsRecord tactics;  // against an engine leaving tactics (#216)
    RatedRecord rated;      // counted for the user's rating against engines (#217)
    // One of Lichess's variants (#215): its Variant tag's name ("Three-check"); empty for chess and Chess960. Written
    // only for such a game.
    std::string variant;
};
// Its line as before #209, `warnings` added only when there were some, the goal's fields only for a game with a goal
// (#208), the tactics' only for a game against an engine leaving them (#216), the rating's only for a game counted
// (#217), the model only for a game against Maia-3 (#252) (appendPlayedGame()); a line written before them reads as
// it did, never counted.
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PlayedGame, at, engine, strength, openings, white, result, termination,
                                                plies, takebacks, hints, aids, handicap, key, final_fen, database)

void appendPlayedGame(const std::filesystem::path& folder, const PlayedGame& game);
[[nodiscard]] std::vector<PlayedGame> readPlayedGames(const std::filesystem::path& folder);

// 1 the user won, 0 drew, -1 lost; none for a game without a result.
[[nodiscard]] std::optional<int> userScore(const PlayedGame& game);

// The user's games against an engine at a level: those with a result, without aids nor warnings counted, those with
// aids apart, those with warnings apart too (#209), the positions played with a goal apart too (#208, whatever their
// result: they start from a position chosen, and may stop with the goal), the games against it leaving tactics apart
// too (#216, with a result: it erred on purpose), the tactics they left and those found; the last one lost.
struct PlayTally {
    int games = 0, won = 0, drawn = 0, lost = 0;
    int with_aids = 0;
    int with_warnings = 0;
    int with_goal = 0, goals_reached = 0;
    int with_tactics = 0, tactics_left = 0, tactics_found = 0;
    std::optional<PlayedGame> last_lost;
};
// A variant's games (#215) are tallied by their variant: `variant` its Variant tag's name, empty for chess's.
[[nodiscard]] PlayTally playTally(const std::vector<PlayedGame>& games, const std::string& engine,
                                  const std::string& strength, const std::string& variant = {});

// The move number of the position `plies` plies after `start_fen` (empty: the start position): its full-move number
// (the FEN's last field of digits, three-check's "+1+0" left aside) and side to move counted. A game from a position at
// move 3 ends "at move 3", not "at move 1".
[[nodiscard]] int fullMoveAt(std::string_view start_fen, int plies);

// Where a game ended, as one says it: "the opening", "the middlegame", "a rook endgame"…, from its last position and
// its length.
[[nodiscard]] std::string endingOf(const std::string& fen, int plies);

// The game being played, kept in play/current.json at each move: RookStudio closed during it, it is resumed at the
// next launch.
struct KeptGame {
    PlaySettings settings;  // as the game was started (its colour drawn when at random)
    std::string engine;
    Strength strength;
    std::string openings_tag;
    std::string openings_text;  // as the game said it, in the interface's language
    bool white    = true;       // the user's colour
    bool chess960 = false;
    // One of Lichess's variants (#215): its moves (UCI, drops "N@d4") and its start kept apart in current.json
    // ("variant_moves", "variant_start_fen"), "start_fen" left empty there, so that a program that knows no variant
    // reads no game in it rather than a chess game, and leaves the file for this one.
    study::Variant variant = study::Variant::Standard;
    std::string start_fen;
    std::vector<std::pair<std::string, std::string>> headers;
    std::vector<std::string> moves;                     // UCI
    std::vector<int64_t> times;                         // what each took, ms
    std::vector<std::array<int64_t, 2>> clocks_before;  // White's and Black's clocks before each move
    std::array<int64_t, 2> clock_ms{};                  // now, White's and Black's
    std::array<GameClock, 2> clocks;                    // White's and Black's time control
    int takebacks  = 0;
    int hints_used = 0;
    int warnings   = 0;        // losing moves held (#209)
    std::vector<int> despite;  // the plies of the moves played despite a warning
    bool aids      = false;
    int last_book  = -1;  // the ply of the engine's last move from its openings
    bool book_out  = false;
    // A position played with a goal (#208): the goal followed (its kind and span in `settings`), the user's moves
    // graded so far, the card of the day's review it plays again (its position's key; empty for none).
    GoalTrack goal;
    std::vector<GradedMove> graded;
    std::string card;
    // The pause (#218): the game closed during one comes back paused; the pauses so far (its Pauses tag).
    bool paused = false;
    int pauses  = 0;
    // A game counted for the user's rating (#217, point 15): its aids locked (countGame(), play_rating.hpp), its board
    // hidden during a pause; resumed, it is still counted.
    bool counted = false;
    // Against an engine leaving tactics (#216): those it left so far (the way and its chips in `settings`).
    std::vector<TacticLeft> tactics;
    // The opponent's remarks (#220): those said so far, its mood, its sentences' seed (`settings.remarks` says whether
    // it makes them; turned on or off during the game, from the next move).
    RemarkState remarks;
    // A game of a tournament of the user's own (#219, play_tournament.hpp): the tournament's id and name (the game's
    // Event), the game's index among its games and its round; empty for a game of the Play page. Written only for such
    // a game: a program before it resumes the game as a game of the Play page.
    std::string tournament;
    std::string tournament_name;
    int tournament_game  = -1;
    int tournament_round = 0;
};
// Whether the board is hidden: a counted game paused, as a game adjourned under seal (#218, point 21).
[[nodiscard]] bool pauseHidesBoard(const KeptGame& game, bool paused);
bool writeKeptGame(const std::filesystem::path& folder, const KeptGame& game);
[[nodiscard]] std::optional<KeptGame> readKeptGame(const std::filesystem::path& folder);
void removeKeptGame(const std::filesystem::path& folder);
// The kept game's moves as a game: none when one of them cannot be played (a file changed by hand).
[[nodiscard]] std::optional<ReplayGame> keptReplay(const KeptGame& game);

}  // namespace fcg
