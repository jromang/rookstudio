// The quality of the moves over many games (#175, move_quality.hpp, quality_job.hpp): one side of a hand-worked game
// read from its review (the same figures as the Review tab's), a player's games pooled (the mean of the games'
// accuracies, the loss and the agreement over their moves, the blunders per 100 moves), where their errors fall and
// what their winning positions cost them; a review kept reused, a game's own [%eval] counted apart, partial [%eval]
// left to the engine; "Plays like"'s sums kept beside the analyses; a place's games read (under 20 games, no estimate);
// the analysis in the background with the mock engine (pause, cancel, partial results) and a network written by the
// test for Maia-3's part. The players are invented.

#include <doctest/doctest.hpp>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <study/import.hpp>
#include <study/imported_game.hpp>
#include <study/plays_like.hpp>
#include <study/store.hpp>

#include "board_text.hpp"
#include "game_analysis.hpp"
#include "game_graph.hpp"
#include "maia3_net.hpp"
#include "mock_engines.hpp"
#include "move_quality.hpp"
#include "quality_job.hpp"
#include "review_stats.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;
using namespace std::chrono_literals;

namespace {

void setEnv(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}

struct ScopedEnv {
    const char* name;
    ScopedEnv(const char* n, const char* value) : name(n) { setEnv(n, value); }
    ~ScopedEnv() { setEnv(name, nullptr); }
};

// The Fried Liver's sixteen plies.
const char* const FRIED = "1. e4 e5 2. Nf3 Nc6 3. Bc4 Nf6 4. Ng5 d5 5. exd5 Nxd5 6. Nxf7 Kxf7 7. Qf3+ Ke6 8. Nc3 Ncb4";
// White's evaluation of each position, before each move and after the last (centipawns): White wins (+2.50) at move
// 3, is winning (+3.00) before 5.exd5, gives it back there; Black then wins and is winning before 8…Ncb4.
constexpr int WHITE_CP[17] = {20, 30, 25, 40, 35, 250, 260, 300, 300, 20, 30, 10, 0, 0, -250, -260, -300};

ReplayGame friedLiver(const std::string& headers = "[Result \"1/2-1/2\"]") {
    std::string error;
    auto game = readPgnGame(headers + "\n\n" + FRIED + " 1/2-1/2\n", error);
    REQUIRE_MESSAGE(game, error);
    REQUIRE(game->moves.size() == 16);
    return *game;
}

// Its review: each position's score from its side to move's view; the best move the one played at White's moves but
// 5.exd5, and at Black's first two.
GameReview friedReview(const ReplayGame& game) {
    GameReview r;
    r.engine = "hand";
    r.positions.resize(17);
    for (std::size_t p = 0; p <= 16; ++p) {
        const int cp         = p % 2 == 0 ? WHITE_CP[p] : -WHITE_CP[p];
        r.positions[p].score = fastchess::Score{fastchess::ScoreType::CP, cp};
        if (p == 16) continue;
        const auto played   = chess::uci::moveToUci(game.moves[p].move);
        const bool same     = (p % 2 == 0 && p != 8) || p == 1 || p == 3;
        r.positions[p].best = same ? played : (p % 2 == 0 ? "a2a3" : "a7a6");
    }
    return r;
}

// The same game, its evaluations written into it as Lichess writes [%eval] (White's, in pawns, after each move);
// after one move of `every`, the others without.
std::string friedWithEvals(int every = 1, const std::string& headers = "") {
    static const char* const san[16] = {"e4",   "e5",   "Nf3",  "Nc6",  "Bc4",  "Nf6", "Ng5", "d5",
                                        "exd5", "Nxd5", "Nxf7", "Kxf7", "Qf3+", "Ke6", "Nc3", "Ncb4"};
    std::string moves;
    for (int ply = 0; ply < 16; ++ply) {
        if (ply % 2 == 0) moves += fmt::format("{}. ", ply / 2 + 1);
        moves += san[ply];
        if (ply % every == 0) moves += fmt::format(" {{[%eval {:.2f}]}}", WHITE_CP[ply + 1] / 100.0);
        moves += ' ';
    }
    return headers + "[Result \"1/2-1/2\"]\n\n" + moves + "1/2-1/2\n";
}

}  // namespace

TEST_CASE("move quality: one side of a hand-worked game, as the Review tab counts it, its errors placed") {
    const auto game   = friedLiver();
    const auto review = friedReview(game);
    const auto judged = reviewMoves(game, false, review);
    const auto stats  = gameStats(game, false, review, judged, gamePhases(game, false));
    const auto white  = qualitySide(game, true, review, QualitySource::Review);
    const auto black  = qualitySide(game, false, review, QualitySource::Review);

    CHECK(white.source == QualitySource::Review);
    CHECK(white.moves == 8);
    CHECK(black.moves == 8);
    // The review's own figures.
    REQUIRE(white.accuracy);
    REQUIRE(stats[0].accuracy);
    CHECK(*white.accuracy == doctest::Approx(*stats[0].accuracy));
    CHECK(*black.accuracy == doctest::Approx(*stats[1].accuracy));
    CHECK(white.judgements == stats[0].judgements);
    CHECK(black.judgements == stats[1].judgements);
    // The loss by hand: White 280 (5.exd5) + 20 (6.Nxf7) + 10 (8.Nc3); Black 10 (3…Nf6) + 10 (5…Nxd5).
    CHECK(white.loss == doctest::Approx(310));
    CHECK(black.loss == doctest::Approx(20));
    CHECK(white.loss / white.moves == doctest::Approx(*stats[0].average_loss));
    // The agreement: seven of White's eight moves, two of Black's.
    CHECK(white.agree == 7);
    CHECK(white.agree_of == 8);
    CHECK(black.agree == 2);
    CHECK(static_cast<double>(white.agree) / white.agree_of == doctest::Approx(*stats[0].agreement));
    // Where they stood before each move: White winning before 4.Ng5 and 5.exd5, equal five times, losing before
    // 8.Nc3; Black winning before 8…Ncb4, equal five times, losing twice.
    CHECK(white.standing[0].moves == 2);
    CHECK(white.standing[1].moves == 5);
    CHECK(white.standing[2].moves == 1);
    CHECK(black.standing[0].moves == 1);
    CHECK(black.standing[1].moves == 5);
    CHECK(black.standing[2].moves == 2);
    CHECK(white.standing[0].games == 1);
    REQUIRE(white.standing[0].accuracy());
    CHECK(*white.standing[0].accuracy() < *white.standing[1].accuracy());  // the mistake was made winning
    int phased = 0;
    for (const auto& p : white.phase) phased += p.moves;
    CHECK(phased == white.moves);
    // From a winning position, the move that gave back the most: 5.exd5 (ply 8); Black's only one, 8…Ncb4.
    CHECK(white.slip == 8);
    CHECK(black.slip == 15);
    // No difficulty known: no sharp or calm.
    CHECK_FALSE(white.sharp_known);
    CHECK(white.sharpness[0].moves + white.sharpness[1].moves == 0);
}

TEST_CASE("move quality: a player's games pooled, where their errors fall, what their winning positions cost") {
    std::vector<QualityEntry> entries(4);
    {
        auto& a           = entries[0];
        a.game            = 3;
        a.side.source     = QualitySource::Review;
        a.side.moves      = 20;
        a.side.accuracy   = 90;
        a.side.loss       = 400;
        a.side.agree      = 10;
        a.side.agree_of   = 20;
        a.side.judgements = {1, 0, 1};
        a.side.phase[0].add(95.0, 10);
        a.side.phase[1].add(85.0, 10);
        a.side.sharp_known = true;
        a.side.sharpness[0].add(70.0, 4);
        a.side.sharpness[1].add(95.0, 16);
        a.side.slip = 30;
        a.points    = 0.5;  // a winning position drawn
        a.own       = 2000;
        a.opponent  = 2150;  // stronger
    }
    {
        auto& b           = entries[1];
        b.game            = 7;
        b.side.source     = QualitySource::Evals;  // [%eval]: no best move
        b.side.moves      = 30;
        b.side.accuracy   = 80;
        b.side.loss       = 900;
        b.side.judgements = {2, 1, 0};
        b.side.phase[1].add(80.0, 30);
        b.side.slip = 12;
        b.points    = 1.0;  // won: it cost nothing
        b.own       = 2000;
        b.opponent  = 1850;  // weaker
    }
    {
        auto& c           = entries[2];
        c.game            = 9;
        c.side.source     = QualitySource::Review;
        c.side.moves      = 10;
        c.side.accuracy   = 70;
        c.side.loss       = 500;
        c.side.agree      = 4;
        c.side.agree_of   = 10;
        c.side.judgements = {0, 0, 2};
        c.side.slip       = 5;
        c.points          = 0.0;  // lost
        c.own             = 2000;
        c.opponent        = 2050;  // within 100 points: neither
    }
    entries[3].game = 11;  // not analysed: left out

    const auto f = poolQuality(entries);
    CHECK(f.games == 3);
    CHECK(f.from_reviews == 2);
    CHECK(f.from_evals == 1);
    CHECK(f.moves == 60);
    REQUIRE(f.accuracy);
    CHECK(*f.accuracy == doctest::Approx(80));      // the mean of the games'
    CHECK(*f.average_loss == doctest::Approx(30));  // 1 800 centipawns over 60 moves
    REQUIRE(f.agreement);
    CHECK(f.agreement_moves == 30);  // the [%eval] game's moves have no best move
    CHECK(*f.agreement == doctest::Approx(14.0 / 30));
    CHECK(*f.blunders == doctest::Approx(5));  // three in 60 moves
    CHECK(f.judgements == std::array<int, 3>{3, 1, 3});
    // By phase: the moves of each game weighed.
    CHECK(*f.phase[0].accuracy() == doctest::Approx(95));
    CHECK(*f.phase[1].accuracy() == doctest::Approx((85.0 * 10 + 80.0 * 30) / 40));
    CHECK(f.phase[1].games == 2);
    CHECK_FALSE(f.phase[2].accuracy());
    CHECK(f.sharp_games == 1);
    CHECK(*f.sharpness[0].accuracy() == doctest::Approx(70));
    // Against weaker and stronger players: 100 points or more apart.
    CHECK(f.weaker.games == 1);
    CHECK(*f.weaker.accuracy() == doctest::Approx(80));
    CHECK(f.stronger.games == 1);
    CHECK(*f.stronger.accuracy() == doctest::Approx(90));
    // What it cost: three winning positions, one drawn, one lost: a point and a half.
    CHECK(f.winning == 3);
    CHECK(f.drawn == 1);
    CHECK(f.lost == 1);
    CHECK(f.points_lost == doctest::Approx(1.5));
    REQUIRE(f.slipped.size() == 2);
    CHECK(f.slipped[0] == std::pair<uint32_t, int>{3, 30});
    CHECK(f.slipped[1] == std::pair<uint32_t, int>{9, 5});
    // Nothing analysed: nothing said.
    const auto none = poolQuality({entries[3]});
    CHECK(none.games == 0);
    CHECK_FALSE(none.accuracy);
    CHECK_FALSE(none.blunders);
}

TEST_CASE("move quality: a review kept serves first, a game's own [%eval] counted apart, a partial one analysed") {
    fcg::test::ScratchDir dir("quality-reuse");
    const auto analyses = dir / "analyses";
    std::string error;
    // [%eval] on every move: its own evaluations, read as the Review tab's second opinion reads them.
    const auto evals = readPgnGame(friedWithEvals(1), error);
    REQUIRE_MESSAGE(evals, error);
    bool partial    = false;
    const auto read = qualityReview(analyses, *evals, &partial);
    REQUIRE(read);
    CHECK(read->second == QualitySource::Evals);
    CHECK_FALSE(partial);
    const auto side = qualitySide(*evals, true, read->first, read->second);
    CHECK(side.loss == doctest::Approx(310));
    CHECK(side.agree_of == 0);  // [%eval] gives no best move
    // On one move in two: not enough, left to the engine.
    const auto half = readPgnGame(friedWithEvals(2), error);
    REQUIRE(half);
    partial = false;
    CHECK_FALSE(qualityReview(analyses, *half, &partial));
    CHECK(partial);
    // A game without either: none.
    CHECK_FALSE(qualityReview(analyses, friedLiver()));
    // A review kept with the game serves before its evaluations.
    REQUIRE(saveReview(analyses, *evals, friedReview(*evals)));
    const auto kept = qualityReview(analyses, *evals);
    REQUIRE(kept);
    CHECK(kept->second == QualitySource::Review);
    CHECK(kept->first.engine == "hand");
    CHECK(qualityReview(analyses, friedLiver())->second == QualitySource::Review);  // the same moves: the same game
}

TEST_CASE("move quality: Plays like's sums kept beside the analyses, read again for another network or opponent") {
    fcg::test::ScratchDir dir("quality-sums");
    const auto analyses = dir / "analyses";
    study::PlaysLikeSums sums;
    sums.moves = 21;
    sums.sums  = {-40, -35, -31, -30, -32, -36, -41};
    REQUIRE(keepPlaysLike(analyses, "0123456789abcdef", "maia3-5m.pt 1000", true, 2310, sums));
    auto black    = sums;
    black.sums[0] = -50;
    REQUIRE(keepPlaysLike(analyses, "0123456789abcdef", "maia3-5m.pt 1000", false, 2420, black));
    const auto back = keptPlaysLike(analyses, "0123456789abcdef", "maia3-5m.pt 1000", true, 2310);
    REQUIRE(back);
    CHECK(back->moves == 21);
    CHECK(back->sums == sums.sums);
    CHECK(keptPlaysLike(analyses, "0123456789abcdef", "maia3-5m.pt 1000", false, 2420)->sums[0] == -50);
    // Another opponent's rating, another network: read again.
    CHECK_FALSE(keptPlaysLike(analyses, "0123456789abcdef", "maia3-5m.pt 1000", true, 2300));
    CHECK_FALSE(keptPlaysLike(analyses, "0123456789abcdef", "maia3-5m.pt 2000", true, 2310));
    // Kept beside the reviews, never read as one: the dossier's count of reviews passes it by.
    CHECK(fs::is_regular_file(analyses / "0123456789abcdef.plays-like.json"));
    // Another network's sums go when the new one's are kept.
    REQUIRE(keepPlaysLike(analyses, "0123456789abcdef", "maia3-5m.pt 2000", true, 2310, sums));
    CHECK_FALSE(keptPlaysLike(analyses, "0123456789abcdef", "maia3-5m.pt 1000", false, 2420));
}

namespace {

std::shared_ptr<study::Database> databaseOf(const fs::path& dir, const std::vector<std::string>& pgns) {
    auto db = study::Database::create(dir);
    std::vector<study::ImportedGame> games;
    for (const auto& text : pgns) {
        study::ImportedGame g;
        REQUIRE(study::readImportedGame(text, g));
        games.push_back(std::move(g));
    }
    db->append(std::move(games), true);
    return db;
}

// A quiet game of `plies` plies: moves drawn among those that take nothing, never back to a position seen, never to
// a position without a move; `round` draws another one. Between two players, with their ratings when given.
std::string quietGame(const std::string& white, const std::string& black, int white_elo, int black_elo,
                      const std::string& time_control, int plies, const std::string& result = "1/2-1/2",
                      int round = 1) {
    chess::Board board;
    std::mt19937 random(static_cast<uint32_t>(round * 7919 + plies));
    std::set<uint64_t> seen{board.hash()};
    std::string moves;
    for (int ply = 0; ply < plies; ++ply) {
        chess::Movelist list;
        chess::movegen::legalmoves(list, board);
        std::vector<chess::Move> quiet;
        for (const auto& m : list) {
            if (board.isCapture(m)) continue;
            auto next = board;
            next.makeMove(m);
            chess::Movelist after;
            chess::movegen::legalmoves(after, next);
            if (after.empty() || seen.contains(next.hash())) continue;
            quiet.push_back(m);
        }
        if (quiet.empty())  // nothing quiet left: any move that leaves one
            for (const auto& m : list) {
                auto next = board;
                next.makeMove(m);
                chess::Movelist after;
                chess::movegen::legalmoves(after, next);
                if (!after.empty()) quiet.push_back(m);
            }
        REQUIRE_FALSE(quiet.empty());
        const auto m = quiet[random() % quiet.size()];
        if (ply % 2 == 0) moves += fmt::format("{}. ", ply / 2 + 1);
        moves += chess::uci::moveToSan(board, m) + " ";
        board.makeMove(m);
        seen.insert(board.hash());
    }
    std::string tags =
        fmt::format("[Event \"Spring Open\"]\n[Round \"{}\"]\n[White \"{}\"]\n[Black \"{}\"]\n", round, white, black);
    if (white_elo > 0) tags += fmt::format("[WhiteElo \"{}\"]\n", white_elo);
    if (black_elo > 0) tags += fmt::format("[BlackElo \"{}\"]\n", black_elo);
    if (!time_control.empty()) tags += fmt::format("[TimeControl \"{}\"]\n", time_control);
    return tags + fmt::format("[Result \"{}\"]\n\n{}{}\n", result, moves, result);
}

QualityAsk askOf(const std::shared_ptr<const study::Snapshot>& snap, const fs::path& analyses,
                 const std::vector<std::string>& players) {
    QualityAsk ask;
    ask.sources  = {snap};
    ask.analyses = analyses;
    ask.subjects = players.size();
    for (study::GameId id = 0; id < snap->games(); ++id) {
        const auto g = snap->game(id);
        QualityGameRef ref;
        ref.id = id;
        for (const auto& [tag, value] : g.tags)
            for (std::size_t p = 0; p < players.size(); ++p) {
                if (tag == "White" && value == players[p]) ref.subject[0] = static_cast<uint32_t>(p);
                if (tag == "Black" && value == players[p]) ref.subject[1] = static_cast<uint32_t>(p);
            }
        ask.games.push_back(ref);
    }
    return ask;
}

QualityTable collected(const QualityAsk& ask) {
    study::JobProgress progress;
    std::atomic<bool> cancel{false};
    auto out = collectQuality(ask, progress, cancel);
    CHECK(progress.done == ask.games.size());
    return out;
}

}  // namespace

TEST_CASE("move quality: a place's games read: reviews, their own evaluations apart, what is left, under 20 games") {
    fcg::test::ScratchDir dir("quality-collect");
    const auto analyses = dir / "analyses";
    std::vector<std::string> pgns;
    pgns.push_back(friedWithEvals(1,
                                  "[White \"Moreau\"]\n[Black \"Varga\"]\n[WhiteElo \"2310\"]\n"
                                  "[BlackElo \"2190\"]\n[TimeControl \"5400+30\"]\n"));  // its own evaluations
    pgns.push_back(friedWithEvals(2,
                                  "[White \"Varga\"]\n[Black \"Moreau\"]\n[WhiteElo \"2190\"]\n"
                                  "[BlackElo \"2310\"]\n[TimeControl \"5400+30\"]\n"));     // some only: analysed
    pgns.push_back(quietGame("Moreau", "Okafor", 2310, 0, "5400+30", 40, "1-0", 3));        // no rating: left out
    pgns.push_back(quietGame("Okafor", "Varga", 2205, 2190, "60+0", 40, "0-1", 4));         // bullet
    pgns.push_back(quietGame("Moreau", "Varga", 2310, 2190, "5400+30", 20, "1/2-1/2", 5));  // short
    pgns.push_back(quietGame("Okafor", "Moreau", 2205, 2310, "180+2", 44, "*", 6));         // being played
    pgns.push_back(quietGame("Varga", "Okafor", 2190, 2205, "180+2", 44, "1-0", 7));        // blitz
    pgns.push_back(quietGame("Moreau", "Varga", 2310, 2190, "5400+30", 36, "1/2-1/2", 8));  // slow
    const auto db   = databaseOf(dir / "db", pgns);
    const auto snap = db->snapshot();
    REQUIRE(snap->games() == 8);
    // Game 3 (Okafor – Varga) reviewed on the Board.
    {
        std::string error;
        const auto game = readPgnGame(study::importedPgn(snap->game(3)), error);
        REQUIRE(game);
        GameReview r;
        r.engine = "Gaia";
        r.positions.resize(game->moves.size() + 1);
        for (std::size_t p = 0; p < r.positions.size(); ++p) {
            r.positions[p].score = fastchess::Score{fastchess::ScoreType::CP, p % 2 == 0 ? 15 : -15};
            if (p < game->moves.size()) r.positions[p].best = chess::uci::moveToUci(game->moves[p].move);
        }
        REQUIRE(saveReview(analyses, *game, r));
    }
    const std::vector<std::string> players = {"Moreau", "Varga", "Okafor"};
    const auto t                           = collected(askOf(snap, analyses, players));
    CHECK(t.games == 7);  // the one being played left out
    CHECK(t.left_out == 1);
    CHECK(t.reviewed == 1);
    CHECK(t.from_evals == 1);
    CHECK(t.partial_evals == 1);
    REQUIRE(t.players.size() == 3);
    const auto& moreau = t.players[0];
    const auto& varga  = t.players[1];
    const auto& okafor = t.players[2];
    CHECK(moreau.games == 5);
    CHECK(varga.games == 6);
    CHECK(okafor.games == 3);
    CHECK(moreau.figures.games == 1);  // its own evaluations
    CHECK(moreau.figures.from_evals == 1);
    CHECK(varga.figures.games == 2);
    CHECK(varga.figures.from_reviews == 1);
    CHECK(okafor.figures.games == 1);
    REQUIRE(okafor.figures.agreement);
    CHECK(*okafor.figures.agreement == doctest::Approx(1.0));
    // Left to do: the games without an analysis, the partial one among them; without the 5M, no side to read.
    int reviews = 0;
    for (const auto& todo : t.todo) {
        reviews += todo.review;
        CHECK_FALSE(todo.maia[0]);
        CHECK_FALSE(todo.maia[1]);
        CHECK(todo.key.size() == 16);
    }
    CHECK(reviews == 5);
    // "Plays like": the slow and blitz games waiting for the 5M; the short ones not read, the bullet one too fast,
    // the one without the opponent's rating left out.
    CHECK(moreau.plays_like[1].waiting == 1);
    CHECK(moreau.plays_like[1].unrated == 1);
    CHECK(moreau.not_read == 3);
    CHECK(okafor.too_fast == 1);
    CHECK(okafor.plays_like[0].waiting == 1);
    CHECK(okafor.plays_like[1].waiting == 1);
    CHECK(varga.plays_like[0].waiting == 1);
    CHECK(t.sides_to_read == 0);
    CHECK_FALSE(moreau.plays_like[1].estimate(study::PlaysLikeClass::Slow));  // under 20 games

    // With the 5M in the profile: the sides to read, but those kept.
    auto ask    = askOf(snap, analyses, players);
    ask.network = "maia3-5m.pt 1000";
    {
        std::string error;
        const auto last = readPgnGame(study::importedPgn(snap->game(7)), error);
        REQUIRE(last);
        study::PlaysLikeSums sums;
        sums.moves = 18;
        sums.sums  = {-12, -10, -9, -8.5, -9, -10, -11};
        REQUIRE(keepPlaysLike(analyses, reviewKey(*last), ask.network, true, 2190, sums));
    }
    const auto u = collected(ask);
    CHECK(u.players[0].plays_like[1].games == 1);  // Moreau's, kept
    CHECK(u.players[0].plays_like[1].sums[3] == doctest::Approx(-8.5));
    CHECK(u.players[0].plays_like[1].waiting == 0);
    CHECK(u.sides_to_read == 4);  // Okafor's slow side, the blitz game's two, Varga's in the last
}

TEST_CASE("move quality: twenty games of a class make an estimate, the sums of each game added") {
    PlaysLikeTally tally;
    for (int g = 0; g < 19; ++g) {
        const std::array<double, 7> one = {-70.5302, -61.2399, -55.3351, -52.2703, -53.7105, -58.4348, -62.7521};
        for (std::size_t r = 0; r < 7; ++r) tally.sums[r] += one[r];
        ++tally.games;
    }
    CHECK_FALSE(tally.estimate(study::PlaysLikeClass::Slow));
    for (std::size_t r = 0; r < 7; ++r) tally.sums[r] += tally.sums[r] / 19;
    ++tally.games;
    const auto e = tally.estimate(study::PlaysLikeClass::Slow);
    REQUIRE(e);
    CHECK(e->games == 20);
    CHECK(e->rating == 1870);  // the same shape: 1 875 raw, as one game's
    CHECK(e->margin == 250);
}

namespace {

EngineEntry mover() {
    EngineEntry e;
    e.name     = "mover";
    e.cmd      = fcg::test::randomMover();
    e.protocol = "uci";
    return e;
}

std::vector<QualityJob::Game> jobGames(const std::shared_ptr<const study::Snapshot>& snap, const QualityTable& t) {
    std::vector<QualityJob::Game> out;
    for (const auto& todo : t.todo) {
        QualityJob::Game g;
        g.snapshot = snap;
        g.id       = static_cast<study::GameId>(todo.game);
        g.key      = todo.key;
        g.plies    = todo.plies;
        g.review   = todo.review;
        g.maia     = todo.maia;
        g.opponent = todo.opponent;
        out.push_back(std::move(g));
    }
    return out;
}

// Polls the job until `done`, or a bounded wait: false then.
template <typename F>
bool pollUntil(QualityJob& job, F&& done, std::chrono::milliseconds limit = 60s) {
    const auto deadline = std::chrono::steady_clock::now() + limit;
    while (!done()) {
        if (std::chrono::steady_clock::now() > deadline) return false;
        job.poll(false, false);
        std::this_thread::sleep_for(5ms);
    }
    return true;
}

}  // namespace

TEST_CASE("move quality: the analysis in the background, Maia-3's part first, the engine's kept as reviews") {
    ScopedEnv analysis("FCG_MOCK_ANALYSIS", "1");
    fcg::test::ScratchDir dir("quality-job");
    const auto profile  = dir / "profile";
    const auto analyses = profile / "analyses";
    std::vector<std::string> pgns;
    for (int round = 1; round <= 3; ++round)
        pgns.push_back(quietGame("Moreau", "Varga", 2310, 2190, "5400+30", 32, "1/2-1/2", round));
    const auto db   = databaseOf(dir / "db", pgns);
    const auto snap = db->snapshot();
    // A network of Maia-3's model, written by the test where the 5M goes.
    fs::create_directories(playsLikeNetworkFile(profile).parent_path());
    {
        fcg::test::TinyMaia3 spec;
        spec.layers = 1;
        std::ofstream(playsLikeNetworkFile(profile), std::ios::binary)
            << fcg::test::maia3Checkpoint(fcg::test::tinyMaia3(spec));
    }
    const auto network = playsLikeNetworkId(profile);
    REQUIRE_FALSE(network.empty());
    std::string error;
    auto net = study::Maia3Net::load(playsLikeNetworkFile(profile), error);
    REQUIRE_MESSAGE(net, error);

    auto ask          = askOf(snap, analyses, {"Moreau", "Varga"});
    ask.network       = network;
    const auto before = collected(ask);
    REQUIRE(before.todo.size() == 3);
    CHECK(before.sides_to_read == 6);

    QualityJob::Setup setup;
    setup.engine       = mover();
    setup.budget       = 0;
    setup.at_once      = 2;
    setup.processes    = 1;
    setup.analyses     = analyses;
    setup.net          = std::make_shared<const study::Maia3Net>(std::move(*net));
    setup.network      = network;
    setup.maia_threads = 2;
    QualityJob job(setup, jobGames(snap, before));
    // Given again (another place, the same games): done once.
    job.add(jobGames(snap, before));
    auto p = job.progress();
    CHECK(p.to_read == 6);
    CHECK(p.to_analyse == 3);
    CHECK(p.seconds_left > 0);
    // Maia-3's part first: no game analysed before its sides are read.
    REQUIRE(pollUntil(job, [&] {
        const auto now = job.progress();
        CHECK((now.analysed == 0 || now.readDone()));
        return now.done();
    }));
    p = job.progress();
    CHECK(p.read == 6);
    CHECK(p.analysed == 3);
    CHECK(p.failed == 0);
    CHECK(p.error.empty());
    CHECK(job.done());
    // Kept: the reviews in the Board's store, at the passes asked; the sums beside them.
    const auto after = collected(ask);
    CHECK(after.reviewed == 3);
    CHECK(after.todo.empty());
    CHECK(after.players[0].plays_like[1].games == 3);
    CHECK(after.players[1].plays_like[1].games == 3);
    CHECK(after.players[0].figures.games == 3);
    std::string read_error;
    const auto game = readPgnGame(study::importedPgn(snap->game(0)), read_error);
    REQUIRE(game);
    const auto review = loadReview(analyses, *game);
    REQUIRE(review);
    CHECK(review->engine == "mover");
    CHECK(review->nodes == qualityNodes(0));
    CHECK(review->passes == 3);
    CHECK(review->complete(game->moves.size()));
}

TEST_CASE("move quality: the analysis paused, its partial results kept, cancelled with what it did") {
    ScopedEnv analysis("FCG_MOCK_ANALYSIS", "1");
    fcg::test::ScratchDir dir("quality-pause");
    const auto analyses = dir / "analyses";
    std::vector<std::string> pgns;
    for (int round = 1; round <= 8; ++round)
        pgns.push_back(quietGame("Moreau", "Varga", 2310, 2190, "5400+30", 40, "1/2-1/2", round));
    const auto db   = databaseOf(dir / "db", pgns);
    const auto snap = db->snapshot();
    const auto ask  = askOf(snap, analyses, {"Moreau", "Varga"});
    const auto t    = collected(ask);
    REQUIRE(t.todo.size() == 8);

    QualityJob::Setup setup;
    setup.engine   = mover();
    setup.at_once  = 1;
    setup.analyses = analyses;
    QualityJob job(setup, jobGames(snap, t));
    // The first game done: a partial result, read by the place.
    REQUIRE(pollUntil(job, [&] { return job.progress().analysed >= 1; }));
    const auto partial = collected(ask);
    CHECK(partial.reviewed >= 1);
    CHECK(partial.players[0].figures.games >= 1);
    // Paused: nothing more is done.
    job.setPaused(true);
    job.poll(false, false);
    const auto at = job.progress().analysed;
    for (int i = 0; i < 40; ++i) {
        job.poll(false, false);
        std::this_thread::sleep_for(5ms);
    }
    CHECK(job.progress().paused);
    CHECK(job.progress().analysed == at);
    CHECK(job.threads() == 0);
    // Held by fair play: the game under way taken again later.
    job.setPaused(false);
    job.poll(true, false);
    CHECK(job.progress().held);
    // Going on, then cancelled: what it did stays.
    REQUIRE(pollUntil(job, [&] { return job.progress().analysed > at; }));
    const auto done = job.progress().analysed;
    job.stop();
    CHECK(job.threads() == 0);
    CHECK_FALSE(job.done());
    CHECK(collected(ask).reviewed == done);
}

TEST_CASE("move quality: an engine that cannot start stops the analysis, its reason said") {
    fcg::test::ScratchDir dir("quality-broken");
    const auto db   = databaseOf(dir / "db", {quietGame("Moreau", "Varga", 2310, 2190, "5400+30", 30, "1-0", 1),
                                              quietGame("Varga", "Moreau", 2190, 2310, "5400+30", 30, "1-0", 2)});
    const auto snap = db->snapshot();
    const auto t    = collected(askOf(snap, dir / "analyses", {"Moreau", "Varga"}));
    QualityJob::Setup setup;
    setup.engine.name     = "gone";
    setup.engine.cmd      = (dir / "no-such-engine").string();
    setup.engine.protocol = "uci";
    setup.analyses        = dir / "analyses";
    QualityJob job(setup, jobGames(snap, t));
    REQUIRE(pollUntil(job, [&] { return !job.progress().error.empty(); }));
    const auto p = job.progress();
    CHECK(p.failed == 1);  // the first; the second not started
    CHECK(p.analysed == 0);
    CHECK(p.error.find("gone") != std::string::npos);
    CHECK_FALSE(job.done());
}
