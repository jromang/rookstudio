// A comment in several languages (#190, mockup M24, board "Languages"): the text a reader sees, the codes [%lang]
// holds, a comment's mark taken out of it.

#include <doctest/doctest.hpp>

#include <string>

#include <chess.hpp>
#include <study/comment_langs.hpp>
#include <study/game_clean.hpp>
#include <study/pgn_reader.hpp>
#include <study/theory_notes.hpp>
#include <study/training.hpp>

using namespace fcg;
using namespace fcg::study;

TEST_CASE("comment languages: the reader's language, else English, else the first; the untagged text before it") {
    const LangTexts three = {{"de", "Der einzige Zug."}, {"en", "The only move."}, {"fr", "Le seul coup."}};
    // A French interface reads the French text; a Spanish one, with no Spanish text, the English one.
    CHECK(shownLanguage(three, "fr") == 2);
    CHECK(shownText("", three, "fr") == "Le seul coup.");
    CHECK(shownText("", three, "es") == "The only move.");
    // Neither the reader's language nor English: the first one read.
    const LangTexts two = {{"de", "Der einzige Zug."}, {"fr", "Le seul coup."}};
    CHECK(shownText("", two, "es") == "Der einzige Zug.");
    // An untagged text is shown to every reader, before the shown language's.
    CHECK(shownText("Rxf2!", three, "de") == "Rxf2! Der einzige Zug.");
    CHECK(shownText("Rxf2!", {}, "de") == "Rxf2!");
    CHECK(shownLanguage({}, "fr") == -1);
    // A pill clicked shows its language for the comment; a code the comment does not have changes nothing.
    CHECK(shownText("", three, "fr", "de") == "Der einzige Zug.");
    CHECK(shownText("", three, "fr", "it") == "Le seul coup.");
    // A region: a Portuguese reader reads "pt-br", any case.
    CHECK(shownLanguage({{"en", "The move."}, {"pt-BR", "O lance."}}, "pt") == 1);
    CHECK(sameLanguage("pt-br", "PT"));
    CHECK_FALSE(sameLanguage("p", "pt"));
    CHECK_FALSE(sameLanguage("", ""));
    // Search looks in every language.
    CHECK(allText("Rxf2!", three) == "Rxf2! Der einzige Zug. The only move. Le seul coup.");
    CHECK(hasText("", three));
    CHECK_FALSE(hasText("", {}));
}

TEST_CASE("comment languages: the codes [%lang] holds, kept as written") {
    CHECK(languageCode("fr") == "fr");
    CHECK(languageCode("ast") == "ast");
    CHECK(languageCode("pt-br") == "pt-br");
    CHECK(languageCode("zh-Hans") == "zh-Hans");
    CHECK(languageCode("es-419") == "es-419");
    for (const char* none : {"", "f", "english", "fr-", "fr-x", "fr_br", "fr br", "12", "fr-toolongregion"}) {
        INFO(none);
        CHECK_FALSE(languageCode(none).has_value());
    }
    CHECK(langMark("pt-br") == "[%lang pt-br]");
}

TEST_CASE("comment languages: a comment's mark taken out, its text joined to its language's") {
    std::string text = "[%lang fr]  Le seul   coup.";
    CHECK(takeLangMark(text) == "fr");
    CHECK(text == "Le seul coup.");
    // No code: the comment is as it was.
    std::string odd = "[%lang english] Odd.";
    CHECK_FALSE(takeLangMark(odd).has_value());
    CHECK(odd == "[%lang english] Odd.");
    std::string other = "[%language fr] Odd.";
    CHECK_FALSE(takeLangMark(other).has_value());
    // Read before a move: into its language, else the untagged text; a language read twice is joined.
    std::string untagged;
    LangTexts langs;
    addReadComment(untagged, langs, "[%lang en] The centre.");
    addReadComment(untagged, langs, "Plain.");
    addReadComment(untagged, langs, "[%lang en] Twice.");
    addReadComment(untagged, langs, "[%lang de] Das Zentrum.");
    CHECK(untagged == "Plain.");
    CHECK(langs == LangTexts{{"en", "The centre. Twice."}, {"de", "Das Zentrum."}});
    addLangText(langs, "fr", "");
    CHECK(langs.size() == 2);  // an empty text adds nothing
}

TEST_CASE("comment languages: theory notes and training cards in the reader's language; Clean counts a comment once") {
    const std::string pgn =
        "[Event \"Ours\"]\n[Result \"*\"]\n\n{[%lang en] The Open Game.} {[%lang fr] Le jeu ouvert.} 1. e4 "
        "{[%lang en] The centre.} {[%lang fr] Le centre.} e5 2. Nf3 {[%lang de] Der Springer.} *\n";
    TheoryOptions options;
    options.reader   = "fr";
    const auto notes = readTheory(pgn, options);
    chess::Board start;
    const auto at_start = notes.about(theoryKey(start));
    REQUIRE(at_start.size() == 1);
    CHECK(at_start.front()->after == "Le jeu ouvert.");
    chess::Board e4;
    e4.makeMove<true>(chess::uci::parseSan(e4, "e4"));
    const auto after_e4 = notes.about(theoryKey(e4));
    REQUIRE(after_e4.size() == 1);
    CHECK(after_e4.front()->after == "Le centre.");
    // A Spanish reader: English; a comment in German only: German.
    options.reader = "es";
    CHECK(readTheory(pgn, options).about(theoryKey(e4)).front()->after == "The centre.");
    // A repertoire's card: the comment after its move, in the reader's language.
    const auto read = readPgnGame(pgn);
    REQUIRE(read.tree);
    const auto cards = trainingCards(*read.tree, chess::Color::WHITE, {}, false, "fr");
    REQUIRE_FALSE(cards.empty());
    CHECK(cards.front().comment == "Le centre.");
    // Clean: a comment in two languages is one comment, and taken out whole.
    auto tree = *read.tree;
    CHECK(cleanCount(tree, {})[CleanPart::Comments] == 2);
    (void)cleanTree(tree, 1U << static_cast<unsigned>(CleanPart::Comments), {});
    CHECK(tree.main.moves[0].notes.after_langs.empty());
    CHECK(tree.main.moves[2].notes.after_langs.empty());
}
