// The rules of a game against an engine (#215, mockup M28, boards Main and Variants, points 7, 8 and 11): the Play
// page's rules chips and play.json (a file written before reads chess), what each set of rules turns off and why (one
// function a gate), the counting rule with each variant and Chess960, the pawn games' positions, Chess960's start by
// its number, the engines that play a variant from their options; the catalogue's Fairy-Stockfish (its variants, its
// files' digests, the file a processor takes, what an earlier program's parser reads of it), the offer's words and
// what a system without its build is told.

#include <doctest/doctest.hpp>

#include <filesystem>
#include <fstream>

#include <json.hpp>
#include <study/variant.hpp>

#include "engine_catalogue.hpp"
#include "engine_play.hpp"
#include "i18n.hpp"
#include "play_rating.hpp"
#include "play_rules.hpp"
#include "run.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;
using fcg::test::ScratchDir;
using study::Variant;

namespace {

UciOptionInfo option(std::string name, std::string type, std::vector<std::string> vars = {}) {
    UciOptionInfo o;
    o.name = std::move(name);
    o.type = std::move(type);
    o.vars = std::move(vars);
    return o;
}

CpuFeatures zen5() {
    CpuFeatures c;
    c.arch   = CpuArch::X86_64;
    c.vendor = "AuthenticAMD";
    c.family = 0x1A;
    c.model  = 0x44;
    c.sse3 = c.ssse3 = c.sse41 = c.cx16 = c.lahf = c.sse42 = c.popcnt = true;
    c.avx = c.avx2 = c.fma = c.f16c = c.bmi1 = c.bmi2 = c.lzcnt = c.movbe = true;
    return c;
}

// Fairy-Stockfish 14's release as GitHub gives it: no digest, its files of 2021.
catalogue::Release fairy14() {
    catalogue::Release r;
    r.tag       = "fairy_sf_14";
    r.published = "2021-09-10T16:02:00Z";
    for (const auto& [name, size] :
         std::vector<std::pair<std::string, uint64_t>>{{"fairy-stockfish_x86-64", 2337696},
                                                       {"fairy-stockfish_x86-64-bmi2", 2333632},
                                                       {"fairy-stockfish_x86-64-modern", 2329832},
                                                       {"fairy-stockfish_x86-64.exe", 1735168},
                                                       {"fairy-stockfish-largeboard_x86-64", 2527680},
                                                       {"variants.ini", 24948}})
        r.assets.push_back({name, size, {}, "https://example.invalid/" + name, true});
    return r;
}

}  // namespace

TEST_CASE("play rules: the chips, their names, and play.json; a file written before reads chess") {
    i18n::setLanguage(i18n::Language::English);
    const auto rules = playRules();
    REQUIRE(rules.size() == 9);
    CHECK(rules[0] == Variant::Standard);
    CHECK(rules[1] == Variant::Chess960);
    CHECK(rules[8] == Variant::Crazyhouse);
    CHECK(rulesLabel(Variant::Standard) == "Chess");
    CHECK(rulesLabel(Variant::ThreeCheck) == "Three-check");
    CHECK(rulesTip(Variant::KingOfTheHill).find("Lichess: King of the Hill") != std::string::npos);

    const ScratchDir dir("fcg-play-rules");
    std::ofstream(dir / "play.json") << R"({"engine": "Gaia 4.5.1", "colour": 1})";  // before #215
    auto read = readPlaySettings(dir);
    CHECK(read.rules == Variant::Standard);
    CHECK(read.chess960_number == -1);
    CHECK(read.pawn_game.empty());
    for (const auto r : rules) {
        PlaySettings s;
        s.rules           = r;
        s.chess960_number = 518;
        s.pawn_game       = "three";
        REQUIRE(writePlaySettings(dir, s));
        read = readPlaySettings(dir);
        CHECK(read.rules == r);
        CHECK(read.chess960_number == 518);
        CHECK(read.pawn_game == "three");
    }
    // Fairy-Stockfish's names in the file; one it does not know reads chess.
    PlaySettings s;
    s.rules = Variant::ThreeCheck;
    REQUIRE(writePlaySettings(dir, s));
    {
        std::ifstream in(dir / "play.json");
        CHECK(nlohmann::json::parse(in).at("rules") == "3check");
    }
    std::ofstream(dir / "play.json") << R"({"rules": "makruk"})";
    CHECK(readPlaySettings(dir).rules == Variant::Standard);
}

TEST_CASE("play rules: chess, then three-check, then chess: the way and the opponent chosen for chess as they were") {
    i18n::setLanguage(i18n::Language::English);
    EngineEntry gaia;
    gaia.name        = "Gaia 4.5.1";
    gaia.uci_options = {option("UCI_Chess960", "check")};
    EngineEntry fairy;
    fairy.name        = "Fairy-Stockfish";
    fairy.uci_options = {option("UCI_Variant", "combo", {"chess", "3check", "crazyhouse"})};
    EngineEntry mover;
    mover.name        = "Variant mover";
    mover.uci_options = {option("UCI_Variant", "combo", {"chess", "3check"})};
    const std::vector<EngineEntry> library{gaia, fairy, mover};

    PlaySettings saved;
    saved.engine = "Gaia 4.5.1";
    saved.way    = PlayWay::Human;
    // Chess: the view is the choice.
    auto shown = playView(saved, library);
    CHECK(shown.way == PlayWay::Human);
    CHECK(shown.engine == "Gaia 4.5.1");
    // The Three-check chip: only the rules are kept.
    auto edited  = shown;
    edited.rules = Variant::ThreeCheck;
    keepPlayChoice(saved, shown, edited);
    CHECK(saved.rules == Variant::ThreeCheck);
    CHECK(saved.way == PlayWay::Human);
    CHECK(saved.engine == "Gaia 4.5.1");
    // Under three-check the page shows an engine, the first that plays it, neither of them saved.
    shown = playView(saved, library);
    CHECK(shown.way == PlayWay::Engine);
    CHECK(shown.engine == "Fairy-Stockfish");
    // Another opponent chosen there, and an Elo: the variants' opponent, the Elo the user's.
    edited        = shown;
    edited.engine = "Variant mover";
    edited.elo    = 1600;
    keepPlayChoice(saved, shown, edited);
    CHECK(saved.variant_engine == "Variant mover");
    CHECK(saved.engine == "Gaia 4.5.1");
    CHECK(saved.way == PlayWay::Human);
    CHECK(saved.elo == 1600);
    CHECK(playView(saved, library).engine == "Variant mover");  // found again under a variant
    CHECK(rulesEngine(saved, library)->name == "Variant mover");
    // Back to chess: everything as it was.
    shown        = playView(saved, library);
    edited       = shown;
    edited.rules = Variant::Standard;
    keepPlayChoice(saved, shown, edited);
    CHECK(saved.rules == Variant::Standard);
    CHECK(saved.way == PlayWay::Human);
    CHECK(saved.engine == "Gaia 4.5.1");
    shown = playView(saved, library);
    CHECK(shown.way == PlayWay::Human);
    CHECK(shown.engine == "Gaia 4.5.1");
    // A field another part of the program changed meanwhile stays (the page did not touch it).
    shown       = playView(saved, library);
    edited      = shown;
    saved.count = false;
    keepPlayChoice(saved, shown, edited);
    CHECK_FALSE(saved.count);
    // Chess960: Maia shown off, the chess opponent kept when it plays it.
    saved.rules = Variant::Chess960;
    shown       = playView(saved, library);
    CHECK(shown.way == PlayWay::Engine);
    CHECK(shown.engine == "Gaia 4.5.1");
    // A play.json written before reads the same, the variants' opponent none.
    const ScratchDir dir("fcg-play-rules-view");
    std::ofstream(dir / "play.json") << R"({"engine": "Gaia 4.5.1", "way": "human"})";
    const auto read = readPlaySettings(dir);
    CHECK(read.engine == "Gaia 4.5.1");
    CHECK(read.way == PlayWay::Human);
    CHECK(read.variant_engine.empty());
    CHECK(read.rules == Variant::Standard);
}

TEST_CASE("play rules: the move a game ended at, counted from its start: a position at move 3, a variant's FEN") {
    CHECK(fullMoveAt("", 0) == 1);
    CHECK(fullMoveAt("", 1) == 1);  // after 1.e4: Black's first move
    CHECK(fullMoveAt("", 2) == 2);
    CHECK(fullMoveAt(std::string(chess::constants::STARTPOS), 39) == 20);
    // White to move at move 3: its first move is move 3, Black's reply too.
    const std::string three = "rnbqkbnr/ppp2ppp/3p4/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 0 3 +2+0";
    CHECK(fullMoveAt(three, 0) == 3);
    CHECK(fullMoveAt(three, 1) == 3);
    CHECK(fullMoveAt(three, 2) == 4);
    // Black to move; the standard's three-check form, its checks before the counters.
    CHECK(fullMoveAt("4k3/8/8/8/8/8/8/4K3 b - - 0 12", 0) == 12);
    CHECK(fullMoveAt("4k3/8/8/8/8/8/8/4K3 b - - 0 12", 1) == 13);
    CHECK(fullMoveAt("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 2+3 0 7", 0) == 7);
    CHECK(fullMoveAt("r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R[Pp] w KQkq - 2 3", 0) == 3);
}

TEST_CASE("play rules: what a variant turns off, one gate each, and why; Chess960 only what does not work there") {
    i18n::setLanguage(i18n::Language::English);
    for (const auto r : playRules()) {
        CAPTURE(study::variantName(r));
        const bool lichess = study::lichessVariant(r);
        // The ways of playing: an engine always; the others chess's.
        CHECK(wayOff(r, PlayWay::Engine).empty());
        CHECK(wayOff(r, PlayWay::Human).empty() == (r == Variant::Standard));
        CHECK(wayOff(r, PlayWay::Practical).empty() == !lichess);
        CHECK(wayOff(r, PlayWay::Tactics).empty() == !lichess);
        CHECK(openingsOff(r).empty() == (r == Variant::Standard));
        CHECK(goalOff(r).empty() == (r == Variant::Standard));
        CHECK(handicapOff(r).empty() == (r == Variant::Standard));
        CHECK(hintsOff(r).empty() == !lichess);
        CHECK(remarksOff(r).empty() == !lichess);
        CHECK(pawnGamesOff(r).empty() == (r == Variant::Standard));
    }
    CHECK(wayOff(Variant::Chess960, PlayWay::Human).find("standard games") != std::string::npos);
    CHECK(wayOff(Variant::Crazyhouse, PlayWay::Human) == "Maia learnt from chess games only: not in crazyhouse.");
    CHECK(remarksOff(Variant::Atomic).find("atomic") != std::string::npos);

    // What the rules make of a game's settings: the chess choice kept apart.
    PlaySettings s;
    s.way      = PlayWay::Practical;
    s.openings = Openings::Book;
    s.goal     = PlayGoal::Keep;
    s.handicap = Handicap::Knight;
    s.hints = s.warn = s.remarks = true;
    s.pawn_game                  = "eight";
    auto chess                   = s;
    applyRules(chess);
    CHECK(chess.way == PlayWay::Practical);
    CHECK(chess.openings == Openings::Book);
    auto zh  = s;
    zh.rules = Variant::Crazyhouse;
    applyRules(zh);
    CHECK(zh.way == PlayWay::Engine);
    CHECK(zh.openings == Openings::Own);
    CHECK(zh.goal == PlayGoal::None);
    CHECK(zh.handicap == Handicap::None);
    CHECK_FALSE(zh.hints);
    CHECK_FALSE(zh.warn);
    CHECK_FALSE(zh.remarks);
    CHECK(zh.pawn_game.empty());
    auto c960  = s;
    c960.rules = Variant::Chess960;
    applyRules(c960);
    CHECK(c960.way == PlayWay::Practical);  // works on its positions
    CHECK(c960.openings == Openings::Own);
    CHECK(c960.hints);
    CHECK(c960.remarks);
    CHECK(c960.handicap == Handicap::None);

    // The Board's position for these rules.
    CHECK(boardPositionOff(Variant::Crazyhouse, Variant::Crazyhouse).empty());
    CHECK(boardPositionOff(Variant::Crazyhouse, Variant::Standard).find("chess game") != std::string::npos);
    CHECK(boardPositionOff(Variant::Atomic, Variant::Crazyhouse).find("crazyhouse game") != std::string::npos);
    CHECK(boardPositionOff(Variant::Standard, Variant::Horde).find("Horde") != std::string::npos);
    CHECK(boardPositionOff(Variant::Chess960, Variant::Standard).empty());
}

TEST_CASE("play rules: a variant's game never counts, nor Chess960's; said") {
    i18n::setLanguage(i18n::Language::English);
    CountFacts f;
    f.way       = PlayWay::Engine;
    f.strength  = {1500, 0};
    f.clocks    = {GameClock{900, 10}, GameClock{900, 10}};
    f.start_fen = std::string(chess::constants::STARTPOS);
    CHECK(whyNotCounted(f) == NotCounted::None);
    for (const auto r : playRules()) {
        if (!study::lichessVariant(r)) continue;
        CAPTURE(study::variantName(r));
        auto v      = f;
        v.variant   = r;
        v.start_fen = std::string(study::variantStartFen(r));
        CHECK(whyNotCounted(v) == NotCounted::Variant);
        // Even at full strength: the variant first.
        v.strength = {};
        CHECK(whyNotCounted(v) == NotCounted::Variant);
    }
    auto c960      = f;
    c960.chess960  = true;
    c960.start_fen = chess960Fen(0);
    CHECK(whyNotCounted(c960) == NotCounted::Position);
    c960.start_fen = chess960Fen(518);  // the usual start, but Chess960's rules
    CHECK(whyNotCounted(c960) == NotCounted::Position);
    CHECK(countText(NotCounted::Variant, PlayWay::Engine, 1500, "Fairy-Stockfish").find("variant") !=
          std::string::npos);
    // The Play page's choice: its rules read.
    PlaySettings s;
    s.rules = Variant::Horde;
    CHECK(countFacts(s, {1500, 0}, std::string(study::variantStartFen(Variant::Horde)), false).variant ==
          Variant::Horde);
    KeptGame kept;
    kept.variant = Variant::Atomic;
    CHECK(countFacts(kept).variant == Variant::Atomic);
    CHECK(countGame(kept, true) == NotCounted::Variant);
    CHECK_FALSE(kept.counted);
}

TEST_CASE("play rules: the pawn games, legal positions of chess named plainly; Chess960's start by its number") {
    i18n::setLanguage(i18n::Language::English);
    REQUIRE(pawnGames().size() >= 4);
    for (const auto& p : pawnGames()) {
        CAPTURE(p.id);
        CHECK(std::string(p.name).size() > 5);
        CHECK(pawnGame(p.id) == &p);
        const auto board = study::VariantBoard::fromFen(p.fen, Variant::Standard);
        REQUIRE(board);
        // Kings and pawns only, from their usual ranks, White to move, no castling.
        for (const int kind : {study::KNIGHT, study::BISHOP, study::ROOK, study::QUEEN})
            CHECK((board->pieces(0, kind) | board->pieces(1, kind)) == 0);
        CHECK(board->pieces(0, study::PAWN) != 0);
        CHECK((board->pieces(0, study::PAWN) & ~0x000000000000FF00ULL) == 0);
        CHECK((board->pieces(1, study::PAWN) & ~0x00FF000000000000ULL) == 0);
        CHECK(board->sideToMove() == study::WHITE_SIDE);
        CHECK(board->castlingRook(0, true) < 0);
        CHECK(!board->end().over());
    }
    CHECK(pawnGame("eight")->fen == std::string("4k3/pppppppp/8/8/8/8/PPPPPPPP/4K3 w - - 0 1"));
    CHECK(pawnGame("none") == nullptr);

    CHECK(chess960Number(518, 7) == 518);
    CHECK(chess960Number(-1, 7) == 7);
    CHECK(chess960Number(-1, 960 + 5) == 5);
    CHECK(chess960Number(-1, -3) == 957);
    CHECK(chess960Text(518) == "Chess960 · position 518");
    CHECK(chess960Text(-1) == "Chess960 · a position at random");
    CHECK(rulesStartFen(Variant::Chess960, 518) == chess960Fen(518));
    CHECK(rulesStartFen(Variant::Chess960, 0) == chess960Fen(0));
    CHECK(rulesStartFen(Variant::Standard, 0) == std::string(chess::constants::STARTPOS));
    CHECK(rulesStartFen(Variant::Horde, -1) == std::string(study::variantStartFen(Variant::Horde)));
}

TEST_CASE("play rules: the engines that play a variant, from the options they announced; the others greyed, why") {
    i18n::setLanguage(i18n::Language::English);
    EngineEntry gaia;
    gaia.name        = "Gaia 4.5.1";
    gaia.uci_options = {option("UCI_Chess960", "check"), option("UCI_Elo", "spin")};
    EngineEntry plain;
    plain.name        = "Plain";
    plain.uci_options = {option("Hash", "spin")};
    EngineEntry fairy;
    fairy.name        = "Fairy-Stockfish";
    fairy.uci_options = {option("UCI_Chess960", "check"),
                         option("UCI_Variant", "combo",
                                {"3check", "5check", "antichess", "atomic", "chess", "crazyhouse", "horde",
                                 "kingofthehill", "racingkings", "makruk"})};
    for (const auto r : playRules()) {
        CAPTURE(study::variantName(r));
        CHECK(enginePlays(fairy, r));
        CHECK(enginePlaysText(fairy, r).empty());
        CHECK(enginePlays(gaia, r) == !study::lichessVariant(r));
        CHECK(enginePlays(plain, r) == (r == Variant::Standard));
    }
    CHECK(enginePlaysText(gaia, Variant::ThreeCheck) == "Gaia 4.5.1 plays chess and Chess960 only");
    CHECK(enginePlaysText(plain, Variant::Chess960) == "Plain plays chess only");
    EngineEntry few = fairy;
    few.uci_options = {option("UCI_Variant", "combo", {"chess", "crazyhouse"})};
    CHECK(enginePlaysText(few, Variant::Atomic) ==
          "Fairy-Stockfish does not play atomic: its UCI_Variant setting does not offer it");
}

TEST_CASE(
    "play rules: Fairy-Stockfish in the catalogue, its variants, its files' digests, the file a processor "
    "takes") {
    i18n::setLanguage(i18n::Language::English);
    const auto& c     = catalogue::builtInCatalogue();
    const auto* fairy = c.find("fairy-stockfish");
    REQUIRE(fairy);
    CHECK(fairy->licence == "GPL-3.0");
    CHECK(fairy->repo == "fairy-stockfish/Fairy-Stockfish");
    for (const auto r : playRules()) CHECK(fairy->plays(study::uciVariantName(r)) == study::lichessVariant(r));
    CHECK(catalogueEngineFor(c, Variant::Crazyhouse) == fairy);
    CHECK(catalogueEngineFor(c, Variant::Chess960) == nullptr);
    CHECK(fairy->files.count("macos-arm64") == 0);
    CHECK(fairy->files.count("macos-x64") == 0);
    REQUIRE(fairy->digests.size() == 6);
    // The other engines have no variant: chess engines in the picker, as before.
    for (const auto& e : c.engines)
        if (e.id != "fairy-stockfish") CHECK(e.variants.empty());

    // Its latest proper release, the side release for Xiangqi left out by the tag; the digest the catalogue carries.
    auto xq         = fairy14();
    xq.tag          = "fairy_sf_14_0_1_xq";
    xq.published    = "2021-11-19T15:05:46Z";
    const auto pick = catalogue::pickBuild(*fairy, {xq, fairy14()}, zen5(), std::vector<std::string>{"linux-x64"});
    REQUIRE(!pick.choices.empty());
    CHECK(pick.choices.front().tag == "fairy_sf_14");
    CHECK(pick.choices.front().version == "14");
    CHECK(pick.choices.front().asset.name == "fairy-stockfish_x86-64-bmi2");
    CHECK(pick.choices.front().asset.sha256 == "9c8ff22d7474100cf067a8f2a83b278619369997aa9d0e69284c465f160e3419");
    CHECK(pick.newer.empty());
    // A file the catalogue has no digest for keeps GitHub's (none): its size checked then, as before.
    auto later      = fairy14();
    later.tag       = "fairy_sf_15";
    const auto next = catalogue::pickBuild(*fairy, {later}, zen5(), std::vector<std::string>{"linux-x64"});
    REQUIRE(!next.choices.empty());
    CHECK(next.choices.front().asset.sha256.empty());
    // A Mac: no build.
    const auto mac = catalogue::pickBuild(*fairy, {fairy14()}, zen5(), std::vector<std::string>{"macos-arm64"});
    CHECK(mac.error == catalogue::PickError::NoPlatform);
    CHECK(noBuildText(*fairy).find("No build of Fairy-Stockfish is published for this system") != std::string::npos);
    CHECK(variantOfferText(*fairy, Variant::ThreeCheck, 2333632, true) ==
          "Fairy-Stockfish plays three-check: download it (2.3 MB, GPL-3.0)?");
    CHECK(variantOfferText(*fairy, Variant::ThreeCheck, 0, false).find("package manager") != std::string::npos);
}

TEST_CASE("play rules: what a program before the variants reads of the catalogue: Fairy-Stockfish, a chess engine") {
    // An earlier program's parser reads an engine's id, name, repo, licence, tag, licence_from and files, refusing the
    // whole catalogue for an unknown platform or need; it leaves the other keys aside. The entry, its new keys taken
    // out, reads as one of those engines, and its keys are only those.
    std::ifstream in(test::sourcePath() / "gui" / "assets" / "engines.json", std::ios::binary);
    REQUIRE(in);
    auto j = nlohmann::json::parse(in);
    for (auto& e : j.at("engines")) {
        e.erase("variants");
        e.erase("digests");
        for (const auto& [key, value] : e.items()) {
            CAPTURE(key);
            CHECK((key == "id" || key == "name" || key == "repo" || key == "licence" || key == "tag" ||
                   key == "licence_from" || key == "files"));
        }
    }
    const auto old = catalogue::parseCatalogue(j.dump());
    REQUIRE(old);
    CHECK(old->engines.size() == catalogue::builtInCatalogue().engines.size());
    REQUIRE(old->find("fairy-stockfish"));
    CHECK(old->find("fairy-stockfish")->variants.empty());
    // Its files are those of the platforms and needs an earlier program knows.
    for (const auto& [platform, files] : old->find("fairy-stockfish")->files) {
        CHECK((platform == "linux-x64" || platform == "windows-x64"));
        for (const auto& f : files)
            CHECK((f.needs == "x86-64" || f.needs == "sse41-popcnt" || f.needs == "v3-fastpext"));
    }
    // A variant or a digest that cannot be read is left out, the engine kept.
    auto bad                             = nlohmann::json::parse(j.dump());
    bad.at("engines").back()["variants"] = {"3check", 5, "Not An Id"};
    bad.at("engines").back()["digests"]  = {{{"tag", "fairy_sf_14"}, {"asset", "x"}, {"size", 1}, {"sha256", "no"}}};
    const auto partly                    = catalogue::parseCatalogue(bad.dump());
    REQUIRE(partly);
    REQUIRE(partly->find("fairy-stockfish"));
    CHECK(partly->find("fairy-stockfish")->variants == std::vector<std::string>{"3check"});
    CHECK(partly->find("fairy-stockfish")->digests.empty());
}
