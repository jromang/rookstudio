// Links in comments (#185): a quoted game's command written and read back, taken out of a typed comment; web
// addresses in angle brackets found, with their host; a picture's command (#186), through PGN too.

#include <doctest/doctest.hpp>

#include <string>
#include <vector>

#include <study/comment_links.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>

using namespace fcg::study;

TEST_CASE("comment links: a quoted game's command written, read back and taken out of a comment") {
    GameLink l;
    l.label            = "Lindqvist – Rossi, Gand 2019";
    l.database         = "Ma base \"de travail\"";
    l.number           = 6211;
    l.white            = "Lindqvist, E.";
    l.black            = "Rossi, A.";
    l.date             = "2019.05.21";
    l.round            = "5";
    l.ply              = 41;
    const auto command = gameLinkCommand(l);
    const auto back    = readGameLink(command);
    REQUIRE(back);
    CHECK(back->label == l.label);
    CHECK(back->database == l.database);
    CHECK(back->number == 6211);
    CHECK(back->round == "5");
    CHECK(back->ply == 41);
    CHECK_FALSE(readGameLink("[%rs critical]").has_value());
    CHECK_FALSE(readGameLink("[%rs game \"cut").has_value());

    std::vector<std::string> links;
    const auto text = takeGameLinks("The same plan: see " + l.label + " " + command + " , and more.", links);
    REQUIRE(links.size() == 1);
    CHECK(links[0] == command);
    CHECK(text == "The same plan: see Lindqvist – Rossi, Gand 2019 , and more.");
}

TEST_CASE("comment links: web addresses in angle brackets, the others left as words") {
    const std::string text =
        "the guide <https://rookstudio.eu/guide/> and <not a link> and <http://www.example.org/a?b>";
    const auto links = webLinks(text);
    REQUIRE(links.size() == 2);
    CHECK(links[0].url == "https://rookstudio.eu/guide/");
    CHECK(text.substr(links[0].begin, links[0].end - links[0].begin) == "<https://rookstudio.eu/guide/>");
    CHECK(links[1].url == "http://www.example.org/a?b");
    CHECK(linkHost(links[0].url) == "rookstudio.eu");
    CHECK(linkHost(links[1].url) == "example.org");
}

TEST_CASE("comment links: a picture's command written, read back, taken out of a comment, and through PGN") {
    const CommentPicture p{"pictures/round3.jpg", "Martin thinks of \"f5\""};
    const auto command = pictureCommand(p);
    CHECK(command == R"([%rs picture "pictures/round3.jpg" "Martin thinks of \"f5\""])");
    CHECK(readPicture(command) == p);
    CHECK(readPicture(R"([%rs picture "pictures/a.png"])") == CommentPicture{"pictures/a.png", ""});
    CHECK_FALSE(readPicture("[%rs critical]"));
    CHECK_FALSE(readPicture(R"([%rs picture "../outside.jpg" ""])"));  // never outside the media folder
    CHECK_FALSE(readPicture(R"([%rs picture "/etc/x.png" ""])"));
    std::vector<std::string> commands;
    CHECK(takePictures("The club's photo: " + command, commands) == "The club's photo:");
    REQUIRE(commands.size() == 1);
    CHECK(picturesOf(commands) == std::vector<CommentPicture>{p});

    // Through PGN: written beside the comment, read back to the same tree, written again unchanged.
    const std::string pgn = "[Event \"Club\"]\n\n1. e4 e6 2. d4 {The club's photo: " + command + "} d5 *\n";
    const auto read       = readPgnGame(pgn);
    REQUIRE(read.tree);
    const auto& notes = read.tree->main.moves[2].notes;
    CHECK(notes.after == "The club's photo:");
    CHECK(picturesOf(notes.commands) == std::vector<CommentPicture>{p});
    const auto written = writePgnGame(*read.tree);
    const auto again   = readPgnGame(written);
    REQUIRE(again.tree);
    CHECK(again.tree->main.moves[2].notes == notes);
    CHECK(writePgnGame(*again.tree) == written);
}
