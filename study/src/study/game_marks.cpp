#include "game_marks.hpp"

#include <algorithm>
#include <cstdlib>

#include "store.hpp"

namespace fcg::study {

uint16_t marksOfText(std::string_view words) {
    uint16_t marks = 0;
    std::size_t at = 0;
    while (at < words.size()) {
        while (at < words.size() && (words[at] == ' ' || words[at] == ',' || words[at] == ';')) ++at;
        auto end = at;
        while (end < words.size() && words[end] != ' ' && words[end] != ',' && words[end] != ';') ++end;
        const auto word = words.substr(at, end - at);
        for (std::size_t i = 0; i < MARK_COUNT; ++i)
            if (word == MARK_WORDS[i]) marks |= static_cast<uint16_t>(1u << i);
        at = end;
    }
    return marks;
}

std::string marksText(uint16_t marks) {
    std::string out;
    for (std::size_t i = 0; i < MARK_COUNT; ++i) {
        if (!(marks & (1u << i))) continue;
        if (!out.empty()) out += ' ';
        out += MARK_WORDS[i];
    }
    return out;
}

uint16_t marksOfMedals(uint32_t medals) {
    uint16_t marks = 0;
    if (medals & 0x0001) marks |= MARK_BEST;
    if (medals & 0x0002) marks |= MARK_DECISIVE;
    if (medals & 0x0004) marks |= MARK_MODEL;
    if (medals & 0x0008) marks |= MARK_NOVELTY;
    if (medals & (0x0010 | 0x0020 | 0x0200 | 0x0800 | 0x4000)) marks |= MARK_STRATEGY;
    if (medals & (0x0040 | 0x0080 | 0x0100 | 0x2000)) marks |= MARK_TACTICS;
    if (medals & 0x1000) marks |= MARK_ENDGAME;
    if (medals & 0x8000) marks |= MARK_FLAG;
    return marks;
}

uint16_t gameMarks(const std::vector<std::pair<std::string, std::string>>& tags) {
    uint16_t marks = 0;
    for (const auto& [k, v] : tags) {
        if (k == "Marks") marks |= marksOfText(v);
        if (k == "Medals") marks |= marksOfMedals(static_cast<uint32_t>(std::strtoul(v.c_str(), nullptr, 10)));
    }
    return marks;
}

uint16_t gameMarks(const Snapshot& snapshot, uint64_t id) {
    uint16_t marks = marksOfText(snapshot.tag(id, "Marks"));
    if (const auto medals = snapshot.tag(id, "Medals"); !medals.empty())
        marks |= marksOfMedals(static_cast<uint32_t>(std::strtoul(medals.c_str(), nullptr, 10)));
    return marks;
}

bool setGameMarks(ImportedGame& game, uint16_t marks) {
    if (gameMarks(game.tags) == marks &&
        std::none_of(game.tags.begin(), game.tags.end(), [](const auto& t) { return t.first == "Medals"; }))
        return false;
    auto& tags      = game.tags;
    const auto text = marksText(marks);
    std::erase_if(tags, [](const auto& t) { return t.first == "Medals"; });
    const auto it = std::find_if(tags.begin(), tags.end(), [](const auto& t) { return t.first == "Marks"; });
    if (text.empty()) {
        if (it != tags.end()) tags.erase(it);
    } else if (it != tags.end()) {
        it->second = text;
    } else {
        tags.emplace_back("Marks", text);
    }
    syncTextTags(game);
    return true;
}

}  // namespace fcg::study
