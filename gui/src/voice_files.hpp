#pragma once

// The voices built into the program (#250): each pack of gui/assets/voices there at the configuration (<lang>-<voice>
// .opus and its index .json), embedded by cmake/embed_binary.cmake, with the phrasebook (tools/voices/phrasebook.json)
// whose words the interface shows; their list written at the configuration as generated/voice_files.cpp. A pack not
// made yet is not in it: the voice of that language is then unavailable, and the sounds' page says so.

#include <cstddef>
#include <span>
#include <string_view>

namespace fcg::assets {

struct VoiceFile {
    const char* language;  // the program's code: "fr", "pt", "zh"
    const char* voice;     // "m" or "f"
    const unsigned char* opus;
    const std::size_t* opus_size;
    const unsigned char* index;
    const std::size_t* index_size;
};

extern const VoiceFile voice_files[];
extern const std::size_t voice_file_count;
// The phrasebook, or nothing when the build had none.
extern const unsigned char voice_phrasebook[];
extern const std::size_t voice_phrasebook_size;

[[nodiscard]] inline std::span<const VoiceFile> voiceFiles() { return {voice_files, voice_file_count}; }
[[nodiscard]] inline std::string_view voicePhrasebook() {
    return {reinterpret_cast<const char*>(voice_phrasebook), voice_phrasebook_size};
}

}  // namespace fcg::assets
