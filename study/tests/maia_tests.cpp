// The Maia networks read and computed by RookStudio (#129, study/maia.hpp): the policy's moves and their indexes, the
// input planes of positions (the side to move's view, castling, the 50-move count, the history and the repetitions),
// a network of the format written by the test (random weights, a size of its own) read, plain and gzip'd, one of
// another format refused, and its evaluation: the policy over the legal moves, the value, a deterministic choice; a
// move drawn with the shares at a temperature (#252), from a uniform number the same on every system.
// A published network is tried when FCG_MAIA_NETWORK names one (a test of its own, skipped otherwise).

#include <doctest/doctest.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <numeric>
#include <random>
#include <set>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/maia.hpp>

#include "maia_net.hpp"

using namespace fcg::study;
using fcg::test::TinyNet;

namespace {

// The plane `plane`'s value at a square ("e2").
float at(const std::vector<float>& planes, int plane, const char* square) {
    const int sq = (square[1] - '1') * 8 + (square[0] - 'a');
    return planes[static_cast<std::size_t>(plane * 64 + sq)];
}

// The squares where a plane is set, a1 first.
std::string squares(const std::vector<float>& planes, int plane) {
    std::string out;
    for (int sq = 0; sq < 64; ++sq)
        if (planes[static_cast<std::size_t>(plane * 64 + sq)] != 0.0f) {
            if (!out.empty()) out += ' ';
            out += static_cast<char>('a' + sq % 8);
            out += static_cast<char>('1' + sq / 8);
        }
    return out;
}

bool planeIs(const std::vector<float>& planes, int plane, float value) {
    for (int sq = 0; sq < 64; ++sq)
        if (planes[static_cast<std::size_t>(plane * 64 + sq)] != value) return false;
    return true;
}

std::vector<chess::Move> movesOf(chess::Board board, std::initializer_list<const char*> ucis) {
    std::vector<chess::Move> out;
    for (const char* u : ucis) {
        const auto m = chess::uci::uciToMove(board, u);
        out.push_back(m);
        board.makeMove<true>(m);
    }
    return out;
}

// A move's UCI from its side's view, White's way: Black's mirrored (e7e5 is e2e4), castling the king to its rook.
std::string ownView(const chess::Board& board, chess::Move m) {
    auto uci = chess::uci::moveToUci(m, m.typeOf() == chess::Move::CASTLING);
    if (board.sideToMove() == chess::Color::BLACK) {
        uci[1] = static_cast<char>('1' + '8' - uci[1]);
        uci[3] = static_cast<char>('1' + '8' - uci[3]);
    }
    if (uci.size() == 5 && uci[4] == 'n') uci.pop_back();  // a knight's promotion is the plain move
    return uci;
}

}  // namespace

TEST_CASE("maia: the policy's 1858 moves, each a distinct index and back; castling, promotions, Black mirrored") {
    std::set<std::string> names;
    int promotions = 0;
    for (int i = 0; i < MAIA_MOVES; ++i) {
        const auto name = maiaIndexMove(i);
        REQUIRE((name.size() == 4 || name.size() == 5));
        names.insert(name);
        promotions += name.size() == 5;
    }
    CHECK(names.size() == 1858);
    CHECK(promotions == 66);
    CHECK(maiaIndexMove(0) == "a1b1");
    CHECK(maiaIndexMove(7) == "a1a2");
    CHECK(maiaIndexMove(1792) == "a7a8q");
    CHECK(maiaIndexMove(1795) == "a7b8q");
    CHECK(maiaIndexMove(1857) == "h7h8b");
    CHECK(maiaIndexMove(-1).empty());
    CHECK(maiaIndexMove(1858).empty());

    // Every legal move of positions of all kinds (castling on both sides and both colours, en passant, promotions to
    // each piece, captures among them): a distinct index, which names the move from its side's view.
    const char* fens[] = {
        "r3k2r/pppq1ppp/2npbn2/2b1p3/2B1P3/2NPBN2/PPPQ1PPP/R3K2R w KQkq - 4 8",
        "r3k2r/pppq1ppp/2npbn2/2b1p3/2B1P3/2NPBN2/PPPQ1PPP/R3K2R b KQkq - 4 8",
        "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3",
        "rnbqkbnr/pppp1ppp/8/8/3Pp3/5N2/PPP1PPPP/RNBQKB1R b KQkq d3 0 3",
        "1r2k3/P1P5/8/8/8/8/1p1p4/R3K2R w KQ - 0 1",
        "1r2k3/P1P5/8/8/8/8/1p1p4/R3K2R b KQ - 0 1",
        "8/8/3k4/8/8/4K3/8/8 w - - 0 1",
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
            const int index = maiaMoveIndex(board, m);
            CAPTURE(chess::uci::moveToUci(m));
            REQUIRE(index >= 0);
            REQUIRE(index < MAIA_MOVES);
            CHECK(seen.insert(index).second);
            CHECK(maiaIndexMove(index) == ownView(board, m));
        }
    }

    // Castling is the king's move to its rook's square; Black's e7e5 is White's e2e4.
    const chess::Board castle("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    const auto short_castle = chess::uci::uciToMove(castle, "e1g1");
    REQUIRE(short_castle.typeOf() == chess::Move::CASTLING);
    CHECK(maiaIndexMove(maiaMoveIndex(castle, short_castle)) == "e1h1");
    const chess::Board black(std::string("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1"));
    CHECK(maiaIndexMove(maiaMoveIndex(black, chess::uci::uciToMove(black, "e7e5"))) == "e2e4");
    const chess::Board black_castle("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1");
    CHECK(maiaIndexMove(maiaMoveIndex(black_castle, chess::uci::uciToMove(black_castle, "e8c8"))) == "e1a1");
}

TEST_CASE("maia: the input planes, from the side to move's view, with castling, the 50-move count and the history") {
    const chess::Board start;
    // The start: White's pawns, Black's, no history before it, every castling right, White to move.
    auto p = maiaInput(start, {});
    REQUIRE(p.size() == 112u * 64u);
    CHECK(squares(p, 0) == "a2 b2 c2 d2 e2 f2 g2 h2");
    CHECK(squares(p, 5) == "e1");
    CHECK(squares(p, 6) == "a7 b7 c7 d7 e7 f7 g7 h7");
    CHECK(squares(p, 11) == "e8");
    CHECK(squares(p, 4) == "d1");
    for (int plane = 13; plane < 104; ++plane) CHECK(planeIs(p, plane, 0.0f));  // nothing before the start
    for (int plane = 104; plane < 108; ++plane) CHECK(planeIs(p, plane, 1.0f));
    CHECK(planeIs(p, 108, 0.0f));
    CHECK(planeIs(p, 109, 0.0f));
    CHECK(planeIs(p, 110, 0.0f));
    CHECK(planeIs(p, 111, 1.0f));

    // After 1.e4, Black to move: the board mirrored, Black's men "ours", the start as the position before.
    p = maiaInput(start, movesOf(start, {"e2e4"}));
    CHECK(squares(p, 0) == "a2 b2 c2 d2 e2 f2 g2 h2");  // Black's pawns, mirrored
    CHECK(squares(p, 5) == "e1");                       // Black's king on e8, mirrored
    CHECK(squares(p, 6) == "e5 a7 b7 c7 d7 f7 g7 h7");  // White's, e4 mirrored to e5
    CHECK(squares(p, 13 + 6) == "a7 b7 c7 d7 e7 f7 g7 h7");
    CHECK(squares(p, 13 + 0) == "a2 b2 c2 d2 e2 f2 g2 h2");
    for (int plane = 26; plane < 104; ++plane) CHECK(planeIs(p, plane, 0.0f));
    CHECK(planeIs(p, 108, 1.0f));

    // Castling rights the side to move's first, queenside then kingside; the other side's after.
    const chess::Board rights("r3k2r/8/8/8/8/8/8/R3K2R w Kq - 37 40");
    p = maiaInput(rights, {});
    CHECK(planeIs(p, 104, 0.0f));   // White's queenside
    CHECK(planeIs(p, 105, 1.0f));   // White's kingside
    CHECK(planeIs(p, 106, 1.0f));   // Black's queenside
    CHECK(planeIs(p, 107, 0.0f));   // Black's kingside
    CHECK(planeIs(p, 109, 37.0f));  // the 50-move count, as is
    const chess::Board rights_black("r3k2r/8/8/8/8/8/8/R3K2R b Kq - 12 40");
    p = maiaInput(rights_black, {});
    CHECK(planeIs(p, 104, 1.0f));  // Black's queenside, Black to move
    CHECK(planeIs(p, 105, 0.0f));
    CHECK(planeIs(p, 106, 0.0f));
    CHECK(planeIs(p, 107, 1.0f));  // White's kingside
    CHECK(planeIs(p, 109, 12.0f));
    // A position that is not the start, alone: repeated before itself, from the same view.
    for (int slot = 1; slot < 8; ++slot) CHECK(squares(p, slot * 13 + 3) == squares(p, 3));
    CHECK(squares(p, 3) == "a1 h1");  // Black's rooks, mirrored

    // A position whose pawn has just moved two squares: the copies before it have it back where it came from.
    const chess::Board ep("rnbqkbnr/ppp1pppp/8/8/3pP3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 3");
    p = maiaInput(ep, {});
    CHECK(at(p, 6, "e5") == 1.0f);  // White's pawn on e4, mirrored
    CHECK(at(p, 13 + 6, "e5") == 0.0f);
    CHECK(at(p, 13 + 6, "e7") == 1.0f);  // on e2 before, mirrored

    // A repetition: the position after Nf3 Nf6 Ng1 Ng8 is the start's again.
    p = maiaInput(start, movesOf(start, {"g1f3", "g8f6", "f3g1", "f6g8"}));
    CHECK(planeIs(p, 12, 1.0f));
    CHECK(planeIs(p, 13 + 12, 0.0f));
    CHECK(planeIs(p, 4 * 13 + 12, 0.0f));  // the start itself had not occurred before
    // The history, eight positions: after 9 moves, the oldest is the one after 1.e4 e5.
    const auto nine = movesOf(start, {"e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6", "b5a4", "g8f6", "e1g1"});
    p               = maiaInput(start, nine);
    CHECK(squares(p, 7 * 13 + 1) == "b1 g1");  // Black's knights after 1.e4 e5, mirrored
    CHECK(squares(p, 5 * 13 + 1) == "g1 c3");  // after 2.Nf3 Nc6
    CHECK(squares(p, 0 * 13 + 1) == "c3 f3");  // now: Nc6 and Nf6
    CHECK(squares(p, 5) == "e1");
    CHECK(squares(p, 11) == "g8");  // White castled: its king on g1, mirrored
    CHECK(planeIs(p, 104, 1.0f));   // Black to move keeps both rights
    CHECK(planeIs(p, 105, 1.0f));
    CHECK(planeIs(p, 106, 0.0f));  // White castled
    CHECK(planeIs(p, 107, 0.0f));
}

TEST_CASE("maia: a network of the format, written by the test: read plain and gzip'd, its size its own") {
    TinyNet spec;
    spec.filters     = 8;
    spec.blocks      = 2;
    const auto bytes = fcg::test::tinyMaiaNet(spec);
    std::string error;
    auto net = MaiaNet::read(bytes, error);
    REQUIRE_MESSAGE(net, error);
    CHECK(net->blocks() == 2);
    CHECK(net->filters() == 8);
    const auto zipped = MaiaNet::read(fcg::test::gzipStored(bytes), error);
    REQUIRE_MESSAGE(zipped, error);
    CHECK(zipped->blocks() == 2);

    // Its evaluation: every legal move with its share, adding up to 1; win, draw and loss too; the same each time.
    const chess::Board board("r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3");
    const auto a = net->evaluate(board);
    const auto b = zipped->evaluate(board);
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    REQUIRE(a.moves.size() == legal.size());
    const float total =
        std::accumulate(a.moves.begin(), a.moves.end(), 0.0f, [](float t, const MaiaMove& m) { return t + m.share; });
    CHECK(total == doctest::Approx(1.0).epsilon(1e-4));
    CHECK(a.win + a.draw + a.loss == doctest::Approx(1.0).epsilon(1e-4));
    for (std::size_t i = 1; i < a.moves.size(); ++i) CHECK(a.moves[i - 1].share >= a.moves[i].share);
    CHECK(a.best() == b.best());
    CHECK(a.best() == net->evaluate(board).best());
    CHECK(a.moves.front().share == doctest::Approx(b.moves.front().share));

    // Another size: 3 blocks of 16 filters, squeeze-excitation to 4, a value head of its own size.
    TinyNet larger;
    larger.filters        = 16;
    larger.blocks         = 3;
    larger.se             = 4;
    larger.value_channels = 8;
    larger.value_hidden   = 32;
    larger.seed           = 7;
    net                   = MaiaNet::read(fcg::test::tinyMaiaNet(larger), error);
    REQUIRE_MESSAGE(net, error);
    CHECK(net->blocks() == 3);
    CHECK(net->filters() == 16);
}

TEST_CASE("maia: the policy and the value as the network gives them, its 16-bit values read, Black's view mirrored") {
    // Every weight zero but the biases: a move gets its channel's bias; the single steps ahead (channel 0) the most.
    TinyNet spec;
    spec.zero           = true;
    spec.policy_bias    = std::vector<float>(80, 0.0f);
    spec.policy_bias[0] = 2.0f;                 // a queen's line north, one step
    spec.policy_bias[1] = 1.0f;                 // two steps
    spec.wdl_bias       = {1.0f, 0.0f, -1.0f};  // between -1 and 1: the 16 bits' range
    std::string error;
    const auto net = MaiaNet::read(fcg::test::tinyMaiaNet(spec), error);
    REQUIRE_MESSAGE(net, error);

    const chess::Board start;
    const auto eval = net->evaluate(start);
    REQUIRE(eval.moves.size() == 20);
    // 8 single steps at e^2, 8 double steps at e^1, 4 knight moves at e^0.
    const double sum = 8 * std::exp(2.0) + 8 * std::exp(1.0) + 4;
    for (const auto& m : eval.moves) {
        const auto uci = chess::uci::moveToUci(m.move);
        CAPTURE(uci);
        const bool single = uci[1] == '2' && uci[3] == '3' && uci[0] == uci[2];
        const bool twice  = uci[1] == '2' && uci[3] == '4' && uci[0] == uci[2];
        CHECK(m.share == doctest::Approx((single ? std::exp(2.0) : twice ? std::exp(1.0) : 1.0) / sum).epsilon(1e-3));
    }
    // The move played: the first of the tie, in move-generation order.
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, start);
    chess::Move first_single;
    for (const auto& m : legal) {
        const auto uci = chess::uci::moveToUci(m);
        if (uci[1] == '2' && uci[3] == '3') {
            first_single = m;
            break;
        }
    }
    CHECK(eval.best() == first_single);
    const double z = std::exp(1.0) + 1.0 + std::exp(-1.0);
    CHECK(eval.win == doctest::Approx(std::exp(1.0) / z).epsilon(1e-3));
    CHECK(eval.draw == doctest::Approx(1.0 / z).epsilon(1e-3));
    CHECK(eval.loss == doctest::Approx(std::exp(-1.0) / z).epsilon(1e-3));

    // Black to move: its single steps (e7e6…) are the network's channel 0, the board mirrored.
    const auto after = net->evaluate(start, movesOf(start, {"e2e4"}));
    const auto best  = chess::uci::moveToUci(after.best());
    CHECK(best[1] == '7');
    CHECK(best[3] == '6');
    CHECK(after.shareOf(after.best()) == doctest::Approx(std::exp(2.0) / sum).epsilon(1e-3));
    CHECK(after.shareOf(chess::Move()) == 0.0f);
}

TEST_CASE("maia: a network of another format, or damaged, is refused with the reason") {
    const auto refused = [](const std::string& bytes, const char* why) {
        std::string error;
        const auto net = MaiaNet::read(bytes, error);
        CHECK_FALSE(net);
        CAPTURE(error);
        CHECK(error.find(why) != std::string::npos);
    };
    TinyNet spec;
    spec.input = 3;  // the planes canonicalised, as later networks have them
    refused(fcg::test::tinyMaiaNet(spec), "classical 112 planes");
    spec        = {};
    spec.policy = 3;  // an attention policy
    refused(fcg::test::tinyMaiaNet(spec), "policy");
    spec         = {};
    spec.network = 6;  // an attention body
    refused(fcg::test::tinyMaiaNet(spec), "squeeze-excitation");
    spec        = {};
    spec.output = 1;  // a value without its draw
    refused(fcg::test::tinyMaiaNet(spec), "win, draw and loss");
    spec       = {};
    spec.magic = 0x1234;
    refused(fcg::test::tinyMaiaNet(spec), "not a Leela Chess Zero network");
    spec            = {};
    spec.drop_field = 11;  // no policy1
    refused(fcg::test::tinyMaiaNet(spec), "missing");
    spec             = {};
    spec.short_field = 7;
    refused(fcg::test::tinyMaiaNet(spec), "values where");
    const auto whole = fcg::test::tinyMaiaNet({});
    refused(whole.substr(0, whole.size() / 2), "past the end");
    refused(fcg::test::gzipStored(whole).substr(0, 200), "cut short");
    refused("not a network at all", "not");
    std::string error;
    CHECK_FALSE(MaiaNet::load("no such file.pb.gz", error));
    CHECK(error.find("cannot open") != std::string::npos);
}

TEST_CASE("maia: a move drawn with the shares at a temperature; a uniform number the same on every system") {
    // Four moves, the most probable first, their running sum 0.5, 0.75, 0.875, 1: a boundary is the next move's.
    const std::vector<float> shares = {0.5f, 0.25f, 0.125f, 0.125f};
    const double below_one          = std::nextafter(1.0, 0.0);
    CHECK(maiaDrawIndex(shares, 1.0, 0.0) == 0);
    CHECK(maiaDrawIndex(shares, 1.0, std::nextafter(0.5, 0.0)) == 0);
    CHECK(maiaDrawIndex(shares, 1.0, 0.5) == 1);
    CHECK(maiaDrawIndex(shares, 1.0, std::nextafter(0.75, 0.0)) == 1);
    CHECK(maiaDrawIndex(shares, 1.0, 0.75) == 2);
    CHECK(maiaDrawIndex(shares, 1.0, 0.875) == 3);
    CHECK(maiaDrawIndex(shares, 1.0, below_one) == 3);
    // At 0.5 each share squared and renormalised (8/11, 2/11, 1/22, 1/22): the most probable more often.
    CHECK(maiaDrawIndex(shares, 0.5, 0.72) == 0);
    CHECK(maiaDrawIndex(shares, 0.5, 0.73) == 1);
    CHECK(maiaDrawIndex(shares, 0.5, 0.90) == 1);
    CHECK(maiaDrawIndex(shares, 0.5, 0.91) == 2);
    CHECK(maiaDrawIndex(shares, 0.5, 0.96) == 3);
    // At 2 their square roots: flatter (0.369, 0.261, 0.185, 0.185).
    CHECK(maiaDrawIndex(shares, 2.0, 0.36) == 0);
    CHECK(maiaDrawIndex(shares, 2.0, 0.38) == 1);
    CHECK(maiaDrawIndex(shares, 2.0, 0.81) == 2);
    CHECK(maiaDrawIndex(shares, 2.0, 0.82) == 3);
    // At 0 (or below), the most probable whatever the uniform.
    CHECK(maiaDrawIndex(shares, 0.0, below_one) == 0);
    CHECK(maiaDrawIndex(shares, -1.0, 0.9) == 0);
    // A single legal move; none.
    const std::vector<float> one = {1.0f};
    CHECK(maiaDrawIndex(one, 1.0, 0.0) == 0);
    CHECK(maiaDrawIndex(one, 1.0, below_one) == 0);
    CHECK(maiaDrawIndex({}, 1.0, 0.5) == -1);
    // Shares that add up to slightly less than 1 (a float's rounding): the uniform past their sum takes the last move;
    // a move without a share is never drawn.
    const std::vector<float> short_of_one = {0.6f, 0.3f, 0.0999f};
    CHECK(maiaDrawIndex(short_of_one, 1.0, below_one) == 2);
    CHECK(maiaDrawIndex(short_of_one, 1.0, 1.0) == 2);
    CHECK(maiaDrawIndex(short_of_one, 0.7, below_one) == 2);
    const std::vector<float> nothing_last = {0.6f, 0.4f, 0.0f};
    CHECK(maiaDrawIndex(nothing_last, 1.0, below_one) == 1);
    CHECK(maiaDrawIndex(nothing_last, 1.0, 1.0) == 1);

    // MaiaEval's move drawn: the move at that index; none without a move.
    chess::Board board;
    MaiaEval eval;
    for (const char* u : {"e2e4", "d2d4", "g1f3", "c2c4"})
        eval.moves.push_back({chess::uci::uciToMove(board, u), shares[eval.moves.size()]});
    CHECK(chess::uci::moveToUci(eval.drawn(1.0, 0.0)) == "e2e4");
    CHECK(chess::uci::moveToUci(eval.drawn(1.0, 0.8)) == "g1f3");
    CHECK(chess::uci::moveToUci(eval.drawn(0.0, 0.8)) == "e2e4");
    CHECK(MaiaEval{}.drawn(1.0, 0.5) == chess::Move());

    // The uniform: the 53 high bits of std::mt19937_64's output times 2^-53, whose 10 000th number from its default
    // seed the C++ standard fixes; in [0, 1), about 0.5 on average.
    std::mt19937_64 generator;
    generator.discard(9999);
    CHECK(maiaUniform(generator) == static_cast<double>(9981545732273789042ULL >> 11) * 0x1.0p-53);
    double sum = 0.0;
    for (int i = 0; i < 10000; ++i) {
        const double u = maiaUniform(generator);
        REQUIRE(u >= 0.0);
        REQUIRE(u < 1.0);
        sum += u;
    }
    CHECK(sum / 10000 == doctest::Approx(0.5).epsilon(0.02));
}

TEST_CASE("maia: a published network, when FCG_MAIA_NETWORK names one: its moves where players' moves are plain") {
    const char* path = std::getenv("FCG_MAIA_NETWORK");
    if (!path || !*path) {
        MESSAGE("FCG_MAIA_NETWORK names no Maia network: skipped");
        return;
    }
    std::string error;
    const auto net = MaiaNet::load(path, error);
    REQUIRE_MESSAGE(net, error);
    CHECK(net->blocks() == 6);
    CHECK(net->filters() == 64);
    const chess::Board start;
    const auto first = net->evaluate(start);
    const auto best  = chess::uci::moveToUci(first.best());
    CHECK((best == "e2e4" || best == "d2d4"));
    CHECK(first.win + first.draw + first.loss == doctest::Approx(1.0).epsilon(1e-4));
    // A queen left hanging is taken, White's way and Black's.
    const chess::Board white("rnb1kbnr/pppp1ppp/8/4p3/4P2q/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3");
    const auto w = net->evaluate(white);
    CHECK(chess::uci::moveToUci(w.best()) == "f3h4");
    CHECK(w.moves.front().share > 0.5f);
    const chess::Board black("rnbqkbnr/ppp1pppp/8/3p4/4P1Q1/8/PPPP1PPP/RNB1KBNR b KQkq - 1 2");
    const auto b = net->evaluate(black);
    CHECK(chess::uci::moveToUci(b.best()) == "c8g4");
    CHECK(b.win > b.loss);
    // Castling, the king to its rook's square in the policy: after 1.e4 e5 2.Nf3 Nc6 3.Bc4 Bc5 4.d3 Nf6, castles.
    const auto moves   = movesOf(start, {"e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "f8c5", "d2d3", "g8f6"});
    const auto c       = net->evaluate(start, moves);
    chess::Board there = start;
    for (const auto& m : moves) there.makeMove<true>(m);
    const auto castles = chess::uci::uciToMove(there, "e1g1");
    const auto rank =
        std::find_if(c.moves.begin(), c.moves.end(), [&](const MaiaMove& m) { return m.move == castles; });
    REQUIRE(rank != c.moves.end());
    CHECK(rank - c.moves.begin() < 3);
    CHECK(rank->share > 0.1f);
}
