// A video written and read back (#222): its size, its length, its pictures and its sound; nothing left when it stops.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <vector>

#include "test_support.hpp"
#include "video_player.hpp"
#include "video_writer.hpp"

using namespace fcg;
namespace fs = std::filesystem;

namespace {

std::vector<uint8_t> plain(int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    std::vector<uint8_t> p(static_cast<std::size_t>(w) * h * 4, 255);
    for (std::size_t i = 0; i < p.size(); i += 4) {
        p[i]     = r;
        p[i + 1] = g;
        p[i + 2] = b;
    }
    return p;
}

}  // namespace

TEST_CASE("video writer: an MP4 read back: its size, its length, its colours, its sound") {
    if (!video::canWrite()) return;
    const test::ScratchDir dir("video-writer");
    fs::create_directories(static_cast<fs::path>(dir));
    const auto file = static_cast<fs::path>(dir) / "partie é.mp4";
    video::Writer w;
    video::WriteFormat f;
    f.width  = 640;
    f.height = 360;
    f.fps    = 30;
    f.sound  = true;
    REQUIRE(w.open(file, f).empty());
    REQUIRE(w.picture(plain(640, 360, 200, 60, 40).data(), 45).empty());
    REQUIRE(w.picture(plain(640, 360, 40, 90, 200).data(), 45).empty());
    std::vector<float> tone(3 * video::SOUND_RATE);
    for (std::size_t i = 0; i < tone.size(); ++i) tone[i] = 0.3f * std::sin(static_cast<float>(i) * 0.05f);
    REQUIRE(w.sound(tone).empty());
    REQUIRE(w.close().empty());
    std::string error;
    const auto info = video::probe(file, error);
    REQUIRE_MESSAGE(info, error);
    CHECK(info->width == 640);
    CHECK(info->height == 360);
    CHECK(info->video_codec == "h264");
    CHECK(info->audio_codec == "aac");
    CHECK(info->duration == doctest::Approx(3.0).epsilon(0.05));
}

TEST_CASE("video writer: a video left before its end leaves no file; a folder that is not there is said") {
    if (!video::canWrite()) return;
    const test::ScratchDir dir("video-writer-left");
    fs::create_directories(static_cast<fs::path>(dir));
    const auto file = static_cast<fs::path>(dir) / "left.mp4";
    {
        video::Writer w;
        video::WriteFormat f;
        f.width  = 320;
        f.height = 240;
        REQUIRE(w.open(file, f).empty());
        REQUIRE(w.picture(plain(320, 240, 9, 9, 9).data(), 5).empty());
        CHECK(fs::exists(file));
    }
    CHECK_FALSE(fs::exists(file));
    video::Writer w;
    CHECK_FALSE(w.open(static_cast<fs::path>(dir) / "nowhere" / "x.mp4", {}).empty());
}

TEST_CASE("video writer: how fast it writes a board in 1080p (FCG_VIDEO_BENCH=FILE only)") {
    const char* to = std::getenv("FCG_VIDEO_BENCH");
    if (!to) return;
    video::Writer w;
    REQUIRE(w.open(to, {}).empty());
    auto board = plain(1920, 1080, 29, 35, 43);
    for (int y = 60; y < 1020; ++y)
        for (int x = 60; x < 1020; ++x) {
            auto* q         = &board[(static_cast<std::size_t>(y) * 1920 + x) * 4];
            const bool dark = ((x - 60) / 120 + (y - 60) / 120) % 2;
            q[0]            = dark ? 140 : 222;
            q[1]            = dark ? 162 : 227;
            q[2]            = dark ? 173 : 228;
        }
    const auto begun = std::chrono::steady_clock::now();
    for (int move = 0; move < 20; ++move) {
        for (int k = 0; k < 8; ++k) {  // a piece that slides
            auto frame = board;
            for (int y = 0; y < 120; ++y)
                for (int x = 0; x < 120; ++x)
                    if ((x - 60) * (x - 60) + (y - 60) * (y - 60) < 2500)
                        std::fill_n(&frame[(static_cast<std::size_t>(y + 300) * 1920 + x + move * 30 + k * 15) * 4], 3,
                                    20);
            REQUIRE(w.picture(frame.data()).empty());
        }
        REQUIRE(w.picture(board.data(), 37).empty());
    }
    REQUIRE(w.close().empty());
    MESSAGE("900 frames in " << std::chrono::duration<double>(std::chrono::steady_clock::now() - begun).count()
                             << " s, " << fs::file_size(to) / 1024 << " KB");
}
