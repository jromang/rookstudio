#pragma once

// The themes of the games (#162, mockup M32, Main) as the window says them: their names, their groups, and each one's
// rule in one sentence (at the cursor, in the Themes tab, and in the guide's section).

#include <string>
#include <vector>

#include <study/themes.hpp>

namespace fcg {

[[nodiscard]] const char* themeName(study::Theme theme);
[[nodiscard]] const char* themeGroupName(study::ThemeGroup group);
// What the program looks at: its rule, the numbers of study::theme_rule in it.
[[nodiscard]] const char* themeRule(study::Theme theme);
// The names of a game's first themes, joined: "Gambit · Fianchetto".
[[nodiscard]] std::string themeNames(const std::vector<study::Theme>& themes);

}  // namespace fcg
