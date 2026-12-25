#pragma once

// The state of the sheet of a problem's report (#228, view_report_problem.cpp), for the pages' switch to know whether
// it is shown.

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "app.hpp"
#include "renderer.hpp"
#include "window_marks.hpp"

namespace fcg {

struct App::ProblemSheet {
    std::string seen;  // what went wrong, when the program knows
    bool shown = false;
    publish::Image picture;  // the window at the click
    ImTextureID texture = ImTextureID_Invalid;
    WindowMarks marks;
    WindowMark::Tool tool = WindowMark::Tool::Arrow;
    std::optional<WindowMark> drawing;  // a gesture begun
    std::optional<WindowMark> typing;   // a word being typed at its place
    std::array<char, 120> word{};
    bool focus_word = false;
    bool joined = false, system = true, log = true;
    std::string system_text;
    std::vector<std::string> log_lines;
    bool read_log = false;  // the log's lines unfolded
    std::string said;
    ~ProblemSheet() {
        if (texture != ImTextureID_Invalid) render::destroyTexture(texture);
    }
};

}  // namespace fcg
