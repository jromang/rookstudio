#pragma once

// A database's names (#159, #165; mockup M18, board 3): its annotators, sources and teams, each with its games, and
// its players with their games, score, ratings, years and federation; listed in the background, the lists' tabs beside
// the games. And the headers of many games changed at once (board 2): each tag kept, set or cleared, the ratings filled
// from the database's table of names (the FIDE list it was matched with), what the tabs' merges and the tournaments'
// edits use too.

#include <atomic>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "background.hpp"
#include "store.hpp"

namespace fcg::study {

enum class NameKind : uint8_t { Annotator, Source, Team };

struct NameLine {
    std::string name;
    std::vector<GameId> games;  // sorted
    uint32_t last = 0;          // its latest game's date (packDate()), 0 when none is known
};

// The names of `kind` the games give (Annotator, Source, WhiteTeam and BlackTeam), the most games first; the deleted
// games left out. `progress` counts the games read; `cancel` gives what was read so far.
[[nodiscard]] std::vector<NameLine> listNames(const Snapshot& snapshot, NameKind kind, JobProgress& progress,
                                              const std::atomic<bool>& cancel);

struct PlayerLine {
    std::string name;      // as the database shows it (its table of names, else as written)
    uint32_t name_id = 0;  // one of its spellings
    uint64_t games   = 0;
    double points    = 0;  // a win 1, a draw ½, from the games with a result
    uint64_t scored  = 0;  // the games with a result
    uint16_t elo_min = 0, elo_max = 0;
    uint16_t first_year = 0, last_year = 0;
    std::string federation;   // from the table of names, when it knows the player
    std::vector<GameId> ids;  // its games, sorted
};
// The players, each player of the table of names once whatever their spellings, the most games first.
[[nodiscard]] std::vector<PlayerLine> listPlayers(const Snapshot& snapshot, JobProgress& progress,
                                                  const std::atomic<bool>& cancel);

// What becomes of the headers of many games.
struct HeaderEdit {
    enum class Mode : uint8_t { Keep, Set, Clear };
    struct Field {
        std::string tag;  // "Event", "Site", "Round", "Annotator", "Source", "WhiteTeam"…
        Mode mode = Mode::Keep;
        std::string value;  // Set's
    };
    std::vector<Field> fields;
    enum class Ratings : uint8_t { Keep, FromTable, Clear };
    Ratings ratings = Ratings::Keep;
    [[nodiscard]] bool empty() const;
};

// A player's standard rating at a date, from the table of names: the name's player, matched with FIDE's list of a month
// within a year of the game (packDate()); none otherwise.
using RatingAt = std::function<std::optional<int>(const std::string& name, uint32_t date)>;
[[nodiscard]] RatingAt ratingsOf(const Snapshot& snapshot);

// The edit applied to a game; true when it changed (its text kept in step).
bool applyHeaderEdit(ImportedGame& game, const HeaderEdit& edit, const RatingAt& rating);

// What an edit changes in a game, tag by tag: before and after (an empty value: none).
struct TagChange {
    std::string tag, before, after;
};
[[nodiscard]] std::vector<TagChange> headerChanges(const ImportedGame& before, const ImportedGame& after);

}  // namespace fcg::study
