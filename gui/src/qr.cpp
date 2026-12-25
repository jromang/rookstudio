#include "qr.hpp"

#include <algorithm>

#include <qrcodegen.hpp>

namespace fcg {

QrCode makeQr(const std::string& text) {
    QrCode out;
    try {
        // A text past ASCII says that it is UTF-8 (ECI 26): some readers take it for another encoding.
        auto segments    = qrcodegen::QrSegment::makeSegments(text.c_str());
        const bool ascii = std::all_of(text.begin(), text.end(), [](char c) { return (c & 0x80) == 0; });
        if (!ascii) segments.insert(segments.begin(), qrcodegen::QrSegment::makeEci(26));
        const auto qr = qrcodegen::QrCode::encodeSegments(segments, qrcodegen::QrCode::Ecc::MEDIUM);
        out.size      = qr.getSize();
        out.dark.resize(static_cast<std::size_t>(out.size * out.size));
        for (int y = 0; y < out.size; ++y) {
            for (int x = 0; x < out.size; ++x) out.dark[static_cast<std::size_t>(y * out.size + x)] = qr.getModule(x, y);
        }
    } catch (const qrcodegen::data_too_long&) {
        out = {};
    }
    return out;
}

}  // namespace fcg
