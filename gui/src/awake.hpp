#pragma once

// What must not sleep while RookStudio works (#245), followed once a frame. The screen saver and the display's sleep
// work as with any other program (main.cpp), and a tournament keeps the machine awake itself (keep_awake.hpp); beyond
// that:
// - the display, while something is watched or played without the mouse or the keyboard: a video or a lesson playing,
//   a lesson recorded, a live game (Lichess, an engine, an electronic board);
// - the machine, while the engines work through the night: the analysis projects, the queues of games, the searches
//   of novelties.
// Each is asked of the system only while it goes on. Without ImGui.

#include <functional>
#include <optional>
#include <string>

#include "keep_awake.hpp"

namespace fcg {

class Awake {
   public:
    struct Wants {
        bool display = false;
        bool machine = false;
    };

    // Through SDL's screen saver calls; the system shows the machine kept awake as "An analysis is running".
    Awake();
    // `set_display(true)` keeps the display awake, `set_display(false)` lets it sleep again; `machine_why` says what
    // the system shows of the machine kept awake, when it is asked (the tests).
    Awake(std::function<void(bool)> set_display, std::function<std::string()> machine_why);
    ~Awake();
    Awake(const Awake&)            = delete;
    Awake& operator=(const Awake&) = delete;

    // Once a frame: what is wanted now; the system asked or let go of when it changed.
    void follow(Wants wants);

    [[nodiscard]] bool display() const noexcept { return display_; }
    [[nodiscard]] bool machine() const noexcept { return machine_.has_value(); }

   private:
    std::function<void(bool)> set_display_;
    std::function<std::string()> machine_why_;
    bool display_ = false;
    std::optional<KeepAwake> machine_;
};

}  // namespace fcg
