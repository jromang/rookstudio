#pragma once

// The marks drawn on a picture of the window for a problem's report (#228, mockup M34, board 7): an arrow, a circle, a
// word, a part covered by a plain rectangle (what is under it is no longer in the picture), a part kept. Their places
// are in the picture's pixels.

#include <optional>
#include <string>
#include <vector>

#include "publish_draw.hpp"

namespace fcg {

struct WindowMark {
    enum class Tool { Arrow, Circle, Word, Hide, Crop };
    Tool tool = Tool::Arrow;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    std::string text;
    bool operator==(const WindowMark&) const = default;
};

// The marks with what was undone, to put back.
class WindowMarks {
   public:
    void add(WindowMark mark);
    bool undo();
    bool redo();
    void clear();
    [[nodiscard]] const std::vector<WindowMark>& all() const noexcept { return marks_; }

   private:
    std::vector<WindowMark> marks_, undone_;
};

inline constexpr publish::Rgba MARK_RED{209, 59, 46, 255};
// The point of an arrow, its two sides behind it: its head's three corners.
[[nodiscard]] std::vector<std::array<float, 2>> arrowHead(const WindowMark& arrow, float size);
[[nodiscard]] float markWidth(int picture_width);  // of the lines: the same on a small and a dense screen

// The picture as it leaves: the marks drawn in it, the hidden parts gone, cut to the last part kept.
[[nodiscard]] publish::Image markedPicture(const publish::Image& picture, const std::vector<WindowMark>& marks);

}  // namespace fcg
