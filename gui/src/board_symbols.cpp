#include "board_symbols.hpp"

#include <array>

#include <study/nags.hpp>

#include "i18n.hpp"
#include "key_bindings.hpp"

namespace fcg {

std::span<const BarSymbol> barSymbols() {
    static const std::array<BarSymbol, 28> symbols{{
        {1, 0, N_("Good move")},
        {2, 0, N_("Mistake")},
        {3, 0, N_("Brilliant move")},
        {4, 0, N_("Blunder")},
        {5, 0, N_("Interesting move")},
        {6, 0, N_("Dubious move")},
        {7, 0, N_("Only move")},
        {146, 0, N_("Novelty")},
        {10, 1, N_("Equal position")},
        {13, 1, N_("Unclear position")},
        {44, 1, N_("With compensation"), N_("White has compensation for the material"),
         N_("Black has compensation for the material")},
        {14, 1, N_("White is slightly better")},
        {16, 1, N_("White is better")},
        {18, 1, N_("White is winning")},
        {15, 1, N_("Black is slightly better")},
        {17, 1, N_("Black is better")},
        {19, 1, N_("Black is winning")},
        {36, 2, N_("With the initiative"), N_("White has the initiative"), N_("Black has the initiative")},
        {40, 2, N_("With the attack"), N_("White has the attack"), N_("Black has the attack")},
        {132, 2, N_("With counterplay"), N_("White has counterplay"), N_("Black has counterplay")},
        {26, 2, N_("More space"), N_("White has more space"), N_("Black has more space")},
        {32, 2, N_("Ahead in development"), N_("White is ahead in development"), N_("Black is ahead in development")},
        {22, 2, N_("Zugzwang"), N_("White is in zugzwang"), N_("Black is in zugzwang"), true},
        {138, 2, N_("Time trouble"), N_("White is short of time"), N_("Black is short of time")},
        {140, 2, N_("With the idea")},
        {141, 2, N_("Aimed against")},
        {142, 2, N_("Better is")},
        {143, 2, N_("Worse is")},
    }};
    return symbols;
}

std::string nagName(uint8_t nag) {
    if (nag == study::DIAGRAM_NAG) {  // #183
        const auto key = keys::name("diagram");
        return key.empty() ? std::string(TR("A diagram after the move")) : trf("A diagram after the move · {}", key);
    }
    for (const auto& s : barSymbols()) {
        if (s.nag == nag) return s.white ? TR(s.white) : TR(s.name);
        if (s.white && s.nag + 1 == nag) return TR(s.black);
    }
    return trf("Symbol ${}", nag);
}

}  // namespace fcg
