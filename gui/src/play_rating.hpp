#pragma once

// A rating of the user's own from their games against engines (#217, mockup M28, Rating and Main; points 15 to 17),
// without ImGui: what counts (the one place of the rule), the aids a counted game locks, the rating (Glicko-2 as the
// puzzles', computed from the counted games' lines of play/games.jsonl), "At your level", the history's figures, the
// tags of a counted game.
//
// The scales differ: an engine set to 1500 is not a player of 1500 (its authors' scale, measured against other
// engines). Maia-3's rating is a Lichess one, and measured against engines it does not play at the rating it is given:
// its games do not count until its strength on that scale is measured (#253). The rating reads "against engines", apart
// from Lichess's and the puzzles', on this computer only; nothing is sent.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <study/glicko2.hpp>

#include "engine_play.hpp"

namespace fcg {

// ---------------------------------------------------------------------------
// What counts (point 15)

// Why a game does not count; None when it does. The order is the one the rule checks in.
enum class NotCounted {
    None,
    Unchecked,     // "Count this game" unticked
    Variant,       // one of Lichess's variants (#215): the rating is chess's
    FullStrength,  // an engine at full strength: its strength is not known on the user's scale
    Nodes,         // an engine set by nodes a move: the same
    Practical,     // for practical chances: at full strength
    Tactics,       // leaving tactics: it errs on purpose
    Human,         // Maia-3 (#252): not at its rating against engines, until its strength is measured (#253)
    Goal,          // a position played with a goal
    Handicap,      // a man given
    Position,      // not from the initial position (Chess960 included)
    NoClock,       // a side without a clock
    Unequal,       // the two time controls differ
    Short,         // under COUNT_LEAST_S a player, by clockEstimateS()
    Unfinished,    // stopped, or ended otherwise than by the rules, a resignation, a draw agreed or the clock
};

// What the rule reads of a game: before it (the Play page's choice, or the game about to start) and at its end.
struct CountFacts {
    PlayWay way = PlayWay::Engine;
    Strength strength;                // the opponent's: an Elo set, Maia's rating, nodes, full strength
    std::array<GameClock, 2> clocks;  // White's and Black's
    std::string start_fen;            // before a handicap takes its man
    bool chess960     = false;
    PlayGoal goal     = PlayGoal::None;
    Handicap handicap = Handicap::None;
    study::Variant variant = study::Variant::Standard;  // one of Lichess's (#215); Chess960 is `chess960`
};
[[nodiscard]] CountFacts countFacts(const KeptGame& kept);
// The Play page's choice: its way, the strength `strength` it gives, its clocks, its start (`start_fen`: the start
// position, or the Board's), its goal and handicap, its rules (#215).
[[nodiscard]] CountFacts countFacts(const PlaySettings& settings, const Strength& strength,
                                    const std::string& start_fen, bool chess960);

// Whether a game can count (the end aside): a declared strength (an engine's UCI_Elo), not at full strength nor by
// nodes, neither for practical chances nor leaving tactics, nor Maia-3 (`way` Human or Maia's rating, Maia 1's of a
// game kept from before #252 too: not until its strength is measured, #253); no goal, no handicap; from the initial
// position; the same time control for both, a clock each, COUNT_LEAST_S a player at least. The one place of the rule:
// the variants (#215) first, the rating being chess's; Chess960 is not from the initial position.
[[nodiscard]] NotCounted whyNotCounted(const CountFacts& facts);

// The least time a player, and how a time control is measured: the time it gives a player for a game of
// ESTIMATE_MOVES moves, as Lichess estimates one (base + 40 × increment): each period's time as it comes and its
// seconds a move (an increment, or a delay, which spares as much), the last period repeated when it counts moves; a
// fixed time a move, 40 times that time; without a clock, 0.
inline constexpr double COUNT_LEAST_S = 180;
inline constexpr int ESTIMATE_MOVES   = 40;
[[nodiscard]] double clockEstimateS(const GameClock& clock);

// Whether the end of a game counts: a result by the rules (mate, stalemate, insufficient material, the 50-move rule,
// a threefold repetition), `you` resigning, a draw agreed, a loss on time of either side. Not a game stopped (no
// result), nor one that ended otherwise (the engine stopped, an illegal move, a game too long). `you` and `engine`
// are the names its moves' loop gave the sides.
[[nodiscard]] bool countedEnd(const ReplayGame& game, bool chess960, const std::string& you, const std::string& engine);

// The game about to start: counted when "Count this game" is ticked (`ticked`) and the rule allows it, its aids then
// locked (no takeback, no hint, no warning, no remarks from the opponent: its settings say so, which the game and its
// tags follow). Returns why it is not counted, None when it is.
NotCounted countGame(KeptGame& kept, bool ticked);

// The aids a counted game locks, as the functions the interface calls ask: taking a move back, a hint, the warning
// before a losing move, "Show them" (the analysis, the tree, the tables and the assistant, hidden until the end), and
// the opponent's remarks (#220 reads it).
enum class PlayAid { Takeback, Hint, Warning, ShowAids, Remarks };
// Why that aid is refused in this game, said plainly; empty when the count does not lock it.
[[nodiscard]] std::string aidLocked(const KeptGame& game, PlayAid aid);

// The Play page's words beside the checkbox: why the game does not count ("Not counted: at full strength, its strength
// is not known on your scale."), or what the opponent counts for ("Gaia counts for 1540, the Elo it is set to
// (UCI_Elo)."): `strength` is the engine's UCI_Elo, `engine` its name. Maia-3 (`way` Human) counts for nothing for
// now (#253, the alternative of mockup M31's point 6): its reason in place of what it would count for.
// Unticked with the opponent's remarks asked for (`remarks`, #220), that they are an aid.
[[nodiscard]] std::string countText(NotCounted why, PlayWay way, int strength, const std::string& engine,
                                    bool remarks = false);
// What those words say more when hovered: for Maia-3 (#253), the measure in one sentence and what counts instead;
// empty for the others, whose words say it all.
[[nodiscard]] std::string countTip(NotCounted why);

// A game kept in play/current.json, read again: counted when it began, it stays counted while the rule still allows
// it. One the rule no longer allows (#253: begun counted against Maia 1 by a version before, resumed against Maia-3) is
// no longer counted, and its aids, which the count had locked, are the Play page's (`page`): takebacks, hints, the
// warning, the remarks. Returns whether it changed.
bool recountKeptGame(KeptGame& kept, const PlaySettings& page);

// ---------------------------------------------------------------------------
// The rating (point 16)

// Glicko-2 as the puzzles' (study/glicko2.hpp), each counted game a rating period of its own. The start: the linked
// Lichess account's rapid rating, else 1500, with a new player's deviation and volatility. The opponent counts for its
// declared strength with OPPONENT_DEVIATION: as sure as a settled player's rating (Lichess keeps none below 45), so
// that a game weighs nearly in full (g = 0.99), without pretending the declared strength is exact on the user's scale.
inline constexpr double START_DEVIATION    = study::glicko2::MAX_DEVIATION;
inline constexpr double START_VOLATILITY   = 0.06;
inline constexpr double OPPONENT_DEVIATION = 50;
// Home's card shows from that many counted games; the change is said over that many days.
inline constexpr int HOME_RATED_GAMES = 5;
inline constexpr int RATING_DAYS      = 30;

[[nodiscard]] study::glicko2::Rating startingEngineRating(std::optional<int> lichess_rapid);

// A counted game in the rating's history.
struct RatedGame {
    std::size_t line = 0;  // its line among those read
    int64_t at       = 0;
    std::string engine;   // the opponent's name ("Gaia 4.5.1"; "Maia 1500", Maia 1's, counted before #252 and kept)
    int opponent = 0;     // its declared strength
    bool white   = true;  // the user's colour
    int score    = 0;     // 1 won, 0 drawn, -1 lost
    GameClock clock;
    double before = 0, after = 0, deviation = 0;  // recomputed
    std::string database, key;                    // where it was saved, and its reviewKey()
    int64_t game = -1;                            // its number there
};

struct EngineRating {
    study::glicko2::Rating glicko;  // now; a new player's at 1500 before any counted game
    std::vector<RatedGame> games;   // in the order they ended
    int won = 0, drawn = 0, lost = 0;
    [[nodiscard]] bool rated() const noexcept { return !games.empty(); }
};

// The rating the lines give: from the first counted line's rating before it (its start), each counted game rated
// against its opponent's declared strength and its result, in their order. The figures a line keeps of its rating are
// not read back: a line left out (damaged) changes the rating after it, never stops it. Lines without a rating (before
// #217, or not counted) do not count, nor a counted one without a result.
[[nodiscard]] EngineRating engineRating(const std::vector<PlayedGame>& games);

// The record of a counted game that ended: the rating before it (the user's now, else the start), its opponent's
// declared strength, the user's score (1, 0, -1), the time control; the rating after it.
[[nodiscard]] RatedRecord rateCountedGame(const EngineRating& now, std::optional<int> lichess_rapid, int opponent,
                                          int score, const GameClock& clock);

// The change over the `days` days before `now` (seconds since the epoch): the rating now less the one before the
// first counted game of that time; none without a counted game then.
[[nodiscard]] std::optional<double> ratingChange(const EngineRating& rating, int64_t now, int days = RATING_DAYS);
// The first of the games of the last `days` days (0: all), as the history's chart and list show them.
[[nodiscard]] std::size_t firstShown(const EngineRating& rating, int64_t now, int days);

// Whether Home shows the card "Against engines": from HOME_RATED_GAMES counted games.
[[nodiscard]] bool homeShowsRating(const EngineRating& rating);

// A rating as the interface writes it, rounded: "1540".
[[nodiscard]] int shownRating(double rating);
// A change as it is said: "+14", "−11", "0".
[[nodiscard]] std::string ratingDelta(double delta);

// ---------------------------------------------------------------------------
// At your level (point 17)

// What "At your level" sets the opponent to: the user's rating against engines, else the start's (the Lichess rapid
// rating, else 1500), said so.
struct LevelRating {
    enum class From { Engines, Lichess, Default };
    int rating = 1500;
    From from  = From::Default;
};
[[nodiscard]] LevelRating levelRating(const EngineRating& rating, std::optional<int> lichess_rapid);
// An engine's UCI_Elo for that rating: within its range, said when it was clamped.
struct LevelElo {
    int elo      = 0;
    bool clamped = false;
};
[[nodiscard]] LevelElo levelElo(int rating, const EloRange& range);

// ---------------------------------------------------------------------------
// The saved game

// WhiteElo and BlackElo of a counted game: the user's rating before it, the opponent's declared strength.
void setRatedTags(ReplayGame& game, bool user_white, double before, int opponent);

}  // namespace fcg
