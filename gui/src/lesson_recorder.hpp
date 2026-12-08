#pragma once

// A lesson's voice recorded on the board (#186, mockup M24, board "Lesson"): the microphone chosen in Settings ›
// Appearance › Microphone (or the system's default), read through SDL3's recording, mono at 48 kHz, on a thread of its
// own; encoded in Opus by libopus at about 24 kbit/s in its voice mode, and written as it comes by FFmpeg's Ogg muxer,
// a page each second, the file flushed every two seconds: a recording cut short keeps what was said up to then. A
// lesson continued is written into a new file that starts with the lesson's voice as it was, its new part after it.
// Nothing leaves the machine. Without FFmpeg and libopus (FCG_VIDEO off), start() says the build cannot record.

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace fcg::lesson {

inline constexpr int RATE = 48000;  // samples per second, mono

// Whether this build records lessons.
[[nodiscard]] bool available();

// Where the voice comes from: 48 kHz mono samples, floats. Used from the recorder's thread only, once opened.
class AudioSource {
   public:
    virtual ~AudioSource() = default;
    // False and why: the device named, and what to do about it.
    virtual bool open(std::string& error) = 0;
    // The samples captured since the last call, at most `max` of them: how many were written.
    virtual int read(float* out, int max) = 0;
    // Paused, nothing is captured; resumed, what came meanwhile is dropped.
    virtual void pause(bool paused) = 0;
    // What it is, as the recording bar names it ("USB headset").
    [[nodiscard]] virtual std::string name() const = 0;
    // A source with an end (a tone for the tests): nothing more will come.
    [[nodiscard]] virtual bool finished() const { return false; }
};
// The microphone named `device` (empty: the system's default), through SDL.
[[nodiscard]] std::unique_ptr<AudioSource> deviceSource(const std::string& device);
// A tone of `seconds` (a voice's pitch, broken by short silences), for the tests, which have no microphone: all at
// once, or `paced` as a device gives it, at the wall clock's pace.
[[nodiscard]] std::unique_ptr<AudioSource> toneSource(double seconds, bool paced = false);

// The system's microphones by name, as SDL finds them; empty when it has none (or no audio at all).
[[nodiscard]] std::vector<std::string> microphones();
// The level of some samples, 0 to 1: their peak on a scale that shows a voice.
[[nodiscard]] float level(const float* samples, int count);
// Why a microphone cannot be used, actionable (R6): the device, and where to choose another or allow it.
[[nodiscard]] std::string microphoneError(const std::string& device, bool missing);

// A chapter's default name, "Chapter 2" (`index` from 0); whether `title` is another (empty, or its default, is none);
// the chapter as the lists name it: "2 · Black's plan" when named, its default name alone otherwise.
[[nodiscard]] std::string chapterDefault(std::size_t index);
[[nodiscard]] bool chapterNamed(std::size_t index, const std::string& title);
[[nodiscard]] std::string chapterName(std::size_t index, const std::string& title);

// A microphone heard without recording: the level meter of Settings › Appearance › Microphone, while it is tested.
class Meter {
   public:
    Meter();
    ~Meter();
    Meter(const Meter&)            = delete;
    Meter& operator=(const Meter&) = delete;
    bool start(const std::string& device, std::string& error);
    void stop();
    [[nodiscard]] bool on() const;
    [[nodiscard]] float level() const;  // its latest level, falling slowly
    struct Impl;

   private:
    std::unique_ptr<Impl> impl_;
};

class Recorder {
   public:
    explicit Recorder(std::unique_ptr<AudioSource> source);
    ~Recorder();
    Recorder(const Recorder&)            = delete;
    Recorder& operator=(const Recorder&) = delete;

    // The source opened and `file` written, Ogg Opus; with `before` (a lesson's voice), its sound first, the new part
    // after its end. False and why (the microphone, the file).
    bool start(const std::filesystem::path& file, const std::filesystem::path& before, std::string& error);
    // Paused, the voice and its clock stop; resumed, they go on.
    void pause(bool paused);
    [[nodiscard]] bool paused() const;
    [[nodiscard]] bool running() const;
    // The voice's time now: where its new part starts (base()), and what was recorded since (pauses not counted).
    [[nodiscard]] double time() const;
    [[nodiscard]] double base() const;
    // The level heard last, 0 to 1, and the seconds since a sound was last heard (a muted microphone).
    [[nodiscard]] float level() const;
    [[nodiscard]] double silent() const;
    // What went wrong while it recorded (the disk full); empty when nothing did.
    [[nodiscard]] std::string problem() const;
    // Stopped, the file finished. False and why when it could not be written whole.
    bool stop(std::string& error);
    // The source's name.
    [[nodiscard]] std::string sourceName() const;
    // start() failed on the microphone (the error says which, and the fix), not on the file.
    [[nodiscard]] bool microphoneFailed() const;

    struct Impl;

   private:
    std::unique_ptr<Impl> impl_;
};

}  // namespace fcg::lesson
