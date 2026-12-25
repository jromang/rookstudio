#pragma once

#include "publish_draw.hpp"

namespace fcg {

// A picture put in the system's clipboard: its PNG, and a BMP for the programs of Windows that want one, kept until
// another program takes its place. False when the system refuses it (SDL_GetError()).
bool copyImage(const publish::Image& image);

}  // namespace fcg
