// The moves said aloud (#250, mockup M29): a move and its position made the ids of the clips said, in each case
// (pieces, their disambiguation, pawns, en passant, promotions, castling in chess and Chess960, check, mate), every id
// one the phrasebook and the packs have; the end and the clock; who is said where; the settings read and written; a
// pack's index read, damaged ones refused; the French packs decoded, a sentence made of their clips; the sentences
// said one after the other through SDL's disk audio driver, a file in place of a sound device: nothing is played aloud,
// the test machine has no one to hear it.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <set>
#include <sstream>

#include <SDL3/SDL_hints.h>

#include "appearance.hpp"
#include "sound.hpp"
#include "voice.hpp"
#include "voice_pack.hpp"

#include "test_support.hpp"

using namespace fcg;
using Ids = std::vector<std::string>;

namespace {

// The clips of `uci` played in `fen`, its SAN checked to be the one the clips follow.
Ids said(const std::string& fen, const std::string& uci, const std::string& san, bool chess960 = false) {
    const chess::Board board(fen, chess960);
    const auto move = chess::uci::uciToMove(board, uci);
    CHECK(chess::uci::moveToSan(board, move) == san);
    const auto ids = voice::moveClips(board, move);
    // Every id one the packs have.
    const auto all = voice::allClipIds();
    for (const auto& id : ids) CHECK_MESSAGE(std::find(all.begin(), all.end(), id) != all.end(), id);
    return ids;
}

nlohmann::json phrasebook() {
    std::ifstream in(test::sourcePath() / "tools" / "voices" / "phrasebook.json");
    REQUIRE_MESSAGE(in.good(), "tools/voices/phrasebook.json is missing");
    return nlohmann::json::parse(in);
}

constexpr const char* START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

}  // namespace

TEST_CASE("voice: a piece's move, its capture and its disambiguation as the SAN has it") {
    CHECK(said(START, "g1f3", "Nf3") == Ids{"piece.N", "sq.f3.end"});
    CHECK(said("rnbqkbnr/pppp1ppp/8/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 0 2", "f3e5", "Nxe5") ==
          Ids{"piece.N", "takes", "sq.e5.end"});
    // By file: the two knights reach d2.
    CHECK(said("rnbqkbnr/ppp1pppp/8/8/8/5N2/PPP1PPPP/RNBQKB1R w KQkq - 0 1", "b1d2", "Nbd2") ==
          Ids{"piece.N", "file.b", "sq.d2.end"});
    // By rank: two rooks on the a-file.
    CHECK(said("4k3/8/8/R7/8/8/8/R3K3 w - - 0 1", "a1a3", "R1a3") == Ids{"piece.R", "rank.1", "sq.a3.end"});
    // By both: three queens reach e1.
    CHECK(said("1k6/8/8/8/4Q2Q/8/8/K6Q w - - 0 1", "h4e1", "Qh4e1") == Ids{"piece.Q", "file.h", "rank.4", "sq.e1.end"});
    // Two knights on the first rank, a capture by one of two rooks.
    CHECK(said("4k3/8/8/3p4/8/8/8/1N1NK3 w - - 0 1", "b1c3", "Nbc3") == Ids{"piece.N", "file.b", "sq.c3.end"});
    CHECK(said("4k3/8/8/3p4/8/8/8/R2RK3 w - - 0 1", "d1d5", "Rxd5") == Ids{"piece.R", "takes", "sq.d5.end"});
    CHECK(said("4k3/8/8/R2p4/8/8/8/3RK3 w - - 0 1", "a5d5", "Raxd5") == Ids{"piece.R", "file.a", "takes", "sq.d5.end"});
    // The king is never told apart.
    CHECK(said("4k3/8/8/8/8/8/8/4K3 w - - 0 1", "e1d2", "Kd2") == Ids{"piece.K", "sq.d2.end"});
}

TEST_CASE("voice: a pawn by its square, its capture by its file, en passant and promotions") {
    CHECK(said(START, "e2e4", "e4") == Ids{"sq.e4.end"});
    CHECK(said("rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2", "e4d5", "exd5") ==
          Ids{"file.e", "takes", "sq.d5.end"});
    CHECK(said("rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3", "e5f6", "exf6") ==
          Ids{"file.e", "takes", "sq.f6.mid", "en_passant.end"});
    CHECK(said("8/P6k/8/8/8/8/8/K7 w - - 0 1", "a7a8q", "a8=Q") == Ids{"sq.a8.mid", "promo.Q.end"});
    CHECK(said("8/P6k/8/8/8/8/8/K7 w - - 0 1", "a7a8n", "a8=N") == Ids{"sq.a8.mid", "promo.N.end"});
    // Taking, promoting and giving check: every clip but the last said inside the sentence.
    CHECK(said("1n5k/P7/8/8/8/8/8/K7 w - - 0 1", "a7b8q", "axb8=Q+") ==
          Ids{"file.a", "takes", "sq.b8.mid", "promo.Q.mid", "check"});
    CHECK(said("1n5k/P7/8/8/8/8/8/K7 w - - 0 1", "a7b8r", "axb8=R+") ==
          Ids{"file.a", "takes", "sq.b8.mid", "promo.R.mid", "check"});
}

TEST_CASE("voice: castling in chess and in Chess960, with check") {
    const char* both = "r3k2r/pppppppp/8/8/8/8/PPPPPPPP/R3K2R w KQkq - 0 1";
    CHECK(said(both, "e1g1", "O-O") == Ids{"castle_short.end"});
    CHECK(said(both, "e1c1", "O-O-O") == Ids{"castle_long.end"});
    CHECK(said("5k2/8/8/8/8/8/8/4K2R w K - 0 1", "e1g1", "O-O+") == Ids{"castle_short.mid", "check"});
    // Chess960: the king on b1 between its rooks, the move written as the king taking its rook.
    const char* frc = "rk5r/pppppppp/8/8/8/8/PPPPPPPP/RK5R w HAha - 0 1";
    CHECK(said(frc, "b1h1", "O-O", true) == Ids{"castle_short.end"});
    CHECK(said(frc, "b1a1", "O-O-O", true) == Ids{"castle_long.end"});
    // A king already on its castled square: its rook alone moves.
    CHECK(said("1r4kr/pppppppp/8/8/8/8/PPPPPPPP/1R4KR w HBhb - 0 1", "g1h1", "O-O", true) == Ids{"castle_short.end"});
}

TEST_CASE("voice: check and mate end the sentence") {
    CHECK(said("rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2", "f1b5", "Bb5+") ==
          Ids{"piece.B", "sq.b5.mid", "check"});
    CHECK(said("rnbqkbnr/pppp1ppp/8/4p3/6P1/5P2/PPPPP2P/RNBQKBNR b KQkq g3 0 2", "d8h4", "Qh4#") ==
          Ids{"piece.Q", "sq.h4.mid", "mate"});
    CHECK(said("r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4", "h5f7", "Qxf7#") ==
          Ids{"piece.Q", "takes", "sq.f7.mid", "mate"});
    CHECK(said("4k3/8/8/8/8/8/8/R3K3 w Q - 0 1", "e1c1", "O-O-O") == Ids{"castle_long.end"});
    CHECK(said("4k3/8/8/8/8/8/8/R3K3 w Q - 0 1", "a1a8", "Ra8+") == Ids{"piece.R", "sq.a8.mid", "check"});
}

TEST_CASE("voice: the game's end, its result then its reason, and the position's own") {
    using voice::Reason;
    CHECK(voice::endClips("1-0", Reason::Resignation) == Ids{"black_resigns", "white_wins"});
    CHECK(voice::endClips("0-1", Reason::Resignation) == Ids{"white_resigns", "black_wins"});
    CHECK(voice::endClips("0-1", Reason::Time) == Ids{"white_time", "black_wins"});
    CHECK(voice::endClips("1-0", Reason::Checkmate) == Ids{"white_wins"});
    CHECK(voice::endClips("1-0", Reason::Other) == Ids{"white_wins"});
    CHECK(voice::endClips("1/2-1/2", Reason::Repetition) == Ids{"repetition"});
    CHECK(voice::endClips("1/2-1/2", Reason::FiftyMoves) == Ids{"fifty"});
    CHECK(voice::endClips("1/2-1/2", Reason::Material) == Ids{"material"});
    CHECK(voice::endClips("1/2-1/2", Reason::Agreement) == Ids{"agreed"});
    CHECK(voice::endClips("1/2-1/2", Reason::Stalemate) == Ids{"stalemate"});
    CHECK(voice::endClips("1/2-1/2", Reason::Time) == Ids{"draw"});
    CHECK(voice::endClips("*", Reason::Other).empty());  // stopped without a result: nothing said
    CHECK(voice::endClips("", Reason::Resignation).empty());
    CHECK(voice::positionReason(chess::Board("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1")) == Reason::Stalemate);
    CHECK(voice::positionReason(chess::Board("7k/6Q1/6K1/8/8/8/8/8 b - - 0 1")) == Reason::Checkmate);
    CHECK(voice::positionReason(chess::Board("7k/8/6K1/8/8/8/8/8 b - - 0 1")) == Reason::Material);
    CHECK(voice::positionReason(chess::Board("7k/8/6K1/8/8/8/8/R7 b - - 100 80")) == Reason::FiftyMoves);
    CHECK(voice::positionReason(chess::Board(START)) == Reason::Other);
    chess::Board twice(START);
    for (int i = 0; i < 2; ++i)
        for (const char* uci : {"g1f3", "g8f6", "f3g1", "f6g8"}) twice.makeMove(chess::uci::uciToMove(twice, uci));
    CHECK(voice::positionReason(twice) == Reason::Repetition);
    const auto all = voice::allClipIds();
    for (const auto& id : {"white_wins", "black_wins", "draw", "white_resigns", "black_resigns", "white_time",
                           "black_time", "stalemate", "repetition", "fifty", "material", "agreed"})
        CHECK(std::find(all.begin(), all.end(), id) != all.end());
}

TEST_CASE("voice: the clock said under a minute, then under ten seconds, once each, again after an increment") {
    voice::ClockCalls calls;
    const int64_t base = 5 * 60000;  // a game of five minutes
    calls.start(base);
    CHECK(voice::clockCall(calls, 120000, base) == nullptr);
    CHECK(voice::clockCall(calls, 60001, base) == nullptr);
    CHECK(std::string(voice::clockCall(calls, 59999, base)) == "minute");
    CHECK(voice::clockCall(calls, 59000, base) == nullptr);  // once
    CHECK(voice::clockCall(calls, 10500, base) == nullptr);
    CHECK(std::string(voice::clockCall(calls, 9990, base)) == "seconds");
    CHECK(voice::clockCall(calls, 5000, base) == nullptr);
    // An increment brings it back over twenty seconds: ten seconds is said again, not the minute (under 2 minutes).
    CHECK(voice::clockCall(calls, 21000, base) == nullptr);
    CHECK(std::string(voice::clockCall(calls, 9000, base)) == "seconds");
    CHECK(voice::clockCall(calls, 50000, base) == nullptr);
    // Over two minutes again: the minute comes back too.
    CHECK(voice::clockCall(calls, 125000, base) == nullptr);
    CHECK(std::string(voice::clockCall(calls, 58000, base)) == "minute");

    // A game shown with its clock already under a minute says nothing of it.
    voice::ClockCalls shown;
    shown.start(40000);
    CHECK(voice::clockCall(shown, 39000, base) == nullptr);
    CHECK(std::string(voice::clockCall(shown, 9000, base)) == "seconds");
    // A clock that passes from over a minute to under ten seconds at once: the seconds only.
    voice::ClockCalls jump;
    jump.start(70000);
    CHECK(std::string(voice::clockCall(jump, 8000, base)) == "seconds");
    CHECK(voice::clockCall(jump, 7000, base) == nullptr);
    // A game of one minute: "One minute left" would be said at its first second, so it is not.
    voice::ClockCalls bullet;
    bullet.start(60000);
    CHECK(voice::clockCall(bullet, 59000, 60000) == nullptr);
    CHECK(std::string(voice::clockCall(bullet, 9000, 60000)) == "seconds");
    // No clock: nothing.
    voice::ClockCalls none;
    none.start(-1);
    CHECK(voice::clockCall(none, -1, 0) == nullptr);
}

TEST_CASE("voice: who is said where, the opponent's move or both sides'") {
    using chess::Color;
    // Against an engine, on Lichess, in training: the opponent's moves; both sides' when chosen.
    CHECK(voice::saysMove(false, Color::WHITE, Color::BLACK));
    CHECK_FALSE(voice::saysMove(false, Color::WHITE, Color::WHITE));
    CHECK(voice::saysMove(true, Color::WHITE, Color::WHITE));
    CHECK(voice::saysMove(true, Color::BLACK, Color::WHITE));
    // Where nobody plays (Live, the big screen, the study Board, a game watched): every move.
    CHECK(voice::saysMove(false, std::nullopt, Color::WHITE));
    CHECK(voice::saysMove(false, std::nullopt, Color::BLACK));

    // The places, a cell each, none at first.
    appearance::Voice v;
    for (int p = 0; p < appearance::SOUND_PLACES; ++p) CHECK_FALSE(v.at(static_cast<appearance::SoundPlace>(p)));
    v.set(appearance::SoundPlace::Engine, true);
    CHECK(v.at(appearance::SoundPlace::Engine));
    CHECK_FALSE(v.at(appearance::SoundPlace::Lichess));
    CHECK_FALSE(v.at(appearance::SoundPlace::Study));
    v.set(appearance::SoundPlace::Training, true);
    v.set(appearance::SoundPlace::Engine, false);
    CHECK(v.places == 1u << static_cast<unsigned>(appearance::SoundPlace::Training));
    CHECK(std::string(v.voice()) == voice::MAN);
    v.woman = true;
    CHECK(std::string(v.voice()) == voice::WOMAN);
}

TEST_CASE("voice: its settings read back from settings.json, an older file without them reading as the voice off") {
    appearance::Settings s;
    CHECK(s.voice == appearance::Voice{});
    CHECK(s.voice.places == 0);
    CHECK_FALSE(s.voice.woman);
    CHECK_FALSE(s.voice.both);
    CHECK(s.voice.end);
    CHECK(s.voice.clock);
    s.voice.set(appearance::SoundPlace::Engine, true);
    s.voice.set(appearance::SoundPlace::Live, true);
    s.voice.woman    = true;
    s.voice.both     = true;
    s.voice.clock    = false;
    nlohmann::json j = s;
    CHECK(j["voice"]["voice"] == "f");
    const auto back = j.get<appearance::Settings>();
    CHECK(back.voice == s.voice);
    CHECK(back == s);

    // An older file: no "voice".
    nlohmann::json old = appearance::Settings{};
    old.erase("voice");
    old["sounds"]   = true;
    const auto read = old.get<appearance::Settings>();
    CHECK(read.voice == appearance::Voice{});
    CHECK(read.sounds);
    // Damaged values keep their defaults; places beyond the five are dropped.
    nlohmann::json bad = appearance::Settings{};
    bad["voice"]       = {{"places", 0xFFFF}, {"voice", 7}, {"both", "yes"}, {"end", false}};
    const auto fixed   = bad.get<appearance::Settings>();
    CHECK(fixed.voice.places == 0x1Fu);
    CHECK_FALSE(fixed.voice.woman);
    CHECK_FALSE(fixed.voice.both);
    CHECK_FALSE(fixed.voice.end);
    bad["voice"] = "loud";
    CHECK(bad.get<appearance::Settings>().voice == appearance::Voice{});
}

TEST_CASE("voice: every clip a move, an end or the clock can need is in the phrasebook, in each language") {
    const auto book = phrasebook();
    const auto all  = voice::allClipIds();
    const std::set<std::string> wanted(all.begin(), all.end());
    CHECK(wanted.size() == all.size());  // each once
    REQUIRE(book.contains("languages"));
    for (const std::string lang : {"fr", "en", "de", "es", "it", "pt", "ru", "zh"}) {
        CAPTURE(lang);
        REQUIRE(book["languages"].contains(lang));
        const auto clips = voice::phrasebookClips(book["languages"][lang]);
        std::set<std::string> ids;
        for (const auto& [id, text] : clips) {
            CHECK_FALSE(text.empty());
            ids.insert(id);
        }
        CHECK(ids == wanted);
    }
    // The words shown are the words said: "Knight takes ee five, check".
    std::map<std::string, std::string, std::less<>> en;
    for (auto& [id, text] : voice::phrasebookClips(book["languages"]["en"])) en.emplace(id, text);
    CHECK(voice::sentenceText({"piece.N", "takes", "sq.e5.mid", "check"}, en, "en") == "Knight takes ee five, check");
    CHECK(voice::sentenceText({"sq.e8.mid", "promo.Q.end"}, en, "en") == "ee eight, queen");
    CHECK(voice::sentenceText({"castle_short.end"}, en, "en") == "Castles kingside");
    CHECK(voice::sentenceText({"black_resigns", "white_wins"}, en, "en") == "Black resigns. White wins");
    CHECK(voice::sentenceText({"piece.N", "nothing"}, en, "en").empty());
    std::map<std::string, std::string, std::less<>> zh;
    for (auto& [id, text] : voice::phrasebookClips(book["languages"]["zh"])) zh.emplace(id, text);
    CHECK(voice::sentenceText({"piece.N", "sq.f6.end"}, zh, "zh") == "马f六");
    // The words shown on the screen: the squares as the board writes them, the spellings being the voice's (#133).
    std::map<std::string, std::string, std::less<>> fr;
    for (auto& [id, text] : voice::phrasebookClips(book["languages"]["fr"])) fr.emplace(id, text);
    CHECK(voice::writtenText({"sq.e5.end"}, fr, "fr") == "e5");
    CHECK(voice::writtenText({"piece.B", "sq.g7.end"}, fr, "fr") == "Fou g7");
    CHECK(voice::writtenText({"piece.N", "takes", "sq.e5.mid", "check"}, fr, "fr") == "Cavalier prend e5, échec");
    CHECK(voice::writtenText({"file.d", "takes", "sq.e6.mid", "en_passant.end"}, fr, "fr") == "d prend e6, en passant");
    CHECK(voice::writtenText({"piece.R", "rank.1", "sq.a3.end"}, fr, "fr") == "Tour 1 a3");
    CHECK(voice::writtenText({"castle_long.mid", "check"}, fr, "fr") == "Grand roque, échec");
    CHECK(voice::writtenText({"piece.N", "takes", "sq.e5.mid", "check"}, en, "en") == "Knight takes e5, check");
    CHECK(voice::writtenText({"sq.e8.mid", "promo.Q.end"}, en, "en") == "e8, queen");
    CHECK(voice::writtenText({"piece.N", "file.b", "sq.d2.end"}, en, "en") == "Knight b d2");
    CHECK(voice::writtenText({"piece.N", "takes", "sq.e5.mid", "check"}, zh, "zh") == "马吃e5，将军");
    CHECK(voice::writtenText({"piece.N", "nothing"}, en, "en").empty());
    CHECK(voice::packLanguage("pt_BR") == "pt");
    CHECK(voice::packLanguage("zh_CN") == "zh");
    CHECK(voice::packLanguage("fr") == "fr");
}

TEST_CASE("voice: a pack's index read, a damaged one refused with its reason, never a crash") {
    std::string error;
    const auto index = voice::readIndex(
        R"({"version":1,"language":"fr","voice":"m","checked":true,"gap_ms":120,"clips":{"sq.e5.mid":[0,700],"takes":[820,1300]}})",
        error);
    REQUIRE(index);
    CHECK(index->language == "fr");
    CHECK(index->voice == "m");
    CHECK(index->checked);
    CHECK(index->gap_ms == 120);
    CHECK(index->clips.at("takes") == std::pair{820, 1300});
    for (const char* bad :
         {"", "not json", "{", "[]", R"({"version":2,"clips":{"a":[0,1]}})", R"({"version":1,"clips":{}})",
          R"({"version":1})", R"({"version":1,"clips":{"takes":[900,800]}})",
          R"({"version":1,"clips":{"takes":[-1,800]}})", R"({"version":1,"clips":{"takes":"0-800"}})",
          R"({"version":1,"clips":{"takes":[0]}})"}) {
        const std::string text = bad;
        CAPTURE(text);
        error.clear();
        CHECK_FALSE(voice::readIndex(bad, error));
        CHECK_FALSE(error.empty());
    }
    // A stream that is no Ogg, or none at all, with a good index: refused, said.
    const unsigned char junk[] = {'O', 'g', 'g', 'S', 0, 1, 2, 3, 4, 5, 6, 7};
    const auto good            = R"({"version":1,"language":"fr","voice":"m","clips":{"takes":[0,500]}})";
    for (const auto data : {std::span<const unsigned char>(junk), std::span<const unsigned char>()}) {
        error.clear();
        CHECK_FALSE(voice::decode(data, good, error));
        CHECK_FALSE(error.empty());
    }
    error.clear();
    CHECK_FALSE(voice::decode({}, "not json", error));
    CHECK(error.find("JSON") != std::string::npos);
    // A language without a pack: none.
    CHECK_FALSE(voice::builtIn("xx", voice::MAN));
}

TEST_CASE("voice: the packs built in, each index read, their clips every one a move can need") {
    const auto packs = voice::builtIns();
    MESSAGE(packs.size() << " packs built in");
    for (const auto& pack : packs) {
        const auto name = std::string(pack.language) + "-" + std::string(pack.voice);
        CAPTURE(name);
        std::string error;
        const auto index = voice::readIndex(pack.index, error);
        REQUIRE_MESSAGE(index, error);
        CHECK(index->language == pack.language);
        CHECK(index->voice == pack.voice);
        for (const auto& id : voice::allClipIds()) CHECK_MESSAGE(index->clips.contains(id), id);
    }
}

TEST_CASE("voice: the French packs decoded, a sentence their clips end to end" * doctest::timeout(120)) {
    if (!voice::decodes()) {
        MESSAGE("built without FCG_VIDEO: no decoder");
        return;
    }
    for (const std::string who : {voice::MAN, voice::WOMAN}) {
        CAPTURE(who);
        const auto pack   = voice::builtIn("fr", who);
        const auto absent = std::string("gui/assets/voices/fr-") + who +
                            ".opus was not there when the build was "
                            "configured";
        REQUIRE_MESSAGE(pack, absent);
        std::string error;
        const auto t0      = std::chrono::steady_clock::now();
        const auto decoded = voice::decode(pack->opus, pack->index, error);
        const auto ms      = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        REQUIRE_MESSAGE(decoded, error);
        MESSAGE("fr-" << who << ": " << pack->opus.size() / 1024 << " KB of Opus, " << decoded->seconds()
                      << " s of sound decoded in " << ms << " ms, " << decoded->samples.size() * 2 / 1024
                      << " KB in memory");
        // Its last clip within its sound.
        int last = 0;
        for (const auto& [id, span] : decoded->index.clips) last = std::max(last, span.second);
        CHECK(decoded->seconds() * 1000 >= last);
        CHECK(decoded->seconds() * 1000 <= last + decoded->index.gap_ms + 200);
        // "Cavalier prend euh cinq, échec": its four clips end to end, no gap added.
        const Ids ids = {"piece.N", "takes", "sq.e5.mid", "check"};
        std::string missing;
        const auto sound = voice::sentence(*decoded, ids, missing);
        CHECK(missing.empty());
        int64_t want = 0;
        for (const auto& id : ids) {
            const auto [start, end] = decoded->index.clips.at(id);
            want += static_cast<int64_t>(end) * voice::RATE / 1000 - static_cast<int64_t>(start) * voice::RATE / 1000;
        }
        CHECK(static_cast<int64_t>(sound.size()) == want);
        const double seconds = static_cast<double>(sound.size()) / voice::RATE;
        MESSAGE("“Cavalier prend euh cinq, échec”: " << seconds << " s");
        CHECK(seconds > 0.8);
        CHECK(seconds < 4.0);
        // Not silence: a voice, within [-1, 1].
        float peak = 0;
        for (const float v : sound) peak = std::max(peak, std::abs(v));
        CHECK(peak > 0.2f);
        CHECK(peak <= 1.0f);
        // #133: the quiet edges inside the indexed spans are all that separates two words.
        // Measure the actual decoded sound, allowing for the Opus encoder at either edge.
        const auto pause = [&](const char* left, const char* right) {
            CAPTURE(left);
            CAPTURE(right);
            const auto a       = voice::sentence(*decoded, {left}, missing);
            const auto b       = voice::sentence(*decoded, {right}, missing);
            const auto audible = [](float x) { return std::abs(x) > 0.02f; };
            const auto end     = std::find_if(a.rbegin(), a.rend(), audible);
            const auto start   = std::find_if(b.begin(), b.end(), audible);
            REQUIRE(end != a.rend());
            REQUIRE(start != b.end());
            const auto gap = (end - a.rbegin()) + (start - b.begin());
            CHECK(gap >= voice::RATE * 90 / 1000);
            CHECK(gap <= voice::RATE * 200 / 1000);
        };
        pause("piece.R", "file.a");
        pause("file.a", "takes");
        pause("takes", "sq.e5.end");
        pause("piece.R", "rank.8");
        pause("rank.8", "takes");
        pause("takes", "sq.a4.end");
        pause("piece.N", "sq.e5.mid");
        pause("sq.e5.mid", "check");
        // Both parts of g7 must be audible, separated by a short breath.
        for (const auto* id : {"sq.g7.mid", "sq.g7.end"}) {
            CAPTURE(id);
            const auto square = voice::sentence(*decoded, {id}, missing);
            REQUIRE(square.size() > voice::RATE / 2);
            // Exclude the quiet edges at the start and end.
            const auto margin = voice::RATE / 5;
            int quiet = 0, longest = 0;
            for (auto it = square.begin() + margin; it != square.end() - margin; ++it) {
                quiet   = std::abs(*it) < 0.02f ? quiet + 1 : 0;
                longest = std::max(longest, quiet);
            }
            CHECK(longest >= voice::RATE * 45 / 1000);
            CHECK(longest <= voice::RATE * 160 / 1000);
        }

        // A clip the pack lacks: no sentence, the clip named.
        CHECK(voice::sentence(*decoded, {"piece.N", "nothing"}, missing).empty());
        CHECK(missing == "nothing");
    }
}

namespace {

// SDL's disk audio driver in place of a sound device: what is played is written to `file`, at five times its pace;
// the sounds switched off and the hints given back at the end, whatever the way out.
struct DiskAudio {
    explicit DiskAudio(const std::filesystem::path& file) {
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "disk");
        SDL_SetHint(SDL_HINT_AUDIO_DISK_OUTPUT_FILE, file.string().c_str());
        SDL_SetHint(SDL_HINT_AUDIO_DISK_TIMESCALE, "0.2");
        sound::configure(true, 100);
    }
    ~DiskAudio() {
        voice::release();
        sound::configure(false, 100);
        SDL_ResetHint(SDL_HINT_AUDIO_DRIVER);
        SDL_ResetHint(SDL_HINT_AUDIO_DISK_OUTPUT_FILE);
        SDL_ResetHint(SDL_HINT_AUDIO_DISK_TIMESCALE);
    }
    DiskAudio(const DiskAudio&)            = delete;
    DiskAudio& operator=(const DiskAudio&) = delete;
};

}  // namespace

TEST_CASE("voice: a sentence heard to its end, the next one said after it, through the sound device" *
          doctest::timeout(120)) {
    const test::ScratchDir dir("voice-device");
    const auto file = dir.path() / "heard.raw";
    {
        const DiskAudio audio(file);
        REQUIRE_MESSAGE(sound::ready(), "SDL's disk audio driver did not open");
        // Half a second at the packs' rate, which the device does not play at: resampled.
        std::vector<float> tone(static_cast<std::size_t>(voice::RATE / 2));
        for (std::size_t i = 0; i < tone.size(); ++i)
            tone[i] = 0.5f *
                      static_cast<float>(std::sin(2 * std::numbers::pi * 440.0 * static_cast<double>(i) / voice::RATE));
        sound::speak(tone, voice::RATE);
        CHECK(sound::speaking() > 0.3);
        // Heard to its end, nothing of it left: the voice is free for the next sentence (#133: the resampler kept the
        // last samples of an unflushed stream, and every sentence after the first waited for ever).
        CHECK(test::waitUntil([] { return sound::speaking() == 0.0; }));
        sound::speak(tone, voice::RATE);
        CHECK(sound::speaking() > 0.3);
        CHECK(test::waitUntil([] { return sound::speaking() == 0.0; }));

        // The path of a game's moves: say(), then poll() once a frame. The engine's move while the first sentence is
        // heard waits for its end, then is said.
        if (voice::decodes() && voice::builtIn("fr", voice::MAN)) {
            CHECK(voice::say({"sq.e4.end"}, "fr", voice::MAN));
            // Its pack decoded in the background, then the sentence put.
            CHECK(test::waitUntil([] {
                voice::poll();
                return sound::speaking() > 0.0;
            }));
            CHECK(voice::say({"piece.N", "takes", "sq.e5.mid", "check"}, "fr", voice::MAN));
            // The voice's queue only shrinks while the first is heard; it grows when the second is put after it.
            double least = sound::speaking();
            CHECK(test::waitUntil([&] {
                voice::poll();
                const double now = sound::speaking();
                least            = std::min(least, now);
                return now > least + 0.3;
            }));
            CHECK(test::waitUntil([] {
                voice::poll();
                return sound::speaking() == 0.0;
            }));
        } else {
            MESSAGE("no French pack or no decoder: the sentences of a game are not said here");
        }
    }
    // What was played reached the device: the file holds the tone, not only silence.
    const auto bytes = test::readFile(file);
    std::size_t loud = 0;
    for (std::size_t at = 0; at + sizeof(float) <= bytes.size(); at += sizeof(float)) {
        float v = 0;
        std::memcpy(&v, bytes.data() + at, sizeof v);
        if (std::abs(v) > 0.1f) ++loud;
    }
    MESSAGE(bytes.size() << " bytes written by the disk driver, " << loud << " samples over 0.1");
    CHECK(loud > 10000);
}
