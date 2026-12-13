#pragma once

// A network of Maia-3's model (#252, study/maia3.hpp), written by the tests themselves as PyTorch writes a checkpoint:
// a zip archive of stored entries ("<name>/data.pkl", the pickled dictionary of the tensors, protocol 2;
// "<name>/data/<key>", their values, little-endian 32-bit floats, each aligned on 64 bytes), of a size of its own and
// its weights at random. The reader and the players are then tested without the published networks (AGPL-3.0, never
// among the tests' files). The tensors can be changed before they are written (a value set, a tensor left out or of
// another shape), and the file's format too (16-bit values, another storage type, a Python name of another kind,
// big-endian values), to see a network computed by hand or refused. Standard library only.

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace fcg::test {

// The sizes of a network of the model (the published 5M: width 256, 8 blocks, mean, 64 and 64, 512, 256, 128).
struct TinyMaia3 {
    int width        = 64;  // heads of 32
    int layers       = 2;
    int per_square   = 0;  // the GAB's values a square; 0: the tokens' mean
    int gab_hidden   = 16;
    int templates    = 4;
    int mlp          = 128;
    int value_hidden = 16;
    int rating       = 8;  // a rating's embedding
    uint32_t seed    = 1;
    bool zero        = false;  // every weight zero, but the norms' scales (1)
};

struct Maia3Tensor {
    std::string name;
    std::vector<int64_t> shape;
    std::vector<float> values;
    int same_as = -1;  // the values another tensor's (its index), stored once: as the template matrix is published

    [[nodiscard]] int64_t count() const {
        int64_t n = 1;
        for (const auto d : shape) n *= d;
        return n;
    }
    // The value at (row, column) of a matrix.
    float& at(int64_t row, int64_t column) { return values[static_cast<std::size_t>(row * shape[1] + column)]; }
};

// The tensors of a network, in the published files' order and names.
inline std::vector<Maia3Tensor> tinyMaia3(const TinyMaia3& spec) {
    std::mt19937 random(spec.seed);
    std::vector<Maia3Tensor> out;
    const auto add = [&](std::string name, std::vector<int64_t> shape, float scale, float base = 0.0f) {
        Maia3Tensor t{std::move(name), std::move(shape), {}, -1};
        std::normal_distribution<float> normal(0.0f, scale);
        t.values.resize(static_cast<std::size_t>(t.count()));
        for (auto& v : t.values) v = spec.zero ? base : base + normal(random);
        out.push_back(std::move(t));
        return static_cast<int>(out.size()) - 1;
    };
    const int w = spec.width, heads = spec.width / 32, inputs = 96 + 2 * spec.rating;
    const auto scaled = [](int in) { return 1.0f / std::sqrt(static_cast<float>(in)); };
    const int shared  = add("smolgen_shared_weight", {4096, spec.templates}, 0.5f);
    add("elo_embedding_low.weight", {1, spec.rating}, 1.0f);
    add("elo_embedding_high.weight", {1, spec.rating}, 1.0f);
    add("token_projection.weight", {w, inputs}, scaled(inputs));
    add("token_projection.bias", {w}, 0.1f);
    for (int l = 0; l < spec.layers; ++l) {
        const auto p                             = "transformer.layers." + std::to_string(l) + ".";
        const auto a                             = p + "self_attn.";
        const int t                              = add(a + "smolgen_weight", {4096, spec.templates}, 0.0f);
        out[static_cast<std::size_t>(t)].values  = out[static_cast<std::size_t>(shared)].values;
        out[static_cast<std::size_t>(t)].same_as = shared;
        add(a + "mha.in_proj_weight", {3 * w, w}, scaled(w));
        add(a + "mha.out_proj.weight", {w, w}, scaled(w));
        int compressed = w;
        if (spec.per_square) {
            add(a + "sm1.weight", {spec.per_square, w}, scaled(w));
            add(a + "sm1.bias", {spec.per_square}, 0.1f);
            compressed = 64 * spec.per_square;
        }
        add(a + "sm2.weight", {spec.gab_hidden, compressed}, scaled(compressed));
        add(a + "sm2.bias", {spec.gab_hidden}, 0.1f);
        add(a + "ln1.weight", {spec.gab_hidden}, 0.1f, 1.0f);
        add(a + "ln1.bias", {spec.gab_hidden}, 0.1f);
        add(a + "sm3.weight", {heads * spec.templates, spec.gab_hidden}, scaled(spec.gab_hidden));
        add(a + "sm3.bias", {heads * spec.templates}, 0.1f);
        add(a + "ln2.weight", {heads * spec.templates}, 0.1f, 1.0f);
        add(a + "ln2.bias", {heads * spec.templates}, 0.1f);
        add(p + "linear1.weight", {spec.mlp, w}, scaled(w));
        add(p + "linear1.bias", {spec.mlp}, 0.1f);
        add(p + "linear2.weight", {w, spec.mlp}, scaled(spec.mlp));
        add(p + "linear2.bias", {w}, 0.1f);
        add(p + "norm1.weight", {w}, 0.1f, 1.0f);
        add(p + "norm2.weight", {w}, 0.1f, 1.0f);
    }
    add("transformer.norm.weight", {w}, 0.1f, 1.0f);
    add("transformer.norm.bias", {w}, 0.1f);
    add("last_ln.weight", {w}, 0.1f, 1.0f);
    add("last_ln.bias", {w}, 0.1f);
    add("fc_value_hid.weight", {spec.value_hidden, w}, scaled(w));
    add("fc_value_hid.bias", {spec.value_hidden}, 0.1f);
    add("fc_value.weight", {3, spec.value_hidden}, scaled(spec.value_hidden));
    add("fc_value.bias", {3}, 0.1f);
    add("fc_ponder_hid.weight", {w, w}, scaled(w));  // in every published file, never read
    add("fc_ponder_hid.bias", {w}, 0.1f);
    add("fc_ponder.weight", {1, w}, scaled(w));
    add("fc_ponder.bias", {1}, 0.1f);
    add("proj_sq_from.weight", {w, w}, scaled(w));
    add("proj_sq_to.weight", {w, w}, scaled(w));
    add("promo_bias_proj.weight", {4, w}, scaled(w));
    return out;
}

// A tensor by name; null for none.
inline Maia3Tensor* maia3Tensor(std::vector<Maia3Tensor>& tensors, std::string_view name) {
    for (auto& t : tensors)
        if (t.name == name) return &t;
    return nullptr;
}

// How the file is written: as PyTorch does, or otherwise.
struct Maia3File {
    std::string name      = "tiny";                                // the archive's folder
    std::string storage   = "FloatStorage";                        // HalfStorage: 16-bit values
    std::string rebuild   = "torch._utils\n_rebuild_tensor_v2\n";  // the callable that makes a tensor
    std::string byteorder = "little";
    bool ordered_dict     = false;  // the dictionary an OrderedDict, as model.state_dict() gives it
};

namespace maia3_detail {

inline uint32_t crc32(std::string_view data) {
    static const auto table = [] {
        std::array<uint32_t, 256> t{};
        for (uint32_t n = 0; n < 256; ++n) {
            uint32_t c = n;
            for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
            t[n] = c;
        }
        return t;
    }();
    uint32_t c = 0xffffffffu;
    for (const char ch : data) c = table[(c ^ static_cast<uint8_t>(ch)) & 0xff] ^ (c >> 8);
    return c ^ 0xffffffffu;
}

inline void le(std::string& out, uint64_t v, int n) {
    for (int i = 0; i < n; ++i) out += static_cast<char>((v >> (8 * i)) & 0xff);
}

inline float fromHalf(uint16_t h) {
    const uint32_t sign = static_cast<uint32_t>(h & 0x8000) << 16, exponent = (h >> 10) & 0x1f, mantissa = h & 0x3ff;
    uint32_t bits = sign;
    if (exponent == 0x1f)
        bits |= 0x7f800000u | (mantissa << 13);
    else if (exponent != 0)
        bits |= ((exponent + 112) << 23) | (mantissa << 13);
    float f = 0;
    std::memcpy(&f, &bits, 4);
    return f;
}

inline uint16_t half(float f) {
    uint32_t x = 0;
    std::memcpy(&x, &f, 4);
    const uint32_t sign = (x >> 16) & 0x8000;
    const int exponent  = static_cast<int>((x >> 23) & 0xff) - 127 + 15;
    if (exponent <= 0) return static_cast<uint16_t>(sign);  // too small: zero
    if (exponent >= 31) return static_cast<uint16_t>(sign | 0x7c00);
    const uint32_t mantissa = (x >> 13) & 0x3ff;
    return static_cast<uint16_t>(sign | (static_cast<uint32_t>(exponent) << 10) | mantissa);
}

struct Zip {
    std::string bytes, directory;
    int count = 0;

    void add(const std::string& name, std::string_view data) {
        const auto offset = bytes.size();
        // Padded with an extra field so that the data starts on 64 bytes, as PyTorch aligns it.
        std::size_t extra = 0;
        while ((offset + 30 + name.size() + extra) % 64 != 0 || (extra > 0 && extra < 4)) ++extra;
        const auto crc = crc32(data);
        bytes += "PK\x03\x04";
        le(bytes, 20, 2);
        le(bytes, 0, 2);  // flags
        le(bytes, 0, 2);  // stored
        le(bytes, 0, 4);  // time, date
        le(bytes, crc, 4);
        le(bytes, data.size(), 4);
        le(bytes, data.size(), 4);
        le(bytes, name.size(), 2);
        le(bytes, extra, 2);
        bytes += name;
        if (extra) {
            le(bytes, 0x4246, 2);  // an extra field of no meaning, as padding
            le(bytes, extra - 4, 2);
            bytes.append(extra - 4, 'Z');
        }
        bytes += data;
        directory += "PK\x01\x02";
        le(directory, 20, 2);
        le(directory, 20, 2);
        le(directory, 0, 2);
        le(directory, 0, 2);
        le(directory, 0, 4);
        le(directory, crc, 4);
        le(directory, data.size(), 4);
        le(directory, data.size(), 4);
        le(directory, name.size(), 2);
        le(directory, 0, 2);  // extra
        le(directory, 0, 2);  // comment
        le(directory, 0, 2);  // disk
        le(directory, 0, 2);  // internal attributes
        le(directory, 0, 4);  // external attributes
        le(directory, offset, 4);
        directory += name;
        ++count;
    }
    std::string finish() const {
        std::string out = bytes + directory;
        out += "PK\x05\x06";
        le(out, 0, 4);
        le(out, static_cast<uint64_t>(count), 2);
        le(out, static_cast<uint64_t>(count), 2);
        le(out, directory.size(), 4);
        le(out, bytes.size(), 4);
        le(out, 0, 2);
        return out;
    }
};

inline void unicode(std::string& p, std::string_view s) {
    p += 'X';
    le(p, s.size(), 4);
    p += s;
}
inline void integer(std::string& p, int64_t v) {
    p += 'J';
    le(p, static_cast<uint64_t>(v), 4);
}

}  // namespace maia3_detail

// The values as 16-bit floats hold them (rounded towards zero, the smallest ones zero): a network written with
// HalfStorage computes as one written with these values.
inline void roundToHalf(std::vector<Maia3Tensor>& tensors) {
    for (auto& t : tensors)
        for (auto& v : t.values) v = maia3_detail::fromHalf(maia3_detail::half(v));
}

// The checkpoint's bytes.
inline std::string maia3Checkpoint(const std::vector<Maia3Tensor>& tensors, const Maia3File& file = {}) {
    using namespace maia3_detail;
    std::string p = "\x80\x02";
    p += file.ordered_dict ? "ccollections\nOrderedDict\n)R" : "}";
    p += std::string("q\x00", 2);  // BINPUT 0
    p += '(';
    std::vector<std::string> keys(tensors.size());
    int next_key = 0;
    for (std::size_t i = 0; i < tensors.size(); ++i) {
        const auto& t = tensors[i];
        keys[i]       = t.same_as >= 0 ? keys[static_cast<std::size_t>(t.same_as)] : std::to_string(next_key++);
        unicode(p, t.name);
        if (i == 0) {
            p += "c" + file.rebuild;
            p += std::string("q\x01", 2);
        } else {
            p += std::string("h\x01", 2);  // the callable from the memo
        }
        p += "((";
        unicode(p, "storage");
        p += "ctorch\n" + file.storage + "\n";
        unicode(p, keys[i]);
        unicode(p, "cpu");
        integer(p, t.count());
        p += "tQ";
        integer(p, 0);  // the offset in the storage
        p += '(';
        for (const auto d : t.shape) integer(p, d);
        p += "t(";
        int64_t stride = 1;
        std::vector<int64_t> strides(t.shape.size());
        for (std::size_t d = t.shape.size(); d-- > 0;) {
            strides[d] = stride;
            stride *= t.shape[d];
        }
        for (const auto s : strides) integer(p, s);
        p += "t\x89";
        p += "ccollections\nOrderedDict\n)R";
        p += "tR";
    }
    p += "u.";

    Zip zip;
    const auto dir = file.name + "/";
    zip.add(dir + "data.pkl", p);
    zip.add(dir + ".format_version", "1");
    zip.add(dir + ".storage_alignment", "64");
    zip.add(dir + "byteorder", file.byteorder);
    for (std::size_t i = 0; i < tensors.size(); ++i) {
        const auto& t = tensors[i];
        if (t.same_as >= 0) continue;
        std::string data;
        for (const float v : t.values) {
            if (file.storage == "HalfStorage") {
                le(data, half(v), 2);
            } else {
                uint32_t bits = 0;
                std::memcpy(&bits, &v, 4);
                if (file.byteorder == "big")
                    for (int b = 3; b >= 0; --b) data += static_cast<char>((bits >> (8 * b)) & 0xff);
                else
                    le(data, bits, 4);
            }
        }
        zip.add(dir + "data/" + keys[i], data);
    }
    zip.add(dir + "version", "3\n");
    return zip.finish();
}

}  // namespace fcg::test
