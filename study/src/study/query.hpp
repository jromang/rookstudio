#pragma once

// The game list's views: the games of a snapshot that pass a filter, in the order of one of its columns. A view is
// a list of game ids, so the list pages through it with no query per page. A filter reads each name once (folded:
// letter case and accents left out), then each game in a few operations on its columns, on several cores; a sort
// reads one column (names by their rank in alphabetical order) and sorts it by its bytes, stable.

#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "store.hpp"

namespace fcg::study {

// Interest: striking.hpp's interestOf(), from the headers (#170).
enum class SortBy : uint8_t {
    Number,
    White,
    Black,
    Event,
    Site,
    Round,
    Date,
    WhiteElo,
    BlackElo,
    Eco,
    Plies,
    Result,
    Interest
};

struct Filter {
    std::string words;       // each word in a player's name, the event or the site
    std::string white;       // words of White's name
    std::string black;       // of Black's
    std::string player;      // of either player's
    uint32_t date_from = 0;  // packDate(); 0: no bound. A date not known is outside a bounded range.
    uint32_t date_to   = 0;
    uint16_t elo_min   = 0;  // both players at least
    uint16_t eco_from  = 0;  // packEco(); 0: no bound
    uint16_t eco_to    = 0;
    char result        = 0;      // '1', '0', '=' or '*'; 0 for any
    bool annotated     = false;  // only games with comments, symbols or variations
    bool damaged       = false;  // only games a move of which could not be read (kept up to it), or found damaged since
    bool with_deleted  = false;  // the deleted games too
    // The headers beyond the list's (#167): words of the annotator's name and of the round, the game's length in plies
    // (0: no bound), the players' average rating at least (both known), and an upset: the lower-rated player won by
    // at least this many points.
    std::string annotator;
    std::string round;
    uint32_t plies_min   = 0;
    uint32_t plies_max   = 0;
    uint16_t elo_average = 0;
    uint16_t upset       = 0;
    // The games of one rules (#215): standard chess, Chess960 or one of Lichess's variants; none for any.
    std::optional<Variant> variant;
    // A theme (#162, themes.hpp): one the program found (a Theme's number; -1 none), the side that had it having won
    // (outcome 1) or lost (2), a theme of the game read for White; or one of the user's (its id; 0 none). The themes
    // the snapshot keeps: those of other rules read as none.
    int theme             = -1;
    uint8_t theme_outcome = 0;
    uint32_t own_theme    = 0;

    [[nodiscard]] bool empty() const noexcept;
};

struct View {
    std::shared_ptr<const Snapshot> snapshot;
    std::vector<GameId> ids;  // the games, in the view's order
};

// A text for matching: letters in lower case, the accented ones of Latin alphabets without their accents.
[[nodiscard]] std::string foldText(std::string_view text);

// The games of `snapshot` that pass `filter`, sorted by `sort` (Number: the database's order), on `threads` cores
// (0: the machine's). `cancel`, when given and set, stops it: the view is then empty.
[[nodiscard]] View makeView(const std::shared_ptr<const Snapshot>& snapshot, const Filter& filter, SortBy sort,
                            bool descending = false, int threads = 0, const std::atomic<bool>* cancel = nullptr);

}  // namespace fcg::study
