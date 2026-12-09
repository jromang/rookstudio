#include "video_player.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_init.h>

#include <fmt/include/fmt/format.h>

#include "i18n.hpp"

#if FCG_VIDEO
extern "C" {
#    include <libavcodec/avcodec.h>
#    include <libavfilter/avfilter.h>
#    include <libavfilter/buffersink.h>
#    include <libavfilter/buffersrc.h>
#    include <libavformat/avformat.h>
#    include <libavutil/channel_layout.h>
#    include <libavutil/opt.h>
#    include <libswscale/swscale.h>
}
#endif

namespace fcg::video {

namespace {

using Clock = std::chrono::steady_clock;

constexpr int RATE           = 48000;  // the sound's samples per second, stereo
constexpr int MAX_WIDTH      = 1920;   // the widest picture made
constexpr std::size_t AHEAD  = 3;      // pictures decoded ahead of the one shown
constexpr double SOUND_AHEAD = 0.25;   // seconds of sound put ahead of what is heard

std::string pathText(const std::filesystem::path& p) {
    const auto u8 = p.u8string();
    return std::string(u8.begin(), u8.end());
}

// The system's default sound device.
class DeviceSink final : public AudioSink {
   public:
    ~DeviceSink() override {
        if (!stream_) return;
        SDL_DestroyAudioStream(stream_);  // and the device it opened
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    bool open() override {
        if (stream_) return true;
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
        const SDL_AudioSpec spec{SDL_AUDIO_F32, 2, RATE};
        stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!stream_) {
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            return false;
        }
        return true;  // its device paused until played
    }
    void put(const float* samples, int frames) override {
        SDL_PutAudioStreamData(stream_, samples, frames * 2 * static_cast<int>(sizeof(float)));
    }
    double queued() const override {
        return static_cast<double>(SDL_GetAudioStreamQueued(stream_)) / (RATE * 2.0 * sizeof(float));
    }
    void pause(bool paused) override {
        if (paused)
            SDL_PauseAudioStreamDevice(stream_);
        else
            SDL_ResumeAudioStreamDevice(stream_);
    }
    void clear() override { SDL_ClearAudioStream(stream_); }

   private:
    SDL_AudioStream* stream_ = nullptr;
};

// Takes the sound at the wall clock's pace, as a device would, and plays nothing.
class SilentSink final : public AudioSink {
   public:
    bool open() override { return true; }
    void put(const float*, int frames) override {
        settle();
        queued_ += static_cast<double>(frames) / RATE;
    }
    double queued() const override {
        settle();
        return queued_;
    }
    void pause(bool paused) override {
        settle();
        paused_ = paused;
    }
    void clear() override {
        settle();
        queued_ = 0;
    }

   private:
    // What was heard since the last call taken off.
    void settle() const {
        const auto now = Clock::now();
        if (!paused_) queued_ = std::max(0.0, queued_ - std::chrono::duration<double>(now - last_).count());
        last_ = now;
    }
    mutable double queued_          = 0;
    mutable Clock::time_point last_ = Clock::now();
    bool paused_                    = true;
};

}  // namespace

std::unique_ptr<AudioSink> deviceSink() { return std::make_unique<DeviceSink>(); }
std::unique_ptr<AudioSink> silentSink() { return std::make_unique<SilentSink>(); }

std::string clockText(double seconds) {
    const auto s = static_cast<long long>(std::max(0.0, std::floor(seconds + 1e-6)));
    if (s >= 3600) return fmt::format("{}:{:02}:{:02}", s / 3600, s / 60 % 60, s % 60);
    return fmt::format("{}:{:02}", s / 60, s % 60);
}

#if FCG_VIDEO

bool available() { return true; }

namespace {

std::string avError(int code) {
    char text[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(code, text, sizeof text);
    return text;
}

// The file opened and its streams found: shared by probe() and Player::open().
struct Opened {
    AVFormatContext* fmt = nullptr;
    int video = -1, audio = -1;
    const AVCodec* video_codec = nullptr;
    const AVCodec* audio_codec = nullptr;
    Info info;
    std::string audio_problem;  // a sound it cannot decode: the pictures play without it
    ~Opened() {
        if (fmt) avformat_close_input(&fmt);
    }
};

bool openFile(const std::filesystem::path& file, Opened& o, std::string& error) {
    const auto name = pathText(file);
    std::error_code ec;
    if (!std::filesystem::is_regular_file(file, ec)) {
        error = trf("The video “{}” is not there.", name);
        return false;
    }
    av_log_set_level(AV_LOG_QUIET);
    if (const int r = avformat_open_input(&o.fmt, name.c_str(), nullptr, nullptr); r < 0) {
        error = trf("“{}” cannot be read as a video ({}). RookStudio reads MP4, MOV, MKV, WebM and Ogg files.", name,
                    avError(r));
        return false;
    }
    if (const int r = avformat_find_stream_info(o.fmt, nullptr); r < 0) {
        error = trf("“{}” cannot be read as a video ({}).", name, avError(r));
        return false;
    }
    o.video = av_find_best_stream(o.fmt, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    o.audio = av_find_best_stream(o.fmt, AVMEDIA_TYPE_AUDIO, -1, o.video, nullptr, 0);
    if (o.video < 0 && o.audio < 0) {
        error = trf("“{}” holds neither pictures nor sound that RookStudio can find.", name);
        return false;
    }
    if (o.video >= 0) {
        const auto* par    = o.fmt->streams[o.video]->codecpar;
        o.info.video_codec = avcodec_get_name(par->codec_id);
        o.info.width       = par->width;
        o.info.height      = par->height;
        o.video_codec      = avcodec_find_decoder(par->codec_id);
        if (!o.video_codec) {
            error =
                trf("The pictures of “{}” are in {}, which RookStudio does not decode: it plays H.264, HEVC, VP8, "
                    "VP9 and AV1. A video converter can make another copy in one of them.",
                    name, o.info.video_codec);
            return false;
        }
    }
    if (o.audio >= 0) {
        const auto* par    = o.fmt->streams[o.audio]->codecpar;
        o.info.audio_codec = avcodec_get_name(par->codec_id);
        o.audio_codec      = avcodec_find_decoder(par->codec_id);
        if (!o.audio_codec) {
            o.audio_problem =
                trf("Its sound is in {}, which RookStudio does not decode (it plays AAC, MP3, Opus, "
                    "Vorbis and FLAC): the pictures play without it.",
                    o.info.audio_codec);
            o.audio = -1;
        }
    }
    if (o.fmt->duration != AV_NOPTS_VALUE && o.fmt->duration > 0) {
        o.info.duration = static_cast<double>(o.fmt->duration) / AV_TIME_BASE;
    } else {
        const int s    = o.video >= 0 ? o.video : o.audio;
        const auto* st = o.fmt->streams[s];
        if (st->duration != AV_NOPTS_VALUE && st->duration > 0) o.info.duration = st->duration * av_q2d(st->time_base);
    }
    return true;
}

}  // namespace

std::optional<Info> probe(const std::filesystem::path& file, std::string& error) {
    Opened o;
    if (!openFile(file, o, error)) return std::nullopt;
    return o.info;
}

struct Player::Impl {
    std::unique_ptr<AudioSink> sink;
    bool sink_open = false;  // the sound is played: it is the clock

    // The thread's own, once open() has made them.
    AVFormatContext* fmt = nullptr;
    AVCodecContext* vdec = nullptr;
    AVCodecContext* adec = nullptr;
    int vs = -1, as = -1;
    double start    = 0;  // the file's first time, taken off every time shown
    SwsContext* sws = nullptr;
    int sws_w = 0, sws_h = 0, sws_out_w = 0, sws_out_h = 0, sws_fmt = -1;
    AVFilterGraph* graph = nullptr;
    AVFilterContext* src = nullptr;
    AVFilterContext* out = nullptr;
    double graph_rate    = 0;
    bool graph_dirty     = true;
    std::deque<AVPacket*> vpackets, apackets;
    bool read_eof = false, vflushed = false, aflushed = false, vdone = false, adone = false;
    double skip_until = -1;  // after a seek: what comes before is decoded, not shown nor heard
    AVFrame* vframe   = nullptr;
    AVFrame* aframe   = nullptr;
    AVFrame* filtered = nullptr;
    std::thread thread;

    // Shared with the window, under `m`.
    mutable std::mutex m;
    std::condition_variable cv;
    bool stop = false, open = false, playing_ = false, seek_pending = false, first_pending = false;
    bool eof = false, ended_ = false, audio_done = false;
    double seek_to = 0, rate_ = 1.0, duration_ = 0;
    int max_width = 640;
    std::deque<Frame> frames;
    Frame current;
    uint64_t current_serial = 0;
    // The clock: the wall's (base, and when it started), or the sound's (where the sound put starts, and how much).
    double clock_base            = 0;
    Clock::time_point clock_wall = Clock::now();
    double audio_base = 0, audio_pushed = 0;
    bool audio_started = false;
    std::string problem;
    Info info;
    std::atomic<uint64_t> decoded{0}, dropped{0};

    [[nodiscard]] bool soundClock() const { return sink_open && as >= 0 && !audio_done; }

    // The time now, under `m`.
    [[nodiscard]] double timeLocked() const {
        double t = clock_base;
        if (soundClock()) {
            if (audio_started) t = audio_base + std::max(0.0, audio_pushed - sink->queued()) * rate_;
        } else if (playing_) {
            t = clock_base + std::chrono::duration<double>(Clock::now() - clock_wall).count() * rate_;
        }
        return std::clamp(t, 0.0, duration_ > 0 ? duration_ : t);
    }

    // The wall clock made to start again from the time now (a pause, a rate, the sound ended).
    void rebaseLocked() {
        clock_base = timeLocked();
        clock_wall = Clock::now();
    }

    void freeAll() {
        for (auto* p : vpackets) av_packet_free(&p);
        for (auto* p : apackets) av_packet_free(&p);
        vpackets.clear();
        apackets.clear();
        if (graph) avfilter_graph_free(&graph);
        if (sws) sws_freeContext(sws);
        sws = nullptr;
        if (vdec) avcodec_free_context(&vdec);
        if (adec) avcodec_free_context(&adec);
        if (fmt) avformat_close_input(&fmt);
        if (vframe) av_frame_free(&vframe);
        if (aframe) av_frame_free(&aframe);
        if (filtered) av_frame_free(&filtered);
    }

    [[nodiscard]] double timeOf(const AVFrame* f, int stream) const {
        int64_t pts = f->best_effort_timestamp;
        if (pts == AV_NOPTS_VALUE) pts = f->pts;
        if (pts == AV_NOPTS_VALUE) return -1;
        return pts * av_q2d(fmt->streams[stream]->time_base) - start;
    }

    // One packet read into its stream's queue; false at the file's end.
    bool readPacket() {
        if (read_eof) return false;
        AVPacket* p = av_packet_alloc();
        const int r = av_read_frame(fmt, p);
        if (r < 0) {
            av_packet_free(&p);
            read_eof = true;
            return false;
        }
        if (p->stream_index == vs)
            vpackets.push_back(p);
        else if (p->stream_index == as && sink_open)
            apackets.push_back(p);
        else
            av_packet_free(&p);
        return true;
    }

    // A packet for the decoder, read when its queue is empty; the decoder flushed once at the file's end.
    void feed(AVCodecContext* dec, std::deque<AVPacket*>& queue, bool& flushed) {
        while (queue.empty() && readPacket()) {
        }
        if (!queue.empty()) {
            AVPacket* p = queue.front();
            // Decoding forward to a time sought: the pictures nothing refers to, well before it, are not decoded.
            if (dec == vdec) {
                const bool skip = skip_until >= 0 && p->pts != AV_NOPTS_VALUE &&
                                  p->pts * av_q2d(fmt->streams[vs]->time_base) - start < skip_until - 0.3;
                dec->skip_frame = skip ? AVDISCARD_NONREF : AVDISCARD_DEFAULT;
            }
            const int r = avcodec_send_packet(dec, p);
            if (r == AVERROR(EAGAIN)) return;  // frames to take first
            queue.pop_front();
            av_packet_free(&p);
        } else if (!flushed) {
            avcodec_send_packet(dec, nullptr);
            flushed = true;
        }
    }

    // The next picture decoded: shown at once after a seek, queued otherwise (made RGBA unless already late). False
    // when there is none left.
    bool stepVideo() {
        while (true) {
            const int r = avcodec_receive_frame(vdec, vframe);
            if (r == AVERROR(EAGAIN)) {
                if (vflushed) {
                    vdone = true;
                    return false;
                }
                feed(vdec, vpackets, vflushed);
                continue;
            }
            if (r < 0) {
                vdone = true;
                return false;
            }
            ++decoded;
            const double t = timeOf(vframe, vs);
            const double duration =
                vframe->duration > 0 ? vframe->duration * av_q2d(fmt->streams[vs]->time_base) : 1.0 / 30;
            if (skip_until >= 0 && t + duration <= skip_until + 1e-3) {
                av_frame_unref(vframe);
                continue;  // before the time sought
            }
            bool first = false, late = false;
            int width = 0;
            {
                std::lock_guard lock(m);
                first = first_pending;
                late  = !first && playing_ && t < timeLocked() - 0.15;
                width = max_width;
            }
            skip_until = -1;
            if (late) {
                ++dropped;
                av_frame_unref(vframe);
                return true;
            }
            Frame f;
            f.time = std::max(0.0, t);
            convert(vframe, width, f);
            av_frame_unref(vframe);
            std::lock_guard lock(m);
            if (first) {
                current       = std::move(f);
                first_pending = false;
                ++current_serial;
            } else {
                frames.push_back(std::move(f));
            }
            return true;
        }
    }

    void convert(const AVFrame* src_frame, int width, Frame& f) {
        const int sw = src_frame->width, sh = src_frame->height;
        int w = std::clamp(std::min(width, sw), 16, MAX_WIDTH);
        int h = std::max(2, static_cast<int>(std::lround(static_cast<double>(sh) * w / std::max(1, sw))));
        w &= ~1;
        h &= ~1;
        if (!sws || sws_w != sw || sws_h != sh || sws_fmt != src_frame->format || sws_out_w != w || sws_out_h != h) {
            if (sws) sws_freeContext(sws);
            sws   = sws_getContext(sw, sh, static_cast<AVPixelFormat>(src_frame->format), w, h, AV_PIX_FMT_RGBA,
                                   SWS_BILINEAR, nullptr, nullptr, nullptr);
            sws_w = sw, sws_h = sh, sws_fmt = src_frame->format, sws_out_w = w, sws_out_h = h;
        }
        if (!sws) return;
        f.width  = w;
        f.height = h;
        f.rgba.assign(static_cast<std::size_t>(w) * h * 4, 0);
        uint8_t* dst[4] = {f.rgba.data(), nullptr, nullptr, nullptr};
        int stride[4]   = {w * 4, 0, 0, 0};
        sws_scale(sws, src_frame->data, src_frame->linesize, 0, sh, dst, stride);
    }

    // The sound's filters: at the rate (atempo keeps the pitch), then 48 kHz stereo floats.
    bool makeGraph(double rate) {
        if (graph) avfilter_graph_free(&graph);
        graph = avfilter_graph_alloc();
        if (!graph) return false;
        char layout[64] = {};
        if (adec->ch_layout.order == AV_CHANNEL_ORDER_UNSPEC)
            av_channel_layout_default(&adec->ch_layout, adec->ch_layout.nb_channels);
        av_channel_layout_describe(&adec->ch_layout, layout, sizeof layout);
        const auto args =
            fmt::format("time_base=1/{}:sample_rate={}:sample_fmt={}:channel_layout={}", adec->sample_rate,
                        adec->sample_rate, av_get_sample_fmt_name(adec->sample_fmt), layout);
        if (avfilter_graph_create_filter(&src, avfilter_get_by_name("abuffer"), "in", args.c_str(), nullptr, graph) <
                0 ||
            avfilter_graph_create_filter(&out, avfilter_get_by_name("abuffersink"), "out", nullptr, nullptr, graph) < 0)
            return false;
        AVFilterInOut* outs = avfilter_inout_alloc();
        AVFilterInOut* ins  = avfilter_inout_alloc();
        outs->name          = av_strdup("in");
        outs->filter_ctx    = src;
        outs->pad_idx       = 0;
        outs->next          = nullptr;
        ins->name           = av_strdup("out");
        ins->filter_ctx     = out;
        ins->pad_idx        = 0;
        ins->next           = nullptr;
        std::string chain;
        if (std::abs(rate - 1.0) > 1e-3) chain = fmt::format("atempo={:.3f},", rate);
        chain += fmt::format("aresample={},aformat=sample_fmts=flt:sample_rates={}:channel_layouts=stereo", RATE, RATE);
        const bool ok = avfilter_graph_parse_ptr(graph, chain.c_str(), &ins, &outs, nullptr) >= 0 &&
                        avfilter_graph_config(graph, nullptr) >= 0;
        avfilter_inout_free(&ins);
        avfilter_inout_free(&outs);
        graph_rate  = rate;
        graph_dirty = false;
        return ok;
    }

    // The next sound decoded, filtered and put into the sink. False when there is none left.
    bool stepAudio() {
        double rate = 1;
        bool dirty  = false;
        {
            std::lock_guard lock(m);
            rate  = rate_;
            dirty = graph_dirty;
        }
        if (!graph || dirty || std::abs(rate - graph_rate) > 1e-3) {
            if (!makeGraph(rate)) {
                std::lock_guard lock(m);
                problem    = TR("The video's sound cannot be played: the pictures play without it.");
                audio_done = true;
                rebaseLocked();
                return false;
            }
        }
        while (true) {
            const int r = avcodec_receive_frame(adec, aframe);
            if (r == AVERROR(EAGAIN)) {
                if (aflushed) {
                    adone = true;
                    return false;
                }
                feed(adec, apackets, aflushed);
                continue;
            }
            if (r < 0) {
                adone = true;
                return false;
            }
            const double t   = timeOf(aframe, as);
            const double len = static_cast<double>(aframe->nb_samples) / std::max(1, aframe->sample_rate);
            if (skip_until >= 0 && t >= 0 && t + len <= skip_until) {
                av_frame_unref(aframe);
                continue;  // before the time sought
            }
            {
                std::lock_guard lock(m);
                if (!audio_started) {
                    audio_base    = t >= 0 ? std::max(0.0, t) : clock_base;
                    audio_pushed  = 0;
                    audio_started = true;
                }
            }
            if (av_buffersrc_add_frame(src, aframe) < 0) {  // takes the frame's data, unreferenced
                av_frame_unref(aframe);
                return true;
            }
            while (av_buffersink_get_frame(out, filtered) >= 0) {
                std::lock_guard lock(m);
                sink->put(reinterpret_cast<const float*>(filtered->data[0]), filtered->nb_samples);
                audio_pushed += static_cast<double>(filtered->nb_samples) / RATE;
                av_frame_unref(filtered);
            }
            return true;
        }
    }

    // To `target`: the key picture before it, the decoders emptied, what was waiting dropped.
    void doSeek(double target) {
        const auto ts = static_cast<int64_t>((target + start) * AV_TIME_BASE);
        avformat_seek_file(fmt, -1, INT64_MIN, ts, ts, 0);
        for (auto* p : vpackets) av_packet_free(&p);
        for (auto* p : apackets) av_packet_free(&p);
        vpackets.clear();
        apackets.clear();
        if (vdec) avcodec_flush_buffers(vdec);
        if (adec) avcodec_flush_buffers(adec);
        read_eof = vflushed = aflushed = vdone = adone = false;
        graph_dirty                                    = true;
        skip_until                                     = target;
        std::lock_guard lock(m);
        frames.clear();
        clock_base    = target;
        clock_wall    = Clock::now();
        audio_base    = target;
        audio_pushed  = 0;
        audio_started = false;
        audio_done    = false;
        eof           = false;
        ended_        = false;
        first_pending = vs >= 0;
        if (sink_open) sink->clear();
    }

    void run() {
        while (true) {
            bool seek = false, want_video = false, want_audio = false;
            double target = 0;
            {
                std::unique_lock lock(m);
                const auto work = [&] {
                    if (stop || seek_pending) return true;
                    want_video = vs >= 0 && !vdone && (first_pending || (playing_ && frames.size() < AHEAD));
                    want_audio = playing_ && soundClock() && !adone && sink->queued() < SOUND_AHEAD;
                    return want_video || want_audio;
                };
                cv.wait_for(lock, std::chrono::milliseconds(10), work);
                if (stop) return;
                if (seek_pending) {
                    seek         = true;
                    target       = seek_to;
                    seek_pending = false;
                } else {
                    // Pictures the window did not take in time (folded, hidden), a later one due: never shown, they
                    // make room.
                    const double now = timeLocked();
                    while (playing_ && frames.size() > 1 && frames[1].time <= now) {
                        frames.pop_front();
                        ++dropped;
                    }
                    // The sound over (it may end before the pictures): the wall clock carries on from it.
                    if (adone && soundClock() && sink->queued() <= 0.0) {
                        rebaseLocked();
                        audio_done = true;
                    }
                    // The end: everything decoded, the clock at the last of it.
                    eof = (vs < 0 || vdone) && (!soundClock() || adone);
                    if (eof && playing_ && (duration_ <= 0 || timeLocked() >= duration_ - 0.05)) {
                        clock_base = duration_ > 0 ? duration_ : timeLocked();
                        playing_   = false;
                        ended_     = true;
                        if (sink_open) sink->pause(true);
                    }
                    want_video = vs >= 0 && !vdone && (first_pending || (playing_ && frames.size() < AHEAD));
                    want_audio = playing_ && soundClock() && !adone && sink->queued() < SOUND_AHEAD;
                }
            }
            if (seek) {
                doSeek(target);
                continue;
            }
            if (want_audio) stepAudio();
            if (want_video) stepVideo();
        }
    }
};

Player::Player(std::unique_ptr<AudioSink> sink) : impl_(std::make_unique<Impl>()) {
    impl_->sink = sink ? std::move(sink) : deviceSink();
}

Player::~Player() { close(); }

bool Player::open(const std::filesystem::path& file, std::string& error) {
    close();
    auto& d = *impl_;
    Opened o;
    if (!openFile(file, o, error)) return false;
    d.vs            = o.video;
    d.as            = o.audio;
    d.start         = o.fmt->start_time != AV_NOPTS_VALUE ? static_cast<double>(o.fmt->start_time) / AV_TIME_BASE : 0.0;
    const auto make = [&](int stream, const AVCodec* codec, bool video) -> AVCodecContext* {
        AVCodecContext* c = avcodec_alloc_context3(codec);
        if (!c) return nullptr;
        avcodec_parameters_to_context(c, o.fmt->streams[stream]->codecpar);
        c->pkt_timebase = o.fmt->streams[stream]->time_base;
        if (video) {
            c->thread_count = 2;
            c->thread_type  = FF_THREAD_FRAME | FF_THREAD_SLICE;
        }
        if (avcodec_open2(c, codec, nullptr) < 0) avcodec_free_context(&c);
        return c;
    };
    if (d.vs >= 0 && !(d.vdec = make(d.vs, o.video_codec, true))) {
        error = trf("The pictures of “{}” cannot be decoded ({}).", pathText(file), o.info.video_codec);
        return false;
    }
    d.problem = o.audio_problem;
    if (d.as >= 0 && !(d.adec = make(d.as, o.audio_codec, false))) {
        d.problem = trf("Its sound ({}) cannot be decoded: the pictures play without it.", o.info.audio_codec);
        d.as      = -1;
    }
    d.sink_open = d.as >= 0 && d.sink->open();
    if (d.sink_open) d.sink->pause(true);
    d.fmt           = o.fmt;
    o.fmt           = nullptr;
    d.vframe        = av_frame_alloc();
    d.aframe        = av_frame_alloc();
    d.filtered      = av_frame_alloc();
    d.info          = o.info;
    d.duration_     = o.info.duration;
    d.stop          = false;
    d.playing_      = false;
    d.ended_        = false;
    d.eof           = false;
    d.audio_done    = false;
    d.audio_started = false;
    d.clock_base    = 0;
    d.rate_         = 1.0;
    d.frames.clear();
    d.current       = {};
    d.first_pending = d.vs >= 0;
    d.seek_pending  = false;
    d.read_eof = d.vflushed = d.aflushed = d.vdone = d.adone = false;
    d.skip_until                                             = -1;
    d.graph_dirty                                            = true;
    d.decoded                                                = 0;
    d.dropped                                                = 0;
    d.open                                                   = true;
    d.thread                                                 = std::thread([&d] { d.run(); });
    return true;
}

void Player::close() {
    auto& d = *impl_;
    {
        std::lock_guard lock(d.m);
        if (!d.open) return;
        d.stop = true;
    }
    d.cv.notify_all();
    if (d.thread.joinable()) d.thread.join();
    std::lock_guard lock(d.m);
    if (d.sink_open) {
        d.sink->pause(true);
        d.sink->clear();
    }
    d.freeAll();
    d.open     = false;
    d.playing_ = false;
    d.frames.clear();
    d.current = {};
}

bool Player::isOpen() const {
    std::lock_guard lock(impl_->m);
    return impl_->open;
}

void Player::play() {
    auto& d      = *impl_;
    bool restart = false;
    {
        std::lock_guard lock(d.m);
        if (!d.open || d.playing_) return;
        restart = d.ended_;
    }
    if (restart) seek(0);
    {
        std::lock_guard lock(d.m);
        d.playing_   = true;
        d.ended_     = false;
        d.clock_wall = Clock::now();
        if (d.sink_open) d.sink->pause(false);
    }
    d.cv.notify_all();
}

void Player::pause() {
    auto& d = *impl_;
    std::lock_guard lock(d.m);
    if (!d.open || !d.playing_) return;
    d.rebaseLocked();
    d.playing_ = false;
    if (d.sink_open) d.sink->pause(true);
}

bool Player::playing() const {
    std::lock_guard lock(impl_->m);
    return impl_->playing_;
}

void Player::seek(double seconds) {
    auto& d = *impl_;
    {
        std::lock_guard lock(d.m);
        if (!d.open) return;
        d.seek_to       = std::clamp(seconds, 0.0, d.duration_ > 0 ? std::max(0.0, d.duration_ - 0.05) : seconds);
        d.seek_pending  = true;
        d.clock_base    = d.seek_to;  // said at once, before the thread gets there
        d.clock_wall    = Clock::now();
        d.audio_started = false;
        d.ended_        = false;
    }
    d.cv.notify_all();
}

void Player::setRate(double rate) {
    auto& d = *impl_;
    std::lock_guard lock(d.m);
    rate = std::clamp(rate, 0.5, 2.0);
    if (std::abs(rate - d.rate_) < 1e-3) return;
    if (d.soundClock() && d.audio_started) {
        // The sound put at the old rate dropped: what comes next starts where it ended.
        d.audio_base += d.audio_pushed * d.rate_;
        d.audio_pushed = 0;
        d.sink->clear();
    } else {
        d.rebaseLocked();
    }
    d.rate_       = rate;
    d.graph_dirty = true;
}

double Player::rate() const {
    std::lock_guard lock(impl_->m);
    return impl_->rate_;
}

double Player::duration() const {
    std::lock_guard lock(impl_->m);
    return impl_->duration_;
}

double Player::time() const {
    std::lock_guard lock(impl_->m);
    return impl_->open ? impl_->timeLocked() : 0.0;
}

bool Player::seeking() const {
    std::lock_guard lock(impl_->m);
    return impl_->seek_pending || impl_->first_pending;
}

bool Player::ended() const {
    std::lock_guard lock(impl_->m);
    return impl_->ended_;
}

bool Player::frame(Frame& out, uint64_t& serial) {
    auto& d    = *impl_;
    bool room  = false;
    bool fresh = false;
    {
        std::lock_guard lock(d.m);
        if (!d.open) return false;
        if (!d.first_pending && !d.seek_pending) {
            const double t = d.timeLocked();
            while (d.frames.size() > 1 && d.frames[1].time <= t + 0.005) {
                d.frames.pop_front();  // late: never shown
                room = true;
            }
            if (!d.frames.empty() && d.frames.front().time <= t + 0.005) {
                d.current = std::move(d.frames.front());
                d.frames.pop_front();
                ++d.current_serial;
                room = true;
            }
        }
        if (d.current_serial != serial && !d.current.rgba.empty()) {
            out   = d.current;
            fresh = true;
        }
        serial = d.current_serial;
    }
    if (room) d.cv.notify_all();
    return fresh;
}

void Player::setMaxWidth(int width) {
    std::lock_guard lock(impl_->m);
    impl_->max_width = std::clamp(width, 16, MAX_WIDTH);
}

std::string Player::problem() const {
    std::lock_guard lock(impl_->m);
    return impl_->problem;
}

Info Player::info() const {
    std::lock_guard lock(impl_->m);
    return impl_->info;
}

bool Player::sound() const {
    std::lock_guard lock(impl_->m);
    return impl_->sink_open;
}

uint64_t Player::decoded() const { return impl_->decoded; }
uint64_t Player::dropped() const { return impl_->dropped; }

#else  // without FFmpeg

bool available() { return false; }

std::optional<Info> probe(const std::filesystem::path&, std::string& error) {
    error = TR("This build of RookStudio has no video decoder (built without FCG_VIDEO).");
    return std::nullopt;
}

struct Player::Impl {
    std::unique_ptr<AudioSink> sink;
};

Player::Player(std::unique_ptr<AudioSink> sink) : impl_(std::make_unique<Impl>()) { impl_->sink = std::move(sink); }
Player::~Player() = default;
bool Player::open(const std::filesystem::path& file, std::string& error) {
    (void)probe(file, error);
    return false;
}
void Player::close() {}
bool Player::isOpen() const { return false; }
void Player::play() {}
void Player::pause() {}
bool Player::playing() const { return false; }
void Player::seek(double) {}
void Player::setRate(double) {}
double Player::rate() const { return 1.0; }
double Player::duration() const { return 0; }
double Player::time() const { return 0; }
bool Player::seeking() const { return false; }
bool Player::ended() const { return false; }
bool Player::frame(Frame&, uint64_t&) { return false; }
void Player::setMaxWidth(int) {}
std::string Player::problem() const { return {}; }
Info Player::info() const { return {}; }
bool Player::sound() const { return false; }
uint64_t Player::decoded() const { return 0; }
uint64_t Player::dropped() const { return 0; }

#endif

}  // namespace fcg::video
