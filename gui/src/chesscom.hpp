#pragma once

// A chess.com player's games (#74, mockup M10; #239, mockup M37), from its public API without an account: the months
// they played, then each month's games, asked for one at a time and only when they changed (If-None-Match). A month
// comes as JSON, which tells each game's speed and rules beside its PGN: the games not wanted are left out and counted,
// chess.com's accuracies kept as tags. A followed player keeps the months already added, the newest asked for again
// when looked at (it may have grown).

#include <array>
#include <atomic>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <study/variant.hpp>

#include "net_failure.hpp"

namespace fcg::chesscom {

// The API's address: api.chess.com's, or a test's server (http://127.0.0.1:PORT).
void setServer(std::string base);

// A player's name as the API takes it: lower case, only letters, digits, '-' and '_'; empty when it holds anything
// else (nothing is asked then).
[[nodiscard]] std::string playerKey(std::string_view name);

// The list of the player's months, and one month's games (JSON).
[[nodiscard]] std::string archivesUrl(const std::string& player);
[[nodiscard]] std::string monthUrl(const std::string& player, const std::string& month);  // month: YYYY/MM

// The months the list names, the oldest first ("2026/10"); empty for a list it cannot read.
[[nodiscard]] std::vector<std::string> parseArchives(std::string_view json);

// The player's months, as the API lists them.
struct Months {
    std::vector<std::string> months;
    NetFailure failure;      // why there are none (#141); none and no failure: the player has no game
    bool unchanged = false;  // the list is the one `etag` came with: not sent again
    std::string etag;        // this answer's, to ask only for a change next time
};
// Asked of the API (politeRequest) and read. NotFound: no player of that name; else an outage, another status, the
// host's pause after a 429. Blocks: call it from a thread of its own; `cancel` ends the wait for the host's turn or
// pause, and the request (#148).
[[nodiscard]] Months fetchMonths(const std::string& player, const std::atomic<bool>* cancel = nullptr,
                                 const std::string& etag = {});
// Why the months could not be had, as the sheet says it.
[[nodiscard]] std::string monthsSaid(const NetFailure& failure);

// chess.com's speeds, in its order: bullet, blitz, rapid, daily (days a move).
inline constexpr std::array<std::string_view, 4> SPEEDS = {"bullet", "blitz", "rapid", "daily"};

// The games wanted.
struct Choice {
    std::array<bool, 4> speeds{true, true, true, true};  // as SPEEDS
    bool variants = true;                                // the variants RookStudio reads

    [[nodiscard]] bool any() const noexcept { return speeds[0] || speeds[1] || speeds[2] || speeds[3]; }
    // Whether it takes games `before` left out.
    [[nodiscard]] bool widens(const Choice& before) const noexcept;
    bool operator==(const Choice&) const = default;
};

// The games left out of a month.
struct LeftOut {
    std::array<uint64_t, 4> speeds{};  // of a speed not wanted, as SPEEDS
    uint64_t variants = 0;             // of a variant, none wanted
    uint64_t bughouse = 0;             // chess.com gives no moves of these
    uint64_t unread   = 0;             // of rules RookStudio does not know, or without moves
    [[nodiscard]] uint64_t total() const noexcept;
    LeftOut& operator+=(const LeftOut& other) noexcept;
    bool operator==(const LeftOut&) const = default;
};

// A month's games wanted, as PGN.
struct Month {
    std::string pgn;
    uint64_t games = 0;
    LeftOut left;                             // those that ended after `since`
    int64_t last                        = 0;  // when its latest game ended (seconds since the epoch), left out or not
    bool operator==(const Month&) const = default;
};
// Read from the API's JSON; none when it is not a month. Each game's PGN is chess.com's text, with its accuracies
// added when chess.com gives them (WhiteAccuracy, BlackAccuracy: chess.com's own, not the program's), and its Variant
// tag written as the program reads it when chess.com's is not.
[[nodiscard]] std::optional<Month> monthGames(std::string_view json, const Choice& choice, int64_t since = 0);

// A game's PGN as chess.com writes it, its Variant tag as the program reads it.
[[nodiscard]] std::string gamePgn(std::string_view text, study::Variant variant);

struct MonthAnswer {
    Month month;
    NetFailure failure;
    bool unchanged = false;  // the month is the one `etag` came with: not sent again
    std::string etag;
};
// A month asked of the API, as fetchMonths().
[[nodiscard]] MonthAnswer fetchMonth(const std::string& player, const std::string& month, const Choice& choice,
                                     int64_t since = 0, const std::string& etag = {},
                                     const std::atomic<bool>* cancel = nullptr);

// A followed player: the database their games go into, the months already added.
struct Followed {
    std::string name{};
    std::string database{};  // its folder
    std::set<std::string> months{};
    Choice choice{};          // the games wanted, of all these months
    std::string list_etag{};  // the list of months', once every month it named was added
    std::string etag{};       // the newest added month's
    int64_t seen   = 0;       // when the latest game seen ended: those left out are told once
    int64_t looked = 0;       // when everything was last up to date, seconds since the epoch
    // Whether its months count for these games into this database: else they are asked for again, all of them (a game
    // the database has already is not added twice).
    [[nodiscard]] bool holds(const Choice& wanted, std::string_view folder) const;
    // Nothing added yet, for these games into this database.
    void restart(const Choice& wanted, std::string folder);
    // `month` is in the database: its ETag, and when its latest game ended (0: not known, it had not changed).
    void add(const std::string& month, const std::string& month_etag, int64_t last);
    // What another look at the same player for the same games into the same database brought meanwhile.
    void merge(const Followed& other);
    bool operator==(const Followed&) const = default;
};
// The players followed, and the opponents whose last months were asked for before a game (#236): not followed, their
// months kept alike.
struct Players {
    std::vector<Followed> followed, prepared;
    bool operator==(const Players&) const = default;
};
[[nodiscard]] std::string toJson(const Players& players);
[[nodiscard]] Players fromJson(std::string_view text);

// The months to ask for: those not added yet, and the newest added again (its games may have grown since).
[[nodiscard]] std::vector<std::string> monthsToAsk(const std::vector<std::string>& listed,
                                                   const std::set<std::string>& added);

}  // namespace fcg::chesscom
