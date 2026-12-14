#pragma once

// A database's texts (#163, mockup M32, Texts, points 6 to 8): an introduction, articles and surveys kept with its
// games, which link to them. Each is a Markdown file of the database's own folder, "texts/<id>.md", its pictures
// beside it; "texts/texts.json" keeps their order, their titles and which one is the introduction. They are files of
// the folder as its segments are, so that they go wherever the database goes: a copy of its folder, a rename, a
// backup (.zip) and its restore, a version (#157). Each is written whole, a temporary file renamed over it, never
// written in place: a version's hard link keeps the text as it was.
//
// The Markdown is the common one (headings, paragraphs, bold, italic, lists, pictures) with tokens of the program's
// own, which other programs show as they are written:
//   [diagram FEN]                                   a diagram, on a line of its own;
//   [%rs game "label" "database" number "White" "Black" "date" "round" ply]
//                                                   a game, as the comments link one (comment_links.hpp);
//   [%rs position "label" "FEN"]                    a position, opened on the Board.
//
// In a PGN file, the introduction is the comment of a first game without moves (introductionPgn()): written so by an
// export, and offered as the introduction when a file read begins with one (pgnIntroduction()).

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "comment_links.hpp"

namespace fcg::study {

inline constexpr std::string_view TEXTS_FOLDER = "texts";
inline constexpr std::string_view TEXTS_INDEX  = "texts.json";
inline constexpr int TEXTS_VERSION             = 1;

// A text as the index lists it.
struct DbText {
    std::string id;  // its file's name without ".md" (validTextId())
    std::string title;
    bool intro                           = false;  // the database's introduction: one at most
    bool operator==(const DbText&) const = default;
};

struct DbTexts {
    std::vector<DbText> texts;  // in their order
    [[nodiscard]] std::optional<std::size_t> intro() const;
    [[nodiscard]] std::optional<std::size_t> find(std::string_view id) const;
    [[nodiscard]] bool empty() const noexcept { return texts.empty(); }
    bool operator==(const DbTexts&) const = default;
};

// The texts' folder of a database's folder, and a text's file in it.
[[nodiscard]] std::filesystem::path textsFolder(const std::filesystem::path& database);
[[nodiscard]] std::filesystem::path textFile(const std::filesystem::path& database, std::string_view id);
// Whether `id` can name a text's file: letters, figures, '-' and '_', 1 to 64 of them.
[[nodiscard]] bool validTextId(std::string_view id);
// A new id: eight random lowercase letters and figures, none taken in the database's texts.
[[nodiscard]] std::string newTextId(const std::filesystem::path& database);

// The database's texts: its index, in its order; a text's file the index does not name (copied there by hand, or
// written by a save cut short before its index) added after them, titled by its first heading (else its id); an entry
// whose file is not there left out; one introduction at most (the first marked). Nothing when it has none.
[[nodiscard]] DbTexts readTexts(const std::filesystem::path& database);
// A text's Markdown; nullopt when its file cannot be read (`error` says why).
[[nodiscard]] std::optional<std::string> readTextBody(const std::filesystem::path& database, std::string_view id,
                                                      std::string* error = nullptr);
// The index written whole, the folder made when missing. False and why when it cannot be.
bool writeTexts(const std::filesystem::path& database, const DbTexts& texts, std::string* error = nullptr);
// A text saved: its Markdown, then the index with it (added at the end when new, else in its place, its title and
// whether it is the introduction set; the other texts then no longer the introduction). `texts` follows. False and why
// when it cannot be, `texts` then unchanged.
bool saveText(const std::filesystem::path& database, DbTexts& texts, const DbText& text, std::string_view body,
              std::string* error = nullptr);
// A text taken out of the index, its file removed. False and why when the index cannot be written.
bool removeText(const std::filesystem::path& database, DbTexts& texts, std::string_view id,
                std::string* error = nullptr);
// A text moved to place `to` of the list (the others following); false when either is out of it.
bool moveText(DbTexts& texts, std::size_t from, std::size_t to);
// The introduction: text `index`, or none.
void setIntroduction(DbTexts& texts, std::optional<std::size_t> index);
// The title a text's Markdown gives itself: its first heading's words, without their marks; empty when it has none.
[[nodiscard]] std::string firstHeading(std::string_view body);

// A diagram's token, and a line read back as one (spaces around it allowed); none for another line.
[[nodiscard]] std::string diagramToken(std::string_view fen);
[[nodiscard]] std::optional<std::string> readDiagramToken(std::string_view line);

// A position's link.
struct PositionLink {
    std::string label;
    std::string fen;
    bool operator==(const PositionLink&) const = default;
};
[[nodiscard]] std::string positionLinkCommand(const PositionLink& link);
// A [%rs position ...] command read back; none for another command, or one cut short.
[[nodiscard]] std::optional<PositionLink> readPositionLink(std::string_view command);

// A token of a text: where it is, and what it says.
struct TextToken {
    enum class Kind { Diagram, Game, Position };
    Kind kind         = Kind::Diagram;
    std::size_t begin = 0, end = 0;  // its bytes in the text; a diagram's, its whole line without its line end
    std::string fen;                 // a diagram's, a position's
    std::string label;               // a game's, a position's
    GameLink game;                   // a game's
};
// The tokens of a text, in its order. Those inside code (a block of ``` or between backquotes) are not tokens.
[[nodiscard]] std::vector<TextToken> textTokens(std::string_view body);

// The introduction as the first game of a PGN file: a game without moves, its Event the title, the text its comment
// (a '}', which would end it, written ')'), its lines as they are.
[[nodiscard]] std::string introductionPgn(std::string_view title, std::string_view body);
// What a PGN text whose start is `head` holds as its introduction: its first game, without moves, whose comment is
// long (INTRO_MIN_CHARS or more, or a heading or a diagram in it); the comment's text as written (its first and last
// empty lines left out), the title its Event's (none for "?" or empty: then its first heading, else none).
inline constexpr std::size_t INTRO_MIN_CHARS = 160;
struct PgnIntroduction {
    std::string title;
    std::string body;
    std::size_t game_bytes                        = 0;  // where the game ends in the text
    bool operator==(const PgnIntroduction&) const = default;
};
[[nodiscard]] std::optional<PgnIntroduction> pgnIntroduction(std::string_view head);
// The same for a file of games (PGN, .zst, .gz, .zip): its first megabyte or its first lines read; none when it
// cannot be read or begins otherwise.
[[nodiscard]] std::optional<PgnIntroduction> fileIntroduction(const std::filesystem::path& file);

}  // namespace fcg::study
