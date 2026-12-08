// A comment in several languages on the Board (#190, mockup M24, board "Languages"): the editor's tabs, Alt+L, an
// emptied tab, the assistant's comment marked with its language and corrected in it, the game's page and its PDF,
// and a Lichess study.

#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include <study/comment_langs.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>

#include "assistant_notes.hpp"
#include "board_page.hpp"
#include "lichess_studies.hpp"
#include "publish_game.hpp"
#include "publish_html.hpp"

using namespace fcg;

namespace {

GameTree gameOf(const std::string& movetext) {
    const auto read = study::readPgnGame("[Event \"Ours\"]\n[White \"A\"]\n[Black \"B\"]\n\n" + movetext + "\n");
    REQUIRE(read.tree);
    return *read.tree;
}

std::string oneLine(std::string text) {
    for (auto& c : text) c = c == '\n' ? ' ' : c;
    return text;
}

// The editor opened on the comment after the first move, as the Board opens it.
BoardPage::CommentEdit editorOf(const GameTree& tree, std::string_view ui_lang, bool assistant = false) {
    auto e = commentEditor(tree.main.moves[0].notes, false, assistant, ui_lang);
    e.line = -1;
    e.ply  = 1;
    return e;
}

std::string documentText(const publish::Document& d) {
    std::string out;
    for (const auto& b : d.blocks)
        for (const auto& s : b.spans) out += s.text;
    return out;
}

}  // namespace

TEST_CASE("comment languages: a second language added to an untagged comment gives it the interface's") {
    // Written in French with a French interface: untagged, a plain comment.
    auto tree = gameOf("1. e4 {Le centre.} e5 *");
    auto e    = editorOf(tree, "fr");
    CHECK_FALSE(e.tabbed);
    REQUIRE(e.tabs.size() == 1);
    CHECK(std::string(e.text.data()) == "Le centre.");
    // Alt+L on the last tab, the comment without English: English added, the untagged text given French (budget 4:
    // Enter, the text, Alt+L, the text, Enter).
    REQUIRE(commentNextTab(e));
    CHECK(e.tabbed);
    REQUIRE(e.tabs.size() == 2);
    CHECK(e.tabs[0].lang == "fr");
    CHECK(e.tabs[0].text == "Le centre.");
    CHECK(e.tabs[1].lang == "en");
    CHECK(e.tab == 1);
    CHECK(std::string(e.text.data()).empty());
    CHECK(e.reload);
    REQUIRE(editComment(tree, e, " The centre. "));
    const auto& notes = tree.main.moves[0].notes;
    CHECK(notes.after.empty());
    CHECK(notes.after_langs == LangTexts{{"fr", "Le centre."}, {"en", "The centre."}});
    CHECK(oneLine(study::writePgnGame(tree)).find("1. e4 {[%lang fr] Le centre.} {[%lang en] The centre.} 1... e5") !=
          std::string::npos);
    // Opened again: on the interface's language; Alt+L to English, then on the last tab with English: the list.
    auto again = editorOf(tree, "fr");
    CHECK(again.tabbed);
    CHECK(again.tab == 0);
    CHECK(std::string(again.text.data()) == "Le centre.");
    REQUIRE(commentNextTab(again));
    CHECK(again.tab == 1);
    CHECK(std::string(again.text.data()) == "The centre.");
    CHECK_FALSE(commentNextTab(again));
    // From the list, German; a language the comment has shows its tab instead.
    REQUIRE(commentLanguage(again, "de"));
    CHECK(again.tabs.size() == 3);
    CHECK(again.tab == 2);
    REQUIRE(commentLanguage(again, "FR"));
    CHECK(again.tab == 0);
    CHECK(again.tabs.size() == 3);
    CHECK_FALSE(commentLanguage(again, "deutsch"));
    // English and German emptied: the one language left is the interface's, untagged again.
    again.tabs[1].text.clear();
    REQUIRE(editComment(tree, again, "Le centre."));
    CHECK(notes.after == "Le centre.");
    CHECK(notes.after_langs.empty());
    CHECK(oneLine(study::writePgnGame(tree)).find("1. e4 {Le centre.} 1... e5") != std::string::npos);
}

TEST_CASE("comment languages: an English interface; the language left stays marked when it is not the interface's") {
    auto tree = gameOf("1. e4 {The centre.} e5 *");
    auto e    = editorOf(tree, "en");
    // English there already: Alt+L opens the list.
    CHECK_FALSE(commentNextTab(e));
    REQUIRE(commentLanguage(e, "DE"));
    CHECK(e.tabs[1].lang == "de");  // a code typed, in small letters
    REQUIRE(editComment(tree, e, "Das Zentrum."));
    const auto& notes = tree.main.moves[0].notes;
    CHECK(notes.after_langs == LangTexts{{"en", "The centre."}, {"de", "Das Zentrum."}});
    // English emptied: German left, not the interface's language, keeps its mark.
    auto e2 = editorOf(tree, "en");
    CHECK(e2.tab == 0);
    REQUIRE(editComment(tree, e2, ""));
    CHECK(notes.after.empty());
    CHECK(notes.after_langs == LangTexts{{"de", "Das Zentrum."}});
    // Left as it was: nothing changed.
    auto e3 = editorOf(tree, "en");
    CHECK(e3.tabbed);  // one language marked: its tab shows
    CHECK_FALSE(editComment(tree, e3, "Das Zentrum."));
}

TEST_CASE("comment languages: a comment read with an untagged text and two languages, opened on the reader's") {
    auto tree = gameOf("1. e4 {Rxf2!} {[%lang en] The only move.} {[%lang de] Der einzige Zug.} e5 *");
    auto e    = editorOf(tree, "de");
    REQUIRE(e.tabs.size() == 3);
    CHECK(e.tabs[0].lang.empty());
    CHECK(e.tab == 2);
    CHECK(tabLanguage(e, 0) == "de");  // the untagged text counts as the interface's
    // A pill clicked shows English: the editor opens there.
    const auto& notes = tree.main.moves[0].notes;
    auto chosen       = commentEditor(notes, false, false, "de", "en");
    CHECK(chosen.tab == 1);
    // Edited and left: each text to its place, the untagged one untagged.
    REQUIRE(editComment(tree, e, "Der einzige Zug!"));
    CHECK(notes.after == "Rxf2!");
    CHECK(notes.after_langs == LangTexts{{"en", "The only move."}, {"de", "Der einzige Zug!"}});
    // The key a pill's choice is kept under changes with the texts.
    CHECK(commentKey(notes.after, notes.after_langs) != commentKey(notes.after, {}));
}

TEST_CASE("comment languages: a plain text beside the interface's language is \"No mark\"; two tabs never alike") {
    // Read from elsewhere: a plain text and a French one, a French interface.
    auto tree = gameOf("1. e4 {Plain.} {[%lang fr] Le centre.} e5 *");
    auto e    = editorOf(tree, "fr");
    CHECK(tabNames(e) == std::vector<std::string>{"No mark", "Français"});
    CHECK(noMarkTab(e, 0));
    CHECK_FALSE(noMarkTab(e, 1));
    CHECK(e.tab == 1);
    // Opened and left as it was: nothing changes.
    CHECK_FALSE(editComment(tree, e, std::string(e.text.data())));
    commentTab(e, 0);
    CHECK_FALSE(editComment(tree, e, std::string(e.text.data())));
    const auto& notes = tree.main.moves[0].notes;
    CHECK(notes.after == "Plain.");
    CHECK(notes.after_langs == LangTexts{{"fr", "Le centre."}});
    // A second language joins: the plain text would take French, which has a text: joined, the plain one first.
    auto add = editorOf(tree, "fr");
    REQUIRE(commentLanguage(add, "de"));
    REQUIRE(add.tabs.size() == 2);
    CHECK(add.tabs[0].lang == "fr");
    CHECK(add.tabs[0].text == "Plain. Le centre.");
    CHECK(add.tabs[1].lang == "de");
    CHECK(add.tab == 1);
    CHECK(tabNames(add) == std::vector<std::string>{"Français", "Deutsch"});
    REQUIRE(editComment(tree, add, "Das Zentrum."));
    CHECK(notes.after.empty());
    CHECK(notes.after_langs == LangTexts{{"fr", "Plain. Le centre."}, {"de", "Das Zentrum."}});
    // Two codes of one language read from a file: each name with its code.
    const auto two = gameOf("1. e4 {[%lang en] The centre.} {[%lang en-gb] The centre, old style.} e5 *");
    CHECK(tabNames(editorOf(two, "fr")) == std::vector<std::string>{"English (en)", "English (en-gb)"});
}

TEST_CASE("comment languages: the assistant's comment marked with its language, corrected in it") {
    auto tree = gameOf("1. e4 {Plain.} e5 2. Nf3 *");
    const std::vector<AssistantTarget> targets{{-1, 1, boardAt(tree.main, false, 1).getFen()},
                                               {-1, 3, boardAt(tree.main, false, 3).getFen()}};
    REQUIRE(placeAssistantComments(tree, false, targets, {"Les blancs prennent le centre.", "Le cavalier sort."}, "fr")
                .size() == 2);
    const auto& notes = tree.main.moves[0].notes;
    CHECK(notes.assistant.empty());
    CHECK(notes.assistant_langs == LangTexts{{"fr", "Les blancs prennent le centre."}});
    CHECK(byAssistant(notes));
    const auto pgn = oneLine(study::writePgnGame(tree));
    CHECK(pgn.find("1. e4 {Plain.} {[%rs assistant] [%lang fr] Les blancs prennent le centre.}") != std::string::npos);
    CHECK(pgn.find("2. Nf3 {[%rs assistant] [%lang fr] Le cavalier sort.}") != std::string::npos);
    // Asked again, the move keeps the first.
    CHECK(placeAssistantComments(tree, false, {targets[0]}, {"Encore."}, "fr").empty());
    // Corrected with a French interface: the user's, in French, the plain comment the move had.
    auto e = editorOf(tree, "fr", true);
    REQUIRE(e.tabs.size() == 1);
    CHECK(e.tabs[0].lang == "fr");
    CHECK_FALSE(editComment(tree, e, "Les blancs prennent le centre."));
    REQUIRE(editComment(tree, e, "Les blancs occupent le centre."));
    CHECK(notes.assistant_langs.empty());
    CHECK(notes.after == "Plain. Les blancs occupent le centre.");
    // With an English interface: the user's text in French, marked.
    auto& knight = tree.main.moves[2].notes;
    auto e2      = commentEditor(knight, false, true, "en");
    e2.line      = -1;
    e2.ply       = 3;
    REQUIRE(editComment(tree, e2, "Le cavalier se développe."));
    CHECK(knight.assistant_langs.empty());
    CHECK(knight.after_langs == LangTexts{{"fr", "Le cavalier se développe."}});
}

TEST_CASE("comment languages: the game's page holds every language, its PDF the reader's or all of them") {
    publish::HtmlGame g;
    g.tree = gameOf(
        "{Ours.} 1. e4 {[%lang en] The only move.} {[%lang fr] Le seul coup.} {[%lang de] Der einzige "
        "Zug.} e5 {[%lang fr] Seul.} *");
    const auto moves = publish::movetextHtml(g, publish::HtmlOptions{}, 0);
    // Each language in a span of its own, the page's script showing the browser's; a single language as text.
    CHECK(moves.find("class=\"cm ml\"") != std::string::npos);
    CHECK(moves.find("<span lang=\"fr\" data-l=\"fr\" data-n=\"Français\">Le seul coup.</span>") != std::string::npos);
    CHECK(moves.find("data-l=\"de\"") != std::string::npos);
    CHECK(moves.find("<span class=\"cm\">Seul.</span>") != std::string::npos);
    const auto page = publish::gamesHtml({g}, publish::HtmlOptions{}, publish::HtmlLook{}, "");
    CHECK(page.find("navigator.languages") != std::string::npos);
    CHECK(page.find("//") == std::string::npos);  // nothing fetched, no address
    // The PDF: the language chosen when printing (the interface's first), or all of them, each after its code.
    publish::PrintGame p;
    p.tree = g.tree;
    publish::GamePrintOptions o;
    o.diagrams = publish::DiagramsAt::None;
    publish::DocumentLook look;
    look.lang     = "fr";
    const auto fr = documentText(publish::gameDocument(p, o, look));
    CHECK(fr.find("Le seul coup.") != std::string::npos);
    CHECK(fr.find("The only move.") == std::string::npos);
    look.lang     = "es";  // no Spanish: English
    const auto es = documentText(publish::gameDocument(p, o, look));
    CHECK(es.find("The only move.") != std::string::npos);
    CHECK(es.find("Le seul coup.") == std::string::npos);
    o.all_languages = true;
    const auto all  = documentText(publish::gameDocument(p, o, look));
    CHECK(all.find("EN The only move. FR Le seul coup. DE Der einzige Zug.") != std::string::npos);
    CHECK(all.find("Ours.") != std::string::npos);
}

TEST_CASE("comment languages: a Lichess study gets every language, a comment each (its import drops [%lang])") {
    const auto tree = gameOf("1. e4 {[%lang en] The centre.} {[%lang fr] Le centre.} e5 *");
    const auto pgn  = oneLine(lichess::studyGamePgn(tree, false, false));
    CHECK(pgn.find("{[%lang en] The centre.} {[%lang fr] Le centre.}") != std::string::npos);
}
