#pragma once

// A human-like opponent (#129): the Maia networks, read and computed here, on the processor, without Lc0.
//
// The Maia 1 networks (CSSLab, GPL-3.0, release v1.0 of github.com/CSSLab/maia-chess, maia-1100.pb.gz to
// maia-1900.pb.gz) are weight files of Lc0, the Leela Chess Zero engine. Each one learnt the moves of the Lichess
// players of a rating band; one evaluation of a position gives, for every legal move, the share of those players who
// would play it, and the game's outcome from the side to move's view (win, draw, loss). Lc0 searching a single node
// plays the most probable one; RookStudio's players draw it among them instead (#252, maiaDrawIndex()).
//
// The format, as this code reads it. The description was read in Lc0's public sources (github.com/LeelaChessZero:
// the protobuf schema proto/net.proto of lczero-common; src/neural/encoder.cc, network_legacy.cc,
// backends/blas/se_unit.cc and tables/policy_map.h of lc0, whose policy order is described below, never copied), and
// every fact below was checked on the nine published files. No line of Lc0 (GPL-3.0) is in this code.
//
// - A file is a gzip'd protobuf message Net: magic (field 1, fixed32 0x1c0), min_version (3), format (4),
//   training_params (5), weights (10). Format: weights_encoding (1: LINEAR16), network_format (2) with input (1),
//   output (2), network (3), policy (4), value (5). A Maia file says input 1 (the classical 112 planes), output 2 (win,
//   draw, loss), network 4 (residual blocks with squeeze-excitation, heads described by the format), policy 2 (a
//   convolution) and value 2 (win, draw, loss); any other network is refused.
// - Weights: input (1, a ConvBlock), residual (2, repeated: conv1 1, conv2 2, se 3), policy (3), value (6), ip1_val_w
// (7),
//   ip1_val_b (8), ip2_val_w (9), ip2_val_b (10), policy1 (11). A ConvBlock: weights 1, biases 2, bn_means 3,
//   bn_stddivs 4 (a variance), bn_gammas 5, bn_betas 6; a missing bias counts 0, gamma 1, beta 0. An SE unit: w1 1, b1
//   2, w2 3, b2 4. A Layer: min_val 1, max_val 2, params 3 (16-bit little-endian values u, each min + (max - min) * u /
//   65535), encoding 4.
// - The sizes follow from the layers: Maia's are 6 residual blocks of 64 filters, squeeze-excitation to 8 values, a
//   value head of 32 channels then 128 values. A convolution's weights are [output][input][row][column] over 3 x 3 (the
//   value head's over 1 x 1), a fully connected layer's [output][input]. Batch norm is folded at the start: scale gamma
//   / sqrt(variance + 1e-5).
// - The body: the input convolution, ReLU; each block conv1, ReLU, conv2, then the squeeze-excitation (the channels'
//   means, w1, ReLU, w2: its first half through a sigmoid scales the channel, its second half is added), the block's
//   input added, ReLU. The policy: policy1 (3 x 3, ReLU), then policy (3 x 3 to 80 channels, its biases), of which 73
//   are moves: channel c of square s is a move from s (c < 56: a queen's line, 8 directions N, NE, E, SE, S, SW, W, NW,
//   7 distances each; c < 64: a knight's jump, (1, 2), (2, 1), (2, -1), (1, -2), (-1, -2), (-2, -1), (-2, 1), (-1, 2);
//   c < 73: a promotion to a rook, a bishop or a queen, to the file on the left, ahead, or on the right, in that order
//   of the files, each piece inside). The value: 1 x 1 convolution, ReLU, ip1 and ReLU, ip2, softmax (win, draw,
//   loss).
// - The policy's 1858 moves: for each square from a1 (0) to h8 (63), the squares a queen or a knight reaches from it,
//   in the order of their index (1792 moves); then for each pawn on the seventh rank from a7 to h7, its promotions to
//   the files on its left, ahead and on its right, each to a queen, a rook and a bishop (66). A knight's promotion is
//   the plain move. Castling is the king's move to its rook's square (e1h1, e1a1): measured on Lichess games, the
//   king's two squares (e1g1) never matched a castling played, its rook's square 18 times in 22.
// - The input: 8 positions, the current one and the 7 before it, 13 planes each (the side to move's pawns, knights,
//   bishops, rooks, queens, king; the other side's; a plane of ones when the position occurred before), then: the side
//   to move may castle queenside, kingside, the other side queenside, kingside; Black to move; the 50-move count (the
//   plies, as is); zeros; ones. Every plane is seen from the side to move: with Black to move, the board is mirrored
//   (rank r becomes 9 - r) and Black's pieces are "ours"; the moves too. Before the game's first position the planes
//   are zeros when it is the starting position, else that position repeated (a pawn that has just moved two squares, as
//   the en passant square says, put back).
//
// The policy's share is the softmax at temperature 1, the networks' own.

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>

namespace fcg::study {

inline constexpr int MAIA_MOVES  = 1858;  // the policy's moves
inline constexpr int MAIA_PLANES = 112;   // the input planes

// A move's index in the policy, from the side to move's view.
[[nodiscard]] int maiaMoveIndex(const chess::Board& board, chess::Move move);
// The move an index names, from the side to move's view, White's way: "e2e4", "a7a8q", "a7a8" for a knight's
// promotion; empty for an index out of the policy.
[[nodiscard]] std::string maiaIndexMove(int index);

// The input planes of the position `moves` lead to from `start`: 112 planes of 64 squares, a1 first, as the network
// reads them.
[[nodiscard]] std::vector<float> maiaInput(const chess::Board& start, std::span<const chess::Move> moves);

// A legal move and the share of the band's players who would play it.
struct MaiaMove {
    chess::Move move;
    float share = 0.0f;
};

// What the network says of a position.
struct MaiaEval {
    std::vector<MaiaMove> moves;  // every legal move, the most played first; their shares add up to 1
    // The game's outcome from the side to move's view: win, draw and loss add up to 1.
    float win = 0.0f, draw = 0.0f, loss = 0.0f;

    // The most probable move (the first of a tie, in move-generation order); none without a legal move.
    [[nodiscard]] chess::Move best() const noexcept { return moves.empty() ? chess::Move() : moves.front().move; }
    // The move drawn as players of its rating play (#252), maiaDrawIndex() below of the shares; none without a legal
    // move.
    [[nodiscard]] chess::Move drawn(double temperature, double uniform) const;
    // The share of a move; 0 for a move not among them.
    [[nodiscard]] float shareOf(chess::Move move) const noexcept;
};

// A move drawn among the legal moves with their shares, as a player of the rating draws it rather than always the most
// probable (#252, as Maia-3's authors' engine plays by default): `shares` a distribution over the legal moves, the most
// probable first (MaiaEval's), each raised to 1 / `temperature` (the share itself at 1, the most probable at 0 or
// below) and renormalised; `uniform` in [0, 1) falls in their running sum, walked in that order. A uniform past the
// sum (rounding, shares that add up to slightly less than 1) takes the last move with a share. The index drawn; -1
// without a move.
[[nodiscard]] int maiaDrawIndex(std::span<const float> shares, double temperature, double uniform);
// A uniform number in [0, 1) from a game's generator: its output's 53 high bits times 2^-53. Not
// std::uniform_real_distribution, whose numbers differ from one standard library to the other: the same seed draws the
// same moves on Linux, Windows and macOS.
[[nodiscard]] double maiaUniform(std::mt19937_64& generator);

class MaiaNet {
   public:
    // A network from its file, gzip'd as published or not: none, with the reason in `error`, when the file cannot be
    // read or is not a network of the format above.
    [[nodiscard]] static std::optional<MaiaNet> load(const std::filesystem::path& file, std::string& error);
    // The same from the file's bytes.
    [[nodiscard]] static std::optional<MaiaNet> read(std::string_view bytes, std::string& error);

    [[nodiscard]] int blocks() const noexcept { return static_cast<int>(blocks_.size()); }
    [[nodiscard]] int filters() const noexcept { return filters_; }

    // The position `moves` lead to from `start` (its history as the network learnt it), evaluated once: on the calling
    // thread, alone; from several threads at once too (nothing is shared but the weights).
    [[nodiscard]] MaiaEval evaluate(const chess::Board& start, std::span<const chess::Move> moves) const;
    // A position without its history (the position alone, as when a game starts from it).
    [[nodiscard]] MaiaEval evaluate(const chess::Board& position) const;

    // A convolution's weights and biases, batch norm folded in.
    struct Conv {
        int in = 0, out = 0, size = 3;  // size: 3 (3 x 3) or 1 (1 x 1)
        std::vector<float> weights;     // [out][in][size * size]
        std::vector<float> biases;      // [out]
    };
    struct Block {
        Conv conv1, conv2;
        int se = 0;  // the squeeze-excitation's width; 0 without one
        std::vector<float> w1, b1, w2, b2;
    };

   private:
    int filters_ = 0;
    Conv input_;
    std::vector<Block> blocks_;
    Conv policy1_, policy_, value_;
    int value_hidden_ = 0;
    std::vector<float> ip1_w_, ip1_b_, ip2_w_, ip2_b_;
};

}  // namespace fcg::study
