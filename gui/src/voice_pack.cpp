#include "voice_pack.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <future>
#include <memory>

#include <fmt/include/fmt/format.h>

#include "console.hpp"
#include "i18n.hpp"
#include "sound.hpp"
#include "voice_files.hpp"

#if FCG_VIDEO
extern "C" {
#    include <libavcodec/avcodec.h>
#    include <libavformat/avformat.h>
#    include <libavutil/channel_layout.h>
#    include <libswresample/swresample.h>
}
#endif

namespace fcg::voice {

std::vector<BuiltIn> builtIns() {
    std::vector<BuiltIn> out;
    for (const auto& f : assets::voiceFiles())
        out.push_back(
            {f.language, f.voice, {f.opus, *f.opus_size}, {reinterpret_cast<const char*>(f.index), *f.index_size}});
    return out;
}

std::optional<BuiltIn> builtIn(std::string_view language, std::string_view voice) {
    for (const auto& b : builtIns())
        if (b.language == language && b.voice == voice) return b;
    return std::nullopt;
}

std::vector<std::string> uncheckedLanguages() {
    static const auto out = [] {
        std::vector<std::string> languages;
        for (const auto& b : builtIns()) {
            std::string error;
            const auto index = readIndex(b.index, error);
            if (index && !index->checked &&
                std::find(languages.begin(), languages.end(), b.language) == languages.end())
                languages.emplace_back(b.language);
        }
        return languages;
    }();
    return out;
}

const std::map<std::string, std::string, std::less<>>& words(std::string_view language) {
    static std::map<std::string, std::map<std::string, std::string, std::less<>>, std::less<>> made;
    if (const auto it = made.find(language); it != made.end()) return it->second;
    auto& w         = made[std::string(language)];
    const auto text = assets::voicePhrasebook();
    if (text.empty()) return w;
    try {
        const auto book   = nlohmann::json::parse(text);
        const auto& langs = book.at("languages");
        if (const auto lang = langs.find(std::string(language)); lang != langs.end())
            for (auto& [id, said] : phrasebookClips(*lang)) w.emplace(std::move(id), std::move(said));
    } catch (const nlohmann::json::exception&) {
        w.clear();
    }
    return w;
}

std::vector<float> sentence(const Pack& pack, const std::vector<std::string>& ids, std::string& missing) {
    std::vector<float> out;
    for (const auto& id : ids) {
        const auto it = pack.index.clips.find(id);
        if (it == pack.index.clips.end()) {
            missing = id;
            return {};
        }
        const auto first = std::min(pack.samples.size(), static_cast<std::size_t>(it->second.first) * RATE / 1000);
        const auto last  = std::min(pack.samples.size(), static_cast<std::size_t>(it->second.second) * RATE / 1000);
        if (last <= first) {
            missing = id;
            return {};
        }
        for (auto i = first; i < last; ++i) out.push_back(static_cast<float>(pack.samples[i]) / 32768.0f);
    }
    return out;
}

#if FCG_VIDEO

bool decodes() { return true; }

namespace {

// The embedded stream, read by FFmpeg through callbacks of ours.
struct Reader {
    std::span<const unsigned char> data;
    std::size_t at = 0;
};

int readPacket(void* opaque, uint8_t* buf, int size) {
    auto& r = *static_cast<Reader*>(opaque);
    if (r.at >= r.data.size()) return AVERROR_EOF;
    const auto n = std::min(static_cast<std::size_t>(size), r.data.size() - r.at);
    std::memcpy(buf, r.data.data() + r.at, n);
    r.at += n;
    return static_cast<int>(n);
}

int64_t seekPacket(void* opaque, int64_t offset, int whence) {
    auto& r = *static_cast<Reader*>(opaque);
    if (whence & AVSEEK_SIZE) return static_cast<int64_t>(r.data.size());
    int64_t to = offset;
    if ((whence & 3) == SEEK_CUR) to += static_cast<int64_t>(r.at);
    if ((whence & 3) == SEEK_END) to += static_cast<int64_t>(r.data.size());
    if (to < 0 || to > static_cast<int64_t>(r.data.size())) return -1;
    r.at = static_cast<std::size_t>(to);
    return to;
}

std::string avError(int code) {
    char text[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(code, text, sizeof text);
    return text;
}

// What FFmpeg allocated, freed in its order whatever the way out.
struct Decoding {
    AVIOContext* io      = nullptr;
    AVFormatContext* fmt = nullptr;
    AVCodecContext* dec  = nullptr;
    SwrContext* swr      = nullptr;
    AVPacket* packet     = nullptr;
    AVFrame* frame       = nullptr;
    ~Decoding() {
        av_frame_free(&frame);
        av_packet_free(&packet);
        swr_free(&swr);
        avcodec_free_context(&dec);
        avformat_close_input(&fmt);
        if (io) av_freep(&io->buffer);
        avio_context_free(&io);
    }
};

}  // namespace

std::optional<Pack> decode(std::span<const unsigned char> opus, std::string_view index_json, std::string& error) {
    auto index = readIndex(index_json, error);
    if (!index) return std::nullopt;
    Reader reader{opus};
    Decoding d;
    av_log_set_level(AV_LOG_QUIET);
    constexpr int BUFFER = 16384;
    auto* buffer         = static_cast<unsigned char*>(av_malloc(BUFFER));
    d.io                 = avio_alloc_context(buffer, BUFFER, 0, &reader, readPacket, nullptr, seekPacket);
    d.fmt                = avformat_alloc_context();
    if (!d.io || !d.fmt) {
        if (!d.io) av_free(buffer);
        error = "out of memory";
        return std::nullopt;
    }
    d.fmt->pb = d.io;
    d.fmt->flags |= AVFMT_FLAG_CUSTOM_IO;
    if (const int r = avformat_open_input(&d.fmt, nullptr, av_find_input_format("ogg"), nullptr); r < 0) {
        error = fmt::format("its sound is not an Ogg stream ({})", avError(r));
        return std::nullopt;
    }
    if (const int r = avformat_find_stream_info(d.fmt, nullptr); r < 0) {
        error = fmt::format("its sound cannot be read ({})", avError(r));
        return std::nullopt;
    }
    const int stream     = av_find_best_stream(d.fmt, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    const AVCodec* codec = stream >= 0 ? avcodec_find_decoder(d.fmt->streams[stream]->codecpar->codec_id) : nullptr;
    if (!codec || !(d.dec = avcodec_alloc_context3(codec)) ||
        avcodec_parameters_to_context(d.dec, d.fmt->streams[stream]->codecpar) < 0 ||
        avcodec_open2(d.dec, codec, nullptr) < 0) {
        error = "its sound is not Opus that can be decoded";
        return std::nullopt;
    }
    AVChannelLayout mono = AV_CHANNEL_LAYOUT_MONO;
    if (swr_alloc_set_opts2(&d.swr, &mono, AV_SAMPLE_FMT_S16, RATE, &d.dec->ch_layout, d.dec->sample_fmt,
                            d.dec->sample_rate, 0, nullptr) < 0 ||
        swr_init(d.swr) < 0) {
        error = "its sound cannot be converted";
        return std::nullopt;
    }
    d.packet = av_packet_alloc();
    d.frame  = av_frame_alloc();
    if (!d.packet || !d.frame) {
        error = "out of memory";
        return std::nullopt;
    }
    Pack pack;
    pack.index = std::move(*index);
    // The pack's length known from its last clip: the samples reserved once.
    int last_ms = 0;
    for (const auto& [id, span] : pack.index.clips) last_ms = std::max(last_ms, span.second);
    pack.samples.reserve(static_cast<std::size_t>(last_ms + pack.index.gap_ms + 100) * RATE / 1000);
    const auto convert = [&](const AVFrame* f) {
        const int room = swr_get_out_samples(d.swr, f ? f->nb_samples : 0);
        if (room <= 0) return;
        const auto at = pack.samples.size();
        pack.samples.resize(at + static_cast<std::size_t>(room));
        auto* out   = reinterpret_cast<uint8_t*>(pack.samples.data() + at);
        const int n = swr_convert(d.swr, &out, room, f ? const_cast<const uint8_t**>(f->extended_data) : nullptr,
                                  f ? f->nb_samples : 0);
        pack.samples.resize(at + static_cast<std::size_t>(std::max(0, n)));
    };
    const auto drain = [&] {
        while (avcodec_receive_frame(d.dec, d.frame) >= 0) {
            convert(d.frame);
            av_frame_unref(d.frame);
        }
    };
    while (av_read_frame(d.fmt, d.packet) >= 0) {
        if (d.packet->stream_index == stream && avcodec_send_packet(d.dec, d.packet) >= 0) drain();
        av_packet_unref(d.packet);
    }
    avcodec_send_packet(d.dec, nullptr);
    drain();
    convert(nullptr);  // what the resampler still holds
    pack.samples.shrink_to_fit();
    if (pack.samples.size() < static_cast<std::size_t>(last_ms) * RATE / 1000) {
        error = fmt::format("its sound ends at {:.1f} s, before its last clip ({:.1f} s)", pack.seconds(),
                            last_ms / 1000.0);
        return std::nullopt;
    }
    return pack;
}

#else

bool decodes() { return false; }

std::optional<Pack> decode(std::span<const unsigned char>, std::string_view index, std::string& error) {
    if (readIndex(index, error)) error = "this build has no Opus decoder (built without FCG_VIDEO)";
    return std::nullopt;
}

#endif

// ---------------------------------------------------------------------------
// The voice in use

namespace {

// A pack decoded in the background, or why it was not.
struct Loaded {
    std::shared_ptr<const Pack> pack;
    std::string error;
};

struct Speaker {
    std::string language, voice;  // the pack wanted last
    std::shared_ptr<const Pack> pack;
    std::future<Loaded> loading;
    std::string error;  // why the pack of language-voice cannot be had
    // The sentence waiting for the one heard to end, or for the pack: its clips.
    std::optional<std::vector<std::string>> waiting;
};

Speaker& speaker() {
    static Speaker s;
    return s;
}

std::string languageName(std::string_view code) {
    const auto name = i18n::nameOf(code);
    return name.empty() ? std::string(code) : name;
}

// The pack decoded once its task has ended.
void settle(Speaker& s) {
    if (!s.loading.valid() || s.loading.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    auto loaded = s.loading.get();
    s.pack      = std::move(loaded.pack);
    s.error     = std::move(loaded.error);
    if (!s.pack) {
        s.waiting.reset();
        Console::instance().add(
            trf("The moves are not said in {}: its voice could not be read ({}). They keep their sounds.",
                languageName(s.language), s.error),
            true);
    }
}

}  // namespace

State prepare(std::string_view language, std::string_view voice) {
    auto& s = speaker();
    if (s.language != language || s.voice != voice) {
        // Another pack: the one decoded let go of (one at a time), the one being decoded waited for first.
        if (s.loading.valid()) s.loading.wait();
        s.loading = {};
        s.pack.reset();
        s.waiting.reset();
        s.error.clear();
        s.language = language;
        s.voice    = voice;
    }
    settle(s);
    if (s.pack) return State::Ready;
    if (s.loading.valid()) return State::Loading;
    if (!s.error.empty()) return State::Unavailable;
    const auto pack = builtIn(language, voice);
    if (!decodes() || !pack) {
        s.error = !decodes() ? "no decoder" : "no pack";
        return State::Unavailable;
    }
    // Decoded in the background: a pack is a few minutes of sound.
    s.loading = std::async(std::launch::async, [b = *pack] {
        Loaded loaded;
        if (auto p = decode(b.opus, b.index, loaded.error)) loaded.pack = std::make_shared<const Pack>(std::move(*p));
        return loaded;
    });
    return State::Loading;
}

std::string why(std::string_view language, std::string_view voice) {
    const auto name  = languageName(language);
    const bool woman = voice == WOMAN;
    if (!decodes())
        return TR(
            "This build of RookStudio cannot decode the voices (built without FFmpeg): the moves keep their "
            "sounds.");
    if (!builtIn(language, voice))
        return woman ? trf("This build has no woman's voice in {}: the moves keep their sounds.", name)
                     : trf("This build has no man's voice in {}: the moves keep their sounds.", name);
    auto& s = speaker();
    if (s.language == language && s.voice == voice && !s.loading.valid() && !s.pack && !s.error.empty())
        return trf("The voice in {} could not be read ({}): the moves keep their sounds.", name, s.error);
    return {};
}

bool say(std::vector<std::string> ids, std::string_view language, std::string_view voice) {
    if (ids.empty() || prepare(language, voice) == State::Unavailable) return false;
    auto& s = speaker();
    if (s.pack) {
        std::string missing;
        if (sentence(*s.pack, ids, missing).empty()) {
            Console::instance().add(
                trf("A move is not said: the voice in {} has no clip “{}”.", languageName(language), missing), true);
            return false;
        }
    }
    s.waiting = std::move(ids);  // said by poll(), at once when nothing is heard
    poll();
    return true;
}

void poll() {
    auto& s = speaker();
    if (!s.waiting) return;
    settle(s);
    if (!s.pack || sound::speaking() > 0.0) return;
    std::string missing;
    const auto samples = sentence(*s.pack, *s.waiting, missing);
    s.waiting.reset();
    sound::speak(samples, RATE);
}

void hush() {
    speaker().waiting.reset();
    sound::hush();
}

void release() {
    auto& s = speaker();
    if (s.loading.valid()) s.loading.wait();
    s.loading = {};
    s.pack.reset();
    s.waiting.reset();
}

}  // namespace fcg::voice
