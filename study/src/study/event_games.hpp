#pragma once

// An event's games prepared before they are typed (#166, mockup M24, board 2): its players, its rounds paired as a
// round robin (FIDE's Berger tables) or round by round (a Swiss: round 1 by Elo or as listed, the later ones proposed
// by score), each game empty with its headers (Event, Site, its round's Date, Round, Board, the players and their Elo,
// TimeControl, Result "*"), ready to be typed one after the other. Without ImGui: the Databases page's sheet makes
// them with it.

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "imported_game.hpp"

namespace fcg::study {

struct EventPlayer {
    std::string name;
    int elo                                   = 0;  // 0: not known
    bool operator==(const EventPlayer&) const = default;
};

// One board of a round: the players by their index among the event's.
struct EventBoard {
    int white = -1, black = -1;
    bool operator==(const EventBoard&) const = default;
};
using EventRound = std::vector<EventBoard>;

// FIDE's Berger tables for `players`: each plays each other once, in players - 1 rounds (players when odd, a bye each
// round then: the player who would meet the extra one has no game). The boards of a round in the table's order, the
// byes left out.
[[nodiscard]] std::vector<EventRound> bergerRounds(int players);
// A Swiss's first round proposed by Elo: the top half against the bottom half (the first against the one after the
// half...), the stronger White on board 1, then the colours alternating; the last player without a game when the
// number is odd. The players without an Elo after the others, in their order.
[[nodiscard]] EventRound eloRound(const std::vector<EventPlayer>& players);
// The first round as the players are listed: the first against the second (White, Black), the third against the
// fourth...
[[nodiscard]] EventRound listedRound(int players);
// A later round proposed: the players by score (half points: 2 a win, 1 a draw), then Elo; each against the next one
// it has not met; White to the one who had it less often, else to the one who had Black in the last round, else to
// the one ranked higher. The last one without a game when the number is odd. `results` gives each past board's result
// ('1' White won, '0' Black won, '=' drawn, '*' not known), round by round.
[[nodiscard]] EventRound nextSwissRound(const std::vector<EventPlayer>& players, const std::vector<EventRound>& past,
                                        const std::vector<std::vector<char>>& results);

// The players of a sheet's lines: a name, then its Elo when the line ends with one ("Martin, Paul 1920"); a number in
// front of it ("1 ", "1. ") taken off, empty lines passed over.
[[nodiscard]] std::vector<EventPlayer> readEventPlayers(std::string_view text);
// A time control as players write it, in the PGN's form (seconds): "90 min + 30 s", "90+30", "90'+30''", "1h30+30",
// "5400+30", "40/7200:3600" (kept as it is). None for what reads as none of them.
[[nodiscard]] std::optional<std::string> pgnTimeControl(std::string_view text);
// The date of round `round` (from 1): the first round's date ("2024.03.02"), then `interval_days` later for each
// round after (0: all on the same day). A date with unknown parts stays as it is.
[[nodiscard]] std::string roundDate(std::string_view first, int round, int interval_days);

struct EventSpec {
    std::string event, site, first_date, time_control;  // the time control in the PGN's form
    int interval_days = 7;
    std::vector<EventPlayer> players;
};
// The games of `rounds`, round `first_round` the first of them, in round and board order: empty, with their headers.
[[nodiscard]] std::vector<ImportedGame> eventGames(const EventSpec& spec, const std::vector<EventRound>& rounds,
                                                   int first_round);

}  // namespace fcg::study
