#pragma once

// A network in the format of the Maia networks (#129, study/maia.hpp), written by the tests themselves: Lc0's protobuf
// Net with 16-bit linear layers, of a size of its own, its weights at random or zero but for the heads' biases, so
// that the reader and the game are tested without the published networks (GPL-3.0, never among the tests' files).
// Its format's fields can be set to another network's, to see it refused. Standard library only.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace fcg::test {

struct TinyNet {
    int filters = 8, blocks = 2, se = 2, value_channels = 4, value_hidden = 16;
    uint32_t seed = 1;
    // The format's fields (the Maia networks': 1, 2, 4, 2, 2), the file's magic.
    uint32_t input = 1, output = 2, network = 4, policy = 2, value = 2;
    uint32_t magic = 0x1c0;
    // Every weight zero but the policy's biases (`policy_bias`, a value by channel, 80; zero for those not given) and
    // the value's last ones (`wdl_bias`): the policy then gives a move its channel's bias, the value softmax(wdl_bias).
    bool zero = false;
    std::vector<float> policy_bias;
    std::array<float, 3> wdl_bias{0.0f, 0.0f, 0.0f};
    int drop_field  = -1;  // a field of the weights left out
    int short_field = -1;  // a layer of the weights (7 to 10) one value short
};

namespace maia_detail {

inline void varint(std::string& out, uint64_t v) {
    while (v >= 0x80) {
        out += static_cast<char>((v & 0x7f) | 0x80);
        v >>= 7;
    }
    out += static_cast<char>(v);
}
inline void key(std::string& out, uint32_t field, int wire) { varint(out, (static_cast<uint64_t>(field) << 3) | wire); }
inline void number(std::string& out, uint32_t field, uint64_t v) {
    key(out, field, 0);
    varint(out, v);
}
inline void fixed32(std::string& out, uint32_t field, uint32_t bits) {
    key(out, field, 5);
    for (int i = 0; i < 4; ++i) out += static_cast<char>((bits >> (8 * i)) & 0xff);
}
inline void message(std::string& out, uint32_t field, std::string_view body) {
    key(out, field, 2);
    varint(out, body.size());
    out += body;
}
inline uint32_t bitsOf(float f) {
    uint32_t b = 0;
    static_assert(sizeof(b) == sizeof(f));
    std::memcpy(&b, &f, sizeof(b));
    return b;
}
// A Layer: its min and max, each value as 16 bits between them.
inline std::string layer(const std::vector<float>& values) {
    float lo = values.empty() ? 0.0f : values[0], hi = lo;
    for (const float v : values) {
        lo = std::min(lo, v);
        hi = std::max(hi, v);
    }
    std::string body;
    fixed32(body, 1, bitsOf(lo));
    fixed32(body, 2, bitsOf(hi));
    std::string params;
    for (const float v : values) {
        const auto u = hi > lo ? static_cast<uint32_t>(std::lround((v - lo) / (hi - lo) * 65535.0f)) : 0u;
        params += static_cast<char>(u & 0xff);
        params += static_cast<char>((u >> 8) & 0xff);
    }
    message(body, 3, params);
    return body;
}

}  // namespace maia_detail

// The network's protobuf bytes, not gzip'd.
inline std::string tinyMaiaNet(const TinyNet& o) {
    using namespace maia_detail;
    std::mt19937 rng(o.seed);
    std::uniform_real_distribution<float> weight(-0.5f, 0.5f), positive(0.5f, 1.5f);
    const auto values = [&](std::size_t n, bool is_positive = false) {
        std::vector<float> v(n);
        for (auto& x : v) x = o.zero ? 0.0f : is_positive ? positive(rng) : weight(rng);
        return v;
    };
    const auto ones = [](std::size_t n) { return std::vector<float>(n, 1.0f); };
    const auto F    = static_cast<std::size_t>(o.filters);
    // A convolution with its batch norm (means, variances, scales, offsets).
    const auto convBlock = [&](std::size_t weights, std::size_t out) {
        std::string b;
        message(b, 1, layer(values(weights)));
        message(b, 3, layer(values(out)));
        message(b, 4, layer(o.zero ? ones(out) : values(out, true)));
        message(b, 5, layer(o.zero ? ones(out) : values(out, true)));
        message(b, 6, layer(values(out)));
        return b;
    };
    std::string weights;
    const auto field = [&](uint32_t number, const std::string& body) {
        if (static_cast<int>(number) != o.drop_field) message(weights, number, body);
    };
    const auto cut = [&](uint32_t number, std::vector<float> v) {
        if (static_cast<int>(number) == o.short_field) v.pop_back();
        return v;
    };
    field(1, convBlock(F * 112 * 9, F));
    for (int i = 0; i < o.blocks; ++i) {
        std::string residual;
        message(residual, 1, convBlock(F * F * 9, F));
        message(residual, 2, convBlock(F * F * 9, F));
        std::string se;
        const auto S = static_cast<std::size_t>(o.se);
        message(se, 1, layer(values(S * F)));
        message(se, 2, layer(values(S)));
        message(se, 3, layer(values(2 * F * S)));
        message(se, 4, layer(values(2 * F)));
        message(residual, 3, se);
        if (o.drop_field != 2) message(weights, 2, residual);
    }
    {
        std::string policy;
        message(policy, 1, layer(values(80 * F * 9)));
        auto bias = o.zero ? o.policy_bias : values(80);
        bias.resize(80, 0.0f);
        message(policy, 2, layer(bias));
        field(3, policy);
    }
    const auto V = static_cast<std::size_t>(o.value_channels), H = static_cast<std::size_t>(o.value_hidden);
    field(6, convBlock(V * F, V));
    field(7, layer(cut(7, values(H * V * 64))));
    field(8, layer(cut(8, values(H))));
    field(9, layer(cut(9, values(3 * H))));
    field(10, layer(cut(10, o.zero ? std::vector<float>(o.wdl_bias.begin(), o.wdl_bias.end()) : values(3))));
    field(11, convBlock(F * F * 9, F));

    std::string kind;
    number(kind, 1, o.input);
    number(kind, 2, o.output);
    number(kind, 3, o.network);
    number(kind, 4, o.policy);
    number(kind, 5, o.value);
    std::string format;
    number(format, 1, 1);  // LINEAR16
    message(format, 2, kind);
    std::string version;
    number(version, 2, 21);

    std::string net;
    fixed32(net, 1, o.magic);
    message(net, 3, version);
    message(net, 4, format);
    message(net, 10, weights);
    return net;
}

// `bytes` gzip'd without compression (stored deflate blocks), its CRC-32 and size at the end, as gzip writes them.
inline std::string gzipStored(std::string_view bytes) {
    std::array<uint32_t, 256> table{};
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
        table[i] = c;
    }
    uint32_t crc = 0xffffffffu;
    for (const char ch : bytes) crc = table[(crc ^ static_cast<uint8_t>(ch)) & 0xff] ^ (crc >> 8);
    crc ^= 0xffffffffu;
    std::string out = {'\x1f', '\x8b', '\x08', '\0', '\0', '\0', '\0', '\0', '\0', '\xff'};
    std::size_t at  = 0;
    do {
        const std::size_t n = std::min<std::size_t>(65535, bytes.size() - at);
        const bool last     = at + n == bytes.size();
        out += static_cast<char>(last ? 1 : 0);
        out += static_cast<char>(n & 0xff);
        out += static_cast<char>((n >> 8) & 0xff);
        out += static_cast<char>(~n & 0xff);
        out += static_cast<char>((~n >> 8) & 0xff);
        out.append(bytes.substr(at, n));
        at += n;
    } while (at < bytes.size());
    const auto le32 = [&](uint32_t v) {
        for (int i = 0; i < 4; ++i) out += static_cast<char>((v >> (8 * i)) & 0xff);
    };
    le32(crc);
    le32(static_cast<uint32_t>(bytes.size()));
    return out;
}

}  // namespace fcg::test
