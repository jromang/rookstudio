#pragma once

// A video made elsewhere, played beside the board (#186, mockup M24, board "Lesson", point 16): decoded inside the
// program by a minimal FFmpeg (cmake/ffmpeg.cmake). One thread reads and decodes; a few pictures wait, converted to
// RGBA at the size shown (1920 pixels wide at most); the sound goes to an SDL audio stream of its own (not the move
// sounds'), at 1x or 1.5x, the voice kept at its pitch (FFmpeg's atempo). The sound is the clock and the pictures
// follow it; a video without sound, or a machine without a sound device, follows the wall clock. Nothing is decoded
// while it is paused, but the one picture a seek asks for. Without FFmpeg (FCG_VIDEO off), open() says the build has
// none.

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace fcg::video {

// Whether this build decodes videos.
[[nodiscard]] bool available();

// What a file holds, from its headers.
struct Info {
    double duration = 0;  // seconds; 0 when it does not say
    int width = 0, height = 0;
    std::string video_codec, audio_codec;  // FFmpeg's names ("h264", "opus"); empty when it has none
};

// A file's headers read, quickly: what it holds, or nullopt and why it cannot be played (the file, the codec missing).
[[nodiscard]] std::optional<Info> probe(const std::filesystem::path& file, std::string& error);

// Where the sound goes: 48 kHz stereo samples, interleaved floats. Called from the player's thread and the window's,
// one at a time (the player's lock).
class AudioSink {
   public:
    virtual ~AudioSink() = default;
    // False when there is nothing to play the sound on: the player then follows the wall clock, without decoding it.
    virtual bool open()                                = 0;
    virtual void put(const float* samples, int frames) = 0;
    // The seconds of sound put and not yet heard.
    [[nodiscard]] virtual double queued() const = 0;
    virtual void pause(bool paused)             = 0;
    virtual void clear()                        = 0;
};
// The system's default sound device, through an SDL audio stream of its own; open() false without one.
[[nodiscard]] std::unique_ptr<AudioSink> deviceSink();
// A sink that plays nothing but takes the sound as a device would, at the wall clock's pace: for the tests, which have
// no sound device.
[[nodiscard]] std::unique_ptr<AudioSink> silentSink();

// A picture, RGBA, rows from the top without padding, and the video's time it is shown at.
struct Frame {
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;
    double time = 0;
};

class Player {
   public:
    // `sink`: where the sound goes; none, the system's device (the wall clock when there is none).
    explicit Player(std::unique_ptr<AudioSink> sink = nullptr);
    ~Player();
    Player(const Player&)            = delete;
    Player& operator=(const Player&) = delete;

    // The file opened, paused on its first picture, its thread started; false and why (the file, the codec missing).
    bool open(const std::filesystem::path& file, std::string& error);
    // Its thread stopped, the file and the sound closed.
    void close();
    [[nodiscard]] bool isOpen() const;

    void play();  // from the start again once it has ended
    void pause();
    [[nodiscard]] bool playing() const;
    // To `seconds` exactly: the key picture before it, then decoded forward to it. Shown even while paused.
    void seek(double seconds);
    // 1 or 1.5 (any rate from 0.5 to 2), the voice at its pitch.
    void setRate(double rate);
    [[nodiscard]] double rate() const;
    [[nodiscard]] double duration() const;
    // The video's time now: the sound heard, else the wall clock since it played.
    [[nodiscard]] double time() const;
    // A seek asked for and not reached yet.
    [[nodiscard]] bool seeking() const;
    // Played to its end: paused there.
    [[nodiscard]] bool ended() const;
    // The picture due now, when it is another than the one numbered `serial`: copied into `out`, `serial` set to its.
    bool frame(Frame& out, uint64_t& serial);
    // The width it is shown at, in pixels: the pictures made that wide or smaller, never above 1920.
    void setMaxWidth(int width);
    // What went wrong once it was opened (a sound it cannot decode, a broken file); empty when nothing did.
    [[nodiscard]] std::string problem() const;
    [[nodiscard]] Info info() const;
    // Whether its sound is played (a device, a sink): the clock is the sound's.
    [[nodiscard]] bool sound() const;
    // The pictures decoded and those dropped as late, since it was opened.
    [[nodiscard]] uint64_t decoded() const;
    [[nodiscard]] uint64_t dropped() const;

    struct Impl;

   private:
    std::unique_ptr<Impl> impl_;
};

// "6:40", "1:02:05": a time in the video, as the marks and the controls write it.
[[nodiscard]] std::string clockText(double seconds);

}  // namespace fcg::video
