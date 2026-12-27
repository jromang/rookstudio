#include "user_names.hpp"

#include <algorithm>

#include <study/query.hpp>

namespace fcg {

std::vector<std::string> nameWords(std::string_view name) {
    const auto folded = study::foldText(name);
    std::vector<std::string> out;
    std::string word;
    for (const char c : folded) {
        const auto u = static_cast<unsigned char>(c);
        if ((u >= 'a' && u <= 'z') || (u >= '0' && u <= '9') || u >= 0x80) {
            word += c;
        } else if (!word.empty()) {
            out.push_back(std::move(word));
            word.clear();
        }
    }
    if (!word.empty()) out.push_back(std::move(word));
    return out;
}

bool isUserName(std::string_view player, const UserNames& names) {
    const auto have = nameWords(player);
    std::string folded;
    for (const auto& name : names) {
        if (name.account) {
            if (folded.empty()) folded = study::foldText(player);
            if (!folded.empty() && study::foldText(name.name) == folded) return true;
            continue;
        }
        const auto want = nameWords(name.name);
        if (want.empty() || have.empty()) continue;
        if (std::all_of(want.begin(), want.end(),
                        [&](const auto& w) { return std::find(have.begin(), have.end(), w) != have.end(); }))
            return true;
    }
    return false;
}

std::optional<chess::Color> userSide(std::string_view white, std::string_view black, const UserNames& names) {
    const bool w = isUserName(white, names), b = isUserName(black, names);
    if (w == b) return std::nullopt;
    return w ? chess::Color::WHITE : chess::Color::BLACK;
}

std::string namesSaid(const UserNames& names, std::string_view between) {
    std::string out;
    for (const auto& name : names) out += (out.empty() ? std::string() : std::string(between)) + name.name;
    return out;
}

std::string namesKey(const UserNames& names) {
    std::string out;
    for (const auto& name : names) out += (name.account ? "=" : "") + name.name + "\n";
    return out;
}

}  // namespace fcg
