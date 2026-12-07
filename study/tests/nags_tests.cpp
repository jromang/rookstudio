// The annotation symbols (#182): their signs, those shown before the move, the pairs of a side, and the signs typed.

#include <doctest/doctest.hpp>

#include <vector>

#include <study/game_tree.hpp>
#include <study/nags.hpp>

using namespace fcg::study;

TEST_CASE("nags: the standard's signs, those before the move, the numbers past the proposed ones without a sign") {
    CHECK(nagSign(1) == "!");
    CHECK(nagSign(14) == "⩲");
    CHECK(nagSign(36) == "↑");
    CHECK(nagSign(37) == "↑");
    CHECK(nagSign(132) == "⇆");
    CHECK(nagSign(138) == "⨁");
    CHECK(nagSign(142) == "⌓");
    CHECK(nagSign(146) == "N");
    CHECK(nagSign(165).empty());  // a number each program reads its own way
    CHECK(nagBefore(140));
    CHECK(nagBefore(142));
    CHECK_FALSE(nagBefore(146));
    CHECK(nagJudgesMove(7));
    CHECK(nagJudgesPosition(19));
    CHECK_FALSE(nagJudgesPosition(22));
}

TEST_CASE("nags: a side's symbol and the other side's") {
    CHECK(nagOtherSide(36) == 37);
    CHECK(nagOtherSide(37) == 36);
    CHECK(nagOtherSide(22) == 23);
    CHECK(nagOtherSide(138) == 139);
    CHECK_FALSE(nagOtherSide(14).has_value());
    CHECK_FALSE(nagOtherSide(146).has_value());
    CHECK(nagOfSide(40, false) == 40);
    CHECK(nagOfSide(40, true) == 41);
}

TEST_CASE("nags: what signs typed after a move make, and those that wait for the next sign") {
    CHECK(nagTyped("!").nag == 1);
    CHECK(nagTyped("!").prefix);  // !!, !?
    CHECK(nagTyped("?!").nag == 6);
    CHECK(nagTyped("=").nag == 10);
    CHECK(nagTyped("=").prefix);  // =+
    CHECK_FALSE(nagTyped("+").nag.has_value());
    CHECK(nagTyped("+").prefix);
    CHECK(nagTyped("+=").nag == 14);
    CHECK(nagTyped("+-").nag == 18);
    CHECK_FALSE(nagTyped("+/").nag.has_value());
    CHECK(nagTyped("+/").prefix);
    CHECK(nagTyped("+/-").nag == 16);
    CHECK(nagTyped("-/+").nag == 17);
    CHECK(nagTyped("~").nag == 13);
    CHECK(nagTyped("±").nag == 16);
    CHECK_FALSE(nagTyped("=-").nag.has_value());
    CHECK_FALSE(nagTyped("=-").prefix);
    CHECK(nagSignChar(U'~'));
    CHECK_FALSE(nagSignChar(U'a'));
}

TEST_CASE("nags: a side's symbol takes the other side's place, one judgement of the position at most") {
    std::vector<uint8_t> nags{1, 36};
    fcg::toggleNag(nags, 37);  // the initiative is Black's now
    CHECK(nags == std::vector<uint8_t>{1, 37});
    fcg::toggleNag(nags, 20);  // White crushing: a judgement of the position
    fcg::toggleNag(nags, 18);
    CHECK(nags == std::vector<uint8_t>{1, 18, 37});
    fcg::toggleNag(nags, 142);  // better is: beside the others
    CHECK(nags.back() == 142);
}
