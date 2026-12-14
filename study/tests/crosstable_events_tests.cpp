// Team events and knockouts read from the games' headers (#164, mockup M32, Teams): a team event of our own worked by
// hand (its matches, the teams' standings by match points, game points and their Sonneborn-Berger, each board's
// players and performances), its boards read from the Board tag and from the round ("2.1"), games without a team left
// out, a match not decided; a knockout of our own with tie-break games (by their time control and by a sub-round), an
// armageddon told by the sides' clocks and drawn, a bye and a final not finished; the headers read alone. Players'
// and teams' names are invented.
#include <doctest/doctest.hpp>

#include <algorithm>
#include <atomic>
#include <map>
#include <string>
#include <vector>

#include <study/crosstable.hpp>
#include <study/result_char.hpp>
#include <study/store.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using namespace fcg::test;

namespace {

// A game's moves: the knights out and back, `plies` of them; `clocks` the [%clk] of the first two.
std::string knights(int plies, const std::string& white_clock = {}, const std::string& black_clock = {}) {
    static const char* const cycle[] = {"Nf3", "Nf6", "Ng1", "Ng8"};
    std::string out;
    for (int i = 0; i < plies; ++i) {
        if (i % 2 == 0) out += std::to_string(i / 2 + 1) + ". ";
        out += cycle[i % 4];
        out += ' ';
        if (i == 0 && !white_clock.empty()) out += "{[%clk " + white_clock + "]} ";
        if (i == 1 && !black_clock.empty()) out += "{[%clk " + black_clock + "]} ";
    }
    return out;
}

struct E {
    std::string white, black, round;
    char result   = '=';
    int white_elo = 0, black_elo = 0;
    std::string white_team, black_team, board, time_control;
    std::string event = "Interclubs 2026", site = "Lille", date = "2026.03.01";
    std::string white_clock, black_clock;
};

ImportedGame make(const E& e) {
    std::string text = "[Event \"" + e.event + "\"]\n[Site \"" + e.site + "\"]\n[Date \"" + e.date + "\"]\n";
    text += "[Round \"" + e.round + "\"]\n";
    text += "[White \"" + e.white + "\"]\n[Black \"" + e.black + "\"]\n[Result \"" + resultText(e.result) + "\"]\n";
    if (e.white_elo) text += "[WhiteElo \"" + std::to_string(e.white_elo) + "\"]\n";
    if (e.black_elo) text += "[BlackElo \"" + std::to_string(e.black_elo) + "\"]\n";
    if (!e.white_team.empty()) text += "[WhiteTeam \"" + e.white_team + "\"]\n";
    if (!e.black_team.empty()) text += "[BlackTeam \"" + e.black_team + "\"]\n";
    if (!e.board.empty()) text += "[Board \"" + e.board + "\"]\n";
    if (!e.time_control.empty()) text += "[TimeControl \"" + e.time_control + "\"]\n";
    text += "\n" + knights(40, e.white_clock, e.black_clock) + resultText(e.result) + "\n";
    ImportedGame out;
    REQUIRE(readImportedGame(text, out));
    return out;
}

TournamentList listOf(const std::shared_ptr<const Snapshot>& snap) {
    TournamentProgress progress;
    std::atomic<bool> cancel{false};
    auto list = listTournaments(snap, progress, cancel, 2);
    REQUIRE_FALSE(list.cancelled);
    return list;
}

TournamentInput inputOf(const Snapshot& snap, const TournamentEntry& entry, bool clocks = false) {
    std::atomic<bool> cancel{false};
    const auto ids = tournamentGames(snap, entry.ref, cancel);
    return tournamentInput(snap, ids, nullptr, clocks);
}

uint32_t playerOf(const TournamentInput& in, const std::string& name) {
    for (uint32_t p = 0; p < in.players.size(); ++p)
        if (in.players[p].name == name) return p;
    FAIL("no player " << name);
    return NO_PLAYER;
}

uint32_t teamOf(const TeamTable& t, const std::string& name) {
    for (uint32_t k = 0; k < t.teams.size(); ++k)
        if (t.teams[k] == name) return k;
    FAIL("no team " << name);
    return NO_TEAM;
}

// The team event worked by hand: four teams of two boards, three rounds, each team meeting each.
//   Round 1 (Round "1", Board tags): Lille 1½–½ Arras, Douai 1–1 Lens.
//   Round 2 (Round "2.1", "2.2" in each match): Lille 1–1 Douai, Arras 1–1 Lens.
//   Round 3 (Round "3.1" to "3.4", the boards counted over the round): Lens 1½–½ Lille, Arras 1–1 Douai.
// Match points: Lens 1+1+2 = 4, Lille 2+1+0 = 3, Douai 1+1+1 = 3, Arras 0+1+1 = 2. Game points: Lens 3½, Lille 3,
// Douai 3, Arras 2½. Lille and Douai tied: the teams' Sonneborn-Berger (the opponent's match points × the game
// points scored against it): Lille 2×1½ + 3×1 + 4×½ = 8, Douai 4×1 + 3×1 + 2×1 = 9; Lens 3×1 + 2×1 + 3×1½ = 9½,
// Arras 3×½ + 4×1 + 3×1 = 8½.
std::vector<E> interclubs() {
    const std::string A = "Lille Echecs", B = "Arras Club", C = "Douai Tour", D = "Lens Cavaliers";
    const auto g = [](const char* w, const char* b, const char* round, char result, const std::string& wt,
                      const std::string& bt, const char* board = "") {
        static const std::map<std::string, int> elo{
            {"Arnaud, Paul", 2300}, {"Aubert, Lea", 2200}, {"Bernard, Marc", 2250}, {"Blanc, Ines", 2150},
            {"Caron, Hugo", 2280},  {"Colin, Eva", 2180},  {"Dumas, Theo", 2260},   {"Durand, Zoe", 2160}};
        E e;
        e.white      = w;
        e.black      = b;
        e.round      = round;
        e.result     = result;
        e.white_elo  = elo.at(w);
        e.black_elo  = elo.at(b);
        e.white_team = wt;
        e.black_team = bt;
        e.board      = board;
        return e;
    };
    return {
        g("Arnaud, Paul", "Bernard, Marc", "1", '1', A, B, "1"),  // Lille – Arras, board 1
        g("Blanc, Ines", "Aubert, Lea", "1", '=', B, A, "2"),     // board 2: the colours alternate
        g("Caron, Hugo", "Dumas, Theo", "1", '=', C, D, "1"),     // Douai – Lens
        g("Durand, Zoe", "Colin, Eva", "1", '=', D, C, "2"),
        g("Arnaud, Paul", "Caron, Hugo", "2.1", '0', A, C),  // Lille – Douai
        g("Colin, Eva", "Aubert, Lea", "2.2", '0', C, A),
        g("Bernard, Marc", "Dumas, Theo", "2.1", '=', B, D),  // Arras – Lens
        g("Durand, Zoe", "Blanc, Ines", "2.2", '=', D, B),
        g("Dumas, Theo", "Arnaud, Paul", "3.1", '1', D, A),  // Lens – Lille
        g("Aubert, Lea", "Durand, Zoe", "3.2", '=', A, D),
        g("Bernard, Marc", "Caron, Hugo", "3.3", '0', B, C),  // Arras – Douai, boards 3 and 4 of the round
        g("Colin, Eva", "Blanc, Ines", "3.4", '0', C, B),
    };
}

}  // namespace

TEST_CASE("crosstable events: a game's headers read for a team event and a knockout") {
    TeamNames teams;
    CrossGame g;
    g.round = readRound("3.1.4");
    readEventHeaders(g, EventHeaders{"  Lille Echecs ", "Arras Club", "", "3.1.4", "5400+30", "Winter Cup 2026", {}},
                     teams);
    CHECK(g.white_team == 0);
    CHECK(g.black_team == 1);
    CHECK(g.board == 1);  // the round's: no Board tag
    CHECK(g.sub == 4);
    CHECK(g.depth == 3);
    CHECK(g.base == 5400);
    CHECK(g.increment == 30);
    CHECK_FALSE(g.armageddon);
    CHECK(teams.names == std::vector<std::string>{"Lille Echecs", "Arras Club"});
    // One team's spellings together; a Board tag before the round's; the word armageddon in the event.
    CrossGame h;
    h.round                = readRound("5.2");
    const int32_t clocks[] = {300000, 240000, 299000};
    readEventHeaders(h, EventHeaders{"LILLE ECHECS", "Douai Tour", "7", "5.2", "?", "Winter Cup Armageddon", clocks},
                     teams);
    CHECK(h.white_team == 0);
    CHECK(h.black_team == 2);
    CHECK(h.board == 7);
    CHECK(h.depth == 2);
    CHECK(h.sub == 0);
    CHECK(h.base == 0);
    CHECK(h.armageddon);
    CHECK(h.white_clock == 300000);
    CHECK(h.black_clock == 240000);
    CHECK(teams.of("?") == NO_TEAM);
    CHECK(teams.of("") == NO_TEAM);
    CHECK(teams.names.size() == 3);
}

TEST_CASE("crosstable events: a team event's standings, matches and boards, worked by hand") {
    auto games = interclubs();
    // Two games without a team: in the players' crosstable, left out of the teams'.
    E loose;
    loose.white     = "Faure, Jean";
    loose.black     = "Garnier, Luc";
    loose.round     = "1";
    loose.result    = '1';
    loose.white_elo = 1900;
    games.push_back(loose);
    loose.round  = "2";
    loose.result = '0';
    std::swap(loose.white, loose.black);
    games.push_back(loose);
    std::vector<ImportedGame> imported;
    for (const auto& e : games) imported.push_back(make(e));
    auto db         = database("ct-teams", std::move(imported));
    const auto snap = db->snapshot();
    const auto list = listOf(snap);
    REQUIRE(list.tournaments.size() == 1);
    const auto& entry = list.tournaments.front();
    CHECK(entry.shape.system.system == TournamentSystem::Team);
    const auto in = inputOf(*snap, entry);
    CHECK(in.team);
    CHECK(teamMatches(in.games));
    REQUIRE(in.teams.size() == 4);
    const auto t = makeTeamTable(in.players, in.games, in.teams);
    CHECK(t.left_out.size() == 2);
    CHECK(t.games == 12);
    CHECK(t.rounds == 3);
    CHECK(t.board_count == 2);  // round 3's "3.3" and "3.4" are its second match's boards 1 and 2
    REQUIRE(t.matches.size() == 6);
    // The standings.
    REQUIRE(t.rows.size() == 4);
    const auto lens = teamOf(t, "Lens Cavaliers"), douai = teamOf(t, "Douai Tour"), lille = teamOf(t, "Lille Echecs"),
               arras = teamOf(t, "Arras Club");
    CHECK(t.rows[0].team == lens);
    CHECK(t.rows[1].team == douai);
    CHECK(t.rows[2].team == lille);
    CHECK(t.rows[3].team == arras);
    const auto check = [&](uint32_t team, int place, int mp, double gp, double sb, int won, int drawn, int lost) {
        const auto* r = t.rowOf(team);
        REQUIRE(r);
        CHECK(r->place_from == place);
        CHECK(r->place_to == place);
        CHECK(r->match_points == mp);
        CHECK(r->game_points == doctest::Approx(gp));
        CHECK(r->sb == doctest::Approx(sb));
        CHECK(r->played == 3);
        CHECK(r->won == won);
        CHECK(r->drawn == drawn);
        CHECK(r->lost == lost);
        CHECK(r->unknown == 0);
        CHECK_FALSE(r->undecided);
        CHECK(r->matches.size() == 3);
    };
    check(lens, 1, 4, 3.5, 9.5, 1, 2, 0);
    check(douai, 2, 3, 3.0, 9.0, 0, 3, 0);
    check(lille, 3, 3, 3.0, 8.0, 1, 1, 1);
    check(arras, 4, 2, 2.5, 8.5, 0, 2, 1);
    // A match: the team with White on its first board named first, its games board by board.
    const auto& first = t.matches[0];
    CHECK(first.round == 1);
    CHECK(first.first == lille);
    CHECK(first.second == arras);
    CHECK(first.first_points == doctest::Approx(1.5));
    CHECK(first.second_points == doctest::Approx(0.5));
    CHECK(first.matchPoints(lille) == 2);
    CHECK(first.matchPoints(arras) == 0);
    REQUIRE(first.games.size() == 2);
    CHECK(in.players[in.games[first.games[0]].white].name == "Arnaud, Paul");
    CHECK(in.players[in.games[first.games[1]].white].name == "Blanc, Ines");
    CHECK(first.boards == std::vector<int>{1, 2});         // the Board tag's
    CHECK(t.matches[2].boards == std::vector<int>{1, 2});  // the round's: "2.1", "2.2"
    const auto& last = t.matches[5];
    CHECK(last.round == 3);
    CHECK(last.first == arras);
    CHECK(last.boards == std::vector<int>{1, 2});  // "3.3", "3.4": counted from the match's first
    CHECK(last.matchPoints(douai) == 1);
    // Each player's team; each board's players, the best performance first (C.07 10.2, worked by hand).
    CHECK(t.team_of[playerOf(in, "Caron, Hugo")] == douai);
    CHECK(t.team_of[playerOf(in, "Faure, Jean")] == NO_TEAM);
    std::vector<std::pair<std::string, int>> board1, board2;
    for (const auto& b : t.boards) {
        REQUIRE(b.performance);
        (b.board == 1 ? board1 : board2).emplace_back(in.players[b.player].name, *b.performance);
    }
    // Caron 2½/3 against 2260, 2300, 2250 (2270, +273); Dumas 2/3 against 2277 (+125); Arnaud 1/3 against 2263
    // (−125); Bernard ½/3 against 2280 (−273).
    CHECK(board1 == std::vector<std::pair<std::string, int>>{
                        {"Caron, Hugo", 2543}, {"Dumas, Theo", 2402}, {"Arnaud, Paul", 2138}, {"Bernard, Marc", 2007}});
    // Blanc 2/3 against 2180 (+125); Aubert 2/3 against 2163; Durand 1½/3 against 2177; Colin ½/3 against 2170.
    CHECK(board2 == std::vector<std::pair<std::string, int>>{
                        {"Blanc, Ines", 2305}, {"Aubert, Lea", 2288}, {"Durand, Zoe", 2177}, {"Colin, Eva", 1897}});
    for (const auto& b : t.boards) {
        CHECK(b.games == 3);
        CHECK(b.team == t.team_of[b.player]);
    }
    // The players' crosstable of a team event: each player's games, round by round.
    CrossOptions options;
    options.team     = true;
    const auto cross = makeCrosstable(in.players, in.games, options);
    CHECK(cross.system.system == TournamentSystem::Team);
    CHECK(cross.players.size() == 10);
    // The tournament of a game found again.
    CHECK(tournamentOf(*snap, list, 3) == &entry);
    CHECK(tournamentOf(*snap, list, 99) == nullptr);
}

TEST_CASE("crosstable events: an open whose games give the players' clubs is no team event") {
    // Eight players of eight clubs, three rounds: no two clubs meet on two boards.
    const char* names[]      = {"Abel, Jon", "Bodo, Ana", "Cole, Eva", "Dorn, Max",
                                "Egan, Rob", "Fry, Liv",  "Gale, Ian", "Hart, Joy"};
    const int pairs[3][4][2] = {
        {{0, 7}, {1, 6}, {2, 5}, {3, 4}}, {{7, 1}, {6, 2}, {5, 3}, {4, 0}}, {{0, 2}, {1, 3}, {4, 6}, {5, 7}}};
    std::vector<ImportedGame> imported;
    for (int r = 0; r < 3; ++r)
        for (int b = 0; b < 4; ++b) {
            E e;
            e.event      = "Spring Open 2026";
            e.white      = names[pairs[r][b][0]];
            e.black      = names[pairs[r][b][1]];
            e.round      = std::to_string(r + 1) + "." + std::to_string(b + 1);
            e.white_team = std::string("Club ") + e.white.substr(0, 3);
            e.black_team = std::string("Club ") + e.black.substr(0, 3);
            imported.push_back(make(e));
        }
    auto db         = database("ct-clubs", std::move(imported));
    const auto snap = db->snapshot();
    const auto list = listOf(snap);
    REQUIRE(list.tournaments.size() == 1);
    CHECK(list.tournaments[0].shape.system.system != TournamentSystem::Team);
    const auto in = inputOf(*snap, list.tournaments[0]);
    CHECK_FALSE(in.team);
    CHECK(in.teams.size() == 8);
    CHECK_FALSE(teamMatches(in.games));
}

TEST_CASE("crosstable events: a team match not decided, a tie shared, teams without a match") {
    std::vector<CrossPlayer> players(8);
    for (std::size_t k = 0; k < players.size(); ++k) players[k].name = "Player " + std::to_string(k);
    const auto game = [](uint32_t w, uint32_t b, int round, int board, char result, uint32_t wt, uint32_t bt) {
        CrossGame g;
        g.white       = w;
        g.black       = b;
        g.round.round = round;
        g.board       = board;
        g.result      = result;
        g.plies       = 40;
        g.white_team  = wt;
        g.black_team  = bt;
        return g;
    };
    // Round 1, four boards: team 0 leads 2–1 with a game not known, which can still level it: not decided.
    std::vector<CrossGame> games = {game(0, 4, 1, 1, '1', 0, 1), game(5, 1, 1, 2, '0', 1, 0),
                                    game(2, 6, 1, 3, '0', 0, 1), game(7, 3, 1, 4, '*', 1, 0)};
    auto t                       = makeTeamTable(players, games, {"North", "South", "Nobody"});
    REQUIRE(t.matches.size() == 1);
    CHECK_FALSE(t.matches[0].decided());
    CHECK_FALSE(t.matches[0].matchPoints(0));
    CHECK(t.matches[0].unknown == 1);
    REQUIRE(t.rows.size() == 2);  // "Nobody" played no match
    CHECK(t.rows[0].undecided);
    CHECK(t.rows[0].unknown == 1);
    CHECK(t.rows[0].played == 0);
    CHECK(t.rows[0].game_points == doctest::Approx(2));
    // 2½–½ with a game not known: decided.
    games[1].result = '=';
    games[2].result = '1';
    t               = makeTeamTable(players, games, {"North", "South"});
    CHECK(t.matches[0].first_points == doctest::Approx(2.5));
    CHECK(t.matches[0].decided());
    CHECK(t.matches[0].matchPoints(0) == 2);
    CHECK(t.rows[0].match_points == 2);
    // All known and level: a tie shared by both teams.
    games[2].result = '0';
    games[3].result = '=';
    t               = makeTeamTable(players, games, {"North", "South"});
    CHECK(t.rows[0].match_points == 1);
    CHECK(t.rows[0].place_from == 1);
    CHECK(t.rows[0].place_to == 2);
    CHECK(t.rows[1].place_from == 1);
    CHECK(t.matches[0].boards == std::vector<int>{1, 2, 3, 4});
    // Board 1 not in the data: the others keep theirs; a board not told takes the first left.
    auto some     = games;
    some[0].board = 0;
    some[1].board = 0;
    t             = makeTeamTable(players, some, {"North", "South"});
    CHECK(t.matches[0].boards == std::vector<int>{3, 4, 1, 2});
    some.erase(some.begin());
    some[0].board = 2;
    t             = makeTeamTable(players, some, {"North", "South"});
    CHECK(t.matches[0].boards == std::vector<int>{2, 3, 4});
    // A game of one team only, or of a team against itself: left out.
    games.push_back(game(0, 1, 2, 1, '1', 0, NO_TEAM));
    games.push_back(game(2, 3, 2, 2, '1', 0, 0));
    t = makeTeamTable(players, games, {"North", "South"});
    CHECK(t.left_out == std::vector<uint32_t>{4, 5});
}

TEST_CASE("crosstable events: a knockout's matches, tie-breaks, armageddon, bye and a final not finished") {
    // Seven players: the first seed starts in the semi-finals (a bye in round 1).
    //   Round 1: Arnaud 1½–½ Okafor (its classical games); Bianchi 1–1 Varga, then rapid ½–1½ (Varga by the
    //   tie-break); Caron 1–1 Sato, rapid 1–1, an armageddon (5 minutes against 4, by its clocks) drawn: Caron, Black
    //   in it, goes through.
    //   Round 2: Kovalenko 1½–½ Arnaud; Varga 1–1 Caron without a time control, then a sub-round ("2.3.1", "2.3.2")
    //   won by Caron 1½–½.
    //   Round 3: Kovalenko 1–1 Caron, a rapid game without a result: not finished.
    const std::string classical = "5400+30", rapid = "900+10";
    const auto g = [](const char* w, const char* b, const char* round, char result, const std::string& tc) {
        E e;
        e.event        = "Winter Cup 2026";
        e.site         = "Brest";
        e.white        = w;
        e.black        = b;
        e.round        = round;
        e.result       = result;
        e.time_control = tc;
        return e;
    };
    std::vector<E> games = {
        g("Arnaud, Paul", "Okafor, Daniel", "1.1", '1', classical),
        g("Okafor, Daniel", "Arnaud, Paul", "1.2", '=', classical),
        g("Bianchi, Luca", "Varga, Anna", "1.1", '=', classical),
        g("Varga, Anna", "Bianchi, Luca", "1.2", '=', classical),
        g("Bianchi, Luca", "Varga, Anna", "1.3", '0', rapid),
        g("Varga, Anna", "Bianchi, Luca", "1.4", '=', rapid),
        g("Caron, Hugo", "Sato, Kenji", "1.1", '1', classical),
        g("Sato, Kenji", "Caron, Hugo", "1.2", '1', classical),
        g("Caron, Hugo", "Sato, Kenji", "1.3", '=', rapid),
        g("Sato, Kenji", "Caron, Hugo", "1.4", '=', rapid),
        g("Sato, Kenji", "Caron, Hugo", "1.5", '=', "300+2"),
        g("Kovalenko, Petro", "Arnaud, Paul", "2.1", '1', classical),
        g("Arnaud, Paul", "Kovalenko, Petro", "2.2", '=', classical),
        g("Varga, Anna", "Caron, Hugo", "2.1", '0', ""),
        g("Caron, Hugo", "Varga, Anna", "2.2", '0', ""),
        g("Varga, Anna", "Caron, Hugo", "2.3.1", '0', ""),
        g("Caron, Hugo", "Varga, Anna", "2.3.2", '=', ""),
        g("Kovalenko, Petro", "Caron, Hugo", "3.1", '1', classical),
        g("Caron, Hugo", "Kovalenko, Petro", "3.2", '1', classical),
        g("Kovalenko, Petro", "Caron, Hugo", "3.3", '*', rapid),
    };
    games[10].white_clock = "0:05:00";  // the armageddon: the sides' clocks after their first moves
    games[10].black_clock = "0:04:01";
    std::vector<ImportedGame> imported;
    for (const auto& e : games) imported.push_back(make(e));
    auto db         = database("ct-knockout", std::move(imported));
    const auto snap = db->snapshot();
    const auto list = listOf(snap);
    REQUIRE(list.tournaments.size() == 1);
    const auto& entry = list.tournaments.front();
    CHECK(entry.shape.system.system == TournamentSystem::Knockout);
    const auto in = inputOf(*snap, entry, true);
    const auto t  = makeKnockout(in.players, in.games);
    CHECK(t.rounds == std::vector<int>{1, 2, 3});
    CHECK(t.games == 20);
    CHECK(t.byes == 1);
    CHECK(t.left_out.empty());
    REQUIRE(t.matches.size() == 7);
    const auto name = [&](uint32_t p) { return p == NO_PLAYER ? std::string("-") : in.players[p].name; };
    // The bracket's order: the final; the semi-finals of its players, in its order; round 1 after them.
    std::vector<std::string> order;
    for (const auto& m : t.matches) order.push_back(std::to_string(m.round) + " " + name(m.a) + " – " + name(m.b));
    CHECK(order == std::vector<std::string>{"1 Kovalenko, Petro – -", "1 Arnaud, Paul – Okafor, Daniel",
                                            "1 Bianchi, Luca – Varga, Anna", "1 Caron, Hugo – Sato, Kenji",
                                            "2 Kovalenko, Petro – Arnaud, Paul", "2 Varga, Anna – Caron, Hugo",
                                            "3 Kovalenko, Petro – Caron, Hugo"});
    // The bye.
    CHECK(t.matches[0].bye());
    CHECK(t.matches[0].how == Qualified::Bye);
    CHECK(name(t.matches[0].qualified) == "Kovalenko, Petro");
    // By the score of its classical games.
    const auto& m1 = t.matches[1];
    REQUIRE(m1.parts.size() == 1);
    CHECK(m1.parts[0].part == MatchPart::Classical);
    CHECK(m1.parts[0].base == 5400);
    CHECK(m1.parts[0].increment == 30);
    CHECK(m1.a_points == doctest::Approx(1.5));
    CHECK(m1.how == Qualified::Score);
    CHECK(name(m1.qualified) == "Arnaud, Paul");
    // By its rapid tie-break.
    const auto& m2 = t.matches[2];
    REQUIRE(m2.parts.size() == 2);
    CHECK(m2.parts[0].part == MatchPart::Classical);
    CHECK(m2.parts[1].part == MatchPart::Rapid);
    CHECK(m2.parts[1].base == 900);
    CHECK(m2.parts[1].a == doctest::Approx(0.5));
    CHECK(m2.parts[1].b == doctest::Approx(1.5));
    CHECK(m2.how == Qualified::TieBreaks);
    CHECK(name(m2.qualified) == "Varga, Anna");
    // By the armageddon drawn: Black goes through.
    const auto& m3 = t.matches[3];
    REQUIRE(m3.parts.size() == 3);
    CHECK(m3.parts[2].part == MatchPart::Armageddon);
    CHECK(m3.parts[2].white_minutes == 5);
    CHECK(m3.parts[2].black_minutes == 4);
    CHECK(m3.a_points == doctest::Approx(2.5));
    CHECK(m3.b_points == doctest::Approx(2.5));
    CHECK(m3.how == Qualified::Armageddon);
    CHECK(name(m3.qualified) == "Caron, Hugo");
    // Its tie-break by a sub-round, without a time control.
    const auto& s2 = t.matches[5];
    REQUIRE(s2.parts.size() == 2);
    CHECK(s2.parts[0].part == MatchPart::Games);
    CHECK(s2.parts[1].part == MatchPart::TieBreak);
    CHECK(s2.parts[1].games.size() == 2);
    CHECK(s2.how == Qualified::TieBreaks);
    CHECK(name(s2.qualified) == "Caron, Hugo");
    // The final, not finished.
    const auto& f = t.matches[6];
    CHECK(f.unknown == 1);
    CHECK(f.how == Qualified::NotYet);
    CHECK(f.qualified == NO_PLAYER);
    // Without the clocks read, the armageddon is a game of its own time control: the match level, Caron through by
    // playing the next round.
    const auto plain = makeKnockout(in.players, inputOf(*snap, entry, false).games);
    CHECK(plain.matches[3].parts[2].part == MatchPart::Blitz);
    CHECK(plain.matches[3].how == Qualified::NextRound);
    CHECK(name(plain.matches[3].qualified) == "Caron, Hugo");
}

TEST_CASE("crosstable events: a knockout's bye written as a game, the next round deciding a match left level") {
    std::vector<CrossPlayer> players(4);
    for (std::size_t k = 0; k < players.size(); ++k) players[k].name = "Player " + std::to_string(k);
    const auto game = [](uint32_t w, uint32_t b, int round, int board, char result) {
        CrossGame g;
        g.white       = w;
        g.black       = b;
        g.round.round = round;
        g.round.board = board;
        g.depth       = 2;
        g.result      = result;
        g.plies       = 40;
        return g;
    };
    // Round 1: 0 against a bye; 1–2 level (1–1), 2 playing on in round 2 (its tie-breaks not in the data). Round 2:
    // 0–2, an armageddon by its word, drawn: 2, Black, through. A game without a round: left out.
    std::vector<CrossGame> games = {game(0, NO_PLAYER, 1, 1, '1'), game(1, 2, 1, 1, '1'), game(2, 1, 1, 2, '1'),
                                    game(0, 2, 2, 1, '=')};
    games[3].armageddon          = true;
    games.push_back(game(3, 1, 0, 0, '1'));
    const auto t = makeKnockout(players, games);
    CHECK(t.left_out == std::vector<uint32_t>{4});
    CHECK(t.byes == 1);
    REQUIRE(t.matches.size() == 3);
    CHECK(t.matches[0].a == 0);
    CHECK(t.matches[0].bye());
    CHECK(t.matches[1].how == Qualified::NextRound);
    CHECK(t.matches[1].qualified == 2);
    CHECK(t.matches[2].parts.size() == 1);
    CHECK(t.matches[2].parts[0].part == MatchPart::Armageddon);
    CHECK(t.matches[2].how == Qualified::Armageddon);
    CHECK(t.matches[2].qualified == 2);
}
