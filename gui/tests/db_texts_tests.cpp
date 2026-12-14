// A database's texts in the window (#163): their Markdown and the program's tokens made into blocks (a diagram a block
// of its own, a game or a position a link "rs:N"), their words found across a database's texts, and the document an
// export prints or makes a page of: the texts first, each link to a game a reference to the games printed after them,
// a game the database no longer has said so.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <string>
#include <vector>

#include <study/comment_links.hpp>
#include <study/db_texts.hpp>
#include <study/pgn_reader.hpp>

#include "db_text_doc.hpp"
#include "publish_doc.hpp"

using namespace fcg;

namespace {

constexpr const char* FEN = "rnb1kb1r/1pq2ppp/p2ppn2/6B1/3NPP2/2N2Q2/PPP3PP/R3KB1R w KQkq - 2 9";

study::GameLink link(std::string label, uint64_t number) {
    study::GameLink l;
    l.label    = std::move(label);
    l.database = "Najdorf";
    l.number   = number;
    l.white    = "Moreau, Claire";
    l.black    = "Lindqvist, Erik";
    l.date     = "2025.03.02";
    l.round    = std::to_string(number);
    l.ply      = 17;
    return l;
}

publish::PrintGame game(const std::string& moves) {
    const auto r = study::readPgnGame("[White \"Moreau, Claire\"]\n[Black \"Lindqvist, Erik\"]\n[Result \"1-0\"]\n\n" +
                                      moves + " 1-0\n");
    REQUIRE(r.tree);
    publish::PrintGame g;
    g.tree  = *r.tree;
    g.white = "Moreau, Claire";
    g.black = "Lindqvist, Erik";
    return g;
}

// The text of a document's spans, a block a line.
std::string spansText(const publish::Document& d) {
    std::string out;
    for (const auto& b : d.blocks) {
        for (const auto& s : b.spans) out += s.text;
        out += '\n';
    }
    return out;
}

std::size_t count(const std::string& text, const std::string& what) {
    std::size_t n = 0;
    for (auto at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size())) ++n;
    return n;
}

}  // namespace

TEST_CASE("database texts: the Markdown and its tokens made into blocks") {
    const auto game        = link("Moreau – Lindqvist, Cappelle 2025", 1841);
    const auto position    = study::PositionLink{"the key position", FEN};
    const std::string body = "# The Najdorf\n\nAfter **6.Bg5** the *main* line:\n\n[diagram " + std::string(FEN) +
                             "]\n\n- 9.O-O-O: " + study::gameLinkCommand(game) + "\n- the idea of " +
                             study::positionLinkCommand(position) + "\n";
    const auto doc         = parseText(body);
    REQUIRE(doc.tokens.size() == 3);
    REQUIRE(doc.blocks.size() == 5);
    CHECK(doc.blocks[0].block.kind == md::BlockKind::Heading);
    CHECK(md::plain(doc.blocks[0].block.runs) == "The Najdorf");
    const auto& para = doc.blocks[1].block;
    CHECK(md::plain(para.runs) == "After 6.Bg5 the main line:");
    CHECK(std::any_of(para.runs.begin(), para.runs.end(),
                      [](const md::Run& r) { return r.text == "6.Bg5" && (r.style & md::Bold); }));
    CHECK(std::any_of(para.runs.begin(), para.runs.end(),
                      [](const md::Run& r) { return r.text == "main" && (r.style & md::Italic); }));
    CHECK(doc.blocks[2].kind == TextBlock::Kind::Diagram);
    CHECK(doc.blocks[2].fen == FEN);
    // The game's link: its label, the token it names.
    const auto& item = doc.blocks[3].block;
    CHECK(item.kind == md::BlockKind::ListItem);
    const auto linked =
        std::find_if(item.runs.begin(), item.runs.end(), [](const md::Run& r) { return (r.style & md::Link) != 0; });
    REQUIRE(linked != item.runs.end());
    CHECK(linked->text == game.label);
    REQUIRE(tokenOfLink(linked->link));
    CHECK(doc.tokens[*tokenOfLink(linked->link)].kind == study::TextToken::Kind::Game);
    CHECK(doc.tokens[*tokenOfLink(linked->link)].game.number == 1841);
    // The position's.
    const auto& last = doc.blocks[4].block.runs;
    const auto pos = std::find_if(last.begin(), last.end(), [](const md::Run& r) { return (r.style & md::Link) != 0; });
    REQUIRE(pos != last.end());
    CHECK(pos->text == "the key position");
    CHECK(doc.tokens[*tokenOfLink(pos->link)].fen == FEN);
    CHECK_FALSE(tokenOfLink("https://rookstudio.eu/"));
    CHECK_FALSE(tokenOfLink("rs:"));

    // A label with Markdown's own marks shows as it is written; a game without words is named by its players.
    auto marked          = link("Smith *jr* [notes _x_ #2", 3);  // a "]" would end the command: never in a label
    const auto plain_doc = parseText("See " + study::gameLinkCommand(marked) + ".\n");
    REQUIRE(plain_doc.blocks.size() == 1);
    CHECK(md::plain(plain_doc.blocks[0].block.runs) == "See Smith *jr* [notes _x_ #2.");
    marked.label = "";
    CHECK(gameLinkWords(marked) == "Moreau, Claire – Lindqvist, Erik");

    // Their words, without marks or tokens.
    const auto words = textWords(doc);
    CHECK(words.find("The Najdorf") != std::string::npos);
    CHECK(words.find(game.label) != std::string::npos);
    CHECK(words.find("[%rs") == std::string::npos);
    CHECK(words.find("**") == std::string::npos);

    CHECK(fullFen("8/8/8/8/8/8/8/8") == "8/8/8/8/8/8/8/8 w - - 0 1");
    CHECK(fullFen(FEN) == FEN);
    CHECK(diagramOfFen(FEN, {}).side == chess::Color::WHITE);
}

TEST_CASE("database texts: words found across a database's texts") {
    const std::vector<std::string> bodies{
        "## A survey\n\nThe poisoned pawn of the Najdorf came back this year.",
        "# Les pièges\n\nUne **nouveauté** en 2025 : 9.g4, jouée trois fois.",
        "Nothing about it.",
    };
    const auto hits = searchTexts(bodies, "nouveaute 2025");
    REQUIRE(hits.size() == 1);
    CHECK(hits[0].text == 1);
    CHECK(hits[0].snippet.find("nouveauté") != std::string::npos);
    CHECK(hits[0].matches == 2);
    const auto both = searchTexts(bodies, "Najdorf pawn");
    REQUIRE(both.size() == 1);
    CHECK(both[0].text == 0);
    CHECK(searchTexts(bodies, "").empty());
    CHECK(searchTexts(bodies, "sicilian").empty());
}

TEST_CASE("database texts: exported first, their links references to the document's games") {
    const auto a = link("Moreau – Lindqvist", 1), b = link("A game deleted since", 2), c = link("Okafor – Varga", 3);
    const std::vector<PrintedText> texts{
        {"The Najdorf in 2025", "## 6.Bg5\n\nFirst " + study::gameLinkCommand(a) + ", then " +
                                    study::gameLinkCommand(b) + ".\n\n[diagram " + std::string(FEN) + "]\n\nAgain " +
                                    study::gameLinkCommand(a) + "."},
        {"The traps", "See " + study::gameLinkCommand(c) + " and " + study::gameLinkCommand(a) + "."},
    };
    int asked               = 0;
    const LinkedGames games = [&](const study::GameLink& l) -> std::optional<LinkedGame> {
        ++asked;
        if (l.number == 1) return LinkedGame{"a", game("1. e4 c5 2. Nf3 d6")};
        if (l.number == 3) return LinkedGame{"c", game("1. e4 c5 2. Nf3 e6")};
        return std::nullopt;  // deleted
    };
    const auto d    = textsDocument(texts, "Najdorf, my analyses", games, {}, false, {});
    const auto text = spansText(d);
    CHECK(d.title == "Najdorf, my analyses");
    CHECK(count(text, "The Najdorf in 2025") == 1);
    CHECK(count(text, "The traps") == 1);
    // The same game is one number however often it is named, in the order the texts first name them.
    CHECK(count(text, "(game 1)") == 3);
    CHECK(count(text, "(game 2)") == 1);
    CHECK(count(text, "(game removed)") == 1);
    CHECK(text.find("(game 2)") > text.find("Okafor – Varga"));
    CHECK(asked == 5);
    CHECK(std::count_if(d.blocks.begin(), d.blocks.end(),
                        [](const publish::Block& b) { return b.kind == publish::Block::Kind::Diagram; }) >= 1);
    // The games after the texts, numbered.
    const auto games_at = text.find("The games");
    REQUIRE(games_at != std::string::npos);
    CHECK(text.find("Game 1: Moreau, Claire – Lindqvist, Erik", games_at) != std::string::npos);
    CHECK(text.find("Game 2:", games_at) != std::string::npos);
    CHECK(text.find("Game 3:") == std::string::npos);
    // Laid out on pages, and made a page of HTML.
    CHECK_FALSE(publish::layOut(d).empty());
    const auto html = publish::documentHtml(d);
    CHECK(html.find("(game 1)") != std::string::npos);
    CHECK(html.find("Game 2:") != std::string::npos);

    // One text: its title the document's, the database's under it; no game, no games' part.
    const auto one = textsDocument({{"Alone", "Words only."}}, "Najdorf", games, {}, true, {});
    CHECK(one.title == "Alone");
    CHECK(spansText(one).find("The games") == std::string::npos);
    CHECK(one.letter);
}
