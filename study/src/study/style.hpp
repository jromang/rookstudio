#pragma once

// A player's style (#174, mockup M32, Style): statistics of their games beside the average of the games of the
// databases their dossier reads, without an engine. Each trait is a share of their games (decisive games, short
// castling) or a mean (their games' length, their sacrifices); the average is that of a sample of the databases' games
// at the clock (correspondence games left out, the player's own too), weighed by the speeds and colours of theirs: a
// blitz game of theirs is compared with blitz games, their figures with White with White's. A difference stands out
// when it is larger than its 95 % margin: a test of proportions for a share (the binomial's normal approximation), a
// t-interval for a mean; under 30 games, nothing is compared. A score (theirs in the endgames, in a theme) is compared
// with their own score in their other games instead, at the same speeds and colours: against the databases' average a
// strong player's scores all stand out, which says their strength, not their style. Then their score by their
// opponents' strength against the score FIDE's table expects from the rating difference, their opponents and events,
// and the breadth of their repertoire against players of the same databases with as many games.
//
// The rules reuse what the program already finds: the sacrifices of the Striking column (striking.hpp, without an
// engine), the themes of the games (themes.hpp: the gambits, opposite castling, the kinds of endgames, the score by
// theme), the phases of Lichess (an endgame: six pieces or fewer besides the kings and pawns, as the reviews divide a
// game), the databases' opening trees (tree.hpp) and Lichess's named openings (opening_names.hpp).

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "background.hpp"
#include "dossier.hpp"
#include "opening_names.hpp"
#include "store.hpp"
#include "themes.hpp"

namespace fcg::study {

class Tree;

// The numbers of the rules, said at the cursor and in the guide.
namespace style_rule {
inline constexpr uint32_t SHORT_DRAW_MOVES = 25;  // a draw in fewer than 25 moves
inline constexpr uint32_t SHORT_LOSS_MOVES = 30;  // a loss in fewer than 30 moves
inline constexpr uint32_t QUEENS_PLY  = 48;  // the queens off the board before move 25: by its first ply's position
inline constexpr uint32_t KING_PLY    = 40;  // at move 20: the position after 40 plies (the structures' move 20)
inline constexpr int ENDGAME_PIECES   = 6;   // an endgame: six pieces or fewer besides the kings and pawns
inline constexpr uint64_t KNOWN_GAMES = 5;   // out of the known games: fewer than five others reach the position
inline constexpr uint32_t COMPARED    = 30;  // under 30 games, nothing compared
inline constexpr uint32_t SAMPLE_PER_SPEED = 5000;     // the sample's games of each speed, at most
inline constexpr uint64_t SAMPLE_LOOKED    = 3000000;  // the databases' games looked at for it, at most
inline constexpr uint32_t REPERTOIRE_GAMES = 100;      // the breadth of a repertoire: measured on the last 100 games
inline constexpr double REPERTOIRE_SHARE   = 0.8;      // the openings of 80 % of them
inline constexpr uint32_t PEERS            = 60;       // the players it is compared with, at most
inline constexpr uint32_t MIN_PEERS        = 10;       // fewer: not compared
inline constexpr int BAND_STEP             = 100;      // the opponents' bands: 100 and 200 points from their rating
}  // namespace style_rule

// ---------------------------------------------------------------------------------------------------------------------
// A game as the style reads it

struct StyleSide {
    uint8_t castled    = 0;      // its first castling: 0 none, 1 short, 2 long
    bool king_centre   = false;  // at move 20: never castled, its king on the d- or e-file
    uint8_t sacrifices = 0;      // the sacrifices the Striking column finds (strikingCandidates(), not combinations)
};

struct StyleGame {
    uint32_t plies  = 0;
    char result     = '*';
    bool move_20    = false;           // it reached move 20 (the position after 40 plies)
    bool queens_off = false;           // no queen on the board by the start of move 25
    bool endgame    = false;           // an endgame reached
    std::array<StyleSide, 2> sides{};  // White's, Black's
    GameThemes themes;                 // #162's
    // The ply whose move left the known games (fewer than KNOWN_GAMES others of its database reach the position after
    // it); its plies, or the tree's, when it never did; -1 when not known (no opening tree).
    int known = -1;

    [[nodiscard]] uint32_t moves() const noexcept { return (plies + 1) / 2; }
};

// A game's style: none for a game from a set-up position, of Chess960 or of a variant, without moves, or that cannot be
// read. `tree`: its database's opening tree (none: the known games not measured).
[[nodiscard]] std::optional<StyleGame> styleOf(const Snapshot& snapshot, GameId id, const Tree* tree = nullptr);

// ---------------------------------------------------------------------------------------------------------------------
// The traits

enum class StyleTrait : uint8_t {
    Decisive,          // results and length: decisive games
    ShortDraws,        //   drawn in fewer than 25 moves
    Length,            //   their length, in moves (a mean)
    EndgameWins,       //   of their wins, those that reached an endgame
    Sacrifices,        // the risk: their sacrifices a game (a mean)
    Gambits,           //   with White, a gambit of theirs
    OppositeCastling,  //   kings castled on opposite wings, the queens on
    ShortLosses,       //   lost in fewer than 30 moves
    QueensOff,         // exchanges and the king: the queens off before move 25
    ShortCastling,     //   castled short
    LongCastling,      //   castled long
    KingCentre,        //   their king in the centre at move 20
    Endgames,          // the endgames: reached
    EndgameScore,      //   their score in them (a mean)
    RookEndgames,      //   of them, rook endgames
    MinorEndgames,     //   minor-piece endgames
    PawnEndgames,      //   pawn endgames
    KnownUntil,        // the repertoire: the move their games leave the known games at (a mean)
};
inline constexpr std::size_t STYLE_TRAITS = 18;
// The figures: the traits, then their score in each theme (a mean), in the themes' order.
inline constexpr std::size_t STYLE_FIGURES = STYLE_TRAITS + THEME_COUNT;
[[nodiscard]] constexpr std::size_t themeFigure(Theme theme) noexcept {
    return STYLE_TRAITS + static_cast<std::size_t>(theme);
}

// A figure is a mean (else a share, 0 or 1 a game).
[[nodiscard]] bool styleMean(std::size_t figure) noexcept;
// A figure is their score (in the endgames, in a theme): compared with their own score in their other games. Not a
// winning sacrifice's, 100 % by its rule (the side that gave won the game), compared with the databases' as before.
[[nodiscard]] bool styleScore(std::size_t figure) noexcept;
// What a game gives a figure from a side's point of view (WHITE_SIDE, BLACK_SIDE): none when it does not count there.
[[nodiscard]] std::optional<double> styleValue(std::size_t figure, const StyleGame& game, int side) noexcept;

// ---------------------------------------------------------------------------------------------------------------------
// The tests

// A difference against what it is compared with, and its 95 % margin.
struct StyleTest {
    double base   = 0;
    double margin = 0;
    bool apart    = false;  // larger than the margin
};

// Student's t at 97.5 % for `df` degrees of freedom (the normal's 1.96 beyond a thousand).
[[nodiscard]] double tQuantile975(double df) noexcept;
// A share of `n` games against `base`: the test of proportions, the share's variance under the base
// (`null_variance`: p(1 − p) a game, a mixture's mean of them) and the base's own (`base_variance`, of its estimate).
[[nodiscard]] StyleTest shareTest(double share, double n, double base, double null_variance,
                                  double base_variance = 0) noexcept;
// A mean of `n` games (their variance `variance`, n − 1 its divisor) against `base`: the t-interval of the difference.
[[nodiscard]] StyleTest meanTest(double mean, double variance, double n, double base,
                                 double base_variance = 0) noexcept;

// ---------------------------------------------------------------------------------------------------------------------
// The sample of the databases' games

// A game of the databases, as the average reads it.
struct StyleSampled {
    uint32_t source = 0;            // in the snapshots given
    uint32_t white = 0, black = 0;  // the players' name ids
    Speed speed = Speed::Classical;
    StyleGame style;
};

struct StyleSample {
    std::vector<StyleSampled> games;
    uint64_t looked = 0;  // the databases' games looked at
    uint64_t total  = 0;  // the databases' games
    // By snapshot: its players' games with White and with Black (2 × name id, + 1 for Black), the deleted ones left
    // out: the players with as many games as the subject, whose repertoires theirs is compared with.
    std::vector<std::vector<uint32_t>> by_name;
};

// The sample of the games of `snapshots` (a null one left out), `trees` beside them (each its own, or null): their
// games looked at in an order of their own, always the same, until each speed has SAMPLE_PER_SPEED or SAMPLE_LOOKED
// were looked at; the correspondence games, games from a set-up position, of a variant and without moves left out.
// `cancel` stops it within a moment (what it found then is not the whole).
[[nodiscard]] StyleSample styleSample(std::span<const std::shared_ptr<const Snapshot>> snapshots,
                                      std::span<const Tree* const> trees, JobProgress& progress,
                                      const std::atomic<bool>& cancel, int threads = 0);

// ---------------------------------------------------------------------------------------------------------------------
// The style

// A figure of theirs, and the average beside it.
struct StyleFigure {
    uint32_t games = 0;  // theirs it counts
    double value   = 0;  // a share 0 to 1, or a mean
    // The average of the sample's games for the same speeds and colours (none: no game of theirs there); and the test
    // with 30 games or more.
    std::optional<double> base;
    std::optional<StyleTest> test;
    std::vector<uint32_t> shown;  // the games that show it (in Dossier::games)
    // A score (styleScore(), #174, decided on 2026-12-14): their score in their other games with a result (`own_games`
    // of them), weighed by the speeds and colours of the games it counts as the average is; `test` is then against it,
    // from 30 games counted and 30 others (the t-interval of the difference, each group with its own variance, draws as
    // halves), `base` the databases' average, said for information.
    std::optional<double> own;
    uint32_t own_games = 0;
};

// Their score against opponents of a band of the rating difference (the opponent's less theirs): from `low` to `high`
// (INT32_MIN, INT32_MAX: open), their games with both ratings and a result.
struct StyleBand {
    int low = 0, high = 0;
    DossierScore score;
    double points   = 0;            // their mean, 0 to 1
    double expected = 0;            // FIDE's table's mean
    std::optional<StyleTest> test;  // the difference against 0, from 30 games
    std::vector<uint32_t> games;
};

// An opponent, or an event (its editions: the name as written less its years).
struct StyleNamed {
    std::string name;
    DossierScore score;
    uint32_t times = 0;  // an event's editions (its years)
    std::vector<uint32_t> games;
};

// The breadth of their repertoire with a colour: the openings (ECO codes, as the dossier names them) that 80 % of
// their last REPERTOIRE_GAMES games with that colour reach, against the same count of players of the same databases
// with as many games (the t prediction interval of one player).
struct StyleRepertoire {
    uint32_t games    = 0;
    uint32_t openings = 0;
    uint32_t peers    = 0;
    std::optional<double> base;
    std::optional<StyleTest> test;
    std::vector<uint32_t> shown;
};

struct DossierStyle {
    uint32_t games  = 0;  // theirs compared: of the databases, at the clock, from the start, with moves
    uint64_t sample = 0;  // the sample's games, theirs left out
    // Their score over those games with a result, 0 to 1 (none without one), said beside their score in the endgames
    // and by theme, which are compared with their score in their other games (StyleFigure::own).
    std::optional<double> score;
    std::array<StyleFigure, STYLE_FIGURES> figures{};
    std::array<StyleRepertoire, 2> repertoire{};  // White, Black
    StyleFigure new_lines;  // the lines (named openings, by colour) first played in the last twelve months
    std::array<StyleBand, 5> bands{};
    std::optional<StyleBand> stronger, weaker;  // 100 points or more above them, below them
    std::vector<StyleNamed> opponents;          // the most met first, eight at most
    std::vector<StyleNamed> events;             // the most played first, eight at most
    uint32_t event_count = 0;                   // their events (each edition)
    bool known_measured  = false;               // an opening tree told where their games leave the known games
    bool cancelled       = false;
    double seconds       = 0;
    std::shared_ptr<const StyleSample>
        sample_used;  // the sample, kept by the caller for the next one of these databases
};

struct StyleAsk {
    std::shared_ptr<const Dossier> dossier;
    std::vector<const Tree*> trees;  // by the dossier's sources, null: none
    // The sample of these databases made before (styleSample() of the dossier's sources' snapshots), else made here.
    std::shared_ptr<const StyleSample> sample;
    const OpeningNames* openings = nullptr;
    uint32_t today               = 0;  // packDate()
    int threads                  = 0;
};

// Their style from their dossier's games of the databases (the online ones left out), in the background.
[[nodiscard]] DossierStyle dossierStyle(const StyleAsk& ask, JobProgress& progress, const std::atomic<bool>& cancel);

// The themes the "By theme" card shows: those of their games, those whose score stands apart from their score in their
// other games first (#174), then the most met, STYLE_THEMES_SHOWN at most.
inline constexpr std::size_t STYLE_THEMES_SHOWN = 5;
[[nodiscard]] std::vector<Theme> styleThemes(const DossierStyle& style);

// The name of an event without its years ("Autumn Open 2024" → "Autumn Open"): its editions together.
[[nodiscard]] std::string eventFamily(std::string_view event);

}  // namespace fcg::study
