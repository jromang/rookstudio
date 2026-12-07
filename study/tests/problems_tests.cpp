// Problems solved exhaustively (#203): a direct mate's key, threat, defences, dual and tries; helpmates counted; a
// selfmate; the stipulations typed.

#include <doctest/doctest.hpp>

#include <algorithm>

#include <study/problems.hpp>

using namespace fcg::study;

namespace {

std::string uci(chess::Move m) { return chess::uci::moveToUci(m); }

// A game position of our own kind (a Lichess puzzle, CC0): White mates in 2.
const char* kMateIn2 = "8/ppq1pQ2/3p2pk/2pBb3/2P5/6P1/PP4K1/8 w - - 0 1";

}  // namespace

TEST_CASE("problems: the stipulations typed") {
    auto s = parseStipulation(" #2 ");
    REQUIRE(s);
    CHECK(s->kind == ProblemKind::Direct);
    CHECK(s->moves == 2);
    s = parseStipulation("H#3");
    REQUIRE(s);
    CHECK(s->kind == ProblemKind::Help);
    CHECK(stipulationText(*s) == "h#3");
    CHECK(parseStipulation("s#4")->kind == ProblemKind::Self);
    CHECK_FALSE(parseStipulation("#0"));
    CHECK_FALSE(parseStipulation("#12"));
    CHECK_FALSE(parseStipulation("mate in 2"));
}

TEST_CASE("problems: a mate in 2, its key, threat, defences, dual and tries") {
    SolveProgress progress;
    const auto solved = solveDirect(chess::Board(kMateIn2), 2, progress);
    REQUIRE(solved.keys.size() == 1);  // not cooked
    const auto& key = solved.keys.front();
    CHECK(uci(key.move) == "d5e4");
    CHECK(key.quiet);
    REQUIRE(key.threats.size() == 1);
    CHECK(uci(key.threats.front()) == "f7g6");
    // 1…g5: two mates, a dual; the others the threat.
    int duals = 0;
    for (const auto& d : key.defences) {
        CHECK_FALSE(d.mates.empty());
        if (uci(d.move) == "g6g5") {
            CHECK(d.mates.size() == 2);
            ++duals;
        }
    }
    CHECK(duals == 1);
    CHECK(key.defences.size() == 24);
    // The tries: 1.Qxg6+? Kxg6!, 1.Qh7+? Kxh7! and Kg5!.
    const auto find = [&](const char* move) {
        return std::find_if(solved.tries.begin(), solved.tries.end(),
                            [&](const DirectMate::Try& t) { return uci(t.move) == move; });
    };
    REQUIRE(find("f7g6") != solved.tries.end());
    CHECK(find("f7g6")->refutations.size() == 1);
    REQUIRE(find("f7h7") != solved.tries.end());
    CHECK(find("f7h7")->refutations.size() == 2);
    CHECK(progress.nodes > 0);
}

TEST_CASE("problems: helpmates counted, no selfmate where there is none, a search cancelled") {
    SolveProgress progress;
    // Black to move in the same position: 814 helpmates in 2.
    auto black = std::string(kMateIn2);
    black.replace(black.find(" w "), 3, " b ");
    const auto help = solveHelp(chess::Board(black), 2, progress, 5);
    CHECK(help.count == 814);
    CHECK(help.some.size() == 5);
    CHECK(help.some.front().size() == 4);
    CHECK(solveSelf(chess::Board(kMateIn2), 2, progress).count == 0);
    // A cancelled search ends at once.
    SolveProgress cancelled;
    cancelled.cancel = true;
    CHECK(solveDirect(chess::Board(kMateIn2), 2, cancelled).keys.empty());
}
