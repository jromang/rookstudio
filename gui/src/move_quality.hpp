#pragma once

// The quality of the moves over many games (#175, mockup M32, Quality), without ImGui: each side of each analysed game
// read as the review reads it (review_stats.hpp: lichess's accuracy, the average loss, the agreement with the analysis,
// the judgements), then pooled over a player's games, with where their errors fall (by phase, sharp or calm position,
// against weaker or stronger players, when winning, equal or losing) and what they cost them (the points lost from
// winning positions); and "Plays like" (study/plays_like.hpp), from Maia-3's log shares of their moves kept beside the
// games' analyses. Read in three places: a tournament's crosstable, the report on a database or a filter, a player's
// dossier (view_move_quality.cpp).
//
// What is analysed already serves first: the reviews kept in the profile (analyses/<key>.json, the Board's, the
// queues', this analysis's: one store), then a game's own evaluations ([%eval], Lichess's analysis or a ChessBase
// PGN's), counted apart. Statistics, never a suspicion: the agreement with an engine is shown, never interpreted.

#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <study/background.hpp>
#include <study/plays_like.hpp>
#include <study/store.hpp>

#include "game_analysis.hpp"
#include "game_difficulty.hpp"
#include "pgn_store.hpp"

namespace fcg {

// The numbers of the rules, said at the cursor and in the guide.
namespace quality_rule {
inline constexpr double WINNING = 200;  // centipawns: winning from +2.00 for the mover before their move, losing −2.00
inline constexpr double EQUAL   = 50;   // equal: from −0.50 to +0.50
inline constexpr int STRONGER   = 100;  // an opponent 100 points or more above them, or below (#174's rule)
// A game's own evaluations stand for its analysis when they score 9 of its 10 moves at least; fewer, it is analysed.
inline constexpr double EVALS_SHARE       = 0.9;
inline constexpr std::size_t MOST_PLAYERS = 10;  // the report's table: its most present players
}  // namespace quality_rule

enum class QualitySource : uint8_t { None, Review, Evals };

// The accuracy of some moves over many games: each game's (lichess's, of its moves there) weighed by its moves.
struct QualityCell {
    double sum = 0;  // each game's accuracy times its moves there
    int moves  = 0;
    int games  = 0;
    void add(std::optional<double> accuracy, int moves);
    void add(const QualityCell& other);
    [[nodiscard]] std::optional<double> accuracy() const;
};

// One side of one analysed game.
struct QualitySide {
    QualitySource source = QualitySource::None;
    int moves            = 0;  // judged: out of the book, both positions analysed
    std::optional<double> accuracy;
    double loss  = 0;  // centipawns, summed over its moves
    int agree    = 0;  // its moves the analysis would also play, of those it gives a best move for
    int agree_of = 0;
    std::array<int, 3> judgements{};         // inaccuracies, mistakes, blunders
    std::array<QualityCell, 3> phase{};      // opening, middlegame, endgame
    std::array<QualityCell, 3> standing{};   // winning, equal, losing (the evaluation before the move)
    std::array<QualityCell, 2> sharpness{};  // sharp, calm (#202's difficulty), when the game's is known
    bool sharp_known = false;
    // A winning position (quality_rule::WINNING) before one of its moves: the move that lost the most from one (its
    // ply); -1 without one.
    int slip = -1;
};
// `white`'s side of `game` read from `review` (its positions, the first before the first move), `difficulty` the game's
// short pass when it is known (#202).
[[nodiscard]] QualitySide qualitySide(const ReplayGame& game, bool white, const GameReview& review,
                                      QualitySource source, const GameDifficulty* difficulty = nullptr);

// A game of a player, as their figures pool it.
struct QualityEntry {
    QualitySide side;
    uint32_t game = 0;             // its place among the games read
    std::optional<double> points;  // theirs: 1, ½, 0; none without a result
    int own = 0, opponent = 0;     // the ratings in the game, 0 when not known
};

struct QualityFigures {
    int games = 0, from_reviews = 0, from_evals = 0;
    int moves = 0;
    std::optional<double> accuracy;      // the mean of their games'
    std::optional<double> average_loss;  // a move, centipawns
    std::optional<double> agreement;     // 0 to 1, over the moves whose analysis gives a best move
    int agreement_moves = 0;
    std::optional<double> blunders;  // per 100 moves
    std::array<int, 3> judgements{};
    std::array<QualityCell, 3> phase{}, standing{};
    std::array<QualityCell, 2> sharpness{};
    int sharp_games = 0;           // their games whose difficulty is known
    QualityCell weaker, stronger;  // each game's accuracy, weighed by its moves
    // What their errors cost them: their games with a winning position they did not win.
    int winning = 0, drawn = 0, lost = 0;
    double points_lost = 0;
    std::vector<std::pair<uint32_t, int>> slipped;  // the game, the ply of the move that lost the most from one
};
[[nodiscard]] QualityFigures poolQuality(const std::vector<QualityEntry>& entries);

// ---------------------------------------------------------------------------------------------------------------------
// "Plays like": each side's sums kept beside the game's analyses (analyses/<key>.plays-like.json), the network that
// read them named, so that another network or another grid reads them again.

// The 5M's file in the profile (Maia-3's folder, the catalogue's file name), and how the sums kept name it.
inline constexpr const char* PLAYS_LIKE_FILE = "maia3-5m.pt";
[[nodiscard]] std::filesystem::path playsLikeNetworkFile(const std::filesystem::path& profile);
// "maia3-5m.pt 21012345": its name and bytes; empty when it is not in the profile.
[[nodiscard]] std::string playsLikeNetworkId(const std::filesystem::path& profile);

[[nodiscard]] std::optional<study::PlaysLikeSums> keptPlaysLike(const std::filesystem::path& analyses,
                                                                const std::string& key, const std::string& network,
                                                                bool white, int opponent);
bool keepPlaysLike(const std::filesystem::path& analyses, const std::string& key, const std::string& network,
                   bool white, int opponent, const study::PlaysLikeSums& sums);

// ---------------------------------------------------------------------------------------------------------------------
// A place's games read: what is analysed, the players' figures, what is left to do

inline constexpr uint32_t NO_SUBJECT = UINT32_MAX;

// A game of a place: its database (in QualityAsk::sources), its number there, the players of the place who play it.
struct QualityGameRef {
    uint32_t source  = 0;
    study::GameId id = 0;
    std::array<uint32_t, 2> subject{NO_SUBJECT, NO_SUBJECT};  // White's, Black's
};

struct QualityAsk {
    std::vector<std::shared_ptr<const study::Snapshot>> sources;
    std::vector<QualityGameRef> games;
    std::size_t subjects = 0;
    std::filesystem::path analyses;  // the profile's
    std::string network;             // playsLikeNetworkId(); empty: Maia-3's 5M is not in the profile
};

// A player's games of one speed class for "Plays like".
struct PlaysLikeTally {
    int games   = 0;  // read by the 5M: their sums known
    int waiting = 0;  // to read
    int unrated = 0;  // their opponent's rating not known: left out
    std::array<double, study::plays_like::GRID.size()> sums{};
    [[nodiscard]] std::optional<study::PlaysLike> estimate(study::PlaysLikeClass speed) const;
};

struct QualityPlayer {
    QualityFigures figures;
    int games = 0;                               // theirs among the place's games: finished, with moves
    std::array<PlaysLikeTally, 2> plays_like{};  // blitz, slow
    int too_fast = 0;                            // bullet, correspondence: no estimate
    int not_read = 0;                            // from a position of their own, another variant, shorter than 30 plies
};

// What the analysis has left to do with a game: the engine's analysis, Maia-3's reading of some sides.
struct QualityTodo {
    uint32_t game = 0;  // in QualityAsk::games
    std::string key;    // reviewKey()
    uint32_t plies = 0;
    bool review    = false;
    std::array<bool, 2> maia{};
    std::array<int, 2> opponent{};  // each side's opponent's rating, for Maia-3
};

struct QualityTable {
    std::vector<QualityPlayer> players;  // by subject
    int games         = 0;               // finished, with moves, chess's
    int reviewed      = 0;               // by an engine's review kept
    int from_evals    = 0;               // by their own evaluations
    int partial_evals = 0;               // with evaluations on some moves only: analysed by the engine
    int left_out      = 0;               // unfinished, without moves, a variant's
    std::vector<QualityTodo> todo;
    uint64_t plies_to_review = 0;  // of the games to analyse
    uint64_t plies_to_read   = 0;  // of the sides to read by Maia-3 (their games' plies, a half each)
    int sides_to_read        = 0;
    bool cancelled           = false;
};

// The games of a place read: each one's analysis (a review kept, else its own evaluations), the players' figures and
// "Plays like" tallies, what is left to do. In the background: `progress` counts the games read.
[[nodiscard]] QualityTable collectQuality(const QualityAsk& ask, study::JobProgress& progress,
                                          const std::atomic<bool>& cancel);

// The analysis of a game kept (the judging one, whole), else its own evaluations when they score enough of its moves.
// `partial` set when its evaluations score some moves only.
[[nodiscard]] std::optional<std::pair<GameReview, QualitySource>> qualityReview(const std::filesystem::path& analyses,
                                                                                const ReplayGame& game,
                                                                                bool* partial = nullptr);

}  // namespace fcg
