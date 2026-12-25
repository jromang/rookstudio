#include "window_marks.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace fcg {

void WindowMarks::add(WindowMark mark) {
    marks_.push_back(std::move(mark));
    undone_.clear();
}

bool WindowMarks::undo() {
    if (marks_.empty()) return false;
    undone_.push_back(std::move(marks_.back()));
    marks_.pop_back();
    return true;
}

bool WindowMarks::redo() {
    if (undone_.empty()) return false;
    marks_.push_back(std::move(undone_.back()));
    undone_.pop_back();
    return true;
}

void WindowMarks::clear() {
    marks_.clear();
    undone_.clear();
}

float markWidth(int picture_width) { return std::max(3.0f, static_cast<float>(picture_width) / 380.0f); }

std::vector<std::array<float, 2>> arrowHead(const WindowMark& m, float size) {
    const float dx = m.x1 - m.x0, dy = m.y1 - m.y0;
    const float length = std::max(1.0f, std::hypot(dx, dy));
    const float ux = dx / length, uy = dy / length;
    const float bx = m.x1 - ux * size, by = m.y1 - uy * size, half = size * 0.5f;
    return {{m.x1, m.y1}, {bx - uy * half, by + ux * half}, {bx + uy * half, by - ux * half}};
}

publish::Image markedPicture(const publish::Image& picture, const std::vector<WindowMark>& marks) {
    using Tool         = WindowMark::Tool;
    publish::Image out = picture;
    if (out.rgba.empty()) return out;
    // The window's pixels are opaque, whatever the driver left in their last byte.
    for (std::size_t i = 3; i < out.rgba.size(); i += 4) out.rgba[i] = 255;
    const auto box = [&](const WindowMark& m) {
        const auto at = [](float v, int most) { return std::clamp(static_cast<int>(std::lround(v)), 0, most); };
        return std::array<int, 4>{at(std::min(m.x0, m.x1), out.width), at(std::min(m.y0, m.y1), out.height),
                                  at(std::max(m.x0, m.x1), out.width), at(std::max(m.y0, m.y1), out.height)};
    };
    for (const auto& m : marks) {
        if (m.tool != Tool::Hide) continue;
        const auto [x0, y0, x1, y1] = box(m);
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) {
                auto* p = &out.rgba[(static_cast<std::size_t>(y) * out.width + static_cast<std::size_t>(x)) * 4];
                p[0] = p[1] = p[2] = 40;
            }
    }
    publish::Drawing d;
    d.width           = static_cast<float>(out.width);
    d.height          = static_cast<float>(out.height);
    const float thick = markWidth(out.width);
    const float em    = thick * 6.5f;
    for (const auto& m : marks) {
        if (m.tool == Tool::Arrow) {
            const auto head = arrowHead(m, thick * 6);
            const float dx = m.x1 - m.x0, dy = m.y1 - m.y0, n = std::max(1.0f, std::hypot(dx, dy));
            const float ex = (head[1][0] + head[2][0]) / 2, ey = (head[1][1] + head[2][1]) / 2;
            const float px = -dy / n * thick / 2, py = dx / n * thick / 2;
            if (n > thick * 6)
                d.polygon({{m.x0 + px, m.y0 + py}, {ex + px, ey + py}, {ex - px, ey - py}, {m.x0 - px, m.y0 - py}},
                          MARK_RED);
            d.polygon(head, MARK_RED);
        } else if (m.tool == Tool::Circle) {
            // A ring of facets, short enough to look round.
            const float cx = (m.x0 + m.x1) / 2, cy = (m.y0 + m.y1) / 2;
            const float rx = std::abs(m.x1 - m.x0) / 2, ry = std::abs(m.y1 - m.y0) / 2;
            constexpr int FACETS = 72;
            const auto point     = [&](int i, float grow) {
                const auto a = static_cast<float>(i) * 2 * std::numbers::pi_v<float> / FACETS;
                return std::array<float, 2>{cx + (rx + grow) * std::cos(a), cy + (ry + grow) * std::sin(a)};
            };
            for (int i = 0; i < FACETS; ++i)
                d.polygon(
                    {point(i, thick / 2), point(i + 1, thick / 2), point(i + 1, -thick / 2), point(i, -thick / 2)},
                    MARK_RED);
        } else if (m.tool == Tool::Word && !m.text.empty()) {
            const float w = publish::textWidth(m.text, publish::FontId::SemiBold, em);
            d.rect(m.x0 - em * 0.3f, m.y0 - em * 0.15f, w + em * 0.6f, em * 1.45f, {255, 255, 255, 235});
            d.text(m.text, publish::FontId::SemiBold, em, m.x0, m.y0 + em, MARK_RED);
        }
    }
    if (!d.shapes.empty()) out.blend(publish::rasterize(d, 1));
    // The last part kept.
    for (auto it = marks.rbegin(); it != marks.rend(); ++it) {
        if (it->tool != Tool::Crop) continue;
        const auto [x0, y0, x1, y1] = box(*it);
        if (x1 - x0 < 8 || y1 - y0 < 8) break;
        publish::Image cut;
        cut.width  = x1 - x0;
        cut.height = y1 - y0;
        cut.rgba.reserve(static_cast<std::size_t>(cut.width) * cut.height * 4);
        for (int y = y0; y < y1; ++y) {
            const auto from = out.rgba.begin() + (static_cast<std::ptrdiff_t>(y) * out.width + x0) * 4;
            cut.rgba.insert(cut.rgba.end(), from, from + static_cast<std::ptrdiff_t>(cut.width) * 4);
        }
        return cut;
    }
    return out;
}

}  // namespace fcg
