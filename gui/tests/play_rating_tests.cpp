// The user's rating against engines (#217): the rule of what counts, each condition alone; the end that counts; the
// aids a counted game locks and its pause hiding the board; Maia-3's games counted at its strength measured against
// engines (#253): the table by model, its words, a counted game rated as against an engine at that Elo, the value kept
// with the game, the games not counted before left so, a counted game kept against Maia 1 counted at the table, Maia
// 1's counted lines kept in the rating; Glicko-2 against declared strengths, its start; the rating recomputed from
// play/games.jsonl, the lines written before unchanged and not counted; "At your level" and the band proposed;
// play.json; the WhiteElo and BlackElo of a counted game; Home's card; a counted game played against the mock engine by
// the game's loop, and one stopped.

#include <doctest/doctest.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>

#include <json.hpp>

#include "board_game.hpp"
#include "board_text.hpp"
#include "engine_play.hpp"
#include "i18n.hpp"
#include "maia_play.hpp"
#include "mock_engines.hpp"
#include "play_rating.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;
using namespace std::chrono_literals;
using fcg::test::ScratchDir;

namespace {

const std::string START(chess::constants::STARTPOS);

// A game that counts: an engine set to 1500, 15 + 10 for both, from the initial position.
CountFacts counting() {
    CountFacts f;
    f.way       = PlayWay::Engine;
    f.strength  = {1500, 0};
    f.clocks    = {GameClock{900, 10}, GameClock{900, 10}};
    f.start_fen = START;
    return f;
}

NotCounted withClock(const GameClock& clock) {
    auto f   = counting();
    f.clocks = {clock, clock};
    return whyNotCounted(f);
}

// A game from the start with its moves (UCI), its result and how it ended.
ReplayGame playedGame(const std::vector<std::string>& moves, const std::string& result, const std::string& why) {
    ReplayGame game;
    game.start_fen = START;
    chess::Board board(START);
    for (const auto& uci : moves) {
        ReplayMove m;
        m.move  = chess::uci::uciToMove(board, uci);
        m.mover = board.sideToMove();
        m.san   = chess::uci::moveToSan(board, m.move);
        board.makeMove<true>(m.move);
        game.moves.push_back(m);
    }
    game.result        = result;
    game.final_comment = why;
    return game;
}

// A line of games.jsonl: the user White, ended at `at`.
PlayedGame line(const std::string& result, int64_t at, const RatedRecord& rated = {}) {
    PlayedGame g;
    g.engine   = "Gaia";
    g.strength = "UCI_Elo 1500";
    g.white    = true;
    g.result   = result;
    g.at       = at;
    g.plies    = 40;
    g.rated    = rated;
    return g;
}

// The counted games against `opponents` with their scores, appended one after the other as the Play page does.
void playRated(const fs::path& dir, const std::vector<std::pair<int, int>>& games, int64_t at,
               std::optional<int> lichess = std::nullopt) {
    for (const auto& [opponent, score] : games) {
        const auto now = engineRating(readPlayedGames(dir));
        auto g         = line(score > 0   ? "1-0"
                              : score < 0 ? "0-1"
                                          : "1/2-1/2",
                              at, rateCountedGame(now, lichess, opponent, score, GameClock{900, 10}));
        appendPlayedGame(dir, g);
        at += 3600;
    }
}

}  // namespace

TEST_CASE("play rating: what counts, each condition alone") {
    i18n::setLanguage(i18n::Language::English);
    CHECK(whyNotCounted(counting()) == NotCounted::None);

    // The opponent: a declared strength.
    auto f     = counting();
    f.strength = {};
    CHECK(whyNotCounted(f) == NotCounted::FullStrength);
    f.strength = {0, 1000};
    CHECK(whyNotCounted(f) == NotCounted::Nodes);
    f.strength       = {};
    f.strength.depth = 6;
    CHECK(whyNotCounted(f) == NotCounted::Uncalibrated);
    f.strength        = {};
    f.strength.option = "Strength (sop)";
    f.strength.level  = 60;
    CHECK(whyNotCounted(f) == NotCounted::Uncalibrated);
    f          = counting();
    f.way      = PlayWay::Human;
    f.strength = {0, 0, 1500, false, "5M"};  // Maia-3: at its strength measured against engines (#253)
    CHECK(whyNotCounted(f) == NotCounted::None);
    f.strength = {0, 0, 1500, false, "79M"};  // a model not measured
    CHECK(whyNotCounted(f) == NotCounted::Human);
    f          = counting();
    f.way      = PlayWay::Practical;
    f.strength = {0, 0, 0, true};
    CHECK(whyNotCounted(f) == NotCounted::Practical);
    f     = counting();
    f.way = PlayWay::Tactics;  // at an Elo, but it errs on purpose
    CHECK(whyNotCounted(f) == NotCounted::Tactics);

    // The game.
    f      = counting();
    f.goal = PlayGoal::Hold;
    CHECK(whyNotCounted(f) == NotCounted::Goal);
    f          = counting();
    f.handicap = Handicap::Knight;
    CHECK(whyNotCounted(f) == NotCounted::Handicap);
    f           = counting();
    f.start_fen = "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1";
    CHECK(whyNotCounted(f) == NotCounted::Position);
    f           = counting();
    f.start_fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";  // the move counters aside
    CHECK(whyNotCounted(f) == NotCounted::None);
    f          = counting();
    f.chess960 = true;
    CHECK(whyNotCounted(f) == NotCounted::Position);

    // The clocks: one each, the same, 3 minutes a player at least (base + 40 × increment).
    f        = counting();
    f.clocks = {GameClock{900, 10}, GameClock{600, 10}};
    CHECK(whyNotCounted(f) == NotCounted::Unequal);
    f        = counting();
    f.clocks = {fixedClock(10), noClock()};  // the user without a clock against 10 s a move
    CHECK(whyNotCounted(f) == NotCounted::NoClock);
    CHECK(withClock(GameClock{180, 0}) == NotCounted::None);   // 3 + 0: 180 s
    CHECK(withClock(GameClock{120, 1}) == NotCounted::Short);  // 2 + 1: 160 s
    CHECK(withClock(GameClock{60, 3}) == NotCounted::None);    // 1 + 3: 180 s
    CHECK(withClock(fixedClock(10)) == NotCounted::None);      // 400 s
    CHECK(withClock(fixedClock(4)) == NotCounted::Short);      // 160 s
    CHECK(clockEstimateS(GameClock{180, 2}) == doctest::Approx(260));
    CHECK(clockEstimateS(noClock()) == 0);
    // Periods: each period's time as it comes, within the first 40 moves; a delay spares as an increment does.
    GameClock classical{5400, 0};
    classical.moves = 40;
    classical.more  = {{0, 1800, 30}};
    CHECK(clockEstimateS(classical) == doctest::Approx(5400));
    GameClock quick{60, 0};
    quick.moves = 20;
    quick.more  = {{20, 60, 0}};  // repeated: 20 moves in a minute, then again
    CHECK(clockEstimateS(quick) == doctest::Approx(120));
    CHECK(withClock(quick) == NotCounted::Short);
    GameClock delayed{150, 1};
    delayed.delay = true;
    CHECK(clockEstimateS(delayed) == doctest::Approx(190));
    CHECK(withClock(delayed) == NotCounted::None);

    // The Play page's choice, as its card asks: the user's clock and the engine's, from where the game starts.
    PlaySettings s;
    s.clock = {900, 10};
    CHECK(whyNotCounted(countFacts(s, {1500, 0}, START, false)) == NotCounted::None);
    s.same_clock   = false;
    s.engine_clock = {300, 3};
    CHECK(whyNotCounted(countFacts(s, {1500, 0}, START, false)) == NotCounted::Unequal);
    s.same_clock = true;
    s.clock      = fixedClock(10);
    CHECK(whyNotCounted(countFacts(s, {1500, 0}, START, false)) == NotCounted::NoClock);
    s.fixed_too = true;  // the user 10 s a move too
    CHECK(whyNotCounted(countFacts(s, {1500, 0}, START, false)) == NotCounted::None);

    // The words of each: the mockup's.
    CHECK(countText(NotCounted::Practical, PlayWay::Practical, 0, "Gaia") ==
          "Not counted: at full strength, its strength is not known on your scale.");
    CHECK(countText(NotCounted::Tactics, PlayWay::Tactics, 0, "Gaia").find("errs on purpose") != std::string::npos);
    CHECK(countText(NotCounted::None, PlayWay::Engine, 1540, "Gaia") ==
          "Gaia counts for 1540, the Elo it is set to (UCI_Elo).");
    CHECK(countText(NotCounted::Nodes, PlayWay::Engine, 0, "Toy").find("Toy plays a number of nodes") !=
          std::string::npos);
}

TEST_CASE("play rating: the end that counts: the rules, a resignation, a draw agreed, the clock; not a stop") {
    i18n::setLanguage(i18n::Language::English);
    // Mate on the board.
    CHECK(countedEnd(playedGame({"f2f3", "e7e5", "g2g4", "d8h4"}, "0-1", "checkmate"), false, "You", "Gaia"));
    // A resignation, a draw agreed, a loss on time of either side.
    CHECK(countedEnd(playedGame({"e2e4"}, "0-1", "You resigns"), false, "You", "Gaia"));
    CHECK(countedEnd(playedGame({"e2e4", "e7e5"}, "1/2-1/2", "draw by agreement"), false, "You", "Gaia"));
    CHECK(countedEnd(playedGame({"e2e4"}, "0-1", "You loses on time"), false, "You", "Gaia"));
    CHECK(countedEnd(playedGame({"e2e4", "e7e5"}, "1-0", "Gaia loses on time"), false, "You", "Gaia"));
    // Not: a game stopped, an engine that stopped or played an illegal move, a game too long.
    CHECK_FALSE(countedEnd(playedGame({"e2e4"}, "*", "stopped"), false, "You", "Gaia"));
    CHECK_FALSE(countedEnd(playedGame({"e2e4", "e7e5"}, "1-0", "Gaia's engine stopped"), false, "You", "Gaia"));
    CHECK_FALSE(countedEnd(playedGame({"e2e4", "e7e5"}, "1-0", "illegal move e1e5 by Gaia"), false, "You", "Gaia"));
    CHECK_FALSE(countedEnd(playedGame({"e2e4", "e7e5"}, "1/2-1/2", "game too long"), false, "You", "Gaia"));
    // Another name's resignation is not the user's.
    CHECK_FALSE(countedEnd(playedGame({"e2e4"}, "1-0", "Gaia resigns"), false, "You", "Gaia"));
}

TEST_CASE("play rating: a counted game locks its aids, its pause hides its board; resumed, it still counts") {
    i18n::setLanguage(i18n::Language::English);
    const ScratchDir dir("fcg-play-rating-counted");
    KeptGame k;
    k.settings.takebacks = true;
    k.settings.hints     = true;
    k.settings.warn      = true;
    k.engine             = "Gaia";
    k.strength           = {1500, 0};
    k.start_fen          = START;
    k.clocks             = {GameClock{900, 10}, GameClock{900, 10}};

    // Unticked: not counted, its aids as chosen.
    CHECK(countGame(k, false) == NotCounted::Unchecked);
    CHECK_FALSE(k.counted);
    CHECK(k.settings.takebacks);
    for (const auto aid : {PlayAid::Takeback, PlayAid::Hint, PlayAid::Warning, PlayAid::ShowAids, PlayAid::Remarks})
        CHECK(aidLocked(k, aid).empty());
    CHECK_FALSE(pauseHidesBoard(k, true));

    // Ticked: counted, every aid refused with why, the board hidden during a pause only.
    CHECK(countGame(k, true) == NotCounted::None);
    CHECK(k.counted);
    CHECK_FALSE(k.settings.takebacks);
    CHECK_FALSE(k.settings.hints);
    CHECK_FALSE(k.settings.warn);
    CHECK(aidLocked(k, PlayAid::Takeback).find("No takeback in a counted game") != std::string::npos);
    CHECK(aidLocked(k, PlayAid::Hint).find("No hint in a counted game") != std::string::npos);
    CHECK_FALSE(aidLocked(k, PlayAid::Warning).empty());
    CHECK(aidLocked(k, PlayAid::ShowAids).find("come back with the result") != std::string::npos);
    CHECK_FALSE(aidLocked(k, PlayAid::Remarks).empty());  // the opponent's remarks (#220)
    CHECK(pauseHidesBoard(k, true));
    CHECK_FALSE(pauseHidesBoard(k, false));

    // Kept when RookStudio closes, resumed: still counted, its aids still locked.
    k.moves = {"e2e4"};
    REQUIRE(writeKeptGame(dir, k));
    const auto read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->counted);
    CHECK_FALSE(read->settings.takebacks);
    CHECK(pauseHidesBoard(*read, true));

    // A game that cannot count is not, ticked or not, its aids left as chosen.
    KeptGame handicap          = k;
    handicap.counted           = false;
    handicap.settings          = PlaySettings{};
    handicap.settings.handicap = Handicap::Pawn;
    CHECK(countGame(handicap, true) == NotCounted::Handicap);
    CHECK_FALSE(handicap.counted);
    CHECK(handicap.settings.takebacks);
    CHECK(aidLocked(handicap, PlayAid::Takeback).empty());
}

TEST_CASE("play rating: Maia-3's strength against engines, by model: the table's columns, between them, its ends") {
    // The table decided on 2026-12-14 (#253): the setting, then what it counts for, the 5M and the 23M.
    const std::vector<int> five = {600,  750,  900,  1020, 1140, 1230, 1260, 1280, 1310, 1330, 1360,
                                   1380, 1410, 1440, 1470, 1500, 1530, 1540, 1550, 1560, 1570};
    const std::vector<int> big  = {600,  780,  960,  1050, 1140, 1260, 1290, 1310, 1340, 1360, 1400,
                                   1440, 1470, 1510, 1540, 1580, 1610, 1610, 1610, 1610, 1610};
    for (std::size_t i = 0; i < five.size(); ++i) {
        const int setting = 600 + 100 * static_cast<int>(i);
        CAPTURE(setting);
        CHECK(maia3Strength(setting, "5M") == five[i]);
        CHECK(maia3Strength(setting, "23M") == big[i]);
    }
    // Between two columns, the settings by 50: linear, rounded to 10 (a half up).
    CHECK(maia3Strength(650, "5M") == 680);    // 675
    CHECK(maia3Strength(1150, "5M") == 1250);  // 1245
    CHECK(maia3Strength(1250, "5M") == 1270);
    CHECK(maia3Strength(1950, "5M") == 1460);  // 1455
    CHECK(maia3Strength(2550, "5M") == 1570);  // 1565
    CHECK(maia3Strength(650, "23M") == 690);
    CHECK(maia3Strength(750, "23M") == 870);
    CHECK(maia3Strength(1550, "23M") == 1380);
    CHECK(maia3Strength(2350, "23M") == 1610);
    // Off the steps, the same line.
    CHECK(maia3Strength(1925, "5M") == 1450);  // 1447.5
    // The ends: 600 and 2600, held beyond.
    CHECK(maia3Strength(600, "5M") == 600);
    CHECK(maia3Strength(2600, "5M") == 1570);
    CHECK(maia3Strength(2600, "23M") == 1610);
    CHECK(maia3Strength(500, "5M") == 600);
    CHECK(maia3Strength(3000, "23M") == 1610);
    // Another model, or no rating: none.
    CHECK_FALSE(maia3Strength(1500, "79M"));
    CHECK_FALSE(maia3Strength(1500, ""));
    CHECK_FALSE(maia3Strength(0, "5M"));

    // What the opponent of a counted game counts for: an engine's Elo; Maia-3's by its model, the 5M's when none is
    // said yet.
    CHECK(countedStrength({1500, 0}) == 1500);
    CHECK(countedStrength({0, 0, 1900, false, "5M"}) == 1440);
    CHECK(countedStrength({0, 0, 1900, false, "23M"}) == 1510);
    CHECK(countedStrength({0, 0, 1900}) == 1440);
    CHECK(countedStrength({0, 0, 1900, false, "79M"}) == 0);
    CHECK(countedStrength({}) == 0);
    CHECK(countedStrength({0, 1000}) == 0);
}

TEST_CASE("play rating: Maia-3 counted at its measured strength, its words; a model not measured is not counted") {
    i18n::setLanguage(i18n::Language::English);
    // Maia-3 at any rating, the game otherwise one that counts: counted, both models; a model not measured: not.
    for (const int rating : {600, 1500, 2600})
        for (const char* model : {"5M", "23M"}) {
            auto f     = counting();
            f.way      = PlayWay::Human;
            f.strength = {0, 0, rating, false, model};
            CHECK(whyNotCounted(f) == NotCounted::None);
        }
    auto f     = counting();
    f.way      = PlayWay::Human;
    f.strength = {0, 0, 1500, false, "79M"};
    CHECK(whyNotCounted(f) == NotCounted::Human);
    // The model not said yet (a game kept from before #252, a tournament's line before its start): the one that plays,
    // said then.
    f.strength = {0, 0, 1500};
    CHECK(whyNotCounted(f) == NotCounted::None);
    // The rest of the rule as for an engine: the clock, the start, a handicap, a goal.
    f.strength = {0, 0, 1500, false, "5M"};
    f.clocks   = {GameClock{60, 0}, GameClock{60, 0}};
    CHECK(whyNotCounted(f) == NotCounted::Short);
    f          = counting();
    f.way      = PlayWay::Human;
    f.strength = {0, 0, 1500, false, "5M"};
    f.handicap = Handicap::Knight;
    CHECK(whyNotCounted(f) == NotCounted::Handicap);
    f.handicap  = Handicap::None;
    f.start_fen = "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1";
    CHECK(whyNotCounted(f) == NotCounted::Position);
    // The Play page's choice "Like a human": counted, from the start position at 15 + 10.
    PlaySettings page;
    page.way  = PlayWay::Human;
    page.band = 1900;
    CHECK(whyNotCounted(countFacts(page, {0, 0, 1900, false, "5M"}, START, false)) == NotCounted::None);
    page.goal = PlayGoal::Hold;
    CHECK(whyNotCounted(countFacts(page, {0, 0, 1900, false, "5M"}, START, false)) == NotCounted::Goal);

    // Its words: its rating, a Lichess one, and what the game counts for; ticked or not, the same.
    const std::string at_1900 =
        "Maia-3 at 1900 plays like players rated 1900; your game counts for 1440 against engines (its strength "
        "measured against an engine set by its Elo).";
    CHECK(countText(NotCounted::None, PlayWay::Human, 1900, "5M") == at_1900);
    CHECK(countText(NotCounted::Unchecked, PlayWay::Human, 1900, "5M") == at_1900);
    CHECK(countText(NotCounted::None, PlayWay::Human, 1900, "23M").find("counts for 1510 against engines") !=
          std::string::npos);
    CHECK(countText(NotCounted::None, PlayWay::Human, 600, "5M") ==
          "Maia-3 at 600 plays like players rated 600; your game counts for 600 against engines (its strength "
          "measured against an engine set by its Elo).");
    // Unticked with its remarks (#220), or another reason: those, as for an engine.
    CHECK(countText(NotCounted::Unchecked, PlayWay::Human, 1900, "5M", true) ==
          "Not counted: its remarks during the game are an aid.");
    CHECK(countText(NotCounted::Handicap, PlayWay::Human, 1900, "5M") == "Not counted: a game with a handicap.");
    // A model not measured: named.
    CHECK(countText(NotCounted::Human, PlayWay::Human, 1500, "79M") ==
          "Not counted: Maia-3's 79M model is not measured against engines; the 5M and the 23M are.");
    CHECK(countText(NotCounted::Human, PlayWay::Engine, 0, {}).find("this model of Maia-3") != std::string::npos);
    // An engine set by its Elo: its words unchanged.
    CHECK(countText(NotCounted::None, PlayWay::Engine, 1500, "Gaia") ==
          "Gaia counts for 1500, the Elo it is set to (UCI_Elo).");

    // Hovered: the measure, and how well it is known; which models were measured; nothing for the others.
    const auto measure = countTip(NotCounted::None, PlayWay::Human);
    CHECK(measure.find("Gaia 4.5.1 set by its Elo, at 15 + 10") != std::string::npos);
    CHECK(measure.find("40 to 50 points, 100 below 1100") != std::string::npos);
    CHECK(measure.find("Above 2200 a higher setting adds little") != std::string::npos);
    CHECK(measure.find("80 to 180 points lower") != std::string::npos);
    CHECK(countTip(NotCounted::Unchecked, PlayWay::Human) == measure);
    CHECK(countTip(NotCounted::Unchecked, PlayWay::Human, true).empty());  // the remarks' words
    CHECK(countTip(NotCounted::Handicap, PlayWay::Human).empty());
    CHECK(countTip(NotCounted::Human, PlayWay::Human).find("5M or 23M model counts") != std::string::npos);
    CHECK(countTip(NotCounted::Human, PlayWay::Engine) == countTip(NotCounted::Human, PlayWay::Human));
    CHECK(countTip(NotCounted::None, PlayWay::Engine).empty());
    CHECK(countTip(NotCounted::FullStrength, PlayWay::Engine).empty());
}

TEST_CASE("play rating: a counted game against Maia-3 rated as against an engine at its strength, the value kept") {
    i18n::setLanguage(i18n::Language::English);
    const ScratchDir dir("fcg-play-rating-maia3");
    // The game about to start against Maia-3 5M at 1900, "Count this game" ticked: counted, its aids locked.
    KeptGame k;
    k.settings.way       = PlayWay::Human;
    k.settings.band      = 1900;
    k.settings.takebacks = true;
    k.settings.hints     = true;
    k.settings.remarks   = true;
    k.engine             = maiaName(1900);
    k.strength           = {0, 0, 1900, false, "5M"};
    k.white              = true;
    k.start_fen          = START;
    k.clocks             = {GameClock{900, 10}, GameClock{900, 10}};
    REQUIRE(countGame(k, true) == NotCounted::None);
    CHECK(k.counted);
    CHECK_FALSE(k.settings.takebacks);
    CHECK_FALSE(k.settings.hints);
    CHECK_FALSE(k.settings.remarks);  // #220: an aid
    CHECK(aidLocked(k, PlayAid::Takeback).find("No takeback in a counted game") != std::string::npos);

    // Its end, a win, as the Play page records it: against 1440, what the 5M at 1900 counts for.
    const int opponent = countedStrength(k.strength);
    REQUIRE(opponent == 1440);
    PlayedGame r;
    r.engine   = k.engine;
    r.strength = strengthTag(k.strength);
    r.model    = k.strength.maia_model;
    r.white    = true;
    r.result   = "1-0";
    r.at       = 1'750'000'000;
    r.rated    = rateCountedGame(engineRating(readPlayedGames(dir)), std::nullopt, opponent, 1, k.clocks[0]);
    appendPlayedGame(dir, r);
    // Then a draw against an engine set to 1500.
    playRated(dir, {{1500, 0}}, 1'750'003'600);

    // The rating: as against an engine set to 1440, then to 1500.
    auto games = readPlayedGames(dir);
    REQUIRE(games.size() == 2);
    CHECK(games[0].strength == "Maia-3 5M 1900");
    CHECK(games[0].model == "5M");
    CHECK(games[0].rated.on);
    CHECK(games[0].rated.opponent == 1440);  // kept with the game
    const auto rating = engineRating(games);
    REQUIRE(rating.games.size() == 2);
    CHECK(rating.games[0].opponent == 1440);
    study::glicko2::Rating expected{1500, START_DEVIATION, START_VOLATILITY};
    for (const auto& [elo, score] : {std::pair{1440, 1.0}, std::pair{1500, 0.5}}) {
        const study::glicko2::Game game{static_cast<double>(elo), OPPONENT_DEVIATION, score};
        expected = study::glicko2::rate(expected, std::span(&game, 1));
    }
    CHECK(rating.glicko.rating == doctest::Approx(expected.rating));
    CHECK(rating.games[0].after == doctest::Approx(rateCountedGame({}, std::nullopt, 1440, 1, {}).after));
    // Its row and its tags: what it counted for.
    auto game    = playedGame({"e2e4", "e7e5"}, "1-0", "");
    game.headers = {{"White", "You"}, {"Black", maiaName(1900)}};
    setRatedTags(game, true, games[0].rated.before, opponent);
    std::string error;
    const auto read = readPgnGame(gamePgn(game, false), error);
    REQUIRE(read);
    CHECK(read->header("WhiteElo") == "1500");
    CHECK(read->header("BlackElo") == "1440");

    // The value kept is what counts, not a table read again: the line changed to 1500 by hand (as a table of another
    // day would have counted it) is rated so.
    {
        std::ifstream in(dir / "games.jsonl");
        std::vector<std::string> lines;
        for (std::string l; std::getline(in, l);) lines.push_back(l);
        in.close();
        auto j                 = nlohmann::json::parse(lines[0]);
        j["rated"]["opponent"] = 1500;
        lines[0]               = j.dump();
        std::ofstream out(dir / "games.jsonl", std::ios::trunc);
        for (const auto& l : lines) out << l << "\n";
    }
    games = readPlayedGames(dir);
    CHECK(engineRating(games).games[0].opponent == 1500);
    CHECK(engineRating(games).glicko.rating > rating.glicko.rating);  // a win against 1500 gives more than 1440

    // The 23M at 1900: 1510.
    KeptGame big = k;
    big.strength = {0, 0, 1900, false, "23M"};
    CHECK(countedStrength(big.strength) == 1510);
}

TEST_CASE("play rating: games not counted before #253 stay so; a counted game kept from Maia 1 counts at the table") {
    i18n::setLanguage(i18n::Language::English);
    const ScratchDir dir("fcg-play-rating-maia-kept");
    // A game played against Maia-3 while it was not counted: its line has no rating, and it stays out of the rating.
    {
        std::ofstream out(dir / "games.jsonl");
        out << R"({"at":1765600000,"engine":"Maia-3 1500","strength":"Maia-3 5M 1500","model":"5M","white":true,)"
            << R"("result":"1-0","termination":"Maia-3 1500 resigns","plies":60})" << "\n";
    }
    playRated(dir, {{1500, 0}}, 1'765'603'600);
    const auto games = readPlayedGames(dir);
    REQUIRE(games.size() == 2);
    CHECK_FALSE(games[0].rated.on);
    const auto rating = engineRating(games);
    REQUIRE(rating.games.size() == 1);
    CHECK(rating.games[0].line == 1);

    // A game kept against Maia-3, begun while it was not counted: read again, it stays not counted, its aids as chosen.
    KeptGame maia3;
    maia3.settings.way       = PlayWay::Human;
    maia3.settings.takebacks = true;
    maia3.engine             = maiaName(1500);
    maia3.strength           = {0, 0, 1500, false, "5M"};
    maia3.start_fen          = START;
    maia3.clocks             = {GameClock{900, 10}, GameClock{900, 10}};
    maia3.moves              = {"e2e4"};
    maia3.counted            = false;
    REQUIRE(writeKeptGame(dir, maia3));
    auto read = readKeptGame(dir);
    REQUIRE(read);
    PlaySettings page;
    page.takebacks = false;
    CHECK_FALSE(recountKeptGame(*read, page));
    CHECK_FALSE(read->counted);
    CHECK(read->settings.takebacks);
    CHECK(aidLocked(*read, PlayAid::Takeback).empty());

    // A game kept against Maia 1, counted when it began before #252, its aids locked: read again, still counted (the
    // program then plays it with Maia-3, its model said), counted at the table for that model.
    KeptGame k;
    k.settings.way       = PlayWay::Human;
    k.settings.band      = 1500;
    k.engine             = "Maia 1500";
    k.strength           = {0, 0, 1500};
    k.white              = true;
    k.start_fen          = START;
    k.clocks             = {GameClock{900, 10}, GameClock{900, 10}};
    k.moves              = {"e2e4", "e7e5"};
    k.counted            = true;
    k.settings.takebacks = false;
    k.settings.hints     = false;
    k.settings.warn      = false;
    k.settings.remarks   = false;
    REQUIRE(writeKeptGame(dir, k));
    read = readKeptGame(dir);
    REQUIRE(read);
    CHECK(read->strength.maia_model.empty());
    page.takebacks = true;
    CHECK_FALSE(recountKeptGame(*read, page));
    CHECK(read->counted);
    CHECK_FALSE(read->settings.takebacks);
    CHECK_FALSE(aidLocked(*read, PlayAid::Hint).empty());
    CHECK(pauseHidesBoard(*read, true));
    read->strength.maia_model = "23M";  // resumed: the model that plays
    CHECK(whyNotCounted(countFacts(*read)) == NotCounted::None);
    CHECK(countedStrength(read->strength) == 1360);

    // A counted game kept against a model not measured (a file the catalogue does not name): no longer counted, its
    // aids the Play page's.
    auto other     = k;
    other.strength = {0, 0, 1500, false, "79M"};
    page.hints     = true;
    page.warn      = false;
    page.remarks   = true;
    CHECK(recountKeptGame(other, page));
    CHECK_FALSE(other.counted);
    CHECK(other.settings.takebacks);
    CHECK(other.settings.hints);
    CHECK(other.settings.remarks);
    for (const auto aid : {PlayAid::Takeback, PlayAid::Hint, PlayAid::Warning, PlayAid::ShowAids, PlayAid::Remarks})
        CHECK(aidLocked(other, aid).empty());
    CHECK_FALSE(recountKeptGame(other, page));  // once

    // A counted game kept against an engine set by its Elo: still counted, its aids still locked.
    KeptGame engine;
    engine.engine    = "Gaia";
    engine.strength  = {1500, 0};
    engine.start_fen = START;
    engine.clocks    = {GameClock{900, 10}, GameClock{900, 10}};
    REQUIRE(countGame(engine, true) == NotCounted::None);
    CHECK_FALSE(recountKeptGame(engine, page));
    CHECK(engine.counted);
    CHECK_FALSE(engine.settings.takebacks);
}

TEST_CASE("play rating: a game counted against Maia 1 by a version before stays in the rating") {
    const ScratchDir dir("fcg-play-rating-maia-lines");
    // Counted against Maia 1 at 1400, then against an engine at 1500, as the lines of games.jsonl keep them.
    PlayedGame maia =
        line("1-0", 1'750'000'000, rateCountedGame(EngineRating{}, std::nullopt, 1400, 1, GameClock{900, 10}));
    maia.engine   = "Maia 1400";
    maia.strength = "Maia 1400";
    appendPlayedGame(dir, maia);
    playRated(dir, {{1500, 0}}, 1'750'003'600);
    {
        std::ifstream in(dir / "games.jsonl");
        std::string first;
        REQUIRE(std::getline(in, first));
        CHECK(first.find("\"Maia 1400\"") != std::string::npos);
        CHECK(first.find("\"model\"") == std::string::npos);  // Maia 1's: no model
    }
    const auto games = readPlayedGames(dir);
    REQUIRE(games.size() == 2);
    CHECK(games[0].rated.on);
    const auto rating = engineRating(games);
    REQUIRE(rating.games.size() == 2);
    CHECK(rating.games[0].engine == "Maia 1400");
    CHECK(rating.games[0].opponent == 1400);
    CHECK(rating.won == 1);
    CHECK(rating.drawn == 1);
    // As the Glicko-2 of the two games gives it: the win against Maia 1 at 1400 counted, the rating not rewritten.
    study::glicko2::Rating expected{1500, START_DEVIATION, START_VOLATILITY};
    for (const auto& [opponent, score] : {std::pair{1400, 1.0}, std::pair{1500, 0.5}}) {
        const study::glicko2::Game game{static_cast<double>(opponent), OPPONENT_DEVIATION, score};
        expected = study::glicko2::rate(expected, std::span(&game, 1));
    }
    CHECK(rating.glicko.rating == doctest::Approx(expected.rating));
    CHECK(rating.games[0].after == doctest::Approx(games[0].rated.after).epsilon(0.00001));
}

TEST_CASE("play rating: Glicko-2 against declared strengths, from 1500 or the Lichess rapid rating") {
    // One game a rating period, the opponent at its declared strength with a deviation of 50. The figures were
    // computed by hand from Glickman's formulas: a win against 1400 from 1500 ± 350 gives 1631.6 ± 253.0.
    EngineRating none;
    auto r = rateCountedGame(none, std::nullopt, 1400, 1, GameClock{900, 10});
    CHECK(r.on);
    CHECK(r.before == 1500);
    CHECK(r.after == doctest::Approx(1631.63).epsilon(0.0001));
    CHECK(r.deviation == doctest::Approx(253.04).epsilon(0.0001));
    // From the Lichess rapid rating when an account is linked: 1620, a loss against 1500.
    r = rateCountedGame(none, 1620, 1500, -1, GameClock{900, 10});
    CHECK(r.before == 1620);
    CHECK(r.after == doctest::Approx(1374.22).epsilon(0.0001));
    CHECK(r.deviation == doctest::Approx(255.11).epsilon(0.0001));

    // A sequence, as the puzzles' code rates it (study/glicko2.hpp).
    const ScratchDir dir("fcg-play-rating-glicko");
    playRated(dir, {{1400, 1}, {1600, 0}, {1550, -1}, {1500, 1}}, 1'750'000'000);
    const auto rating = engineRating(readPlayedGames(dir));
    REQUIRE(rating.games.size() == 4);
    study::glicko2::Rating puzzles{1500, 350, 0.06};
    const std::vector<std::pair<int, double>> played = {{1400, 1.0}, {1600, 0.5}, {1550, 0.0}, {1500, 1.0}};
    for (std::size_t i = 0; i < played.size(); ++i) {
        const study::glicko2::Game game{static_cast<double>(played[i].first), 50, played[i].second};
        puzzles = study::glicko2::rate(puzzles, std::span(&game, 1));
        CHECK(rating.games[i].after == doctest::Approx(puzzles.rating));
        CHECK(rating.games[i].deviation == doctest::Approx(puzzles.deviation));
    }
    // And by hand: 1631.63, 1620.83, 1512.00, 1581.91 ± 159.57.
    CHECK(rating.games[1].after == doctest::Approx(1620.83).epsilon(0.0001));
    CHECK(rating.games[2].after == doctest::Approx(1512.00).epsilon(0.0001));
    CHECK(rating.glicko.rating == doctest::Approx(1581.91).epsilon(0.0001));
    CHECK(rating.glicko.deviation == doctest::Approx(159.57).epsilon(0.0001));
    CHECK(rating.won == 2);
    CHECK(rating.drawn == 1);
    CHECK(rating.lost == 1);
    CHECK(shownRating(rating.glicko.rating) == 1582);
    CHECK(ratingDelta(14.4) == "+14");
    CHECK(ratingDelta(-11.2) == "−11");
    CHECK(ratingDelta(0.3) == "0");
}

TEST_CASE("play rating: what the lines give, recomputed; those written before unchanged and not counted") {
    const ScratchDir dir("fcg-play-rating-lines");
    // Lines as before #217: no rating, never counted, written as they were.
    appendPlayedGame(dir, line("1-0", 1'750'000'000));
    appendPlayedGame(dir, line("0-1", 1'750'003'600));
    {
        std::ifstream in(dir / "games.jsonl");
        for (std::string l; std::getline(in, l);) CHECK(l.find("rated") == std::string::npos);
    }
    CHECK_FALSE(engineRating(readPlayedGames(dir)).rated());
    // Counted games, from the Lichess rapid rating of the first's day.
    playRated(dir, {{1500, 1}, {1550, 0}, {1600, -1}}, 1'750'010'000, 1640);
    auto games = readPlayedGames(dir);
    REQUIRE(games.size() == 5);
    CHECK_FALSE(games[0].rated.on);
    REQUIRE(games[2].rated.on);
    CHECK(games[2].rated.opponent == 1500);
    CHECK(games[2].rated.before == 1640);
    CHECK(games[2].rated.clock == GameClock{900, 10});
    const auto rating = engineRating(games);
    REQUIRE(rating.games.size() == 3);
    CHECK(rating.games[0].line == 2);
    // What each line kept is what the recomputation gives (to the hundredth they are written to).
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(rating.games[i].after == doctest::Approx(games[2 + i].rated.after).epsilon(0.00001));
        CHECK(rating.games[i].before == doctest::Approx(games[2 + i].rated.before).epsilon(0.00001));
    }
    // The figures a line keeps are not what counts: changed by hand, the rating stays what the games give.
    {
        std::ifstream in(dir / "games.jsonl");
        std::vector<std::string> lines;
        for (std::string l; std::getline(in, l);) lines.push_back(l);
        in.close();
        auto j              = nlohmann::json::parse(lines[3]);
        j["rated"]["after"] = 2900;
        lines[3]            = j.dump();
        lines.insert(lines.begin() + 4, "{\"damaged");  // a line cut short: left out, said
        std::ofstream out(dir / "games.jsonl", std::ios::trunc);
        for (const auto& l : lines) out << l << "\n";
    }
    games = readPlayedGames(dir);
    REQUIRE(games.size() == 5);
    const auto again = engineRating(games);
    CHECK(again.glicko.rating == doctest::Approx(rating.glicko.rating));
    CHECK(again.glicko.deviation == doctest::Approx(rating.glicko.deviation));
    // A counted line without a result does not count; nor does one without a declared strength.
    auto stopped = line("*", 1'750'100'000, rateCountedGame(again, std::nullopt, 1500, 0, GameClock{900, 10}));
    appendPlayedGame(dir, stopped);
    std::ofstream(dir / "games.jsonl", std::ios::app)
        << R"({"at":1750200000,"engine":"Gaia","strength":"full","white":true,"result":"1-0","rated":{"opponent":0}})"
        << "\n";
    games = readPlayedGames(dir);
    CHECK_FALSE(games.back().rated.on);
    CHECK(engineRating(games).games.size() == 3);
}

TEST_CASE("play rating: at your level, an engine's Elo clamped, Maia-3's rating to 50; the rating proposed follows") {
    const EngineRating none;
    // Without a rating: the Lichess rapid rating, else 1500, said so.
    CHECK(levelRating(none, std::nullopt).rating == 1500);
    CHECK(levelRating(none, std::nullopt).from == LevelRating::From::Default);
    CHECK(levelRating(none, 1712).rating == 1712);
    CHECK(levelRating(none, 1712).from == LevelRating::From::Lichess);
    // With one: the rating, rounded.
    const ScratchDir dir("fcg-play-rating-level");
    playRated(dir, {{1300, -1}, {1300, -1}, {1250, -1}}, 1'750'000'000, 1712);
    const auto rating = engineRating(readPlayedGames(dir));
    const auto level  = levelRating(rating, 1712);
    CHECK(level.from == LevelRating::From::Engines);
    CHECK(level.rating == shownRating(rating.glicko.rating));
    CHECK(level.rating < 1300);
    // An engine's UCI_Elo: within its range, said when clamped.
    CHECK(levelElo(1540, {580, 2640}).elo == 1540);
    CHECK_FALSE(levelElo(1540, {580, 2640}).clamped);
    CHECK(levelElo(1200, {1350, 2850}).elo == 1350);
    CHECK(levelElo(1200, {1350, 2850}).clamped);
    CHECK(levelElo(3000, {1350, 2850}).elo == 2850);
    // Maia-3 (#252): the rating to the nearest 50; the rating proposed follows the user's, before the Lichess rapid
    // rating.
    CHECK(proposedMaiaRating(std::nullopt, 1712) == 1700);
    CHECK(proposedMaiaRating(level.rating, 1712) == maiaRating(level.rating));
    CHECK(playMaiaRating(0, level.rating, 1712) == maiaRating(level.rating));  // "At your level": 0
    CHECK(playMaiaRating(1650, level.rating, 1712) == 1650);                   // the slider leaves it
}

TEST_CASE("play rating: play.json keeps Count this game and At your level; a file written before reads the same") {
    const ScratchDir dir("fcg-play-rating-settings");
    // Before #217: neither, ticked by default, not at your level; the rest as written.
    {
        std::ofstream out(dir / "play.json");
        out << R"({"engine":"Gaia","elo":1800,"takebacks":false,"way":"human","band":1400})";
    }
    auto s = readPlaySettings(dir);
    CHECK(s.engine == "Gaia");
    CHECK(s.elo == 1800);
    CHECK_FALSE(s.takebacks);
    CHECK(s.way == PlayWay::Human);
    CHECK(s.band == 1400);
    CHECK(s.count);
    CHECK_FALSE(s.at_level);
    s.count    = false;
    s.at_level = true;
    REQUIRE(writePlaySettings(dir, s));
    const auto read = readPlaySettings(dir);
    CHECK_FALSE(read.count);
    CHECK(read.at_level);
    CHECK(read.elo == 1800);
}

TEST_CASE("play rating: WhiteElo and BlackElo on a counted game, read back; a game written before unchanged") {
    auto game         = playedGame({"e2e4", "e7e5", "g1f3"}, "1-0", "");
    game.headers      = {{"Event", "RookStudio game against an engine"}, {"White", "You"}, {"Black", "Gaia"}};
    const auto before = gamePgn(game, false);
    std::string error;
    auto read = readPgnGame(before, error);
    REQUIRE(read);
    CHECK(read->header("WhiteElo").empty());
    CHECK(gamePgn(*read, false) == before);  // as written

    setRatedTags(game, true, 1539.6, 1550);  // the user White, their rating then; the engine's declared strength
    read = readPgnGame(gamePgn(game, false), error);
    REQUIRE(read);
    CHECK(read->header("WhiteElo") == "1540");
    CHECK(read->header("BlackElo") == "1550");
    setRatedTags(game, false, 1480.2, 1500);  // Black, once: replaced, not added
    read = readPgnGame(gamePgn(game, false), error);
    REQUIRE(read);
    CHECK(read->header("WhiteElo") == "1500");
    CHECK(read->header("BlackElo") == "1480");
    CHECK(std::count_if(read->headers.begin(), read->headers.end(),
                        [](const auto& h) { return h.first == "WhiteElo"; }) == 1);
}

TEST_CASE("play rating: Home's card from 5 counted games; the change over 30 days, the games shown") {
    const ScratchDir dir("fcg-play-rating-home");
    const int64_t day = 86400, start = 1'750'000'000;
    playRated(dir, {{1500, 1}, {1500, 1}, {1500, 1}, {1500, 1}}, start);
    auto rating = engineRating(readPlayedGames(dir));
    CHECK_FALSE(homeShowsRating(rating));
    playRated(dir, {{1500, -1}}, start + 40 * day);
    rating = engineRating(readPlayedGames(dir));
    CHECK(homeShowsRating(rating));
    // 30 days after the fifth: its change only; a long time after, none.
    const int64_t now = start + 45 * day;
    CHECK(firstShown(rating, now, RATING_DAYS) == 4);
    CHECK(firstShown(rating, now, 0) == 0);
    REQUIRE(ratingChange(rating, now));
    CHECK(*ratingChange(rating, now) == doctest::Approx(rating.games[4].after - rating.games[4].before));
    CHECK(*ratingChange(rating, now) < 0);
    CHECK_FALSE(ratingChange(rating, start + 200 * day));
    CHECK(firstShown(rating, start + 200 * day, RATING_DAYS) == rating.games.size());
}

TEST_CASE("play rating: a counted game against the mock engine played to its end and counted; one stopped, not") {
    i18n::setLanguage(i18n::Language::English);
    const ScratchDir dir("fcg-play-rating-loop");
    // The game the Play page would start: Gaia set to 1500, 3 + 2 for both, from the start, counted.
    PlaySettings s;
    s.clock = {180, 2};
    KeptGame k;
    k.settings  = s;
    k.engine    = "Bravo";
    k.strength  = {1500, 0};
    k.white     = true;
    k.start_fen = START;
    k.clocks    = playClocks(s, true);
    REQUIRE(countGame(k, true) == NotCounted::None);

    BoardMatchSetup setup;
    setup.first        = "You";
    setup.second       = "Bravo";
    setup.first_clock  = k.clocks[0];
    setup.second_clock = k.clocks[1];
    setup.fen          = k.start_fen;
    setup.human        = 0;
    EngineEntry you;
    you.name = "You";
    EngineEntry bravo;
    bravo.name     = "Bravo";
    bravo.cmd      = fcg::test::randomMover();
    bravo.protocol = "uci";
    applyStrength(bravo, k.strength);

    const auto play = [&](bool resign) {
        BoardMatch match;
        std::string error;
        REQUIRE(match.start(you, bravo, setup, {}, error));
        BoardMatch::State state;
        uint64_t version = 0;
        const auto turn  = [&](std::size_t plies) {
            return fcg::test::waitUntil(
                [&] {
                    match.state(state, version);
                    return state.thinking == chess::Color::WHITE && state.current.moves.size() == plies;
                },
                30s);
        };
        REQUIRE(turn(0));
        match.play("e2e4");
        REQUIRE(turn(2));
        if (resign)
            match.resign();
        else
            match.stop();
        REQUIRE(fcg::test::waitUntil(
            [&] {
                match.state(state, version);
                return !state.running;
            },
            30s));
        match.reap();
        REQUIRE(state.finished.size() == 1);
        return state.finished.back();
    };

    // Resigned: a result the rule counts, rated against its declared strength.
    const auto resigned = play(true);
    CHECK(resigned.result == "0-1");
    REQUIRE(countedEnd(resigned, false, "You", "Bravo"));
    PlayedGame r;
    r.engine   = k.engine;
    r.strength = strengthTag(k.strength);
    r.white    = true;
    r.result   = resigned.result;
    r.at       = 1'750'000'000;
    r.rated    = rateCountedGame(engineRating(readPlayedGames(dir)), std::nullopt, k.strength.elo,
                                 userScore(r).value_or(0), k.clocks[0]);
    appendPlayedGame(dir, r);
    auto rating = engineRating(readPlayedGames(dir));
    REQUIRE(rating.games.size() == 1);
    CHECK(rating.glicko.rating < 1500);  // a loss against 1500 from 1500
    CHECK(rating.games[0].opponent == 1500);

    // Stopped: no result, not counted.
    const auto stopped = play(false);
    CHECK(stopped.result == "*");
    CHECK_FALSE(countedEnd(stopped, false, "You", "Bravo"));
}
