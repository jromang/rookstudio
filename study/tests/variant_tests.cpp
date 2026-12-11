// The rules of Lichess's variants (#215): the legal moves (perft), the end of a game and why, the draws, the notation
// (SAN, UCI, FEN) of three-check, king of the hill, racing kings, horde, antichess, atomic and crazyhouse, and standard
// chess and Chess960 through the same board.
//
// The perft figures are published ones: python-chess's test files (examples/perft/*.perft of python-chess 1.11.2, the
// same as shakmaty's tests/*.perft), and the Chess Programming Wiki's "Perft Results" for standard chess. Only the
// figures are used, as data.

#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <chess.hpp>

#include <study/variant.hpp>

using namespace fcg::study;

namespace {

VariantBoard board(std::string_view fen, Variant v) {
    auto b = VariantBoard::fromFen(fen, v);
    REQUIRE_MESSAGE(b.has_value(), fen);
    return *b;
}

// A game's moves in SAN from a position: the board after them. Each must be legal.
VariantBoard played(Variant v, std::initializer_list<const char*> sans, std::string_view fen = {}) {
    auto b = fen.empty() ? VariantBoard(v) : board(fen, v);
    for (const auto* san : sans) {
        const auto move = parseVariantSan(b, san);
        REQUIRE_MESSAGE(move.has_value(), san, " in ", b.fen());
        b.play(*move);
    }
    return b;
}

std::vector<std::string> sans(const VariantBoard& b) {
    std::vector<std::string> out;
    for (const auto m : b.legalMoves()) out.push_back(variantSan(b, m));
    std::sort(out.begin(), out.end());
    return out;
}

struct Perft {
    const char* fen;
    Variant variant;
    std::vector<uint64_t> nodes;  // depth 1, 2, ...
};

void checkPerft(const Perft& p) {
    const auto b = board(p.fen, p.variant);
    for (std::size_t d = 0; d < p.nodes.size(); ++d) {
        INFO(p.fen, " depth ", d + 1);
        CHECK(variantPerft(b, static_cast<int>(d + 1)) == p.nodes[d]);
    }
}

Variant variantOfPerftFile(const std::string& name) {
    if (name.rfind("3check", 0) == 0) return Variant::ThreeCheck;
    if (name.rfind("racingkings", 0) == 0) return Variant::RacingKings;
    if (name.rfind("horde", 0) == 0) return Variant::Horde;
    if (name.rfind("giveaway", 0) == 0 || name.rfind("antichess", 0) == 0) return Variant::Antichess;
    if (name.rfind("atomic", 0) == 0) return Variant::Atomic;
    if (name.rfind("crazyhouse", 0) == 0) return Variant::Crazyhouse;
    // The others are read with Chess960's castling (X-FEN), as the files' own runner reads them.
    return Variant::Chess960;
}

}  // namespace

// --- Names ---

TEST_CASE("variants: Lichess's names in the Variant tag, the usual other spellings, not other rules") {
    CHECK(variantName(Variant::ThreeCheck) == "Three-check");
    CHECK(variantName(Variant::KingOfTheHill) == "King of the Hill");
    CHECK(variantName(Variant::RacingKings) == "Racing Kings");
    CHECK(variantName(Variant::Horde) == "Horde");
    CHECK(variantName(Variant::Antichess) == "Antichess");
    CHECK(variantName(Variant::Atomic) == "Atomic");
    CHECK(variantName(Variant::Crazyhouse) == "Crazyhouse");
    for (int v = 0; v < VARIANT_COUNT; ++v) {
        const auto variant = static_cast<Variant>(v);
        CHECK(variantOfTag(variantName(variant)) == variant);
    }
    CHECK(variantOfTag("3-check") == Variant::ThreeCheck);
    CHECK(variantOfTag("threecheck") == Variant::ThreeCheck);
    CHECK(variantOfTag("Three check") == Variant::ThreeCheck);
    CHECK(variantOfTag("3check") == Variant::ThreeCheck);
    CHECK(variantOfTag("KOTH") == Variant::KingOfTheHill);
    CHECK(variantOfTag("kingofthehill") == Variant::KingOfTheHill);
    CHECK(variantOfTag("King-of-the-Hill") == Variant::KingOfTheHill);
    CHECK(variantOfTag("racingkings") == Variant::RacingKings);
    CHECK(variantOfTag("anti chess") == Variant::Antichess);
    CHECK(variantOfTag("Crazy House") == Variant::Crazyhouse);
    CHECK(variantOfTag("fischerandom") == Variant::Chess960);
    CHECK(variantOfTag("Chess 960") == Variant::Chess960);
    CHECK(variantOfTag("From Position") == Variant::Standard);
    CHECK(variantOfTag("Standard") == Variant::Standard);
    CHECK(variantOfTag("") == Variant::Standard);
    // Rules that differ from a variant here in a detail (castling, stalemate) are not taken for it.
    CHECK_FALSE(variantOfTag("suicide").has_value());
    CHECK_FALSE(variantOfTag("giveaway").has_value());
    CHECK_FALSE(variantOfTag("losers").has_value());
    CHECK_FALSE(variantOfTag("Losing chess").has_value());
    CHECK_FALSE(variantOfTag("Makruk").has_value());
    CHECK(uciVariantName(Variant::ThreeCheck) == "3check");
    CHECK(uciVariantName(Variant::Crazyhouse) == "crazyhouse");
    CHECK(uciVariantName(Variant::Chess960) == "chess");
}

// --- Perft ---

TEST_CASE("variants: perft of standard chess and Chess960 through the same board") {
    // The Chess Programming Wiki's "Perft Results".
    checkPerft(
        {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", Variant::Standard, {20, 400, 8902, 197281}});
    checkPerft(
        {"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", Variant::Standard, {48, 2039, 97862}});
    checkPerft({"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", Variant::Standard, {14, 191, 2812, 43238}});
    checkPerft({"r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1", Variant::Standard, {6, 264, 9467}});
    checkPerft({"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", Variant::Standard, {44, 1486, 62379}});
    // python-chess's chess960.perft, its first positions.
    checkPerft(
        {"bqnb1rkr/pp3ppp/3ppn2/2p5/5P2/P2P4/NPP1P1PP/BQ1BNRKR w HFhf - 2 9", Variant::Chess960, {21, 528, 12189}});
    checkPerft({"2nnrbkr/p1qppppp/8/1ppb4/6PP/3PP3/PPP2P2/BQNNRBKR w HEhe - 1 9", Variant::Chess960, {21, 807, 18002}});
}

TEST_CASE("variants: perft of three-check, king of the hill and racing kings") {
    // python-chess's 3check.perft.
    checkPerft({"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 1+1",
                Variant::ThreeCheck,
                {48, 2039, 97848}});
    checkPerft({"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 1+1", Variant::ThreeCheck, {26, 562, 13410}});
    // From the start, three-check and crazyhouse play chess's moves for four plies (no third check, nothing to drop
    // yet): the standard figures (the Chess Programming Wiki), which python-chess gives them too.
    checkPerft({variantStartFen(Variant::ThreeCheck).data(), Variant::ThreeCheck, {20, 400, 8902, 197281}});
    checkPerft({variantStartFen(Variant::Crazyhouse).data(), Variant::Crazyhouse, {20, 400, 8902, 197281}});
    // King of the hill plays chess's moves until a king reaches the centre.
    checkPerft(
        {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", Variant::KingOfTheHill, {20, 400, 8902, 197281}});
    // python-chess's racingkings.perft.
    checkPerft({"8/8/8/8/8/8/krbnNBRK/qrbnNBRQ w - - 0 1", Variant::RacingKings, {21, 421, 11264, 296242}});
    checkPerft({"4brn1/2K2k2/8/8/8/8/8/8 w - - 0 1", Variant::RacingKings, {6, 33, 178, 3151, 12981}});
}

TEST_CASE("variants: perft of horde and antichess") {
    // python-chess's horde.perft.
    checkPerft({"rnbqkbnr/pppppppp/8/1PP2PP1/PPPPPPPP/PPPPPPPP/PPPPPPPP/PPPPPPPP w kq - 0 1",
                Variant::Horde,
                {8, 128, 1274, 23310}});
    checkPerft({"4k3/pp4q1/3P2p1/8/P3PP2/PPP2r2/PPP5/PPPP4 b - - 0 1", Variant::Horde, {30, 241, 6633, 56539}});
    checkPerft({"k7/5p2/4p2P/3p2P1/2p2P2/1p2P2P/p2P2P1/2P2P2 w - - 0 1", Variant::Horde, {13, 172, 2205, 33781}});
    // python-chess's giveaway.perft, whose positions have no castling: antichess's.
    checkPerft({"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w - - 0 1", Variant::Antichess, {20, 400, 8067, 153299}});
    checkPerft({"8/1p6/8/8/8/8/P7/8 w - - 0 1", Variant::Antichess, {2, 4, 4, 3, 1, 0}});
    checkPerft({"8/2p5/8/8/8/8/P7/8 w - - 0 1", Variant::Antichess, {2, 4, 4, 4, 4, 4, 4, 4, 12, 36}});
}

TEST_CASE("variants: perft of atomic and crazyhouse") {
    // python-chess's atomic.perft.
    checkPerft({"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", Variant::Atomic, {20, 400, 8902, 197326}});
    checkPerft(
        {"rn2kb1r/1pp1p2p/p2q1pp1/3P4/2P3b1/4PN2/PP3PPP/R2QKB1R b KQkq - 0 1", Variant::Atomic, {40, 1238, 45237}});
    checkPerft({"rn1qkb1r/p5pp/2p5/3p4/N3P3/5P2/PPP4P/R1BQK3 w Qkq - 0 1", Variant::Atomic, {28, 833, 23353}});
    // python-chess's crazyhouse.perft.
    checkPerft({"2k5/8/8/8/8/8/8/4K3[QRBNPqrbnp] w - - 0 1", Variant::Crazyhouse, {301, 75353}});
    checkPerft({"2k5/8/8/8/8/8/8/4K3[Qn] w - - 0 1", Variant::Crazyhouse, {67, 3083, 88634}});
    checkPerft({"r1bqk2r/pppp1ppp/2n1p3/4P3/1b1Pn3/2NB1N2/PPP2PPP/R1BQK2R[] b KQkq - 0 1",
                Variant::Crazyhouse,
                {42, 1347, 58057}});
    checkPerft({"4k3/1Q~6/8/8/4b3/8/Kpp5/8/ b - - 0 1", Variant::Crazyhouse, {20, 360, 5445, 132758}});
    checkPerft(
        {"2rn1b1r/1pp2n1p/B1PBk1pP/5p1P/P5p1/2P2RP1/RP1QNP2/1NBK4[QPp] w - - 0 1", Variant::Crazyhouse, {99, 3932}});
}

// Every position of a folder of perft files (python-chess's examples/perft), when FCG_VARIANT_PERFT names it: each
// depth up to a million nodes. And the speed, in legal moves a second.
TEST_CASE("variants: the published perft files, when FCG_VARIANT_PERFT names their folder") {
    const char* folder = std::getenv("FCG_VARIANT_PERFT");
    if (!folder || !*folder) {
        MESSAGE("FCG_VARIANT_PERFT names no folder of perft files: skipped");
        return;
    }
    const uint64_t most =
        std::getenv("FCG_VARIANT_PERFT_MOST") ? std::stoull(std::getenv("FCG_VARIANT_PERFT_MOST")) : 1'000'000;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.path().extension() != ".perft") continue;
        const auto name    = entry.path().filename().string();
        const auto variant = variantOfPerftFile(name);
        std::ifstream in(entry.path());
        std::string line, fen, id;
        std::optional<VariantBoard> b;
        int positions = 0, depths = 0, skipped = 0;
        uint64_t nodes = 0;
        double seconds = 0;
        while (std::getline(in, line)) {
            if (line.rfind("id ", 0) == 0) id = line.substr(3);
            // Atomic's Chess960 castling: no variant of Lichess's.
            if (line.rfind("epd ", 0) == 0 && variant != Variant::Chess960 && id.find("960") != std::string::npos) {
                b.reset();
                ++skipped;
                continue;
            }
            if (line.rfind("epd ", 0) == 0) {
                fen = line.substr(4);
                b   = VariantBoard::fromFen(fen, variant);
                CHECK_MESSAGE(b.has_value(), name, " ", id, ": ", fen);
                ++positions;
            }
            if (line.rfind("perft ", 0) == 0 && b) {
                std::istringstream words(line.substr(6));
                int depth       = 0;
                uint64_t expect = 0;
                words >> depth >> expect;
                if (expect > most) continue;
                const auto start = std::chrono::steady_clock::now();
                const auto got   = variantPerft(*b, depth);
                seconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                nodes += got;
                ++depths;
                CHECK_MESSAGE(got == expect, name, " ", id, " (", fen, ") depth ", depth);
            }
        }
        MESSAGE(name, ": ", positions, " positions (", skipped, " of Chess960 castling left out), ", depths,
                " depths, ", nodes, " nodes, ",
                seconds > 0 ? static_cast<uint64_t>(static_cast<double>(nodes) / seconds) : 0, " moves a second");
    }
}

// --- The end of a game, and the draws ---

TEST_CASE("variants: the end of the game and its reason in each variant") {
    // Standard chess: the fool's mate, a stalemate, two knights' worth of material, the 50-move rule.
    CHECK(played(Variant::Standard, {"f3", "e5", "g4", "Qh4#"}).end() ==
          GameEnd{Outcome::BlackWins, EndReason::Checkmate});
    CHECK(board("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", Variant::Standard).end() ==
          GameEnd{Outcome::Draw, EndReason::Stalemate});
    CHECK(board("8/8/8/4k3/8/8/2K5/5B2 w - - 0 1", Variant::Standard).end() ==
          GameEnd{Outcome::Draw, EndReason::InsufficientMaterial});
    CHECK(board("8/8/8/4k3/8/8/2K5/5R2 w - - 100 80", Variant::Standard).end() ==
          GameEnd{Outcome::Draw, EndReason::FiftyMoves});
    CHECK_FALSE(board("8/8/8/4k3/8/8/2K5/5R2 w - - 99 80", Variant::Standard).end().over());

    // Three-check: the third check, given or read in the FEN.
    CHECK(board("4k3/8/8/8/8/8/8/4K2R b K - 0 1 +3+1", Variant::ThreeCheck).end() ==
          GameEnd{Outcome::WhiteWins, EndReason::ThirdCheck});
    CHECK(board("4k3/8/8/8/8/8/8/4K3 w - - 0 1 +2+2", Variant::ThreeCheck).end() ==
          GameEnd{Outcome::Draw, EndReason::InsufficientMaterial});
    CHECK_FALSE(board("4k3/8/8/8/8/8/8/1N2K3 w - - 0 1 +2+2", Variant::ThreeCheck).end().over());  // a knight checks

    // King of the hill: a king in the centre wins, and a lone king can always walk there.
    const auto hill = board("8/8/8/8/4K3/8/8/7k b - - 0 1", Variant::KingOfTheHill);
    CHECK(hill.end() == GameEnd{Outcome::WhiteWins, EndReason::KingInCentre});
    CHECK(hill.legalMoves().empty());
    CHECK_FALSE(board("8/8/8/8/8/2K5/8/7k w - - 0 1", Variant::KingOfTheHill).end().over());
    CHECK(variantSan(board("8/8/8/8/8/2K5/8/7k w - - 0 1", Variant::KingOfTheHill),
                     *parseVariantSan(board("8/8/8/8/8/2K5/8/7k w - - 0 1", Variant::KingOfTheHill), "Kd4")) == "Kd4#");

    // Racing kings: White's king first on the 8th rank, Black unable to follow: White wins; able: Black's move, then
    // a draw when it follows, White's win when it does not.
    CHECK(board("1K6/8/8/8/8/8/k7/8 b - - 0 1", Variant::RacingKings).end() ==
          GameEnd{Outcome::WhiteWins, EndReason::KingReachedGoal});
    const auto race = board("6K1/k7/8/8/8/8/8/8 b - - 0 1", Variant::RacingKings);
    CHECK_FALSE(race.end().over());
    CHECK(played(Variant::RacingKings, {"Ka8"}, race.fen()).end() ==
          GameEnd{Outcome::Draw, EndReason::BothKingsReachedGoal});
    CHECK(played(Variant::RacingKings, {"Kb6"}, race.fen()).end() ==
          GameEnd{Outcome::WhiteWins, EndReason::KingReachedGoal});
    CHECK(sans(race) == std::vector<std::string>{"Ka6#", "Ka8", "Kb6#", "Kb7#", "Kb8"});
    // No move gives check: the rook may not go to the king's file.
    const auto rk = board("8/8/8/8/8/8/k7/4K2R w - - 0 1", Variant::RacingKings);
    for (const auto& san : sans(rk)) CHECK(san.find("Rh2") == std::string::npos);

    // Horde: nothing left of White wins for Black; White's pawns all blocked, a stalemate.
    CHECK(played(Variant::Horde, {"Qxe1"}, "4k3/8/8/8/8/8/3q4/4P3 b - - 0 1").end() ==
          GameEnd{Outcome::BlackWins, EndReason::HordeDestroyed});
    CHECK(variantSan(board("4k3/8/8/8/8/8/3q4/4P3 b - - 0 1", Variant::Horde),
                     *parseVariantSan(board("4k3/8/8/8/8/8/3q4/4P3 b - - 0 1", Variant::Horde), "Qxe1")) == "Qxe1#");
    CHECK(board("4k3/8/8/8/8/p7/P7/8 w - - 0 1", Variant::Horde).end() == GameEnd{Outcome::Draw, EndReason::Stalemate});
    // White's pawns of the first rank go two squares, with no en passant after.
    const auto horde = played(Variant::Horde, {"f3"}, "4k3/8/8/8/8/8/8/5P2 w - - 0 1");
    CHECK(horde.fen() == "4k3/8/8/8/8/5P2/8/8 b - - 0 1");
    CHECK(played(Variant::Horde, {"e3"}, "4k3/8/8/8/8/3p4/8/4P3 w - - 0 1").enPassantSquare() == -1);

    // Antichess: nothing left, or no move, wins; captures are compulsory; a pawn may become a king.
    CHECK(board("8/8/8/8/8/8/8/k7 w - - 0 1", Variant::Antichess).end() ==
          GameEnd{Outcome::WhiteWins, EndReason::NoPiecesLeft});
    CHECK(board("8/8/8/8/8/p7/P7/8 w - - 0 1", Variant::Antichess).end() ==
          GameEnd{Outcome::WhiteWins, EndReason::NoMove});
    CHECK(board("8/8/8/8/4b3/8/3B4/8 w - - 0 1", Variant::Antichess).end() ==
          GameEnd{Outcome::Draw, EndReason::InsufficientMaterial});
    CHECK_FALSE(board("8/8/8/8/3b4/8/3B4/8 w - - 0 1", Variant::Antichess).end().over());  // bishops can meet
    CHECK(sans(played(Variant::Antichess, {"e4", "d5"})) == std::vector<std::string>{"exd5"});
    CHECK(sans(board("8/4P3/8/8/8/8/8/k7 w - - 0 1", Variant::Antichess)) ==
          std::vector<std::string>{"e8=B", "e8=K", "e8=N", "e8=Q", "e8=R"});
    CHECK(played(Variant::Antichess, {"e8=K"}, "8/4P3/8/8/8/8/8/k7 w - - 0 1").on(60) == 1 + KING);
    CHECK_FALSE(board("8/8/8/8/8/8/8/k7 w - - 0 1", Variant::Antichess).inCheck());

    // Atomic: a capture beside the king explodes it; a king beside the other is not in check; a capture that would
    // explode one's own king is no move.
    const auto atomic = played(Variant::Atomic, {"Nf3", "d5", "Ne5", "f6", "Nd7", "c5"});
    const auto blow   = parseVariantSan(atomic, "Nxf8");
    REQUIRE(blow.has_value());
    CHECK(variantSan(atomic, *blow) == "Nxf8#");
    const auto blown = atomic.after(*blow);
    CHECK(blown.end() == GameEnd{Outcome::WhiteWins, EndReason::KingExploded});
    CHECK(blown.fen() == "rnbq3r/pp2p1pp/5p2/2pp4/8/8/PPPPPPPP/RNBQKB1R b KQ - 0 4");  // the king and the g8 knight
    CHECK_FALSE(board("4r3/8/8/8/8/3kK3/8/8 w - - 0 1", Variant::Atomic).inCheck());
    CHECK(board("4r3/8/8/8/8/3kK3/8/8 w - - 0 1", Variant::Atomic).end() ==
          GameEnd{Outcome::Draw, EndReason::InsufficientMaterial});
    CHECK_FALSE(parseVariantSan(board("4k3/8/8/8/8/8/3p4/3QK3 w - - 0 1", Variant::Atomic), "Qxd2").has_value());
    CHECK(board("8/8/8/8/8/2k5/8/2K1N3 w - - 0 1", Variant::Atomic).insufficientMaterial());

    // Crazyhouse: a drop mates; a promoted piece taken goes back to the reserve as a pawn; no 50-move rule.
    const auto zh   = board("6k1/5ppp/8/8/8/8/8/6K1[Q] w - - 0 1", Variant::Crazyhouse);
    const auto mate = parseVariantSan(zh, "Q@e8");
    REQUIRE(mate.has_value());
    CHECK(variantSan(zh, *mate) == "Q@e8#");
    CHECK(zh.after(*mate).end() == GameEnd{Outcome::WhiteWins, EndReason::Checkmate});
    CHECK(played(Variant::Crazyhouse, {"Qxa1+"}, "4k3/8/8/8/8/8/1q6/R~3K3[] b - - 0 1").fen() ==
          "4k3/8/8/8/8/8/8/q3K3[p] w - - 0 2");
    CHECK_FALSE(board("k7/8/8/8/8/8/8/K6R[] w - - 120 80", Variant::Crazyhouse).end().over());
}

TEST_CASE("variants: the threefold repetition, from the positions' keys") {
    for (const auto variant : {Variant::Standard, Variant::KingOfTheHill, Variant::Crazyhouse, Variant::Atomic}) {
        CAPTURE(variantName(variant));
        auto b = VariantBoard(variant);
        std::vector<uint64_t> keys;
        int ply = 0;
        for (int round = 0; round < 2; ++round) {
            for (const char* san : {"Nf3", "Nf6", "Ng1", "Ng8"}) {
                CHECK_FALSE(gameEnd(b, keys).over());
                keys.push_back(b.key());
                b.play(*parseVariantSan(b, san));
                ++ply;
            }
        }
        CHECK(repetitions(b.key(), keys) == 3);
        CHECK(gameEnd(b, keys) == GameEnd{Outcome::Draw, EndReason::Repetition});
        CHECK(ply == 8);
    }
    // Three-check: the same squares with another count of checks is another position.
    auto b = VariantBoard(Variant::ThreeCheck);
    CHECK(b.key() != board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 +1+0", Variant::ThreeCheck).key());
    // Crazyhouse: and with another reserve.
    CHECK(VariantBoard(Variant::Crazyhouse).key() !=
          board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR[P] w KQkq - 0 1", Variant::Crazyhouse).key());
}

TEST_CASE("variants: a standard position's key is chess.hpp's (Polyglot's)") {
    for (const char* fen : {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                            "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1",
                            "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3",
                            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
                            "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"}) {
        CAPTURE(fen);
        CHECK(board(fen, Variant::Standard).key() == chess::Board(fen).hash());
    }
    // After moves too, an en passant square among them.
    auto b = VariantBoard(Variant::Standard);
    chess::Board c;
    for (const char* uci : {"e2e4", "a7a6", "e4e5", "d7d5", "e5d6", "c7d6", "e1e2", "e8d7"}) {
        const auto m = parseVariantUci(b, uci);
        REQUIRE(m.has_value());
        b.play(*m);
        c.makeMove<true>(chess::uci::uciToMove(c, uci));
        CHECK(b.key() == c.hash());
        CHECK(b.fen() == c.getFen());
    }
}

// --- The notation ---

TEST_CASE("variants: SAN read in its usual forms, written as Lichess writes it, and in other letters") {
    const auto zh =
        board("r1bq1b1r/ppp3pp/2n1k3/3np3/2B5/2N2Q2/PPPP1PPP/R1B1K2R[PPpn] b KQ - 3 8", Variant::Crazyhouse);
    for (const char* san : {"N@d4", "N@d4+", "@d6", "P@d6", "P@d6!?"}) CHECK_MESSAGE(parseVariantSan(zh, san), san);
    CHECK(parseVariantSan(zh, "@d6") == parseVariantSan(zh, "P@d6"));
    CHECK(variantSan(zh, dropMove(PAWN, 43)) == "P@d6");
    CHECK(variantSan(zh, dropMove(KNIGHT, 27)) == "N@d4");
    CHECK_FALSE(parseVariantSan(zh, "B@d4").has_value());  // no bishop in the reserve
    CHECK_FALSE(parseVariantSan(zh, "P@d1").has_value());  // no pawn on the first rank
    CHECK_FALSE(parseVariantSan(zh, "n@d4").has_value());
    // French letters: R D T F C; a pawn dropped without a letter.
    const std::array<std::string_view, 5> french{"R", "D", "T", "F", "C"};
    CHECK(variantSan(zh, dropMove(KNIGHT, 27), french) == "C@d4");
    CHECK(variantSan(zh, dropMove(PAWN, 43), french) == "@d6");
    CHECK(variantSan(zh, *parseVariantSan(zh, "Qg5"), french) == "Dg5");
    // Promotions written "e8=Q", read without the sign too; castling with zeros.
    const auto promo = board("4k3/1P6/8/8/8/8/8/4K2R w K - 0 1", Variant::Standard);
    CHECK(parseVariantSan(promo, "b8=Q") == parseVariantSan(promo, "b8Q"));
    CHECK(parseVariantSan(promo, "b8=N") == parseVariantSan(promo, "b8n"));
    CHECK(variantSan(promo, *parseVariantSan(promo, "b8Q")) == "b8=Q+");
    CHECK(parseVariantSan(promo, "0-0") == parseVariantSan(promo, "O-O"));
    CHECK(variantSan(promo, *parseVariantSan(promo, "O-O")) == "O-O");
    // Two knights that can go to the same square: the file, else the rank.
    const auto knights = board("4k3/8/8/8/8/8/8/1N2KN2 w - - 0 1", Variant::Standard);
    CHECK(variantSan(knights, *parseVariantSan(knights, "Nbd2")) == "Nbd2");
    CHECK_FALSE(parseVariantSan(knights, "Nd2").has_value());  // ambiguous
    // Antichess and racing kings have no check signs, atomic its explosions' "#".
    CHECK(variantSan(played(Variant::Antichess, {"e3", "f6"}),
                     *parseVariantSan(played(Variant::Antichess, {"e3", "f6"}), "Qh5")) == "Qh5");
}

TEST_CASE("variants: UCI, drops and castling") {
    const auto zh = board("r3k2r/8/8/8/8/8/8/R3K2R[N] w KQkq - 0 1", Variant::Crazyhouse);
    CHECK(variantUci(zh, dropMove(KNIGHT, 27)) == "N@d4");
    CHECK(parseVariantUci(zh, "N@d4") == dropMove(KNIGHT, 27));
    const auto castle = *parseVariantSan(zh, "O-O");
    CHECK(variantUci(zh, castle) == "e1g1");
    CHECK(parseVariantUci(zh, "e1g1") == castle);
    CHECK(parseVariantUci(zh, "e1h1") == castle);
    const auto frc        = board("4k3/8/8/8/8/8/8/5K1R w H - 0 1", Variant::Chess960);
    const auto frc_castle = parseVariantSan(frc, "O-O");
    REQUIRE(frc_castle.has_value());
    CHECK(variantUci(frc, *frc_castle) == "f1h1");
    CHECK(parseVariantUci(frc, "f1h1") == frc_castle);
    CHECK(played(Variant::Chess960, {"O-O"}, frc.fen()).fen() == "4k3/8/8/8/8/8/8/5RK1 b - - 1 1");
    const auto anti = board("8/4P3/8/8/8/8/8/k7 w - - 0 1", Variant::Antichess);
    CHECK(variantUci(anti, kingPromotion(52, 60)) == "e7e8k");
    CHECK(parseVariantUci(anti, "e7e8k") == kingPromotion(52, 60));
    CHECK(isKingPromotion(kingPromotion(52, 60)));
    CHECK_FALSE(isDrop(kingPromotion(52, 60)));
    // The encodings never meet chess.hpp's moves: no drop is a move chess.hpp makes.
    for (const auto m : VariantBoard(Variant::Standard).legalMoves()) {
        CHECK_FALSE(isDrop(m));
        CHECK_FALSE(isKingPromotion(m));
    }
    CHECK_FALSE(isDrop(chess::Move(chess::Move::NULL_MOVE)));
    CHECK_FALSE(isDrop(chess::Move(chess::Move::NO_MOVE)));
}

TEST_CASE("variants: FEN in its forms, written as Lichess writes it") {
    // Three-check: the checks given after the move numbers; the checks left after the en passant square read too.
    const auto given = board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 +1+2", Variant::ThreeCheck);
    const auto left  = board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 2+1 0 1", Variant::ThreeCheck);
    CHECK(given.checksGiven(WHITE_SIDE) == 1);
    CHECK(given.checksGiven(BLACK_SIDE) == 2);
    CHECK(given == left);
    CHECK(left.fen() == "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 +1+2");
    CHECK(VariantBoard(Variant::ThreeCheck).fen() == variantStartFen(Variant::ThreeCheck));
    // Crazyhouse: the reserve in brackets or as a ninth rank, written in brackets, White's then Black's, pawns
    // first; promoted pieces marked.
    const auto brackets =
        board("QR~3Q1r/p4ppk/4pp1p/nP2n2P/8/p2b1nPP/P5K1/3nq~Br1[RBPrbp] w - - 4 90", Variant::Crazyhouse);
    const auto ninth =
        board("QR~3Q1r/p4ppk/4pp1p/nP2n2P/8/p2b1nPP/P5K1/3nq~Br1/PBRpbr w - - 4 90", Variant::Crazyhouse);
    CHECK(brackets == ninth);
    CHECK(brackets.fen() == "QR~3Q1r/p4ppk/4pp1p/nP2n2P/8/p2b1nPP/P5K1/3nq~Br1[PBRpbr] w - - 4 90");
    CHECK(brackets.promoted(57));
    CHECK(brackets.inReserve(WHITE_SIDE, ROOK) == 1);
    CHECK(brackets.inReserve(BLACK_SIDE, PAWN) == 1);
    CHECK(VariantBoard(Variant::Crazyhouse).fen() == variantStartFen(Variant::Crazyhouse));
    // Every start, written as it was read.
    for (int v = 0; v < VARIANT_COUNT; ++v) {
        const auto variant = static_cast<Variant>(v);
        CHECK(VariantBoard(variant).fen() == variantStartFen(variant));
    }
    // Not positions of the variant.
    CHECK_FALSE(VariantBoard::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", Variant::Horde));
    CHECK_FALSE(VariantBoard::fromFen("8/8/8/8/8/8/krbnNBRK/qrbnNBRQ[] w - - 0 1", Variant::RacingKings));
    CHECK_FALSE(VariantBoard::fromFen("8/8/8/8/8/8/k7/R6K w - - 0 1", Variant::RacingKings));  // a king in check
    CHECK_FALSE(VariantBoard::fromFen("4k3/8/8/8/8/8/8/4K3 w - - 0 1 +1+0", Variant::Standard));
    CHECK_FALSE(VariantBoard::fromFen("4k3/8/8/8/8/8/8/4K3 w - - 0 1 +4+0", Variant::ThreeCheck));
    CHECK_FALSE(VariantBoard::fromFen("4k3/8/8/8/8/8/8/4K3 x - - 0 1", Variant::Standard));
    CHECK(VariantBoard::fromFen("8/8/8/8/8/8/8/8 w - - 0 1", Variant::Antichess));  // nothing at all: over
    // Castling rights where a variant has none are left out; the en passant square only where a pawn can take.
    CHECK(board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", Variant::Antichess).fen() ==
          variantStartFen(Variant::Antichess));
    CHECK(board("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1", Variant::Standard).fen() ==
          "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1");
}

TEST_CASE("variants: FEN as the variant engines read it, the standard's form (#215)") {
    // Three-check: the checks left, White's then Black's, after the en passant square; read back the same.
    const auto given = board("rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2 +1+0", Variant::ThreeCheck);
    CHECK(given.fen(FenForm::Standard) == "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 2+3 0 2");
    CHECK(board(given.fen(FenForm::Standard), Variant::ThreeCheck) == given);
    CHECK(VariantBoard(Variant::ThreeCheck).fen(FenForm::Standard) ==
          "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 3+3 0 1");
    // The other variants write the same in both forms: crazyhouse's reserve in brackets, its promoted pieces marked.
    const auto zh = board("QR~3Q1r/p4ppk/4pp1p/nP2n2P/8/p2b1nPP/P5K1/3nq~Br1[RBPrbp] w - - 4 90", Variant::Crazyhouse);
    CHECK(zh.fen(FenForm::Standard) == zh.fen());
    for (int v = 0; v < VARIANT_COUNT; ++v) {
        const auto variant = static_cast<Variant>(v);
        if (variant == Variant::ThreeCheck) continue;
        CHECK(VariantBoard(variant).fen(FenForm::Standard) == VariantBoard(variant).fen());
    }
}

TEST_CASE("variants: a move that is none on the board (a damaged record's) passes, the board kept whole") {
    auto b            = VariantBoard(Variant::Crazyhouse);
    const auto before = b.fen();
    const chess::Move from_empty(static_cast<uint16_t>((28 << 6) | 36));  // e4e5, nothing on e4
    CHECK(variantSan(b, from_empty) == "e4e5");
    b.play(from_empty);
    CHECK(b.sideToMove() == BLACK_SIDE);
    CHECK(b.fen().substr(0, before.find(' ')) == before.substr(0, before.find(' ')));
    b.play(dropMove(QUEEN, 36));  // a queen Black does not have
    CHECK(b.sideToMove() == WHITE_SIDE);
    CHECK(b.inReserve(BLACK_SIDE, QUEEN) == 0);
    CHECK(b.on(36) == 0);
    // Antichess: a side with nothing left has won, whoever is to move.
    CHECK(board("8/8/8/8/8/8/8/K7 w - - 0 1", Variant::Antichess).end() ==
          GameEnd{Outcome::BlackWins, EndReason::NoPiecesLeft});
}
