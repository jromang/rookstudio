#pragma once

// A picture's bytes decoded into RGBA: PNG and JPEG by stb_image, WebP by FFmpeg's WebP decoder (the FIDE players'
// photos, which Lichess serves only so, #225), in the builds with FFmpeg (FCG_VIDEO).

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace fcg::picture {

struct Rgba {
    int width = 0, height = 0;
    std::vector<uint8_t> pixels;  // rows from the top, 4 bytes a pixel
};

// Whether this build decodes WebP.
[[nodiscard]] bool webpAvailable() noexcept;
// Whether the bytes are a WebP file (RIFF….WEBP).
[[nodiscard]] bool isWebp(std::string_view bytes) noexcept;
// The picture; none when the bytes are none of PNG, JPEG and WebP, or a WebP this build cannot decode, or larger than
// 4096 pixels a side.
[[nodiscard]] std::optional<Rgba> decode(std::string_view bytes);

}  // namespace fcg::picture
