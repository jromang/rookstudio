#include "rating_tile.hpp"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include "i18n.hpp"
#include "ui.hpp"

namespace fcg {

namespace {
float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }
}  // namespace

bool drawRatingTile(const lichess::SpeedRating& s, const char* name, int64_t today, ImVec2 size, bool chosen) {
    ImDrawList* dl     = ImGui::GetWindowDrawList();
    const ImVec2 at    = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton("##speed", size);
    const bool hovered = ImGui::IsItemHovered();
    const float w = size.x, h = size.y;
    dl->AddRectFilled(at, ImVec2(at.x + w, at.y + h), chosen ? ui::SELECT : ui::CARD_BG, px(8));
    dl->AddRect(at, ImVec2(at.x + w, at.y + h), chosen ? ui::ACCENT : ui::CARD_BD, px(8), 0, chosen ? px(2) : px(1));
    const float pad = px(10);
    dl->AddText(ImVec2(at.x + pad, at.y + px(6)), ui::MUTED, name);
    const auto games   = trn("{} game", "{} games", static_cast<uint64_t>(s.games), ui::exactCount(s.games));
    const ImVec2 gsize = ImGui::CalcTextSize(games.c_str());
    // Left out when the two do not fit one beside the other.
    if (ImGui::CalcTextSize(name).x + gsize.x + pad * 3 <= w)
        dl->AddText(ImVec2(at.x + w - pad - gsize.x, at.y + px(6)), ui::MUTED, games.c_str());
    // The rating, large; "?" while Lichess is not sure of it.
    const auto rating =
        s.games == 0 ? std::string("—") : std::to_string(s.rating) + (s.provisional ? std::string("?") : std::string());
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.45f);
    dl->AddText(ImVec2(at.x + pad, at.y + px(24)), ImGui::GetColorU32(ImGuiCol_Text), rating.c_str());
    ImGui::PopFont();
    // Its curve, the last six months.
    std::vector<lichess::RatingPoint> curve;
    for (const auto& point : s.history)
        if (point.day >= today - 183) curve.push_back(point);
    const auto progress = lichess::progressOf(s, today);
    if (curve.size() >= 2) {
        int lo = curve.front().rating, hi = lo;
        for (const auto& point : curve) lo = std::min(lo, point.rating), hi = std::max(hi, point.rating);
        const float x0 = at.x + pad, x1 = at.x + w - pad, y0 = at.y + px(56), y1 = at.y + px(80);
        const float span = static_cast<float>(std::max(1, hi - lo));
        const auto first = static_cast<float>(curve.front().day);
        const float days = std::max(1.0f, static_cast<float>(curve.back().day) - first);
        std::vector<ImVec2> line;
        for (const auto& point : curve)
            line.emplace_back(x0 + (static_cast<float>(point.day) - first) / days * (x1 - x0),
                              y1 - (static_cast<float>(point.rating - lo) / span) * (y1 - y0));
        dl->AddPolyline(line.data(), static_cast<int>(line.size()),
                        progress.known && progress.delta < 0 ? ui::WARN : ui::ACCENT, ImDrawFlags_None, px(2));
    }
    // What it did lately.
    std::string lately;
    ImU32 tone = ui::MUTED;
    if (s.games > 0 && s.provisional) {
        lately = TR("provisional rating");
    } else if (progress.known) {
        const auto signed_delta = (progress.delta > 0   ? "+"
                                   : progress.delta < 0 ? "−"
                                                        : "±") +
                                  std::to_string(std::abs(progress.delta));
        lately = progress.week ? trf("{} this week", signed_delta) : trf("{} this month", signed_delta);
        tone   = progress.delta > 0 ? ui::GOOD : progress.delta < 0 ? ui::WARN : ui::MUTED;
    }
    if (!lately.empty()) dl->AddText(ImVec2(at.x + pad, at.y + px(84)), tone, lately.c_str());
    if (hovered) ImGui::SetTooltip("%s", trf("{}: its figures", name).c_str());
    return clicked;
}

}  // namespace fcg
