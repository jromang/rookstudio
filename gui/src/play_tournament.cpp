#include "play_tournament.hpp"

#include <algorithm>
#include <climits>
#include <cmath>
#include <ctime>
#include <fstream>
#include <map>
#include <set>

#include <fmt/include/fmt/format.h>
#include <study/event_games.hpp>
#include <tour/pairing.hpp>
#include <tour/util.hpp>

#include "i18n.hpp"
#include "maia_play.hpp"
#include "play_rules.hpp"
#include "storage.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

void setTag(ReplayGame& game, const std::string& key, const std::string& value) {
    for (auto& [k, v] : game.headers)
        if (k == key) {
            v = value;
            return;
        }
    game.headers.emplace_back(key, value);
}

void removeTag(ReplayGame& game, const std::string& key) {
    std::erase_if(game.headers, [&](const auto& h) { return h.first == key; });
}

int userIndex(const PlayTournament& t) {
    for (std::size_t i = 0; i < t.players.size(); ++i)
        if (t.players[i].you) return static_cast<int>(i);
    return -1;
}

int pairedRounds(const PlayTournament& t) {
    int rounds = 0;
    for (const auto& g : t.games) rounds = std::max(rounds, g.round);
    return rounds;
}

// Chess960's start of a round: the one chosen, else one at random.
int roundStart(const PlayTournament& t, std::mt19937& rng) {
    if (t.rules != study::Variant::Chess960) return -1;
    return t.chess960_number >= 0 ? std::clamp(t.chess960_number, 0, 959) : static_cast<int>(rng() % 960);
}

// The players in seed order: by declared strength, the strongest first, the list's order between equals.
std::vector<int> seeds(const PlayTournament& t) {
    std::vector<int> order(t.players.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = static_cast<int>(i);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return declaredStrength(t.players[static_cast<std::size_t>(a)]) >
               declaredStrength(t.players[static_cast<std::size_t>(b)]);
    });
    return order;
}

// The first word of an engine's name ("Gaia" of "Gaia 4.5.1").
std::string firstWord(const std::string& name) {
    const auto space = name.find(' ');
    return space == std::string::npos ? name : name.substr(0, space);
}

}  // namespace

// ---------------------------------------------------------------------------
// The players

int declaredStrength(const TourPlayer& p) { return p.band > 0 ? p.band : p.elo; }

std::string playerText(const TourPlayer& p) {
    if (p.you) return TR("You");
    if (p.band > 0) return maiaName(p.band);
    if (p.elo > 0) return trf("{} at {}", p.engine, p.elo);
    return trf("{} at full strength", p.engine);
}

std::string playerShort(const TourPlayer& p) {
    if (p.you) return TR("You");
    if (p.band > 0) return maiaName(p.band);
    if (p.elo > 0) return fmt::format("{} {}", firstWord(p.engine), p.elo);
    return p.engine;
}

std::string playerPgnName(const TourPlayer& p, const std::string& you) {
    if (p.you) return you;
    if (p.band > 0) return maiaName(p.band);
    return p.engine;
}

Strength tourStrength(const TourPlayer& p, const std::string& maia_model) {
    if (p.band > 0) return {0, 0, p.band, false, maia_model};
    if (p.elo > 0) return {p.elo, 0};
    return {};
}

// ---------------------------------------------------------------------------
// The field

bool maiaNowMaia3(const PlayTournament& t) {
    return !t.maia3 && t.ended == 0 && !t.given_up &&
           std::any_of(t.players.begin(), t.players.end(), [](const TourPlayer& p) { return p.band > 0; });
}

std::vector<TourPlayer> proposeField(int rating, std::span<const FieldEngine> engines, bool maia, int count) {
    std::vector<TourPlayer> out;
    if (count <= 0) return out;
    std::set<int> bands_taken;
    std::set<std::pair<std::string, int>> engines_taken;
    std::size_t next_engine = 0;
    // An engine at `target`: the next one in turn whose range holds it (clamped otherwise), not twice at one strength.
    const auto engineAt = [&](int target) -> std::optional<TourPlayer> {
        for (std::size_t tried = 0; tried < engines.size(); ++tried) {
            const auto& e = engines[(next_engine + tried) % engines.size()];
            int elo       = static_cast<int>(std::lround(target / 50.0)) * 50;
            elo           = std::clamp(elo, e.min, e.max);
            if (std::abs(elo - rating) > TOUR_SPREAD + 50 || engines_taken.contains({e.name, elo})) continue;
            next_engine = (next_engine + tried + 1) % engines.size();
            engines_taken.insert({e.name, elo});
            TourPlayer p;
            p.engine = e.name;
            p.elo    = elo;
            return p;
        }
        return std::nullopt;
    };
    // Maia-3 at `target` (#252), within the spread, at a rating not taken yet.
    const auto bandAt = [&](int target) -> std::optional<TourPlayer> {
        if (!maia) return std::nullopt;
        const int at = maiaRating(target);
        if (bands_taken.contains(at) || std::abs(at - rating) > TOUR_SPREAD + MAIA_RATING_STEP) return std::nullopt;
        bands_taken.insert(at);
        TourPlayer p;
        p.band = at;
        return p;
    };
    for (int i = 0; i < count; ++i) {
        const int target =
            count == 1 ? rating
                       : rating - TOUR_SPREAD + static_cast<int>(std::lround(2.0 * TOUR_SPREAD * i / (count - 1)));
        // An engine first, then Maia, in turn; the other when one cannot fill the place.
        const bool engine_first = i % 2 == 0;
        auto p                  = engine_first ? engineAt(target) : bandAt(target);
        if (!p) p = engine_first ? bandAt(target) : engineAt(target);
        if (p) out.push_back(std::move(*p));
    }
    std::stable_sort(out.begin(), out.end(), [](const TourPlayer& a, const TourPlayer& b) {
        return declaredStrength(a) < declaredStrength(b);
    });
    return out;
}

std::string proposedTourName(int64_t when) {
    static constexpr const char* names[] = {
        N_("Tournament of January"), N_("Tournament of February"), N_("Tournament of March"),
        N_("Tournament of April"),   N_("Tournament of May"),      N_("Tournament of June"),
        N_("Tournament of July"),    N_("Tournament of August"),   N_("Tournament of September"),
        N_("Tournament of October"), N_("Tournament of November"), N_("Tournament of December")};
    const auto tm = localTime(static_cast<std::time_t>(when));
    return TR(names[std::clamp(tm.tm_mon, 0, 11)]);
}

int proposedSwissRounds(int players) { return std::min(5, maxSwissRounds(players)); }

int maxSwissRounds(int players) { return std::max(1, players % 2 == 0 ? players - 1 : players); }

int plannedRounds(const PlayTournament& t) {
    const int n = static_cast<int>(t.players.size());
    if (t.form == TourForm::Swiss) return std::clamp(t.swiss_rounds, 1, maxSwissRounds(n));
    const int cycle = n % 2 == 0 ? n - 1 : n;
    return t.form == TourForm::Double ? 2 * cycle : cycle;
}

int userGames(const PlayTournament& t) {
    const int n = static_cast<int>(t.players.size());
    if (t.form == TourForm::Swiss) return plannedRounds(t);
    return t.form == TourForm::Double ? 2 * (n - 1) : n - 1;
}

// ---------------------------------------------------------------------------
// The pairings

std::vector<TourGame> roundRobinGames(int players, bool twice) {
    std::vector<TourGame> out;
    const auto rounds = study::bergerRounds(players);
    const int cycle   = static_cast<int>(rounds.size());
    for (int c = 0; c < (twice ? 2 : 1); ++c)
        for (int r = 0; r < cycle; ++r)
            for (const auto& board : rounds[static_cast<std::size_t>(r)]) {
                TourGame g;
                g.round = c * cycle + r + 1;
                g.white = c == 0 ? board.white : board.black;
                g.black = c == 0 ? board.black : board.white;
                out.push_back(g);
            }
    return out;
}

std::vector<TourGame> swissColours(const std::vector<std::pair<int, int>>& pairs, int round,
                                   const std::vector<TourGame>& games) {
    // Each player's Whites and Blacks so far, and the colour of their last game (1 White, -1 Black, 0 none).
    std::map<int, int> whites, blacks, last;
    for (const auto& g : games) {
        if (g.bye() || g.forfeit) continue;
        ++whites[g.white];
        ++blacks[g.black];
        last[g.white] = 1;
        last[g.black] = -1;
    }
    // A player's preference: 1 White, -1 Black, 0 none; and how strong it is (the difference of their counts).
    const auto preference = [&](int p) {
        const int d = whites[p] - blacks[p];
        if (d != 0) return std::make_pair(d < 0 ? 1 : -1, std::abs(d));
        return std::make_pair(-last[p], 0);
    };
    std::vector<TourGame> out;
    for (std::size_t board = 0; board < pairs.size(); ++board) {
        const auto [a, b]         = pairs[board];  // `a` the higher placed
        const auto [pa, strong_a] = preference(a);
        const auto [pb, strong_b] = preference(b);
        bool a_white;
        if (pa == 0 && pb == 0)
            a_white = board % 2 == 0;  // the first round: the higher placed White on the first board, then in turn
        else if (pa != pb)
            a_white = pa == 1 || pb == -1;  // both granted, or the one who has a preference
        else if (strong_a != strong_b)
            a_white = (strong_a > strong_b) == (pa == 1);  // the stronger preference
        else
            a_white = pa == 1;  // the higher placed's
        TourGame g;
        g.round = round;
        g.white = a_white ? a : b;
        g.black = a_white ? b : a;
        out.push_back(g);
    }
    return out;
}

void pairStart(PlayTournament& t, std::mt19937& rng) {
    t.games.clear();
    const int n = static_cast<int>(t.players.size());
    if (t.form != TourForm::Swiss) {
        t.games = roundRobinGames(n, t.form == TourForm::Double);
        std::map<int, int> starts;
        for (auto& g : t.games) {
            if (!starts.contains(g.round)) starts[g.round] = roundStart(t, rng);
            g.chess960 = starts[g.round];
        }
        return;
    }
    (void)pairNext(t, rng);
}

bool pairNext(PlayTournament& t, std::mt19937& rng) {
    if (t.form != TourForm::Swiss || t.given_up) return false;
    const int paired = pairedRounds(t);
    if (paired >= plannedRounds(t)) return false;
    if (std::any_of(t.games.begin(), t.games.end(), [](const TourGame& g) { return !g.played(); })) return false;
    std::map<int, double> score;
    std::set<std::pair<int, int>> met;
    std::set<int> had_bye;
    for (const auto& g : t.games) {
        if (g.bye()) {
            had_bye.insert(g.white);
            score[g.white] += 1;
            continue;
        }
        met.insert({std::min(g.white, g.black), std::max(g.white, g.black)});
        if (g.result == "1-0") score[g.white] += 1;
        if (g.result == "0-1") score[g.black] += 1;
        if (g.result == "1/2-1/2") {
            score[g.white] += 0.5;
            score[g.black] += 0.5;
        }
    }
    const auto pairing = tour::swissPairing(seeds(t), score, met, had_bye);
    const int round    = paired + 1;
    const int start    = roundStart(t, rng);
    for (auto g : swissColours(pairing.pairs, round, t.games)) {
        g.chess960 = start;
        t.games.push_back(g);
    }
    for (const int p : pairing.byes) {
        TourGame g;
        g.round  = round;
        g.white  = p;
        g.result = "bye";
        t.games.push_back(g);
    }
    return true;
}

// ---------------------------------------------------------------------------
// Where it stands

std::optional<std::size_t> nextUserGame(const PlayTournament& t) {
    if (t.given_up) return std::nullopt;
    const int you = userIndex(t);
    for (std::size_t i = 0; i < t.games.size(); ++i) {
        const auto& g = t.games[i];
        if (g.has(you) && !g.bye() && !g.played()) return i;
    }
    return std::nullopt;
}

int currentRound(const PlayTournament& t) {
    const int planned = plannedRounds(t);
    if (t.given_up) return planned + 1;
    if (const auto next = nextUserGame(t)) return t.games[*next].round;
    const int paired = pairedRounds(t);
    if (t.form == TourForm::Swiss && paired < planned) return paired + 1;
    return planned + 1;
}

bool shownGame(const PlayTournament& t, const TourGame& game) { return game.round <= currentRound(t); }

bool tourOver(const PlayTournament& t) {
    if (t.given_up) return true;
    if (t.form == TourForm::Swiss && pairedRounds(t) < plannedRounds(t)) return false;
    return std::all_of(t.games.begin(), t.games.end(), [](const TourGame& g) { return g.played(); });
}

std::vector<std::size_t> engineGamesDue(const PlayTournament& t) {
    std::vector<std::size_t> out;
    if (tourOver(t)) return out;
    const int you   = userIndex(t);
    const int limit = currentRound(t) + 1;
    for (std::size_t i = 0; i < t.games.size(); ++i) {
        const auto& g = t.games[i];
        if (g.played() || g.bye() || g.has(you) || g.round > limit) continue;
        out.push_back(i);
    }
    std::stable_sort(out.begin(), out.end(),
                     [&](std::size_t a, std::size_t b) { return t.games[a].round < t.games[b].round; });
    return out;
}

tour::Table tourTable(const PlayTournament& t) {
    tour::TournamentSpec spec;
    spec.name   = t.name;
    spec.format = t.form == TourForm::Swiss ? tour::Format::Swiss : tour::Format::RoundRobin;
    for (std::size_t i = 0; i < t.players.size(); ++i) {
        tour::Participant p;
        p.id          = static_cast<int>(i);
        p.engine.name = playerText(t.players[i]);
        spec.participants.push_back(std::move(p));
    }
    std::vector<tour::GameResult> results;
    std::map<int, int> byes;
    const int current = currentRound(t);
    for (std::size_t i = 0; i < t.games.size(); ++i) {
        const auto& g = t.games[i];
        if (!g.played() || g.round > current) continue;
        if (g.bye()) {
            ++byes[g.white];
            continue;
        }
        tour::GameResult r;
        r.encounter = static_cast<uint32_t>(i);
        r.white     = g.white;
        r.black     = g.black;
        r.result    = g.result;
        results.push_back(std::move(r));
    }
    return tour::computeTable(spec, results, std::nullopt, byes);
}

int placeOf(const tour::Table& table, int p) {
    for (std::size_t i = 0; i < table.rows.size(); ++i)
        if (table.rows[i].id == p) return static_cast<int>(i) + 1;
    return 0;
}

std::string resultFor(const TourGame& g, int p) {
    if (!g.played()) return {};
    if (g.bye()) return "1";
    if (g.result == "1/2-1/2") return "½";
    const bool white_won = g.result == "1-0";
    return (g.white == p) == white_won ? "1" : "0";
}

std::string resultText(const std::string& result) { return result == "1/2-1/2" ? std::string("½-½") : result; }

std::string roundOrdinal(int round) {
    const int tens = round % 100, units = round % 10;
    if (round == 1) return TR("1st");  // apart from 21st: some languages write the first otherwise (French "1er")
    if (units == 1 && tens != 11) return trf("{}st", round);
    if (units == 2 && tens != 12) return trf("{}nd", round);
    if (units == 3 && tens != 13) return trf("{}rd", round);
    return trf("{}th", round);
}

std::string roundWaitText(const PlayTournament& t, int round, const std::function<bool(std::size_t)>& playing) {
    const int you = userIndex(t);
    std::vector<std::string> done;
    int going = 0, waiting = 0, others = 0;
    for (std::size_t i = 0; i < t.games.size(); ++i) {
        const auto& g = t.games[i];
        if (g.round != round || g.bye() || g.has(you)) continue;
        ++others;
        if (g.played())
            done.push_back(resultText(g.result));
        else if (playing && playing(i))
            ++going;
        else
            ++waiting;
    }
    if (others == 0) return {};
    const auto list = [&] {
        std::string s;
        for (const auto& r : done) s += (s.empty() ? "" : ", ") + r;
        return s;
    };
    if (static_cast<int>(done.size()) == others)
        return trn("{0} other game of the round is finished ({1})",
                   "the {0} other games of the round are finished ({1})", static_cast<uint64_t>(others), others,
                   list());
    std::vector<std::string> parts;
    if (!done.empty())
        parts.push_back(trn("{0} finished ({1})", "{0} finished ({1})", done.size(), done.size(), list()));
    if (going > 0) parts.push_back(trn("{} being played", "{} being played", static_cast<uint64_t>(going), going));
    if (waiting > 0)
        parts.push_back(
            trn("{} waiting for a free core", "{} waiting for a free core", static_cast<uint64_t>(waiting), waiting));
    std::string out;
    for (const auto& p : parts) out += (out.empty() ? "" : ", ") + p;
    return trn("{0} other game of the round: {1}", "{0} other games of the round: {1}", static_cast<uint64_t>(others),
               others, out);
}

// ---------------------------------------------------------------------------
// The user's games

int opponentOf(const TourGame& game, int you) { return game.white == you ? game.black : game.white; }

PlaySettings tourPlaySettings(const PlayTournament& t, const TourGame& game, const PlaySettings& play) {
    PlaySettings s  = play;
    const int you   = userIndex(t);
    const int other = opponentOf(game, you);
    const auto& opp = t.players.at(static_cast<std::size_t>(other));
    s.way           = opp.band > 0 ? PlayWay::Human : PlayWay::Engine;
    s.band          = opp.band;
    if (opp.band <= 0) {
        s.engine         = opp.engine;
        s.variant_engine = opp.engine;
        s.method         = StrengthMode::Elo;
        s.full           = opp.elo <= 0;
        if (opp.elo > 0) s.elo = opp.elo;
    }
    s.at_level        = false;
    s.colour          = game.white == you ? 0 : 1;
    s.clock           = t.clock;
    s.same_clock      = true;
    s.engine_clock    = t.clock;
    s.fixed_too       = t.fixed_too;
    s.rules           = t.rules;
    s.chess960_number = game.chess960;
    s.pawn_game.clear();
    s.from_board = false;
    s.handicap   = Handicap::None;
    s.goal       = PlayGoal::None;
    s.openings   = Openings::Own;
    s.count      = t.count;
    if (s.way != PlayWay::Engine) s.ponder = false;
    return s;
}

NotCounted tourCountWhy(const PlayTournament& t, const TourGame& game, const std::string& maia_model) {
    const int you   = userIndex(t);
    const int other = opponentOf(game, you);
    if (other < 0 || static_cast<std::size_t>(other) >= t.players.size()) return NotCounted::Unfinished;
    const auto s = tourPlaySettings(t, game, PlaySettings{});
    return whyNotCounted(countFacts(s, tourStrength(t.players[static_cast<std::size_t>(other)], maia_model),
                                    rulesStartFen(t.rules, game.chess960), t.rules == study::Variant::Chess960));
}

void setTourTags(ReplayGame& game, const PlayTournament& t, const TourGame& g, std::optional<int> you_rating) {
    setTag(game, "Event", t.name);
    setTag(game, "Round", std::to_string(g.round));
    for (const auto& [tag, p] :
         {std::make_pair(std::string("WhiteElo"), g.white), std::make_pair(std::string("BlackElo"), g.black)}) {
        if (p < 0 || static_cast<std::size_t>(p) >= t.players.size()) continue;
        const auto& player = t.players[static_cast<std::size_t>(p)];
        const int elo      = player.you ? you_rating.value_or(0) : declaredStrength(player);
        if (elo > 0)
            setTag(game, tag, std::to_string(elo));
        else
            removeTag(game, tag);
    }
}

void recordTourGame(PlayTournament& t, std::size_t game, const std::string& result, const std::string& reason,
                    bool fault, int64_t now, std::mt19937& rng) {
    if (game >= t.games.size() || (result != "1-0" && result != "0-1" && result != "1/2-1/2")) return;
    auto& g  = t.games[game];
    g.result = result;
    g.reason = reason;
    g.fault  = fault;
    g.at     = now;
    (void)pairNext(t, rng);  // a Swiss's next round, once this one is over
    if (tourOver(t) && t.ended == 0) t.ended = now;
}

GiveUpPreview giveUpPreview(const PlayTournament& t) {
    GiveUpPreview out;
    const int you = userIndex(t);
    for (std::size_t i = 0; i < t.games.size(); ++i) {
        const auto& g = t.games[i];
        if (g.played() || g.bye()) continue;
        (g.has(you) ? out.lost : out.unplayed).push_back(i);
    }
    if (t.form == TourForm::Swiss) out.unpaired = std::max(0, plannedRounds(t) - pairedRounds(t));
    auto after = t;
    giveUp(after, 0);
    out.after = tourTable(after);
    return out;
}

void giveUp(PlayTournament& t, int64_t now) {
    if (t.given_up) return;
    const int you = userIndex(t);
    for (auto& g : t.games) {
        if (g.played() || g.bye() || !g.has(you)) continue;
        g.result  = g.white == you ? "0-1" : "1-0";
        g.reason  = "given up";
        g.forfeit = true;
        g.at      = now;
    }
    t.given_up = true;
    t.ended    = now;
}

// ---------------------------------------------------------------------------
// Its file

fs::path tournamentsFolder(const fs::path& play) { return play / "tournaments"; }

bool writePlayTournament(const fs::path& play, const PlayTournament& t, std::string* error) {
    const auto folder = tournamentsFolder(play);
    std::error_code ec;
    fs::create_directories(folder, ec);
    return writeJson(folder / (t.id + ".json"), nlohmann::json(t), error);
}

namespace {

// Whether what was read holds together: the user first among its players (and once), its games' players and rounds in
// range.
bool wellFormed(const PlayTournament& t) {
    if (t.id.empty() || t.players.size() < 2 || t.players.size() > static_cast<std::size_t>(TOUR_MAX_PLAYERS) ||
        !t.players[0].you ||
        std::count_if(t.players.begin(), t.players.end(), [](const TourPlayer& p) { return p.you; }) != 1)
        return false;
    const int n = static_cast<int>(t.players.size());
    for (const auto& p : t.players)
        if (!p.you && p.band <= 0 && p.engine.empty()) return false;
    for (const auto& g : t.games) {
        if (g.round < 1 || g.white < 0 || g.white >= n || g.black >= n || g.white == g.black) return false;
        if (!g.result.empty() && g.result != "1-0" && g.result != "0-1" && g.result != "1/2-1/2" && g.result != "bye")
            return false;
    }
    return true;
}

}  // namespace

TournamentsRead readPlayTournaments(const fs::path& play) {
    TournamentsRead out;
    const auto folder = tournamentsFolder(play);
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return out;
    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(folder, ec))
        if (entry.path().extension() == ".json") files.push_back(entry.path());
    std::sort(files.begin(), files.end());
    for (const auto& file : files) {
        std::optional<PlayTournament> read;
        {
            std::ifstream in(file, std::ios::binary);
            const auto j = nlohmann::json::parse(in, nullptr, false);
            if (!j.is_discarded() && j.is_object()) {
                // A version to come: left as it is, for the program that wrote it.
                if (const auto v = j.find("version"); v != j.end() && v->is_number_integer() && v->get<int>() > 1)
                    continue;
                try {
                    auto t = j.get<PlayTournament>();
                    if (t.id.empty()) t.id = file.stem().string();
                    if (wellFormed(t)) read = std::move(t);
                } catch (const std::exception&) {
                }
            }
        }
        if (read) {
            out.tournaments.push_back(std::move(*read));
            continue;
        }
        // Set aside, under a name of its own, so that it is said once and never read again.
        auto aside = fs::path(file.string() + ".unreadable");
        for (int n = 2; fs::exists(aside, ec); ++n) aside = fs::path(file.string() + ".unreadable" + std::to_string(n));
        fs::rename(file, aside, ec);
        out.set_aside.push_back(ec ? file : aside);
    }
    std::stable_sort(out.tournaments.begin(), out.tournaments.end(),
                     [](const PlayTournament& a, const PlayTournament& b) { return a.started < b.started; });
    return out;
}

std::string newTournamentId(const fs::path& play, int64_t now) {
    const auto tm = localTime(static_cast<std::time_t>(now));
    char stamp[32];
    std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &tm);
    std::string id = fmt::format("tournament-{}", stamp);
    std::error_code ec;
    const auto folder = tournamentsFolder(play);
    for (int n = 2; fs::exists(folder / (id + ".json"), ec); ++n) id = fmt::format("tournament-{}-{}", stamp, n);
    return id;
}

// ---------------------------------------------------------------------------
// The engines' games among themselves

EngineEntry tourEngineEntry(EngineEntry engine, const TourPlayer& player) {
    applyStrength(engine, tourStrength(player));
    const auto has = [&](const std::string& name) {
        return std::any_of(engine.uci_options.begin(), engine.uci_options.end(),
                           [&](const UciOptionInfo& o) { return o.name == name; });
    };
    if (has("Threads") || engine.option("Threads")) engine.setOption("Threads", "1");
    // Its hash: 64 MB at most, several games being played at once.
    int hash = 0;
    if (const auto* set = engine.option("Hash")) {
        hash = std::atoi(set->c_str());
    } else {
        for (const auto& o : engine.uci_options)
            if (o.name == "Hash") hash = std::atoi(o.default_value.c_str());
    }
    if (hash > 64) engine.setOption("Hash", "64");
    return engine;
}

BoardMatchSetup tourEngineSetup(const PlayTournament& t, const TourGame& game, const TourEngines::Seat& white,
                                const TourEngines::Seat& black) {
    BoardMatchSetup s;
    s.first        = white.entry.name;
    s.second       = black.entry.name;
    s.first_clock  = TOUR_ENGINE_CLOCK;
    s.second_clock = TOUR_ENGINE_CLOCK;
    s.human        = -1;
    s.event        = t.name;
    s.round        = std::to_string(game.round);
    if (study::lichessVariant(t.rules)) {
        s.variant = t.rules;  // its own start
    } else if (t.rules == study::Variant::Chess960) {
        s.chess960 = true;
        s.fen      = rulesStartFen(t.rules, game.chess960);
    } else {
        s.fen = std::string(chess::constants::STARTPOS);
    }
    s.computed = {white.computed, black.computed};
    return s;
}

std::vector<TourEngines::Finished> TourEngines::poll(const std::vector<PlayTournament>& tournaments,
                                                     const Resolve& resolve, int free, bool hold) {
    std::vector<Finished> out;
    // Those that ended.
    for (auto it = running_.begin(); it != running_.end();) {
        auto& r = *it;
        (void)r.match->state(r.state, r.version);
        if (r.state.running) {
            ++it;
            continue;
        }
        r.match->reap();
        Finished f;
        f.tournament = r.tournament;
        f.game       = r.game;
        if (!r.state.finished.empty()) {
            f.pgn    = r.state.finished.back();
            f.result = f.pgn.result;
            f.reason = f.pgn.final_comment;
        }
        if (r.state.failed >= 0) {
            // A player that could not start, crashed, played an illegal move or stopped answering between two games:
            // it loses (its first player has White).
            f.result = r.state.failed == 0 ? "0-1" : "1-0";
            f.fault  = true;
            if (!r.state.error.empty()) f.reason = r.state.error;
        } else if (f.result != "1-0" && f.result != "0-1" && f.result != "1/2-1/2") {
            f.error = r.state.error.empty() ? std::string(TR("stopped")) : r.state.error;
            f.result.clear();
        }
        for (const auto& [k, v] : r.tagged.headers) setTag(f.pgn, k, v);
        for (const auto& k : {"WhiteElo", "BlackElo"})
            if (r.tagged.header(k).empty()) removeTag(f.pgn, k);
        out.push_back(std::move(f));
        it = running_.erase(it);
    }
    held_ = hold;
    waiting_.clear();
    if (hold) {
        // A game on Lichess (R17): nothing of the engines' meanwhile; those being played are played again after it.
        stopAll();
        return out;
    }
    for (const auto& t : tournaments) {
        int waiting = 0;
        for (const auto i : engineGamesDue(t)) {
            // Being played, or ended in this poll (its result recorded once it is returned).
            if (playing(t.id, i) || std::any_of(out.begin(), out.end(),
                                                [&](const Finished& f) { return f.tournament == t.id && f.game == i; }))
                continue;
            if (static_cast<int>(running_.size()) >= TOUR_PARALLEL || free <= 0) {
                ++waiting;
                continue;
            }
            const auto& g = t.games[i];
            const auto w  = resolve(t, t.players[static_cast<std::size_t>(g.white)]);
            const auto b  = resolve(t, t.players[static_cast<std::size_t>(g.black)]);
            // A player that cannot play (no longer in the library, its network gone): it loses, White first.
            const auto lost = [&](bool white_lost, const std::string& why) {
                Finished f;
                f.tournament = t.id;
                f.game       = i;
                f.result     = white_lost ? "0-1" : "1-0";
                f.reason     = why;
                f.fault      = true;
                setTourTags(f.pgn, t, g, std::nullopt);
                out.push_back(std::move(f));
            };
            if (!w.error.empty() || !b.error.empty()) {
                lost(!w.error.empty(), !w.error.empty() ? w.error : b.error);
                continue;
            }
            Running r;
            r.tournament = t.id;
            r.game       = i;
            r.paired     = g;
            r.match      = std::make_unique<BoardMatch>();
            setTourTags(r.tagged, t, g, std::nullopt);
            std::string error;
            if (!r.match->start(w.entry, b.entry, tourEngineSetup(t, g, w, b), {}, error)) {
                // Its program missing: the first one checked is White's.
                std::error_code ec;
                const bool white_missing =
                    !w.computed && w.entry.machine.empty() && !std::filesystem::is_regular_file(w.entry.cmd, ec);
                lost(white_missing, error);
                continue;
            }
            free -= std::max(1, r.match->threads());
            running_.push_back(std::move(r));
        }
        if (waiting > 0) waiting_.emplace_back(t.id, waiting);
    }
    return out;
}

void TourEngines::stop(const std::string& tournament) {
    for (auto it = running_.begin(); it != running_.end();) {
        if (it->tournament != tournament) {
            ++it;
            continue;
        }
        it->match->stop();
        it = running_.erase(it);
    }
    std::erase_if(waiting_, [&](const auto& w) { return w.first == tournament; });
}

void TourEngines::stopAll() {
    for (auto& r : running_) r.match->stop();
    running_.clear();
    waiting_.clear();
}

bool TourEngines::playing(const std::string& tournament, std::size_t game) const {
    return std::any_of(running_.begin(), running_.end(),
                       [&](const Running& r) { return r.tournament == tournament && r.game == game; });
}

int TourEngines::playingCount(const std::string& tournament) const {
    return static_cast<int>(std::count_if(running_.begin(), running_.end(), [&](const Running& r) {
        return tournament.empty() || r.tournament == tournament;
    }));
}

int TourEngines::waitingCount(const std::string& tournament) const {
    int n = 0;
    for (const auto& [id, count] : waiting_)
        if (tournament.empty() || id == tournament) n += count;
    return n;
}

}  // namespace fcg
