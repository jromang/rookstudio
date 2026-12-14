#pragma once

// "Plays like" (#175, decided point 15): a player's rating estimated from 20 of their games or more, with its margin,
// on a Lichess scale. The method was chosen by measurement before it was coded (docs/design/study.md, "'Plays like':
// the method measured (#175)", whose "What the program does" this follows): the rating at which Maia-3 (the 5M network,
// whatever network the Play page uses: the calibration is the 5M's) finds the player's moves most probable, then
// calibrated on Lichess games of known ratings. It needs no engine analysis.
//
// For each game, each move of the player with two legal moves or more: the natural log of the played move's share
// among the legal moves (a softmax of their logits), the player rated r and its opponent as in the game, the game's
// history given, added up for each r of the grid: seven numbers a game. For the player: the seven numbers summed over
// their games of one speed class, a natural cubic spline through them, its highest point every 5 points (the raw
// estimate), then the calibration of the class, rating = (raw − a) / b, and the margin 1.96 √(σp² + σg² / N).

#include <array>
#include <atomic>
#include <optional>
#include <span>
#include <string_view>

#include <chess.hpp>

#include "maia3.hpp"

namespace fcg::study {

namespace plays_like {
// The grid of ratings the player is read at (the study's: 600 to 3 000, every 400).
inline constexpr std::array<int, 7> GRID = {600, 1000, 1400, 1800, 2200, 2600, 3000};
inline constexpr int STEP                = 5;     // the spline's highest point looked for every 5 points
inline constexpr int MIN_GAMES           = 20;    // fewer: "too few games"
inline constexpr int MIN_PLIES           = 30;    // a game shorter is not read
inline constexpr int WIDER_UNDER         = 1200;  // an estimate under 1 200: the margin one and a half times as wide
inline constexpr double WIDER            = 1.5;

// A speed class's calibration and margin, as docs/design/study.md gives them ("What the program does"): the line a + b
// × the true rating fitted on the training players' raw estimates, the spread between players of one rating (σp) and
// of one game (σg), the ratings measured (an estimate beyond is said by that bound).
struct Calibration {
    double a = 0, b = 1;
    double sigma_p = 0, sigma_g = 0;
    int low = 0, high = 0;
};
inline constexpr Calibration BLITZ{534.5, 0.7428, 192, 225, 600, 2700};
inline constexpr Calibration SLOW{176.8, 0.9082, 112, 252, 700, 2500};  // rapid's and classical's players together
}  // namespace plays_like

// A game's speed class for "Plays like", from its TimeControl tag (base + 40 × increment, Lichess's rule): blitz from
// 179 to 478 s, on Lichess's blitz scale; slow from 479 s, and a game without a time control (over the board mostly),
// on Lichess's rapid scale; bullet and faster, and correspondence (days a move), not estimated. Without a time
// control, the event's words say blitz or bullet ("Blitz", "Bullet").
enum class PlaysLikeClass : uint8_t { None, Blitz, Slow };
[[nodiscard]] PlaysLikeClass playsLikeClass(std::string_view time_control, std::string_view event = {});
[[nodiscard]] const plays_like::Calibration& playsLikeCalibration(PlaysLikeClass speed);

// One side of one game read by Maia-3: the moves read (two legal moves or more) and their summed log shares at each
// rating of the grid.
struct PlaysLikeSums {
    int moves = 0;
    std::array<double, plays_like::GRID.size()> sums{};
};

// The side of a game from the start position (`moves` its moves) read by `net`, its opponent rated `opponent`; none
// when cancelled.
[[nodiscard]] std::optional<PlaysLikeSums> playsLikeSums(const Maia3Net& net, std::span<const chess::Move> moves,
                                                         bool white, int opponent,
                                                         const std::atomic<bool>* cancel = nullptr);

// The rating where the summed log shares (one a rating of the grid) are highest: a natural cubic spline through them
// (its second derivative zero at both ends), looked at every STEP points from the grid's first to its last, the
// lowest of equal highs.
[[nodiscard]] double playsLikeRaw(std::span<const double, plays_like::GRID.size()> sums);

// The margin at 95 % of an estimate made from `games` games: 1.96 √(σp² + σg² / N), one and a half times as wide under
// 1 200, rounded to ten.
[[nodiscard]] int playsLikeMargin(const plays_like::Calibration& calibration, int games, double rating);

struct PlaysLike {
    PlaysLikeClass speed = PlaysLikeClass::None;
    int games            = 0;
    int rating           = 0;  // rounded to ten
    int margin           = 0;  // rounded to ten
    // Beyond the ratings measured: +1 over the class's highest (`rating` is then that bound), −1 under its lowest.
    int beyond = 0;
};

// A player's estimate from the sums of their games of one class (summed over the games): none under MIN_GAMES games
// or for a class that is not estimated.
[[nodiscard]] std::optional<PlaysLike> playsLike(PlaysLikeClass speed,
                                                 std::span<const double, plays_like::GRID.size()> sums, int games);

}  // namespace fcg::study
