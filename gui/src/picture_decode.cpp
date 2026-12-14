#include "picture_decode.hpp"

#include <cstring>
#include <memory>

#include <stb_image.h>  // compiled in engine_logos.cpp

#if FCG_VIDEO
extern "C" {
#    include <libavcodec/avcodec.h>
#    include <libavutil/frame.h>
#    include <libavutil/mem.h>
#    include <libswscale/swscale.h>
}
#endif

namespace fcg::picture {

namespace {

constexpr int MAX_SIDE = 4096;

#if FCG_VIDEO
std::optional<Rgba> decodeWebp(std::string_view bytes) {
    const AVCodec* codec = avcodec_find_decoder(AV_CODEC_ID_WEBP);
    if (!codec) return std::nullopt;
    struct Context {
        AVCodecContext* c = nullptr;
        AVPacket* packet  = nullptr;
        AVFrame* frame    = nullptr;
        SwsContext* sws   = nullptr;
        ~Context() {
            if (sws) sws_freeContext(sws);
            av_frame_free(&frame);
            av_packet_free(&packet);
            avcodec_free_context(&c);
        }
    } x;
    x.c      = avcodec_alloc_context3(codec);
    x.packet = av_packet_alloc();
    x.frame  = av_frame_alloc();
    if (!x.c || !x.packet || !x.frame || avcodec_open2(x.c, codec, nullptr) < 0) return std::nullopt;
    // The whole file, padded as the decoders read past the end.
    if (av_new_packet(x.packet, static_cast<int>(bytes.size())) < 0) return std::nullopt;
    std::memcpy(x.packet->data, bytes.data(), bytes.size());
    if (avcodec_send_packet(x.c, x.packet) < 0) return std::nullopt;
    if (avcodec_receive_frame(x.c, x.frame) < 0) {
        avcodec_send_packet(x.c, nullptr);  // drained: a decoder that keeps its picture until the end
        if (avcodec_receive_frame(x.c, x.frame) < 0) return std::nullopt;
    }
    const int w = x.frame->width, h = x.frame->height;
    if (w <= 0 || h <= 0 || w > MAX_SIDE || h > MAX_SIDE) return std::nullopt;
    x.sws = sws_getContext(w, h, static_cast<AVPixelFormat>(x.frame->format), w, h, AV_PIX_FMT_RGBA, SWS_BILINEAR,
                           nullptr, nullptr, nullptr);
    if (!x.sws) return std::nullopt;
    Rgba out;
    out.width  = w;
    out.height = h;
    out.pixels.assign(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4, 255);
    uint8_t* dst[4] = {out.pixels.data(), nullptr, nullptr, nullptr};
    int stride[4]   = {w * 4, 0, 0, 0};
    if (sws_scale(x.sws, x.frame->data, x.frame->linesize, 0, h, dst, stride) != h) return std::nullopt;
    return out;
}
#endif

}  // namespace

bool webpAvailable() noexcept {
#if FCG_VIDEO
    return true;
#else
    return false;
#endif
}

bool isWebp(std::string_view bytes) noexcept {
    return bytes.size() >= 12 && bytes.substr(0, 4) == "RIFF" && bytes.substr(8, 4) == "WEBP";
}

std::optional<Rgba> decode(std::string_view bytes) {
    if (bytes.empty() || bytes.size() > (64u << 20)) return std::nullopt;
    if (isWebp(bytes)) {
#if FCG_VIDEO
        return decodeWebp(bytes);
#else
        return std::nullopt;
#endif
    }
    int w = 0, h = 0, channels = 0;
    if (!stbi_info_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()), static_cast<int>(bytes.size()), &w, &h,
                               &channels) ||
        w <= 0 || h <= 0 || w > MAX_SIDE || h > MAX_SIDE)
        return std::nullopt;
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()), static_cast<int>(bytes.size()), &w, &h,
                              &channels, 4),
        &stbi_image_free);
    if (!pixels) return std::nullopt;
    Rgba out;
    out.width  = w;
    out.height = h;
    out.pixels.assign(pixels.get(), pixels.get() + static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4);
    return out;
}

}  // namespace fcg::picture
