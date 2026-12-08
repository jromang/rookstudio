#pragma once

// Spelling in comments (#183, mockup M24, board "Annotator", point 9): a comment's words checked in its language with
// hunspell and a free dictionary per language, downloaded into the profile only when the user asks; the moves and
// their numbers, squares, numbers, symbols, web addresses, [%…] commands, words of one letter or in capitals, and the
// players' names never checked. Without ImGui: the Board's comment field underlines what it finds
// (view_board_spelling.cpp).

#include <cstdint>
#include <filesystem>
#include <memory>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

class Hunspell;

namespace fcg::spelling {

// A word of a text, by its bytes.
struct Word {
    std::size_t begin = 0, end = 0;
    bool operator==(const Word&) const = default;
};

// The words of `text` to check: runs of letters (with an apostrophe or a hyphen inside them), less those that are
// never checked: a word with a figure in it (moves, squares, numbers, "1.e4"), castling (O-O), a word of one letter, a
// word in capitals (an abbreviation: GM, ECO), the words of web addresses and of [%…] commands, and the words of
// `skip` (the players' names), whatever their case.
[[nodiscard]] std::vector<Word> wordsToCheck(std::string_view text, const std::vector<std::string>& skip = {});

// The words of names, to skip: "Durand, Pierre" gives "Durand" and "Pierre".
[[nodiscard]] std::vector<std::string> nameWords(std::string_view names);

// A file of a dictionary, as published at a fixed commit: its URL, SHA-256 and size.
struct DictionaryFile {
    std::string_view url;
    std::string_view sha256;
    uint64_t size = 0;
};

// A dictionary the program offers for a language: what it is, its licence, its two files.
struct DictionaryInfo {
    std::string_view lang;     // "fr", as the comments' languages are written (#190)
    std::string_view source;   // where its words come from
    std::string_view licence;  // SPDX
    DictionaryFile aff, dic;
    [[nodiscard]] uint64_t size() const noexcept { return aff.size + dic.size; }
};

// The dictionaries offered: English (United States), French, German, Spanish, Italian, Portuguese (Brazil), Russian.
// Chinese has none.
[[nodiscard]] std::span<const DictionaryInfo> dictionaries();
// The dictionary of a language ("pt-br" and "pt" the Brazilian one); null when it has none.
[[nodiscard]] const DictionaryInfo* dictionaryFor(std::string_view lang);

// Where a language's dictionary goes in the profile: <profile>/dictionaries/<lang>/, its index.aff and index.dic, and
// the words the user added (personal.txt), one a line.
[[nodiscard]] std::filesystem::path dictionaryFolder(const std::filesystem::path& profile, std::string_view lang);
[[nodiscard]] std::filesystem::path affFile(const std::filesystem::path& profile, std::string_view lang);
[[nodiscard]] std::filesystem::path dicFile(const std::filesystem::path& profile, std::string_view lang);
[[nodiscard]] std::filesystem::path personalFile(const std::filesystem::path& profile, std::string_view lang);
// Its two files are there, of their sizes.
[[nodiscard]] bool installed(const std::filesystem::path& profile, const DictionaryInfo& info);

// The words a user added to a language: read (none when the file is missing), and one more added at its end.
[[nodiscard]] std::vector<std::string> readPersonalWords(const std::filesystem::path& file);
bool addPersonalWord(const std::filesystem::path& file, std::string_view word);

// A hunspell dictionary loaded from its two files (UTF-8), the user's words added to it.
class Dictionary {
   public:
    // Null when the files cannot be read.
    [[nodiscard]] static std::unique_ptr<Dictionary> load(const std::filesystem::path& aff,
                                                          const std::filesystem::path& dic);
    ~Dictionary();
    Dictionary(const Dictionary&)            = delete;
    Dictionary& operator=(const Dictionary&) = delete;

    // The word is known (or was added); a typographic apostrophe reads as a straight one.
    [[nodiscard]] bool correct(std::string_view word);
    // The words closest to it, `at_most` of them.
    [[nodiscard]] std::vector<std::string> suggest(std::string_view word, std::size_t at_most = 5);
    // Known from now on, for this dictionary's life.
    void add(std::string_view word);

   private:
    explicit Dictionary(std::unique_ptr<Hunspell> h);
    std::unique_ptr<Hunspell> h_;
};

// The words of `text` that `dictionary` does not know, of those wordsToCheck() gives (with `skip`), those of `ignored`
// left out (the session's "Ignore here").
[[nodiscard]] std::vector<Word> unknownWords(Dictionary& dictionary, std::string_view text,
                                             const std::vector<std::string>& skip = {},
                                             const std::set<std::string>& ignored = {});

}  // namespace fcg::spelling
