// A team event's crosstable (crosstable.hpp, #164, mockup M32, Teams): its matches (two teams in a round), their games
// board by board, the teams' standings (match points, game points, their Sonneborn-Berger) and each board's players.

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <tuple>

#include "crosstable.hpp"
#include "crosstable_detail.hpp"

namespace fcg::study {

using crosstable::EPSILON;
using crosstable::roundHalfUp;
using crosstable::same;

namespace {

double pointsOf(char result, bool white) {
    switch (result) {
        case '1':
            return white ? 1.0 : 0.0;
        case '0':
            return white ? 0.0 : 1.0;
        case '=':
            return 0.5;
        default:
            return 0.0;
    }
}

bool known(char result) { return result == '1' || result == '0' || result == '='; }

}  // namespace

bool TeamMatch::decided() const {
    if (unknown == 0) return true;
    return std::abs(first_points - second_points) > unknown + EPSILON;
}

std::optional<int> TeamMatch::matchPoints(uint32_t team) const {
    if (!decided() || (team != first && team != second)) return std::nullopt;
    const double own = pointsOf(team), other = pointsOf(opponentOf(team));
    if (same(own, other)) return 1;
    return own > other ? 2 : 0;
}

bool teamMatches(std::span<const CrossGame> games) {
    // Each round's pairs of teams and their games, each team's opponents in it.
    std::map<std::tuple<int, uint32_t, uint64_t>, int> pairs;
    std::map<std::tuple<int, uint32_t, uint32_t>, std::set<uint32_t>> met;
    std::size_t with = 0;
    for (const auto& g : games) {
        if (g.white_team == NO_TEAM || g.black_team == NO_TEAM || g.white_team == g.black_team) continue;
        ++with;
        const int round     = g.round.round;
        const uint32_t date = round > 0 ? 0u : g.date;
        ++pairs[{round, date, crosstable::pairKey(g.white_team, g.black_team)}];
        met[{round, date, g.white_team}].insert(g.black_team);
        met[{round, date, g.black_team}].insert(g.white_team);
    }
    if (with == 0 || with * 2 < games.size()) return false;
    std::size_t in_matches = 0;
    for (const auto& g : games) {
        if (g.white_team == NO_TEAM || g.black_team == NO_TEAM || g.white_team == g.black_team) continue;
        const int round     = g.round.round;
        const uint32_t date = round > 0 ? 0u : g.date;
        if (pairs[{round, date, crosstable::pairKey(g.white_team, g.black_team)}] >= 2 &&
            met[{round, date, g.white_team}].size() == 1 && met[{round, date, g.black_team}].size() == 1)
            ++in_matches;
    }
    return in_matches * 10 >= with * 6;
}

const TeamRow* TeamTable::rowOf(uint32_t team) const {
    for (const auto& r : rows)
        if (r.team == team) return &r;
    return nullptr;
}

TeamTable makeTeamTable(const std::vector<CrossPlayer>& players, const std::vector<CrossGame>& games,
                        std::vector<std::string> teams) {
    TeamTable t;
    t.teams      = std::move(teams);
    const auto n = static_cast<uint32_t>(t.teams.size());

    // The matches: two teams in a round (a round not known: their games' date tells one from another).
    std::map<std::tuple<int, uint32_t, uint64_t>, uint32_t> by_key;  // round, date when no round, pair -> match
    std::vector<std::vector<uint32_t>> of_match;
    for (uint32_t g = 0; g < games.size(); ++g) {
        const auto& game = games[g];
        if (game.white_team >= n || game.black_team >= n || game.white_team == game.black_team ||
            game.white == NO_PLAYER || game.black == NO_PLAYER) {
            t.left_out.push_back(g);
            continue;
        }
        const int round = game.round.round;
        const auto key =
            std::make_tuple(round, round > 0 ? 0u : game.date, crosstable::pairKey(game.white_team, game.black_team));
        const auto [it, added] = by_key.emplace(key, static_cast<uint32_t>(of_match.size()));
        if (added) of_match.emplace_back();
        of_match[it->second].push_back(g);
    }
    // In their rounds' order, then as their games came.
    std::vector<uint32_t> order(of_match.size());
    std::iota(order.begin(), order.end(), 0u);
    const auto roundKey = [&](uint32_t m) {
        const auto& g = games[of_match[m].front()];
        return std::make_tuple(g.round.round > 0 ? g.round.round : INT32_MAX, g.date, of_match[m].front());
    };
    std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return roundKey(a) < roundKey(b); });
    for (const auto m : order) {
        auto list = of_match[m];
        // Board by board: those told first, by board; then the others in their order, on the boards left.
        std::stable_sort(list.begin(), list.end(), [&](uint32_t a, uint32_t b) {
            const int ba = games[a].board > 0 ? games[a].board : INT32_MAX;
            const int bb = games[b].board > 0 ? games[b].board : INT32_MAX;
            return std::tie(ba, a) < std::tie(bb, b);
        });
        TeamMatch match;
        match.round       = games[list.front()].round.round;
        const auto& first = games[list.front()];
        match.first       = first.white_team;
        match.second      = first.black_team;
        for (const auto g : list) {
            const auto& game = games[g];
            if (!known(game.result)) {
                ++match.unknown;
            } else {
                const bool first_white = game.white_team == match.first;
                match.first_points += pointsOf(game.result, first_white);
                match.second_points += pointsOf(game.result, !first_white);
            }
        }
        match.games = std::move(list);
        t.games += static_cast<uint32_t>(match.games.size());
        t.rounds = std::max(t.rounds, match.round);
        t.matches.push_back(std::move(match));
    }

    // Each team's matches, points and results.
    std::vector<TeamRow> rows(n);
    for (uint32_t team = 0; team < n; ++team) rows[team].team = team;
    for (uint32_t m = 0; m < t.matches.size(); ++m) {
        const auto& match = t.matches[m];
        for (const auto team : {match.first, match.second}) {
            auto& row = rows[team];
            row.matches.push_back(m);
            row.game_points += match.pointsOf(team);
            row.unknown += match.unknown;
            const auto mp = match.matchPoints(team);
            if (!mp) {
                row.undecided = true;
                continue;
            }
            ++row.played;
            row.match_points += *mp;
            if (*mp == 2)
                ++row.won;
            else if (*mp == 1)
                ++row.drawn;
            else
                ++row.lost;
        }
    }
    // The teams' Sonneborn-Berger: each opponent's match points times the game points scored against it.
    for (auto& row : rows)
        for (const auto m : row.matches) {
            const auto& match = t.matches[m];
            const auto other  = match.opponentOf(row.team);
            row.sb += rows[other].match_points * match.pointsOf(row.team);
            if (rows[other].undecided) row.undecided = true;
        }
    // The standings: match points, game points, Sonneborn-Berger; a tie left shares its places. A team without a match
    // (named by a game left out) is not ranked.
    std::vector<TeamRow> ranked;
    for (auto& row : rows)
        if (!row.matches.empty()) ranked.push_back(std::move(row));
    std::stable_sort(ranked.begin(), ranked.end(), [&](const TeamRow& a, const TeamRow& b) {
        if (a.match_points != b.match_points) return a.match_points > b.match_points;
        if (!same(a.game_points, b.game_points)) return a.game_points > b.game_points;
        if (!same(a.sb, b.sb)) return a.sb > b.sb;
        return t.teams[a.team] < t.teams[b.team];
    });
    const auto tied = [](const TeamRow& a, const TeamRow& b) {
        return a.match_points == b.match_points && same(a.game_points, b.game_points) && same(a.sb, b.sb);
    };
    for (std::size_t i = 0; i < ranked.size();) {
        std::size_t j = i + 1;
        while (j < ranked.size() && tied(ranked[i], ranked[j])) ++j;
        for (std::size_t k = i; k < j; ++k) {
            ranked[k].place_from = static_cast<int>(i) + 1;
            ranked[k].place_to   = static_cast<int>(j);
        }
        i = j;
    }
    t.rows = std::move(ranked);

    // Each player's team: the one they played most games for.
    const auto np = static_cast<uint32_t>(players.size());
    std::vector<std::map<uint32_t, int>> played_for(np);
    for (const auto& match : t.matches)
        for (const auto g : match.games) {
            const auto& game = games[g];
            if (game.white < np) ++played_for[game.white][game.white_team];
            if (game.black < np) ++played_for[game.black][game.black_team];
        }
    t.team_of.assign(np, NO_TEAM);
    for (uint32_t p = 0; p < np; ++p) {
        int most = 0;
        for (const auto& [team, count] : played_for[p])
            if (count > most) {
                most         = count;
                t.team_of[p] = team;
            }
    }

    // Each board's players: a game on the board its match gives it (the Board tag's, the round's, else its place
    // among the boards left).
    struct Played {
        int games = 0, unknown = 0, rated = 0;
        double points = 0, rated_points = 0;
        int64_t ratings = 0;
    };
    std::map<std::pair<int, uint32_t>, Played> by_board;  // board, player
    for (auto& match : t.matches) {
        // Boards counted over the round ("3.5" to "3.8" for a second match of four): from the match's first, when its
        // lowest is past its games' number.
        int lowest = INT32_MAX;
        for (const auto g : match.games)
            if (games[g].board > 0) lowest = std::min(lowest, games[g].board);
        const int offset   = lowest != INT32_MAX && lowest > static_cast<int>(match.games.size()) ? lowest - 1 : 0;
        const auto boardOf = [&](uint32_t g) { return games[g].board > 0 ? games[g].board - offset : 0; };
        std::vector<bool> taken;
        for (const auto g : match.games)
            if (const int b = boardOf(g); b > 0) {
                if (static_cast<std::size_t>(b) >= taken.size()) taken.resize(static_cast<std::size_t>(b) + 1, false);
                taken[static_cast<std::size_t>(b)] = true;
            }
        int next = 1;
        for (const auto g : match.games) {
            const auto& game = games[g];
            int board        = boardOf(g);
            if (board <= 0) {
                while (static_cast<std::size_t>(next) < taken.size() && taken[static_cast<std::size_t>(next)]) ++next;
                board = next++;
            }
            match.boards.push_back(board);
            t.board_count = std::max(t.board_count, board);
            for (const bool white : {true, false}) {
                const auto p     = white ? game.white : game.black;
                const auto other = white ? game.black : game.white;
                auto& played     = by_board[{board, p}];
                if (!known(game.result)) {
                    ++played.unknown;
                    continue;
                }
                const double pts = pointsOf(game.result, white);
                ++played.games;
                played.points += pts;
                // Over the board against a rated opponent: the performance (C.07 10.2).
                if (game.plies >= 2 && other < np && players[other].elo > 0) {
                    ++played.rated;
                    played.rated_points += pts;
                    played.ratings += players[other].elo;
                }
            }
        }
    }
    for (const auto& [key, played] : by_board) {
        BoardRow row;
        row.board        = key.first;
        row.player       = key.second;
        row.team         = row.player < np ? t.team_of[row.player] : NO_TEAM;
        row.games        = played.games;
        row.points       = played.points;
        row.unknown      = played.unknown;
        row.rated        = played.rated;
        row.rated_points = played.rated_points;
        if (played.rated > 0) {
            row.opponents_rating = roundHalfUp(static_cast<double>(played.ratings) / played.rated);
            row.performance      = row.opponents_rating + fideRatingDifference(played.rated_points / played.rated);
        }
        t.boards.push_back(row);
    }
    std::stable_sort(t.boards.begin(), t.boards.end(), [&](const BoardRow& a, const BoardRow& b) {
        if (a.board != b.board) return a.board < b.board;
        const int pa = a.performance.value_or(INT32_MIN), pb = b.performance.value_or(INT32_MIN);
        if (pa != pb) return pa > pb;
        if (!same(a.points, b.points)) return a.points > b.points;
        return players[a.player].name < players[b.player].name;
    });
    return t;
}

}  // namespace fcg::study
