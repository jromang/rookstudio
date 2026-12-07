// Striking games (#170): the candidates found on a game's moves, their score, and a game's interest.

#include <doctest/doctest.hpp>

#include <sstream>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/striking.hpp>

using namespace fcg::study;

namespace {

std::vector<chess::Move> moves(const std::string& sans) {
    chess::Board b;
    std::vector<chess::Move> out;
    std::istringstream in(sans);
    for (std::string san; in >> san;) {
        if (san.find('.') != std::string::npos) continue;
        const auto m = chess::uci::parseSan(b, san);
        REQUIRE_MESSAGE(m != chess::Move::NO_MOVE, san);
        out.push_back(m);
        b.makeMove(m);
    }
    return out;
}

}  // namespace

TEST_CASE("striking: a queen given for a mate, a knight given for the king's walk") {
    // Legal's mate: 5.Nxe5 gives the queen, and White mates two moves later.
    auto found = strikingCandidates(chess::Board(),
                                    moves("1. e4 e5 2. Nf3 d6 3. Bc4 Bg4 4. Nc3 g6 5. Nxe5 Bxd1 6. Bxf7+ Ke7 7. Nd5#"));
    REQUIRE(found.size() == 1);
    CHECK(found[0].ply == 8);
    CHECK(found[0].side == WHITE_SIDE);
    CHECK_FALSE(found[0].combination);
    CHECK(found[0].given >= 7);
    CHECK(found[0].mate);
    CHECK(found[0].forced >= 1);  // 6...Ke7 out of check

    // The fried liver: 6.Nxf7 gives a knight for a pawn, and Qf3+ goes on; no material won back: a sacrifice.
    found = strikingCandidates(chess::Board(), moves("1. e4 e5 2. Nf3 Nc6 3. Bc4 Nf6 4. Ng5 d5 5. exd5 Nxd5 6. Nxf7 "
                                                     "Kxf7 7. Qf3+ Ke6 8. Nc3 Ncb4 9. a3 Nxc2+ 10. Kd1 Nxa1"));
    REQUIRE_FALSE(found.empty());
    CHECK(found[0].ply == 10);
    CHECK(found[0].given == 2);
    CHECK_FALSE(found[0].combination);

    // A quiet game: nothing.
    CHECK(strikingCandidates(chess::Board(), moves("1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. Bg5 Be7")).empty());
}

TEST_CASE("striking: a combination of checks and captures that wins material") {
    // 1.e4 e5 2.Nf3 Nc6 3.Bc4 Nd4 4.Nxe5 Qg5 5.Nxf7 Qxg2 6.Rf1 Qxe4+ 7.Be2 Nf3#: Black's queen takes, checks and
    // takes again, then mates.
    const auto found = strikingCandidates(
        chess::Board(), moves("1. e4 e5 2. Nf3 Nc6 3. Bc4 Nd4 4. Nxe5 Qg5 5. Nxf7 Qxg2 6. Rf1 Qxe4+ 7. Be2 Nf3#"));
    bool combination = false;
    for (const auto& s : found)
        if (s.combination && s.side == BLACK_SIDE) {
            combination = true;
            CHECK(s.mate);
        }
    CHECK(combination);
}

TEST_CASE("striking: confirmed by the engine, scored, and a game's interest") {
    Striking sac;
    sac.given  = 9;
    sac.plies  = 6;
    sac.forced = 2;
    CHECK(strikingConfirmed(sac, -20));
    CHECK_FALSE(strikingConfirmed(sac, -150));
    CHECK(strikingConfirmed(sac, -900, 3));
    CHECK(strikingScore(sac, 300) > strikingScore(sac, 0));
    CHECK(strikingScore(sac, 300) <= 100);
    Striking combo;
    combo.combination = true;
    combo.given       = 3;
    combo.plies       = 5;
    CHECK_FALSE(strikingConfirmed(combo, 50));
    CHECK(strikingConfirmed(combo, 150));

    HeaderNumbers quiet;
    quiet.result = '=';
    quiet.plies  = 30;
    HeaderNumbers sharp;
    sharp.result    = '0';
    sharp.white_elo = 2700;
    sharp.black_elo = 2500;
    sharp.plies     = 80;
    sharp.flags     = GAME_ANNOTATED;
    CHECK(interestOf(quiet) == 0);
    CHECK(interestOf(sharp) > 80);
    CHECK(interestOf(sharp) <= 100);
}
