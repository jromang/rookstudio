#pragma once

// The user's daily games in progress on chess.com (#238, mockup M39), games by correspondence at days a move: one
// request of the public API per account gives them all, with their moves, whose turn it is and until when. The games
// played live there are not among them: the API does not tell of them. They are read, never played: the API takes no
// move. While they last they lock what chess.com's fair play policy forbids (view_fair_play.cpp), so the last list is
// kept in the profile and holds until chess.com answers again.

#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "lichess_playing.hpp"
#include "net_failure.hpp"

namespace fcg::chesscom {

// A game in progress, as the fair play's lock reads one: by correspondence always, its id its page's address.
struct DailyGame : lichess::PlayingGame {
    std::string account;        // the user's, whose game it is
    std::string pgn;            // its moves so far, its Variant tag as the program reads it
    int64_t move_by   = 0;      // when the side to move must have moved, seconds since the epoch; 0: they are away
    bool draw_offered = false;  // to the user
    bool operator==(const DailyGame&) const = default;

    [[nodiscard]] const std::string& page() const noexcept { return id; }
    [[nodiscard]] int64_t secondsLeft(int64_t now) const noexcept { return move_by > now ? move_by - now : 0; }
};

// An account's games in progress, as chess.com last gave them.
struct DailyGames {
    std::string account{};
    std::string etag{};
    int64_t read_at = 0;  // when chess.com answered last, seconds since the epoch; 0 never
    std::vector<DailyGame> games{};
    bool operator==(const DailyGames&) const = default;
};

[[nodiscard]] std::string dailyUrl(const std::string& player);
// Read from the API's JSON: `account`'s games of rules the program knows, those of others left out. None when it is
// no list of games.
[[nodiscard]] std::optional<std::vector<DailyGame>> parseDaily(std::string_view json, const std::string& account);

struct DailyAnswer {
    DailyGames games;  // as they were when chess.com did not answer
    NetFailure failure;
    std::vector<std::string> ended;  // the pages of those no longer in progress
};
// Asked of the API (politeRequest), nothing sent again when nothing changed; `before`, what is known of the account.
[[nodiscard]] DailyAnswer fetchDaily(const DailyGames& before, const std::atomic<bool>* cancel = nullptr);

// The most pressing first: the user's turn before the opponent's, then by the time left; those whose player is away
// last.
[[nodiscard]] std::vector<const DailyGame*> byUrgency(const std::vector<DailyGames>& accounts);

// Kept in the profile: chesscom-playing.json.
[[nodiscard]] std::string toJson(const std::vector<DailyGames>& accounts);
[[nodiscard]] std::vector<DailyGames> dailyFromJson(std::string_view text);

}  // namespace fcg::chesscom
