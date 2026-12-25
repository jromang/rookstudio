#include "clipboard_image.hpp"

#include <string>
#include <string_view>

#include <SDL3/SDL_clipboard.h>

namespace fcg {

namespace {

struct ClipboardImage {
    std::string png, bmp;
};
const void* clipboardData(void* userdata, const char* mime, std::size_t* size) {
    const auto* image = static_cast<const ClipboardImage*>(userdata);
    const auto& bytes = mime && std::string_view(mime) == "image/bmp" ? image->bmp : image->png;
    *size             = bytes.size();
    return bytes.data();
}
void clipboardCleanup(void* userdata) { delete static_cast<ClipboardImage*>(userdata); }

}  // namespace

bool copyImage(const publish::Image& image) {
    auto* data          = new ClipboardImage{publish::pngBytes(image), publish::bmpBytes(image)};
    const char* mimes[] = {"image/png", "image/bmp"};
    return SDL_SetClipboardData(clipboardData, clipboardCleanup, data, mimes, 2);
}

}  // namespace fcg
