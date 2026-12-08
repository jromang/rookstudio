#include "spelling.hpp"

#include <algorithm>
#include <fstream>
#include <system_error>

#include <hunspell.hxx>

#include <study/comment_links.hpp>
#include <study/query.hpp>

#ifdef _WIN32
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>
#endif

namespace fcg::spelling {

namespace {

// The dictionaries of wooorm/dictionaries at one commit (2024-09-09): Hunspell's .aff and .dic in UTF-8, each with
// its own licence, normalised and published together; pinned and checked, never changed under the program.
#define FCG_DICT_URL(lang, file)                                                                      \
    "https://raw.githubusercontent.com/wooorm/dictionaries/8cfea406b505e4d7df52d5a19bce525df98c54ab/" \
    "dictionaries/" lang "/" file

constexpr DictionaryInfo DICTIONARIES[] = {
    {"en",
     "SCOWL, wordlist.aspell.net (English, United States)",
     "MIT AND BSD",
     {FCG_DICT_URL("en", "index.aff"), "8ae1f19d4840d957728ad90555d5a8dff6cc5c046279c95ff0c00fc0a0136c7b", 3086},
     {FCG_DICT_URL("en", "index.dic"), "f0b1a234bd178bdd01875b2a392a9647f888b8fe879f79c52aae62c2759b3647", 551762}},
    {"fr",
     "Grammalecte, grammalecte.net (French, classic and reformed spelling)",
     "MPL-2.0",
     {FCG_DICT_URL("fr", "index.aff"), "05a735d34c912e4e381ff08ee7c747923ccf5cf9dca81d8467982fa1ca51c2b7", 199870},
     {FCG_DICT_URL("fr", "index.dic"), "984e933237bc1224a48f42828233be9b03228260ef67aa8e2bdddcd03a26230d", 1229133}},
    {"de",
     "igerman98, j3e.de (German)",
     "GPL-2.0 OR GPL-3.0",
     {FCG_DICT_URL("de", "index.aff"), "57fdd1b16aac2131003c91e0cf2a488becb970382a402a9ce089307301cb3ef0", 19199},
     {FCG_DICT_URL("de", "index.dic"), "b5c781a0cf6f285fb6b9b8ab02fbea104b987104a1efdda8a835837e89e3ec77", 1118194}},
    {"es",
     "RLA-ES, github.com/sbosio/rla-es (Spanish)",
     "GPL-3.0 OR LGPL-3.0 OR MPL-1.1",
     {FCG_DICT_URL("es", "index.aff"), "892039d59db11d747061b81c3a92a52d48ba0e055b5835af1943cbd3c2fba85b", 167135},
     {FCG_DICT_URL("es", "index.dic"), "907f786a8ceb3456722b20ad91dd4dbe99c5c16e45015ea63155e36f26b06d2c", 706202}},
    {"it",
     "LibreOffice's Italian dictionary (Italian)",
     "GPL-3.0",
     {FCG_DICT_URL("it", "index.aff"), "5770cd3e16d494c045b4a9a4a9fcd7962577e642d0384a7129c020a12cdd2c79", 70020},
     {FCG_DICT_URL("it", "index.dic"), "b1348fbdb6f441ea9dd7e33b2cfcb96ead39ccd5e48bf894972774cd5aa86abb", 1295754}},
    {"pt",
     "VERO, LibreOffice (Portuguese, Brazil)",
     "LGPL-3.0 OR MPL-2.0",
     {FCG_DICT_URL("pt", "index.aff"), "a9f3621b94eb4d6838474bf9982027758e77dcb248815f49409b1a4a477dbd27", 979789},
     {FCG_DICT_URL("pt", "index.dic"), "32e2edd83541d58613bcc83ef731a79aadf85ed57e977a16c6b5f711a7a36cee", 4477692}},
    {"ru",
     "Alexander Lebedev's dictionary (Russian)",
     "BSD-3-Clause",
     {FCG_DICT_URL("ru", "index.aff"), "38ce7d4af78e211e9bafe4bf7e3d6a2c420591136cb738ec6648f8fdf6524cd7", 71236},
     {FCG_DICT_URL("ru", "index.dic"), "f6047416a0204adbecf3a451b874ec8a97ee37e2cbc714466ef04d8dbcc0d6fc", 3473191}},
};

#undef FCG_DICT_URL

// The code point at `i` of UTF-8 text and its length; a byte that starts none is one of its own.
std::pair<char32_t, std::size_t> decode(std::string_view s, std::size_t i) {
    const auto c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) return {c, 1};
    const std::size_t n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
    if (n == 1 || i + n > s.size()) return {0xFFFD, 1};
    char32_t cp = c & (n == 2 ? 0x1F : n == 3 ? 0x0F : 0x07);
    for (std::size_t k = 1; k < n; ++k) {
        const auto b = static_cast<unsigned char>(s[i + k]);
        if ((b & 0xC0) != 0x80) return {0xFFFD, 1};
        cp = (cp << 6) | (b & 0x3F);
    }
    return {cp, n};
}

bool isDigit(char32_t c) { return c >= '0' && c <= '9'; }

// A letter of the alphabets the dictionaries are of (Latin, Greek, Cyrillic, and their accents); other scripts'
// letters too, roughly: what is not punctuation, a symbol or a space.
bool isLetter(char32_t c) {
    if (c < 0x80) return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    if (c < 0xC0) return c == 0xAA || c == 0xB5 || c == 0xBA;
    if (c == 0xD7 || c == 0xF7) return false;
    if (c >= 0x2000 && c <= 0x2BFF) return false;  // punctuation, signs, arrows, mathematics, shapes
    if (c >= 0x3000 && c <= 0x303F) return false;  // CJK punctuation
    if (c >= 0xFE30 && c <= 0xFE4F) return false;
    if (c >= 0xFF00 && c <= 0xFF20) return false;
    return c != 0xFFFD;
}

// A lowercase letter, for the words in capitals: ASCII, Latin-1, Latin Extended-A (its odd letters), Greek, Cyrillic.
bool isLower(char32_t c) {
    if (c < 0x80) return c >= 'a' && c <= 'z';
    if (c >= 0xDF && c <= 0xFF) return c != 0xF7;
    if (c >= 0x100 && c <= 0x17F) return (c & 1) != 0;
    if (c >= 0x3AC && c <= 0x3CE) return true;
    if (c >= 0x430 && c <= 0x45F) return true;
    return false;
}

bool isApostrophe(char32_t c) { return c == '\'' || c == 0x2019; }

// The parts of a text never checked: [%…] commands, web addresses (in angle brackets or bare), e-mail addresses.
std::vector<std::pair<std::size_t, std::size_t>> masked(std::string_view text) {
    std::vector<std::pair<std::size_t, std::size_t>> out;
    for (std::size_t at = text.find("[%"); at != std::string_view::npos; at = text.find("[%", at + 2)) {
        const auto end = text.find(']', at);
        out.emplace_back(at, end == std::string_view::npos ? text.size() : end + 1);
    }
    for (const auto& link : study::webLinks(text)) out.emplace_back(link.begin, link.end);
    // A run without spaces that holds "://", "www." or '@'.
    std::size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && (text[i] == ' ' || text[i] == '\n' || text[i] == '\t')) ++i;
        std::size_t j = i;
        while (j < text.size() && text[j] != ' ' && text[j] != '\n' && text[j] != '\t') ++j;
        const auto chunk = text.substr(i, j - i);
        if (chunk.find("://") != std::string_view::npos || chunk.rfind("www.", 0) == 0 ||
            chunk.find('@') != std::string_view::npos)
            out.emplace_back(i, j);
        i = j;
    }
    return out;
}

std::string folded(std::string_view s) { return study::foldText(s); }

#ifdef _WIN32
// A path hunspell's narrow fopen reads on Windows: the short name when the path is not plain ASCII.
std::string openablePath(const std::filesystem::path& p) {
    const std::wstring wide = p.wstring();
    const DWORD n           = GetShortPathNameW(wide.c_str(), nullptr, 0);
    if (n > 0) {
        std::wstring s(n, L'\0');
        const DWORD m = GetShortPathNameW(wide.c_str(), s.data(), n);
        if (m > 0 && m < n) {
            s.resize(m);
            if (std::all_of(s.begin(), s.end(), [](wchar_t c) { return c < 0x80; }))
                return std::string(s.begin(), s.end());
        }
    }
    return p.string();
}
#else
std::string openablePath(const std::filesystem::path& p) { return p.string(); }
#endif

std::string straightApostrophes(std::string_view word) {
    std::string out(word);
    for (auto at = out.find("\xE2\x80\x99"); at != std::string::npos; at = out.find("\xE2\x80\x99", at))
        out.replace(at, 3, "'");
    return out;
}

}  // namespace

std::vector<Word> wordsToCheck(std::string_view text, const std::vector<std::string>& skip) {
    const auto hidden = masked(text);
    std::vector<std::string> skip_folded;
    skip_folded.reserve(skip.size());
    for (const auto& s : skip) skip_folded.push_back(folded(s));
    std::vector<Word> out;
    std::size_t i = 0;
    while (i < text.size()) {
        auto [c, n] = decode(text, i);
        if (!isLetter(c) && !isDigit(c)) {
            i += n;
            continue;
        }
        // A run of letters and figures, an apostrophe or a hyphen inside it.
        const std::size_t begin = i;
        bool digit = false, lower = false;
        int letters = 0;
        while (i < text.size()) {
            std::tie(c, n) = decode(text, i);
            if (isLetter(c) || isDigit(c)) {
                digit = digit || isDigit(c);
                lower = lower || isLower(c);
                letters += isLetter(c) ? 1 : 0;
                i += n;
                continue;
            }
            if ((isApostrophe(c) || c == '-') && i + n < text.size()) {
                const auto next = decode(text, i + n).first;
                if (isLetter(next) || isDigit(next)) {
                    i += n;
                    continue;
                }
            }
            break;
        }
        const Word w{begin, i};
        const auto word = text.substr(begin, i - begin);
        if (digit || letters < 2 || !lower) continue;  // moves, squares, numbers; one letter; capitals
        if (std::any_of(hidden.begin(), hidden.end(),
                        [&](const auto& h) { return w.begin < h.second && w.end > h.first; }))
            continue;
        if (word == "O-O" || word == "O-O-O") continue;
        if (!skip_folded.empty() &&
            std::find(skip_folded.begin(), skip_folded.end(), folded(word)) != skip_folded.end())
            continue;
        out.push_back(w);
    }
    return out;
}

std::vector<std::string> nameWords(std::string_view names) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < names.size()) {
        auto [c, n] = decode(names, i);
        if (!isLetter(c)) {
            i += n;
            continue;
        }
        const std::size_t begin = i;
        while (i < names.size()) {
            std::tie(c, n) = decode(names, i);
            if (!isLetter(c) && !isApostrophe(c)) break;
            i += n;
        }
        if (i - begin >= 2) out.emplace_back(names.substr(begin, i - begin));
    }
    return out;
}

std::span<const DictionaryInfo> dictionaries() { return DICTIONARIES; }

const DictionaryInfo* dictionaryFor(std::string_view lang) {
    const auto base = lang.substr(0, lang.find('-'));
    for (const auto& d : DICTIONARIES)
        if (d.lang.size() == base.size() && std::equal(base.begin(), base.end(), d.lang.begin(), [](char a, char b) {
                return std::tolower(static_cast<unsigned char>(a)) == static_cast<unsigned char>(b);
            }))
            return &d;
    return nullptr;
}

std::filesystem::path dictionaryFolder(const std::filesystem::path& profile, std::string_view lang) {
    return profile / "dictionaries" / std::string(lang);
}
std::filesystem::path affFile(const std::filesystem::path& profile, std::string_view lang) {
    return dictionaryFolder(profile, lang) / "index.aff";
}
std::filesystem::path dicFile(const std::filesystem::path& profile, std::string_view lang) {
    return dictionaryFolder(profile, lang) / "index.dic";
}
std::filesystem::path personalFile(const std::filesystem::path& profile, std::string_view lang) {
    return dictionaryFolder(profile, lang) / "personal.txt";
}

bool installed(const std::filesystem::path& profile, const DictionaryInfo& info) {
    std::error_code ec;
    const auto aff = std::filesystem::file_size(affFile(profile, info.lang), ec);
    if (ec || aff != info.aff.size) return false;
    const auto dic = std::filesystem::file_size(dicFile(profile, info.lang), ec);
    return !ec && dic == info.dic.size;
}

std::vector<std::string> readPersonalWords(const std::filesystem::path& file) {
    std::vector<std::string> out;
    std::ifstream in(file, std::ios::binary);
    for (std::string line; std::getline(in, line);) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (!line.empty()) out.push_back(std::move(line));
    }
    return out;
}

bool addPersonalWord(const std::filesystem::path& file, std::string_view word) {
    if (word.empty() || word.find('\n') != std::string_view::npos) return false;
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    std::ofstream out(file, std::ios::binary | std::ios::app);
    out << word << '\n';
    return static_cast<bool>(out);
}

Dictionary::Dictionary(std::unique_ptr<Hunspell> h) : h_(std::move(h)) {}
Dictionary::~Dictionary() = default;

std::unique_ptr<Dictionary> Dictionary::load(const std::filesystem::path& aff, const std::filesystem::path& dic) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(aff, ec) || !std::filesystem::is_regular_file(dic, ec)) return nullptr;
    auto h = std::make_unique<Hunspell>(openablePath(aff).c_str(), openablePath(dic).c_str());
    return std::unique_ptr<Dictionary>(new Dictionary(std::move(h)));
}

bool Dictionary::correct(std::string_view word) { return h_->spell(straightApostrophes(word)); }

std::vector<std::string> Dictionary::suggest(std::string_view word, std::size_t at_most) {
    auto out = h_->suggest(straightApostrophes(word));
    if (out.size() > at_most) out.resize(at_most);
    return out;
}

void Dictionary::add(std::string_view word) { h_->add(straightApostrophes(word)); }

std::vector<Word> unknownWords(Dictionary& dictionary, std::string_view text, const std::vector<std::string>& skip,
                               const std::set<std::string>& ignored) {
    std::vector<Word> out;
    for (const auto& w : wordsToCheck(text, skip)) {
        const std::string word(text.substr(w.begin, w.end - w.begin));
        if (ignored.count(word) != 0) continue;
        if (!dictionary.correct(word)) out.push_back(w);
    }
    return out;
}

}  // namespace fcg::spelling
