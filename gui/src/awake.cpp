#include "awake.hpp"

#include <utility>

#include <SDL3/SDL.h>

#include "i18n.hpp"

namespace fcg {

Awake::Awake()
    : Awake([](bool on) { on ? SDL_DisableScreenSaver() : SDL_EnableScreenSaver(); },
            [] { return TR("An analysis is running"); }) {}

Awake::Awake(std::function<void(bool)> set_display, std::function<std::string()> machine_why)
    : set_display_(std::move(set_display)), machine_why_(std::move(machine_why)) {}

Awake::~Awake() {
    if (display_) set_display_(false);
}

void Awake::follow(Wants wants) {
    if (wants.display != display_) {
        display_ = wants.display;
        set_display_(display_);
    }
    if (wants.machine && !machine_)
        machine_.emplace(machine_why_());
    else if (!wants.machine && machine_)
        machine_.reset();
}

}  // namespace fcg
