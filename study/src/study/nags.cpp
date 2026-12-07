#include "nags.hpp"

#include <array>
#include <utility>

namespace fcg::study {

std::string_view nagSign(uint8_t nag) noexcept {
    switch (nag) {
        case 1:
            return "!";
        case 2:
            return "?";
        case 3:
            return "!!";
        case 4:
            return "??";
        case 5:
            return "!?";
        case 6:
            return "?!";
        case 7:
        case 8:
            return "□";
        case 10:
        case 11:
        case 12:
            return "=";
        case 13:
            return "∞";
        case 14:
            return "⩲";
        case 15:
            return "⩱";
        case 16:
            return "±";
        case 17:
            return "∓";
        case 18:
        case 20:
            return "+−";
        case 19:
        case 21:
            return "−+";
        case 22:
        case 23:
            return "⨀";
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
            return "○";
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
        case 35:
            return "⟳";
        case 36:
        case 37:
        case 38:
        case 39:
            return "↑";
        case 40:
        case 41:
            return "→";
        case 44:
        case 45:
        case 46:
        case 47:
            return "≅";
        case 130:
        case 131:
        case 132:
        case 133:
        case 134:
        case 135:
            return "⇆";
        case 136:
        case 137:
        case 138:
        case 139:
            return "⨁";
        case 140:
            return "∆";
        case 141:
            return "∇";
        case 142:
            return "⌓";
        case 143:
            return "≤";
        case 144:
            return "=";
        case 145:
            return "RR";
        case 146:
            return "N";
        case 147:
            return "×";
        case 148:
            return "⊥";
        case 149:
            return "⟷";
        case 150:
            return "⇗";
        default:
            return {};
    }
}

std::optional<uint8_t> nagOtherSide(uint8_t nag) noexcept {
    // The pairs of the standard, White's first: from $22 (zugzwang) to $135 (counterplay), $136 to $139 (time
    // trouble), $151 and $152 (the bishop pair).
    const bool paired = (nag >= 22 && nag <= 139) || nag == 151 || nag == 152;
    if (!paired) return std::nullopt;
    return static_cast<uint8_t>(nag % 2 == 0 ? nag + 1 : nag - 1);
}

NagTyped nagTyped(std::string_view signs) noexcept {
    static constexpr std::array<std::pair<std::string_view, uint8_t>, 17> codes{{
        {"!", 1},
        {"?", 2},
        {"!!", 3},
        {"??", 4},
        {"!?", 5},
        {"?!", 6},
        {"=", 10},
        {"~", 13},
        {"+=", 14},
        {"=+", 15},
        {"+/-", 16},
        {"-/+", 17},
        {"+-", 18},
        {"-+", 19},
        {"±", 16},
        {"∓", 17},
        {"∞", 13},
    }};
    NagTyped out;
    for (const auto& [code, nag] : codes) {
        if (code == signs)
            out.nag = nag;
        else if (code.size() > signs.size() && code.substr(0, signs.size()) == signs)
            out.prefix = true;
    }
    return out;
}

bool nagSignChar(char32_t c) noexcept {
    return c == U'!' || c == U'?' || c == U'=' || c == U'+' || c == U'-' || c == U'/' || c == U'~' || c == U'±' ||
           c == U'∓' || c == U'∞';
}

}  // namespace fcg::study
