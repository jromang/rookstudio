#include "sound.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>

#include "console.hpp"
#include "i18n.hpp"

namespace fcg::sound {

namespace {

SDL_AudioStream* g_stream = nullptr;
SDL_AudioStream* g_voice  = nullptr;  // the moves said aloud: opened at their first sentence, at its rate
int g_voice_rate          = 0;
bool g_tried              = false;  // the device was asked for since sounds were switched on
int g_volume              = 70;
std::array<std::vector<float>, KINDS> g_sounds;  // by Kind, made once

// A wooden piece put down: a click of noise for the contact, a short ring for the wood, a low thump for the board.
void knock(std::vector<float>& out, int rate, double at, double ring_hz, double thump_hz, double gain, uint32_t& seed) {
    const auto first = static_cast<std::size_t>(at * rate);
    double low       = 0.0;  // the noise softened: a one-pole low-pass filter
    for (std::size_t i = first; i < out.size(); ++i) {
        const double t     = static_cast<double>(i - first) / rate;
        seed               = seed * 1664525u + 1013904223u;
        const double noise = static_cast<double>(seed >> 8) / 8388608.0 - 1.0;
        low += 0.35 * (noise - low);
        const double ring  = std::sin(2 * std::numbers::pi * ring_hz * t) * std::exp(-t / 0.011);
        const double thump = std::sin(2 * std::numbers::pi * thump_hz * t) * std::exp(-t / 0.024);
        const double click = low * std::exp(-t / 0.0025);
        out[i] += static_cast<float>(gain * (0.5 * ring + 0.65 * thump + 0.6 * click));
    }
}

// A soft bell: a tone and its octave, struck at `at` and dying away.
void bell(std::vector<float>& out, int rate, double at, double hz, double gain) {
    const auto first = static_cast<std::size_t>(at * rate);
    for (std::size_t i = first; i < out.size(); ++i) {
        const double t    = static_cast<double>(i - first) / rate;
        const double tone = std::sin(2 * std::numbers::pi * hz * t) + 0.3 * std::sin(2 * std::numbers::pi * 2 * hz * t);
        out[i] += static_cast<float>(gain * tone * std::exp(-t / 0.12) * std::min(1.0, t / 0.004));
    }
}

}  // namespace

std::vector<float> synthesize(Kind kind, int rate) {
    const bool capture  = kind == Kind::Capture;
    const double length = kind == Kind::Notify || kind == Kind::End ? 0.6
                          : kind == Kind::LowClock                  ? 0.3
                          : capture                                 ? 0.17
                                                                    : 0.1;
    std::vector<float> out(static_cast<std::size_t>(rate * length), 0.0f);
    uint32_t seed = 0x2545F491u;
    if (kind == Kind::Notify) {
        // Two tones a fourth apart, rising: something waits for an answer.
        bell(out, rate, 0.0, 880.0, 1.0);
        bell(out, rate, 0.16, 1174.7, 0.9);
    } else if (kind == Kind::End) {
        // Two tones a fourth apart, falling: it is over.
        bell(out, rate, 0.0, 784.0, 1.0);
        bell(out, rate, 0.18, 587.3, 0.9);
    } else if (kind == Kind::LowClock) {
        // Two dry ticks: time is short.
        knock(out, rate, 0.0, 2600.0, 900.0, 0.8, seed);
        knock(out, rate, 0.15, 2600.0, 900.0, 0.8, seed);
    } else if (kind == Kind::Check) {
        // A sharper, higher knock.
        knock(out, rate, 0.0, 1650.0, 260.0, 1.0, seed);
    } else if (capture) {
        // Heavier and lower, then the piece taken knocked aside.
        knock(out, rate, 0.0, 780.0, 130.0, 1.0, seed);
        knock(out, rate, 0.055, 1250.0, 210.0, 0.55, seed);
    } else {
        knock(out, rate, 0.0, 1050.0, 170.0, 1.0, seed);
    }
    // A millisecond to rise and five to fall, so that neither end clicks; a peak of 0.9.
    const std::size_t rise = static_cast<std::size_t>(rate / 1000), fall = static_cast<std::size_t>(rate / 200);
    for (std::size_t i = 0; i < rise && i < out.size(); ++i) out[i] *= static_cast<float>(i) / rise;
    for (std::size_t i = 0; i < fall && i < out.size(); ++i) out[out.size() - 1 - i] *= static_cast<float>(i) / fall;
    float peak = 0.0f;
    for (const float v : out) peak = std::max(peak, std::abs(v));
    if (peak > 0.0f) {
        for (auto& v : out) v *= 0.9f / peak;
    }
    return out;
}

void configure(bool on, int volume) {
    g_volume = std::clamp(volume, 0, 100);
    if (!on) {
        shutdown();
        g_tried = false;
        return;
    }
    if (g_stream || g_tried) return;
    g_tried = true;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        Console::instance().add(trf("No move sounds: the sound could not be started ({}).", SDL_GetError()), true);
        return;
    }
    const SDL_AudioSpec spec{SDL_AUDIO_F32, 1, RATE};
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!g_stream) {
        Console::instance().add(trf("No move sounds: no sound device ({}).", SDL_GetError()), true);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return;
    }
    SDL_ResumeAudioStreamDevice(g_stream);
    if (g_sounds[0].empty())
        for (int k = 0; k < KINDS; ++k) g_sounds[static_cast<std::size_t>(k)] = synthesize(static_cast<Kind>(k));
}

bool ready() { return g_stream != nullptr; }

void play(Kind kind) {
    if (!g_stream || g_volume == 0) return;
    // The loudness heard grows about as the square of the amplitude.
    const float gain = static_cast<float>(g_volume * g_volume) / 10000.0f;
    auto samples     = g_sounds[static_cast<std::size_t>(kind)];
    for (auto& v : samples) v *= gain;
    SDL_ClearAudioStream(g_stream);
    SDL_PutAudioStreamData(g_stream, samples.data(), static_cast<int>(samples.size() * sizeof(float)));
}

void speak(std::span<const float> samples, int rate) {
    if (!g_stream || g_volume == 0 || samples.empty() || rate <= 0) return;
    if (g_voice && g_voice_rate != rate) {
        SDL_DestroyAudioStream(g_voice);
        g_voice = nullptr;
    }
    if (!g_voice) {
        // A device stream of its own: SDL mixes it with the sounds' on the same device.
        const SDL_AudioSpec spec{SDL_AUDIO_F32, 1, rate};
        g_voice = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!g_voice) {
            Console::instance().add(trf("The moves are not said: no sound device for the voice ({}).", SDL_GetError()),
                                    true);
            return;
        }
        g_voice_rate = rate;
        SDL_ResumeAudioStreamDevice(g_voice);
    }
    const float gain = static_cast<float>(g_volume * g_volume) / 10000.0f;
    std::vector<float> out(samples.begin(), samples.end());
    for (auto& v : out) v *= gain;
    SDL_PutAudioStreamData(g_voice, out.data(), static_cast<int>(out.size() * sizeof(float)));
    // The sentence is whole: flushed, so that the stream empties once it is heard (#133). The device plays at its own
    // rate (44.1 or 48 kHz), and SDL's resampler keeps the last few samples of what it was given until more come or
    // the stream is flushed: unflushed, speaking() never fell back to zero after a sentence, and every sentence after
    // it waited for ever, shown as said, never heard (Try and Alt+S, which cut the voice first, were heard).
    SDL_FlushAudioStream(g_voice);
}

double speaking() {
    if (!g_voice || g_voice_rate <= 0) return 0.0;
    return static_cast<double>(SDL_GetAudioStreamQueued(g_voice)) / (static_cast<double>(g_voice_rate) * sizeof(float));
}

void hush() {
    if (g_voice) SDL_ClearAudioStream(g_voice);
}

void shutdown() {
    if (g_voice) {
        SDL_DestroyAudioStream(g_voice);
        g_voice = nullptr;
    }
    if (!g_stream) return;
    SDL_DestroyAudioStream(g_stream);  // and the device it opened
    g_stream = nullptr;
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

}  // namespace fcg::sound
