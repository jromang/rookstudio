// A variant's game in PGN (#215): its Variant tag, its FEN tag, its moves read and written by its rules; what is
// written reads back to the same tree, and what was read is written again the same. And Lichess's own games, when
// FCG_LICHESS_VARIANT_PGN names files of them: every move legal, written as Lichess writes it, every end the rules see
// the one Lichess gave.

#include <doctest/doctest.hpp>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include <study/game_tree.hpp>
#include <study/import.hpp>
#include <study/pgn_reader.hpp>
#include <study/pgn_writer.hpp>
#include <study/variant.hpp>

using namespace fcg;
using namespace fcg::study;

namespace {

std::vector<std::string> ucis(const ReplayGame& game, Variant variant) {
    std::vector<std::string> out;
    auto b = variantBoardAt(game, variant, 0);
    for (const auto& m : game.moves) {
        out.push_back(variantUci(b, m.move));
        b.play(m.move);
    }
    return out;
}

std::string written(const GameTree& tree, Variant variant) {
    PgnWriteOptions options;
    options.variant = variant;
    return writePgnGame(tree, options);
}

// Read, written, read again: the same moves; written again: the same text.
void roundTrip(const std::string& pgn, Variant variant) {
    const auto first = readPgnGame(pgn, true);
    REQUIRE(first.tree.has_value());
    CHECK_MESSAGE(first.error.empty(), first.error);
    CHECK(first.variant == variant);
    const auto text   = written(*first.tree, variant);
    const auto second = readPgnGame(text, true);
    REQUIRE(second.tree.has_value());
    CHECK_MESSAGE(second.error.empty(), second.error, "\n", text);
    CHECK(second.variant == variant);
    CHECK(ucis(second.tree->main, variant) == ucis(first.tree->main, variant));
    CHECK(second.tree->variations.size() == first.tree->variations.size());
    CHECK(written(*second.tree, variant) == text);
}

}  // namespace

TEST_CASE("variant PGN: a three-check game, its Variant tag and its checks, read and written back") {
    const std::string pgn = R"([Event "Casual Three-check game"]
[Site "https://lichess.org/abcdefgh"]
[Date "2026.12.11"]
[Round "-"]
[White "A"]
[Black "B"]
[Result "1-0"]
[Variant "Three-check"]

1. e4 e5 2. Nf3 Nc6 3. Bc4 Nf6 4. Ng5 d5 5. exd5 Nxd5 6. Nxf7 Kxf7 7. Qf3+ Ke6 8. Nc3 { Two checks to go. }
8... Ncb4 (8... Qg5 9. Bxd5+) 9. Bxd5+ Nxd5 10. Qf7+ 1-0
)";
    const auto read       = readPgnGame(pgn, true);
    REQUIRE(read.tree.has_value());
    CHECK(read.error.empty());
    CHECK(read.variant == Variant::ThreeCheck);
    CHECK_FALSE(read.chess960);
    const auto& game = read.tree->main;
    REQUIRE(game.moves.size() == 19);
    // The third check ends the game: written "#" as Lichess writes it, the position's end the third check.
    const auto end = variantBoardAt(game, Variant::ThreeCheck, 19);
    CHECK(end.checksGiven(WHITE_SIDE) == 3);
    CHECK(end.end() == GameEnd{Outcome::WhiteWins, EndReason::ThirdCheck});
    CHECK(end.fen() == "r1bq1b1r/ppp2Qpp/4k3/3np3/8/2N5/PPPP1PPP/R1B1K2R b KQ - 1 10 +3+0");
    const auto text = written(*read.tree, Variant::ThreeCheck);
    CHECK(text.find("[Variant \"Three-check\"]") != std::string::npos);
    CHECK(text.find("[FEN") == std::string::npos);  // the variant's own start
    CHECK_MESSAGE(text.find("10. Qf7#") != std::string::npos, text);
    CHECK(text.find("7. Qf3+ Ke6") != std::string::npos);
    roundTrip(pgn, Variant::ThreeCheck);
}

TEST_CASE("variant PGN: a crazyhouse game, its drops read as both spellings, written as Lichess writes them") {
    // The mockup's opening (board "Variants"), then drops: a pawn's as "@d6" and as "P@e3".
    const std::string pgn = R"([Event "?"]
[Site "?"]
[Date "????.??.??"]
[Round "-"]
[White "?"]
[Black "?"]
[Result "*"]
[Variant "crazyhouse"]

1. e4 e5 2. Nf3 Nc6 3. Bc4 Nf6 4. Ng5 d5 5. exd5 Nxd5 6. Nxf7 Kxf7 7. Qf3+ Ke6 8. Nc3 @d6 (8... N@d4 9. Qe4)
9. P@e3 *
)";
    const auto read       = readPgnGame(pgn, true);
    REQUIRE(read.tree.has_value());
    CHECK(read.error.empty());
    CHECK(read.variant == Variant::Crazyhouse);
    const auto& game = read.tree->main;
    REQUIRE(game.moves.size() == 17);
    CHECK(isDrop(game.moves[15].move));
    CHECK(dropKind(game.moves[15].move) == PAWN);
    CHECK(isDrop(game.moves[16].move));
    // Before the drops: the knight taken on f7 in Black's reserve, the pawns in White's (the mockup's 97 moves of
    // Black, 65 of them drops).
    const auto before = variantBoardAt(game, Variant::Crazyhouse, 15);
    CHECK(before.fen() == "r1bq1b1r/ppp3pp/2n1k3/3np3/2B5/2N2Q2/PPPP1PPP/R1B1K2R[PPpn] b KQ - 3 8");
    const auto moves = before.legalMoves();
    CHECK(moves.size() == 97);
    CHECK(std::count_if(moves.begin(), moves.end(), [](chess::Move m) { return isDrop(m); }) == 65);
    const auto text = written(*read.tree, Variant::Crazyhouse);
    CHECK(text.find("[Variant \"Crazyhouse\"]") != std::string::npos);
    CHECK_MESSAGE(text.find("8. Nc3 P@d6 (8... N@d4 9. Qe4) 9. P@e3 *") != std::string::npos, text);
    roundTrip(pgn, Variant::Crazyhouse);
}

TEST_CASE("variant PGN: horde and racing kings carry their start in a FEN tag, as Lichess writes them") {
    for (const auto variant : {Variant::Horde, Variant::RacingKings}) {
        CAPTURE(variantName(variant));
        GameTree tree;
        tree.main.headers   = {{"Variant", std::string(variantName(variant))}};
        tree.main.start_fen = std::string(variantStartFen(variant));
        auto board          = VariantBoard(variant);
        for (int i = 0; i < 6; ++i) {
            const auto moves = board.legalMoves();
            REQUIRE_FALSE(moves.empty());
            ReplayMove m;
            m.move  = moves[moves.size() / 2];
            m.mover = board.sideToMoveColor();
            m.san   = variantSan(board, m.move);
            tree.main.moves.push_back(m);
            board.play(m.move);
        }
        const auto text = written(tree, variant);
        CHECK(text.find("[SetUp \"1\"]") != std::string::npos);
        CHECK(text.find("[FEN \"" + std::string(variantStartFen(variant)) + "\"]") != std::string::npos);
        roundTrip(text, variant);
    }
    // A game of standard chess's start in antichess: no castling, no FEN tag.
    GameTree tree;
    tree.main.start_fen = std::string(variantStartFen(Variant::Antichess));
    const auto text     = written(tree, Variant::Antichess);
    CHECK(text.find("[FEN") == std::string::npos);
    CHECK(text.find("[Variant \"Antichess\"]") != std::string::npos);
}

TEST_CASE("variant PGN: every variant's game from a position, its moves, notes and variations, read back the same") {
    struct Case {
        Variant variant;
        const char* fen;
    };
    const Case cases[] = {
        {Variant::ThreeCheck, "r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 3 3 +1+0"},
        {Variant::KingOfTheHill, "r1b1r1k1/ppp2ppp/5n2/2bP4/8/2N2PK1/PPPB2PP/R4B1R b - - 4 12"},
        {Variant::RacingKings, "8/8/8/8/2k5/8/1rbnNBR1/qr1n1BKQ w - - 4 5"},
        {Variant::Horde, "rnbqkbnr/pppppppp/8/1PP2PP1/PPPPPPPP/PPPPPPPP/PPPPPPPP/PPPPPPPP w kq - 0 1"},
        {Variant::Antichess, "rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w - - 0 2"},
        {Variant::Atomic, "rnbqkb1r/pppppppp/5n2/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 1 2"},
        {Variant::Crazyhouse, "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R[Pp] w KQkq - 2 3"},
    };
    for (const auto& c : cases) {
        CAPTURE(variantName(c.variant));
        GameTree tree;
        tree.main.headers   = {{"Event", "Test"}, {"Variant", std::string(variantName(c.variant))}};
        tree.main.start_fen = c.fen;
        tree.main.result    = "*";
        auto board          = *VariantBoard::fromFen(c.fen, c.variant);
        // Ten moves of the game, each the last of the list but one, a comment on the third, a variation on the fifth.
        for (int i = 0; i < 10; ++i) {
            const auto moves = board.legalMoves();
            if (moves.empty()) break;
            ReplayMove m;
            m.move  = moves[moves.size() > 1 ? moves.size() - 2 : 0];
            m.mover = board.sideToMoveColor();
            m.san   = variantSan(board, m.move);
            if (i == 2) m.notes.after = "A comment.";
            if (i == 4 && moves.size() > 1) {
                Variation v;
                v.parent = -1;
                v.from   = i;
                ReplayMove alt;
                alt.move  = moves.front();
                alt.mover = board.sideToMoveColor();
                alt.san   = variantSan(board, alt.move);
                v.moves.push_back(alt);
                tree.variations.push_back(v);
            }
            tree.main.moves.push_back(m);
            board.play(m.move);
        }
        const auto text = written(tree, c.variant);
        CHECK(text.find("[FEN \"" + std::string(c.fen) + "\"]") != std::string::npos);
        roundTrip(text, c.variant);
    }
}

TEST_CASE("variant PGN: a move the variant does not allow ends the line; a FEN of another variant is no game") {
    // Antichess: a capture is compulsory, 2.Nf3 is not one.
    const auto read = readPgnGame("[Variant \"Antichess\"]\n\n1. e4 d5 2. Nf3 *\n", true);
    REQUIRE(read.tree.has_value());
    CHECK(read.tree->main.moves.size() == 2);
    CHECK(read.error == "illegal move Nf3");
    // King of the hill: nothing after a king reaches the centre.
    const auto koth =
        readPgnGame("[Variant \"King of the Hill\"]\n\n1. e3 e6 2. Ke2 Ke7 3. Kd3 Kd6 4. Kd4 Kc6 *\n", true);
    REQUIRE(koth.tree.has_value());
    CHECK(koth.tree->main.moves.size() == 7);
    // Horde without its pawns is no horde position.
    const auto horde = readPgnGame(
        "[Variant \"Horde\"]\n[SetUp \"1\"]\n[FEN \"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\"]\n\n*\n",
        true);
    CHECK_FALSE(horde.tree.has_value());
    CHECK(horde.error == "the FEN tag is no position of Horde");
    // A variant read in its other spelling is written in Lichess's.
    const auto koth2 = readPgnGame("[Variant \"koth\"]\n\n1. e4 *\n", true);
    REQUIRE(koth2.tree.has_value());
    CHECK(koth2.variant == Variant::KingOfTheHill);
    CHECK(written(*koth2.tree, koth2.variant).find("[Variant \"King of the Hill\"]") != std::string::npos);
}

TEST_CASE("variant PGN: standard chess and Chess960 as before, an unknown Variant tag read as chess") {
    const auto chess = readPgnGame("[Variant \"Standard\"]\n\n1. e4 e5 2. Nf3 *\n", true);
    REQUIRE(chess.tree.has_value());
    CHECK(chess.variant == Variant::Standard);
    CHECK_FALSE(chess.chess960);
    const auto frc = readPgnGame(
        "[Variant \"Chess960\"]\n[SetUp \"1\"]\n[FEN "
        "\"bqnb1rkr/pp3ppp/3ppn2/2p5/5P2/P2P4/NPP1P1PP/BQ1BNRKR w HFhf - 2 9\"]\n\n9. g3 *\n",
        true);
    REQUIRE(frc.tree.has_value());
    CHECK(frc.chess960);
    CHECK(frc.variant == Variant::Chess960);
    const auto other = readPgnGame("[Variant \"Suicide\"]\n\n1. e4 *\n", true);
    REQUIRE(other.tree.has_value());
    CHECK(other.variant == Variant::Standard);
    CHECK(other.tree->main.moves.size() == 1);
    // Not asked for the variants, the reader reads chess as before: a crazyhouse game stops at its first drop.
    const std::string zh = "[Variant \"Crazyhouse\"]\n\n1. e4 d5 2. exd5 Qxd5 3. P@e4 *\n";
    const auto as_chess  = readPgnGame(zh);
    REQUIRE(as_chess.tree.has_value());
    CHECK(as_chess.variant == Variant::Standard);
    CHECK(as_chess.tree->main.moves.size() == 4);
    CHECK(as_chess.error == "illegal move P@e4");
    CHECK(readPgnGame(zh, true).tree->main.moves.size() == 5);
}

TEST_CASE("variant PGN: a variant's game played and edited in its tree") {
    GameTree tree;
    tree.main.start_fen = std::string(variantStartFen(Variant::Crazyhouse));
    const auto play     = [&](int line, int ply, const char* san) {
        const auto board = variantBoardAt(lineOf(tree, line), Variant::Crazyhouse, ply);
        const auto move  = parseVariantSan(board, san);
        REQUIRE(move.has_value());
        return playInTree(tree, Variant::Crazyhouse, line, ply, *move);
    };
    auto at = play(-1, 0, "e4");
    at      = play(at.first, at.second, "d5");
    at      = play(at.first, at.second, "exd5");
    at      = play(at.first, at.second, "Qxd5");
    // A drop as a variation of 3.Nc3.
    const auto main = play(at.first, at.second, "Nc3");
    const auto var  = play(-1, 4, "P@e4");
    CHECK(main == std::pair{-1, 5});
    CHECK(var == std::pair{0, 5});
    CHECK(tree.variations[0].moves.front().san == "P@e4");
    CHECK(variantBoardAt(lineOf(tree, 0), Variant::Crazyhouse, 5).fen() ==
          "rnb1kbnr/ppp1pppp/8/3q4/4P3/8/PPPP1PPP/RNBQKBNR[p] b KQkq - 1 3");
    // The game starts after its second move: the FEN tag of a crazyhouse position, the reserve in it.
    CHECK(startGameAt(tree, Variant::Crazyhouse, 3));
    CHECK(tree.main.start_fen == "rnbqkbnr/ppp1pppp/8/3P4/8/8/PPPP1PPP/RNBQKBNR[P] b KQkq - 0 2");
    CHECK(tree.main.moves.size() == 2);
}

// Lichess's monthly databases of its variants (CC0, database.lichess.org), when FCG_LICHESS_VARIANT_PGN names some of
// their files (separated by ':'): every game read without a damaged one, every move legal and written as Lichess
// writes it, no end of the rules before the last move, and the end the rules see at the last one the result Lichess
// gave; each game written and read back the same.
TEST_CASE("variant PGN: Lichess's games, when FCG_LICHESS_VARIANT_PGN names files of them") {
    const char* files = std::getenv("FCG_LICHESS_VARIANT_PGN");
    if (!files || !*files) {
        MESSAGE("FCG_LICHESS_VARIANT_PGN names no file of Lichess's variant games: skipped");
        return;
    }
    const std::size_t most = std::getenv("FCG_LICHESS_VARIANT_MOST")
                                 ? std::stoull(std::getenv("FCG_LICHESS_VARIANT_MOST"))
                                 : static_cast<std::size_t>(-1);
    std::stringstream list(files);
    for (std::string path; std::getline(list, path, ':');) {
        if (path.empty()) continue;
        std::ifstream in(path, std::ios::binary);
        REQUIRE_MESSAGE(in.good(), path);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::size_t games = 0, damaged = 0, plies = 0, san_differ = 0, early = 0, ended = 0, agree = 0, round_trip = 0,
                    sure_draw = 0, unclaimed = 0;
        std::map<std::string, std::size_t> reasons;
        std::vector<std::string> examples;
        const auto note = [&](std::string what) {
            if (examples.size() < 12) examples.push_back(std::move(what));
        };
        double read_seconds = 0;
        for (const auto game_text : splitGames(text)) {
            if (games >= most) break;
            ++games;
            const auto start = std::chrono::steady_clock::now();
            const auto read  = readPgnGame(game_text, true);
            read_seconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            const auto site = read.tree ? read.tree->main.header("Site") : std::string();
            if (!read.tree || !read.error.empty() || !lichessVariant(read.variant)) {
                ++damaged;
                note("damaged " + site + ": " + read.error);
                continue;
            }
            const auto& game = read.tree->main;
            auto board       = variantBoardAt(game, read.variant, 0);
            std::vector<uint64_t> keys;
            bool stopped = false;
            for (std::size_t i = 0; i < game.moves.size(); ++i) {
                const auto& m = game.moves[i];
                if (const auto e = gameEnd(board, keys); e.over()) {
                    // A threefold repetition is the player's claim on Lichess, made for him unless he turned it
                    // off: a game may go on after one, never after a fifth.
                    if (e.reason == EndReason::Repetition && repetitions(board.key(), keys) < 5) {
                        ++unclaimed;
                        keys.push_back(board.key());
                        board.play(m.move);
                        ++plies;
                        continue;
                    }
                    ++early;
                    note("ended before its move " + std::to_string(i + 1) + " " + m.san + " (" +
                         std::string(endReasonText(e.reason)) + ") " + site);
                    stopped = true;
                    break;
                }
                if (const auto san = variantSan(board, m.move); san != m.san) {
                    ++san_differ;
                    note("SAN " + san + " written " + m.san + " " + site);
                }
                keys.push_back(board.key());
                board.play(m.move);
                ++plies;
            }
            if (stopped) continue;
            if (const auto e = gameEnd(board, keys);
                e.over() && !(e.reason == EndReason::Repetition && game.result != "1/2-1/2")) {
                ++ended;
                ++reasons[std::string(endReasonText(e.reason))];
                if (e.result() == game.result)
                    ++agree;
                else
                    note("ends by " + std::string(endReasonText(e.reason)) + " " + std::string(e.result()) +
                         ", Lichess gave " + game.result + " (" + game.header("Termination") + ") " + site);
            } else if (game.result == "1/2-1/2" && game.header("Termination") == "Normal") {
                ++sure_draw;  // agreed, or claimed
            }
            // Written and read back.
            const auto text2 = written(*read.tree, read.variant);
            const auto again = readPgnGame(text2, true);
            if (!again.tree || !again.error.empty() ||
                ucis(again.tree->main, read.variant) != ucis(game, read.variant) ||
                written(*again.tree, read.variant) != text2) {
                ++round_trip;
                note("round trip " + site);
            }
        }
        std::string why;
        for (const auto& [reason, n] : reasons) why += " " + reason + " " + std::to_string(n) + ";";
        MESSAGE(path, ": ", games, " games, ", plies, " plies; damaged ", damaged, ", SAN differing ", san_differ,
                ", ended before their last move ", early, " (threefold repetitions not claimed ", unclaimed,
                "), round trips failed ", round_trip, "; ended on the board ", ended, " (agreeing with Lichess ", agree,
                ":", why, "), other draws ", sure_draw, "; read at ",
                read_seconds > 0 ? static_cast<std::size_t>(static_cast<double>(games) / read_seconds) : 0,
                " games a second");
        for (const auto& e : examples) MESSAGE("  ", e);
        CHECK(damaged == 0);
        CHECK(san_differ == 0);
        CHECK(early == 0);
        CHECK(ended == agree);
        CHECK(round_trip == 0);
    }
}
