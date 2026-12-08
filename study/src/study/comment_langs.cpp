#include "comment_langs.hpp"

namespace fcg::study {

namespace {

bool letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool digit(char c) { return c >= '0' && c <= '9'; }
char lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

// The language's part of a code: "pt" of "pt-br".
std::string_view primary(std::string_view code) {
    const auto cut = code.find_first_of("-_");
    return code.substr(0, cut);
}

void join(std::string& to, const std::string& text) {
    if (text.empty()) return;
    if (!to.empty()) to += ' ';
    to += text;
}

// Runs of spaces as one, none at either end.
std::string tidy(std::string_view text) {
    std::string out;
    bool space = false;
    for (const char c : text) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            space = !out.empty();
            continue;
        }
        if (space) out += ' ';
        space = false;
        out += c;
    }
    return out;
}

}  // namespace

std::string& untaggedOf(MoveNotes& notes, CommentPlace place) {
    return place == CommentPlace::Before ? notes.before : place == CommentPlace::After ? notes.after : notes.assistant;
}

const std::string& untaggedOf(const MoveNotes& notes, CommentPlace place) {
    return place == CommentPlace::Before ? notes.before : place == CommentPlace::After ? notes.after : notes.assistant;
}

LangTexts& langsOf(MoveNotes& notes, CommentPlace place) {
    return place == CommentPlace::Before  ? notes.before_langs
           : place == CommentPlace::After ? notes.after_langs
                                          : notes.assistant_langs;
}

const LangTexts& langsOf(const MoveNotes& notes, CommentPlace place) {
    return place == CommentPlace::Before  ? notes.before_langs
           : place == CommentPlace::After ? notes.after_langs
                                          : notes.assistant_langs;
}

std::optional<std::string> languageCode(std::string_view text) {
    std::size_t i = 0;
    while (i < text.size() && letter(text[i])) ++i;
    if (i < 2 || i > 3) return std::nullopt;
    if (i < text.size()) {
        if (text[i] != '-') return std::nullopt;
        const auto region = text.substr(i + 1);
        if (region.size() < 2 || region.size() > 8) return std::nullopt;
        for (const char c : region)
            if (!letter(c) && !digit(c)) return std::nullopt;
    }
    return std::string(text);
}

bool sameLanguage(std::string_view a, std::string_view b) {
    const auto x = primary(a), y = primary(b);
    if (x.empty() || x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i)
        if (lower(x[i]) != lower(y[i])) return false;
    return true;
}

std::string langMark(std::string_view code) { return "[%lang " + std::string(code) + "]"; }

int shownLanguage(const LangTexts& langs, std::string_view reader, std::string_view chosen) {
    if (langs.empty()) return -1;
    const auto find = [&](auto&& match) {
        for (std::size_t i = 0; i < langs.size(); ++i)
            if (match(langs[i].lang)) return static_cast<int>(i);
        return -1;
    };
    if (!chosen.empty())
        if (const int i = find([&](const std::string& l) { return l == chosen; }); i >= 0) return i;
    if (!reader.empty())
        if (const int i = find([&](const std::string& l) { return sameLanguage(l, reader); }); i >= 0) return i;
    if (const int i = find([](const std::string& l) { return sameLanguage(l, "en"); }); i >= 0) return i;
    return 0;
}

std::string shownText(const std::string& untagged, const LangTexts& langs, std::string_view reader,
                      std::string_view chosen) {
    std::string out = untagged;
    if (const int i = shownLanguage(langs, reader, chosen); i >= 0) join(out, langs[static_cast<std::size_t>(i)].text);
    return out;
}

std::string allText(const std::string& untagged, const LangTexts& langs) {
    std::string out = untagged;
    for (const auto& l : langs) join(out, l.text);
    return out;
}

bool hasText(const std::string& untagged, const LangTexts& langs) {
    if (!untagged.empty()) return true;
    for (const auto& l : langs)
        if (!l.text.empty()) return true;
    return false;
}

void addLangText(LangTexts& langs, std::string_view lang, const std::string& text) {
    if (text.empty()) return;
    for (auto& l : langs)
        if (l.lang == lang) {
            join(l.text, text);
            return;
        }
    langs.push_back({std::string(lang), text});
}

std::optional<std::string> takeLangMark(std::string& text) {
    for (auto open = text.find("[%lang"); open != std::string::npos; open = text.find("[%lang", open + 1)) {
        const auto close = text.find(']', open);
        if (close == std::string::npos) return std::nullopt;
        // "[%lang fr]": a space after the name, then the code alone.
        const char after = text[open + 6];
        if (after != ' ' && after != '\t' && after != '\n' && after != '\r') continue;
        if (auto code = languageCode(tidy(std::string_view(text).substr(open + 6, close - open - 6)))) {
            text = tidy(text.substr(0, open) + " " + text.substr(close + 1));
            return code;
        }
    }
    return std::nullopt;
}

void addReadComment(std::string& untagged, LangTexts& langs, std::string text) {
    if (const auto code = takeLangMark(text))
        addLangText(langs, *code, text);
    else
        join(untagged, text);
}

bool hasLanguages(const GameTree& tree) {
    if (!tree.main.pre_langs.empty()) return true;
    const auto any = [](const std::vector<ReplayMove>& moves) {
        for (const auto& m : moves)
            if (!m.notes.before_langs.empty() || !m.notes.after_langs.empty() || !m.notes.assistant_langs.empty())
                return true;
        return false;
    };
    if (any(tree.main.moves)) return true;
    for (const auto& v : tree.variations)
        if (any(v.moves)) return true;
    return false;
}

}  // namespace fcg::study
