#pragma once

// A game annotated with the earlier games of its line (#188, mockup M24, board "References", point 12). The game's
// main line is walked from its first position to its novelty, each position's earlier games read in the databases
// chosen (their opening trees; past a tree, the games followed move by move, or a position search) and, when asked, in
// another source asked position by position (Lichess's masters). What it finds is written into the game:
//
// - its departures: where earlier games played another move more often than the game's, the strongest of the games
//   that played another one (the players' mean rating, then the newest), when stronger than the game: its next moves
//   as a short variation ending with its players, year and result; at the novelty, the newest game that had reached
//   the position, "the last game known here";
// - or the games it followed: where the strongest game that had followed the line so far left it, its name in a
//   comment ("so far: Kovacs – Ibarra, 2022, 1-0"), the next strongest taken up to the novelty;
// - the novelty marked N ($146): the first move no earlier game had played (as the review's theory, theory.hpp), when
//   no earlier game reached the position after it by other moves;
// - a first comment that says how far theory went (the caller's words).
//
// Earlier: played before the game's date, compared on what both dates tell (the same year without its month is not
// known to be earlier); a game without a date takes every game, and a game without one counts as earlier. The game
// itself and its copies never count: its own record, a single game of its year that played its novelty (theoryOf's
// rule), and, for a game without a date, a game of the same players and length.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <study/game.hpp>
#include <study/store.hpp>

#include "references.hpp"

namespace fcg::commentary {

enum class EarlierMode : uint8_t {
    Departures,  // the strongest game's other move, as a short variation (the mockup's proposal)
    Followed,    // the strongest game that followed the line, said where it stops following
};

// A game another source tells of, position by position (Lichess's masters' explorer).
struct OuterGame {
    std::string id;
    std::string white, black;
    int year = 0, month = 0;  // 0 when not known
    int rating  = 0;          // the players' mean
    char result = '*';        // '1', '0', '=' or '*'
    std::string uci;          // the move it played from the position asked
};
struct OuterAnswer {
    std::vector<std::pair<std::string, uint64_t>> moves;  // each move (UCI) and how many games played it
    uint64_t games = 0;                                   // every game of the position
    std::vector<OuterGame> games_listed;                  // the strongest of them
};
struct OuterSource {
    std::string name;
    // What it knows of a position (FEN): none when it did not answer, which ends its part of the walk.
    std::function<std::optional<OuterAnswer>(const std::string& fen)> at;
    // A game's moves from the position (FEN), UCI, `plies` at most: empty when it did not give them.
    std::function<std::vector<std::string>(const OuterGame& game, const std::string& fen, std::size_t plies)> moves;
};

struct EarlierOptions {
    EarlierMode mode    = EarlierMode::Departures;
    uint32_t book_games = 5;   // a move this many earlier games played is theory
    std::size_t plies   = 6;   // a reference's moves, at most
    uint32_t date       = 0;   // the game's (study::packDate()); 0: every game is earlier
    int rating          = 0;   // the game's players' mean rating; 0: any earlier game is stronger
    std::string white, black;  // the game's players, to tell its copies when it has no date
    // The game's own records in the databases (their place in `bases`, the id): never counted.
    std::vector<std::pair<std::size_t, study::GameId>> itself;
    // A position more than this share of the games at the first position reach (1/10th), or more than LISTED_GAMES,
    // is too common for a reference: early in the opening the strongest game plays another opening. 0: no share.
    uint32_t common_share    = 10;
    bool confirm             = true;  // a novelty's next position searched for in every game (one search a database)
    const OuterSource* outer = nullptr;
    const std::atomic<bool>* cancel = nullptr;
    std::atomic<uint64_t>* walked   = nullptr;  // the positions looked at so far
    std::atomic<uint64_t>* asked    = nullptr;  // the outer source's requests so far
};

// An earlier game, as it is written.
struct EarlierGame {
    std::optional<std::size_t> base;  // its database, by its place in the list; none: the outer source's
    study::GameId id = 0;
    std::string outer_id;
    std::string white, black;                       // as the notation names them: the surnames of the database's names
    std::string row_white, row_black, date, round;  // as its database writes them: a link finds it again
    int year     = 0;
    int rating   = 0;
    char result  = '*';
    uint32_t ply = 0;               // where it reached the position: its link opens there
    std::vector<std::string> sans;  // a reference's moves from the position (English SAN), cut
};

// What is written at a move.
struct EarlierNote {
    enum class Kind : uint8_t {
        Departure,  // a variation instead of the main line's move `ply` (from 0)
        LastKnown,  // the same at the novelty: the last game known there
        SoFar,      // a comment after the main line's first `ply` moves: the game followed so far
    };
    Kind kind       = Kind::Departure;
    std::size_t ply = 0;
    EarlierGame game;
};

struct EarlierFindings {
    bool reached           = false;      // an earlier game reached the game's first position
    std::size_t book_plies = 0;          // the main line's first plies are theory
    uint64_t book_games    = 0;          // the earlier games that played the last of them
    uint64_t theory_games  = 0;          // the options' book_games: what theory took here
    std::optional<std::size_t> novelty;  // the ply of the first move no earlier game had played
    bool to_end         = false;         // earlier games reached the game's last position
    uint64_t at_end     = 0;             // how many
    std::size_t skipped = 0;             // positions too common for a reference
    std::vector<EarlierNote> notes;      // in the order of the moves
    std::size_t walked      = 0;         // positions looked at
    std::size_t asked       = 0;         // the outer source's requests
    bool outer_failed       = false;     // it stopped answering: from `outer_until` on, the databases alone
    std::size_t outer_until = 0;
    bool cancelled          = false;
};

// Walks `game` (its main line) through `bases` (and options.outer). Throws what the databases throw (StoreError).
[[nodiscard]] EarlierFindings findEarlierGames(const ReplayGame& game, bool chess960,
                                               std::span<const ReferenceBase> bases, const EarlierOptions& options);

// "Sorel – Vidal, 2019, ½-½": the year left out when not known, the result for an unfinished game.
[[nodiscard]] std::string earlierLabel(const EarlierGame& game);
// The main line's move `ply` numbered, in English SAN: "11.Bh3", "10…Kb8".
[[nodiscard]] std::string numberedMove(const ReplayGame& game, bool chess960, std::size_t ply);

// The words written, in the user's language: fmt patterns, "{}" where the game's label goes.
struct EarlierWords {
    std::string head;                                         // the first comment, ready; empty: none
    std::string so_far     = "so far: {}";                    // Followed
    std::string last_known = "{}: the last game known here";  // LastKnown
    std::string language;                                     // the interface's ISO 639 code (#190)
    std::vector<std::string> bases;                           // the databases' names, for the links (#185)
};

struct EarlierWritten {
    int references = 0;      // variations
    int comments   = 0;      // "so far" comments
    int already    = 0;      // notes the game had already
    bool novelty   = false;  // N written (false when the move had it already)
    bool head      = false;
    std::vector<bool> written;  // by note
    [[nodiscard]] bool any() const noexcept { return references + comments > 0 || novelty || head; }
};

// Writes what was found into `tree`: the variations after the game's own at each move, a reference whose first move
// a variation there plays already left out; the comments after what the moves say, in the interface's language where
// languages are marked (#190), plain otherwise; a link to each game of a database (#185); N once.
EarlierWritten writeEarlierGames(GameTree& tree, bool chess960, const EarlierFindings& findings,
                                 const EarlierWords& words);

}  // namespace fcg::commentary
