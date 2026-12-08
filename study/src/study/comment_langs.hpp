#pragma once

// A comment in several languages (#190, mockup M24, board "Languages"). Each comment place (a move's comment after
// it, a variation's first move's before it, the assistant's, the game's before its first move) keeps its untagged text
// (its language not known) and its texts in their languages (LangTexts, game.hpp). In the PGN each language is a
// comment of its own opened by [%lang xx]: another program shows them one after the other, RookStudio reads them back
// as they were. A reader sees the untagged text, then the text in their language, else English, else the first; the
// other languages are a click away. Nothing is translated: the texts are those someone wrote.

#include <optional>
#include <string>
#include <string_view>

#include "game.hpp"

namespace fcg::study {

// The comment places of a move.
enum class CommentPlace : uint8_t { Before, After, Assistant };

[[nodiscard]] std::string& untaggedOf(MoveNotes& notes, CommentPlace place);
[[nodiscard]] const std::string& untaggedOf(const MoveNotes& notes, CommentPlace place);
[[nodiscard]] LangTexts& langsOf(MoveNotes& notes, CommentPlace place);
[[nodiscard]] const LangTexts& langsOf(const MoveNotes& notes, CommentPlace place);

// A language's code as [%lang ...] holds it: two or three letters, then a region of two to eight letters or digits
// after a hyphen when there is one ("fr", "pt-br", "zh-Hans"); kept as written. Nullopt when it is none.
[[nodiscard]] std::optional<std::string> languageCode(std::string_view text);
// Two codes of the same language: their first parts alike in any case ("pt" and "pt-BR").
[[nodiscard]] bool sameLanguage(std::string_view a, std::string_view b);
// "[%lang fr]".
[[nodiscard]] std::string langMark(std::string_view code);

// The index of the text a reader whose language is `reader` sees: `chosen` when the place has that code (a pill
// clicked), else the reader's language, else English, else the first one read; -1 when it has none.
[[nodiscard]] int shownLanguage(const LangTexts& langs, std::string_view reader, std::string_view chosen = {});
// What that reader sees: the untagged text, then the shown language's, a space between them.
[[nodiscard]] std::string shownText(const std::string& untagged, const LangTexts& langs, std::string_view reader,
                                    std::string_view chosen = {});
// Every text of the place, the untagged one first, then each language's in their order: what a search looks in.
[[nodiscard]] std::string allText(const std::string& untagged, const LangTexts& langs);
[[nodiscard]] bool hasText(const std::string& untagged, const LangTexts& langs);

// `text` added to its language's text, after what that language says already, a space between them; a new language
// at the end. Nothing for an empty text.
void addLangText(LangTexts& langs, std::string_view lang, const std::string& text);

// The [%lang xx] of a comment taken out of `text` (its first one with a code), the rest's spaces tidied: the code.
// Nullopt, `text` as it was, when it has none.
[[nodiscard]] std::optional<std::string> takeLangMark(std::string& text);
// A comment read where no move's notes take it (before a game's first move, before a variation's): into its language
// when it opens with [%lang xx], else joined to the untagged text.
void addReadComment(std::string& untagged, LangTexts& langs, std::string text);

// Whether a game holds any text in a language, its variations included (the PDF's choice of languages shows then).
[[nodiscard]] bool hasLanguages(const GameTree& tree);

}  // namespace fcg::study
