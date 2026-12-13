#pragma once

// A human-like opponent at any rating (#252): the Maia-3 networks, read and computed here, on the processor.
//
// Maia-3 (CSSLab, University of Toronto, 2026; "Chessformer", arXiv 2605.19091) is a family of transformers that learnt
// the moves of Lichess blitz players of January 2023 to July 2025, given the position, the 7 before it and the two
// players' ratings. Its code and its weights are AGPL-3.0: the weights are downloaded when the user asks, from the
// authors' own repository (UofTCSSLab on Hugging Face), as published, and never shipped nor kept among our files. This
// code was written from the paper's description of the model and from the shapes of the tensors in the published
// files; the constants the paper leaves out (the norms' epsilons, the rating embedding's direction, the promotions'
// scale) were read from the model as the authors' package prints and computes it. No line of their code is here.
//
// The file, as this code reads it: a PyTorch checkpoint ("maia3-5m.pt"), a zip archive whose entries are stored, not
// compressed: "<name>/data.pkl", the pickled dictionary of the tensors, and "<name>/data/<key>", the tensors' values,
// little-endian 32-bit floats (16-bit ones are read too). The pickle is read as far as a dictionary of tensors needs
// (dictionaries, tuples, strings, numbers, and three of PyTorch's names: torch._utils._rebuild_tensor_v2, a storage
// type, collections.OrderedDict); nothing else, and nothing is ever run.
//
// The model, every fact checked on the published 5M and 23M (widths 256 and 512, 8 and 16 heads):
// - 64 tokens, the squares a1 to h8 from the side to move's view. A token's input: 8 positions (the current one last,
//   the oldest first), 12 values each (the side to move's pawn, knight, bishop, rook, queen and king on the square,
//   then the other side's), each position seen from its own side to move (with Black to move, the board mirrored,
//   rank r becoming 9 - r, and Black's men "ours"); then the side to move's rating and its opponent's, 128 values
//   each: w * low + (1 - w) * high, w = rating / 5000, the rating held to 0..5000 (the networks learnt 600 to 2600).
//   Before the game's first position, that position repeated. No castling rights, en passant square or move count.
// - A linear projection of the 352 values to the width; 8 blocks, each: attention (q, k and v without biases, heads
//   of 32, scaled by 1/sqrt(32)) whose logits get a bias per head, the "geometric attention bias" (GAB) made from the
//   block's input: the tokens compressed (their mean; or a linear projection to a few values a square, the 64 squares
//   one after the other), a linear projection, GELU, LayerNorm, a linear projection to heads x templates, GELU,
//   LayerNorm over all of it, then each head's templates' weights times the templates (4096 x templates: a 64 x 64
//   bias, the query's square first); the attention's output projection (no bias); the input added and RMSNorm (no
//   bias, epsilon float's); an MLP (twice the width, GELU, the exact one, with erf) added and RMSNorm again. Then
//   LayerNorm (epsilon 1e-5, as every LayerNorm).
// - The moves: 4352 logits. The first 4096: "from" and "to" projections of the tokens (no biases), from . to /
//   sqrt(width), index from * 64 + to; castling is the king's move of two squares (e1g1), en passant the pawn's
//   diagonal. Then 256 promotions, index 4096 + (the 7th rank's file * 8 + the 8th rank's file) * 4 + the piece
//   (queen, rook, bishop, knight): the from-to logit plus sqrt(width) times a projection (no bias) of the 8th rank
//   square's "to" vector, 4 values a square. Black's moves mirrored. Masked to the legal moves, a softmax: the share of
//   the players of that rating who would play each.
// - The outcome: the tokens' mean, LayerNorm, a linear projection and ReLU, a linear projection to 3 logits: loss,
//   draw and win, from the side to move's view, through a softmax.
// - A "ponder" head is in every file; the published networks were trained without it: it is not read.
//
// The computation is plain C++ that the compiler vectorises, each sum taken in one fixed order (the vectors span
// outputs, never the terms of a sum; exp and erf are ours, not the system's), compiled without fused multiply-adds: the
// same numbers on every processor, so the same move.

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>

#include "maia.hpp"

namespace fcg::study {

inline constexpr int MAIA3_MOVES      = 4352;  // the moves' logits: 64 x 64 from-to, then 256 promotions
inline constexpr int MAIA3_POSITIONS  = 8;     // the positions a token reads: the current one and the 7 before it
inline constexpr int MAIA3_INPUTS     = 96;    // a token's values for the positions: 8 x 12
inline constexpr int MAIA3_RATING_MAX = 5000;  // a rating is held to 0..5000
// The ratings the networks learnt from evenly (Lichess blitz, 2023-2025): below and above, fewer games.
inline constexpr int MAIA3_TRAINED_LOW  = 600;
inline constexpr int MAIA3_TRAINED_HIGH = 2600;
// The largest file read: the 23M is 91.8 MB, the 5M 21.0 MB; the 79M (315.6 MB) is not offered, and refused.
inline constexpr std::uintmax_t MAIA3_MAX_FILE_BYTES = std::uintmax_t{128} << 20;

// A move's index among the logits, from the side to move's view (-1 for none).
[[nodiscard]] int maia3MoveIndex(const chess::Board& board, chess::Move move);
// The move an index names, from the side to move's view, White's way: "e2e4", "e1g1" (castling), "a7a8n"; empty for
// an index out of the logits.
[[nodiscard]] std::string maia3IndexMove(int index);

// The tokens' values for the positions of the game that `moves` lead to from `start`: 64 tokens of 96 values, a1 of
// the side to move's view first, as the network reads them (the ratings' values are not among them).
[[nodiscard]] std::vector<float> maia3Input(const chess::Board& start, std::span<const chess::Move> moves);

class Maia3Net {
   public:
    // A network from its file as published: none, with the reason in `error`, when the file cannot be read, is
    // larger than MAIA3_MAX_FILE_BYTES, or is not a network of the model above.
    [[nodiscard]] static std::optional<Maia3Net> load(const std::filesystem::path& file, std::string& error);
    // The same from the file's bytes.
    [[nodiscard]] static std::optional<Maia3Net> read(std::string_view bytes, std::string& error);

    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int layers() const noexcept { return static_cast<int>(layers_.size()); }
    [[nodiscard]] int heads() const noexcept { return heads_; }
    [[nodiscard]] int64_t parameters() const noexcept { return parameters_; }
    // Its parameters in millions, as the published files are named: "5M", "23M".
    [[nodiscard]] std::string size() const;

    // The position `moves` lead to from `start` (its history as the network learnt it), the side to move rated
    // `self_rating` and its opponent `opponent_rating`, evaluated once: every legal move with its share, and the
    // outcome. On the calling thread, alone; from several threads at once too (nothing is shared but the weights).
    [[nodiscard]] MaiaEval evaluate(const chess::Board& start, std::span<const chess::Move> moves, int self_rating,
                                    int opponent_rating) const;
    // A position without its history (the position alone, as when a game starts from it).
    [[nodiscard]] MaiaEval evaluate(const chess::Board& position, int self_rating, int opponent_rating) const;

    // What the network gives: the logits of its 4352 moves (unmasked) and of loss, draw and win.
    struct Output {
        std::vector<float> moves;
        std::array<float, 3> outcome{};
    };
    // The network on maia3Input()'s values.
    [[nodiscard]] Output compute(std::span<const float> input, int self_rating, int opponent_rating) const;

    // A linear projection: out = in . W^T (+ bias), W kept in blocks of 8 outputs ([block][in][8], the last block
    // padded with zeros) so that the product reads it in order.
    struct Dense {
        int in = 0, out = 0;
        std::vector<float> packed;
        std::vector<float> bias;  // empty: none
    };
    struct Layer {
        Dense qkv, attn_out;
        int per_square = 0;  // the GAB's values a square; 0: the tokens' mean
        Dense gab_compress, gab_hidden, gab_heads;
        std::vector<float> gab_ln1_w, gab_ln1_b, gab_ln2_w, gab_ln2_b;
        int templates = 0;  // which of the networks' template matrices
        Dense mlp_up, mlp_down;
        std::vector<float> norm1, norm2;
    };

   private:
    int width_ = 0, heads_ = 0, templates_size_ = 0;
    int64_t parameters_ = 0;
    std::vector<float> rating_low_, rating_high_;
    Dense projection_;
    std::vector<Layer> layers_;
    std::vector<Dense> templates_;  // each 4096 outputs of templates_size_ inputs; one for all blocks as published
    std::vector<float> final_w_, final_b_;
    Dense from_, to_, promotion_;
    std::vector<float> value_ln_w_, value_ln_b_;
    Dense value_hidden_, value_;
};

}  // namespace fcg::study
