// A game as a video (#222): how long each position stays, its pictures in the three frames, the file and its sound.

#include <doctest/doctest.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>

#include <study/pgn_reader.hpp>

#include "publish_video.hpp"
#include "test_support.hpp"
#include "video_player.hpp"
#include "video_writer.hpp"

using namespace fcg;
using namespace fcg::publish;
namespace fs = std::filesystem;

namespace {

VideoGame opera() {
    const auto read = study::readPgnGame(R"([White "Morphy, Paul"]
[Black "Brunswick, Isouard"]
[Result "1-0"]

1. e4 {[%clk 0:10:00]} e5 {[%clk 0:10:00]} 2. Nf3 {[%clk 0:09:50] [%eval 0.3]} d6 {[%clk 0:09:00]} 3. d4 {[%clk 0:09:40]}
Bg4 {[%clk 0:08:58]} 4. dxe5 {[%clk 0:09:30]} Bxf3 {[%clk 0:08:50] Black gives the bishop for the knight, which
helps White to develop: the queen comes out with tempo and the open lines will soon decide.} 5. Qxf3 {[%clk 0:09:20]
[%eval 1.2]} dxe5 {[%clk 0:08:40]} 6. Bc4 Nf6 7. Qb3 Qe7 8. Nc3 c6 9. Bg5 b5 10. Nxb5 cxb5 11. Bxb5+ Nbd7 12. O-O-O 1-0
)");
    REQUIRE(read.tree);
    VideoGame g;
    g.game   = read.tree->main;
    g.white  = "Paul Morphy";
    g.black  = "Duke of Brunswick and Count Isouard";
    g.event  = "Paris, 1858";
    g.result = "1-0";
    g.pieces = PieceShapes::make(appearance::builtInPieces("cburnett"));
    return g;
}

int differing(const Image& a, const Image& b) {
    REQUIRE(a.rgba.size() == b.rgba.size());
    int n = 0;
    for (std::size_t i = 0; i < a.rgba.size(); i += 4) n += a.rgba[i] != b.rgba[i] || a.rgba[i + 1] != b.rgba[i + 1];
    return n;
}

}  // namespace

TEST_CASE("video: how long each position stays: the pace asked, a comment read, a sound heard, a passage") {
    const auto g = opera();
    VideoOptions o;
    auto steps = videoSteps(g, o);
    REQUIRE(steps.size() == g.game.moves.size() + 1);
    CHECK(steps[1].seconds == doctest::Approx(1.5));
    CHECK(steps[8].seconds > 8);  // 4…Bxf3's comment
    CHECK(steps.back().seconds == doctest::Approx(4));
    o.reading = false;
    CHECK(videoSteps(g, o)[8].seconds == doctest::Approx(1.5));
    o.titles = true;
    CHECK(videoSteps(g, o)[0].ply == -1);
    o.titles = false;
    CHECK(videoSteps(g, o, {0, 3.0})[1].seconds == doctest::Approx(3.25));
    o.from = 4;
    o.to   = 6;
    steps  = videoSteps(g, o);
    REQUIRE(steps.size() == 3);
    CHECK(steps[0].ply == 4);
    CHECK(steps[2].seconds == doctest::Approx(4));
    CHECK(videoSeconds(steps) == doctest::Approx(7));
}

TEST_CASE("video: the clocks' own rhythm, at most five minutes; not without clocks") {
    auto g = opera();
    g.game.moves.resize(10);
    CHECK(hasClocks(g.game));
    VideoOptions o;
    o.reading        = false;
    o.real_time      = true;
    const auto steps = videoSteps(g, o);
    // 2…d6 took a minute: the position before it stays longer than the others.
    CHECK(steps[3].seconds > steps[4].seconds * 3);
    double sum = videoSeconds(steps);
    CHECK(sum < 310);
    CHECK_FALSE(hasClocks(opera().game));  // the last moves have none
}

TEST_CASE("video: its pictures: the size asked, a piece that slides, the last still, no word out of the picture") {
    const auto g = opera();
    for (const auto frame : {VideoFrame::Wide, VideoFrame::Square, VideoFrame::Tall})
        for (const bool flipped : {false, true}) {
            VideoOptions o;
            o.frame           = frame;
            o.height          = 540;
            o.flipped         = flipped;
            o.eval_bar        = true;
            o.titles          = true;
            const auto [w, h] = videoSize(o);
            CHECK(w % 2 == 0);
            CHECK(h % 2 == 0);
            CHECK((frame == VideoFrame::Wide ? w > h : frame == VideoFrame::Tall ? h > w : w == h));
            VideoPainter painter(g, o);
            const Image start  = painter.paint({8, 5}, 0, 0);
            const Image middle = painter.paint({8, 5}, SLIDE_SECONDS / 3, 0);
            const Image rest   = painter.paint({8, 5}, 1, 0);
            CHECK(start.width == w);
            CHECK(start.height == h);
            CHECK(differing(start, middle) > 200);
            CHECK(differing(middle, rest) > 200);
            CHECK(differing(rest, painter.paint({8, 5}, 4, 0)) == 0);
            // The edges stay the ground's: no word is cut by them.
            for (int y = 0; y < h; ++y)
                for (const int x : {0, 1, w - 2, w - 1})
                    CHECK(rest.rgba[(static_cast<std::size_t>(y) * w + x) * 4] == rest.rgba[0]);
            const Image title = painter.paint({-1, 2.5}, 0, 0);
            CHECK(differing(title, rest) > 5000);
            if (const char* dir = std::getenv("FCG_PUBLISH_DUMP")) {
                const auto name = "video-" + std::to_string(static_cast<int>(frame)) + (flipped ? "f" : "") + ".png";
                std::ofstream(fs::path(dir) / name, std::ios::binary) << pngBytes(rest);
                if (!flipped)
                    std::ofstream(fs::path(dir) / ("title-" + name), std::ios::binary)
                        << pngBytes(painter.paint({-1, 2.5}, 0, 0));
            }
        }
}

TEST_CASE("video: made whole, its sound as long as its pictures; cancelled, nothing is left") {
    if (!video::canWrite()) return;
    const test::ScratchDir dir("publish-video");
    fs::create_directories(static_cast<fs::path>(dir));
    const auto file = static_cast<fs::path>(dir) / "opera.mp4";
    const auto g    = opera();
    VideoOptions o;
    o.height  = 360;
    o.move    = 0.3f;
    o.last    = 0.5f;
    o.reading = false;
    o.sound   = [](int) { return std::vector<float>(4800, 0.2f); };
    VideoProgress progress;
    REQUIRE(makeVideo(file, g, o, &progress).empty());
    CHECK(progress.done == progress.total);
    std::string error;
    const auto info = video::probe(file, error);
    REQUIRE_MESSAGE(info, error);
    CHECK(info->width == 640);
    CHECK(info->audio_codec == "aac");
    std::vector<double> heard(g.game.moves.size() + 1, SLIDE_SECONDS + 0.1);
    heard[0] = 0;
    CHECK(info->duration == doctest::Approx(videoSeconds(videoSteps(g, o, heard))).epsilon(0.03));
    std::atomic<bool> cancel{true};
    const auto other = static_cast<fs::path>(dir) / "cancelled.mp4";
    CHECK_FALSE(makeVideo(other, g, o, nullptr, &cancel).empty());
    CHECK_FALSE(fs::exists(other));
}
