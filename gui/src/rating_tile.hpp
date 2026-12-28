#pragma once

// A speed's rating on the Home page, Lichess's card and chess.com's alike (#46, #237): its name and games, the rating
// large, its curve over the last six months, what it did lately.

#include <cstdint>

#include <imgui.h>

#include "lichess_profile.hpp"

namespace fcg {

// Drawn `size` large; true when clicked (its figures are wanted). `name`: the speed's in the interface's language;
// `today`: days since 1970-01-01.
bool drawRatingTile(const lichess::SpeedRating& speed, const char* name, int64_t today, ImVec2 size, bool chosen);

}  // namespace fcg
