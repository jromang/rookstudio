#pragma once

// The move sounds: a short knock for a move, a heavier double knock for a capture, a sharp one for a check, two ticks
// for a clock running low, two soft falling notes for a game's end (#193), two soft rising bell tones for what wants
// an answer (a challenge received on Lichess, #84), made here as samples (no sound file, so no license to track) and
// played through SDL's audio. Off by default: SDL's audio is started only when they are switched on, and stopped when
// they are switched off. Without a sound device, a line in the log says so and the program stays silent. One window:
// the module's own state, used from the window's thread.

#include <span>
#include <vector>

namespace fcg::sound {

enum class Kind { Move, Capture, Notify, Check, LowClock, End };
inline constexpr int KINDS = 6;

inline constexpr int RATE = 44100;  // samples per second

// The sound, mono, in [-1, 1], at `rate` samples per second; the same each time.
[[nodiscard]] std::vector<float> synthesize(Kind kind, int rate = RATE);

// Sounds on or off, at `volume` percent. Switched on, it opens the system's default sound device (once: after a
// failure it tries again only when switched off and on).
void configure(bool on, int volume);
// Whether a sound device is open: sounds on, and the device found.
[[nodiscard]] bool ready();
// Plays `kind`, cutting short the sound still playing; nothing when not ready().
void play(Kind kind);
// The moves said aloud (#250): mono samples in [-1, 1] at `rate` a second, at the sounds' volume, put behind what the
// voice still says, through a stream of their own on the same device (a knock played meanwhile does not cut a sentence
// short). Nothing when not ready().
void speak(std::span<const float> samples, int rate);
// The seconds of voice put and not heard yet: zero once the last sentence put has been heard to its end.
[[nodiscard]] double speaking();
// The voice cut short.
void hush();
// Closes the device and SDL's audio, before SDL_Quit().
void shutdown();

}  // namespace fcg::sound
