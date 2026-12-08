// A lesson's voice (#186): recorded from a fake source (a tone with pauses: the tests have no microphone and never open
// this machine's), encoded in Ogg Opus, read back by the player at its length; paused, its clock stops; continued, the
// new part starts at the end of what the lesson had.

#include <doctest/doctest.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>

#include "lesson_recorder.hpp"
#include "video_player.hpp"

#include "test_support.hpp"

using namespace fcg;
using namespace std::chrono_literals;

namespace {

// The voice's length as the player reads it.
double played(const std::filesystem::path& file) {
    std::string error;
    const auto info = video::probe(file, error);
    REQUIRE_MESSAGE(info, error);
    CHECK(info->audio_codec == "opus");
    CHECK(info->video_codec.empty());
    return info->duration;
}

}  // namespace

TEST_CASE("lesson: 3 s of a tone recorded, read back by the player at about 3 s" * doctest::timeout(60)) {
    if (!lesson::available()) {
        MESSAGE("built without FCG_VIDEO and libopus");
        return;
    }
    const test::ScratchDir dir("lesson-voice");
    const auto file = dir / "voice.ogg";
    lesson::Recorder recorder(lesson::toneSource(3.0));
    std::string error;
    REQUIRE_MESSAGE(recorder.start(file, {}, error), error);
    CHECK(recorder.base() == 0.0);
    // An unpaced source gives its 3 s at once: recorded as fast as it is encoded.
    REQUIRE(test::waitUntil([&] { return !recorder.running(); }, 20s));
    CHECK(recorder.time() == doctest::Approx(3.0).epsilon(0.01));
    CHECK(recorder.level() > 0.0f);
    REQUIRE_MESSAGE(recorder.stop(error), error);
    CHECK(recorder.problem().empty());
    CHECK(played(file) == doctest::Approx(3.0).epsilon(0.03));
    // About 24 kbit/s: 3 s of a voice in under 15 KB.
    CHECK(std::filesystem::file_size(file) < 15000);

    // Played back: the player's clock goes through it.
    video::Player player(video::silentSink());
    REQUIRE_MESSAGE(player.open(file, error), error);
    CHECK(player.sound());
    player.seek(2.0);
    REQUIRE(test::waitUntil([&] { return !player.seeking(); }));
    CHECK(player.time() == doctest::Approx(2.0));
}

TEST_CASE("lesson: paused, the voice's clock stops; resumed, it goes on" * doctest::timeout(60)) {
    if (!lesson::available()) return;
    const test::ScratchDir dir("lesson-pause");
    lesson::Recorder recorder(lesson::toneSource(30.0, true));  // as a microphone gives it, at the wall clock's pace
    std::string error;
    REQUIRE_MESSAGE(recorder.start(dir / "voice.ogg", {}, error), error);
    REQUIRE(test::waitUntil([&] { return recorder.time() >= 0.4; }));
    recorder.pause(true);
    CHECK(recorder.paused());
    std::this_thread::sleep_for(100ms);  // what was read before the pause settles
    const double at = recorder.time();
    std::this_thread::sleep_for(400ms);
    CHECK(recorder.time() == doctest::Approx(at).epsilon(0.02));
    CHECK(recorder.level() == 0.0f);
    recorder.pause(false);
    REQUIRE(test::waitUntil([&] { return recorder.time() >= at + 0.3; }));
    REQUIRE_MESSAGE(recorder.stop(error), error);
    const double recorded = recorder.time();
    CHECK(recorded < at + 1.0);  // the pause not counted
    CHECK(played(dir / "voice.ogg") == doctest::Approx(recorded).epsilon(0.05));
}

TEST_CASE("lesson: a lesson continued, its new part after the end of its voice" * doctest::timeout(60)) {
    if (!lesson::available()) return;
    const test::ScratchDir dir("lesson-continue");
    std::string error;
    {
        lesson::Recorder first(lesson::toneSource(1.0));
        REQUIRE_MESSAGE(first.start(dir / "voice.ogg", {}, error), error);
        REQUIRE(test::waitUntil([&] { return !first.running(); }, 20s));
        REQUIRE(first.stop(error));
    }
    lesson::Recorder next(lesson::toneSource(2.0));
    REQUIRE_MESSAGE(next.start(dir / "voice.new.ogg", dir / "voice.ogg", error), error);
    CHECK(next.base() == doctest::Approx(1.0).epsilon(0.03));
    REQUIRE(test::waitUntil([&] { return !next.running(); }, 20s));
    CHECK(next.time() == doctest::Approx(3.0).epsilon(0.02));
    REQUIRE_MESSAGE(next.stop(error), error);
    CHECK(played(dir / "voice.new.ogg") == doctest::Approx(3.0).epsilon(0.03));
    // A voice that is not one cannot be continued: said with its name.
    lesson::Recorder broken(lesson::toneSource(1.0));
    {
        std::ofstream(dir / "notes.ogg") << "not a voice";
    }
    CHECK_FALSE(broken.start(dir / "other.ogg", dir / "notes.ogg", error));
    CHECK(error.find("notes.ogg") != std::string::npos);
    CHECK_FALSE(std::filesystem::exists(dir / "other.ogg"));
}

TEST_CASE("lesson: a level from samples, and the microphone's errors name the device and the fix") {
    const float silence[4] = {0, 0, 0, 0};
    const float loud[4]    = {0, 0.5f, -1.0f, 0};
    CHECK(lesson::level(silence, 4) == 0.0f);
    CHECK(lesson::level(loud, 4) == doctest::Approx(1.0f));
    const auto missing = lesson::microphoneError("USB headset", true);
    CHECK(missing.find("USB headset") != std::string::npos);
    CHECK(missing.find("Settings › Appearance › Microphone") != std::string::npos);
    CHECK(lesson::microphoneError("", true).find("Settings › Appearance › Microphone") != std::string::npos);
}
