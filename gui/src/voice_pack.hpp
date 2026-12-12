#pragma once

// The voices of the moves said aloud (#250): the packs built into the program (voice_files.hpp), one decoded at its
// first use (the interface's language, the voice chosen; the others stay compressed), and the sentences said through
// the sounds' device (sound::speak()). A pack is one Ogg Opus stream, every clip end to end, decoded by the program's
// FFmpeg (#186, FCG_VIDEO): without it, no voice, and the sounds' page says why. What is said is voice.hpp's.
//
// A new sentence while one is heard waits for its end, the newest only (decided on 12 December, #250): a sentence is
// heard whole (the user's own move then the engine's quick reply, both sides said), and the voice never falls more than
// one sentence behind the board. hush() cuts it short (a run of moves gone through, a sentence said again).

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "voice.hpp"

namespace fcg::voice {

// Whether this build decodes the packs (FFmpeg, FCG_VIDEO).
[[nodiscard]] bool decodes();

// A pack built in.
struct BuiltIn {
    std::string_view language, voice;
    std::span<const unsigned char> opus;
    std::string_view index;
};
[[nodiscard]] std::vector<BuiltIn> builtIns();
[[nodiscard]] std::optional<BuiltIn> builtIn(std::string_view language, std::string_view voice);
// The languages whose packs built in are not checked by ear yet (their index's "checked"), in the packs' order.
[[nodiscard]] std::vector<std::string> uncheckedLanguages();

// Each clip's words in `language`, from the phrasebook built in (empty without one): what the interface shows of a
// sentence (sentenceText()).
[[nodiscard]] const std::map<std::string, std::string, std::less<>>& words(std::string_view language);

// A pack's sound, decoded: mono, RATE samples a second, 16 bits.
inline constexpr int RATE = 24000;
struct Pack {
    Index index;
    std::vector<int16_t> samples;
    [[nodiscard]] double seconds() const { return static_cast<double>(samples.size()) / RATE; }
};
// The pack's Ogg Opus stream decoded, its index read; nullopt and why (the index damaged, the stream unreadable).
[[nodiscard]] std::optional<Pack> decode(std::span<const unsigned char> opus, std::string_view index,
                                         std::string& error);
// A sentence: its clips' sound end to end, as they are (each clip carries its breath), in [-1, 1]; empty, `missing`
// the first clip the pack lacks.
[[nodiscard]] std::vector<float> sentence(const Pack& pack, const std::vector<std::string>& ids, std::string& missing);

// The voice in use, from the window's thread.
enum class State { Ready, Loading, Unavailable };
// The pack of `language` in `voice`: ready, being decoded (started at its first use, in the background), or
// unavailable, why() saying why (no decoder, no such pack, a damaged one).
State prepare(std::string_view language, std::string_view voice);
[[nodiscard]] std::string why(std::string_view language, std::string_view voice);
// Says `ids` in `language`'s `voice`: false when it cannot (unavailable; a clip missing, said in the log), and the
// move's sound plays instead. While the pack is decoded, the sentence waits for it.
bool say(std::vector<std::string> ids, std::string_view language, std::string_view voice);
// Once a frame: the sentence waiting said once the one heard has ended and its pack is ready.
void poll();
// The sentence heard cut short, the one waiting dropped.
void hush();
// The decoding waited for and the pack's memory given back, before the program ends.
void release();

}  // namespace fcg::voice
