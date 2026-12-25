// The marks on a picture of the window for a problem's report (#228): where they fall, what is hidden, undo and redo.

#include <doctest/doctest.hpp>

#include "window_marks.hpp"

using namespace fcg;
using Tool = WindowMark::Tool;

namespace {

publish::Image window() {
    publish::Image p;
    p.width  = 800;
    p.height = 500;
    p.rgba.assign(800 * 500 * 4, 0);
    for (std::size_t i = 0; i < p.rgba.size(); i += 4) {
        p.rgba[i] = p.rgba[i + 1] = p.rgba[i + 2] = static_cast<uint8_t>(200 + i / 4 % 50);  // never one flat colour
    }
    return p;
}

std::array<int, 4> at(const publish::Image& p, int x, int y) {
    const auto* c = &p.rgba[(static_cast<std::size_t>(y) * p.width + x) * 4];
    return {c[0], c[1], c[2], c[3]};
}
bool red(const std::array<int, 4>& c) { return c[0] > 180 && c[1] < 110 && c[2] < 110; }

}  // namespace

TEST_CASE(
    "window marks: an arrow, a circle and a word are in the picture where they were drawn; the rest is as it was") {
    const auto before = window();
    const auto p      = markedPicture(before, {{Tool::Arrow, 100, 100, 300, 100, {}},
                                               {Tool::Circle, 400, 200, 600, 300, {}},
                                               {Tool::Word, 50, 400, 50, 400, "here"}});
    CHECK(p.width == 800);
    CHECK(red(at(p, 200, 100)));  // the shaft
    CHECK(red(at(p, 295, 100)));  // the head
    CHECK(red(at(p, 500, 200)));  // the top of the ring
    CHECK(red(at(p, 600, 250)));
    CHECK_FALSE(red(at(p, 500, 250)));  // not filled
    CHECK(at(p, 500, 250)[0] == at(before, 500, 250)[0]);
    int inked = 0;
    for (int y = 395; y < 430; ++y)
        for (int x = 45; x < 120; ++x) inked += red(at(p, x, y));
    CHECK(inked > 60);
    CHECK(at(p, 700, 450)[0] == at(before, 700, 450)[0]);
    // The window's own transparency is no part of it.
    CHECK(at(p, 700, 450)[3] == 255);
}

TEST_CASE("window marks: what is hidden leaves nothing of itself, whatever is drawn after; a part kept") {
    const auto p =
        markedPicture(window(), {{Tool::Hide, 300, 250, 100, 200, {}}, {Tool::Circle, 100, 150, 300, 300, {}}});
    const auto first = at(p, 150, 230);
    CHECK(first[0] == 40);
    for (int x = 130; x < 270; ++x) CHECK(at(p, x, 230) == first);  // flat: nothing to read
    const auto kept = markedPicture(window(), {{Tool::Crop, 0, 0, 50, 50, {}}, {Tool::Crop, 700, 400, 900, 600, {}}});
    CHECK(kept.width == 100);  // the last one, inside the window
    CHECK(kept.height == 100);
    CHECK(kept.rgba.size() == 100u * 100 * 4);
    CHECK(at(kept, 0, 0)[0] == at(window(), 700, 400)[0]);
    // No part to keep: a click.
    CHECK(markedPicture(window(), {{Tool::Crop, 10, 10, 12, 12, {}}}).width == 800);
    CHECK(markedPicture({}, {{Tool::Arrow, 0, 0, 9, 9, {}}}).rgba.empty());
}

TEST_CASE("window marks: undone and put back; a new mark forgets what was undone") {
    WindowMarks m;
    CHECK_FALSE(m.undo());
    m.add({Tool::Arrow, 0, 0, 10, 10, {}});
    m.add({Tool::Circle, 0, 0, 10, 10, {}});
    CHECK(m.undo());
    CHECK(m.all().size() == 1);
    CHECK(m.redo());
    CHECK(m.all().back().tool == Tool::Circle);
    CHECK(m.undo());
    m.add({Tool::Word, 0, 0, 0, 0, "x"});
    CHECK_FALSE(m.redo());
    CHECK(m.all().size() == 2);
}
