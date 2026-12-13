#pragma once

// The rail folded away (#251, mockup M30): a strip with a small logo in its place, the page taking the width given
// back. Under the small logo, a dot when something runs that the rail's buttons show (the Board's dot, the
// Tournaments' badge), its tooltip saying what. Kept in settings.json ("rail_folded", Storage::railFolded()).

#include <string>
#include <vector>

#include "views.hpp"

namespace fcg::rail {

// What the rail's buttons show running: the Board's dot (its analysis running, or its engine loaded and waiting) and
// the Tournaments' badge (the games being played in every tournament).
struct Activity {
    bool analysing        = false;
    bool analyser_waiting = false;  // the analysis's engine loaded, not searching
    int games_playing     = 0;
};

// The dot: none, green as the Board's dot while something runs, grey as it is while only the analysis's engine waits.
enum class Dot { None, Running, Waiting };

// The dot of a rail of `pages` (the view shown): what its buttons would show, those it has only.
[[nodiscard]] Dot dot(const Activity& activity, const std::vector<views::PageId>& pages);
// What the dot's tooltip says, a line for each thing shown, as the buttons' tooltips say it; empty with no dot.
[[nodiscard]] std::vector<std::string> dotLines(const Activity& activity, const std::vector<views::PageId>& pages);

}  // namespace fcg::rail
