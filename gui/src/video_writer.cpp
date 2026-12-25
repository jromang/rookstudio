#include "video_writer.hpp"

#include <algorithm>
#include <cstring>
#include <system_error>
#include <vector>

#include <fmt/include/fmt/format.h>

#include "i18n.hpp"

#ifdef FCG_VIDEO
extern "C" {
#    include <libavcodec/avcodec.h>
#    include <libavformat/avformat.h>
#    include <libavutil/opt.h>
#    include <libswscale/swscale.h>
}

#    include <codec_api.h>
#endif

namespace fcg::video {

namespace fs = std::filesystem;

#ifdef FCG_VIDEO

bool canWrite() { return true; }

namespace {

std::string pathText(const fs::path& p) {
    const auto u8 = p.u8string();
    return std::string(u8.begin(), u8.end());
}

std::string why(int error) {
    char text[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(error, text, sizeof(text));
    return text;
}

}  // namespace

struct Writer::Impl {
    WriteFormat format;
    fs::path file;
    AVFormatContext* out = nullptr;
    AVStream* pictures   = nullptr;
    AVStream* sounds     = nullptr;
    AVCodecContext* aac  = nullptr;
    AVPacket* packet     = nullptr;
    AVFrame* heard       = nullptr;
    SwsContext* scale    = nullptr;
    ISVCEncoder* h264    = nullptr;
    std::vector<uint8_t> yuv;
    std::vector<float> waiting;  // sound of less than a frame of AAC
    int64_t frame = 0, sample = 0;
    bool begun = false;  // the header written

    ~Impl() {
        if (h264) {
            h264->Uninitialize();
            WelsDestroySVCEncoder(h264);
        }
        sws_freeContext(scale);
        av_frame_free(&heard);
        av_packet_free(&packet);
        avcodec_free_context(&aac);
        if (out) {
            if (out->pb) avio_closep(&out->pb);
            avformat_free_context(out);
        }
        if (!file.empty()) {  // not closed: a file cut short is of no use
            std::error_code ec;
            fs::remove(file, ec);
        }
    }

    std::string failed(int error) const { return trf("The video could not be written: {}.", why(error)); }

    // The parameter sets of the stream, as its header holds them.
    std::string header() {
        SFrameBSInfo info{};
        if (h264->EncodeParameterSets(&info) != cmResultSuccess)
            return TR("The video's encoder refused these settings.");
        std::vector<uint8_t> sets;
        for (int l = 0; l < info.iLayerNum; ++l) {
            const auto& layer = info.sLayerInfo[l];
            int size          = 0;
            for (int n = 0; n < layer.iNalCount; ++n) size += layer.pNalLengthInByte[n];
            sets.insert(sets.end(), layer.pBsBuf, layer.pBsBuf + size);
        }
        auto* p      = pictures->codecpar;
        p->extradata = static_cast<uint8_t*>(av_mallocz(sets.size() + AV_INPUT_BUFFER_PADDING_SIZE));
        if (!p->extradata) return failed(AVERROR(ENOMEM));
        std::memcpy(p->extradata, sets.data(), sets.size());
        p->extradata_size = static_cast<int>(sets.size());
        // The index first, so that a site or a phone plays it before it has all of it.
        AVDictionary* options = nullptr;
        av_dict_set(&options, "movflags", "+faststart", 0);
        const int error = avformat_write_header(out, &options);
        av_dict_free(&options);
        if (error < 0) return failed(error);
        begun = true;
        return {};
    }

    std::string encode(int64_t at) {
        SSourcePicture source{};
        const int w = format.width, h = format.height;
        source.iColorFormat = videoFormatI420;
        source.iPicWidth    = w;
        source.iPicHeight   = h;
        source.iStride[0]   = w;
        source.iStride[1] = source.iStride[2] = w / 2;
        source.pData[0]                       = yuv.data();
        source.pData[1]                       = yuv.data() + static_cast<std::ptrdiff_t>(w) * h;
        source.pData[2]                       = source.pData[1] + static_cast<std::ptrdiff_t>(w / 2) * (h / 2);
        source.uiTimeStamp                    = at * 1000 / format.fps;
        SFrameBSInfo info{};
        if (h264->EncodeFrame(&source, &info) != cmResultSuccess) return TR("The video's encoder stopped.");
        if (info.eFrameType == videoFrameTypeSkip) return {};
        int size = 0;
        for (int l = 0; l < info.iLayerNum; ++l)
            for (int n = 0; n < info.sLayerInfo[l].iNalCount; ++n) size += info.sLayerInfo[l].pNalLengthInByte[n];
        if (const int error = av_new_packet(packet, size); error < 0) return failed(error);
        uint8_t* to = packet->data;
        for (int l = 0; l < info.iLayerNum; ++l) {
            const auto& layer = info.sLayerInfo[l];
            int bytes         = 0;
            for (int n = 0; n < layer.iNalCount; ++n) bytes += layer.pNalLengthInByte[n];
            std::memcpy(to, layer.pBsBuf, static_cast<std::size_t>(bytes));
            to += bytes;
        }
        packet->stream_index = pictures->index;
        packet->pts = packet->dts = av_rescale_q(at, AVRational{1, format.fps}, pictures->time_base);
        packet->duration          = av_rescale_q(1, AVRational{1, format.fps}, pictures->time_base);
        if (info.eFrameType == videoFrameTypeIDR) packet->flags |= AV_PKT_FLAG_KEY;
        const int error = av_interleaved_write_frame(out, packet);
        return error < 0 ? failed(error) : std::string();
    }

    std::string drainSound() {
        for (;;) {
            const int got = avcodec_receive_packet(aac, packet);
            if (got == AVERROR(EAGAIN) || got == AVERROR_EOF) return {};
            if (got < 0) return failed(got);
            packet->stream_index = sounds->index;
            av_packet_rescale_ts(packet, aac->time_base, sounds->time_base);
            if (const int error = av_interleaved_write_frame(out, packet); error < 0) return failed(error);
        }
    }
};

Writer::Writer()  = default;
Writer::~Writer() = default;

std::string Writer::open(const fs::path& file, const WriteFormat& format) {
    impl_    = std::make_unique<Impl>();
    auto& m  = *impl_;
    m.format = format;
    av_log_set_level(AV_LOG_FATAL);  // what goes wrong is said by the errors returned
    int error = avformat_alloc_output_context2(&m.out, nullptr, "mp4", pathText(file).c_str());
    if (error < 0 || !m.out) return m.failed(error);
    m.packet = av_packet_alloc();
    // The pictures.
    m.pictures = avformat_new_stream(m.out, nullptr);
    if (!m.packet || !m.pictures) return m.failed(AVERROR(ENOMEM));
    auto* p                    = m.pictures->codecpar;
    p->codec_type              = AVMEDIA_TYPE_VIDEO;
    p->codec_id                = AV_CODEC_ID_H264;
    p->width                   = format.width;
    p->height                  = format.height;
    p->format                  = AV_PIX_FMT_YUV420P;
    p->color_range             = AVCOL_RANGE_MPEG;
    p->color_primaries         = AVCOL_PRI_BT709;
    p->color_trc               = AVCOL_TRC_BT709;
    p->color_space             = AVCOL_SPC_BT709;
    m.pictures->time_base      = AVRational{1, format.fps * 512};
    m.pictures->avg_frame_rate = AVRational{format.fps, 1};
    if (WelsCreateSVCEncoder(&m.h264) != 0 || !m.h264) return TR("The video's encoder could not start.");
    int quiet = WELS_LOG_QUIET;
    m.h264->SetOption(ENCODER_OPTION_TRACE_LEVEL, &quiet);
    SEncParamExt param;
    m.h264->GetDefaultParams(&param);
    param.iUsageType    = SCREEN_CONTENT_REAL_TIME;
    param.iPicWidth     = format.width;
    param.iPicHeight    = format.height;
    param.fMaxFrameRate = static_cast<float>(format.fps);
    // A quality rather than a size: drawn pictures, still most of the time.
    param.iRCMode                    = RC_OFF_MODE;
    param.iTargetBitrate             = 8'000'000;
    param.uiIntraPeriod              = static_cast<unsigned>(format.fps) * 4;  // a place to go to every four seconds
    param.iSpatialLayerNum           = 1;
    param.iTemporalLayerNum          = 1;
    param.iMultipleThreadIdc         = 4;
    param.bEnableFrameSkip           = false;
    param.bEnableBackgroundDetection = true;
    param.bEnableSceneChangeDetect   = true;
    param.bEnableAdaptiveQuant       = false;
    param.iEntropyCodingModeFlag     = 1;
    param.eSpsPpsIdStrategy          = CONSTANT_ID;
    auto& layer                      = param.sSpatialLayers[0];
    layer.iVideoWidth                = format.width;
    layer.iVideoHeight               = format.height;
    layer.fFrameRate                 = static_cast<float>(format.fps);
    layer.iSpatialBitrate            = param.iTargetBitrate;
    layer.iDLayerQp                  = 20;
    layer.uiProfileIdc               = PRO_HIGH;
    layer.sSliceArgument.uiSliceMode = SM_FIXEDSLCNUM_SLICE;
    layer.sSliceArgument.uiSliceNum  = 4;
    layer.bVideoSignalTypePresent    = true;
    layer.uiVideoFormat              = VF_UNDEF;
    layer.bFullRange                 = false;
    layer.bColorDescriptionPresent   = true;
    layer.uiColorPrimaries           = CP_BT709;
    layer.uiTransferCharacteristics  = TRC_BT709;
    layer.uiColorMatrix              = CM_BT709;
    if (m.h264->InitializeExt(&param) != cmResultSuccess) return TR("The video's encoder refused these settings.");
    int pixels = videoFormatI420;
    m.h264->SetOption(ENCODER_OPTION_DATAFORMAT, &pixels);
    m.scale = sws_getContext(format.width, format.height, AV_PIX_FMT_RGBA, format.width, format.height,
                             AV_PIX_FMT_YUV420P, SWS_BICUBIC | SWS_ACCURATE_RND, nullptr, nullptr, nullptr);
    if (!m.scale) return m.failed(AVERROR(ENOMEM));
    sws_setColorspaceDetails(m.scale, sws_getCoefficients(SWS_CS_ITU709), 1, sws_getCoefficients(SWS_CS_ITU709), 0, 0,
                             1 << 16, 1 << 16);
    m.yuv.resize(static_cast<std::size_t>(format.width) * format.height * 3 / 2);
    // The sound.
    if (format.sound) {
        const auto* codec = avcodec_find_encoder(AV_CODEC_ID_AAC);
        if (!codec) return TR("This build writes no sound.");
        m.aac              = avcodec_alloc_context3(codec);
        m.aac->sample_fmt  = AV_SAMPLE_FMT_FLTP;
        m.aac->sample_rate = SOUND_RATE;
        m.aac->bit_rate    = 128000;
        m.aac->time_base   = AVRational{1, SOUND_RATE};
        av_channel_layout_default(&m.aac->ch_layout, 1);
        m.aac->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
        if (error = avcodec_open2(m.aac, codec, nullptr); error < 0) return m.failed(error);
        m.sounds = avformat_new_stream(m.out, nullptr);
        if (!m.sounds) return m.failed(AVERROR(ENOMEM));
        m.sounds->time_base = m.aac->time_base;
        if (error = avcodec_parameters_from_context(m.sounds->codecpar, m.aac); error < 0) return m.failed(error);
        m.heard = av_frame_alloc();
    }
    error = avio_open(&m.out->pb, pathText(file).c_str(), AVIO_FLAG_WRITE);
    if (error < 0) return m.failed(error);
    m.file = file;
    return m.header();
}

std::string Writer::picture(const uint8_t* rgba, int count) {
    auto& m     = *impl_;
    const int w = m.format.width, h = m.format.height;
    const uint8_t* from[4] = {rgba, nullptr, nullptr, nullptr};
    const int from_row[4]  = {w * 4, 0, 0, 0};
    uint8_t* to[4] = {m.yuv.data(), m.yuv.data() + static_cast<std::ptrdiff_t>(w) * h,
                      m.yuv.data() + static_cast<std::ptrdiff_t>(w) * h + static_cast<std::ptrdiff_t>(w / 2) * (h / 2),
                      nullptr};
    const int to_row[4] = {w, w / 2, w / 2, 0};
    sws_scale(m.scale, from, from_row, 0, h, to, to_row);
    for (int i = 0; i < count; ++i)
        if (auto error = m.encode(m.frame++); !error.empty()) return error;
    return {};
}

std::string Writer::sound(std::span<const float> samples) {
    auto& m = *impl_;
    if (!m.aac) return {};
    m.waiting.insert(m.waiting.end(), samples.begin(), samples.end());
    const auto size = static_cast<std::size_t>(m.aac->frame_size);
    std::size_t at  = 0;
    for (; m.waiting.size() - at >= size; at += size) {
        av_frame_unref(m.heard);
        m.heard->nb_samples  = m.aac->frame_size;
        m.heard->format      = AV_SAMPLE_FMT_FLTP;
        m.heard->sample_rate = SOUND_RATE;
        av_channel_layout_copy(&m.heard->ch_layout, &m.aac->ch_layout);
        if (const int error = av_frame_get_buffer(m.heard, 0); error < 0) return m.failed(error);
        std::memcpy(m.heard->data[0], m.waiting.data() + at, size * sizeof(float));
        m.heard->pts = m.sample;
        m.sample += static_cast<int64_t>(size);
        if (const int error = avcodec_send_frame(m.aac, m.heard); error < 0) return m.failed(error);
        if (auto error = m.drainSound(); !error.empty()) return error;
    }
    m.waiting.erase(m.waiting.begin(), m.waiting.begin() + static_cast<std::ptrdiff_t>(at));
    return {};
}

std::string Writer::close() {
    auto& m = *impl_;
    if (m.aac) {
        // The last frame of sound filled with silence.
        if (!m.waiting.empty()) {
            const std::vector<float> silence(static_cast<std::size_t>(m.aac->frame_size) - m.waiting.size(), 0.0f);
            if (auto error = sound(silence); !error.empty()) return error;
        }
        avcodec_send_frame(m.aac, nullptr);
        if (auto error = m.drainSound(); !error.empty()) return error;
    }
    int error = m.begun ? av_write_trailer(m.out) : 0;
    if (const int closed = avio_closep(&m.out->pb); error >= 0) error = closed;
    if (error < 0) return m.failed(error);
    m.file.clear();  // whole: it stays
    return {};
}

#else

bool canWrite() { return false; }

struct Writer::Impl {};
Writer::Writer()  = default;
Writer::~Writer() = default;
std::string Writer::open(const fs::path&, const WriteFormat&) { return TR("This build writes no video."); }
std::string Writer::picture(const uint8_t*, int) { return TR("This build writes no video."); }
std::string Writer::sound(std::span<const float>) { return {}; }
std::string Writer::close() { return {}; }

#endif

}  // namespace fcg::video
