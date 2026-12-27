#include <doctest/doctest.hpp>

#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include <json.hpp>
#include <study/imported_game.hpp>
#include <study/store.hpp>

#include "collections.hpp"
#include "exercise_hunt.hpp"
#include "mock_engines.hpp"
#include "test_support.hpp"

using namespace fcg;
using fcg::test::ScratchDir;
using fcg::test::waitUntil;
namespace fs = std::filesystem;
namespace cf = commentary::fact;

namespace {

// Games of our own: an Italian game and a Queen's Gambit, 14 moves each, and one too short for an exercise.
const char* const ITALIAN =
    "[Event \"Club\"]\n[White \"Tester, Sam\"]\n[Black \"Partner, Alex\"]\n[Date \"2026.11.12\"]\n[Result \"*\"]\n\n"
    "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4 6. cxd4 Bb4+ 7. Bd2 Bxd2+ 8. Nbxd2 d5 9. exd5 Nxd5 10. Qb3 "
    "Nce7 11. O-O O-O 12. Rfe1 c6 13. a4 Qb6 14. Qxb6 axb6 *\n";
const char* const GAMBIT =
    "[Event \"Club\"]\n[White \"Other, Kim\"]\n[Black \"Tester, Sam\"]\n[Date \"2026.11.14\"]\n[Result \"*\"]\n\n"
    "1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. Bg5 Be7 5. e3 O-O 6. Nf3 Nbd7 7. Rc1 c6 8. Bd3 dxc4 9. Bxc4 Nd5 10. Bxe7 Qxe7 "
    "11. O-O Nxc3 12. Rxc3 e5 13. Qc2 exd4 14. exd4 Nf6 *\n";
const char* const SHORT_GAME =
    "[Event \"Club\"]\n[White \"Other, Kim\"]\n[Black \"Partner, Alex\"]\n[Result \"1-0\"]\n\n"
    "1. e4 e5 2. Qh5 Nc6 3. Bc4 Nf6 4. Qxf7# 1-0\n";

// Positions of the Italian game, before the move of its ply.
const char* const IT_17 = "r1bqk2r/ppp2ppp/2n2n2/3P4/2BP4/5N2/PP1N1PPP/R2QK2R b KQkq - 0 9";  // 9…Nxd5
const char* const IT_18 = "r1bqk2r/ppp2ppp/2n5/3n4/2BP4/5N2/PP1N1PPP/R2QK2R w KQkq - 0 10";   // 10.Qb3
const char* const IT_19 = "r1bqk2r/ppp2ppp/2n5/3n4/2BP4/1Q3N2/PP1N1PPP/R3K2R b KQkq - 1 10";  // 10…Nce7
const char* const IT_20 = "r1bqk2r/ppp1nppp/8/3n4/2BP4/1Q3N2/PP1N1PPP/R3K2R w KQkq - 2 11";   // 11.O-O
const char* const IT_22 = "r1bq1rk1/ppp1nppp/8/3n4/2BP4/1Q3N2/PP1N1PPP/R4RK1 w - - 4 12";     // 12.Rfe1
// The Queen's Gambit's 10…Qxe7, which takes back on e7.
const char* const QG_19 = "r1bq1rk1/pp1nBppp/2p1p3/3n4/2BP4/2N1PN2/PP3PPP/2RQK2R b K - 0 10";

AnalysisLine line(int cp, std::vector<std::string> pv) {
    AnalysisLine l;
    l.score = fastchess::Score{fastchess::ScoreType::CP, cp};
    l.pv    = std::move(pv);
    return l;
}

// The squares, side, castling and en passant of a FEN: how the fake engine knows a position.
std::string key(const std::string& fen) {
    std::string out;
    int spaces = 0;
    for (const char c : fen) {
        if (c == ' ' && ++spaces == 4) break;
        out += c;
    }
    return out;
}

// An engine whose lines are written by the test, by position (and by depth: the screen's nodes, the confirmation's);
// any other position gets two quiet lines of its first legal moves (+0.20, 0.00).
class FakeSearcher final : public HuntSearcher {
   public:
    std::map<std::string, std::vector<AnalysisLine>> screen, confirm;
    std::vector<std::string> searched;  // the positions searched, in order, "S " or "C " before
    int games = 0;

    bool newGame() override {
        ++games;
        return true;
    }
    std::optional<std::vector<AnalysisLine>> search(const AnalysisPosition& position, uint64_t nodes, int,
                                                    const std::atomic<bool>&) override {
        chess::Board board(position.fen);
        for (const auto& m : position.moves) board.makeMove(chess::uci::uciToMove(board, m));
        const auto k    = key(board.getFen());
        const bool deep = nodes >= HUNT_CONFIRM_NODES;
        searched.push_back((deep ? "C " : "S ") + k);
        const auto& wanted = deep && confirm.count(k) ? confirm : screen;
        if (const auto it = wanted.find(k); it != wanted.end()) return it->second;
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        std::vector<AnalysisLine> out;
        for (int i = 0; i < 2 && i < static_cast<int>(legal.size()); ++i)
            out.push_back(line(i == 0 ? 20 : 0, {chess::uci::moveToUci(legal[i])}));
        return out;
    }
    std::string error() const override { return {}; }
};

std::vector<chess::Move> movesOf(const char* pgn, chess::Board& start) {
    study::ImportedGame g;
    REQUIRE(study::readImportedGame(pgn, g));
    const ScratchDir dir("hunt-moves");
    std::vector<chess::Move> out;
    {
        auto db = study::Database::create(dir / "g.fcgdb");
        db->append({g}, true);
        const auto game = huntGameOf(*db->snapshot(), 0);
        REQUIRE(game);
        start = game->start;
        out   = game->moves;
    }
    return out;
}

HuntGame italian() {
    HuntGame g;
    g.moves     = movesOf(ITALIAN, g.start);
    g.ref.id    = 0;
    g.ref.white = "Tester, Sam";
    g.ref.black = "Partner, Alex";
    g.name      = "Tester, Sam – Partner, Alex, 2026";
    return g;
}

std::function<bool()> go() {
    return [] { return true; };
}

}  // namespace

TEST_CASE("exercise hunt: the kind of a position from its two scores and the opponent's mistake") {
    // One move wins: the best +2 or more, the next +0.5 at most, after a jump of 2 pawns or more.
    CHECK(huntKind(300, 20, 310, true, true) == HuntKind::Wins);
    CHECK(huntKind(200, 50, 200, true, true) == HuntKind::Wins);  // every threshold met exactly
    CHECK(huntKind(199, 50, 300, true, true) == HuntKind::None);
    CHECK(huntKind(200, 51, 300, true, true) == HuntKind::None);
    CHECK(huntKind(300, 20, 199, true, true) == HuntKind::None);           // no mistake before it
    CHECK(huntKind(300, 20, std::nullopt, true, true) == HuntKind::None);  // nothing known before it
    CHECK(huntKind(300, 20, 310, false, true) == HuntKind::None);          // wins not asked for
    // One move saves: the best −0.5 or more, the next −2 or less; no mistake needed.
    CHECK(huntKind(-50, -200, std::nullopt, true, true) == HuntKind::Saves);
    CHECK(huntKind(-51, -200, std::nullopt, true, true) == HuntKind::None);
    CHECK(huntKind(-50, -199, std::nullopt, true, true) == HuntKind::None);
    CHECK(huntKind(-20, -400, 0, true, false) == HuntKind::None);  // saves not asked for
    // A winning move without the mistake, every other move losing: a combination carried on, not a save.
    CHECK(huntKind(300, -250, 50, true, true) == HuntKind::None);
    CHECK(huntKind(300, -250, 250, true, true) == HuntKind::Wins);
    CHECK(huntKind(300, -250, 250, false, true) == HuntKind::None);  // a win, and wins not asked for
    // The only move that keeps the game, a little better than equal: it saves.
    CHECK(huntKind(150, -300, std::nullopt, true, true) == HuntKind::Saves);
    // Mates count as their scores: a mate found, every other move losing.
    CHECK(huntCp({fastchess::ScoreType::MATE, 3}) == HUNT_MATE - 3);
    CHECK(huntCp({fastchess::ScoreType::MATE, -2}) == -(HUNT_MATE - 2));
    CHECK(huntCp({fastchess::ScoreType::CP, -45}) == -45);
    CHECK(huntKind(huntCp({fastchess::ScoreType::MATE, 2}), 30, 400, true, true) == HuntKind::Wins);
    CHECK(huntScore({fastchess::ScoreType::MATE, 2}) == ExerciseScore{0, 2});
    CHECK(huntScore({fastchess::ScoreType::CP, 93}) == ExerciseScore{93, 0});
    // The raw count: one move decides, the mistake aside.
    CHECK(oneMoveDecides(300, 20));
    CHECK(oneMoveDecides(-50, -300));
    CHECK_FALSE(oneMoveDecides(150, -100));
}

TEST_CASE("exercise hunt: the opponent's mistake, how much its last move gave") {
    // The opponent stood +0.30 on its side (−0.30 on ours); now our best is +2.50: it gave 2.80.
    CHECK(mistakeJump(250, 30) == 280);
    // It stood −0.60 (we were +0.60): from +0.60 to +2.50 is 1.90, no mistake.
    CHECK(mistakeJump(250, -60) == 190);
    CHECK_FALSE(mistakeJump(250, std::nullopt));
}

TEST_CASE("exercise hunt: a recapture on the square just taken, a forced escape from check, move 10, the side") {
    // 1.e4 d5 2.exd5: Qxd5 takes back on d5, Nf6 does not; Nc3 then Bxc3 takes a piece that did not take.
    const chess::Board before(std::string("rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2"));
    const chess::Board after(std::string("rnbqkbnr/ppp1pppp/8/3P4/8/8/PPPP1PPP/RNBQKBNR b KQkq - 0 2"));
    const auto took = chess::uci::uciToMove(before, "e4d5");
    CHECK(huntRecapture(after, took, true, chess::uci::uciToMove(after, "d8d5")));
    CHECK_FALSE(huntRecapture(after, took, true, chess::uci::uciToMove(after, "g8f6")));
    CHECK_FALSE(huntRecapture(after, took, false, chess::uci::uciToMove(after, "d8d5")));  // the last move took nothing
    CHECK_FALSE(huntRecapture(after, std::nullopt, false, chess::uci::uciToMove(after, "d8d5")));
    // In check with one, three, then four legal moves; not in check.
    CHECK(huntForcedEscape(chess::Board(std::string("7k/8/8/8/8/8/R5PP/r6K w - - 0 1"))));
    CHECK(huntForcedEscape(chess::Board(std::string("4k3/8/8/8/8/8/8/4K2r w - - 0 1"))));
    CHECK_FALSE(huntForcedEscape(chess::Board(std::string("4k3/8/8/8/8/8/5Q2/4K2r w - - 0 1"))));
    CHECK_FALSE(huntForcedEscape(chess::Board()));
    // From move 10 on, whoever plays.
    CHECK_FALSE(huntFromMove(chess::Board()));
    CHECK_FALSE(huntFromMove(chess::Board(std::string(IT_17))));
    CHECK(huntFromMove(chess::Board(std::string(IT_18))));
    CHECK(huntFromMove(chess::Board(std::string(IT_19))));
    // Both sides, or only the user's.
    CHECK(huntSideWanted(chess::Color::BLACK, false, true, false));
    CHECK(huntSideWanted(chess::Color::WHITE, true, true, false));
    CHECK_FALSE(huntSideWanted(chess::Color::BLACK, true, true, false));
    CHECK_FALSE(huntSideWanted(chess::Color::WHITE, true, false, false));
}

TEST_CASE("exercise hunt: the themes picked from the commentary's facts") {
    using commentary::Color;
    using commentary::Placed;
    using commentary::Role;
    using commentary::Square;
    const Placed knight{Color::White, Role::Knight, Square::E5};
    const Placed queen{Color::Black, Role::Queen, Square::D8};
    const Placed rook{Color::Black, Role::Rook, Square::A8};
    std::vector<commentary::Fact> facts = {
        cf::Fork{knight, {queen, rook}},
        cf::WinsMaterial{Color::White, 9, std::nullopt, queen},
        cf::ThreatensCapture{Color::White, {}, queen},
        cf::KingAttack{Color::Black},                                   // the other side's: left out
        cf::Castles{Color::White, commentary::CastlingSide::KingSide},  // no chip says it
    };
    const auto themes = themesOfFacts(facts, Color::White, true);
    REQUIRE(themes.size() == 4);
    CHECK(themes[0] == "check");  // the move checks: said first
    CHECK(std::find(themes.begin(), themes.end(), "fork") != themes.end());
    CHECK(std::find(themes.begin(), themes.end(), "queenWon") != themes.end());
    CHECK(std::find(themes.begin(), themes.end(), "queenAttacked") != themes.end());
    CHECK(std::find(themes.begin(), themes.end(), "kingAttack") == themes.end());
    // A double check is check enough; a rook won, a mate's pattern.
    const auto two =
        themesOfFacts({cf::DoubleCheck{Color::White}, cf::Mate{Color::White, 2, std::nullopt}}, Color::White, true);
    CHECK(two == std::vector<std::string>{"mateIn2", "doubleCheck"});
    CHECK(themesOfFacts({cf::WinsMaterial{Color::White, 5, std::nullopt, rook}}, Color::White, false) ==
          std::vector<std::string>{"rookWon"});
    CHECK(themesOfFacts({cf::Mate{Color::White, 1, commentary::MatePattern::BackRank}}, Color::White, false) ==
          std::vector<std::string>{"backRankMate"});
    // Their names: Lichess's as the puzzles say them, the others here.
    CHECK(exerciseThemeName("fork") == "Fork");
    CHECK(exerciseThemeName("queenWon") == "Queen won");
    CHECK(exerciseThemeName("check") == "Check given");
    // A back-rank mate found by the detectors on a position of our own.
    const chess::Board board(std::string("6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1"));
    const auto mate = exerciseThemes(board, {"a1a8"});
    CHECK(std::find(mate.begin(), mate.end(), "check") != mate.end());
    CHECK(std::any_of(mate.begin(), mate.end(), [](const auto& t) { return t.find("ate") != std::string::npos; }));
}

TEST_CASE("exercise hunt: the games as ranges, the state kept and read back, the estimate") {
    const auto games = HuntGames::of({7, 3, 4, 5, 9, 4, 10, 11});
    CHECK(games.size() == 7);
    CHECK(games.ranges() == std::vector<std::pair<uint64_t, uint64_t>>{{3, 6}, {7, 8}, {9, 12}});
    CHECK(games.at(0) == 3);
    CHECK(games.at(3) == 7);
    CHECK(games.at(6) == 11);
    CHECK(HuntGames::all(121332).ranges().size() == 1);
    CHECK(HuntGames::all(121332).at(1240) == 1240);

    HuntState s;
    s.collection = "exercises-lichess";
    s.database   = "Lichess, January 2013";
    s.folder     = "/somewhere/Lichess.fcgdb";
    s.filter     = "elo 1800";
    s.games      = games;
    s.markDone(1);
    s.markDone(4);
    CHECK(s.done_below == 0);
    CHECK(s.done_above == std::vector<uint64_t>{1, 4});
    s.markDone(0);
    CHECK(s.done_below == 2);
    CHECK(s.done_above == std::vector<uint64_t>{4});
    CHECK(s.isDone(1));
    CHECK_FALSE(s.isDone(2));
    CHECK(s.done() == 3);
    s.wins          = false;
    s.mine_only     = true;
    s.names         = {"Tester, Sam", {"sam_t", true}};
    s.threads       = 8;
    s.paused        = true;
    s.counts        = {100, 4221, 224, 105, 75, 75, 43, 32, 27, 0, 0, 350.5};
    s.started       = 1'800'000'000;
    s.running       = 351.25;
    const auto back = huntStateOf(nlohmann::json::parse(huntStateJson(s).dump()));
    REQUIRE(back);
    CHECK(*back == s);
    CHECK_FALSE(huntStateOf(nlohmann::json::object()));  // no collection, no folder

    // The estimate, from the measure: 2.8 s a game on one thread, 90 exercises for 100 games.
    const auto e = huntEstimate(17018, 8);
    CHECK(e.seconds == doctest::Approx(17018 * 2.8 / 8));
    CHECK(e.exercises == 15316);
    CHECK(huntEstimate(100, 1, true, false).exercises == 54);
    CHECK(huntEstimate(100, 1, false, true).exercises == 36);
    // The time left: the measure before 5 games, its own pace after.
    HuntState pace;
    pace.games = HuntGames::all(100);
    CHECK(huntSecondsLeft(pace, 2) == doctest::Approx(100 * 2.8 / 2));
    pace.done_below     = 10;
    pace.counts.games   = 10;
    pace.counts.seconds = 20;
    CHECK(huntSecondsLeft(pace, 2) == doctest::Approx(90 * 2.0 / 2));
    CHECK(huntCollectionName("Lichess", "") == "Exercises · Lichess");
    CHECK(huntCollectionName("Lichess", "elo 1800") == "Exercises · Lichess · elo 1800");
}

TEST_CASE("exercise hunt: a game's positions screened, those kept confirmed, the filters counted") {
    auto game = italian();
    FakeSearcher fake;
    // 9…Nxd5 (move 9: no exercise, the reference of 10.Qb3): Black stood +0.10.
    fake.screen[key(IT_17)] = {line(10, {"f6d5"}), line(-30, {"h7h6"})};
    // 10.Qb3: one move wins, Ng5 +3.00 against Qe2 +0.20, after 9…Nxd5's 3.10 given; played: Qb3, missed.
    fake.screen[key(IT_18)] = {line(300, {"f3g5", "d8g5"}), line(20, {"d1e2"})};
    // 10…Nce7: Black's best −1.00, the reference of 11.O-O.
    fake.screen[key(IT_19)] = {line(-100, {"c6e7"}), line(-150, {"c8e6"})};
    // 11.O-O: +2.50 against +0.30 decides, but from +1.00 it gave only 1.50: no mistake, not kept.
    fake.screen[key(IT_20)] = {line(250, {"f3g5"}), line(30, {"e1g1"})};
    // 12.Rfe1: one move saves (−0.20 against −2.50), the one played: found.
    fake.screen[key(IT_22)] = {line(-20, {"f1e1", "c7c6"}), line(-250, {"a2a3"})};

    auto found = huntGame(game, {}, fake, go(), std::atomic<bool>(false));
    REQUIRE(found);
    const auto& c = found->counts;
    CHECK(c.games == 1);
    CHECK(c.positions == 10);  // plies 18 to 27, both sides, from move 10
    CHECK(c.decisive == 3);
    CHECK(c.filtered == 3);
    CHECK(c.kept == 2);
    CHECK(c.found == 2);
    CHECK(c.wins == 1);
    CHECK(c.saves == 1);
    CHECK(c.missed == 1);
    REQUIRE(found->exercises.size() == 2);
    const auto& win = found->exercises[0];
    CHECK(win.fen == IT_18);
    CHECK(win.kind == "wins");
    CHECK(win.best == std::vector<std::string>{"f3g5"});
    CHECK(win.solution == std::vector<std::string>{"f3g5", "d8g5"});
    CHECK(win.best_score == ExerciseScore{300, 0});
    CHECK(win.next_score == ExerciseScore{20, 0});
    CHECK(win.next == "d1e2");
    CHECK(win.played == "d1b3");
    CHECK(win.missedInGame());
    REQUIRE(win.game);
    CHECK(win.game->ply == 18);
    CHECK(win.name == "Tester, Sam – Partner, Alex, 2026");
    CHECK(win.judge() == Exercise::Judge::Best);
    const auto& save = found->exercises[1];
    CHECK(save.kind == "saves");
    CHECK(save.played == "f1e1");
    CHECK_FALSE(save.missedInGame());
    // The positions before move 10 never searched but the one before it; each kept one confirmed.
    CHECK(fake.searched.front() == "S " + key(IT_17));
    CHECK(std::count_if(fake.searched.begin(), fake.searched.end(), [](const auto& s) { return s[0] == 'C'; }) == 2);

    // The confirmation disagrees: the next move holds after all.
    fake.confirm[key(IT_18)] = {line(280, {"f3g5"}), line(60, {"d1e2"})};
    found                    = huntGame(game, {}, fake, go(), std::atomic<bool>(false));
    REQUIRE(found);
    CHECK(found->counts.kept == 2);
    CHECK(found->counts.found == 1);

    // Only the user's side (White here): Black's positions neither counted nor kept.
    game.white_is_user = true;
    HuntOptions mine;
    mine.mine_only = true;
    fake.confirm.clear();
    found = huntGame(game, mine, fake, go(), std::atomic<bool>(false));
    REQUIRE(found);
    CHECK(found->counts.positions == 5);
    CHECK(found->counts.found == 2);
    game.white_is_user = false;
    game.black_is_user = true;
    found              = huntGame(game, mine, fake, go(), std::atomic<bool>(false));
    REQUIRE(found);
    CHECK(found->counts.positions == 5);
    CHECK(found->counts.found == 0);

    // Wins alone: the save left out.
    HuntOptions wins;
    wins.saves = false;
    found      = huntGame(italian(), wins, fake, go(), std::atomic<bool>(false));
    REQUIRE(found);
    CHECK(found->counts.found == 1);

    // 10.Bxd5 takes back on d5, which 9…Nxd5 just took: left out, however much it wins.
    fake.screen[key(IT_18)] = {line(300, {"c4d5", "d8d5"}), line(20, {"d1e2"})};
    found                   = huntGame(italian(), {}, fake, go(), std::atomic<bool>(false));
    REQUIRE(found);
    CHECK(found->counts.decisive == 3);
    CHECK(found->counts.filtered == 2);
    CHECK(found->counts.found == 1);

    // Stopped between two searches: nothing.
    int asked = 0;
    CHECK_FALSE(huntGame(italian(), {}, fake, [&] { return ++asked < 3; }, std::atomic<bool>(false)));
}

TEST_CASE("exercise hunt: a recapture left out, and every decisive position confirmed for a measure") {
    HuntGame game;
    game.moves = movesOf(GAMBIT, game.start);
    FakeSearcher fake;
    // 10…Qxe7, taking back the bishop that took on e7: one move saves, but it is a recapture.
    fake.screen[key(QG_19)] = {line(0, {"d8e7"}), line(-300, {"d5c3"})};
    auto found              = huntGame(game, {}, fake, go(), std::atomic<bool>(false));
    REQUIRE(found);
    CHECK(found->counts.decisive == 1);
    CHECK(found->counts.filtered == 0);
    CHECK(found->counts.kept == 0);
    CHECK(found->counts.found == 0);
    // A measure confirms it all the same, and counts the confirmation's stages.
    HuntOptions all;
    all.confirm_all = true;
    found           = huntGame(game, all, fake, go(), std::atomic<bool>(false));
    REQUIRE(found);
    CHECK(found->counts.confirmed_decisive == 1);
    CHECK(found->counts.confirmed_filtered == 0);
    CHECK(found->counts.found == 0);
}

TEST_CASE("exercise hunt: a collection's new fields read back, an older file read and written as it was") {
    const ScratchDir dir("hunt-collections");
    // A file written before the exercises from databases: read as it was, written again without a new field.
    const auto old_text =
        R"({"cards":{},"exercises":[{"best":["g3g6"],"comment":"the queen comes","fen":"2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - 0 1","line":2,"name":"Ours.001"}],"format":"EPD","imported":1800000000,"name":"Ours","next":0,"origin":"ours.epd","results":[{"first_right":false,"last":0,"tries":0}],"review":false})";
    std::ofstream(dir / "ours.json") << old_text;
    auto kept = readCollections(dir.path());
    REQUIRE(kept.size() == 1);
    const auto& old = kept[0].exercises.at(0);
    CHECK_FALSE(old.game);
    CHECK(old.kind.empty());
    CHECK(old.themes.empty());
    CHECK_FALSE(old.missedInGame());
    CHECK(exerciseJson(old) == nlohmann::json::parse(old_text)["exercises"][0]);
    REQUIRE(writeCollection(dir.path(), kept[0]));
    std::ifstream in(dir / "ours.json");
    CHECK(nlohmann::json::parse(in) == nlohmann::json::parse(old_text));

    // A database's exercise: every field kept.
    Exercise e;
    e.fen  = IT_18;
    e.name = "Tester, Sam – Partner, Alex, 2026";
    e.best = {"c4d5"};
    e.game = ExerciseGame{"/db/Club.fcgdb", "Club", 41, 18, "Tester, Sam", "Partner, Alex", "Club", "2026.11.12", "*"};
    e.kind = "wins";
    e.best_score    = ExerciseScore{300, 0};
    e.next_score    = ExerciseScore{0, -3};
    e.next          = "d1e2";
    e.played        = "d1b3";
    e.solution      = {"c4d5", "d8d5"};
    e.themes        = {"pieceWon", "check"};
    const auto back = exerciseOf(exerciseJson(e));
    REQUIRE(back);
    CHECK(*back == e);
    CHECK(exerciseJson(e)["next_score"] == nlohmann::json{{"mate", -3}});
    Collection c;
    c.id        = "exercises-club";
    c.name      = "Exercises · Club";
    c.format    = "database";
    c.exercises = {e};
    c.results.resize(1);
    REQUIRE(writeCollection(dir.path(), c));
    kept = readCollections(dir.path());
    REQUIRE(kept.size() == 2);
    CHECK(kept[0] == c);
}

TEST_CASE("exercise hunt: exported as EPD with its themes, as PGN with its game up to the position") {
    Exercise e;
    e.fen  = IT_18;
    e.name = "Tester, Sam – Partner, Alex, 2026";
    e.best = {"c4d5"};
    e.game = ExerciseGame{"/db/Club.fcgdb", "Club", 0, 18, "Tester, Sam", "Partner, Alex", "Club", "2026.11.12", "*"};
    e.kind = "wins";
    e.best_score = ExerciseScore{300, 0};
    e.next_score = ExerciseScore{20, 0};
    e.next       = "d1e2";
    e.played     = "d1b3";
    e.solution   = {"c4d5", "d8d5"};
    e.themes     = {"pieceWon", "check"};
    Collection c;
    c.name      = "Exercises · Club";
    c.exercises = {e};

    const auto epd = collectionEpd(c);
    CHECK(epd ==
          "r1bqk2r/ppp2ppp/2n5/3n4/2BP4/5N2/PP1N1PPP/R2QK2R w KQkq - bm Bxd5; id \"Tester, Sam – Partner, Alex, "
          "2026\"; c0 \"pieceWon check\";\n");
    // Read again: its move to find and its themes, as a comment.
    const auto read = readExercisesText(epd, "EPD");
    REQUIRE(read.exercises.size() == 1);
    CHECK(read.exercises[0].best == e.best);
    CHECK(read.exercises[0].comment == "pieceWon check");

    // PGN: its game, read from a database of our own, up to the position; the move played, the solution its
    // variation.
    const ScratchDir dir("hunt-export");
    {
        auto db = study::Database::create(dir / "Club.fcgdb");
        study::ImportedGame g;
        REQUIRE(study::readImportedGame(ITALIAN, g));
        db->append({g}, true);
        const auto snapshot = db->snapshot();
        const auto text     = exerciseGameText(*snapshot, e);
        REQUIRE(text);
        CHECK(text->start_fen.empty());
        CHECK(text->moves.size() == 18);
        CHECK(text->moves.back() == "f6d5");
        const auto pgn = collectionPgn(c, [&](const Exercise& x) { return exerciseGameText(*snapshot, x); });
        CHECK(pgn.find("[White \"Tester, Sam\"]") != std::string::npos);
        CHECK(pgn.find("9. exd5 Nxd5 10. Qb3 {One move wins: +3.00, the next +0.20} (10. Bxd5 Qxd5) *") !=
              std::string::npos);
        // Read as a game again: the game's moves to the position, the move played; the solution from the position.
        const auto games = readExercisesText(pgn, "PGN");
        REQUIRE(games.exercises.size() == 1);
        const auto& lines = games.exercises[0].lines;
        REQUIRE(lines.size() == 2);
        CHECK(lines[0].size() == 19);
        CHECK(lines[0][18] == "d1b3");
        CHECK(lines[1].size() == 20);
        CHECK(lines[1][18] == "c4d5");
        // The database changed since: its game no longer reaches the position.
        auto moved      = e;
        moved.game->ply = 17;
        CHECK_FALSE(exerciseGameText(*snapshot, moved));
    }
    // Its database gone: the position and the solution, as the other exercises.
    const auto alone = collectionPgn(c, [](const Exercise&) { return std::nullopt; });
    CHECK(alone.find(std::string("[FEN \"") + IT_18 + "\"]") != std::string::npos);
    CHECK(alone.find("10. Bxd5 Qxd5 *") != std::string::npos);
    const auto read_alone = readExercisesText(alone, "PGN");
    REQUIRE(read_alone.exercises.size() == 1);
    CHECK(read_alone.exercises[0].fen == IT_18);
}

TEST_CASE("exercise hunt: the search on its processes, its results as they come, resumed where it was") {
    const ScratchDir dir("hunt-run");
    {
        auto db = study::Database::create(dir / "Club.fcgdb");
        std::vector<study::ImportedGame> games;
        for (const auto* pgn : {ITALIAN, GAMBIT, SHORT_GAME, ITALIAN}) {
            study::ImportedGame g;
            REQUIRE(study::readImportedGame(pgn, g));
            games.push_back(std::move(g));
        }
        db->append(std::move(games), true);
        const auto snapshot = db->snapshot();

        // The written engine: two processes, every game gone through, its exercises there.
        HuntState state;
        state.collection = "exercises-club";
        state.database   = "Club";
        state.folder     = (dir / "Club.fcgdb").string();
        state.games      = HuntGames::all(snapshot->games());
        ExerciseHunt::Setup setup;
        setup.snapshot  = snapshot;
        setup.state     = state;
        setup.processes = 2;
        setup.searchers = [] {
            auto fake                = std::make_unique<FakeSearcher>();
            fake->screen[key(IT_17)] = {line(10, {"f6d5"}), line(-30, {"h7h6"})};
            fake->screen[key(IT_18)] = {line(300, {"f3g5", "d8g5"}), line(20, {"d1e2"})};
            return std::unique_ptr<HuntSearcher>(std::move(fake));
        };
        std::vector<HuntResult> results;
        {
            ExerciseHunt hunt(setup);
            REQUIRE(waitUntil([&] {
                for (auto& r : hunt.take()) results.push_back(std::move(r));
                return hunt.ended();
            }));
            for (auto& r : hunt.take()) results.push_back(std::move(r));
            CHECK(hunt.finished());
            CHECK(hunt.error().empty());
        }
        REQUIRE(results.size() == 4);
        HuntCounts total;
        for (const auto& r : results) {
            total.add(r.counts);
            state.markDone(r.index);
            for (const auto& e : r.exercises) {
                REQUIRE(e.game);
                CHECK(e.game->folder == state.folder);
                CHECK(e.game->database == "Club");
                CHECK(e.game->white == "Tester, Sam");
            }
        }
        CHECK(total.games == 4);
        CHECK(total.found == 2);  // 10.Ng5 in both Italian games
        CHECK(state.finished());

        // The random mover as the analysis engine: one line a position, never two, nothing found; paused, then
        // resumed after a restart from the places done.
        EngineEntry mover;
        mover.name       = "mover";
        mover.cmd        = fcg::test::randomMover();
        mover.protocol   = "uci";
        HuntState again  = state;
        again.done_below = 0;
        again.done_above.clear();
        again.markDone(1);  // the Gambit gone through before a restart
        setup.state     = again;
        setup.searchers = [mover] { return engineHuntSearcher(mover); };
        std::vector<HuntResult> rest;
        {
            ExerciseHunt hunt(setup);
            hunt.setPaused(true);
            hunt.setPaused(false);
            REQUIRE(waitUntil([&] {
                for (auto& r : hunt.take()) rest.push_back(std::move(r));
                return hunt.ended();
            }));
            for (auto& r : hunt.take()) rest.push_back(std::move(r));
            CHECK(hunt.error().empty());
            CHECK(hunt.finished());
        }
        REQUIRE(rest.size() == 3);
        HuntCounts mover_counts;
        for (const auto& r : rest) {
            CHECK(r.index != 1);
            mover_counts.add(r.counts);
            CHECK(r.exercises.empty());
        }
        CHECK(mover_counts.positions == 20);  // both Italian games, from move 10; the short game none

        // Cancelled at once: no process left behind, its games not counted done.
        {
            setup.state            = state;
            setup.state.done_below = 0;
            setup.state.done_above.clear();
            ExerciseHunt hunt(setup);
            hunt.setAllowance(0);  // every process waits
            hunt.cancel();
            REQUIRE(waitUntil([&] { return hunt.ended(); }));
            CHECK(hunt.take().empty());
            CHECK_FALSE(hunt.finished());
        }
    }
}
