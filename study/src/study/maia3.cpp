#include "maia3.hpp"

#include <algorithm>
#include <bit>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <stdexcept>
#include <unordered_map>

#include <zlib.h>

#include "mapped_file.hpp"

namespace fcg::study {

namespace {

constexpr int SQUARES            = 64;
constexpr int PIECES             = 12;  // a position's values on a square
constexpr int HEAD               = 32;  // an attention head's width
constexpr int TEMPLATE_SIZE      = SQUARES * SQUARES;
constexpr int LANES              = 8;  // the outputs a product computes side by side
constexpr int MAX_WIDTH          = 4096;
constexpr int MAX_LAYERS         = 64;
constexpr std::size_t MAX_PICKLE = 4u << 20;     // the dictionary of a network's tensors: about 20 KB
constexpr float NORM_EPSILON     = 1e-5f;        // every LayerNorm's
constexpr float RMS_EPSILON      = FLT_EPSILON;  // RMSNorm's: float's own
constexpr const char* PROMOTIONS = "qrbn";       // the order of a promotion's pieces

[[noreturn]] void fail(const std::string& why) { throw std::runtime_error(why); }

std::string dims(const std::vector<int64_t>& shape) {
    std::string out;
    for (const auto n : shape) out += (out.empty() ? "" : " x ") + std::to_string(n);
    return out.empty() ? "a single value" : out;
}

// ---------------------------------------------------------------------------------------------------------------------
// The zip archive: its central directory, its entries stored as they are (a checkpoint's are never compressed).

uint32_t le(std::string_view b, std::size_t at, int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; ++i) v |= static_cast<uint32_t>(static_cast<uint8_t>(b[at + i])) << (8 * i);
    return v;
}

class Archive {
   public:
    explicit Archive(std::string_view bytes) : bytes_(bytes) {
        constexpr std::size_t END = 22;  // the end of central directory record, without its comment
        if (bytes.size() < END) fail("not a PyTorch checkpoint (too short for a zip archive)");
        std::size_t at   = bytes.size() - END;
        const auto lower = bytes.size() > END + 0xffff ? bytes.size() - END - 0xffff : 0;
        while (le(bytes, at, 4) != 0x06054b50) {
            if (at == lower) fail("not a PyTorch checkpoint (not a zip archive)");
            --at;
        }
        const auto count = le(bytes, at + 10, 2), dir_size = le(bytes, at + 12, 4), dir = le(bytes, at + 16, 4);
        if (count == 0xffff || dir == 0xffffffff) fail("a zip64 archive, larger than any network of this kind");
        if (dir > at || dir_size > at - dir) fail("the file is cut short or damaged (its zip directory)");
        std::size_t p = dir;
        for (uint32_t i = 0; i < count; ++i) {
            if (p + 46 > at || le(bytes, p, 4) != 0x02014b50) fail("the file is damaged (its zip directory)");
            const auto flags = le(bytes, p + 8, 2), method = le(bytes, p + 10, 2);
            const auto crc = le(bytes, p + 16, 4), packed = le(bytes, p + 20, 4), size = le(bytes, p + 24, 4);
            const auto name_len = le(bytes, p + 28, 2), extra = le(bytes, p + 30, 2), comment = le(bytes, p + 32, 2);
            const auto local = le(bytes, p + 42, 4);
            if (p + 46 + name_len + extra + comment > at) fail("the file is damaged (its zip directory)");
            const std::string name(bytes.substr(p + 46, name_len));
            p += 46 + name_len + extra + comment;
            if (local + std::size_t{30} > bytes.size() || le(bytes, local, 4) != 0x04034b50)
                fail("the file is cut short or damaged (" + name + ")");
            Entry e;
            e.data   = local + std::size_t{30} + le(bytes, local + 26, 2) + le(bytes, local + 28, 2);
            e.size   = size;
            e.crc    = crc;
            e.stored = method == 0 && packed == size && !(flags & 1);
            if (e.data > bytes.size() || packed > bytes.size() - e.data) fail("the file is cut short (" + name + ")");
            entries_[name] = e;
        }
    }

    // The entry ending with `suffix` (a single one), its name in `name`; none without one.
    bool findSuffix(std::string_view suffix, std::string& name) const {
        int found = 0;
        for (const auto& [n, e] : entries_) {
            if (n.size() >= suffix.size() && n.compare(n.size() - suffix.size(), suffix.size(), suffix) == 0 &&
                (n.size() == suffix.size() || n[n.size() - suffix.size() - 1] == '/')) {
                name = n;
                ++found;
            }
        }
        if (found > 1) fail("the archive holds more than one checkpoint");
        return found == 1;
    }
    [[nodiscard]] bool has(const std::string& name) const { return entries_.count(name) != 0; }

    // An entry's bytes, its checksum checked (once).
    std::string_view contents(const std::string& name) {
        const auto it = entries_.find(name);
        if (it == entries_.end()) fail("the archive has no " + name);
        auto& e = it->second;
        if (!e.stored) fail(name + " is compressed or enciphered: not a checkpoint as PyTorch writes it");
        const auto bytes = bytes_.substr(e.data, e.size);
        if (!e.checked) {
            uLong crc      = crc32(0L, Z_NULL, 0);
            std::size_t at = 0;
            while (at < bytes.size()) {
                const auto n = static_cast<uInt>(std::min<std::size_t>(bytes.size() - at, std::size_t{1} << 30));
                crc          = crc32(crc, reinterpret_cast<const Bytef*>(bytes.data() + at), n);
                at += n;
            }
            if (static_cast<uint32_t>(crc) != e.crc) fail("the file is damaged (" + name + ": a wrong checksum)");
            e.checked = true;
        }
        return bytes;
    }

   private:
    struct Entry {
        std::size_t data = 0, size = 0;
        uint32_t crc = 0;
        bool stored  = true;
        bool checked = false;
    };
    std::string_view bytes_;
    std::map<std::string, Entry, std::less<>> entries_;
};

// ---------------------------------------------------------------------------------------------------------------------
// The pickle: the subset that a dictionary of tensors is written with. Its objects are values, not code: a name of
// Python's is only kept, and recognised when it is one of the three a checkpoint holds. The objects live as long as
// the unpickler that made them, which holds them all: one that holds another, or itself, is no harm.

struct Py;
using PyRef = Py*;

struct Py {
    enum class Kind { None, Bool, Int, Float, Str, Tuple, List, Dict, Global, Storage, Tensor } kind = Kind::None;
    int64_t i = 0;  // Bool, Int; Storage: its values; Tensor: its first value's offset in its storage
    double f  = 0;
    std::string s;                              // Str; Global: "module.name"; Storage: its key in the archive
    std::string type;                           // Storage: its type's name ("torch.FloatStorage")
    std::vector<PyRef> items;                   // Tuple, List; Tensor: its storage
    std::vector<std::pair<PyRef, PyRef>> dict;  // Dict, in order
    std::vector<int64_t> shape, stride;         // Tensor
};

class Unpickler {
   public:
    explicit Unpickler(std::string_view data) : data_(data) {}

    PyRef run() {
        for (;;) {
            const auto op = byte();
            switch (op) {
                case 0x80:  // PROTO
                    if (byte() > 5) fail("a pickle of a protocol this does not read");
                    break;
                case 0x95:  // FRAME
                    take(8);
                    break;
                case '}':
                    push(make(Py::Kind::Dict));
                    break;
                case ']':
                    push(make(Py::Kind::List));
                    break;
                case ')':
                    push(make(Py::Kind::Tuple));
                    break;
                case '(':
                    marks_.push_back(stack_.size());
                    break;
                case 'q':
                    memo_[byte()] = top();
                    break;
                case 'r':
                    memo_[static_cast<uint32_t>(number(4))] = top();
                    break;
                case 0x94:  // MEMOIZE
                    memo_[static_cast<uint32_t>(memo_.size())] = top();
                    break;
                case 'h':
                    push(get(byte()));
                    break;
                case 'j':
                    push(get(static_cast<uint32_t>(number(4))));
                    break;
                case 'X':
                    pushString(take(static_cast<std::size_t>(number(4))));
                    break;
                case 0x8c:  // SHORT_BINUNICODE
                    pushString(take(byte()));
                    break;
                case 0x8d:  // BINUNICODE8
                    pushString(take(static_cast<std::size_t>(number(8))));
                    break;
                case 'c': {  // GLOBAL: "module\nname\n"
                    const auto module = line(), name = line();
                    pushGlobal(std::string(module) + "." + std::string(name));
                    break;
                }
                case 0x93: {  // STACK_GLOBAL
                    const auto name = pop(), module = pop();
                    if (name->kind != Py::Kind::Str || module->kind != Py::Kind::Str) fail("a damaged pickle");
                    pushGlobal(module->s + "." + name->s);
                    break;
                }
                case 'J':
                    pushInt(static_cast<int32_t>(number(4)));
                    break;
                case 'K':
                    pushInt(byte());
                    break;
                case 'M':
                    pushInt(static_cast<int64_t>(number(2)));
                    break;
                case 0x8a: {  // LONG1: n bytes, little-endian, two's complement
                    const int n = byte();
                    if (n > 8) fail("a number too large in its pickle");
                    uint64_t v = n ? number(n) : 0;
                    if (n > 0 && n < 8 && (v >> (8 * n - 1)) & 1) v |= ~uint64_t{0} << (8 * n);
                    pushInt(static_cast<int64_t>(v));
                    break;
                }
                case 'G': {  // BINFLOAT, big-endian
                    uint64_t v = 0;
                    for (const char c : take(8)) v = (v << 8) | static_cast<uint8_t>(c);
                    auto p = make(Py::Kind::Float);
                    p->f   = std::bit_cast<double>(v);
                    push(p);
                    break;
                }
                case 'N':
                    push(make(Py::Kind::None));
                    break;
                case 0x88:
                case 0x89: {  // NEWTRUE, NEWFALSE
                    auto p = make(Py::Kind::Bool);
                    p->i   = op == 0x88;
                    push(p);
                    break;
                }
                case 't':
                    pushTuple(popMark());
                    break;
                case 0x85:
                case 0x86:
                case 0x87: {  // TUPLE1, TUPLE2, TUPLE3
                    std::vector<PyRef> items(static_cast<std::size_t>(op - 0x84));
                    for (auto it = items.rbegin(); it != items.rend(); ++it) *it = pop();
                    pushTuple(std::move(items));
                    break;
                }
                case 'Q':
                    push(storage(pop()));
                    break;
                case 'R': {
                    const auto args = pop(), callable = pop();
                    push(call(*callable, *args));
                    break;
                }
                case 's': {
                    const auto value = pop(), key = pop();
                    setItem(top(), key, value);
                    break;
                }
                case 'u': {
                    auto items = popMark();
                    if (items.size() % 2) fail("a damaged pickle");
                    for (std::size_t k = 0; k < items.size(); k += 2) setItem(top(), items[k], items[k + 1]);
                    break;
                }
                case 'a': {
                    const auto item = pop();
                    append(top(), item);
                    break;
                }
                case 'e':
                    for (auto& item : popMark()) append(top(), item);
                    break;
                case 'b':  // BUILD: an object's state (an OrderedDict's _metadata), not needed
                    pop();
                    top();
                    break;
                case '.':
                    return pop();
                default: {
                    char hex[8];
                    std::snprintf(hex, sizeof(hex), "0x%02x", op);
                    fail(std::string("its pickle holds what this does not read (code ") + hex + ")");
                }
            }
        }
    }

   private:
    uint8_t byte() {
        if (pos_ >= data_.size()) fail("its pickle is cut short");
        return static_cast<uint8_t>(data_[pos_++]);
    }
    std::string_view take(std::size_t n) {
        if (n > data_.size() - pos_) fail("its pickle is cut short");
        const auto out = data_.substr(pos_, n);
        pos_ += n;
        return out;
    }
    uint64_t number(int n) {
        const auto b = take(static_cast<std::size_t>(n));
        uint64_t v   = 0;
        for (int i = n - 1; i >= 0; --i) v = (v << 8) | static_cast<uint8_t>(b[static_cast<std::size_t>(i)]);
        return v;
    }
    std::string_view line() {
        const auto end = data_.find('\n', pos_);
        if (end == std::string_view::npos) fail("its pickle is cut short");
        const auto out = data_.substr(pos_, end - pos_);
        pos_           = end + 1;
        return out;
    }

    PyRef make(Py::Kind k) {
        arena_.emplace_back();
        arena_.back().kind = k;
        return &arena_.back();
    }
    void push(PyRef p) { stack_.push_back(p); }
    PyRef pop() {
        if (stack_.empty() || (!marks_.empty() && stack_.size() <= marks_.back())) fail("a damaged pickle");
        const auto p = stack_.back();
        stack_.pop_back();
        return p;
    }
    PyRef top() const {
        if (stack_.empty()) fail("a damaged pickle");
        return stack_.back();
    }
    std::vector<PyRef> popMark() {
        if (marks_.empty()) fail("a damaged pickle");
        const auto at = marks_.back();
        marks_.pop_back();
        std::vector<PyRef> out(stack_.begin() + static_cast<std::ptrdiff_t>(at), stack_.end());
        stack_.resize(at);
        return out;
    }
    PyRef get(uint32_t key) const {
        const auto it = memo_.find(key);
        if (it == memo_.end()) fail("a damaged pickle");
        return it->second;
    }
    void pushString(std::string_view s) {
        auto p = make(Py::Kind::Str);
        p->s   = std::string(s);
        push(p);
    }
    void pushGlobal(std::string name) {
        auto p = make(Py::Kind::Global);
        p->s   = std::move(name);
        push(p);
    }
    void pushInt(int64_t v) {
        auto p = make(Py::Kind::Int);
        p->i   = v;
        push(p);
    }
    void pushTuple(std::vector<PyRef> items) {
        auto p   = make(Py::Kind::Tuple);
        p->items = std::move(items);
        push(p);
    }
    static void setItem(PyRef dict, PyRef key, PyRef value) {
        if (dict->kind != Py::Kind::Dict) fail("a damaged pickle");
        dict->dict.emplace_back(key, value);
    }
    static void append(PyRef list, PyRef item) {
        if (list->kind != Py::Kind::List) fail("a damaged pickle");
        list->items.push_back(item);
    }

    // A persistent id: ("storage", its type, its key, where it was, its number of values).
    PyRef storage(PyRef id) {
        const auto& t = id->items;
        if (id->kind != Py::Kind::Tuple || t.size() != 5 || t[0]->kind != Py::Kind::Str || t[0]->s != "storage" ||
            t[1]->kind != Py::Kind::Global || t[2]->kind != Py::Kind::Str || t[4]->kind != Py::Kind::Int || t[4]->i < 0)
            fail("its pickle refers to something other than a tensor's values");
        auto p  = make(Py::Kind::Storage);
        p->type = t[1]->s;
        p->s    = t[2]->s;
        p->i    = t[4]->i;
        return p;
    }

    static std::vector<int64_t> integers(const Py& tuple) {
        if (tuple.kind != Py::Kind::Tuple) fail("a tensor of a damaged shape");
        std::vector<int64_t> out;
        for (const auto& item : tuple.items) {
            if (item->kind != Py::Kind::Int || item->i < 0) fail("a tensor of a damaged shape");
            out.push_back(item->i);
        }
        return out;
    }

    PyRef call(const Py& callable, const Py& args) {
        if (callable.kind != Py::Kind::Global || args.kind != Py::Kind::Tuple) fail("a damaged pickle");
        const auto& a = args.items;
        if (callable.s == "torch._utils._rebuild_tensor_v2") {
            if (a.size() < 4 || a[0]->kind != Py::Kind::Storage || a[1]->kind != Py::Kind::Int || a[1]->i < 0)
                fail("a damaged tensor");
            auto p    = make(Py::Kind::Tensor);
            p->items  = {a[0]};
            p->i      = a[1]->i;
            p->shape  = integers(*a[2]);
            p->stride = integers(*a[3]);
            if (p->shape.size() != p->stride.size() || p->shape.size() > 8) fail("a tensor of a damaged shape");
            return p;
        }
        if (callable.s == "torch._utils._rebuild_parameter") {
            if (a.empty() || a[0]->kind != Py::Kind::Tensor) fail("a damaged tensor");
            return a[0];
        }
        if (callable.s == "collections.OrderedDict") {
            if (!a.empty()) fail("a damaged pickle");
            return make(Py::Kind::Dict);
        }
        fail("its pickle asks for a Python object this does not read (" + callable.s + ")");
    }

    std::string_view data_;
    std::size_t pos_ = 0;
    std::vector<PyRef> stack_;
    std::vector<std::size_t> marks_;
    std::unordered_map<uint32_t, PyRef> memo_;
    std::deque<Py> arena_;  // every object made, where it stays
};

// ---------------------------------------------------------------------------------------------------------------------
// The tensors by name, their values read from the archive.

float halfToFloat(uint16_t h) {
    const uint32_t sign = static_cast<uint32_t>(h & 0x8000) << 16;
    int exponent        = (h >> 10) & 0x1f;
    uint32_t mantissa   = h & 0x3ff;
    if (exponent == 0x1f) return std::bit_cast<float>(sign | 0x7f800000u | (mantissa << 13));
    if (exponent == 0) {
        if (mantissa == 0) return std::bit_cast<float>(sign);
        // A subnormal: normalised.
        exponent = 1;
        while (!(mantissa & 0x400)) {
            mantissa <<= 1;
            --exponent;
        }
        mantissa &= 0x3ff;
    }
    return std::bit_cast<float>(sign | (static_cast<uint32_t>(exponent + 112) << 23) | (mantissa << 13));
}

class Tensors {
   public:
    Tensors(Archive& zip, std::string prefix, const Py& dict) : zip_(zip), prefix_(std::move(prefix)) {
        for (const auto& [key, value] : dict.dict)
            if (key->kind == Py::Kind::Str && value->kind == Py::Kind::Tensor) tensors_[key->s] = value;
    }

    [[nodiscard]] bool has(const std::string& name) const { return tensors_.count(name) != 0; }
    [[nodiscard]] const std::vector<int64_t>& shape(const std::string& name) const { return tensor(name).shape; }
    // A tensor's dimension, its shape checked to have `rank` of them.
    [[nodiscard]] int dim(const std::string& name, std::size_t rank, std::size_t which) const {
        const auto& s = shape(name);
        if (s.size() != rank)
            fail(name + " is " + dims(s) + " where " + std::to_string(rank) + " dimensions were expected");
        if (s[which] <= 0 || s[which] > (int64_t{1} << 20)) fail(name + " is " + dims(s));
        return static_cast<int>(s[which]);
    }

    // A tensor's values, row after row, its shape checked.
    std::vector<float> values(const std::string& name, std::vector<int64_t> want) {
        const auto& t = tensor(name);
        if (t.shape != want) fail(name + " is " + dims(t.shape) + " where " + dims(want) + " was expected");
        const auto& storage = *t.items.front();
        int elem            = 0;
        if (storage.type == "torch.FloatStorage") elem = 4;
        if (storage.type == "torch.HalfStorage") elem = 2;
        if (!elem) fail(name + "'s numbers are not 32- or 16-bit floats (" + storage.type + ")");
        // Row after row: each dimension's stride the product of those after it (a dimension of 1 has any).
        int64_t count = 1;
        for (std::size_t d = t.shape.size(); d-- > 0;) {
            if (t.shape[d] != 1 && t.stride[d] != count) fail(name + " is not stored row after row");
            count *= t.shape[d];
        }
        if (t.i > storage.i || count > storage.i - t.i) fail(name + " runs past its values");
        const auto entry = prefix_ + "data/" + storage.s;
        const auto bytes = zip_.contents(entry);
        if (bytes.size() % static_cast<std::size_t>(elem) != 0 ||
            static_cast<uint64_t>(storage.i) != bytes.size() / static_cast<std::size_t>(elem))
            fail("the file is damaged (" + entry + " is not the size its tensors say)");
        std::vector<float> out(static_cast<std::size_t>(count));
        const char* at = bytes.data() + static_cast<std::size_t>(t.i) * static_cast<std::size_t>(elem);
        for (std::size_t k = 0; k < out.size(); ++k, at += elem) {
            uint32_t v = 0;
            for (int b = 0; b < elem; ++b) v |= static_cast<uint32_t>(static_cast<uint8_t>(at[b])) << (8 * b);
            out[k] = elem == 4 ? std::bit_cast<float>(v) : halfToFloat(static_cast<uint16_t>(v));
        }
        for (const float v : out)
            if (!std::isfinite(v)) fail(name + " holds a value that is not a number");
        read_ += static_cast<int64_t>(out.size());
        return out;
    }

    [[nodiscard]] int64_t read() const noexcept { return read_; }

   private:
    const Py& tensor(const std::string& name) const {
        const auto it = tensors_.find(name);
        if (it == tensors_.end()) fail("a tensor is missing (" + name + ")");
        return *it->second;
    }

    Archive& zip_;
    std::string prefix_;
    std::map<std::string, const Py*> tensors_;
    int64_t read_ = 0;
};

// ---------------------------------------------------------------------------------------------------------------------
// The computation. Every sum is taken in the order of its terms, starting from zero: the vectors span the outputs
// (a product computes 8 outputs side by side), never the terms of one sum, so a vector of any width gives the same
// numbers.

using Dense = Maia3Net::Dense;

// W's blocks of 8 outputs, from W (out x in) whose value (o, k) is at src[o * out_stride + k * in_stride].
void pack(const float* src, int in, int out, std::size_t out_stride, std::size_t in_stride,
          std::vector<float>& packed) {
    const int blocks = (out + LANES - 1) / LANES;
    packed.assign(static_cast<std::size_t>(blocks) * static_cast<std::size_t>(in) * LANES, 0.0f);
    for (int b = 0; b < blocks; ++b) {
        float* dst = packed.data() + static_cast<std::size_t>(b) * static_cast<std::size_t>(in) * LANES;
        for (int j = 0; j < LANES && b * LANES + j < out; ++j) {
            const float* row = src + static_cast<std::size_t>(b * LANES + j) * out_stride;
            for (int k = 0; k < in; ++k) dst[static_cast<std::size_t>(k) * LANES + j] = row[k * in_stride];
        }
    }
}

// y (rows x out, rows `ldy` apart) = x (rows x in, rows `ldx` apart) . W^T, plus the bias when there is one.
void product(const float* x, int rows, std::size_t ldx, const float* packed, int in, int out, const float* bias,
             float* y, std::size_t ldy) {
    const int blocks = (out + LANES - 1) / LANES;
    for (int b = 0; b < blocks; ++b) {
        const float* w   = packed + static_cast<std::size_t>(b) * static_cast<std::size_t>(in) * LANES;
        const int n0     = b * LANES;
        const int width  = std::min(LANES, out - n0);
        const auto store = [&](const float* acc, int row) {
            float* dst = y + static_cast<std::size_t>(row) * ldy + n0;
            if (bias)
                for (int j = 0; j < width; ++j) dst[j] = acc[j] + bias[n0 + j];
            else
                for (int j = 0; j < width; ++j) dst[j] = acc[j];
        };
        int m = 0;
        for (; m + 4 <= rows; m += 4) {
            float acc[4][LANES] = {};
            const float* x0     = x + static_cast<std::size_t>(m) * ldx;
            const float* x1     = x0 + ldx;
            const float* x2     = x1 + ldx;
            const float* x3     = x2 + ldx;
            for (int k = 0; k < in; ++k) {
                const float* wk = w + static_cast<std::size_t>(k) * LANES;
                const float a0 = x0[k], a1 = x1[k], a2 = x2[k], a3 = x3[k];
                for (int j = 0; j < LANES; ++j) {
                    acc[0][j] += a0 * wk[j];
                    acc[1][j] += a1 * wk[j];
                    acc[2][j] += a2 * wk[j];
                    acc[3][j] += a3 * wk[j];
                }
            }
            for (int r = 0; r < 4; ++r) store(acc[r], m + r);
        }
        for (; m < rows; ++m) {
            float acc[LANES] = {};
            const float* xm  = x + static_cast<std::size_t>(m) * ldx;
            for (int k = 0; k < in; ++k) {
                const float* wk = w + static_cast<std::size_t>(k) * LANES;
                const float a   = xm[k];
                for (int j = 0; j < LANES; ++j) acc[j] += a * wk[j];
            }
            store(acc, m);
        }
    }
}

void apply(const Dense& d, const float* x, int rows, float* y) {
    product(x, rows, static_cast<std::size_t>(d.in), d.packed.data(), d.in, d.out,
            d.bias.empty() ? nullptr : d.bias.data(), y, static_cast<std::size_t>(d.out));
}

// e^x, within 2 units of the last place, the same everywhere (not the system's library): x held to -87..88.
inline float expOf(float x) {
    x = std::min(std::max(x, -87.0f), 88.0f);
    // n = x / ln 2 rounded to the nearest integer: 1.5 * 2^23 added leaves no fraction, and n in the low bits.
    constexpr float ROUND = 12582912.0f;
    const float shifted   = x * 1.44269504f + ROUND;
    const float n         = shifted - ROUND;
    const int32_t whole   = std::bit_cast<int32_t>(shifted) - std::bit_cast<int32_t>(ROUND);
    // x - n ln 2, ln 2 in two parts: the first's product with n is exact.
    const float r = (x - n * 0.693359375f) - n * -2.12194440e-4f;
    float p       = 1.0f / 5040.0f;
    p             = p * r + 1.0f / 720.0f;
    p             = p * r + 1.0f / 120.0f;
    p             = p * r + 1.0f / 24.0f;
    p             = p * r + 1.0f / 6.0f;
    p             = p * r + 0.5f;
    p             = p * r + 1.0f;
    p             = p * r + 1.0f;
    return p * std::bit_cast<float>((whole + 127) << 23);
}

// GELU, the exact one: x times the normal distribution's Φ(x), Φ from erfc (Abramowitz and Stegun 7.1.26, within
// 1.5e-7).
inline float gelu(float x) {
    const float z = std::fabs(x) * 0.707106781f;
    const float t = 1.0f / (1.0f + 0.3275911f * z);
    const float poly =
        t * (0.254829592f + t * (-0.284496736f + t * (1.421413741f + t * (-1.453152027f + t * 1.061405429f))));
    const float tail = 0.5f * poly * expOf(-z * z);  // Φ(-|x|)
    // Φ(x): 1 - tail for x >= 0, tail below, without a branch.
    return x * (0.5f + std::copysign(0.5f - tail, x));
}

void geluAll(float* x, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) x[i] = gelu(x[i]);
}

void layerNorm(float* x, int n, const float* w, const float* b) {
    double sum = 0;
    for (int i = 0; i < n; ++i) sum += x[i];
    const auto mean = static_cast<float>(sum / n);
    double squares  = 0;
    for (int i = 0; i < n; ++i) {
        const double d = x[i] - mean;
        squares += d * d;
    }
    const float scale = 1.0f / std::sqrt(static_cast<float>(squares / n) + NORM_EPSILON);
    for (int i = 0; i < n; ++i) x[i] = (x[i] - mean) * scale * w[i] + b[i];
}

// x = RMSNorm(x + add), token by token.
void addNorm(float* x, const float* add, int width, const float* w) {
    for (int t = 0; t < SQUARES; ++t) {
        float* row       = x + static_cast<std::size_t>(t) * static_cast<std::size_t>(width);
        const float* inc = add + static_cast<std::size_t>(t) * static_cast<std::size_t>(width);
        for (int i = 0; i < width; ++i) row[i] += inc[i];
        double squares = 0;
        for (int i = 0; i < width; ++i) squares += static_cast<double>(row[i]) * row[i];
        const float scale = 1.0f / std::sqrt(static_cast<float>(squares / width) + RMS_EPSILON);
        for (int i = 0; i < width; ++i) row[i] = row[i] * scale * w[i];
    }
}

// The tokens' mean, value by value.
void mean(const float* x, int width, float* out) {
    std::fill_n(out, width, 0.0f);
    for (int t = 0; t < SQUARES; ++t) {
        const float* row = x + static_cast<std::size_t>(t) * static_cast<std::size_t>(width);
        for (int i = 0; i < width; ++i) out[i] += row[i];
    }
    for (int i = 0; i < width; ++i) out[i] *= 1.0f / SQUARES;
}

// A softmax over n values, in place.
void softmax(float* x, int n) {
    float top = x[0];
    for (int i = 1; i < n; ++i) top = std::max(top, x[i]);
    for (int i = 0; i < n; ++i) x[i] = expOf(x[i] - top);
    float sum = 0;
    for (int i = 0; i < n; ++i) sum += x[i];
    const float inv = 1.0f / sum;
    for (int i = 0; i < n; ++i) x[i] *= inv;
}

// ---------------------------------------------------------------------------------------------------------------------
// Moves.

int indexOf(chess::Color side, chess::Move move) {
    int from = move.from().index(), to = move.to().index();
    if (move.typeOf() == chess::Move::CASTLING) to = (from & ~7) + (to > from ? 6 : 2);  // the king's own square
    if (side == chess::Color::BLACK) {
        from ^= 56;
        to ^= 56;
    }
    if (move.typeOf() == chess::Move::PROMOTION) {
        if (from / 8 != 6 || to / 8 != 7) return -1;
        const auto type = move.promotionType();
        const int piece = type == chess::PieceType::QUEEN    ? 0
                          : type == chess::PieceType::ROOK   ? 1
                          : type == chess::PieceType::BISHOP ? 2
                                                             : 3;
        return 4096 + ((from % 8) * 8 + to % 8) * 4 + piece;
    }
    return from * 64 + to;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------

int maia3MoveIndex(const chess::Board& board, chess::Move move) { return indexOf(board.sideToMove(), move); }

std::string maia3IndexMove(int index) {
    if (index < 0 || index >= MAIA3_MOVES) return {};
    const auto square = [](int sq) {
        return std::string{static_cast<char>('a' + sq % 8), static_cast<char>('1' + sq / 8)};
    };
    if (index < 4096) return square(index / 64) + square(index % 64);
    const int p = index - 4096;
    return square(48 + p / 32) + square(56 + p / 4 % 8) + PROMOTIONS[p % 4];
}

std::vector<float> maia3Input(const chess::Board& start, std::span<const chess::Move> moves) {
    std::vector<float> input(static_cast<std::size_t>(SQUARES) * MAIA3_INPUTS, 0.0f);
    // The game's last 8 positions, the current one last.
    const std::size_t first = moves.size() + 1 > MAIA3_POSITIONS ? moves.size() + 1 - MAIA3_POSITIONS : 0;
    std::vector<chess::Board> kept;
    kept.reserve(MAIA3_POSITIONS);
    chess::Board board = start;
    if (first == 0) kept.push_back(board);
    for (std::size_t i = 0; i < moves.size(); ++i) {
        board.makeMove<true>(moves[i]);
        if (i + 1 >= first) kept.push_back(board);
    }
    constexpr chess::PieceType kinds[6] = {chess::PieceType::PAWN, chess::PieceType::KNIGHT, chess::PieceType::BISHOP,
                                           chess::PieceType::ROOK, chess::PieceType::QUEEN,  chess::PieceType::KING};
    const int n                         = static_cast<int>(kept.size());
    for (int frame = 0; frame < MAIA3_POSITIONS; ++frame) {
        // Before the first position kept, that position again.
        const auto& b    = kept[static_cast<std::size_t>(std::max(0, frame - (MAIA3_POSITIONS - n)))];
        const auto us    = b.sideToMove();
        const int mirror = us == chess::Color::BLACK ? 56 : 0;
        for (int k = 0; k < 12; ++k) {
            auto bits = b.pieces(kinds[k % 6], k < 6 ? us : ~us).getBits();
            while (bits) {
                const int sq = std::countr_zero(bits);
                bits &= bits - 1;
                input[static_cast<std::size_t>((sq ^ mirror) * MAIA3_INPUTS + frame * PIECES + k)] = 1.0f;
            }
        }
    }
    return input;
}

std::string Maia3Net::size() const {
    return std::to_string(static_cast<int64_t>(std::llround(static_cast<double>(parameters_) / 1e6))) + "M";
}

std::optional<Maia3Net> Maia3Net::load(const std::filesystem::path& file, std::string& error) {
    std::error_code ec;
    const auto bytes = std::filesystem::file_size(file, ec);
    if (ec) {
        error = "cannot open " + file.string();
        return std::nullopt;
    }
    if (bytes > MAIA3_MAX_FILE_BYTES) {
        error = file.filename().string() + " is larger than the largest Maia-3 network RookStudio runs (" +
                std::to_string(MAIA3_MAX_FILE_BYTES >> 20) + " MB)";
        return std::nullopt;
    }
    try {
        const MappedFile mapped(file);
        return read(std::string_view(reinterpret_cast<const char*>(mapped.data()), mapped.size()), error);
    } catch (const std::exception&) {
        error = "cannot read " + file.string();
        return std::nullopt;
    }
}

std::optional<Maia3Net> Maia3Net::read(std::string_view bytes, std::string& error) {
    try {
        if (bytes.size() > MAIA3_MAX_FILE_BYTES)
            fail("larger than the largest Maia-3 network RookStudio runs (" +
                 std::to_string(MAIA3_MAX_FILE_BYTES >> 20) + " MB)");
        Archive zip(bytes);
        std::string pickle;
        if (!zip.findSuffix("data.pkl", pickle)) fail("not a PyTorch checkpoint (no data.pkl)");
        const auto prefix = pickle.substr(0, pickle.size() - std::string_view("data.pkl").size());
        if (zip.has(prefix + "byteorder") && zip.contents(prefix + "byteorder") != "little")
            fail("its values are stored big-endian");
        const auto data = zip.contents(pickle);
        if (data.size() > MAX_PICKLE) fail("its pickle is far larger than a network's");
        Unpickler unpickler(data);  // holds the objects
        auto* root = unpickler.run();
        if (root->kind != Py::Kind::Dict) fail("not a dictionary of tensors");
        for (const auto& [key, value] : root->dict)
            if (key->kind == Py::Kind::Str && (key->s == "model_state_dict" || key->s == "state_dict") &&
                value->kind == Py::Kind::Dict)
                root = value;
        Tensors t(zip, prefix, *root);

        Maia3Net net;
        // The sizes, from the tensors.
        const int width = t.dim("token_projection.weight", 2, 0), inputs = t.dim("token_projection.weight", 2, 1);
        const int rating = t.dim("elo_embedding_low.weight", 2, 1);
        if (inputs == MAIA3_INPUTS + 2 * rating + 3)
            fail("its tokens take the clocks too (a network with a thinking time), which RookStudio does not run");
        if (inputs != MAIA3_INPUTS + 2 * rating)
            fail("its tokens take " + std::to_string(inputs) + " values where " +
                 std::to_string(MAIA3_INPUTS + 2 * rating) + " were expected");
        if (width % HEAD != 0 || width > MAX_WIDTH) fail("a width of " + std::to_string(width));
        const auto w64 = static_cast<int64_t>(width);
        net.width_     = width;
        net.heads_     = width / HEAD;
        int layers     = 0;
        while (t.has("transformer.layers." + std::to_string(layers) + ".norm1.weight")) ++layers;
        if (layers == 0 || layers > MAX_LAYERS) fail(std::to_string(layers) + " blocks");

        // A linear projection: its weights (out x in) and its bias when it has one.
        const auto dense = [&](const std::string& weights, const std::string& bias, int in, int out) {
            Dense d;
            d.in         = in;
            d.out        = out;
            const auto w = t.values(weights, {out, in});
            pack(w.data(), in, out, static_cast<std::size_t>(in), 1, d.packed);
            if (!bias.empty()) d.bias = t.values(bias, {out});
            return d;
        };
        const auto linear = [&](const std::string& name, int in, int out) {
            return dense(name + ".weight", name + ".bias", in, out);
        };
        const auto unbiased = [&](const std::string& name, int in, int out) {
            return dense(name + ".weight", "", in, out);
        };
        net.rating_low_  = t.values("elo_embedding_low.weight", {1, rating});
        net.rating_high_ = t.values("elo_embedding_high.weight", {1, rating});
        net.projection_  = linear("token_projection", inputs, width);

        std::vector<std::vector<float>> templates;  // as read, to share those that are the same
        for (int l = 0; l < layers; ++l) {
            const auto p    = "transformer.layers." + std::to_string(l) + ".";
            const auto attn = p + "self_attn.";
            Layer layer;
            layer.qkv      = dense(attn + "mha.in_proj_weight", "", width, 3 * width);
            layer.attn_out = unbiased(attn + "mha.out_proj", width, width);
            // The geometric attention bias.
            int compressed = width;
            if (t.has(attn + "sm1.weight")) {
                layer.per_square   = t.dim(attn + "sm1.weight", 2, 0);
                layer.gab_compress = linear(attn + "sm1", width, layer.per_square);
                compressed         = SQUARES * layer.per_square;
            }
            const int hidden = t.dim(attn + "sm2.weight", 2, 0);
            layer.gab_hidden = linear(attn + "sm2", compressed, hidden);
            layer.gab_ln1_w  = t.values(attn + "ln1.weight", {hidden});
            layer.gab_ln1_b  = t.values(attn + "ln1.bias", {hidden});
            const auto tname = t.has(attn + "smolgen_weight") ? attn + "smolgen_weight" : "smolgen_shared_weight";
            const int size   = t.dim(tname, 2, 1);
            if (l == 0) net.templates_size_ = size;
            if (size != net.templates_size_) fail(tname + " is " + dims(t.shape(tname)));
            const int all   = net.heads_ * size;
            layer.gab_heads = linear(attn + "sm3", hidden, all);
            layer.gab_ln2_w = t.values(attn + "ln2.weight", {all});
            layer.gab_ln2_b = t.values(attn + "ln2.bias", {all});
            auto matrix     = t.values(tname, {TEMPLATE_SIZE, size});
            const auto same = std::find(templates.begin(), templates.end(), matrix);
            layer.templates = static_cast<int>(same - templates.begin());
            if (same == templates.end()) {
                Dense d;
                d.in  = size;
                d.out = TEMPLATE_SIZE;
                pack(matrix.data(), size, TEMPLATE_SIZE, static_cast<std::size_t>(size), 1, d.packed);
                net.templates_.push_back(std::move(d));
                templates.push_back(std::move(matrix));
            }
            const int mlp  = t.dim(p + "linear1.weight", 2, 0);
            layer.mlp_up   = linear(p + "linear1", width, mlp);
            layer.mlp_down = linear(p + "linear2", mlp, width);
            layer.norm1    = t.values(p + "norm1.weight", {w64});
            layer.norm2    = t.values(p + "norm2.weight", {w64});
            net.layers_.push_back(std::move(layer));
        }
        net.final_w_      = t.values("transformer.norm.weight", {w64});
        net.final_b_      = t.values("transformer.norm.bias", {w64});
        net.from_         = unbiased("proj_sq_from", width, width);
        net.to_           = unbiased("proj_sq_to", width, width);
        net.promotion_    = unbiased("promo_bias_proj", width, 4);
        net.value_ln_w_   = t.values("last_ln.weight", {w64});
        net.value_ln_b_   = t.values("last_ln.bias", {w64});
        const int hidden  = t.dim("fc_value_hid.weight", 2, 0);
        net.value_hidden_ = linear("fc_value_hid", width, hidden);
        net.value_        = linear("fc_value", hidden, 3);
        // The template matrices counted once each (one for all blocks, as published), not once a block.
        net.parameters_ = t.read() - static_cast<int64_t>(layers - static_cast<int>(net.templates_.size())) *
                                         TEMPLATE_SIZE * net.templates_size_;
        return net;
    } catch (const std::exception& e) {
        error = std::string("not a Maia-3 network RookStudio reads: ") + e.what();
        return std::nullopt;
    }
}

Maia3Net::Output Maia3Net::compute(std::span<const float> input, int self_rating, int opponent_rating) const {
    const int d = width_, heads = heads_, rating = static_cast<int>(rating_low_.size());
    const auto du    = static_cast<std::size_t>(d);
    const int inputs = MAIA3_INPUTS + 2 * rating;
    if (input.size() != static_cast<std::size_t>(SQUARES) * MAIA3_INPUTS)
        throw std::invalid_argument("Maia-3's input is 64 tokens of 96 values");

    // The tokens: the positions' values, the two ratings' embeddings.
    std::vector<float> tokens(static_cast<std::size_t>(SQUARES) * static_cast<std::size_t>(inputs));
    const auto embed = [&](int r, float* out) {
        const float w = static_cast<float>(std::clamp(r, 0, MAIA3_RATING_MAX)) / static_cast<float>(MAIA3_RATING_MAX);
        for (int i = 0; i < rating; ++i)
            out[i] =
                w * rating_low_[static_cast<std::size_t>(i)] + (1.0f - w) * rating_high_[static_cast<std::size_t>(i)];
    };
    for (int t = 0; t < SQUARES; ++t) {
        float* row = tokens.data() + static_cast<std::size_t>(t) * static_cast<std::size_t>(inputs);
        std::copy_n(input.data() + static_cast<std::size_t>(t) * MAIA3_INPUTS, MAIA3_INPUTS, row);
        embed(self_rating, row + MAIA3_INPUTS);
        embed(opponent_rating, row + MAIA3_INPUTS + rating);
    }
    std::vector<float> x(SQUARES * du);
    apply(projection_, tokens.data(), SQUARES, x.data());

    std::size_t up_size = 0, gab_size = du, hidden_size = 0;
    for (const auto& l : layers_) {
        up_size = std::max<std::size_t>(
            {up_size, static_cast<std::size_t>(l.mlp_up.out), static_cast<std::size_t>(l.per_square)});
        gab_size    = std::max(gab_size, static_cast<std::size_t>(l.gab_heads.out));
        hidden_size = std::max(hidden_size, static_cast<std::size_t>(l.gab_hidden.out));
    }
    std::vector<float> qkv(SQUARES * 3 * du), attn(SQUARES * du), add(SQUARES * du), up(SQUARES * up_size);
    std::vector<float> scores(SQUARES * SQUARES), packed, gab(gab_size), gab_hidden(hidden_size),
        bias(static_cast<std::size_t>(heads) * TEMPLATE_SIZE);
    const float scale = 1.0f / std::sqrt(static_cast<float>(HEAD));

    for (const auto& l : layers_) {
        // The geometric attention bias: the position compressed, two layers, the templates mixed.
        const float* compressed = gab.data();
        if (l.per_square) {
            apply(l.gab_compress, x.data(), SQUARES, up.data());  // the squares one after the other
            compressed = up.data();
        } else {
            mean(x.data(), d, gab.data());
        }
        apply(l.gab_hidden, compressed, 1, gab_hidden.data());
        geluAll(gab_hidden.data(), static_cast<std::size_t>(l.gab_hidden.out));
        layerNorm(gab_hidden.data(), l.gab_hidden.out, l.gab_ln1_w.data(), l.gab_ln1_b.data());
        apply(l.gab_heads, gab_hidden.data(), 1, gab.data());
        geluAll(gab.data(), static_cast<std::size_t>(l.gab_heads.out));
        layerNorm(gab.data(), l.gab_heads.out, l.gab_ln2_w.data(), l.gab_ln2_b.data());
        const auto& templates = templates_[static_cast<std::size_t>(l.templates)];
        product(gab.data(), heads, static_cast<std::size_t>(templates_size_), templates.packed.data(), templates.in,
                TEMPLATE_SIZE, nullptr, bias.data(), TEMPLATE_SIZE);

        // The attention, head by head.
        apply(l.qkv, x.data(), SQUARES, qkv.data());
        const std::size_t ld = 3 * du;
        for (int h = 0; h < heads; ++h) {
            const float* q = qkv.data() + static_cast<std::size_t>(h) * HEAD;
            const float* k = q + du;
            const float* v = k + du;
            pack(k, HEAD, SQUARES, ld, 1, packed);  // the keys as the rows of W
            product(q, SQUARES, ld, packed.data(), HEAD, SQUARES, nullptr, scores.data(), SQUARES);
            const float* b = bias.data() + static_cast<std::size_t>(h) * TEMPLATE_SIZE;
            for (std::size_t i = 0; i < scores.size(); ++i) scores[i] = scores[i] * scale + b[i];
            for (int i = 0; i < SQUARES; ++i) softmax(scores.data() + i * SQUARES, SQUARES);
            pack(v, SQUARES, HEAD, 1, ld, packed);  // the values as the columns of W
            product(scores.data(), SQUARES, SQUARES, packed.data(), SQUARES, HEAD, nullptr,
                    attn.data() + static_cast<std::size_t>(h) * HEAD, du);
        }
        apply(l.attn_out, attn.data(), SQUARES, add.data());
        addNorm(x.data(), add.data(), d, l.norm1.data());

        // The MLP.
        apply(l.mlp_up, x.data(), SQUARES, up.data());
        geluAll(up.data(), static_cast<std::size_t>(SQUARES) * static_cast<std::size_t>(l.mlp_up.out));
        apply(l.mlp_down, up.data(), SQUARES, add.data());
        addNorm(x.data(), add.data(), d, l.norm2.data());
    }
    for (int t = 0; t < SQUARES; ++t)
        layerNorm(x.data() + static_cast<std::size_t>(t) * du, d, final_w_.data(), final_b_.data());

    Output out;
    // The outcome: the tokens' mean, LayerNorm, a hidden layer.
    {
        std::vector<float> pooled(du), hidden(static_cast<std::size_t>(value_hidden_.out));
        mean(x.data(), d, pooled.data());
        layerNorm(pooled.data(), d, value_ln_w_.data(), value_ln_b_.data());
        apply(value_hidden_, pooled.data(), 1, hidden.data());
        for (float& h : hidden) h = std::max(h, 0.0f);
        apply(value_, hidden.data(), 1, out.outcome.data());
    }
    // The moves: from . to / sqrt(width), then the promotions.
    std::vector<float> from(SQUARES * du), to(SQUARES * du), promotion(8 * 4);
    apply(from_, x.data(), SQUARES, from.data());
    apply(to_, x.data(), SQUARES, to.data());
    pack(to.data(), d, SQUARES, du, 1, packed);
    out.moves.resize(MAIA3_MOVES);
    product(from.data(), SQUARES, du, packed.data(), d, SQUARES, nullptr, out.moves.data(), SQUARES);
    const float inv_root = 1.0f / std::sqrt(static_cast<float>(d)), root = std::sqrt(static_cast<float>(d));
    for (int i = 0; i < SQUARES * SQUARES; ++i) out.moves[static_cast<std::size_t>(i)] *= inv_root;
    apply(promotion_, to.data() + 56 * du, 8, promotion.data());
    for (int from_file = 0; from_file < 8; ++from_file)
        for (int to_file = 0; to_file < 8; ++to_file)
            for (int piece = 0; piece < 4; ++piece)
                out.moves[static_cast<std::size_t>(4096 + (from_file * 8 + to_file) * 4 + piece)] =
                    out.moves[static_cast<std::size_t>((48 + from_file) * 64 + 56 + to_file)] +
                    root * promotion[static_cast<std::size_t>(to_file * 4 + piece)];
    return out;
}

MaiaEval Maia3Net::evaluate(const chess::Board& position, int self_rating, int opponent_rating) const {
    return evaluate(position, {}, self_rating, opponent_rating);
}

MaiaEval Maia3Net::evaluate(const chess::Board& start, std::span<const chess::Move> moves, int self_rating,
                            int opponent_rating) const {
    chess::Board board = start;
    for (const auto& m : moves) board.makeMove<true>(m);
    const auto out = compute(maia3Input(start, moves), self_rating, opponent_rating);

    MaiaEval eval;
    std::array<float, 3> outcome = out.outcome;
    softmax(outcome.data(), 3);
    eval.loss = outcome[0];
    eval.draw = outcome[1];
    eval.win  = outcome[2];

    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    if (legal.empty()) return eval;
    std::vector<float> shares;
    shares.reserve(legal.size());
    for (const auto& m : legal) {
        const int index = indexOf(board.sideToMove(), m);
        shares.push_back(index >= 0 ? out.moves[static_cast<std::size_t>(index)] : -1e30f);
    }
    softmax(shares.data(), static_cast<int>(shares.size()));
    eval.moves.reserve(legal.size());
    for (std::size_t i = 0; i < shares.size(); ++i) eval.moves.push_back({legal[i], shares[i]});
    std::stable_sort(eval.moves.begin(), eval.moves.end(),
                     [](const MaiaMove& a, const MaiaMove& b) { return a.share > b.share; });
    return eval;
}

}  // namespace fcg::study
