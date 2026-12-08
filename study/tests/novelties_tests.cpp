// Novelties looked for along a line (#179, mockup M23, board 6): the positions of a line and of a repertoire's branch
// where the side moves, the candidates of a search (within 0.30 of the best, kept for reference beyond), the games of
// a move in the databases and Lichess's explorer (left out when not asked), the wait for the user's games (fair play)
// and a night's share of time.

#include <doctest/doctest.hpp>

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/novelties.hpp>
#include <study/pgn_reader.hpp>
#include <study/repertoire.hpp>
#include <study/repertoire_tree.hpp>

using namespace fcg::study;
using fcg::GameTree;

namespace {

std::vector<chess::Move> movesOf(const std::string& text, chess::Board board = chess::Board()) {
    std::istringstream in(text);
    std::vector<chess::Move> moves;
    for (std::string san; in >> san;) {
        moves.push_back(chess::uci::parseSan(board, san));
        board.makeMove<false>(moves.back());
    }
    return moves;
}

// The move before each spot, in SAN, with the spot's move number: "c5@4".
std::vector<std::string> said(const std::vector<NoveltySpot>& spots) {
    std::vector<std::string> out;
    for (const auto& s : spots) {
        std::string before = "start";
        if (!s.path.empty()) {
            chess::Board b;
            for (std::size_t i = 0; i + 1 < s.path.size(); ++i) b.makeMove<false>(s.path[i]);
            before = chess::uci::moveToSan(b, s.path.back());
        }
        out.push_back(before + "@" + std::to_string(s.board.fullMoveNumber()));
    }
    return out;
}

GameTree linesOf(const std::string& movetext) {
    const auto read = readPgnGame("[Event \"Repertoire\"]\n\n" + movetext + "\n");
    REQUIRE(read.tree);
    REQUIRE_MESSAGE(read.error.empty(), read.error);
    return *read.tree;
}

std::string text(const RepertoireRow& row) {
    std::string out;
    for (const auto& m : row.moves) out += (out.empty() ? "" : " ") + m.san;
    return out;
}

SearchedMove searched(const chess::Board& board, const std::string& san, int cp, int mate = 0) {
    return SearchedMove{chess::uci::parseSan(board, san), cp, mate, 24};
}

uint16_t code(const chess::Board& board, const std::string& san) { return chess::uci::parseSan(board, san).move(); }

const char* ADVANCE = "e4 e6 d4 d5 e5 c5 c3 Nc6 Nf3 Qb6";

}  // namespace

TEST_CASE("novelties: the side's positions along a line, from its fourth move, the line's end among them") {
    const auto line = movesOf(ADVANCE);
    const chess::Board start;
    // White moves after 3...c5, 4...Nc6 and 5...Qb6, the line's end: the mockup's three positions.
    const auto white = lineSpots(start, line, chess::Color::WHITE, 4);
    CHECK(said(white) == std::vector<std::string>{"c5@4", "Nc6@5", "Qb6@6"});
    CHECK(white.front().path.size() == 6);
    CHECK(white.back().path == line);
    CHECK(defaultFromMove(start, line, chess::Color::WHITE) == 4);
    // From the start, every one: 1. e4 included.
    CHECK(said(lineSpots(start, line, chess::Color::WHITE, 1)) ==
          std::vector<std::string>{"start@1", "e6@2", "d5@3", "c5@4", "Nc6@5", "Qb6@6"});
    // Black: after 4.c3 and 5.Nf3; the line's end is White's move.
    CHECK(said(lineSpots(start, line, chess::Color::BLACK, 4)) == std::vector<std::string>{"c3@4", "Nf3@5"});

    // A line too short for the fourth move: its last position of the side, one at least.
    const auto shorter = movesOf("e4 e6 d4 d5");
    CHECK(defaultFromMove(start, shorter, chess::Color::WHITE) == 3);
    CHECK(said(lineSpots(start, shorter, chess::Color::WHITE, 3)) == std::vector<std::string>{"d5@3"});
    CHECK(defaultFromMove(start, {}, chess::Color::BLACK) == 1);
    CHECK(lineSpots(start, {}, chess::Color::BLACK, 1).empty());

    // From a position set up: its move numbers count.
    const chess::Board set("r1bqkbnr/pp3ppp/2n1p3/2ppP3/3P4/2P5/PP3PPP/RNBQKBNR w KQkq - 1 5");
    CHECK(said(lineSpots(set, movesOf("Nf3 Qb6", set), chess::Color::WHITE, 4)).size() == 2);
}

TEST_CASE("novelties: the side's positions of a repertoire's branch, each once, from a move on") {
    const Repertoire repertoire(linesOf("1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 (4... Qb6 5. Nf3) 5. Nf3 Qb6 (5... Bd7 "
                                        "6. Be2) 6. Be2 *"),
                                chess::Color::WHITE);
    const auto rows = repertoireRows(repertoire);
    REQUIRE_FALSE(rows.empty());
    std::size_t nc6 = NO_ROW;
    for (std::size_t r = 0; r < rows.size(); ++r)
        if (text(rows[r]) == "Nc6 Nf3") nc6 = r;
    REQUIRE(nc6 != NO_ROW);
    // The whole repertoire from White's fourth move: 4.c3's position, then each branch's, depth first.
    const auto all = branchSpots(rows, 0, 0, 4);
    CHECK(said(all) == std::vector<std::string>{"c5@4", "Nc6@5", "Qb6@6", "Bd7@6", "Qb6@5"});
    // The branch of 4...Nc6: its three positions; from the sixth move, two.
    CHECK(said(branchSpots(rows, nc6, 0, 4)) == std::vector<std::string>{"Nc6@5", "Qb6@6", "Bd7@6"});
    CHECK(said(branchSpots(rows, nc6, 0, 6)) == std::vector<std::string>{"Qb6@6", "Bd7@6"});
    for (const auto& s : all) CHECK(s.board.sideToMove() == chess::Color::WHITE);
}

TEST_CASE("novelties: a candidate is within 0.30 of the best, a move beyond kept for reference, a known one left out") {
    chess::Board board;
    for (const auto& m : movesOf("e4 e6 d4 d5 e5 c5")) board.makeMove<false>(m);
    // The mockup's first position: 4.c3 +0.22 the best and the games' move, 4.Bd3 0.00 never played, 4.Nd2 -0.19.
    const std::vector<SearchedMove> search{searched(board, "c3", 22), searched(board, "Nf3", 15),
                                           searched(board, "Bd3", 0), searched(board, "Nd2", -19),
                                           searched(board, "Qg4", -60)};
    NoveltySources sources;
    sources.games    = 785;
    sources.moves    = {{code(board, "c3"), 450}, {code(board, "Nf3"), 165}, {code(board, "Nd2"), 2}};
    const auto found = noveltyCandidates(search, sources, NoveltyRules{});
    REQUIRE(found.size() == 2);
    CHECK(chess::uci::moveToSan(board, found[0].searched.move) == "Bd3");
    CHECK(found[0].gap_cp == 22);
    CHECK(found[0].in_window);
    CHECK(found[0].games == 0);
    CHECK_FALSE(found[0].lichess);
    CHECK(chess::uci::moveToSan(board, found[1].searched.move) == "Nd2");
    CHECK(found[1].gap_cp == 41);
    CHECK_FALSE(found[1].in_window);  // outside the window: kept for reference
    CHECK(found[1].games == 2);
    // 4.Qg4 at 0.82 is beyond twice the window; 4.c3 and 4.Nf3 are played too often.

    // The games' move.
    const auto main = gamesMove(sources);
    REQUIRE(main);
    CHECK(main->move == code(board, "c3"));
    CHECK(main->games == 450);
    CHECK_FALSE(main->lichess);

    // The engine's best move never played: a candidate at no distance, the best.
    const std::vector<SearchedMove> fresh{searched(board, "Bd3", 30), searched(board, "c3", 22)};
    const auto top = noveltyCandidates(fresh, sources, NoveltyRules{});
    REQUIRE(top.size() == 1);
    CHECK(top[0].best);
    CHECK(top[0].gap_cp == 0);

    // A mate is beyond any window: the other moves are not good enough.
    const std::vector<SearchedMove> mating{searched(board, "Bd3", 0, 3), searched(board, "Nd2", 500)};
    const auto mate = noveltyCandidates(mating, NoveltySources{}, NoveltyRules{});
    REQUIRE(mate.size() == 1);
    CHECK(mate[0].best);
    CHECK(comparable(0, 3) > comparable(0, 5));
    CHECK(comparable(0, -5) > comparable(0, -3));
    CHECK(comparable(30000, 0) < comparable(0, 9));

    // A narrower window.
    NoveltyRules narrow;
    narrow.window_cp = 10;
    CHECK(noveltyCandidates(search, sources, narrow).empty());  // 4.Bd3 is 0.22 below: beyond twice 0.10
    CHECK(noveltyCandidates({}, sources, NoveltyRules{}).empty());
}

TEST_CASE("novelties: a rare move counts its games in the databases and in Lichess's explorer, when it was asked") {
    chess::Board board;
    for (const auto& m : movesOf("e4 e6 d4 d5 e5 c5 c3 Nc6 Nf3 Qb6")) board.makeMove<false>(m);
    const std::vector<SearchedMove> search{searched(board, "Be2", 25), searched(board, "a3", 25),
                                           searched(board, "g3", 3), searched(board, "h3", 0)};
    NoveltySources sources;
    sources.games = 136;
    sources.moves = {{code(board, "Be2"), 43}, {code(board, "a3"), 13}, {code(board, "g3"), 3}};
    // The databases alone: 6.g3 (3 games) and 6.h3 (never played).
    auto found = noveltyCandidates(search, sources, NoveltyRules{});
    REQUIRE(found.size() == 2);
    CHECK(found[0].games == 3);
    CHECK(found[1].games == 0);
    CHECK_FALSE(found[0].lichess);

    // Lichess's explorer asked: 6.g3 has 4 more games there, 7 in all, no longer rare; 6.h3 is not listed in a list
    // that is not full: none.
    HumanMoves lichess;
    lichess.games   = 900;
    lichess.moves   = {{code(board, "Be2"), 600}, {code(board, "a3"), 290}, {code(board, "g3"), 4}};
    sources.lichess = lichess;
    found           = noveltyCandidates(search, sources, NoveltyRules{});
    REQUIRE(found.size() == 1);
    CHECK(chess::uci::moveToSan(board, found[0].searched.move) == "h3");
    REQUIRE(found[0].lichess);
    CHECK(*found[0].lichess == 0);
    CHECK_FALSE(found[0].lichess_at_most);

    // A full list leaves a move out that may have as many games as its least move: rare only when that is few.
    HumanMoves full;
    for (int i = 0; i < static_cast<int>(EXPLORER_MOVES); ++i) full.moves.emplace_back(uint16_t(1000 + i), 9 - i % 3);
    bool at_most = false;
    CHECK(explorerGames(full, code(board, "h3"), at_most) == 7);
    CHECK(at_most);
    sources.lichess = full;
    found           = noveltyCandidates(search, sources, NoveltyRules{});
    CHECK(found.empty());  // 6.g3: 3 + up to 7; 6.h3: up to 7
    full.moves.back().second = 2;
    sources.lichess          = full;
    found                    = noveltyCandidates(search, sources, NoveltyRules{});
    REQUIRE(found.size() == 2);  // up to 2 more: 5 for 6.g3, 2 for 6.h3
    CHECK(found[0].lichess_at_most);

    // The source is asked only when chosen, the account linked, and no live game is played.
    CHECK(asksExplorer(true, true, false));
    CHECK_FALSE(asksExplorer(true, false, false));  // not linked: left out
    CHECK_FALSE(asksExplorer(false, true, false));
    CHECK_FALSE(asksExplorer(true, true, true));

    // No game in the databases: the games' move is Lichess's.
    NoveltySources online;
    online.lichess  = lichess;
    const auto main = gamesMove(online);
    REQUIRE(main);
    CHECK(main->lichess);
    CHECK(main->games == 600);
    CHECK_FALSE(gamesMove(NoveltySources{}));
}

TEST_CASE("novelties: a search waits during a live game, and while a game in progress reaches one of its positions") {
    const std::vector<uint64_t> positions{11, 42, 7};
    const std::vector<uint64_t> none;
    const std::vector<uint64_t> elsewhere{3, 5, 9};
    const std::vector<uint64_t> here{5, 42, 99};
    CHECK(noveltyHold(false, none, positions) == NoveltyHold::None);
    CHECK(noveltyHold(false, elsewhere, positions) == NoveltyHold::None);
    CHECK(noveltyHold(false, here, positions) == NoveltyHold::GameInProgress);
    CHECK(noveltyHold(true, none, positions) == NoveltyHold::LiveGame);
    CHECK(noveltyHold(true, here, {}) == NoveltyHold::LiveGame);
}

TEST_CASE("novelties: a position's share of a night") {
    CHECK(nightSeconds(3) == NIGHT_MOST);  // half an hour each at most
    CHECK(nightSeconds(0) == NIGHT_MOST);
    CHECK(nightSeconds(100) == 288);
    CHECK(nightSeconds(5000) == NIGHT_LEAST);  // a minute at least: the night is not enough, it stops at its end
}

TEST_CASE("novelties: two positions whose titles would be the same say their last moves, until they differ") {
    // A branch for Black where 7.cxd4 comes after 6.Bd3 cxd4 and after 6.Be2 cxd4: two positions, one title.
    const Repertoire repertoire(linesOf("1. e4 e6 2. d4 d5 3. e5 c5 4. c3 Nc6 5. Nf3 Qb6 6. Bd3 (6. Be2 cxd4 7. cxd4 "
                                        "Nh6) 6... cxd4 7. cxd4 Bd7 *"),
                                chess::Color::BLACK);
    const auto rows  = repertoireRows(repertoire);
    const auto spots = branchSpots(rows, 0, 0, 4);
    std::vector<std::vector<chess::Move>> paths;
    for (const auto& s : spots) paths.push_back(s.path);
    REQUIRE(said(spots) == std::vector<std::string>{"c3@4", "Nf3@5", "Bd3@6", "cxd4@7", "Be2@6", "cxd4@7"});
    const auto plies = titlePlies(paths);
    // The two after 7.cxd4: back to the side's move before (6...cxd4) is not enough, back to White's sixth is.
    CHECK(plies == std::vector<std::size_t>{1, 1, 1, 3, 1, 3});

    // Back as far as they differ: the French and the Caro-Kann after 3.Nc3, from the first move of Black's that
    // differs.
    std::vector<std::vector<chess::Move>> two{movesOf("e4 e6 d4 d5 Nc3"), movesOf("e4 c6 d4 d5 Nc3")};
    CHECK(titlePlies(two) == std::vector<std::size_t>{4, 4});
    // Back to the side's move before at least: two plies when the move before already differs.
    CHECK(titlePlies(std::vector<std::vector<chess::Move>>{movesOf("e4 e5 Nf3"), movesOf("e4 c5 Nf3")}) ==
          std::vector<std::size_t>{2, 2});
    // Short paths: back to their first move at most; the start has no move to say.
    CHECK(titlePlies(std::vector<std::vector<chess::Move>>{movesOf("Nf3 d5"), movesOf("d4 d5"), {}}) ==
          std::vector<std::size_t>{2, 2, 1});
    CHECK(titlePlies(std::vector<std::vector<chess::Move>>{movesOf("e4")}) == std::vector<std::size_t>{1});
}
