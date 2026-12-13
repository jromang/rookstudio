// The Maia-3 networks read and computed by RookStudio (#252, study/maia3.hpp): the 4352 moves' indexes, the tokens'
// values of positions and their history (as the authors' package makes them: study/tests/data/maia3-golden.json, made
// by tools/maia3/golden.py), networks written by the test (tests/support/maia3_net.hpp) read and computed as a plain
// reference in the test computes them, networks whose outputs are worked out by hand, damaged files and files of other
// kinds refused with their reason. The published networks are compared with the authors' package when
// FCG_MAIA3_WEIGHTS names their folder, and measured on players' moves when FCG_MAIA3_ACCURACY names positions (test
// cases of their own, skipped otherwise).

#include <doctest/doctest.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <chess.hpp>
#include <json.hpp>
#include <study/maia3.hpp>

#include "maia3_net.hpp"
#include "test_support.hpp"

using namespace fcg::study;
using fcg::test::Maia3Tensor;
using fcg::test::TinyMaia3;
namespace fs = std::filesystem;

namespace {

std::vector<chess::Move> movesOf(chess::Board board, const std::vector<std::string>& ucis) {
    std::vector<chess::Move> out;
    for (const auto& u : ucis) {
        const auto m = chess::uci::uciToMove(board, u);
        REQUIRE_MESSAGE(m != chess::Move::NO_MOVE, u);
        out.push_back(m);
        board.makeMove<true>(m);
    }
    return out;
}

chess::Board startOf(const std::string& start) { return start == "startpos" ? chess::Board() : chess::Board(start); }

const nlohmann::json& golden() {
    static const auto data = nlohmann::json::parse(
        fcg::test::readFile(fcg::test::sourcePath() / "study" / "tests" / "data" / "maia3-golden.json"));
    return data;
}

// A move's UCI from its side's view, White's way: Black's mirrored (e7e5 is e2e4), castling the king's two squares.
std::string ownView(const chess::Board& board, chess::Move m) {
    auto uci = chess::uci::moveToUci(m);
    if (board.sideToMove() == chess::Color::BLACK) {
        uci[1] = static_cast<char>('1' + '8' - uci[1]);
        uci[3] = static_cast<char>('1' + '8' - uci[3]);
    }
    return uci;
}

Maia3Net readNet(const std::string& bytes) {
    std::string error;
    auto net = Maia3Net::read(bytes, error);
    REQUIRE_MESSAGE(net, error);
    return std::move(*net);
}

// The model computed plainly, in double, from the tensors as the test wrote them: what Maia3Net must give.
class Reference {
   public:
    explicit Reference(const std::vector<Maia3Tensor>& tensors) {
        for (const auto& t : tensors) by_[t.name] = &t;
    }

    std::vector<double> logits(const std::vector<float>& input, int self, int opponent,
                               std::array<double, 3>& out) const {
        const int d = static_cast<int>(t("proj_sq_to.weight").shape[0]), heads = d / 32;
        const int rating = static_cast<int>(t("elo_embedding_low.weight").shape[1]), inputs = 96 + 2 * rating;
        std::vector<double> tokens(static_cast<std::size_t>(64 * inputs));
        const auto embed = [&](int r, std::size_t at) {
            const double w = std::clamp(r, 0, 5000) / 5000.0;
            for (int i = 0; i < rating; ++i)
                tokens[at + static_cast<std::size_t>(i)] =
                    w * t("elo_embedding_low.weight").values[static_cast<std::size_t>(i)] +
                    (1 - w) * t("elo_embedding_high.weight").values[static_cast<std::size_t>(i)];
        };
        for (int s = 0; s < 64; ++s) {
            for (int i = 0; i < 96; ++i)
                tokens[static_cast<std::size_t>(s * inputs + i)] = input[static_cast<std::size_t>(s * 96 + i)];
            embed(self, static_cast<std::size_t>(s * inputs + 96));
            embed(opponent, static_cast<std::size_t>(s * inputs + 96 + rating));
        }
        auto x = linear(tokens, 64, "token_projection.weight", "token_projection.bias");
        for (int l = 0; by_.count("transformer.layers." + std::to_string(l) + ".norm1.weight"); ++l) {
            const auto p = "transformer.layers." + std::to_string(l) + ".", a = p + "self_attn.";
            // The attention bias.
            std::vector<double> compressed;
            if (by_.count(a + "sm1.weight")) {
                compressed = linear(x, 64, a + "sm1.weight", a + "sm1.bias");
            } else {
                compressed.assign(static_cast<std::size_t>(d), 0.0);
                for (int s = 0; s < 64; ++s)
                    for (int i = 0; i < d; ++i)
                        compressed[static_cast<std::size_t>(i)] += x[static_cast<std::size_t>(s * d + i)] / 64;
            }
            auto h1 = linear(compressed, 1, a + "sm2.weight", a + "sm2.bias");
            for (auto& v : h1) v = gelu(v);
            layerNorm(h1.data(), static_cast<int>(h1.size()), a + "ln1");
            auto h2 = linear(h1, 1, a + "sm3.weight", a + "sm3.bias");
            for (auto& v : h2) v = gelu(v);
            layerNorm(h2.data(), static_cast<int>(h2.size()), a + "ln2");
            const auto& templates = t(a + "smolgen_weight");
            const auto size       = static_cast<int>(templates.shape[1]);
            // The attention.
            const auto qkv = linear(x, 64, a + "mha.in_proj_weight", "");
            std::vector<double> attended(static_cast<std::size_t>(64 * d));
            for (int h = 0; h < heads; ++h) {
                for (int i = 0; i < 64; ++i) {
                    std::array<double, 64> s{};
                    double top = -1e300;
                    for (int j = 0; j < 64; ++j) {
                        double dot = 0;
                        for (int c = 0; c < 32; ++c)
                            dot += qkv[static_cast<std::size_t>(i * 3 * d + h * 32 + c)] *
                                   qkv[static_cast<std::size_t>(j * 3 * d + d + h * 32 + c)];
                        double bias = 0;
                        for (int k = 0; k < size; ++k)
                            bias += h2[static_cast<std::size_t>(h * size + k)] *
                                    templates.values[static_cast<std::size_t>((i * 64 + j) * size + k)];
                        s[static_cast<std::size_t>(j)] = dot / std::sqrt(32.0) + bias;
                        top                            = std::max(top, s[static_cast<std::size_t>(j)]);
                    }
                    double sum = 0;
                    for (auto& v : s) sum += (v = std::exp(v - top));
                    for (int c = 0; c < 32; ++c) {
                        double v = 0;
                        for (int j = 0; j < 64; ++j)
                            v += s[static_cast<std::size_t>(j)] / sum *
                                 qkv[static_cast<std::size_t>(j * 3 * d + 2 * d + h * 32 + c)];
                        attended[static_cast<std::size_t>(i * d + h * 32 + c)] = v;
                    }
                }
            }
            const auto add = linear(attended, 64, a + "mha.out_proj.weight", "");
            for (std::size_t i = 0; i < x.size(); ++i) x[i] += add[i];
            rmsNorm(x, d, p + "norm1.weight");
            auto up = linear(x, 64, p + "linear1.weight", p + "linear1.bias");
            for (auto& v : up) v = gelu(v);
            const auto down = linear(up, 64, p + "linear2.weight", p + "linear2.bias");
            for (std::size_t i = 0; i < x.size(); ++i) x[i] += down[i];
            rmsNorm(x, d, p + "norm2.weight");
        }
        for (int s = 0; s < 64; ++s) layerNorm(x.data() + s * d, d, "transformer.norm");
        // The outcome.
        std::vector<double> pooled(static_cast<std::size_t>(d), 0.0);
        for (int s = 0; s < 64; ++s)
            for (int i = 0; i < d; ++i)
                pooled[static_cast<std::size_t>(i)] += x[static_cast<std::size_t>(s * d + i)] / 64;
        layerNorm(pooled.data(), d, "last_ln");
        auto hidden = linear(pooled, 1, "fc_value_hid.weight", "fc_value_hid.bias");
        for (auto& v : hidden) v = std::max(v, 0.0);
        const auto value = linear(hidden, 1, "fc_value.weight", "fc_value.bias");
        std::copy(value.begin(), value.end(), out.begin());
        // The moves.
        const auto from = linear(x, 64, "proj_sq_from.weight", ""), to = linear(x, 64, "proj_sq_to.weight", "");
        std::vector<double> logits(MAIA3_MOVES);
        for (int f = 0; f < 64; ++f)
            for (int s = 0; s < 64; ++s) {
                double dot = 0;
                for (int i = 0; i < d; ++i)
                    dot += from[static_cast<std::size_t>(f * d + i)] * to[static_cast<std::size_t>(s * d + i)];
                logits[static_cast<std::size_t>(f * 64 + s)] = dot / std::sqrt(static_cast<double>(d));
            }
        const std::vector<double> last(to.begin() + 56 * d, to.end());
        const auto promotion = linear(last, 8, "promo_bias_proj.weight", "");
        for (int ff = 0; ff < 8; ++ff)
            for (int tf = 0; tf < 8; ++tf)
                for (int k = 0; k < 4; ++k)
                    logits[static_cast<std::size_t>(4096 + (ff * 8 + tf) * 4 + k)] =
                        logits[static_cast<std::size_t>((48 + ff) * 64 + 56 + tf)] +
                        std::sqrt(static_cast<double>(d)) * promotion[static_cast<std::size_t>(tf * 4 + k)];
        return logits;
    }

   private:
    const Maia3Tensor& t(const std::string& name) const { return *by_.at(name); }
    static double gelu(double v) { return 0.5 * v * (1 + std::erf(v / std::sqrt(2.0))); }
    std::vector<double> linear(const std::vector<double>& x, int rows, const std::string& weights,
                               const std::string& bias) const {
        const auto& w = t(weights);
        const int out = static_cast<int>(w.shape[0]), in = static_cast<int>(w.shape[1]);
        const auto* b = bias.empty() ? nullptr : &t(bias);
        std::vector<double> y(static_cast<std::size_t>(rows * out));
        for (int r = 0; r < rows; ++r)
            for (int o = 0; o < out; ++o) {
                double sum = b ? b->values[static_cast<std::size_t>(o)] : 0.0;
                for (int k = 0; k < in; ++k)
                    sum += x[static_cast<std::size_t>(r * in + k)] * w.values[static_cast<std::size_t>(o * in + k)];
                y[static_cast<std::size_t>(r * out + o)] = sum;
            }
        return y;
    }
    void layerNorm(double* x, int n, const std::string& name) const {
        double mean = 0, var = 0;
        for (int i = 0; i < n; ++i) mean += x[i] / n;
        for (int i = 0; i < n; ++i) var += (x[i] - mean) * (x[i] - mean) / n;
        for (int i = 0; i < n; ++i)
            x[i] = (x[i] - mean) / std::sqrt(var + 1e-5) * t(name + ".weight").values[static_cast<std::size_t>(i)] +
                   t(name + ".bias").values[static_cast<std::size_t>(i)];
    }
    void rmsNorm(std::vector<double>& x, int d, const std::string& weights) const {
        for (int s = 0; s < 64; ++s) {
            double squares = 0;
            for (int i = 0; i < d; ++i)
                squares += x[static_cast<std::size_t>(s * d + i)] * x[static_cast<std::size_t>(s * d + i)];
            const double scale = 1 / std::sqrt(squares / d + FLT_EPSILON);
            for (int i = 0; i < d; ++i)
                x[static_cast<std::size_t>(s * d + i)] *= scale * t(weights).values[static_cast<std::size_t>(i)];
        }
    }

    std::map<std::string, const Maia3Tensor*> by_;
};

// The largest difference between the network's logits and the reference's, over positions of all kinds.
double largestDifference(const Maia3Net& net, const std::vector<Maia3Tensor>& tensors) {
    const Reference reference(tensors);
    double largest                                                 = 0;
    const std::pair<const char*, std::vector<std::string>> games[] = {
        {"startpos", {}},
        {"startpos", {"e2e4", "c7c5", "g1f3", "d7d6", "d2d4", "c5d4", "f3d4", "g8f6", "b1c3"}},
        {"1r2k3/P1P5/8/8/8/8/1p1p4/R3K2R b KQ - 0 1", {}},
        {"8/8/8/4k3/8/8/4P3/4K3 w - - 0 1", {"e1d2", "e5d5"}},
    };
    const std::pair<int, int> ratings[] = {{1500, 1500}, {600, 2600}, {-100, 9000}};
    for (std::size_t g = 0; g < std::size(games); ++g) {
        const auto start            = startOf(games[g].first);
        const auto input            = maia3Input(start, movesOf(start, games[g].second));
        const auto [self, opponent] = ratings[g % std::size(ratings)];
        const auto out              = net.compute(input, self, opponent);
        std::array<double, 3> outcome{};
        const auto want = reference.logits(input, self, opponent, outcome);
        REQUIRE(out.moves.size() == want.size());
        for (std::size_t i = 0; i < want.size(); ++i)
            largest = std::max(largest, std::abs(out.moves[i] - want[i]) / std::max(1.0, std::abs(want[i])));
        for (std::size_t i = 0; i < 3; ++i)
            largest = std::max(largest, std::abs(out.outcome[i] - outcome[i]) / std::max(1.0, std::abs(outcome[i])));
    }
    return largest;
}

// The parameters a network reads: not the thinking time's head; the template matrix once, not once a block.
int64_t parametersOf(const std::vector<Maia3Tensor>& tensors) {
    int64_t n = 0;
    for (const auto& t : tensors)
        if (t.name.find("ponder") == std::string::npos && t.name.find(".smolgen_weight") == std::string::npos)
            n += t.count();
    return n;
}

}  // namespace

TEST_CASE(
    "maia3: the 4352 moves, each its index and back: castling the king's two squares, promotions, Black mirrored") {
    std::set<std::string> names;
    for (int i = 0; i < MAIA3_MOVES; ++i) names.insert(maia3IndexMove(i));
    CHECK(names.size() == 4352u);
    CHECK(maia3IndexMove(-1).empty());
    CHECK(maia3IndexMove(MAIA3_MOVES).empty());
    // The indexes as the authors' package numbers its moves.
    for (const auto& [index, uci] : golden()["indexes"].items()) {
        CAPTURE(index);
        CHECK(maia3IndexMove(std::stoi(index)) == uci.get<std::string>());
    }

    // Every legal move of positions of all kinds: a distinct index, which names the move from its side's view.
    const char* fens[] = {
        "r3k2r/pppq1ppp/2npbn2/2b1p3/2B1P3/2NPBN2/PPPQ1PPP/R3K2R w KQkq - 4 8",
        "r3k2r/pppq1ppp/2npbn2/2b1p3/2B1P3/2NPBN2/PPPQ1PPP/R3K2R b KQkq - 4 8",
        "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3",
        "rnbqkbnr/pppp1ppp/8/8/3Pp3/5N2/PPP1PPPP/RNBQKB1R b KQkq d3 0 3",
        "1r2k3/P1P5/8/8/8/8/1p1p4/R3K2R w KQ - 0 1",
        "1r2k3/P1P5/8/8/8/8/1p1p4/R3K2R b KQ - 0 1",
        "4k3/8/8/8/3Q4/8/8/4K3 w - - 0 1",
        chess::constants::STARTPOS,
    };
    for (const char* fen : fens) {
        CAPTURE(fen);
        const chess::Board board(fen);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        REQUIRE(!legal.empty());
        std::set<int> seen;
        for (const auto& m : legal) {
            const int index = maia3MoveIndex(board, m);
            CAPTURE(chess::uci::moveToUci(m));
            REQUIRE(index >= 0);
            REQUIRE(index < MAIA3_MOVES);
            CHECK(seen.insert(index).second);
            CHECK(maia3IndexMove(index) == ownView(board, m));
        }
    }
    // Castling, the king's two squares; Black's moves mirrored; en passant, the pawn's diagonal.
    const chess::Board castle("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    CHECK(maia3MoveIndex(castle, chess::uci::uciToMove(castle, "e1g1")) == 4 * 64 + 6);
    CHECK(maia3MoveIndex(castle, chess::uci::uciToMove(castle, "e1c1")) == 4 * 64 + 2);
    const chess::Board black_castle("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1");
    CHECK(maia3IndexMove(maia3MoveIndex(black_castle, chess::uci::uciToMove(black_castle, "e8c8"))) == "e1c1");
    const chess::Board ep("rnbqkbnr/pppp1ppp/8/8/3Pp3/5N2/PPP1PPPP/RNBQKB1R b KQkq d3 0 3");
    CHECK(maia3IndexMove(maia3MoveIndex(ep, chess::uci::uciToMove(ep, "e4d3"))) == "e5d6");
    const chess::Board promote("1r2k3/P1P5/8/8/8/8/8/4K3 w - - 0 1");
    CHECK(maia3MoveIndex(promote, chess::uci::uciToMove(promote, "a7b8n")) == 4096 + (0 * 8 + 1) * 4 + 3);
    CHECK(maia3MoveIndex(promote, chess::uci::uciToMove(promote, "c7c8q")) == 4096 + (2 * 8 + 2) * 4 + 0);
}

TEST_CASE("maia3: the tokens' values of a position and its history, as the authors' package makes them") {
    // The positions of the golden file: the package's tokens, each one's 96 values.
    for (const auto& p : golden()["positions"]) {
        CAPTURE(p["name"].get<std::string>());
        const auto start = startOf(p["start"].get<std::string>());
        const auto input = maia3Input(start, movesOf(start, p["moves"].get<std::vector<std::string>>()));
        REQUIRE(input.size() == 64u * 96u);
        std::string ones;
        for (std::size_t i = 0; i < input.size(); ++i) {
            if (input[i] == 0.0f) continue;
            CHECK(input[i] == 1.0f);
            ones += (ones.empty() ? "" : " ") + std::to_string(i);
        }
        CHECK(ones == p["tokens"].get<std::string>());
    }

    // By hand. The start alone: the same position 8 times, White's view: e2 (token 12) holds our pawn in each.
    const chess::Board start;
    auto input       = maia3Input(start, {});
    const auto value = [&](const char* square, int position, int piece) {
        const int sq = (square[1] - '1') * 8 + (square[0] - 'a');
        return input[static_cast<std::size_t>(sq * 96 + position * 12 + piece)];
    };
    for (int position = 0; position < 8; ++position) {
        CHECK(value("e2", position, 0) == 1.0f);
        CHECK(value("e8", position, 11) == 1.0f);  // their king
        CHECK(value("e1", position, 5) == 1.0f);   // our king
    }
    // After 1.e4, Black to move: the current position (the last) mirrored, Black's men ours; the start before it, from
    // White's view, and the start again before that.
    input = maia3Input(start, movesOf(start, {"e2e4"}));
    CHECK(value("e2", 7, 0) == 1.0f);  // Black's e7 pawn, mirrored
    CHECK(value("e5", 7, 6) == 1.0f);  // White's e4 pawn, mirrored
    CHECK(value("e4", 7, 6) == 0.0f);
    CHECK(value("e2", 6, 0) == 1.0f);  // White's e2 pawn, the start from its own side's view
    CHECK(value("e2", 0, 0) == 1.0f);
    // Nine moves: the oldest position kept is the one after 1.e4 e5 (Black's knights at home, White's on g1).
    input = maia3Input(start, movesOf(start, {"e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6", "b5a4", "g8f6", "e1g1"}));
    CHECK(value("g1", 0, 1) == 1.0f);  // after 1.e4 e5, White to move: our knight on g1
    CHECK(value("f6", 1, 7) == 1.0f);  // after 2.Nf3, Black to move: White's knight on f3, mirrored, theirs
    CHECK(value("f3", 1, 7) == 0.0f);
    CHECK(value("g8", 7, 11) == 1.0f);  // now, Black to move: White's king castled to g1, mirrored, theirs
    CHECK(value("g1", 7, 11) == 0.0f);
}

TEST_CASE("maia3: a network written by the test, read and computed as a plain reference computes it") {
    // The 5M's kind (the GAB from the tokens' mean) and the 23M's (a few values a square), of sizes of their own, some
    // not multiples of the products' 8.
    TinyMaia3 mean_kind;
    TinyMaia3 square_kind;
    square_kind.width        = 96;
    square_kind.layers       = 3;
    square_kind.per_square   = 3;
    square_kind.gab_hidden   = 12;
    square_kind.templates    = 5;
    square_kind.mlp          = 100;
    square_kind.value_hidden = 10;
    square_kind.rating       = 5;
    square_kind.seed         = 7;
    for (const auto& spec : {mean_kind, square_kind}) {
        CAPTURE(spec.width);
        const auto tensors = fcg::test::tinyMaia3(spec);
        const auto net     = readNet(fcg::test::maia3Checkpoint(tensors));
        CHECK(net.width() == spec.width);
        CHECK(net.heads() == spec.width / 32);
        CHECK(net.layers() == spec.layers);
        CHECK(net.parameters() == parametersOf(tensors));
        const double largest = largestDifference(net, tensors);
        MESSAGE("the largest difference from the reference: " << largest);
        CHECK(largest < 1e-4);
    }

    // Its template matrix stored once a block, and different in each block: each block its own.
    auto tensors = fcg::test::tinyMaia3(mean_kind);
    for (auto& t : tensors) {
        if (t.name.find(".smolgen_weight") == std::string::npos) continue;
        t.same_as = -1;
        if (t.name.find("layers.1.") != std::string::npos)
            for (auto& v : t.values) v *= -0.5f;
    }
    CHECK(largestDifference(readNet(fcg::test::maia3Checkpoint(tensors)), tensors) < 1e-4);

    // An OrderedDict, as model.state_dict() writes it, and 16-bit values: the same network.
    tensors = fcg::test::tinyMaia3(mean_kind);
    fcg::test::roundToHalf(tensors);
    const auto plain = readNet(fcg::test::maia3Checkpoint(tensors));
    fcg::test::Maia3File half;
    half.storage      = "HalfStorage";
    half.ordered_dict = true;
    const auto halves = readNet(fcg::test::maia3Checkpoint(tensors, half));
    const chess::Board board("r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3");
    const auto a = plain.evaluate(board, 1500, 1700);
    const auto b = halves.evaluate(board, 1500, 1700);
    REQUIRE(a.moves.size() == b.moves.size());
    for (std::size_t i = 0; i < a.moves.size(); ++i) {
        CHECK(a.moves[i].move == b.moves[i].move);
        CHECK(a.moves[i].share == b.moves[i].share);
    }

    // Its evaluation: every legal move, the most probable first, the shares and the outcome adding up to 1; the same
    // numbers each time, and from several threads at once.
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    REQUIRE(a.moves.size() == legal.size());
    const float total =
        std::accumulate(a.moves.begin(), a.moves.end(), 0.0f, [](float t, const MaiaMove& m) { return t + m.share; });
    CHECK(total == doctest::Approx(1.0).epsilon(1e-5));
    CHECK(a.win + a.draw + a.loss == doctest::Approx(1.0).epsilon(1e-5));
    for (std::size_t i = 1; i < a.moves.size(); ++i) CHECK(a.moves[i - 1].share >= a.moves[i].share);
    const auto start = chess::Board();
    const auto game  = movesOf(start, {"d2d4", "g8f6", "c2c4", "e7e6", "b1c3", "f8b4"});
    const auto once  = plain.evaluate(start, game, 1100, 1900);
    std::vector<MaiaEval> seen(4);
    std::vector<std::thread> threads;
    for (std::size_t i = 0; i < seen.size(); ++i)
        threads.emplace_back([&, i] {
            for (int k = 0; k < 3; ++k) seen[i] = plain.evaluate(start, game, 1100, 1900);
        });
    for (auto& t : threads) t.join();
    for (const auto& s : seen) {
        REQUIRE(s.moves.size() == once.moves.size());
        for (std::size_t i = 0; i < s.moves.size(); ++i) {
            CHECK(s.moves[i].move == once.moves[i].move);
            CHECK(s.moves[i].share == once.moves[i].share);
        }
        CHECK(s.win == once.win);
    }
    // The ratings count: another opponent, other shares.
    CHECK(plain.evaluate(start, game, 1100, 600).moves.front().share != once.moves.front().share);
}

TEST_CASE("maia3: networks computed by hand: uniform shares, a promotion's bias, the outcome, the king's moves") {
    // Every weight zero: every token after the blocks is the final LayerNorm's bias, here (1, 0, ...). "to" is its
    // first value (1) for every square, "from" zero: every move's logit 0, a promotion's that of its piece's bias
    // times sqrt(64): ln 3 for a queen. The outcome: fc_value's bias.
    TinyMaia3 spec;
    spec.zero      = true;
    spec.layers    = 1;
    auto tensors   = fcg::test::tinyMaia3(spec);
    const auto set = [&](const char* name, int64_t row, int64_t column, float v) {
        auto* t = fcg::test::maia3Tensor(tensors, name);
        REQUIRE(t);
        if (t->shape.size() == 1)
            t->values[static_cast<std::size_t>(column)] = v;
        else
            t->at(row, column) = v;
    };
    set("transformer.norm.bias", 0, 0, 1.0f);
    set("proj_sq_to.weight", 0, 0, 1.0f);
    set("promo_bias_proj.weight", 0, 0, static_cast<float>(std::log(3.0) / 8));
    set("fc_value.bias", 0, 0, -1.0f);
    set("fc_value.bias", 0, 2, 1.0f);
    auto net = readNet(fcg::test::maia3Checkpoint(tensors));

    const chess::Board start;
    auto eval = net.evaluate(start, 1500, 1500);
    REQUIRE(eval.moves.size() == 20u);
    for (const auto& m : eval.moves) CHECK(m.share == doctest::Approx(1.0 / 20).epsilon(1e-5));
    const double z = std::exp(-1.0) + 1 + std::exp(1.0);
    CHECK(eval.loss == doctest::Approx(std::exp(-1.0) / z).epsilon(1e-5));
    CHECK(eval.draw == doctest::Approx(1 / z).epsilon(1e-5));
    CHECK(eval.win == doctest::Approx(std::exp(1.0) / z).epsilon(1e-5));
    // A promotion, White's and Black's (mirrored): 5 king moves and 4 promotions, the queen's 3 times the others'.
    for (const auto& [fen, queen] : {std::pair{"4k3/1P6/8/8/8/8/8/4K3 w - - 0 1", "b7b8q"},
                                     std::pair{"4k3/8/8/8/8/8/1p6/4K3 b - - 0 1", "b2b1q"}}) {
        CAPTURE(fen);
        const chess::Board board(fen);
        eval = net.evaluate(board, 1500, 1500);
        REQUIRE(eval.moves.size() == 9u);
        CHECK(chess::uci::moveToUci(eval.best()) == queen);
        CHECK(eval.moves.front().share == doctest::Approx(3.0 / 11).epsilon(1e-5));
        for (std::size_t i = 1; i < eval.moves.size(); ++i)
            CHECK(eval.moves[i].share == doctest::Approx(1.0 / 11).epsilon(1e-5));
    }

    // The side to move's king, in the current position (its 6th value), projected to the first value of its token:
    // after the block's two RMSNorms and the final LayerNorm, that token is (k, c, c, ...) + (0, 1, 0, ...), every
    // other token (0, 1, 0, ...). "from" takes the first value, "to" the second: a move from the king's square has
    // the logit k / sqrt(64), every other move 0. White's king, and Black's (mirrored), castling among its moves.
    spec.zero = true;
    tensors   = fcg::test::tinyMaia3(spec);
    set("token_projection.weight", 0, 7 * 12 + 5, 1.0f);
    set("transformer.norm.bias", 0, 1, 1.0f);
    set("proj_sq_from.weight", 0, 0, 1.0f);
    set("proj_sq_to.weight", 0, 1, 1.0f);
    net = readNet(fcg::test::maia3Checkpoint(tensors));
    // k by hand: the king's token (1, 0, ...) through RMSNorm twice, then LayerNorm.
    const double eps  = FLT_EPSILON;
    double v          = 1 / std::sqrt(1.0 / 64 + eps);
    v                 = v / std::sqrt(v * v / 64 + eps);
    const double mean = v / 64, var = (v - mean) * (v - mean) / 64 + 63 * mean * mean / 64;
    const double k    = (v - mean) / std::sqrt(var + 1e-5);
    const double king = std::exp(k / 8);
    for (const char* fen : {"4k3/8/8/8/8/8/8/R3K3 w Q - 0 1", "r3k3/8/8/8/8/8/8/4K3 b q - 0 1"}) {
        CAPTURE(fen);
        const chess::Board board(fen);
        eval            = net.evaluate(board, 1500, 1500);
        const auto from = board.pieces(chess::PieceType::KING, board.sideToMove()).lsb();
        int kings = 0, others = 0;
        for (const auto& m : eval.moves) (m.move.from().index() == static_cast<int>(from) ? kings : others) += 1;
        CHECK(kings == 6);  // five steps and castling
        CHECK(others == 10);
        for (const auto& m : eval.moves) {
            CAPTURE(chess::uci::moveToUci(m.move));
            const bool is_king = m.move.from().index() == static_cast<int>(from);
            CHECK(m.share == doctest::Approx((is_king ? king : 1.0) / (kings * king + others)).epsilon(1e-5));
        }
    }
}

TEST_CASE("maia3: a damaged file, or a file of another kind, refused with the reason") {
    const auto refused = [](const std::string& bytes, const char* why) {
        std::string error;
        const auto net = Maia3Net::read(bytes, error);
        CHECK_FALSE(net);
        CAPTURE(std::string(why));
        CAPTURE(error);
        CHECK(error.find(why) != std::string::npos);
    };
    const TinyMaia3 spec;
    const auto whole = fcg::test::maia3Checkpoint(fcg::test::tinyMaia3(spec));
    std::string error;
    REQUIRE_MESSAGE(Maia3Net::read(whole, error), error);

    // Tensors missing, of another shape, of another kind.
    auto tensors = fcg::test::tinyMaia3(spec);
    tensors.erase(std::find_if(tensors.begin(), tensors.end(),
                               [](const Maia3Tensor& t) { return t.name == "transformer.layers.1.linear2.bias"; }));
    refused(fcg::test::maia3Checkpoint(tensors), "a tensor is missing (transformer.layers.1.linear2.bias)");
    tensors   = fcg::test::tinyMaia3(spec);
    auto* to  = fcg::test::maia3Tensor(tensors, "proj_sq_to.weight");
    to->shape = {64, 63};
    to->values.resize(64 * 63);
    refused(fcg::test::maia3Checkpoint(tensors), "proj_sq_to.weight is 64 x 63 where 64 x 64 was expected");
    tensors       = fcg::test::tinyMaia3(spec);
    auto* tokens  = fcg::test::maia3Tensor(tensors, "token_projection.weight");
    tokens->shape = {64, 96 + 2 * spec.rating + 3};  // the clocks too, as a network with a thinking time has them
    tokens->values.resize(static_cast<std::size_t>(tokens->count()));
    refused(fcg::test::maia3Checkpoint(tensors), "the clocks");
    tensors                                                     = fcg::test::tinyMaia3(spec);
    fcg::test::maia3Tensor(tensors, "fc_value.bias")->values[1] = std::nanf("");
    refused(fcg::test::maia3Checkpoint(tensors), "not a number");

    // The file's format: another storage, a Python name of another kind, big-endian values.
    fcg::test::Maia3File file;
    file.storage = "DoubleStorage";
    refused(fcg::test::maia3Checkpoint(fcg::test::tinyMaia3(spec), file), "not 32- or 16-bit floats");
    file         = {};
    file.rebuild = "os\nsystem\n";
    refused(fcg::test::maia3Checkpoint(fcg::test::tinyMaia3(spec), file),
            "a Python object this does not read (os.system)");
    file           = {};
    file.byteorder = "big";
    refused(fcg::test::maia3Checkpoint(fcg::test::tinyMaia3(spec), file), "big-endian");

    // Damaged: cut short, a byte changed, the directory's entry compressed.
    refused(whole.substr(0, whole.size() / 2), "not a zip archive");
    refused(whole.substr(0, whole.size() - 30), "not a zip archive");
    auto changed = whole;
    changed[whole.find("tiny/data/0") + 1000] ^= 0x10;  // in the template matrix's values (64 KB)
    refused(changed, "wrong checksum");
    changed                                  = whole;
    changed[changed.find("PK\x01\x02") + 10] = 8;  // deflated, says the directory
    refused(changed, "compressed");

    // Files of other kinds: a zip of games, words, nothing; a pickle that is not a dictionary of tensors.
    refused(fcg::test::readFile(fcg::test::sourcePath() / "study" / "tests" / "data" / "stored.zip"), "no data.pkl");
    refused("not a network at all, but long enough to look for a zip directory in", "not a zip archive");
    refused("", "too short");
    const auto pickled = [](const std::string& pickle) {
        fcg::test::maia3_detail::Zip zip;
        zip.add("x/data.pkl", pickle);
        return zip.finish();
    };
    refused(pickled(std::string("\x80\x02K\x05.", 5)), "not a dictionary of tensors");
    const std::string head("\x80\x02}q\x00(", 6);  // PROTO 2, EMPTY_DICT, BINPUT 0, MARK
    refused(pickled(head + "Z"), "code 0x5a");
    refused(pickled(head + std::string("X\x04\x00\x00\x00", 5) + "ab"), "cut short");
    refused(pickled(std::string("\x80\x02]q\x00h\x00", 7) + "a."), "not a dictionary of tensors");  // a list in itself
    refused(pickled("\x80\x02)" + std::string(100000, '\x85') + "."), "not a dictionary of tensors");  // deep

    // The files that cannot be read, or are too large: the 79M's 316 MB, here a file of zeros as long.
    CHECK_FALSE(Maia3Net::load("no such file.pt", error));
    CHECK(error.find("cannot open") != std::string::npos);
    const fcg::test::ScratchDir dir("maia3");
    const auto large = dir / "maia3-79m.pt";
    std::ofstream(large, std::ios::binary) << "PK";
    fs::resize_file(large, MAIA3_MAX_FILE_BYTES + 1);
    CHECK_FALSE(Maia3Net::load(large, error));
    CHECK(error.find("larger than the largest Maia-3 network RookStudio runs") != std::string::npos);
    const auto file_ok = dir / "tiny.pt";
    std::ofstream(file_ok, std::ios::binary) << whole;
    CHECK(Maia3Net::load(file_ok, error));
}

TEST_CASE(
    "maia3: the published 5M and 23M, when FCG_MAIA3_WEIGHTS names their folder: the authors' package's numbers") {
    const char* dir = std::getenv("FCG_MAIA3_WEIGHTS");
    if (!dir || !*dir) {
        MESSAGE("FCG_MAIA3_WEIGHTS names no folder of Maia-3 networks: skipped");
        return;
    }
    // A share or an outcome from the package's within this; the first move the same, but where the package's first
    // two are as close.
    constexpr double TOLERANCE = 1e-4;
    double largest             = 0;
    int compared               = 0;
    for (const auto& [model, about] : golden()["models"].items()) {
        CAPTURE(model);
        std::string error;
        const auto net = Maia3Net::load(fs::path(dir) / about["file"].get<std::string>(), error);
        REQUIRE_MESSAGE(net, error);
        CHECK(net->size() == (model == "5m" ? "5M" : "23M"));
        for (const auto& p : golden()["positions"]) {
            CAPTURE(p["name"].get<std::string>());
            const auto start = startOf(p["start"].get<std::string>());
            const auto eval  = net->evaluate(start, movesOf(start, p["moves"].get<std::vector<std::string>>()),
                                             p["self"].get<int>(), p["opponent"].get<int>());
            const auto& want = p[model];
            CHECK(eval.moves.size() == want["legal"].get<std::size_t>());
            const auto& top  = want["top"];
            const auto first = chess::uci::moveToUci(eval.best());
            const bool close = top.size() > 1 && top[0][1].get<double>() - top[1][1].get<double>() < TOLERANCE;
            CHECK((first == top[0][0].get<std::string>() || (close && first == top[1][0].get<std::string>())));
            for (const auto& entry : top) {
                const auto uci = entry[0].get<std::string>();
                const auto it  = std::find_if(eval.moves.begin(), eval.moves.end(),
                                              [&](const MaiaMove& m) { return chess::uci::moveToUci(m.move) == uci; });
                REQUIRE_MESSAGE(it != eval.moves.end(), uci);
                const double diff = std::abs(it->share - entry[1].get<double>());
                largest           = std::max(largest, diff);
                CHECK_MESSAGE(diff <= TOLERANCE, uci);
            }
            const std::array<double, 3> outcome{eval.loss, eval.draw, eval.win};
            for (std::size_t i = 0; i < 3; ++i) {
                const double diff = std::abs(outcome[i] - want["outcome"][i].get<double>());
                largest           = std::max(largest, diff);
                CHECK(diff <= TOLERANCE);
            }
            ++compared;
        }
    }
    MESSAGE(compared << " positions; the largest difference of a share or an outcome: " << largest);
}

TEST_CASE("maia3: the 5M's first choices against players' moves, when FCG_MAIA3_ACCURACY names the study's positions") {
    const char* positions = std::getenv("FCG_MAIA3_ACCURACY");
    const char* dir       = std::getenv("FCG_MAIA3_WEIGHTS");
    if (!positions || !*positions || !dir || !*dir) {
        MESSAGE("FCG_MAIA3_ACCURACY and FCG_MAIA3_WEIGHTS name no positions and networks: skipped");
        return;
    }
    std::string error;
    const auto net = Maia3Net::load(fs::path(dir) / "maia3-5m.pt", error);
    REQUIRE_MESSAGE(net, error);
    // A line: the rating, White's, Black's, the game, the moves before (UCI), the move played.
    struct Line {
        int rating = 0;
        std::vector<std::string> moves;
        std::string played;
    };
    std::vector<Line> lines;
    std::ifstream in(positions);
    REQUIRE_MESSAGE(in, positions);
    for (std::string text; std::getline(in, text);) {
        std::istringstream fields(text);
        std::string rating, white, black, game, moves, played;
        std::getline(fields, rating, '\t');
        std::getline(fields, white, '\t');
        std::getline(fields, black, '\t');
        std::getline(fields, game, '\t');
        std::getline(fields, moves, '\t');
        std::getline(fields, played, '\t');
        Line line{std::stoi(rating), {}, played};
        std::istringstream words(moves);
        for (std::string w; words >> w;) line.moves.push_back(w);
        lines.push_back(std::move(line));
    }
    // The authors' package on the same positions (the study of #252: the 5M, both ratings the line's, the history):
    // its first choices that were the move played, and the positions, by rating.
    const std::map<std::size_t, std::map<int, std::pair<int, int>>> package = {
        {24000,  // Lichess, November 2026
         {{800, {1986, 4000}},
          {1100, {2104, 4000}},
          {1500, {2167, 4000}},
          {1900, {2224, 4000}},
          {2200, {2257, 4000}},
          {2500, {2223, 4000}}}},
        {12531,  // Lichess, January 2013
         {{1100, {1633, 3412}}, {1500, {2250, 4000}}, {1900, {2269, 4000}}, {2200, {671, 1119}}}},
    };
    const auto expected = package.find(lines.size());
    REQUIRE_MESSAGE(expected != package.end(), positions, " is not one of the study's files");

    std::vector<char> hit(lines.size());
    std::atomic<std::size_t> next{0};
    std::vector<std::thread> threads;
    const unsigned count = std::clamp(std::thread::hardware_concurrency(), 1u, 8u);
    for (unsigned k = 0; k < count; ++k)
        threads.emplace_back([&] {
            for (std::size_t i; (i = next++) < lines.size();) {
                const chess::Board start;
                std::vector<chess::Move> moves;
                chess::Board board = start;
                for (const auto& u : lines[i].moves) {
                    moves.push_back(chess::uci::uciToMove(board, u));
                    board.makeMove<true>(moves.back());
                }
                const auto eval = net->evaluate(start, moves, lines[i].rating, lines[i].rating);
                hit[i]          = chess::uci::moveToUci(eval.best()) == lines[i].played;
            }
        });
    for (auto& t : threads) t.join();
    std::map<int, std::pair<int, int>> ours;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        ours[lines[i].rating].first += hit[i];
        ours[lines[i].rating].second += 1;
    }
    CHECK(ours.size() == expected->second.size());
    for (const auto& [rating, theirs] : expected->second) {
        CAPTURE(rating);
        const auto [hits, total] = ours[rating];
        REQUIRE(total == theirs.second);
        MESSAGE(rating << ": " << 100.0 * hits / total << " % (the package: " << 100.0 * theirs.first / total << " %)");
        // Within 0.25 point: a few near ties may fall the other way.
        CHECK(std::abs(hits - theirs.first) <= total / 400);
    }
}
