#include "comment_links.hpp"

#include <cctype>

namespace fcg::study {

namespace {

std::string quoted(const std::string& text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') out += '\\';
        if (c == ']' || c == '}') continue;  // would end the command or the comment
        out += c;
    }
    return out + "\"";
}

// The next field of a command: a quoted text or a bare word.
std::optional<std::string> field(std::string_view& rest) {
    while (!rest.empty() && rest.front() == ' ') rest.remove_prefix(1);
    if (rest.empty()) return std::nullopt;
    std::string out;
    if (rest.front() == '"') {
        rest.remove_prefix(1);
        while (!rest.empty() && rest.front() != '"') {
            if (rest.front() == '\\' && rest.size() > 1) rest.remove_prefix(1);
            out += rest.front();
            rest.remove_prefix(1);
        }
        if (rest.empty()) return std::nullopt;
        rest.remove_prefix(1);
        return out;
    }
    while (!rest.empty() && rest.front() != ' ') {
        out += rest.front();
        rest.remove_prefix(1);
    }
    return out;
}

}  // namespace

std::string gameLinkCommand(const GameLink& l) {
    return "[%rs game " + quoted(l.label) + " " + quoted(l.database) + " " + std::to_string(l.number) + " " +
           quoted(l.white) + " " + quoted(l.black) + " " + quoted(l.date) + " " + quoted(l.round) + " " +
           std::to_string(l.ply) + "]";
}

std::optional<GameLink> readGameLink(std::string_view command) {
    constexpr std::string_view head = "[%rs game ";
    if (command.substr(0, head.size()) != head || command.empty() || command.back() != ']') return std::nullopt;
    auto rest = command.substr(head.size(), command.size() - head.size() - 1);
    GameLink l;
    const auto label = field(rest), database = field(rest), number = field(rest), white = field(rest),
               black = field(rest), date = field(rest), round = field(rest), ply = field(rest);
    if (!ply) return std::nullopt;
    try {
        l.number = std::stoull(*number);
        l.ply    = std::stoi(*ply);
    } catch (...) {
        return std::nullopt;
    }
    l.label    = *label;
    l.database = *database;
    l.white    = *white;
    l.black    = *black;
    l.date     = *date;
    l.round    = *round;
    return l;
}

namespace {

// The commands that begin with `head` taken out of a text.
std::string takeCommands(std::string_view text, std::string_view head, std::vector<std::string>& links) {
    std::string out;
    for (std::size_t at = 0;;) {
        const auto start = text.find(head, at);
        if (start == std::string_view::npos) {
            out += text.substr(at);
            break;
        }
        // Its end: the first ] outside quotes.
        bool in_quotes  = false;
        std::size_t end = std::string_view::npos;
        for (std::size_t i = start + 1; i < text.size(); ++i) {
            if (text[i] == '\\' && in_quotes) {
                ++i;
                continue;
            }
            if (text[i] == '"') in_quotes = !in_quotes;
            if (text[i] == ']' && !in_quotes) {
                end = i;
                break;
            }
        }
        if (end == std::string_view::npos) {
            out += text.substr(at);
            break;
        }
        out += text.substr(at, start - at);
        links.emplace_back(text.substr(start, end - start + 1));
        at = end + 1;
    }
    // The spaces the commands leave, one.
    std::string tidy;
    for (const char c : out)
        if (!(c == ' ' && !tidy.empty() && tidy.back() == ' ')) tidy += c;
    while (!tidy.empty() && tidy.back() == ' ') tidy.pop_back();
    while (!tidy.empty() && tidy.front() == ' ') tidy.erase(0, 1);
    return tidy;
}

}  // namespace

std::string takeGameLinks(std::string_view text, std::vector<std::string>& links) {
    return takeCommands(text, "[%rs game ", links);
}

std::string pictureCommand(const CommentPicture& p) {
    return "[%rs picture " + quoted(p.file) + " " + quoted(p.caption) + "]";
}

std::optional<CommentPicture> readPicture(std::string_view command) {
    constexpr std::string_view head = "[%rs picture ";
    if (command.substr(0, head.size()) != head || command.back() != ']') return std::nullopt;
    auto rest          = command.substr(head.size(), command.size() - head.size() - 1);
    const auto file    = field(rest);
    const auto caption = field(rest);
    if (!file || file->empty()) return std::nullopt;
    // In the folder: neither absolute nor going up.
    if (file->front() == '/' || file->front() == '\\' || file->find("..") != std::string::npos ||
        file->find(':') != std::string::npos)
        return std::nullopt;
    return CommentPicture{*file, caption.value_or(std::string())};
}

std::string takePictures(std::string_view text, std::vector<std::string>& commands) {
    return takeCommands(text, "[%rs picture ", commands);
}

std::vector<CommentPicture> picturesOf(const std::vector<std::string>& commands) {
    std::vector<CommentPicture> out;
    for (const auto& c : commands)
        if (auto p = readPicture(c)) out.push_back(std::move(*p));
    return out;
}

std::vector<WebLink> webLinks(std::string_view text) {
    std::vector<WebLink> out;
    for (std::size_t at = 0; (at = text.find('<', at)) != std::string_view::npos;) {
        const auto close = text.find('>', at);
        if (close == std::string_view::npos) break;
        const auto inside = text.substr(at + 1, close - at - 1);
        if ((inside.substr(0, 8) == "https://" || inside.substr(0, 7) == "http://") &&
            inside.find(' ') == std::string_view::npos)
            out.push_back({at, close + 1, std::string(inside)});
        at = close + 1;
    }
    return out;
}

std::string linkHost(std::string_view url) {
    const auto scheme = url.find("://");
    if (scheme != std::string_view::npos) url.remove_prefix(scheme + 3);
    url = url.substr(0, url.find_first_of("/?#"));
    if (url.substr(0, 4) == "www.") url.remove_prefix(4);
    return std::string(url);
}

}  // namespace fcg::study
