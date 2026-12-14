// A knockout's crosstable (crosstable.hpp, #164, mockup M32, Teams): its matches round by round (the games of two
// players in a round), each match's parts (its main games, its tie-breaks, an armageddon) and the player qualified, the
// rounds in the bracket's order.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>
#include <tuple>

#include "crosstable.hpp"
#include "crosstable_detail.hpp"

namespace fcg::study {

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

// The sides' clocks apart at their first moves, White's the larger by 30 seconds at least and by a tenth of White's
// time at least: the times of an armageddon.
bool clocksApart(const CrossGame& g) {
    if (g.white_clock < 0 || g.black_clock < 0 || g.white_clock <= g.black_clock) return false;
    const int32_t gap = g.white_clock - g.black_clock;
    return gap >= 30000 && gap * 10 >= g.white_clock;
}

MatchPart speedOf(uint32_t base, uint32_t increment) {
    const double seconds = base + 60.0 * increment;  // FIDE's count
    return seconds <= 600 ? MatchPart::Blitz : seconds < 3600 ? MatchPart::Rapid : MatchPart::Classical;
}

}  // namespace

KnockoutTable makeKnockout(const std::vector<CrossPlayer>& players, const std::vector<CrossGame>& games) {
    KnockoutTable t;
    const auto np = static_cast<uint32_t>(players.size());

    // The matches: the games of two players in a round; a game against a bye, the player's bye.
    std::map<std::pair<int, uint64_t>, uint32_t> by_key;
    std::vector<std::vector<uint32_t>> of_match;
    std::set<std::pair<int, uint32_t>> bye_games;  // round, player
    std::set<int> rounds;
    for (uint32_t g = 0; g < games.size(); ++g) {
        const auto& game = games[g];
        const int round  = game.round.round;
        const bool white = game.white < np, black = game.black < np;
        if (round <= 0 || (!white && !black)) {
            t.left_out.push_back(g);
            continue;
        }
        rounds.insert(round);
        if (!white || !black) {
            bye_games.emplace(round, white ? game.white : game.black);
            continue;
        }
        const auto [it, added] = by_key.emplace(std::make_pair(round, crosstable::pairKey(game.white, game.black)),
                                                static_cast<uint32_t>(of_match.size()));
        if (added) of_match.emplace_back();
        of_match[it->second].push_back(g);
    }
    t.rounds.assign(rounds.begin(), rounds.end());

    // Each match's games in their order, its parts, its scores.
    std::vector<KnockoutMatch> matches;
    std::set<std::pair<int, uint32_t>> plays;  // round, player: a match or a bye
    for (auto& list : of_match) {
        std::stable_sort(list.begin(), list.end(), [&](uint32_t x, uint32_t y) {
            const auto& a = games[x];
            const auto& b = games[y];
            return std::tie(a.round.board, a.sub, a.date, x) < std::tie(b.round.board, b.sub, b.date, y);
        });
        KnockoutMatch m;
        m.round = games[list.front()].round.round;
        m.a     = games[list.front()].white;
        m.b     = games[list.front()].black;
        // Its parts: an armageddon apart; a time control each when known, else the main games and a sub-round's.
        int shallowest = 255;
        for (const auto g : list)
            if (games[g].depth > 0) shallowest = std::min<int>(shallowest, games[g].depth);
        std::vector<std::tuple<int, uint32_t, uint32_t>> keys;  // kind (0 time control, 1 main, 2 sub, 3 armageddon)
        for (const auto g : list) {
            const auto& game = games[g];
            std::tuple<int, uint32_t, uint32_t> key;
            if (game.armageddon || clocksApart(game))
                key = {3, 0, 0};
            else if (game.base > 0)
                key = {0, game.base, game.increment};
            else
                key = {game.depth > shallowest ? 2 : 1, 0, 0};
            auto at = std::find(keys.begin(), keys.end(), key);
            if (at == keys.end()) {
                keys.push_back(key);
                KnockoutPart part;
                const auto [kind, base, increment] = key;
                part.part                          = kind == 3   ? MatchPart::Armageddon
                                                     : kind == 2 ? MatchPart::TieBreak
                                                     : kind == 1 ? MatchPart::Games
                                                                 : speedOf(base, increment);
                part.base                          = kind == 3 ? game.base : base;
                part.increment                     = kind == 3 ? game.increment : increment;
                if (kind == 3 && game.white_clock >= 0 && game.black_clock >= 0) {
                    part.white_minutes = static_cast<int>((game.white_clock + 30000) / 60000);
                    part.black_minutes = static_cast<int>((game.black_clock + 30000) / 60000);
                }
                m.parts.push_back(std::move(part));
                at = keys.end() - 1;
            }
            auto& part         = m.parts[static_cast<std::size_t>(at - keys.begin())];
            const bool a_white = game.white == m.a;
            part.games.push_back(g);
            if (known(game.result)) {
                part.a += pointsOf(game.result, a_white);
                part.b += pointsOf(game.result, !a_white);
            } else {
                ++part.unknown;
            }
        }
        // An armageddon last.
        std::stable_partition(m.parts.begin(), m.parts.end(),
                              [](const KnockoutPart& p) { return p.part != MatchPart::Armageddon; });
        for (const auto& p : m.parts) {
            m.a_points += p.a;
            m.b_points += p.b;
            m.unknown += p.unknown;
            t.games += static_cast<uint32_t>(p.games.size());
        }
        plays.emplace(m.round, m.a);
        plays.emplace(m.round, m.b);
        matches.push_back(std::move(m));
    }
    // The byes: a game against one, and the rounds before a player's first match or bye.
    std::set<std::pair<int, uint32_t>> byes = bye_games;
    for (const auto& [round, player] : bye_games) plays.emplace(round, player);
    if (!t.rounds.empty()) {
        std::vector<int> first(np, INT32_MAX);
        for (const auto& [round, player] : plays) first[player] = std::min(first[player], round);
        for (uint32_t p = 0; p < np; ++p)
            for (const int r : t.rounds)
                if (r < first[p] && first[p] != INT32_MAX) byes.emplace(r, p);
    }
    for (const auto& [round, player] : byes) {
        KnockoutMatch m;
        m.round     = round;
        m.a         = player;
        m.qualified = player;
        m.how       = Qualified::Bye;
        plays.emplace(round, player);
        matches.push_back(std::move(m));
        ++t.byes;
    }
    // Who went through: the first part whose score is not level, else Black of an armageddon drawn; the one who plays
    // a later round when the score does not say, or says the other while only one of them plays on.
    const auto later = [&](uint32_t p, int round) {
        const auto it = plays.upper_bound({round, UINT32_MAX});
        for (auto at = it; at != plays.end(); ++at)
            if (at->second == p) return true;
        return false;
    };
    for (auto& m : matches) {
        if (m.bye()) continue;
        uint32_t winner = NO_PLAYER;
        Qualified how   = Qualified::NotYet;
        bool all_known  = true;
        for (std::size_t k = 0; k < m.parts.size(); ++k) {
            const auto& p = m.parts[k];
            if (p.unknown > 0) {
                all_known = false;
                break;
            }
            if (!same(p.a, p.b)) {
                winner = p.a > p.b ? m.a : m.b;
                how    = k == 0 ? Qualified::Score : Qualified::TieBreaks;
                break;
            }
        }
        if (winner == NO_PLAYER && all_known && !m.parts.empty() && m.parts.back().part == MatchPart::Armageddon) {
            const auto& last = games[m.parts.back().games.back()];
            if (last.result == '=') {
                winner = last.black;
                how    = Qualified::Armageddon;
            }
        }
        const bool a_on = later(m.a, m.round), b_on = later(m.b, m.round);
        if (a_on != b_on && (winner == NO_PLAYER || (winner == m.a) != a_on)) {
            winner = a_on ? m.a : m.b;
            how    = Qualified::NextRound;
        }
        m.qualified = winner;
        m.how       = how;
    }

    // The bracket's order: the last round as its games came, each round before it after the one it leads to (the
    // matches of the players who met next, in their order), the others after them.
    const auto firstGame = [&](const KnockoutMatch& m) -> std::tuple<int, uint32_t> {
        if (m.parts.empty()) return {INT32_MAX, UINT32_MAX};
        const auto g = m.parts.front().games.front();
        return {games[g].sub > 0 ? games[g].sub : INT32_MAX, g};
    };
    std::map<int, std::vector<KnockoutMatch>> by_round;
    for (auto& m : matches) by_round[m.round].push_back(std::move(m));
    for (auto& [round, list] : by_round)
        std::stable_sort(list.begin(), list.end(), [&](const KnockoutMatch& x, const KnockoutMatch& y) {
            if (x.bye() != y.bye()) return y.bye();
            return firstGame(x) < firstGame(y);
        });
    std::vector<std::vector<KnockoutMatch>> ordered(t.rounds.size());
    for (std::size_t k = t.rounds.size(); k-- > 0;) {
        auto& list = by_round[t.rounds[k]];
        if (k + 1 == t.rounds.size()) {
            ordered[k] = std::move(list);
            continue;
        }
        std::vector<bool> placed(list.size(), false);
        for (const auto& next : ordered[k + 1])
            for (const auto p : {next.a, next.b}) {
                if (p == NO_PLAYER) continue;
                for (std::size_t i = 0; i < list.size(); ++i)
                    if (!placed[i] && (list[i].a == p || list[i].b == p)) {
                        placed[i] = true;
                        ordered[k].push_back(std::move(list[i]));
                        break;
                    }
            }
        for (std::size_t i = 0; i < list.size(); ++i)
            if (!placed[i]) ordered[k].push_back(std::move(list[i]));
    }
    for (auto& list : ordered)
        for (auto& m : list) t.matches.push_back(std::move(m));
    return t;
}

}  // namespace fcg::study
