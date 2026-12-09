// The annotator's tools of the Board (#183, mockup M24, board "Annotator"): long variations cut through the many-games
// path, the diagram's mark, the game started at a move and a variation's moves inserted, each undone by Ctrl+Z; the
// saved settings of the cleaning; and the spelling: the words never checked, and hunspell on a dictionary of the test's
// own.

#include <doctest/doctest.hpp>

#include <fstream>
#include <string>
#include <vector>

#include <json.hpp>

#include <study/game_clean.hpp>
#include <study/nags.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>
#include <study/score_sheet.hpp>

#include "board_page.hpp"
#include "board_text.hpp"
#include "clean_labels.hpp"
#include "spelling.hpp"
#include "test_support.hpp"

using namespace fcg;

namespace {

GameTree treeOf(const std::string& pgn) {
    const auto read = study::readPgnGame(pgn);
    REQUIRE(read.tree);
    return *read.tree;
}

const char* const LONG_GAME =
    "[Event \"Club\"]\n[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n"
    "1. e4 e5 2. Nf3 (2. Bc4 { the bishop } Nf6 3. d3 c6 4. Nf3 d5 5. Bb3 dxe4 6. Ng5) 2... Nc6 *\n";

std::vector<std::string> wordsOf(std::string_view text, const std::vector<spelling::Word>& words) {
    std::vector<std::string> out;
    for (const auto& w : words) out.emplace_back(text.substr(w.begin, w.end - w.begin));
    return out;
}

}  // namespace

TEST_CASE("annotator: long variations cut on the games of a database, and the line that says so") {
    bool taken = false;
    // The many-games path's function: a game's PGN cleaned of what is asked, here its long variations cut after 4.
    const auto cut = cleanedPgn(LONG_GAME, cleanBit(CleanPart::LongVariations), false, &taken, 4);
    CHECK(taken);
    CHECK(cut.find("(2. Bc4 {the bishop} 2... Nf6 3. d3 c6) 2... Nc6") != std::string::npos);
    CHECK(cut.find("Ng5") == std::string::npos);
    CHECK(cut.find("[Event \"Club\"]") != std::string::npos);
    // Nothing longer than 4 left: the PGN as it was.
    const auto again = cleanedPgn(cut, cleanBit(CleanPart::LongVariations), false, &taken, 4);
    CHECK_FALSE(taken);
    CHECK(again == cut);
    // The preview's words: what the cut takes.
    const auto count = cleanCount(treeOf(LONG_GAME), CleanScope{-1, -1, 4});
    CHECK(cutSummary(count) == "1 line cut, 5 moves removed");
    CHECK(cleanSummary(count, cleanBit(CleanPart::LongVariations)) == "1 line cut, 5 moves removed");
    // The variations taken whole: nothing said of the cut.
    CHECK(cleanSummary(count, cleanBit(CleanPart::LongVariations) | cleanBit(CleanPart::Variations)) ==
          "1 variation (9 moves)");
    CHECK(cutSummary(cleanCount(treeOf(LONG_GAME), CleanScope{-1, -1, 9})) == "nothing to cut");
}

TEST_CASE("annotator: the Board's saved settings of an older version load, the cut's length by default") {
    nlohmann::json j = BoardSettings{};
    j.erase("clean_plies");
    j["clean_parts"] = 0x1FF;  // the nine parts of before
    const auto read  = j.get<BoardSettings>();
    CHECK(read.clean_parts == 0x1FFU);
    CHECK(read.clean_plies == CUT_PLIES);
    nlohmann::json now = read;
    now["clean_plies"] = 12;
    CHECK(now.get<BoardSettings>().clean_plies == 12);
}

TEST_CASE("annotator: a diagram marked on a move and taken off, written $220 and read back") {
    auto tree  = treeOf("[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n1. e4 e5 2. Nf3 $1 *\n");
    auto& nags = tree.main.moves[2].notes.nags;
    toggleNag(nags, study::DIAGRAM_NAG);
    CHECK(nags == std::vector<uint8_t>{1, study::DIAGRAM_NAG});  // beside the move's symbol
    const auto pgn = study::writePgnGame(tree);
    CHECK(pgn.find("2. Nf3! $220") != std::string::npos);
    const auto back = treeOf(pgn);
    CHECK(back.main.moves[2].notes.nags == std::vector<uint8_t>{1, study::DIAGRAM_NAG});
    toggleNag(nags, study::DIAGRAM_NAG);
    CHECK(nags == std::vector<uint8_t>{1});
}

TEST_CASE("annotator: the game started at a move and a variation's moves inserted, each undone by Ctrl+Z") {
    BoardPage b;
    b.tree = treeOf(
        "[White \"A\"]\n[Black \"B\"]\n[Result \"*\"]\n\n"
        "1. e4 e5 2. Nf3 (2. Bc4 Nf6) 2... Nc6 3. Bc4 Nf6 4. d3 *\n");
    const auto first = study::writePgnGame(b.tree);
    // The game starts after 2…Nc6.
    auto before = boardSnapshot(b);
    REQUIRE(startGameAt(b.tree, false, 4));
    boardChanged(b, std::move(before));
    CHECK(b.tree.main.header("FEN") == "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3");
    CHECK(b.tree.variations.empty());
    REQUIRE(boardUndo(b, false));
    CHECK(study::writePgnGame(b.tree) == first);
    // 2.Bc4 Nf6 into the game: 3.Nf3 Nc6 then, 4.Bc4 waits with what follows it.
    before          = boardSnapshot(b);
    const auto done = study::insertVariation(b.tree, 0, false);
    boardChanged(b, std::move(before));
    REQUIRE(done.line.has_value());
    CHECK(done.moves == 2);
    CHECK(done.waiting == 3);
    CHECK(b.tree.main.pending.front().san == "Bc4");
    CHECK(b.changes.any());
    REQUIRE(boardUndo(b, false));
    CHECK(study::writePgnGame(b.tree) == first);
    REQUIRE(boardUndo(b, true));
    CHECK(b.tree.main.pending.size() == 3);
}

TEST_CASE("spelling: the words never checked: moves, squares, numbers, symbols, addresses, commands, names") {
    const std::string text =
        "1.e4 e5 2.Nf3! Nxe5 O-O-O exd5 ±, Durand plays a fine attack [%cal Ge2e4] https://lichess.org/abcdef and GM "
        "Carlsen sees l’attaque 25 0-0 Kg1 <https://rookstudio.eu/guide> jean@example.org Pierre's knight-move";
    const auto skip = spelling::nameWords("Durand, Pierre");
    CHECK(skip == std::vector<std::string>{"Durand", "Pierre"});
    const auto words = wordsOf(text, spelling::wordsToCheck(text, skip));
    CHECK(words == std::vector<std::string>{"plays", "fine", "attack", "and", "Carlsen", "sees", "l’attaque",
                                            "Pierre's", "knight-move"});
    // The names whatever their case, accents aside.
    const auto lower = wordsOf("durand et DURAND, Dürand", spelling::wordsToCheck("durand et DURAND, Dürand", skip));
    CHECK(lower == std::vector<std::string>{"et"});
    // Cyrillic words are words.
    const std::string ru = "Белые выигрывают ферзя: 25. Фxe5";
    CHECK(wordsOf(ru, spelling::wordsToCheck(ru)) == std::vector<std::string>{"Белые", "выигрывают", "ферзя"});
}

TEST_CASE("spelling: the dictionaries offered, one per language but Chinese") {
    CHECK(spelling::dictionaries().size() == 7);
    REQUIRE(spelling::dictionaryFor("pt-br") != nullptr);
    CHECK(spelling::dictionaryFor("pt-br")->lang == "pt");
    CHECK(spelling::dictionaryFor("FR")->lang == "fr");
    CHECK(spelling::dictionaryFor("zh") == nullptr);
    CHECK(spelling::dictionaryFor("nl") == nullptr);
    for (const auto& d : spelling::dictionaries()) {
        CHECK(d.aff.sha256.size() == 64);
        CHECK(d.dic.sha256.size() == 64);
        CHECK(d.size() > 500'000);
        CHECK(d.aff.url.find("/8cfea406b505e4d7df52d5a19bce525df98c54ab/") != std::string_view::npos);
        CHECK_FALSE(d.licence.empty());
    }
}

TEST_CASE("spelling: hunspell on a dictionary of the test's own, its close words, a word added") {
    const fcg::test::ScratchDir dir("spelling");
    {
        std::ofstream aff(dir / "index.aff", std::ios::binary);
        aff << "SET UTF-8\nTRY esianrtolcdugmphbyfvkwz\n\nSFX S Y 1\nSFX S 0 s .\n";
        std::ofstream dic(dir / "index.dic", std::ios::binary);
        dic << "7\nchess\nmove/S\nknight/S\nthe\nattack/S\nqueen/S\nto\n";
    }
    auto d = spelling::Dictionary::load(dir / "index.aff", dir / "index.dic");
    REQUIRE(d);
    CHECK(d->correct("knights"));
    CHECK(d->correct("The"));
    CHECK_FALSE(d->correct("kinght"));
    const auto close = d->suggest("kinght");
    REQUIRE_FALSE(close.empty());
    CHECK(close.front() == "knight");
    const std::string text = "The kinght moves to e4, the qeen attacks Nf3";
    const auto unknown     = spelling::unknownWords(*d, text);
    CHECK(wordsOf(text, unknown) == std::vector<std::string>{"kinght", "qeen"});
    // Ignored for the session; added for good.
    CHECK(wordsOf(text, spelling::unknownWords(*d, text, {}, {"qeen"})) == std::vector<std::string>{"kinght"});
    d->add("kinght");
    CHECK(wordsOf(text, spelling::unknownWords(*d, text)) == std::vector<std::string>{"qeen"});
    // The user's words, kept a line each in the profile.
    const auto personal = dir / "fr" / "personal.txt";
    CHECK(spelling::addPersonalWord(personal, "Nimzowitsch"));
    CHECK(spelling::addPersonalWord(personal, "zwischenzug"));
    CHECK(spelling::readPersonalWords(personal) == std::vector<std::string>{"Nimzowitsch", "zwischenzug"});
    CHECK(spelling::readPersonalWords(dir / "none.txt").empty());
    // Files missing: no dictionary.
    CHECK_FALSE(spelling::Dictionary::load(dir / "missing.aff", dir / "index.dic"));
    // Installed: both files there, of their sizes.
    CHECK_FALSE(spelling::installed(dir.path(), *spelling::dictionaryFor("fr")));
}
