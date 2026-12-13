#include "maia.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <numeric>

#include <zlib.h>

namespace fcg::study {

namespace {

constexpr uint32_t NET_MAGIC     = 0x1c0;
constexpr std::size_t MAX_BYTES  = std::size_t{64} << 20;  // inflated: far more than a network of this kind needs
constexpr int CONV_CHANNELS      = 80;                     // the policy convolution's, 73 of them moves
constexpr int MOVE_CHANNELS      = 73;
constexpr int MAX_FILTERS        = 1024;
constexpr int MAX_BLOCKS         = 64;
constexpr float BN_EPSILON       = 1e-5f;
constexpr const char* PROMOTIONS = "qrb";  // the policy's order of a promotion's pieces

// ---------------------------------------------------------------------------------------------------------------------
// The policy's order (see the header), made once from its description.

struct PolicyTables {
    std::array<std::array<int16_t, 64>, 64> plain{};                   // [from][to]
    std::array<std::array<std::array<int16_t, 3>, 3>, 8> promotion{};  // [file][left, ahead, right][q, r, b]
    std::array<std::array<char, 6>, MAIA_MOVES> names{};
    std::array<int16_t, MOVE_CHANNELS * 64> conv{};  // a channel's square: its move's index, or -1

    PolicyTables() {
        for (auto& row : plain) row.fill(-1);
        for (auto& file : promotion)
            for (auto& dir : file) dir.fill(-1);
        const auto name = [](int sq, char* out) {
            out[0] = static_cast<char>('a' + sq % 8);
            out[1] = static_cast<char>('1' + sq / 8);
        };
        int n = 0;
        for (int from = 0; from < 64; ++from) {
            for (int to = 0; to < 64; ++to) {
                if (from == to) continue;
                const int df = std::abs(to % 8 - from % 8), dr = std::abs(to / 8 - from / 8);
                const bool line   = df == 0 || dr == 0 || df == dr;
                const bool knight = (df == 1 && dr == 2) || (df == 2 && dr == 1);
                if (!line && !knight) continue;
                plain[static_cast<std::size_t>(from)][static_cast<std::size_t>(to)] = static_cast<int16_t>(n);
                auto& text = names[static_cast<std::size_t>(n++)];
                name(from, text.data());
                name(to, text.data() + 2);
            }
        }
        for (int file = 0; file < 8; ++file) {
            for (int dir = -1; dir <= 1; ++dir) {
                if (file + dir < 0 || file + dir > 7) continue;
                for (int piece = 0; piece < 3; ++piece) {
                    promotion[static_cast<std::size_t>(file)][static_cast<std::size_t>(dir + 1)]
                             [static_cast<std::size_t>(piece)] = static_cast<int16_t>(n);
                    auto& text                                 = names[static_cast<std::size_t>(n++)];
                    name(48 + file, text.data());
                    name(56 + file + dir, text.data() + 2);
                    text[4] = PROMOTIONS[piece];
                }
            }
        }
        // The convolution's channels: a queen's lines, a knight's jumps, then the promotions to a rook, a bishop, a
        // queen, to the left, ahead and to the right.
        constexpr int lines[8][2]  = {{0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1}, {-1, 0}, {-1, 1}};
        constexpr int jumps[8][2]  = {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}};
        constexpr int conv_piece[] = {1, 2, 0};  // rook, bishop, queen in the policy's order (q, r, b)
        const auto at              = [&](int channel, int sq, int df, int dr) {
            const int f = sq % 8 + df, r = sq / 8 + dr;
            conv[static_cast<std::size_t>(channel * 64 + sq)] =
                f < 0 || f > 7 || r < 0 || r > 7
                    ? int16_t{-1}
                    : plain[static_cast<std::size_t>(sq)][static_cast<std::size_t>(r * 8 + f)];
        };
        for (int d = 0; d < 8; ++d)
            for (int steps = 1; steps <= 7; ++steps)
                for (int sq = 0; sq < 64; ++sq) at(d * 7 + steps - 1, sq, lines[d][0] * steps, lines[d][1] * steps);
        for (int d = 0; d < 8; ++d)
            for (int sq = 0; sq < 64; ++sq) at(56 + d, sq, jumps[d][0], jumps[d][1]);
        for (int dir = 0; dir < 3; ++dir) {
            for (int piece = 0; piece < 3; ++piece) {
                const int channel = 64 + dir * 3 + piece;
                for (int sq = 0; sq < 64; ++sq) {
                    const int file = sq % 8;
                    const bool ok  = sq / 8 == 6 && file + dir - 1 >= 0 && file + dir - 1 <= 7;
                    conv[static_cast<std::size_t>(channel * 64 + sq)] =
                        ok ? promotion[static_cast<std::size_t>(file)][static_cast<std::size_t>(dir)]
                                      [static_cast<std::size_t>(conv_piece[piece])]
                           : int16_t{-1};
                }
            }
        }
    }
};

const PolicyTables& tables() {
    static const PolicyTables t;
    return t;
}

// The move's index from the side to move's view, Black's mirrored. Castling is the king's move to its rook's square, as
// the library has it (and Chess960's castling with it).
int indexOf(chess::Color side, chess::Move move) {
    int from = move.from().index(), to = move.to().index();
    if (side == chess::Color::BLACK) {
        from ^= 56;
        to ^= 56;
    }
    const auto& t = tables();
    if (move.typeOf() == chess::Move::PROMOTION && move.promotionType() != chess::PieceType::KNIGHT) {
        const int dir   = to % 8 - from % 8 + 1;
        const auto type = move.promotionType();
        const int piece = type == chess::PieceType::QUEEN ? 0 : type == chess::PieceType::ROOK ? 1 : 2;
        if (from / 8 != 6 || dir < 0 || dir > 2) return -1;
        return t.promotion[static_cast<std::size_t>(from % 8)][static_cast<std::size_t>(dir)]
                          [static_cast<std::size_t>(piece)];
    }
    return t.plain[static_cast<std::size_t>(from)][static_cast<std::size_t>(to)];
}

// ---------------------------------------------------------------------------------------------------------------------
// The protobuf, read without its schema's code: varints, fixed32 and length-delimited fields.

struct Field {
    uint32_t number = 0;
    int wire        = 0;
    uint64_t value  = 0;  // a varint, or a fixed32's bits
    std::string_view bytes;
};

class Reader {
   public:
    explicit Reader(std::string_view data) : data_(data) {}

    // The next field; false at the end. Throws on damaged data.
    bool next(Field& f) {
        if (pos_ >= data_.size()) return false;
        const auto key = varint();
        f.number       = static_cast<uint32_t>(key >> 3);
        f.wire         = static_cast<int>(key & 7);
        f.bytes        = {};
        f.value        = 0;
        switch (f.wire) {
            case 0:
                f.value = varint();
                break;
            case 1:
                f.value = fixed(8);
                break;
            case 2: {
                const auto n = varint();
                if (n > data_.size() - pos_) throw std::runtime_error("a field runs past the end of the file");
                f.bytes = data_.substr(pos_, static_cast<std::size_t>(n));
                pos_ += static_cast<std::size_t>(n);
                break;
            }
            case 5:
                f.value = fixed(4);
                break;
            default:
                throw std::runtime_error("a field of an unknown kind");
        }
        return true;
    }

   private:
    uint64_t varint() {
        uint64_t v = 0;
        for (int shift = 0; shift < 64; shift += 7) {
            if (pos_ >= data_.size()) throw std::runtime_error("the file is cut short");
            const auto c = static_cast<uint8_t>(data_[pos_++]);
            v |= static_cast<uint64_t>(c & 0x7f) << shift;
            if (!(c & 0x80)) return v;
        }
        throw std::runtime_error("a number too long");
    }
    uint64_t fixed(std::size_t n) {
        if (n > data_.size() - pos_) throw std::runtime_error("the file is cut short");
        uint64_t v = 0;
        for (std::size_t i = 0; i < n; ++i)
            v |= static_cast<uint64_t>(static_cast<uint8_t>(data_[pos_ + i])) << (8 * i);
        pos_ += n;
        return v;
    }

    std::string_view data_;
    std::size_t pos_ = 0;
};

float floatOf(uint64_t bits) {
    const auto b = static_cast<uint32_t>(bits);
    float f      = 0;
    std::memcpy(&f, &b, sizeof(f));
    return f;
}

// A Layer's values: its 16-bit values between its min and its max.
std::vector<float> layerValues(std::string_view message, const char* what) {
    Reader r(message);
    Field f;
    float lo = 0, hi = 0;
    std::string_view params;
    uint64_t encoding = 0;
    bool dims         = false;
    while (r.next(f)) {
        if (f.number == 1 && f.wire == 5) lo = floatOf(f.value);
        if (f.number == 2 && f.wire == 5) hi = floatOf(f.value);
        if (f.number == 3 && f.wire == 2) params = f.bytes;
        if (f.number == 4 && f.wire == 0) encoding = f.value;
        if (f.number == 5) dims = true;
    }
    if ((encoding != 0 && encoding != 1) || dims)
        throw std::runtime_error(std::string(what) + ": its values are not in the 16-bit linear encoding");
    if (params.size() % 2 != 0) throw std::runtime_error(std::string(what) + ": an odd number of bytes");
    if (!std::isfinite(lo) || !std::isfinite(hi)) throw std::runtime_error(std::string(what) + ": no range");
    std::vector<float> out(params.size() / 2);
    const double scale = (static_cast<double>(hi) - lo) / 65535.0;
    for (std::size_t i = 0; i < out.size(); ++i) {
        const auto u = static_cast<unsigned>(static_cast<uint8_t>(params[2 * i])) |
                       (static_cast<unsigned>(static_cast<uint8_t>(params[2 * i + 1])) << 8);
        out[i]       = static_cast<float>(lo + scale * u);
    }
    return out;
}

// A message's sub-messages by field number (the last of each, or all of them for `repeated`).
struct Message {
    std::array<std::string_view, 64> one{};
    std::vector<std::string_view> repeated;
    std::array<uint64_t, 64> numbers{};
    std::array<bool, 64> has{};

    Message(std::string_view bytes, uint32_t repeated_field = 0) {
        Reader r(bytes);
        Field f;
        while (r.next(f)) {
            if (f.number >= one.size()) continue;
            has[f.number] = true;
            if (f.wire == 2) {
                if (f.number == repeated_field) repeated.push_back(f.bytes);
                one[f.number] = f.bytes;
            } else {
                numbers[f.number] = f.value;
            }
        }
    }
    [[nodiscard]] std::vector<float> layer(uint32_t field, const char* what) const {
        return has[field] ? layerValues(one[field], what) : std::vector<float>{};
    }
};

[[noreturn]] void sizeError(const std::string& what, std::size_t got, std::size_t want) {
    throw std::runtime_error(what + " has " + std::to_string(got) + " values where " + std::to_string(want) +
                             " were expected");
}

// A ConvBlock of `out` filters over `in` inputs, `size` x `size`, its batch norm folded into its weights and biases.
MaiaNet::Conv convBlock(std::string_view bytes, int in, int out, int size, const std::string& what) {
    const Message m(bytes);
    MaiaNet::Conv c;
    c.in        = in;
    c.out       = out;
    c.size      = size;
    c.weights   = m.layer(1, what.c_str());
    auto biases = m.layer(2, what.c_str()), means = m.layer(3, what.c_str()), vars = m.layer(4, what.c_str()),
         gammas = m.layer(5, what.c_str()), betas = m.layer(6, what.c_str());
    const auto n = static_cast<std::size_t>(in) * static_cast<std::size_t>(out) * static_cast<std::size_t>(size * size);
    const auto o = static_cast<std::size_t>(out);
    if (c.weights.size() != n) sizeError(what, c.weights.size(), n);
    if (biases.empty()) biases.assign(o, 0.0f);
    if (biases.size() != o) sizeError(what + "'s biases", biases.size(), o);
    if (!means.empty()) {
        if (gammas.empty()) gammas.assign(o, 1.0f);
        if (betas.empty()) betas.assign(o, 0.0f);
        if (means.size() != o) sizeError(what + "'s means", means.size(), o);
        if (vars.size() != o) sizeError(what + "'s variances", vars.size(), o);
        if (gammas.size() != o) sizeError(what + "'s scales", gammas.size(), o);
        if (betas.size() != o) sizeError(what + "'s offsets", betas.size(), o);
        const std::size_t per = n / o;
        for (std::size_t k = 0; k < o; ++k) {
            const float scale = gammas[k] / std::sqrt(vars[k] + BN_EPSILON);
            for (std::size_t j = 0; j < per; ++j) c.weights[k * per + j] *= scale;
            biases[k] = betas[k] + scale * (biases[k] - means[k]);
        }
    }
    c.biases = std::move(biases);
    return c;
}

std::string inflated(std::string_view bytes) {
    if (bytes.size() < 2 || static_cast<uint8_t>(bytes[0]) != 0x1f || static_cast<uint8_t>(bytes[1]) != 0x8b)
        return std::string(bytes);
    z_stream z{};
    if (inflateInit2(&z, 15 + 32) != Z_OK) throw std::runtime_error("out of memory");
    std::string out;
    z.next_in  = reinterpret_cast<Bytef*>(const_cast<char*>(bytes.data()));
    z.avail_in = static_cast<uInt>(bytes.size());
    char buffer[1 << 16];
    int ret = Z_OK;
    while (ret != Z_STREAM_END) {
        z.next_out  = reinterpret_cast<Bytef*>(buffer);
        z.avail_out = sizeof(buffer);
        ret         = inflate(&z, Z_NO_FLUSH);
        if (ret != Z_OK && ret != Z_STREAM_END) {
            inflateEnd(&z);
            throw std::runtime_error("the file is not gzip data, or is damaged");
        }
        out.append(buffer, sizeof(buffer) - z.avail_out);
        if (out.size() > MAX_BYTES) {
            inflateEnd(&z);
            throw std::runtime_error("the file is far larger than a network of this kind");
        }
        if (ret == Z_OK && z.avail_in == 0 && z.avail_out != 0) {
            inflateEnd(&z);
            throw std::runtime_error("the file is cut short");
        }
    }
    inflateEnd(&z);
    return out;
}

// ---------------------------------------------------------------------------------------------------------------------
// The computation: convolutions as a product of matrices, one position at a time.

// `in` (c.in planes of 64) through the convolution into `out` (c.out planes); `col` is scratch.
void convolve(const MaiaNet::Conv& c, const float* in, float* out, std::vector<float>& col, bool relu) {
    const int taps = c.size * c.size;
    const int k    = c.in * taps;
    const float* src;
    if (c.size == 1) {
        src = in;
    } else {
        // Each input plane's 9 shifted copies, zeros past the edges.
        col.assign(static_cast<std::size_t>(k) * 64, 0.0f);
        for (int i = 0; i < c.in; ++i) {
            const float* plane = in + i * 64;
            for (int ky = 0; ky < 3; ++ky) {
                for (int kx = 0; kx < 3; ++kx) {
                    float* row = col.data() + (static_cast<std::size_t>(i) * 9 + ky * 3 + kx) * 64;
                    for (int y = 0; y < 8; ++y) {
                        const int sy = y + ky - 1;
                        if (sy < 0 || sy > 7) continue;
                        for (int x = 0; x < 8; ++x) {
                            const int sx = x + kx - 1;
                            if (sx >= 0 && sx <= 7) row[y * 8 + x] = plane[sy * 8 + sx];
                        }
                    }
                }
            }
        }
        src = col.data();
    }
    // Four output planes at a time, each input row read once for them.
    int o = 0;
    for (; o + 4 <= c.out; o += 4) {
        float acc[4][64];
        for (int j = 0; j < 4; ++j) std::fill(acc[j], acc[j] + 64, c.biases[static_cast<std::size_t>(o + j)]);
        const float* w0 = c.weights.data() + static_cast<std::size_t>(o) * k;
        const float* w1 = w0 + k;
        const float* w2 = w1 + k;
        const float* w3 = w2 + k;
        for (int r = 0; r < k; ++r) {
            const float* row = src + static_cast<std::size_t>(r) * 64;
            const float a = w0[r], b = w1[r], cc = w2[r], d = w3[r];
            for (int p = 0; p < 64; ++p) {
                const float v = row[p];
                acc[0][p] += a * v;
                acc[1][p] += b * v;
                acc[2][p] += cc * v;
                acc[3][p] += d * v;
            }
        }
        for (int j = 0; j < 4; ++j) {
            float* dst = out + static_cast<std::size_t>(o + j) * 64;
            for (int p = 0; p < 64; ++p) dst[p] = relu ? std::max(acc[j][p], 0.0f) : acc[j][p];
        }
    }
    for (; o < c.out; ++o) {
        float acc[64];
        std::fill(acc, acc + 64, c.biases[static_cast<std::size_t>(o)]);
        const float* w = c.weights.data() + static_cast<std::size_t>(o) * k;
        for (int r = 0; r < k; ++r) {
            const float* row = src + static_cast<std::size_t>(r) * 64;
            for (int p = 0; p < 64; ++p) acc[p] += w[r] * row[p];
        }
        float* dst = out + static_cast<std::size_t>(o) * 64;
        for (int p = 0; p < 64; ++p) dst[p] = relu ? std::max(acc[p], 0.0f) : acc[p];
    }
}

// out = w (outputs x inputs) . in + b, ReLU when asked.
void dense(const std::vector<float>& w, const std::vector<float>& b, const float* in, int inputs, float* out,
           bool relu) {
    const int outputs = static_cast<int>(b.size());
    for (int o = 0; o < outputs; ++o) {
        const float* row = w.data() + static_cast<std::size_t>(o) * static_cast<std::size_t>(inputs);
        float sum        = 0.0f;
        for (int i = 0; i < inputs; ++i) sum += row[i] * in[i];
        sum += b[static_cast<std::size_t>(o)];
        out[o] = relu ? std::max(sum, 0.0f) : sum;
    }
}

void setPlane(std::vector<float>& planes, int plane, float value) {
    std::fill_n(planes.begin() + plane * 64, 64, value);
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------

int maiaMoveIndex(const chess::Board& board, chess::Move move) { return indexOf(board.sideToMove(), move); }

std::string maiaIndexMove(int index) {
    if (index < 0 || index >= MAIA_MOVES) return {};
    const auto& text = tables().names[static_cast<std::size_t>(index)];
    return std::string(text.data(), text[4] ? 5 : 4);
}

std::vector<float> maiaInput(const chess::Board& start, std::span<const chess::Move> moves) {
    std::vector<float> planes(static_cast<std::size_t>(MAIA_PLANES) * 64, 0.0f);
    // The game's positions, the current one last, and their keys for the repetitions.
    std::vector<chess::Board> positions;
    positions.reserve(std::min<std::size_t>(moves.size(), 8) + 1);
    std::vector<uint64_t> keys;
    keys.reserve(moves.size() + 1);
    chess::Board board = start;
    keys.push_back(board.hash());
    const std::size_t keep_from = moves.size() >= 7 ? moves.size() - 7 : 0;  // the first of the 8 positions kept
    if (keep_from == 0) positions.push_back(board);
    for (std::size_t i = 0; i < moves.size(); ++i) {
        board.makeMove<true>(moves[i]);
        keys.push_back(board.hash());
        if (i + 1 >= keep_from) positions.push_back(board);
    }
    const auto us     = board.sideToMove();
    const bool mirror = us == chess::Color::BLACK;
    const auto put    = [&](int plane, chess::Bitboard bb) {
        auto bits = bb.getBits();
        while (bits) {
            const int sq = std::countr_zero(bits);
            bits &= bits - 1;
            planes[static_cast<std::size_t>(plane * 64 + (mirror ? sq ^ 56 : sq))] = 1.0f;
        }
    };
    constexpr chess::PieceType kinds[6] = {chess::PieceType::PAWN, chess::PieceType::KNIGHT, chess::PieceType::BISHOP,
                                           chess::PieceType::ROOK, chess::PieceType::QUEEN,  chess::PieceType::KING};
    const auto drawPosition             = [&](int slot, const chess::Board& b, bool repeated) {
        const int base = slot * 13;
        for (int k = 0; k < 6; ++k) {
            put(base + k, b.pieces(kinds[k], us));
            put(base + 6 + k, b.pieces(kinds[k], ~us));
        }
        if (repeated) setPlane(planes, base + 12, 1.0f);
    };
    const std::size_t n = positions.size();
    for (std::size_t slot = 0; slot < n && slot < 8; ++slot) {
        const auto ply     = moves.size() - slot;  // the position's ply in the game
        const auto key     = keys[ply];
        const bool repeats = std::find(keys.begin(), keys.begin() + static_cast<std::ptrdiff_t>(ply), key) !=
                             keys.begin() + static_cast<std::ptrdiff_t>(ply);
        drawPosition(static_cast<int>(slot), positions[n - 1 - slot], repeats);
    }
    // Before the game's first position: nothing for the starting position, else that position repeated, the pawn that
    // has just moved two squares put back.
    if (n < 8 && positions.front().hash() != chess::Board().hash()) {
        chess::Board first = positions.front();
        const auto ep      = first.enpassantSq();
        for (std::size_t slot = n; slot < 8; ++slot) {
            drawPosition(static_cast<int>(slot), first, false);
            if (ep == chess::Square::NO_SQ) continue;
            // The pawn stands one square past the en passant square, for the side that just moved (not to move).
            const int e      = ep.index();
            const auto mover = ~first.sideToMove();
            const int now    = mover == chess::Color::WHITE ? e + 8 : e - 8;
            const int was    = mover == chess::Color::WHITE ? e - 8 : e + 8;
            const int plane  = static_cast<int>(slot) * 13 + (mover == us ? 0 : 6);
            const auto at    = [&](int sq) { return static_cast<std::size_t>(plane * 64 + (mirror ? sq ^ 56 : sq)); };
            planes[at(now)]  = 0.0f;
            planes[at(was)]  = 1.0f;
        }
    }
    const auto& cr = board.castlingRights();
    using Side     = chess::Board::CastlingRights::Side;
    if (cr.has(us, Side::QUEEN_SIDE)) setPlane(planes, 104, 1.0f);
    if (cr.has(us, Side::KING_SIDE)) setPlane(planes, 105, 1.0f);
    if (cr.has(~us, Side::QUEEN_SIDE)) setPlane(planes, 106, 1.0f);
    if (cr.has(~us, Side::KING_SIDE)) setPlane(planes, 107, 1.0f);
    if (mirror) setPlane(planes, 108, 1.0f);
    setPlane(planes, 109, static_cast<float>(board.halfMoveClock()));
    setPlane(planes, 111, 1.0f);
    return planes;
}

chess::Move MaiaEval::drawn(double temperature, double uniform) const {
    std::vector<float> shares;
    shares.reserve(moves.size());
    for (const auto& m : moves) shares.push_back(m.share);
    const int i = maiaDrawIndex(shares, temperature, uniform);
    return i < 0 ? chess::Move() : moves[static_cast<std::size_t>(i)].move;
}

int maiaDrawIndex(std::span<const float> shares, double temperature, double uniform) {
    if (shares.empty()) return -1;
    if (!(temperature > 0.0)) return 0;
    // Each share's weight, p^(1/T) (p itself at 1, with no pow() to round differently from one library to the other),
    // and their sum: the uniform scaled by it renormalises them.
    std::vector<double> weights(shares.size());
    double total = 0.0;
    for (std::size_t i = 0; i < shares.size(); ++i) {
        const double p = std::max(0.0, static_cast<double>(shares[i]));
        weights[i]     = temperature == 1.0 ? p : std::pow(p, 1.0 / temperature);
        total += weights[i];
    }
    if (!(total > 0.0)) return 0;
    const double target = std::clamp(uniform, 0.0, 1.0) * total;
    double sum          = 0.0;
    for (std::size_t i = 0; i < weights.size(); ++i) {
        sum += weights[i];
        if (target < sum) return static_cast<int>(i);
    }
    // Past the sum by rounding: the last move with a share.
    for (std::size_t i = weights.size(); i-- > 0;)
        if (weights[i] > 0.0) return static_cast<int>(i);
    return 0;
}

double maiaUniform(std::mt19937_64& generator) { return static_cast<double>(generator() >> 11) * 0x1.0p-53; }

float MaiaEval::shareOf(chess::Move move) const noexcept {
    for (const auto& m : moves)
        if (m.move == move) return m.share;
    return 0.0f;
}

std::optional<MaiaNet> MaiaNet::load(const std::filesystem::path& file, std::string& error) {
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        error = "cannot open " + file.string();
        return std::nullopt;
    }
    std::string bytes;
    in.seekg(0, std::ios::end);
    const auto size = in.tellg();
    in.seekg(0);
    if (size < 0 || static_cast<std::size_t>(size) > MAX_BYTES) {
        error = file.filename().string() + " is not a network of this kind";
        return std::nullopt;
    }
    bytes.resize(static_cast<std::size_t>(size));
    in.read(bytes.data(), size);
    if (!in) {
        error = "cannot read " + file.string();
        return std::nullopt;
    }
    return read(bytes, error);
}

std::optional<MaiaNet> MaiaNet::read(std::string_view file, std::string& error) {
    try {
        const auto bytes = inflated(file);
        const Message net(bytes);
        if (!net.has[1] || static_cast<uint32_t>(net.numbers[1]) != NET_MAGIC)
            throw std::runtime_error("not a Leela Chess Zero network");
        if (!net.has[4]) throw std::runtime_error("the network does not say its format");
        const Message format(net.one[4]);
        if (format.numbers[1] != 1) throw std::runtime_error("its weights are not in the 16-bit linear encoding");
        const Message kind(format.one[2]);
        // The one network this reads: the classical 112 input planes, win/draw/loss, residual blocks with
        // squeeze-excitation, a convolution policy, a win/draw/loss value.
        if (kind.numbers[1] != 1) throw std::runtime_error("its input is not the classical 112 planes");
        if (kind.numbers[2] != 2 || kind.numbers[5] != 2)
            throw std::runtime_error("its value is not a win, draw and loss");
        if (kind.numbers[3] != 4)
            throw std::runtime_error("it is not a residual network with squeeze-excitation (an attention body?)");
        if (kind.numbers[4] != 2) throw std::runtime_error("its policy is not a convolution");
        if (!net.has[10]) throw std::runtime_error("the network has no weights");
        const Message w(net.one[10], 2);
        for (const uint32_t field : {1u, 3u, 6u, 7u, 8u, 9u, 10u, 11u})
            if (!w.has[field]) throw std::runtime_error("a layer is missing (" + std::to_string(field) + ")");

        MaiaNet out;
        const Message input(w.one[1]);
        const auto input_weights = input.layer(1, "the input");
        if (input_weights.empty() || input_weights.size() % (MAIA_PLANES * 9) != 0)
            throw std::runtime_error("the input layer has " + std::to_string(input_weights.size()) + " values");
        out.filters_ = static_cast<int>(input_weights.size() / (MAIA_PLANES * 9));
        const int f  = out.filters_;
        if (f > MAX_FILTERS) throw std::runtime_error("too many filters");
        if (w.repeated.empty() || w.repeated.size() > MAX_BLOCKS)
            throw std::runtime_error(std::to_string(w.repeated.size()) + " residual blocks");
        out.input_ = convBlock(w.one[1], MAIA_PLANES, f, 3, "the input");
        for (std::size_t i = 0; i < w.repeated.size(); ++i) {
            const auto name = "block " + std::to_string(i + 1);
            const Message r(w.repeated[i]);
            if (!r.has[1] || !r.has[2]) throw std::runtime_error(name + " lacks a convolution");
            Block b;
            b.conv1 = convBlock(r.one[1], f, f, 3, name);
            b.conv2 = convBlock(r.one[2], f, f, 3, name);
            if (r.has[3]) {
                const Message se(r.one[3]);
                const auto what = name + "'s squeeze-excitation";
                b.b1            = se.layer(2, what.c_str());
                b.se            = static_cast<int>(b.b1.size());
                b.w1            = se.layer(1, what.c_str());
                b.w2            = se.layer(3, what.c_str());
                b.b2            = se.layer(4, what.c_str());
                const auto s = static_cast<std::size_t>(b.se), ff = static_cast<std::size_t>(f);
                if (s == 0) throw std::runtime_error(what + " is empty");
                if (b.w1.size() != s * ff) sizeError(what, b.w1.size(), s * ff);
                if (b.w2.size() != 2 * ff * s) sizeError(what, b.w2.size(), 2 * ff * s);
                if (b.b2.size() != 2 * ff) sizeError(what, b.b2.size(), 2 * ff);
            }
            out.blocks_.push_back(std::move(b));
        }
        out.policy1_ = convBlock(w.one[11], f, f, 3, "the policy");
        out.policy_  = convBlock(w.one[3], f, CONV_CHANNELS, 3, "the policy's moves");
        // The value head: its channels from its first layer.
        const Message value(w.one[6]);
        const auto value_weights = value.layer(1, "the value");
        if (value_weights.empty() || value_weights.size() % static_cast<std::size_t>(f) != 0)
            throw std::runtime_error("the value layer has " + std::to_string(value_weights.size()) + " values");
        const int channels = static_cast<int>(value_weights.size() / static_cast<std::size_t>(f));
        out.value_         = convBlock(w.one[6], f, channels, 1, "the value");
        out.ip1_b_         = w.layer(8, "the value");
        out.value_hidden_  = static_cast<int>(out.ip1_b_.size());
        out.ip1_w_         = w.layer(7, "the value");
        out.ip2_w_         = w.layer(9, "the value");
        out.ip2_b_         = w.layer(10, "the value");
        const auto hidden  = static_cast<std::size_t>(out.value_hidden_);
        if (hidden == 0) throw std::runtime_error("the value layer is empty");
        if (out.ip1_w_.size() != hidden * static_cast<std::size_t>(channels) * 64)
            sizeError("the value layer", out.ip1_w_.size(), hidden * static_cast<std::size_t>(channels) * 64);
        if (out.ip2_b_.size() != 3) sizeError("the value's outcome", out.ip2_b_.size(), 3);
        if (out.ip2_w_.size() != 3 * hidden) sizeError("the value's outcome", out.ip2_w_.size(), 3 * hidden);
        return out;
    } catch (const std::exception& e) {
        error = std::string("not a network RookStudio reads: ") + e.what();
        return std::nullopt;
    }
}

MaiaEval MaiaNet::evaluate(const chess::Board& position) const { return evaluate(position, {}); }

MaiaEval MaiaNet::evaluate(const chess::Board& start, std::span<const chess::Move> moves) const {
    chess::Board board = start;
    for (const auto& m : moves) board.makeMove<true>(m);
    MaiaEval eval;
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);

    const auto planes = maiaInput(start, moves);
    const auto f      = static_cast<std::size_t>(filters_);
    std::vector<float> col, x(f * 64), t(f * 64), u(f * 64);
    convolve(input_, planes.data(), x.data(), col, true);
    std::vector<float> pooled(f), hidden, scale(2 * f);
    for (const auto& b : blocks_) {
        convolve(b.conv1, x.data(), t.data(), col, true);
        convolve(b.conv2, t.data(), u.data(), col, false);
        if (b.se > 0) {
            for (std::size_t c = 0; c < f; ++c)
                pooled[c] = std::accumulate(u.begin() + static_cast<std::ptrdiff_t>(c * 64),
                                            u.begin() + static_cast<std::ptrdiff_t>(c * 64 + 64), 0.0f) /
                            64.0f;
            hidden.resize(static_cast<std::size_t>(b.se));
            dense(b.w1, b.b1, pooled.data(), filters_, hidden.data(), true);
            dense(b.w2, b.b2, hidden.data(), b.se, scale.data(), false);
            for (std::size_t c = 0; c < f; ++c) {
                const float gamma = 1.0f / (1.0f + std::exp(-scale[c]));
                const float beta  = scale[f + c];
                for (std::size_t p = 0; p < 64; ++p)
                    x[c * 64 + p] = std::max(gamma * u[c * 64 + p] + beta + x[c * 64 + p], 0.0f);
            }
        } else {
            for (std::size_t i = 0; i < x.size(); ++i) x[i] = std::max(u[i] + x[i], 0.0f);
        }
    }

    // The value: win, draw, loss.
    {
        std::vector<float> v(static_cast<std::size_t>(value_.out) * 64), h(static_cast<std::size_t>(value_hidden_));
        convolve(value_, x.data(), v.data(), col, true);
        dense(ip1_w_, ip1_b_, v.data(), value_.out * 64, h.data(), true);
        float wdl[3];
        dense(ip2_w_, ip2_b_, h.data(), value_hidden_, wdl, false);
        const float top = std::max({wdl[0], wdl[1], wdl[2]});
        float sum       = 0;
        for (float& z : wdl) sum += (z = std::exp(z - top));
        eval.win  = wdl[0] / sum;
        eval.draw = wdl[1] / sum;
        eval.loss = wdl[2] / sum;
    }

    // The policy over the legal moves.
    if (legal.empty()) return eval;
    convolve(policy1_, x.data(), t.data(), col, true);
    std::vector<float> logits(static_cast<std::size_t>(CONV_CHANNELS) * 64);
    convolve(policy_, t.data(), logits.data(), col, false);
    std::array<float, MAIA_MOVES> policy;
    policy.fill(-1e30f);
    const auto& conv = tables().conv;
    for (std::size_t i = 0; i < conv.size(); ++i)
        if (conv[i] >= 0) policy[static_cast<std::size_t>(conv[i])] = logits[i];
    std::vector<float> chosen;
    chosen.reserve(legal.size());
    float top = -1e30f;
    for (const auto& m : legal) {
        const int index = indexOf(board.sideToMove(), m);
        chosen.push_back(index >= 0 ? policy[static_cast<std::size_t>(index)] : -1e30f);
        top = std::max(top, chosen.back());
    }
    double sum = 0;
    for (float& z : chosen) sum += (z = z <= -1e29f ? 0.0f : std::exp(z - top));
    eval.moves.reserve(legal.size());
    for (std::size_t i = 0; i < chosen.size(); ++i)
        eval.moves.push_back({legal[i], sum > 0 ? static_cast<float>(chosen[i] / sum) : 0.0f});
    std::stable_sort(eval.moves.begin(), eval.moves.end(),
                     [](const MaiaMove& a, const MaiaMove& b) { return a.share > b.share; });
    return eval;
}

}  // namespace fcg::study
