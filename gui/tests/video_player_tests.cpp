// The video player (#186): the two fixtures opened and decoded, a seek to 1 s showing the picture of 1 s, the clock at
// 1.5x, a file it cannot play said with its name. No sound device: the sound goes to a silent sink that takes it at
// the wall clock's pace, as a device would.
//
// The fixtures, made by the system's ffmpeg (our own synthetic content: a test pattern and a 440 Hz tone, 2 s, one key
// picture at the start, so that a seek decodes forward from it):
//   ffmpeg -f lavfi -i testsrc=size=160x90:rate=30:duration=2 -f lavfi -i
//   sine=frequency=440:sample_rate=48000:duration=2
//     -map_metadata -1 -fflags +bitexact -c:v libx264 -preset veryfast -crf 30 -pix_fmt yuv420p -g 60 -flags:v
//     +bitexact -c:a aac -b:a 32k -flags:a +bitexact -shortest -movflags +faststart video-h264-aac.mp4
//   ffmpeg (the same inputs and metadata options) -c:v libvpx-vp9 -b:v 0 -crf 45 -g 60 -flags:v +bitexact -c:a libopus
//     -b:a 24k -flags:a +bitexact -shortest video-vp9-opus.webm

#include <doctest/doctest.hpp>

#include <chrono>
#include <fstream>
#include <thread>

#include "video_player.hpp"

#include "test_support.hpp"

using namespace fcg;
using namespace std::chrono_literals;

namespace {

std::filesystem::path fixture(const char* name) { return test::sourcePath() / "gui" / "tests" / "data" / name; }

}  // namespace

TEST_CASE("video: the two fixtures opened, decoded, sought to 1 s and played at 1.5x" * doctest::timeout(60)) {
    if (!video::available()) {
        MESSAGE("built without FCG_VIDEO");
        return;
    }
    for (const char* name : {"video-h264-aac.mp4", "video-vp9-opus.webm"}) {
        CAPTURE(name);
        std::string error;
        const auto info = video::probe(fixture(name), error);
        REQUIRE_MESSAGE(info, error);
        CHECK(info->width == 160);
        CHECK(info->height == 90);
        CHECK(info->duration == doctest::Approx(2.0).epsilon(0.02));
        CHECK_FALSE(info->audio_codec.empty());

        video::Player player(video::silentSink());
        player.setMaxWidth(80);  // pictures made at the width shown
        REQUIRE_MESSAGE(player.open(fixture(name), error), error);
        CHECK(player.sound());
        CHECK(player.problem().empty());
        CHECK(player.duration() == doctest::Approx(2.0).epsilon(0.02));

        // Paused on its first picture.
        video::Frame frame;
        uint64_t serial = 0;
        REQUIRE(test::waitUntil([&] { return player.frame(frame, serial); }));
        CHECK(frame.time < 0.05);
        CHECK(frame.width == 80);
        CHECK(frame.height == 44);
        CHECK(frame.rgba.size() == 80u * 44u * 4u);
        CHECK_FALSE(player.playing());

        // A seek while paused: the picture of 1 s, decoded forward from the key picture at 0.
        player.seek(1.0);
        REQUIRE(test::waitUntil([&] { return !player.seeking() && player.frame(frame, serial); }));
        CHECK(frame.time == doctest::Approx(1.0).epsilon(0.04));
        CHECK(player.time() == doctest::Approx(1.0));
        CHECK(player.decoded() >= 30u);
        // Nothing decoded while it stays paused.
        const auto decoded = player.decoded();
        std::this_thread::sleep_for(100ms);
        CHECK(player.decoded() == decoded);
        CHECK_FALSE(player.frame(frame, serial));

        // At 1.5x from 0.2 s: the clock moves half as fast again as the wall's, measured from its first move. A sound
        // device takes a moment to start, longer on a loaded machine, and the clock waits for it.
        player.seek(0.2);
        REQUIRE(test::waitUntil([&] { return !player.seeking(); }));
        player.setRate(1.5);
        const double sought = player.time();
        player.play();
        REQUIRE(test::waitUntil([&] { return player.time() > sought || player.ended(); }));
        const auto start  = std::chrono::steady_clock::now();
        const double from = player.time();
        REQUIRE(test::waitUntil([&] { return player.time() >= from + 0.6 || player.ended(); }));
        std::this_thread::sleep_for(150ms);
        const double played = player.time() - from;
        const double wall   = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        player.pause();
        CHECK(played / wall == doctest::Approx(1.5).epsilon(0.2));
        CHECK(player.rate() == 1.5);
        // Pictures came along, the latest at about the clock's time.
        player.frame(frame, serial);
        REQUIRE_FALSE(frame.rgba.empty());
        CHECK(frame.time == doctest::Approx(player.time()).epsilon(0.15));

        // To the end: it stops there.
        player.setRate(1.0);
        player.seek(1.7);
        REQUIRE(test::waitUntil([&] { return !player.seeking(); }));
        player.play();
        REQUIRE(test::waitUntil([&] { return player.ended(); }, 10s));
        CHECK_FALSE(player.playing());
        CHECK(player.time() == doctest::Approx(player.duration()).epsilon(0.03));
        player.close();
        CHECK_FALSE(player.isOpen());
    }
}

TEST_CASE("video: a file it cannot play said with its name, and the wall clock without sound") {
    if (!video::available()) return;
    const test::ScratchDir dir("video");
    std::string error;
    video::Player player(video::silentSink());
    CHECK_FALSE(player.open(dir / "missing.mp4", error));
    CHECK(error.find("missing.mp4") != std::string::npos);
    {
        std::ofstream(dir / "notes.mp4") << "these are not pictures";
    }
    CHECK_FALSE(video::probe(dir / "notes.mp4", error));
    CHECK(error.find("notes.mp4") != std::string::npos);
    CHECK(error.find("MP4") != std::string::npos);  // what it reads

    // A sink that cannot open: the clock is the wall's, the sound not decoded.
    struct NoSink final : video::AudioSink {
        bool open() override { return false; }
        void put(const float*, int) override {}
        double queued() const override { return 0; }
        void pause(bool) override {}
        void clear() override {}
    };
    video::Player quiet(std::make_unique<NoSink>());
    REQUIRE_MESSAGE(quiet.open(fixture("video-h264-aac.mp4"), error), error);
    CHECK_FALSE(quiet.sound());
    const double from = quiet.time();
    quiet.play();
    REQUIRE(test::waitUntil([&] { return quiet.time() >= from + 0.3; }));
    quiet.pause();
    const double at = quiet.time();
    std::this_thread::sleep_for(100ms);
    CHECK(quiet.time() == doctest::Approx(at));  // paused, it stays
    CHECK(video::clockText(400) == "6:40");
    CHECK(video::clockText(3725) == "1:02:05");
}
