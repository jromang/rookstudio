#include "lesson_recorder.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <thread>

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_init.h>

#include <fmt/include/fmt/format.h>

#include "i18n.hpp"

#if FCG_LESSON_RECORD
extern "C" {
#    include <libavcodec/avcodec.h>
#    include <libavformat/avformat.h>
#    include <libavutil/channel_layout.h>
#    include <libavutil/opt.h>
}
#endif

namespace fcg::lesson {

namespace {

using Clock = std::chrono::steady_clock;

std::string pathText(const std::filesystem::path& p) {
    const auto u8 = p.u8string();
    return std::string(u8.begin(), u8.end());
}

// What the system's settings ask for a microphone kept from the program, on this system.
std::string privacyHint() {
#if defined(_WIN32)
    return TR(
        "Windows may keep it from RookStudio: Settings › Privacy & security › Microphone lets desktop apps use it.");
#elif defined(__APPLE__)
    return TR("macOS asks once: System Settings › Privacy & Security › Microphone lets RookStudio use it.");
#else
    return TR("The system's sound settings say whether PipeWire or PulseAudio sees it.");
#endif
}

// The microphone named `wanted` (empty: the system's default), through an SDL audio stream of its own.
class DeviceSource final : public AudioSource {
   public:
    explicit DeviceSource(std::string wanted) : wanted_(std::move(wanted)) {}
    ~DeviceSource() override {
        if (stream_) SDL_DestroyAudioStream(stream_);
        if (init_) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    bool open(std::string& error) override {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            error = microphoneError(wanted_, true);
            return false;
        }
        init_                  = true;
        int count              = 0;
        SDL_AudioDeviceID* ids = SDL_GetAudioRecordingDevices(&count);
        SDL_AudioDeviceID id   = SDL_AUDIO_DEVICE_DEFAULT_RECORDING;
        bool found             = wanted_.empty();
        for (int i = 0; ids && i < count; ++i) {
            const char* n = SDL_GetAudioDeviceName(ids[i]);
            if (!n) continue;
            if (!wanted_.empty() && wanted_ == n) {
                id    = ids[i];
                found = true;
            }
            if (i == 0 && wanted_.empty()) name_ = n;  // the default is most often the first
        }
        SDL_free(ids);
        if (count == 0 || !found) {
            error = microphoneError(wanted_, true);
            return false;
        }
        if (!wanted_.empty()) name_ = wanted_;
        const SDL_AudioSpec spec{SDL_AUDIO_F32, 1, RATE};
        stream_ = SDL_OpenAudioDeviceStream(id, &spec, nullptr, nullptr);
        if (!stream_) {
            error = microphoneError(wanted_, false) + " (" + SDL_GetError() + ")";
            return false;
        }
        SDL_ResumeAudioStreamDevice(stream_);
        return true;
    }
    int read(float* out, int max) override {
        if (!stream_) return 0;
        const int bytes = SDL_GetAudioStreamData(stream_, out, max * static_cast<int>(sizeof(float)));
        return bytes > 0 ? bytes / static_cast<int>(sizeof(float)) : 0;
    }
    void pause(bool paused) override {
        if (!stream_) return;
        if (paused) {
            SDL_PauseAudioStreamDevice(stream_);
        } else {
            SDL_ClearAudioStream(stream_);
            SDL_ResumeAudioStreamDevice(stream_);
        }
    }
    std::string name() const override { return name_.empty() ? std::string(TR("the system's default")) : name_; }

   private:
    std::string wanted_, name_;
    SDL_AudioStream* stream_ = nullptr;
    bool init_               = false;
};

// A voice's pitch with its pauses: 0.6 s of a tone gliding about 200 Hz, then 0.2 s of silence.
class ToneSource final : public AudioSource {
   public:
    ToneSource(double seconds, bool paced) : total_(static_cast<int64_t>(seconds * RATE)), paced_(paced) {}
    bool open(std::string&) override {
        last_ = Clock::now();
        return true;
    }
    int read(float* out, int max) override {
        int64_t can = total_ - given_;
        if (paced_) {
            const auto now = Clock::now();
            if (!paused_) owed_ += std::chrono::duration<double>(now - last_).count() * RATE;
            last_ = now;
            can   = std::min<int64_t>(can, static_cast<int64_t>(owed_));
        }
        const int n = static_cast<int>(std::clamp<int64_t>(can, 0, max));
        for (int i = 0; i < n; ++i, ++given_) {
            const double t     = static_cast<double>(given_) / RATE;
            const double cycle = std::fmod(t, 0.8);
            const double f     = 180.0 + 40.0 * std::sin(t * 2.0);
            phase_ += 2.0 * 3.141592653589793 * f / RATE;
            out[i] = cycle < 0.6 ? static_cast<float>(0.3 * std::sin(phase_)) : 0.0f;
        }
        if (paced_) owed_ -= n;
        return n;
    }
    void pause(bool paused) override {
        paused_ = paused;
        last_   = Clock::now();
        if (!paused) owed_ = 0;
    }
    std::string name() const override { return "tone"; }
    bool finished() const override { return given_ >= total_; }

   private:
    int64_t total_, given_ = 0;
    bool paced_, paused_   = false;
    double owed_ = 0, phase_ = 0;
    Clock::time_point last_;
};

}  // namespace

std::unique_ptr<AudioSource> deviceSource(const std::string& device) { return std::make_unique<DeviceSource>(device); }
std::unique_ptr<AudioSource> toneSource(double seconds, bool paced) {
    return std::make_unique<ToneSource>(seconds, paced);
}

std::vector<std::string> microphones() {
    std::vector<std::string> out;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return out;
    int count = 0;
    if (SDL_AudioDeviceID* ids = SDL_GetAudioRecordingDevices(&count)) {
        for (int i = 0; i < count; ++i)
            if (const char* n = SDL_GetAudioDeviceName(ids[i])) out.emplace_back(n);
        SDL_free(ids);
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return out;
}

float level(const float* samples, int count) {
    float peak = 0;
    for (int i = 0; i < count; ++i) peak = std::max(peak, std::abs(samples[i]));
    if (peak <= 1e-5f) return 0.0f;
    // -50 dB to 0 dB.
    return std::clamp((20.0f * std::log10(peak) + 50.0f) / 50.0f, 0.0f, 1.0f);
}

std::string microphoneError(const std::string& device, bool missing) {
    if (missing && device.empty())
        return TR("No microphone was found. Connect one, then choose it in Settings › Appearance › Microphone.") +
               std::string(" ") + privacyHint();
    if (missing)
        return trf(
            "The microphone “{}” chosen in Settings › Appearance › Microphone is not connected: connect it, or choose "
            "another "
            "there.",
            device);
    return trf("The microphone “{}” cannot be opened.", device.empty() ? TR("the system's default") : device) +
           std::string(" ") + privacyHint();
}

std::string chapterDefault(std::size_t index) { return trf("Chapter {}", index + 1); }

bool chapterNamed(std::size_t index, const std::string& title) {
    return !title.empty() && title != chapterDefault(index) && title != fmt::format("Chapter {}", index + 1);
}

std::string chapterName(std::size_t index, const std::string& title) {
    return chapterNamed(index, title) ? fmt::format("{} · {}", index + 1, title) : chapterDefault(index);
}

// ---------------------------------------------------------------------------
// The meter

struct Meter::Impl {
    std::unique_ptr<AudioSource> source;
    float shown               = 0;
    std::vector<float> buffer = std::vector<float>(4800);
};

Meter::Meter() : impl_(std::make_unique<Impl>()) {}
Meter::~Meter() = default;

bool Meter::start(const std::string& device, std::string& error) {
    stop();
    auto source = deviceSource(device);
    if (!source->open(error)) return false;
    impl_->source = std::move(source);
    impl_->shown  = 0;
    return true;
}

void Meter::stop() { impl_->source.reset(); }
bool Meter::on() const { return impl_->source != nullptr; }

float Meter::level() const {
    auto& d = *impl_;
    if (!d.source) return 0;
    float now = 0;
    for (int n; (n = d.source->read(d.buffer.data(), static_cast<int>(d.buffer.size()))) > 0;)
        now = std::max(now, lesson::level(d.buffer.data(), n));
    d.shown = std::max(now, d.shown * 0.92f);  // falls slowly, as a meter's needle
    return d.shown;
}

// ---------------------------------------------------------------------------
// The recorder

#if FCG_LESSON_RECORD

bool available() { return true; }

namespace {

std::string avError(int code) {
    char text[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(code, text, sizeof text);
    return text;
}

}  // namespace

struct Recorder::Impl {
    std::unique_ptr<AudioSource> source;
    std::filesystem::path file;
    AVFormatContext* out = nullptr;
    AVCodecContext* enc  = nullptr;
    AVStream* stream     = nullptr;
    AVFrame* frame       = nullptr;
    AVPacket* packet     = nullptr;
    int64_t offset       = 0;    // added to the new part's times: where it starts in the file
    int64_t sent         = 0;    // samples given to the encoder
    std::vector<float> pending;  // samples waiting for a whole frame
    std::thread thread;
    std::atomic<bool> stop_{false}, paused_{false}, running_{false};
    std::atomic<int64_t> captured{0};  // samples recorded
    std::atomic<float> level_{0};
    std::atomic<int64_t> heard_at{0};  // `captured` when a sound was last heard
    double base_    = 0;
    bool mic_failed = false;
    std::string name;  // the source's, once it is closed
    mutable std::mutex m;
    std::string problem;

    void fail(std::string text) {
        std::lock_guard lock(m);
        if (problem.empty()) problem = std::move(text);
    }

    // The encoder's packets written; false once the file cannot be written.
    bool drain() {
        while (true) {
            const int r = avcodec_receive_packet(enc, packet);
            if (r == AVERROR(EAGAIN) || r == AVERROR_EOF) return true;
            if (r < 0) return false;
            av_packet_rescale_ts(packet, enc->time_base, stream->time_base);
            if (packet->pts != AV_NOPTS_VALUE) packet->pts += offset;
            if (packet->dts != AV_NOPTS_VALUE) packet->dts += offset;
            packet->stream_index = 0;
            if (av_interleaved_write_frame(out, packet) < 0) {
                fail(trf("The voice could not be written into {}: the disk may be full.", pathText(file)));
                return false;
            }
        }
    }

    // A frame of `count` samples from `pending` encoded.
    bool encode(int count) {
        frame->nb_samples = count;
        if (av_frame_make_writable(frame) < 0) return false;
        std::copy_n(pending.begin(), count, reinterpret_cast<float*>(frame->data[0]));
        pending.erase(pending.begin(), pending.begin() + count);
        frame->pts = sent;
        sent += count;
        if (avcodec_send_frame(enc, frame) < 0) return false;
        return drain();
    }

    void run() {
        std::vector<float> block(RATE / 10);
        auto flushed     = Clock::now();
        bool was_paused  = false;
        bool writing     = true;
        const int frames = enc->frame_size > 0 ? enc->frame_size : 960;
        while (!stop_) {
            const bool now_paused = paused_;
            if (now_paused != was_paused) {
                source->pause(now_paused);
                was_paused = now_paused;
            }
            if (now_paused) {
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
                continue;
            }
            const int n = source->read(block.data(), static_cast<int>(block.size()));
            if (n <= 0) {
                if (source->finished()) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }
            const float l = lesson::level(block.data(), n);
            level_        = l;
            captured += n;
            if (l > 0) heard_at = captured.load();
            if (!writing) continue;  // the clock goes on, what cannot be written is said
            pending.insert(pending.end(), block.begin(), block.begin() + n);
            while (writing && static_cast<int>(pending.size()) >= frames) writing = encode(frames);
            // On the disk every two seconds: a recording cut short loses at most that.
            if (writing && Clock::now() - flushed > std::chrono::seconds(2)) {
                avio_flush(out->pb);
                flushed = Clock::now();
            }
        }
        // What came last, a frame shorter than the others.
        if (writing && !pending.empty()) writing = encode(static_cast<int>(pending.size()));
        if (writing) {
            avcodec_send_frame(enc, nullptr);
            writing = drain();
        }
        running_ = false;
    }

    void freeAll() {
        if (out) {
            if (out->pb) avio_closep(&out->pb);
            avformat_free_context(out);
            out = nullptr;
        }
        if (enc) avcodec_free_context(&enc);
        if (frame) av_frame_free(&frame);
        if (packet) av_packet_free(&packet);
        stream = nullptr;
    }

    // `before`'s sound copied in: the new part's offset, and its time, set to its end.
    bool copyBefore(const std::filesystem::path& before, std::string& error) {
        AVFormatContext* in = nullptr;
        const auto name     = pathText(before);
        if (avformat_open_input(&in, name.c_str(), nullptr, nullptr) < 0 ||
            avformat_find_stream_info(in, nullptr) < 0) {
            if (in) avformat_close_input(&in);
            error = trf("The lesson's voice “{}” cannot be read: it cannot be continued.", name);
            return false;
        }
        const int s   = av_find_best_stream(in, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
        int64_t first = AV_NOPTS_VALUE;
        int64_t end   = 0;
        AVPacket* p   = av_packet_alloc();
        bool ok       = s >= 0;
        while (ok && av_read_frame(in, p) >= 0) {
            if (p->stream_index == s) {
                av_packet_rescale_ts(p, in->streams[s]->time_base, stream->time_base);
                p->stream_index = 0;
                if (p->pts != AV_NOPTS_VALUE) {
                    if (first == AV_NOPTS_VALUE) first = p->pts;
                    end = std::max(end, p->pts + std::max<int64_t>(p->duration, 0));
                }
                ok = av_interleaved_write_frame(out, p) >= 0;
            }
            av_packet_unref(p);
        }
        av_packet_free(&p);
        avformat_close_input(&in);
        if (!ok) {
            error = trf("The lesson's voice could not be copied into {}: the disk may be full.", pathText(file));
            return false;
        }
        if (first == AV_NOPTS_VALUE) first = 0;
        // The new part after the end, its encoder's first samples (its padding) included.
        offset = end + enc->initial_padding;
        base_  = static_cast<double>(end - first) / RATE;
        return true;
    }
};

Recorder::Recorder(std::unique_ptr<AudioSource> source) : impl_(std::make_unique<Impl>()) {
    impl_->source = std::move(source);
}

Recorder::~Recorder() {
    std::string ignored;
    stop(ignored);
}

bool Recorder::start(const std::filesystem::path& file, const std::filesystem::path& before, std::string& error) {
    auto& d = *impl_;
    if (d.running_ || d.thread.joinable()) return false;
    if (!d.source || !d.source->open(error)) {
        d.mic_failed = true;
        return false;
    }
    d.file              = file;
    const auto name     = pathText(file);
    const AVCodec* opus = avcodec_find_encoder_by_name("libopus");
    if (!opus || avformat_alloc_output_context2(&d.out, nullptr, "ogg", nullptr) < 0 || !d.out) {
        error = TR("This build of RookStudio cannot encode a voice (its libopus is missing).");
        d.freeAll();
        return false;
    }
    d.enc              = avcodec_alloc_context3(opus);
    d.enc->sample_rate = RATE;
    d.enc->sample_fmt  = AV_SAMPLE_FMT_FLT;
    d.enc->bit_rate    = 24000;
    d.enc->time_base   = AVRational{1, RATE};
    av_channel_layout_default(&d.enc->ch_layout, 1);
    if (d.out->oformat->flags & AVFMT_GLOBALHEADER) d.enc->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    AVDictionary* options = nullptr;
    av_dict_set(&options, "application", "voip", 0);  // a voice
    av_dict_set(&options, "vbr", "on", 0);
    av_dict_set(&options, "frame_duration", "20", 0);
    const int opened = avcodec_open2(d.enc, opus, &options);
    av_dict_free(&options);
    if (opened < 0) {
        error = trf("The voice's encoder cannot start ({}).", avError(opened));
        d.freeAll();
        return false;
    }
    d.stream            = avformat_new_stream(d.out, nullptr);
    d.stream->time_base = AVRational{1, RATE};
    avcodec_parameters_from_context(d.stream->codecpar, d.enc);
    if (const int r = avio_open(&d.out->pb, name.c_str(), AVIO_FLAG_WRITE); r < 0) {
        error = trf("“{}” cannot be written ({}).", name, avError(r));
        d.freeAll();
        return false;
    }
    AVDictionary* muxing = nullptr;
    av_dict_set(&muxing, "page_duration", "1000000", 0);  // a page each second
    const int header = avformat_write_header(d.out, &muxing);
    av_dict_free(&muxing);
    if (header < 0) {
        error = trf("“{}” cannot be written ({}).", name, avError(header));
        d.freeAll();
        return false;
    }
    d.offset = 0;
    d.base_  = 0;
    if (!before.empty() && !d.copyBefore(before, error)) {
        d.freeAll();
        std::error_code ec;
        std::filesystem::remove(file, ec);
        return false;
    }
    avio_flush(d.out->pb);
    d.frame              = av_frame_alloc();
    d.packet             = av_packet_alloc();
    d.frame->format      = AV_SAMPLE_FMT_FLT;
    d.frame->sample_rate = RATE;
    av_channel_layout_default(&d.frame->ch_layout, 1);
    d.frame->nb_samples = d.enc->frame_size > 0 ? d.enc->frame_size : 960;
    if (av_frame_get_buffer(d.frame, 0) < 0) {
        error = TR("Not enough memory to record.");
        d.freeAll();
        return false;
    }
    d.sent     = 0;
    d.captured = 0;
    d.heard_at = 0;
    d.pending.clear();
    d.stop_    = false;
    d.paused_  = false;
    d.running_ = true;
    d.thread   = std::thread([&d] { d.run(); });
    return true;
}

void Recorder::pause(bool paused) { impl_->paused_ = paused; }
bool Recorder::paused() const { return impl_->paused_; }
bool Recorder::running() const { return impl_->running_; }
double Recorder::time() const { return impl_->base_ + static_cast<double>(impl_->captured) / RATE; }
double Recorder::base() const { return impl_->base_; }
float Recorder::level() const { return impl_->paused_ ? 0.0f : impl_->level_.load(); }
double Recorder::silent() const { return static_cast<double>(impl_->captured - impl_->heard_at) / RATE; }
std::string Recorder::sourceName() const { return impl_->source ? impl_->source->name() : impl_->name; }
bool Recorder::microphoneFailed() const { return impl_->mic_failed; }

std::string Recorder::problem() const {
    std::lock_guard lock(impl_->m);
    return impl_->problem;
}

bool Recorder::stop(std::string& error) {
    auto& d = *impl_;
    if (!d.thread.joinable()) return true;
    d.stop_ = true;
    d.thread.join();
    bool ok = problem().empty();
    if (d.out && av_write_trailer(d.out) < 0) ok = false;
    if (d.out && d.out->pb && (avio_flush(d.out->pb), d.out->pb->error < 0)) ok = false;
    d.freeAll();
    d.name = d.source ? d.source->name() : d.name;
    d.source.reset();  // the microphone closed
    if (!ok) error = problem().empty() ? trf("“{}” could not be written whole.", pathText(d.file)) : problem();
    return ok;
}

#else  // without FFmpeg

bool available() { return false; }

struct Recorder::Impl {
    std::unique_ptr<AudioSource> source;
};

Recorder::Recorder(std::unique_ptr<AudioSource> source) : impl_(std::make_unique<Impl>()) {
    impl_->source = std::move(source);
}
Recorder::~Recorder() = default;
bool Recorder::start(const std::filesystem::path&, const std::filesystem::path&, std::string& error) {
    error = TR("This build of RookStudio cannot record a lesson (built without FCG_VIDEO).");
    return false;
}
void Recorder::pause(bool) {}
bool Recorder::paused() const { return false; }
bool Recorder::running() const { return false; }
double Recorder::time() const { return 0; }
double Recorder::base() const { return 0; }
float Recorder::level() const { return 0; }
double Recorder::silent() const { return 0; }
std::string Recorder::problem() const { return {}; }
bool Recorder::stop(std::string&) { return true; }
std::string Recorder::sourceName() const { return {}; }
bool Recorder::microphoneFailed() const { return false; }

#endif

}  // namespace fcg::lesson
