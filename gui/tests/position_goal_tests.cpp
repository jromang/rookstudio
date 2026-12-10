// A position played out against the engine with a goal (#208, mockup M27, Position): the goal proposed from the
// starting evaluation, the rules that reach or fail it, the grades of the user's moves (the review's thresholds), what
// a move changed (the commentary's facts, two at most, the most telling first), the summary of a game, its accuracy;
// the kept game's goal in play/games.jsonl and in the game kept for the next launch, read back; the positions before a
// mistake made cards of the day's review, kept, due, graded; and the module of the played positions without App, a
// context of the test's own answering what it asks.
//
// The position is the Opera game after 8...c6 (Paris 1858, public domain), the moves those the mockup shows.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include <chess.hpp>

#include "app_context.hpp"
#include "databases.hpp"
#include "engine_play.hpp"
#include "focus_words.hpp"
#include "jobs.hpp"
#include "noon_clock.hpp"
#include "played_positions.hpp"
#include "position_goal.hpp"
#include "review_queue.hpp"
#include "test_support.hpp"
#include "training.hpp"
#include "training_kind.hpp"

using namespace fcg;
using namespace fcg::test;
namespace fs = std::filesystem;

namespace {

constexpr const char* OPERA = "rn2kb1r/pp2qppp/2p2n2/4p3/2B1P3/1QN5/PPP2PPP/R1B1K2R w KQkq - 0 9";

// The board after `moves` (UCI) from the Opera's position.
chess::Board after(std::initializer_list<const char*> moves) {
    chess::Board board(OPERA);
    for (const char* m : moves) board.makeMove(chess::uci::uciToMove(board, m));
    return board;
}

std::string fenAfter(std::initializer_list<const char*> moves) { return after(moves).getFen(); }

AnalysisLine line(int cp, std::vector<std::string> pv, int depth = 12) {
    AnalysisLine l;
    l.depth = depth;
    l.score = fastchess::Score{fastchess::ScoreType::CP, cp};
    l.pv    = std::move(pv);
    return l;
}

GradedMove graded(const chess::Board& before, const char* move, int best_cp, int played_cp,
                  std::vector<std::string> best_pv, std::vector<std::string> played_pv) {
    const auto m = chess::uci::uciToMove(before, move);
    const auto g = gradeMove(before, m, line(best_cp, std::move(best_pv)), line(played_cp, std::move(played_pv)));
    REQUIRE(g);
    return *g;
}

bool has(const std::vector<MoveChange>& changes, MoveChange::Kind kind) {
    return std::any_of(changes.begin(), changes.end(), [&](const MoveChange& c) { return c.kind == kind; });
}

}  // namespace

TEST_CASE("position goal: the goal proposed from the starting evaluation, and its span") {
    CHECK(proposedGoal(259) == PlayGoal::Keep);  // the Opera after 8...c6, Gaia 4.5.1's +2.59
    CHECK(proposedGoal(300) == PlayGoal::Win);
    CHECK(proposedGoal(1000) == PlayGoal::Win);
    CHECK(proposedGoal(299) == PlayGoal::Keep);
    CHECK(proposedGoal(100) == PlayGoal::Keep);
    CHECK(proposedGoal(99) == PlayGoal::Hold);
    CHECK(proposedGoal(0) == PlayGoal::Hold);
    CHECK(proposedGoal(-400) == PlayGoal::Hold);
    CHECK(proposedSpan(PlayGoal::Keep) == GOAL_MOVES);
    CHECK(proposedSpan(PlayGoal::Hold) == 12);
    CHECK(proposedSpan(PlayGoal::Win) == 0);  // to the end
    CHECK(goalLine(PlayGoal::Hold) == -100);
    CHECK(goalLine(PlayGoal::Win) == 100);
    CHECK(goalEndLine(PlayGoal::Win) == 300);
    CHECK(spanText(0) == "to the end");
    CHECK(spanText(12) == "12 moves");
    CHECK(goalRulesText().find("3 of your moves in a row") != std::string::npos);
}

TEST_CASE("position goal: keeping the advantage, reached over its moves, failed below +1 three moves in a row") {
    GoalTrack keep;
    keep.goal  = PlayGoal::Keep;
    keep.moves = 4;
    for (const int cp : {280, 150, 90, 120}) goalAfterMove(keep, cp);
    CHECK(keep.state == GoalState::Reached);
    CHECK(keep.why == GoalWhy::Span);
    CHECK(keep.played == 4);
    CHECK(goalVerdictText(keep) == "Goal reached: the advantage kept");

    // Two moves below the line, then one above: counted again from zero.
    GoalTrack again = keep;
    again.state     = GoalState::Playing;
    again.played = again.below = 0;
    again.moves                = 12;
    for (const int cp : {80, 60, 150, 70, 90}) goalAfterMove(again, cp);
    CHECK(again.state == GoalState::Playing);
    CHECK(again.below == 2);
    goalAfterMove(again, 50);
    CHECK(again.state == GoalState::Failed);
    CHECK(again.why == GoalWhy::Below);
    CHECK(again.lost_at == 6);
    CHECK(goalWhyText(again) == "below +1.00 for 3 of your moves in a row (moves 4 to 6 of the goal)");
    // Nothing changes once decided.
    goalAfterMove(again, 300);
    CHECK(again.played == 6);

    // Below the line after the last of its moves.
    GoalTrack late;
    late.goal  = PlayGoal::Keep;
    late.moves = 2;
    goalAfterMove(late, 200);
    goalAfterMove(late, 40);
    CHECK(late.state == GoalState::Failed);
    CHECK(late.why == GoalWhy::EndBelow);

    // A move not graded counts as played and leaves the run as it was.
    GoalTrack unknown;
    unknown.goal  = PlayGoal::Keep;
    unknown.moves = 12;
    goalAfterMove(unknown, 50);
    goalAfterMove(unknown, std::nullopt);
    goalAfterMove(unknown, 50);
    CHECK(unknown.played == 3);
    CHECK(unknown.below == 2);
    CHECK(unknown.state == GoalState::Playing);

    // The game's end: a win reaches it, a draw or a loss fails it; given up, failed.
    GoalTrack won = unknown;
    goalAtEnd(won, 1);
    CHECK(won.state == GoalState::Reached);
    CHECK(won.why == GoalWhy::Mate);
    GoalTrack drawn = unknown;
    goalAtEnd(drawn, 0);
    CHECK(drawn.state == GoalState::Failed);
    CHECK(goalVerdictText(drawn) == "Goal not reached: the advantage not kept");
    GoalTrack stopped = unknown;
    goalAtEnd(stopped, std::nullopt);
    CHECK(stopped.why == GoalWhy::Stopped);
    GoalTrack given = unknown;
    goalGivenUp(given);
    CHECK(given.state == GoalState::Failed);
    CHECK(given.why == GoalWhy::GivenUp);
}

TEST_CASE("position goal: holding the draw, and winning") {
    GoalTrack hold;
    hold.goal  = PlayGoal::Hold;
    hold.moves = 3;
    for (const int cp : {-50, -150, -90}) goalAfterMove(hold, cp);
    CHECK(hold.state == GoalState::Reached);  // −0.90 after the last: held
    GoalTrack lost;
    lost.goal  = PlayGoal::Hold;
    lost.moves = 12;
    for (const int cp : {-150, -200, -120}) goalAfterMove(lost, cp);
    CHECK(lost.state == GoalState::Failed);
    GoalTrack drawn;
    drawn.goal = PlayGoal::Hold;
    goalAtEnd(drawn, 0);
    CHECK(drawn.state == GoalState::Reached);
    CHECK(drawn.why == GoalWhy::Drawn);
    GoalTrack mated;
    mated.goal = PlayGoal::Hold;
    goalAtEnd(mated, -1);
    CHECK(mated.state == GoalState::Failed);

    // Win: no span; the tables, mate or the engine's resignation reach it, a draw fails it.
    GoalTrack win;
    win.goal  = PlayGoal::Win;
    win.moves = 0;
    for (int i = 0; i < 30; ++i) goalAfterMove(win, 400);
    CHECK(win.state == GoalState::Playing);
    goalAfterMove(win, 600, 1);
    CHECK(win.state == GoalState::Reached);
    CHECK(win.why == GoalWhy::Tables);
    GoalTrack tables_draw;
    tables_draw.goal  = PlayGoal::Win;
    tables_draw.moves = 0;
    goalAfterMove(tables_draw, 0, 0);
    CHECK(tables_draw.state == GoalState::Failed);
    GoalTrack resigned;
    resigned.goal  = PlayGoal::Win;
    resigned.moves = 0;
    goalAtEnd(resigned, 1, true);
    CHECK(resigned.why == GoalWhy::Resigned);
    GoalTrack slipped;
    slipped.goal  = PlayGoal::Win;
    slipped.moves = 0;
    for (const int cp : {90, 80, 70}) goalAfterMove(slipped, cp);
    CHECK(slipped.state == GoalState::Failed);
    // A position of the day's review plays Win over its moves: the evaluation still +3 or more after them.
    GoalTrack review;
    review.goal  = PlayGoal::Win;
    review.moves = GOAL_REVIEW_MOVES;
    for (const int cp : {500, 450, 400, 320}) goalAfterMove(review, cp);
    CHECK(review.state == GoalState::Reached);
    GoalTrack short_of = review;
    short_of.state     = GoalState::Playing;
    short_of.played    = 3;
    goalAfterMove(short_of, 250);
    CHECK(short_of.state == GoalState::Failed);
}

TEST_CASE("position goal: the goal's tags read back") {
    CHECK(goalTag(PlayGoal::Keep, 12) == "keep the advantage, 12 moves");
    CHECK(goalTag(PlayGoal::Hold, 4) == "hold the draw, 4 moves");
    CHECK(goalTag(PlayGoal::Win, 0) == "win, to the end");
    for (const auto goal : {PlayGoal::Keep, PlayGoal::Hold, PlayGoal::Win})
        for (const int moves : {0, 4, 12, 20}) {
            const auto back = goalOfTag(goalTag(goal, moves));
            REQUIRE(back);
            CHECK(back->first == goal);
            CHECK(back->second == moves);
        }
    CHECK_FALSE(goalOfTag("keep the advantage"));
    CHECK_FALSE(goalOfTag("draw, 12 moves"));
    CHECK_FALSE(goalOfTag("win, twelve moves"));
    CHECK(goalResultTag(GoalState::Reached) == "reached");
    CHECK(goalStateOfTag("not reached") == GoalState::Failed);
    CHECK(goalStateOfTag(goalResultTag(GoalState::Playing)) == GoalState::Playing);
}

TEST_CASE("position goal: a move graded against the engine's best, with the review's thresholds") {
    const auto before = after({"c1g5", "e8d8", "c4f7", "d8c7"});  // 11.? in the mockup
    // The engine's own move: the best.
    auto best = graded(before, "e1c1", 280, 280, {"e1c1", "c7b8"}, {"e1c1", "c7b8"});
    CHECK(best.grade == MoveGrade::Best);
    CHECK(best.lossPawns() == doctest::Approx(0.0));
    CHECK(best.bestPlayed());
    // A move nearly as good: excellent; a little worse: good.
    CHECK(graded(before, "a2a4", 280, 278, {"e1c1"}, {"a2a4", "a7a5"}).grade == MoveGrade::Excellent);
    CHECK(graded(before, "a2a4", 280, 240, {"e1c1"}, {"a2a4", "a7a5"}).grade == MoveGrade::Good);
    // The mockup's 11.Be3: −1.35 against 11.O-O-O (+2.80) loses 10.7 points of the chances between people, a mistake.
    const auto be3 = graded(before, "g5e3", 280, 145, {"e1c1", "h7h6"}, {"g5e3", "b8d7"});
    CHECK(be3.grade == MoveGrade::Mistake);
    CHECK(be3.lossPawns() == doctest::Approx(1.35));
    CHECK(be3.lost == doctest::Approx(10.7).epsilon(0.02));
    CHECK(bestText(be3) == "The best: 11.O-O-O (+2.80)");
    CHECK(be3.accuracy < 100.0);
    // −1.03 against +2.56, as Gaia 4.5.1 graded it at a second: an inaccuracy.
    CHECK(graded(before, "g5e3", 256, 153, {"e1c1"}, {"g5e3", "b8d7"}).grade == MoveGrade::Inaccuracy);
    // A piece given away: a blunder.
    CHECK(graded(before, "c3d5", 280, -150, {"e1c1"}, {"c3d5", "c6d5"}).grade == MoveGrade::Blunder);
    CHECK(gradeName(MoveGrade::Best) == std::string("the best"));

    // No grade without a score, or for a line that does not start with the move.
    const auto m = chess::uci::uciToMove(before, "e1c1");
    AnalysisLine none;
    none.pv = {"e1c1"};
    CHECK_FALSE(gradeMove(before, m, none, line(10, {"e1c1"})));
    CHECK_FALSE(gradeMove(before, m, line(10, {"e1c1"}), line(10, {"a2a4"})));

    // Kept and read back.
    nlohmann::json j = be3;
    const auto back  = j.get<GradedMove>();
    CHECK(back.grade == be3.grade);
    CHECK(back.fen == be3.fen);
    CHECK(back.best_pv == be3.best_pv);
    CHECK(back.played_cp == 145);
    REQUIRE(back.best_score);
    CHECK(back.best_score->value == 280);
    CHECK(back.accuracy == doctest::Approx(be3.accuracy));
}

TEST_CASE("position goal: the counts and the accuracy of a game's graded moves") {
    // The mockup's four moves and the engine's answers.
    ReplayGame game;
    game.start_fen = OPERA;
    chess::Board board(OPERA);
    for (const char* m : {"c1g5", "e8d8", "c4f7", "d8c7", "g5e3", "b8d7", "e1c1", "d7c5"}) {
        ReplayMove r;
        r.move  = chess::uci::uciToMove(board, m);
        r.mover = board.sideToMove();
        r.san   = chess::uci::moveToSan(board, r.move);
        board.makeMove(r.move);
        game.moves.push_back(r);
    }
    std::vector<GradedMove> moves;
    moves.push_back(graded(after({}), "c1g5", 259, 259, {"c1g5", "e8d8"}, {"c1g5", "e8d8"}));
    moves.back().ply = 0;
    moves.push_back(graded(after({"c1g5", "e8d8"}), "c4f7", 270, 268, {"e1c1", "d8c7"}, {"c4f7", "d8c7"}));
    moves.back().ply = 2;
    moves.push_back(
        graded(after({"c1g5", "e8d8", "c4f7", "d8c7"}), "g5e3", 280, 145, {"e1c1", "b8d7"}, {"g5e3", "b8d7"}));
    moves.back().ply = 4;
    moves.push_back(graded(after({"c1g5", "e8d8", "c4f7", "d8c7", "g5e3", "b8d7"}), "e1c1", 160, 160, {"e1c1", "d7c5"},
                           {"e1c1", "d7c5"}));
    moves.back().ply  = 6;
    const auto counts = gradeCounts(moves);
    CHECK(counts.of(MoveGrade::Best) == 2);
    CHECK(counts.of(MoveGrade::Excellent) == 1);
    CHECK(counts.of(MoveGrade::Mistake) == 1);
    const auto accuracy = gradedAccuracy(game, false, moves);
    REQUIRE(accuracy);
    CHECK(*accuracy > 50.0);
    CHECK(*accuracy < 99.0);
    // Without the mistake, better.
    auto clean = moves;
    clean[2]   = graded(after({"c1g5", "e8d8", "c4f7", "d8c7"}), "g5e3", 280, 280, {"g5e3", "b8d7"}, {"g5e3", "b8d7"});
    clean[2].ply         = 4;
    const auto perfectly = gradedAccuracy(game, false, clean);
    REQUIRE(perfectly);
    CHECK(*perfectly > *accuracy);
    // A move left out between them: the review cannot tell, the moves' own accuracies' mean.
    std::vector<GradedMove> gap{moves[0], moves[2]};
    const auto mean = gradedAccuracy(game, false, gap);
    REQUIRE(mean);
    CHECK(*mean == doctest::Approx((moves[0].accuracy + moves[2].accuracy) / 2.0));
    CHECK_FALSE(gradedAccuracy(game, false, {}));
}

TEST_CASE("position goal: what a move changed, two facts at most, the most telling first") {
    using K = MoveChange::Kind;
    // 9.Bg5 pins the knight on f6 to the queen on e7.
    const auto bg5 = moveChanges(OPERA, "c1g5", std::vector<std::string>{"c1g5"});
    REQUIRE_FALSE(bg5.empty());
    CHECK(bg5.front().kind == K::PinMade);
    CHECK(changeText(bg5.front()) == "Pins the knight on f6 to the queen on e7.");
    CHECK(bg5.size() <= CHANGES_SAID);
    // 9...Kd8: the black king can no longer castle, said once.
    const auto kd8 = moveChanges(fenAfter({"c1g5"}), "e8d8", std::vector<std::string>{"e8d8"});
    REQUIRE_FALSE(kd8.empty());
    CHECK(kd8.front().kind == K::LosesCastling);
    CHECK(kd8.front().side == commentary::Color::Black);
    CHECK_FALSE(has(kd8, K::KingExposed));
    CHECK(changeText(kd8.front()) == "The black king can no longer castle.");
    // 10.Bxf7 wins a pawn, the engine's line settling it.
    const auto bxf7 = moveChanges(fenAfter({"c1g5", "e8d8"}), "c4f7", std::vector<std::string>{"c4f7", "d8c7", "e1c1"});
    REQUIRE_FALSE(bxf7.empty());
    CHECK(bxf7.front().kind == K::WinsMaterial);
    CHECK(bxf7.front().pawns == 1);
    CHECK(changeText(bxf7.front()) == "Wins a pawn.");
    // The engine's reply its user's line already counted says nothing of the material.
    const auto counted = moveChanges(fenAfter({"c1g5", "e8d8"}), "c4f7", std::vector<std::string>{"c4f7"}, false);
    CHECK_FALSE(has(counted, K::WinsMaterial));
    // 11.Be3 lifts the pin.
    const auto be3 = moveChanges(fenAfter({"c1g5", "e8d8", "c4f7", "d8c7"}), "g5e3", std::vector<std::string>{"g5e3"});
    REQUIRE_FALSE(be3.empty());
    CHECK(be3.front().kind == K::PinLifted);
    CHECK(changeText(be3.front()) == "The pin on the knight on f6 is lifted.");
    // 12.O-O-O: the white king in safety, a rook on the open d-file.
    const auto castles = moveChanges(fenAfter({"c1g5", "e8d8", "c4f7", "d8c7", "g5e3", "b8d7"}), "e1c1",
                                     std::vector<std::string>{"e1c1"});
    REQUIRE(castles.size() == 2);
    CHECK(castles[0].kind == K::Castles);
    CHECK(castles[1].kind == K::RookOpenFile);
    CHECK(changesText(castles) == "Castles: the white king in safety. A rook on the open d-file.");
    // 12...Nc5 threatens the queen on b3.
    const auto nc5 = moveChanges(fenAfter({"c1g5", "e8d8", "c4f7", "d8c7", "g5e3", "b8d7", "e1c1"}), "d7c5",
                                 std::vector<std::string>{"d7c5"});
    REQUIRE_FALSE(nc5.empty());
    CHECK(nc5.front().kind == K::Threat);
    CHECK(changeText(nc5.front()) == "Threatens to win the queen on b3.");
    // A quiet move that changes nothing says nothing; a move that does not play, nothing either.
    const auto kd2 = moveChanges("4k3/8/8/8/8/8/8/4K2R w K - 0 1", "e1d2", std::vector<std::string>{"e1d2"});
    REQUIRE(kd2.size() == 1);
    CHECK(kd2[0].kind == K::LosesCastling);
    CHECK(moveChanges("4k3/8/8/8/8/8/8/R3K3 w - - 0 1", "a1a2", std::vector<std::string>{"a1a2"}).empty());
    CHECK(moveChanges(OPERA, "e1e8", std::vector<std::string>{"e1e8"}).empty());
}

TEST_CASE("position goal: the summary of a game, what cost something first, four at most, in the game's order") {
    std::vector<SummaryItem> all;
    const auto item = [&](const char* move, MoveChange::Kind kind, int rank, double cost = 0) {
        SummaryItem i;
        i.move        = move;
        i.change.kind = kind;
        i.change.rank = rank;
        i.change.side = commentary::Color::Black;
        i.cost        = cost;
        all.push_back(i);
    };
    item("9.Bg5", MoveChange::Kind::DevelopmentLead, 6);
    item("9…Kd8", MoveChange::Kind::LosesCastling, 3);
    item("10.Bxf7", MoveChange::Kind::WinsMaterial, 1);
    item("11.Be3", MoveChange::Kind::LeadGone, 6, 1.35);
    item("12.O-O-O", MoveChange::Kind::Castles, 3);
    item("12…Nc5", MoveChange::Kind::MateThreat, 0);
    all[2].change.pawns = 1;
    const auto chosen   = summaryItems(all);
    REQUIRE(chosen.size() == SUMMARY_ITEMS);
    CHECK(chosen[0].move == "9…Kd8");
    CHECK(chosen[1].move == "10.Bxf7");
    CHECK(chosen[2].move == "11.Be3");  // what cost something, whatever its rank
    CHECK(chosen[3].move == "12…Nc5");
    CHECK(summaryText(std::vector<SummaryItem>{chosen[0], chosen[2]}) ==
          "9…Kd8: The black king can no longer castle. 11.Be3: Black's lead in development is gone. It cost 1.35.");
}

TEST_CASE("position goal: a game with a goal kept in play/games.jsonl and in the game kept, read back") {
    ScratchDir dir("position_goal_kept");
    PlayedGame plain;
    plain.engine   = "Gaia 4.5.1";
    plain.strength = "full";
    plain.result   = "1-0";
    plain.plies    = 30;
    appendPlayedGame(dir.path(), plain);
    PlayedGame graded_game    = plain;
    graded_game.result        = "*";
    graded_game.goal.goal     = PlayGoal::Keep;
    graded_game.goal.moves    = 12;
    graded_game.goal.state    = GoalState::Reached;
    graded_game.goal.accuracy = 81.0;
    graded_game.goal.grades   = {7, 3, 0, 1, 1, 0};
    appendPlayedGame(dir.path(), graded_game);
    // The game without a goal writes its line as before.
    std::ifstream in(dir.path() / "games.jsonl");
    std::string first;
    std::getline(in, first);
    CHECK(first.find("goal") == std::string::npos);
    CHECK(first.find("grades") == std::string::npos);
    const auto games = readPlayedGames(dir.path());
    REQUIRE(games.size() == 2);
    CHECK(games[0].goal == GoalRecord{});
    CHECK(games[1].goal == graded_game.goal);
    CHECK(goalRecordText(games[1].goal) == "graded, goal: Keep the advantage, reached");
    // Counted apart in the level's results, whatever their result.
    const auto tally = playTally(games, "Gaia 4.5.1", "full");
    CHECK(tally.games == 1);
    CHECK(tally.won == 1);
    CHECK(tally.with_goal == 1);
    CHECK(tally.goals_reached == 1);

    // The game kept for the next launch: its goal followed so far, its moves graded.
    KeptGame kept;
    kept.engine        = "Gaia 4.5.1";
    kept.start_fen     = OPERA;
    kept.settings.goal = PlayGoal::Keep;
    kept.moves         = {"c1g5", "e8d8"};
    kept.times         = {1500, 4000};
    kept.goal.goal     = PlayGoal::Keep;
    kept.goal.moves    = 12;
    kept.goal.played   = 1;
    kept.goal.start_cp = 259;
    kept.goal.last_cp  = 259;
    kept.graded.push_back(graded(after({}), "c1g5", 259, 259, {"c1g5", "e8d8"}, {"c1g5", "e8d8"}));
    kept.card = "a position";
    REQUIRE(writeKeptGame(dir.path(), kept));
    const auto back = readKeptGame(dir.path());
    REQUIRE(back);
    CHECK(back->settings.goal == PlayGoal::Keep);
    CHECK(back->goal.goal == PlayGoal::Keep);
    CHECK(back->goal.moves == 12);
    CHECK(back->goal.played == 1);
    CHECK(back->goal.start_cp == 259);
    CHECK(back->goal.state == GoalState::Playing);
    REQUIRE(back->graded.size() == 1);
    CHECK(back->graded[0].move == "c1g5");
    CHECK(back->graded[0].grade == MoveGrade::Best);
    CHECK(back->card == "a position");
    // A game without a goal keeps none.
    KeptGame none = kept;
    none.goal     = {};
    none.graded.clear();
    REQUIRE(writeKeptGame(dir.path(), none));
    CHECK_FALSE(readKeptGame(dir.path())->goal.on());

    // The Play page's goal kept with its choice.
    PlaySettings s;
    s.goal       = PlayGoal::Hold;
    s.goal_moves = 8;
    REQUIRE(writePlaySettings(dir.path(), s));
    const auto read = readPlaySettings(dir.path());
    CHECK(read.goal == PlayGoal::Hold);
    CHECK(read.goal_moves == 8);
}

TEST_CASE("position goal: the positions before a mistake made cards of the day's review, one a position") {
    ScratchDir dir("position_goal_cards");
    const auto scheduler = trainingScheduler();
    const int64_t now    = 1'800'000'000;
    const auto before    = after({"c1g5", "e8d8", "c4f7", "d8c7"});
    std::vector<GradedMove> moves;
    moves.push_back(graded(after({}), "c1g5", 259, 259, {"c1g5"}, {"c1g5", "e8d8"}));
    moves.push_back(graded(before, "g5e3", 280, 145, {"e1c1", "b8d7"}, {"g5e3", "b8d7"}));
    moves.push_back(graded(before, "c3d5", 280, -150, {"e1c1"}, {"c3d5", "c6d5"}));  // the same position again
    const auto cards = cardsOfGame(moves, true, PlayGoal::Keep, now, scheduler);
    REQUIRE(cards.size() == 1);
    CHECK(cards[0].fen == before.getFen());
    CHECK(cards[0].goal == PlayGoal::Keep);
    CHECK(cards[0].best == "e1c1");
    CHECK(cards[0].said == "11.Be3 (-1.35), the best 11.O-O-O");
    CHECK(cards[0].card.due <= now + 600);  // back within the day

    PositionCards kept(dir.path());
    CHECK(kept.add(cards) == 1);
    CHECK(kept.add(cards) == 0);  // a position that has its card keeps it
    CHECK(kept.dueCount(now + 3600) == 1);
    CHECK(kept.dueCount(now - 3600) == 0);
    // Read back by another instance, graded, due later.
    PositionCards again(dir.path());
    REQUIRE(again.all().size() == 1);
    CHECK(again.all()[0] == cards[0]);
    REQUIRE(again.grade(cards[0].fen, study::fsrs::Rating::Good, now + 700, scheduler));
    CHECK(again.find(cards[0].fen)->card.due > now + 700);
    CHECK(PositionCards(dir.path()).find(cards[0].fen)->card.reps == 2);

    GradeCounts clean, mistaken;
    mistaken.by_grade[static_cast<std::size_t>(MoveGrade::Mistake)] = 1;
    CHECK(playedRating(GoalState::Reached, clean, 0) == study::fsrs::Rating::Good);
    CHECK(playedRating(GoalState::Reached, clean, 1) == study::fsrs::Rating::Hard);
    CHECK(playedRating(GoalState::Reached, mistaken, 0) == study::fsrs::Rating::Hard);
    CHECK(playedRating(GoalState::Failed, clean, 0) == study::fsrs::Rating::Again);
}

namespace {

// What the module of the played positions asks of App: a scratch profile, a clock at noon, a Training page that only
// remembers what it was told, the cards it was asked to play.
class FakeApp final : public PlayedPositionsContext {
   public:
    explicit FakeApp(const fs::path& profile) : profile_(profile), shelf_(jobs_, profile) {}

    int frame() const override { return 0; }
    double seconds() const override { return 100; }
    bool shortcutPressed(int) const override { return false; }
    bool scripted() const override { return false; }
    fs::path profileDir() const override { return profile_; }
    DatabaseShelf& shelf() override { return shelf_; }
    void toast(const std::string&) override {}
    JobGroup& jobs() override { return jobs_; }
    int64_t now() const override { return clock_.now(); }
    const TrainingSettings& trainingSettings() override { return settings_; }
    void setTrainingSettings(const TrainingSettings& s) override { settings_ = s; }
    void showTrainingPage(TrainingPart) override {}
    bool trainingShown() const override { return false; }
    void setEnterStartsPuzzles(bool) override {}
    void reviewOnly(ReviewKind kind) override { only = kind; }
    bool reviewRunning() const override { return false; }
    bool nextReview() override { return false; }
    void stopReview() override {}
    void drawReviewNext(bool) override {}
    bool liveGameOn() const override { return false; }
    bool playPositionCard(const PositionCard& card) override {
        played.push_back(card.fen);
        return true;
    }
    void playBoardPosition() override { ++board_position; }
    const GoalRecord* lastGoalGame() override { return last ? &*last : nullptr; }

    std::vector<std::string> played;
    int board_position = 0;
    std::optional<GoalRecord> last;
    std::optional<ReviewKind> only;

   private:
    fs::path profile_;
    JobGroup jobs_;
    NoonClock clock_;
    DatabaseShelf shelf_;
    TrainingSettings settings_;
};

// The Today part's cards as the page lays them out, written down.
class Cards final : public TodayCards {
   public:
    void card(const char*, ui::Icon, const char* name, const char*, const std::string& stat,
              const std::function<void()>& then) override {
        names.push_back(name);
        stats.push_back(stat);
        if (then) then();
    }
    std::vector<std::string> names, stats;
};

}  // namespace

TEST_CASE("position goal: the played positions in the day's review, after the courses, and the Today card") {
    ScratchDir dir("position_goal_page");
    FakeApp app(dir.path());
    PlayedPositionsPage page(app);
    CHECK(page.reviewKind() == ReviewKind::Played);
    // The calculation exercises come right after them (#211).
    const auto& kinds = reviewKinds();
    CHECK(std::find(kinds.begin(), kinds.end(), ReviewKind::Played) + 1 ==
          std::find(kinds.begin(), kinds.end(), ReviewKind::Calculation));
    CHECK(page.cardsAfter() == TrainingPart::GuessMoves);
    CHECK_FALSE(page.onBoard());
    CHECK(page.reviewCount().due == 0);
    CHECK(page.reviewSteps().empty());

    // A game's mistakes: two positions, cards due today.
    std::vector<GradedMove> moves;
    moves.push_back(graded(after({"c1g5", "e8d8", "c4f7", "d8c7"}), "g5e3", 280, 145, {"e1c1"}, {"g5e3", "b8d7"}));
    moves.push_back(graded(after({"c1g5", "e8d8"}), "c3d5", 270, -100, {"c4f7"}, {"c3d5", "c6d5"}));
    CHECK(page.gameEnded(moves, true, PlayGoal::Keep) == 2);
    const auto count = page.reviewCount();
    CHECK(count.due == 2);
    CHECK(count.answer_ms > 0);
    CHECK(page.dueWords(1) == "moment of a played position");
    CHECK(page.dueWords(2) == "moments of played positions");
    CHECK(page.reviewNextLabel(0) == "Next: 2 moments of played positions");
    const auto steps = page.reviewSteps();
    REQUIRE(steps.size() == 2);
    // Each step plays the next card not played yet in this review.
    REQUIRE(page.startReviewStep(steps[0]));
    REQUIRE(page.startReviewStep(steps[1]));
    CHECK_FALSE(page.startReviewStep(0));
    REQUIRE(app.played.size() == 2);
    CHECK(app.played[0] != app.played[1]);
    // Played again: the goal reached without a mistake, the card comes back later.
    page.cardPlayed(app.played[0], GoalState::Reached, GradeCounts{}, 0);
    CHECK(page.reviewCount().due == 1);
    page.cardPlayed(app.played[1], GoalState::Failed, GradeCounts{}, 0);  // Again: back within the day
    CHECK(page.reviewCount().due == 1);

    // The Today card: the Board's position, the last game with a goal; a click leads to the Play page's sheet.
    Cards cards;
    page.drawTodayCards(cards);
    REQUIRE(cards.names.size() == 1);
    CHECK(cards.names[0] == "Play a position");
    CHECK(cards.stats[0] == "the Board's position");
    CHECK(app.board_position == 1);
    GoalRecord last;
    last.goal     = PlayGoal::Keep;
    last.state    = GoalState::Reached;
    last.accuracy = 81.0;
    app.last      = last;
    Cards again;
    page.drawTodayCards(again);
    CHECK(again.stats[0] == "the Board's position · the last: 81 %, goal reached");

    // Its focus word: the day's review of the played positions alone.
    FocusWords words("played-review");
    page.addFocusWords(words, "played-review");
    CHECK(app.only == ReviewKind::Played);
}
