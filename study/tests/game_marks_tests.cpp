// A game's marks (#161): their words and bits, those a CBH database's medals read as, set by hand over the medals, an
// annotated game's text kept in step; games changed together and the change undone.

#include <doctest/doctest.hpp>

#include <atomic>
#include <string>
#include <vector>

#include <study/edit_games.hpp>
#include <study/game_marks.hpp>

#include "test_games.hpp"

using namespace fcg::study;
using fcg::test::database;
using fcg::test::make;
using fcg::test::Spec;

TEST_CASE("game marks: words and bits, a CBH database's medals, the marks set by hand over them") {
    CHECK(marksOfText("model novelty") == (MARK_MODEL | MARK_NOVELTY));
    CHECK(marksOfText("flag, nonsense best") == (MARK_FLAG | MARK_BEST));
    CHECK(marksText(MARK_BEST | MARK_ENDGAME) == "best endgame");
    CHECK(marksText(0).empty());
    CHECK(marksOfMedals(0x0001 | 0x0008) == (MARK_BEST | MARK_NOVELTY));
    CHECK(marksOfMedals(0x0100) == MARK_TACTICS);   // a sacrifice
    CHECK(marksOfMedals(0x0010) == MARK_STRATEGY);  // the pawn structure
    CHECK(marksOfMedals(0x8000) == MARK_FLAG);      // the user's

    auto g = make(Spec{"1. e4 e5"}, 0);
    g.tags.emplace_back("Medals", "9");  // best game, novelty
    CHECK(gameMarks(g.tags) == (MARK_BEST | MARK_NOVELTY));
    CHECK(setGameMarks(g, MARK_MODEL));
    CHECK(gameMarks(g.tags) == MARK_MODEL);  // the medals taken over
    CHECK(std::none_of(g.tags.begin(), g.tags.end(), [](const auto& t) { return t.first == "Medals"; }));
    CHECK_FALSE(setGameMarks(g, MARK_MODEL));  // unchanged
    CHECK(setGameMarks(g, 0));
    CHECK(std::none_of(g.tags.begin(), g.tags.end(), [](const auto& t) { return t.first == "Marks"; }));
}

TEST_CASE("game marks: an annotated game's text written again with its tags, read back the same") {
    ImportedGame g;
    REQUIRE(
        readImportedGame("[Event \"Club\"]\n[White \"A\"]\n[Black \"B\"]\n[Result \"1-0\"]\n\n"
                         "1. e4 {the best} e5 2. Nf3 1-0\n",
                         g));
    REQUIRE_FALSE(g.text.empty());
    CHECK(setGameMarks(g, MARK_NOVELTY | MARK_FLAG));
    const auto pgn = importedPgn(g);
    CHECK(pgn.find("[Marks \"novelty flag\"]") != std::string::npos);
    CHECK(pgn.find("{the best}") != std::string::npos);
    ImportedGame back;
    REQUIRE(readImportedGame(pgn, back));
    CHECK(gameMarks(back.tags) == (MARK_NOVELTY | MARK_FLAG));
    CHECK(back.moves == g.moves);
    CHECK(setGameTag(g, "Annotator", "Haddad, S."));
    CHECK(importedPgn(g).find("[Annotator \"Haddad, S.\"]") != std::string::npos);
    CHECK_FALSE(setGameTag(g, "Annotator", "Haddad, S."));
    CHECK(setGameTag(g, "Annotator", ""));
    CHECK(importedPgn(g).find("Annotator") == std::string::npos);
}

TEST_CASE("edit games: the games changed replaced in one commit a batch, their states kept, the change undone") {
    auto db = database("edit-games", make(std::vector<Spec>{{"1. e4 e5"}, {"1. d4 d5"}, {"1. c4 e5"}}));
    JobProgress progress;
    std::atomic<bool> cancel{false};
    const std::vector<GameId> ids{0, 1, 2};
    const auto report = editGames(
        *db, *db->snapshot(), ids,
        [](GameId, ImportedGame& g) { return g.moves.size() > 0 && setGameMarks(g, MARK_MODEL); }, progress, cancel, 2);
    CHECK(report.changed == 3);
    CHECK(report.before.size() == 3);
    const auto snap = db->snapshot();
    for (GameId id = 0; id < 3; ++id) CHECK(gameMarks(*snap, id) == MARK_MODEL);
    CHECK(snap->games() == 3);
    db->restore(report.before);
    for (GameId id = 0; id < 3; ++id) CHECK(gameMarks(*db->snapshot(), id) == 0);

    // A game the edit leaves as it is: not replaced.
    const auto none =
        editGames(*db, *db->snapshot(), ids, [](GameId, ImportedGame&) { return false; }, progress, cancel);
    CHECK(none.changed == 0);
    CHECK(none.before.empty());
}

TEST_CASE("set game tag: the result tag also the game's result and its text's last word") {
    ImportedGame g;
    REQUIRE(readImportedGame("[White \"A\"]\n[Black \"B\"]\n[Result \"1-0\"]\n\n1. f3 {weak} e5 2. g4 Qh4# 1-0\n", g));
    REQUIRE_FALSE(g.text.empty());
    CHECK(g.result == '1');
    CHECK(setGameTag(g, "Result", "0-1"));
    CHECK(g.result == '0');
    const auto pgn = importedPgn(g);
    CHECK(pgn.find("[Result \"0-1\"]") != std::string::npos);
    CHECK(pgn.find("Qh4# 0-1") != std::string::npos);
    ImportedGame back;
    REQUIRE(readImportedGame(pgn, back));
    CHECK(back.result == '0');
    // The tag already so, the game's result not: changed all the same.
    g.result = '1';
    CHECK(setGameTag(g, "Result", "0-1"));
    CHECK(g.result == '0');
    auto plain = fcg::test::make(Spec{"1. e4 e5", '1'}, 0);
    CHECK(setGameTag(plain, "Result", "1/2-1/2"));
    CHECK(plain.result == '=');
}
