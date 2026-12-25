#pragma once

// A video written (#222): H.264 pictures by Cisco's OpenH264, sound in AAC, in an MP4 every player reads. The pictures
// come one after the other at a steady pace, as RGBA; the sound as mono samples beside them. Without FFmpeg
// (FCG_VIDEO off), available() is false and open() says so. Used from one thread at a time.

#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>

namespace fcg::video {

[[nodiscard]] bool canWrite();

inline constexpr int SOUND_RATE = 48000;

struct WriteFormat {
    int width = 1920, height = 1080;  // even both
    int fps    = 30;
    bool sound = false;  // mono, SOUND_RATE samples a second
};

class Writer {
   public:
    Writer();
    ~Writer();  // a file not closed is removed
    Writer(const Writer&)            = delete;
    Writer& operator=(const Writer&) = delete;

    // What went wrong, empty when all is well; so for the others.
    [[nodiscard]] std::string open(const std::filesystem::path& file, const WriteFormat& format);
    // The next picture, `width` x `height` RGBA pixels from the top, shown for `count` frames.
    [[nodiscard]] std::string picture(const uint8_t* rgba, int count = 1);
    // The next sound, in [-1, 1].
    [[nodiscard]] std::string sound(std::span<const float> samples);
    [[nodiscard]] std::string close();

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace fcg::video
