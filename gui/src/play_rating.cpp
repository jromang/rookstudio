#include "play_rating.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <sstream>

#include <fmt/include/fmt/format.h>
#include <study/game_tree.hpp>

#include "i18n.hpp"

namespace fcg {

namespace {

// A FEN's first four fields (the men, the side to move, the castling rights, the en passant square).
std::string placementOf(const std::string& fen) {
    std::istringstream in(fen);
    std::string out, field;
    for (int i = 0; i < 4 && in >> field; ++i) out += (out.empty() ? "" : " ") + field;
    return out;
}

bool initialPosition(const std::string& fen) {
    return fen.empty() || placementOf(fen) == placementOf(std::string(chess::constants::STARTPOS));
}

// Two time controls the same as the game writes them (TimeControl, TimeDelay).
bool sameControl(const GameClock& a, const GameClock& b) {
    return pgnTimeControl(a) == pgnTimeControl(b) && pgnTimeDelay(a) == pgnTimeDelay(b);
}

void setTag(ReplayGame& game, const std::string& key, const std::string& value) {
    std::erase_if(game.headers, [&](const auto& h) { return h.first == key; });
    game.headers.emplace_back(key, value);
}

}  // namespace

// ---------------------------------------------------------------------------
// What counts

CountFacts countFacts(const KeptGame& kept) {
    CountFacts f;
    f.way       = kept.settings.way;
    f.strength  = kept.strength;
    f.clocks    = kept.clocks;
    f.start_fen = kept.start_fen;
    f.chess960  = kept.chess960;
    f.goal      = kept.settings.goal;
    f.handicap  = kept.settings.handicap;
    f.variant   = kept.variant;
    return f;
}

CountFacts countFacts(const PlaySettings& s, const Strength& strength, const std::string& start_fen, bool chess960) {
    CountFacts f;
    f.way       = s.way;
    f.strength  = strength;
    f.clocks    = playClocks(s, true);
    f.start_fen = start_fen;
    f.chess960  = chess960;
    f.goal      = s.goal;
    f.handicap  = s.handicap;
    f.variant   = study::lichessVariant(s.rules) ? s.rules : study::Variant::Standard;
    return f;
}

NotCounted whyNotCounted(const CountFacts& f) {
    // The rules (#215): a variant's game is no chess game, which the rating is about.
    if (study::lichessVariant(f.variant)) return NotCounted::Variant;
    // The opponent: a declared strength.
    if (f.way == PlayWay::Practical || f.strength.practical) return NotCounted::Practical;
    if (f.way == PlayWay::Tactics) return NotCounted::Tactics;
    if (f.way == PlayWay::Human || f.strength.maia > 0) {
        // Maia-3 (#252): at its strength measured against engines, a model measured (#253). A model not said yet is
        // the one that plays, said when the game starts or resumes (a game kept against Maia 1 before #252 too).
        const auto& model = f.strength.maia_model;
        if (f.strength.maia <= 0 || (!model.empty() && !maia3Strength(f.strength.maia, model)))
            return NotCounted::Human;
    } else if (f.strength.elo <= 0) {
        if (f.strength.nodes > 0) return NotCounted::Nodes;
        return f.strength.full() ? NotCounted::FullStrength : NotCounted::Uncalibrated;
    }
    // The game: as it comes, from the start.
    if (f.goal != PlayGoal::None) return NotCounted::Goal;
    if (f.handicap != Handicap::None) return NotCounted::Handicap;
    if (f.chess960 || !initialPosition(f.start_fen)) return NotCounted::Position;
    // The clocks: one each, the same, long enough.
    if (f.clocks[0].none || f.clocks[1].none) return NotCounted::NoClock;
    if (!sameControl(f.clocks[0], f.clocks[1])) return NotCounted::Unequal;
    if (clockEstimateS(f.clocks[0]) < COUNT_LEAST_S) return NotCounted::Short;
    return NotCounted::None;
}

namespace {

// Maia-3's strength against Gaia 4.5.1 set by its UCI_Elo, at 15 + 10 (#253, measured on 2026-12-14,
// docs/design/study.md): what each setting from 600 to 2600, by 100, counts for, at temperature 1 (MAIA_TEMPERATURE).
constexpr int MAIA3_LOW = 600, MAIA3_STEP = 100;
constexpr std::array<int, 21> MAIA3_5M  = {600,  750,  900,  1020, 1140, 1230, 1260, 1280, 1310, 1330, 1360,
                                           1380, 1410, 1440, 1470, 1500, 1530, 1540, 1550, 1560, 1570};
constexpr std::array<int, 21> MAIA3_23M = {600,  780,  960,  1050, 1140, 1260, 1290, 1310, 1340, 1360, 1400,
                                           1440, 1470, 1510, 1540, 1580, 1610, 1610, 1610, 1610, 1610};

}  // namespace

std::optional<int> maia3Strength(int rating, std::string_view model) {
    const auto* table = model == "5M" ? &MAIA3_5M : model == "23M" ? &MAIA3_23M : nullptr;
    if (!table || rating <= 0) return std::nullopt;
    const int last = static_cast<int>(table->size()) - 1;
    const int held = std::clamp(rating, MAIA3_LOW, MAIA3_LOW + last * MAIA3_STEP) - MAIA3_LOW;
    const int i    = std::min(held / MAIA3_STEP, last - 1);
    const double t = static_cast<double>(held - i * MAIA3_STEP) / MAIA3_STEP;
    const double v = (*table)[static_cast<std::size_t>(i)] +
                     t * ((*table)[static_cast<std::size_t>(i) + 1] - (*table)[static_cast<std::size_t>(i)]);
    return static_cast<int>(std::lround(v / 10.0)) * 10;
}

int countedStrength(const Strength& strength) {
    if (strength.maia <= 0) return std::max(strength.elo, 0);
    const auto& model = strength.maia_model;
    return maia3Strength(strength.maia, model.empty() ? MAIA3_COUNTED_DEFAULT : std::string_view(model)).value_or(0);
}

double clockEstimateS(const GameClock& c) {
    if (c.none) return 0;
    if (c.move_s > 0) return ESTIMATE_MOVES * c.move_s;
    const auto periods = clockPeriods(c);
    double total       = 0;
    int left           = ESTIMATE_MOVES;
    for (std::size_t i = 0; left > 0; ++i) {
        // Past the last period, which counts moves: it repeats.
        const auto& p = periods[std::min(i, periods.size() - 1)];
        const int n   = p.moves > 0 ? std::min(p.moves, left) : left;
        total += p.base_s + n * p.inc_s;
        left -= n;
    }
    return total;
}

bool countedEnd(const ReplayGame& game, bool chess960, const std::string& you, const std::string& engine) {
    if (game.result != "1-0" && game.result != "0-1" && game.result != "1/2-1/2") return false;
    // By the rules: the last position says it.
    if (boardAt(game, chess960, static_cast<int>(game.moves.size())).isGameOver().second != chess::GameResult::NONE)
        return true;
    // Else as the game's loop wrote it.
    const auto& why = game.final_comment;
    return why == trf("{} resigns", you) || why == TR("draw by agreement") || why == trf("{} loses on time", you) ||
           why == trf("{} loses on time", engine);
}

NotCounted countGame(KeptGame& kept, bool ticked) {
    kept.counted = false;
    auto why     = whyNotCounted(countFacts(kept));
    if (why == NotCounted::None && !ticked) why = NotCounted::Unchecked;
    if (why != NotCounted::None) return why;
    kept.counted            = true;
    kept.settings.takebacks = false;
    kept.settings.hints     = false;
    kept.settings.warn      = false;
    kept.settings.remarks   = false;  // the opponent's remarks (#220)
    return NotCounted::None;
}

bool recountKeptGame(KeptGame& kept, const PlaySettings& page) {
    if (!kept.counted || whyNotCounted(countFacts(kept)) == NotCounted::None) return false;
    kept.counted            = false;
    kept.settings.takebacks = page.takebacks;
    kept.settings.hints     = page.hints;
    kept.settings.warn      = page.warn;
    kept.settings.remarks   = page.remarks;
    return true;
}

std::string aidLocked(const KeptGame& game, PlayAid aid) {
    if (!game.counted) return {};
    switch (aid) {
        case PlayAid::Takeback:
            return TR("No takeback in a counted game: it counts for your rating against engines");
        case PlayAid::Hint:
            return TR("No hint in a counted game: it counts for your rating against engines");
        case PlayAid::Warning:
            return TR("No warning before a losing move in a counted game");
        case PlayAid::ShowAids:
            return TR("A counted game: the analysis, the tree, the tables and the assistant come back with the result");
        case PlayAid::Remarks:
            return TR("No remarks from the opponent in a counted game: it counts for your rating against engines");
    }
    return {};
}

std::string countText(NotCounted why, PlayWay way, int strength, const std::string& engine, bool remarks) {
    // Unticked with its remarks asked for (#220): they are why it does not count.
    if (why == NotCounted::Unchecked && remarks) return TR("Not counted: its remarks during the game are an aid.");
    switch (why) {
        case NotCounted::None:
        case NotCounted::Unchecked:
            // What locking the aids means is said by the handicap's and the aids' cards: here only what counts.
            // Maia-3 (#253): its rating, a Lichess one, and what it counts for on the engines' scale.
            if (way == PlayWay::Human)
                return trf(
                    "Maia-3 at {0} plays like players rated {0}; your game counts for {1} against engines (its "
                    "strength measured against an engine set by its Elo).",
                    strength, countedStrength(Strength{0, 0, strength, false, engine}));
            return trf("{} counts for {}, the Elo it is set to (UCI_Elo).", engine, strength);
        case NotCounted::Human:
            return engine.empty()
                       ? std::string(TR("Not counted: this model of Maia-3 is not measured against engines; the 5M and "
                                        "the 23M are."))
                       : trf("Not counted: Maia-3's {} model is not measured against engines; the 5M and the 23M are.",
                             engine);
        case NotCounted::Variant:
            return TR("Not counted: your rating against engines is a chess rating; a variant's game is not counted.");
        case NotCounted::FullStrength:
        case NotCounted::Practical:
            return TR("Not counted: at full strength, its strength is not known on your scale.");
        case NotCounted::Uncalibrated:
            return TR("This setting has no measured Elo. The game will not count for your rating.");
        case NotCounted::Nodes:
            return trf(
                "Not counted: {} plays a number of nodes a move, not an Elo: its strength is not known on your "
                "scale.",
                engine);
        case NotCounted::Tactics:
            return TR("Not counted: it errs on purpose, as in a game with a goal or a handicap.");
        case NotCounted::Goal:
            return TR("Not counted: a position played with a goal.");
        case NotCounted::Handicap:
            return TR("Not counted: a game with a handicap.");
        case NotCounted::Position:
            return TR("Not counted: the game does not start from the initial position.");
        case NotCounted::NoClock:
            return TR("Not counted: you would play without a clock.");
        case NotCounted::Unequal:
            return TR("Not counted: the two time controls differ (unequal time is a handicap).");
        case NotCounted::Short:
            return TR(
                "Not counted: under 3 minutes a player (a time control is measured as its base plus 40 times "
                "its increment).");
        case NotCounted::Unfinished:
            return TR("Not counted: the game did not end with a result.");
    }
    return {};
}

std::string countTip(NotCounted why, PlayWay way, bool remarks) {
    if (why == NotCounted::Human)
        return TR(
            "A game against Maia-3's 5M or 23M model counts, as does one against an engine set by its Elo "
            "(UCI_Elo).");
    if (way != PlayWay::Human || (why != NotCounted::None && (why != NotCounted::Unchecked || remarks))) return {};
    // #253's measure (docs/design/study.md): each setting's performance against Gaia 4.5.1 set by its UCI_Elo.
    return TR(
        "Measured against Gaia 4.5.1 set by its Elo, at 15 + 10: known to within 40 to 50 points, 100 below 1100. "
        "Above 2200 a higher setting adds little; Stockfish, set by its Elo too, rates it 80 to 180 points lower.");
}

// ---------------------------------------------------------------------------
// The rating

study::glicko2::Rating startingEngineRating(std::optional<int> lichess_rapid) {
    return {lichess_rapid && *lichess_rapid > 0 ? static_cast<double>(*lichess_rapid) : 1500.0, START_DEVIATION,
            START_VOLATILITY};
}

namespace {

study::glicko2::Rating rated(const study::glicko2::Rating& before, int opponent, int score) {
    const study::glicko2::Game game{static_cast<double>(opponent), OPPONENT_DEVIATION,
                                    score > 0   ? 1.0
                                    : score < 0 ? 0.0
                                                : 0.5};
    return study::glicko2::rate(before, std::span(&game, 1));
}

}  // namespace

EngineRating engineRating(const std::vector<PlayedGame>& games) {
    EngineRating out;
    out.glicko = startingEngineRating(std::nullopt);
    for (std::size_t i = 0; i < games.size(); ++i) {
        const auto& g = games[i];
        if (!g.rated.on || g.rated.opponent <= 0) continue;
        const auto score = userScore(g);
        if (!score) continue;
        // The start: the first counted game's rating before it, a new player's deviation.
        if (out.games.empty())
            out.glicko = {g.rated.before > 0 ? g.rated.before : 1500.0, START_DEVIATION, START_VOLATILITY};
        RatedGame r;
        r.line      = i;
        r.at        = g.at;
        r.engine    = g.engine;
        r.opponent  = g.rated.opponent;
        r.white     = g.white;
        r.score     = *score;
        r.clock     = g.rated.clock;
        r.before    = out.glicko.rating;
        r.database  = g.database;
        r.key       = g.key;
        r.game      = g.rated.game;
        out.glicko  = rated(out.glicko, r.opponent, r.score);
        r.after     = out.glicko.rating;
        r.deviation = out.glicko.deviation;
        if (r.score > 0) ++out.won;
        if (r.score == 0) ++out.drawn;
        if (r.score < 0) ++out.lost;
        out.games.push_back(std::move(r));
    }
    return out;
}

RatedRecord rateCountedGame(const EngineRating& now, std::optional<int> lichess_rapid, int opponent, int score,
                            const GameClock& clock) {
    const auto before = now.rated() ? now.glicko : startingEngineRating(lichess_rapid);
    const auto after  = rated(before, opponent, score);
    RatedRecord r;
    r.on        = true;
    r.opponent  = opponent;
    r.before    = before.rating;
    r.after     = after.rating;
    r.deviation = after.deviation;
    r.clock     = clock;
    return r;
}

std::size_t firstShown(const EngineRating& rating, int64_t now, int days) {
    if (days <= 0) return 0;
    const int64_t since = now - static_cast<int64_t>(days) * 86400;
    std::size_t i       = 0;
    while (i < rating.games.size() && rating.games[i].at < since) ++i;
    return i;
}

std::optional<double> ratingChange(const EngineRating& rating, int64_t now, int days) {
    const auto first = firstShown(rating, now, days);
    if (first >= rating.games.size()) return std::nullopt;
    return rating.glicko.rating - rating.games[first].before;
}

bool homeShowsRating(const EngineRating& rating) { return static_cast<int>(rating.games.size()) >= HOME_RATED_GAMES; }

int shownRating(double rating) { return static_cast<int>(std::lround(rating)); }

std::string ratingDelta(double delta) {
    const auto d = std::lround(delta);
    if (d > 0) return fmt::format("+{}", d);
    if (d < 0) return fmt::format("−{}", -d);
    return "0";
}

// ---------------------------------------------------------------------------
// At your level

LevelRating levelRating(const EngineRating& rating, std::optional<int> lichess_rapid) {
    if (rating.rated()) return {shownRating(rating.glicko.rating), LevelRating::From::Engines};
    if (lichess_rapid && *lichess_rapid > 0) return {*lichess_rapid, LevelRating::From::Lichess};
    return {1500, LevelRating::From::Default};
}

LevelElo levelElo(int rating, const EloRange& range) {
    const int elo = std::clamp(rating, range.min, range.max);
    return {elo, elo != rating};
}

// ---------------------------------------------------------------------------
// The saved game

void setRatedTags(ReplayGame& game, bool user_white, double before, int opponent) {
    const auto you = std::to_string(shownRating(before)), them = std::to_string(opponent);
    setTag(game, "WhiteElo", user_white ? you : them);
    setTag(game, "BlackElo", user_white ? them : you);
}

}  // namespace fcg
