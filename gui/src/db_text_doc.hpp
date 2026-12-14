#pragma once

// A database's text as the window reads it (#163, mockup M32, Texts): its Markdown made into the guide's blocks
// (markdown.hpp) with the program's tokens in place (study/db_texts.hpp): a diagram is a block of its own, a game or a
// position a link of the text ("rs:N", N its token); its words for the search across the database's texts; and the
// document an export prints or makes a page of (publish_doc.hpp): the texts first, each link to a game a reference to
// the games printed after them ("game 3"). Nothing here draws.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <study/db_texts.hpp>

#include "markdown.hpp"
#include "publish_game.hpp"

namespace fcg {

struct TextBlock {
    enum class Kind { Markdown, Diagram };
    Kind kind = Kind::Markdown;
    md::Block block;  // a Markdown block: its links to tokens are "rs:N"
    std::string fen;  // a diagram's
};

struct TextDoc {
    std::vector<TextBlock> blocks;
    std::vector<study::TextToken> tokens;  // in the text's order: a link "rs:N" names tokens[N]
};

// The token a run's link names; none for another link (a web page's).
[[nodiscard]] std::optional<std::size_t> tokenOfLink(std::string_view link);
// The words a game link shows when its label is empty: its players.
[[nodiscard]] std::string gameLinkWords(const study::GameLink& link);

[[nodiscard]] TextDoc parseText(std::string_view body);

// The text's words without their marks, a link's label kept: a block a line.
[[nodiscard]] std::string textWords(const TextDoc& doc);

// A text that has every word of a search, and the words around its first match ("…the line 7…Be7 8.Qf3 came…").
struct TextHit {
    std::size_t text    = 0;  // its index in what was searched
    std::size_t matches = 0;
    std::string snippet;
};
[[nodiscard]] std::vector<TextHit> searchTexts(const std::vector<std::string>& bodies, std::string_view query);

// A full FEN from a diagram's or a position's, which may give its placement alone (White to move then).
[[nodiscard]] std::string fullFen(std::string_view fen);
// A diagram of a FEN as the documents draw it; the start position for one that cannot be read.
[[nodiscard]] publish::DiagramSpec diagramOfFen(std::string_view fen, const appearance::BoardColours& colours);

// A text printed: its title and its Markdown, the folder its pictures are relative to.
struct PrintedText {
    std::string title;
    std::string body;
};
// A game a link names, as the database has it: what tells it from another (the same game linked twice is printed
// once), and the game to print; none for a game the database no longer has.
struct LinkedGame {
    std::string key;
    publish::PrintGame game;
};
using LinkedGames = std::function<std::optional<LinkedGame>(const study::GameLink&)>;

// The texts, each under its title, then the games they link, numbered in the order the texts first name them; each
// link in the texts followed by its game's number ("game 3"), or "game removed". `pictures` is the folder the texts'
// pictures are in (a picture not found left out). `name` is the document's title (the database's).
[[nodiscard]] publish::Document textsDocument(const std::vector<PrintedText>& texts, const std::string& name,
                                              const LinkedGames& games, const std::filesystem::path& pictures,
                                              bool letter, const publish::DocumentLook& look);

}  // namespace fcg
