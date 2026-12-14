#pragma once

// The moves said aloud (#250, mockup M29): what is said, as the ids of the clips a voice pack holds
// (tools/voices/make_voices.py and its phrasebook, gui/assets/voices; docs/design/voice.md), and when. Without ImGui
// and without sound, for the tests: the packs' sound and its playing are voice_pack.hpp's.
//
// A move, in every language the same order, the phrasebook's words carrying each language's grammar:
// - a piece: piece.N [file.x and/or rank.n, as the SAN disambiguates it] [takes] sq.e5;
// - a pawn: its square alone; a capture file.d takes sq.e5; en passant then en_passant;
// - castling: castle_short or castle_long (Chess960's too: the king's move, as chess.hpp makes it);
// - a promotion: the square, then promo.Q ("e8, queen");
// - then check or mate, when the move gives it.
// The last clip of the sentence takes its ".end" form (said as a sentence ends), every other its ".mid" form (inside a
// sentence): a square followed by a promotion, en passant, check or mate is ".mid". Only a square, castling, en passant
// and a promotion have the two forms.

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <chess.hpp>
#include <json.hpp>

namespace fcg::voice {

// The voices, as the packs are named (<lang>-<voice>): a man's, the default, and a woman's. The settings are
// appearance::Voice.
inline constexpr const char* MAN   = "m";
inline constexpr const char* WOMAN = "f";

// Whether a move `mover` played is said at a place where the user plays `user`: every move where nobody plays (none:
// Live and the big screen, the study Board, a Lichess game watched), the opponent's only unless both sides are said.
[[nodiscard]] bool saysMove(bool both, std::optional<chess::Color> user, chess::Color mover);

// The clips of `move` played in `before` (legal there; Chess960's castling as chess.hpp encodes it, the king taking
// its rook).
[[nodiscard]] std::vector<std::string> moveClips(const chess::Board& before, chess::Move move);

// How a game ended, as it is said.
enum class Reason { Other, Checkmate, Resignation, Time, Stalemate, Repetition, FiftyMoves, Material, Agreement };
// The clips of a game's end: `result` "1-0", "0-1" or "1/2-1/2" (nothing for another, a game stopped without one).
// A win: the loser's resignation or time ("Black resigns."), then the winner ("White wins."); a draw: its reason
// ("Draw by repetition.", "Stalemate."), else "Draw.".
[[nodiscard]] std::vector<std::string> endClips(std::string_view result, Reason reason);
// A position's own end (mate, stalemate, the fifty moves, the material, the repetition its history shows); Other when
// it has none.
[[nodiscard]] Reason positionReason(const chess::Board& board);

// The user's clock said: "minute" as it passes under a minute (in a game that began with more), "seconds" under ten
// seconds; each once, said again after the clock went back over twice its mark (an increment). A game shown with its
// clock already under a mark says nothing of it: start() from its clock first.
struct ClockCalls {
    bool minute  = false;  // said, or not to be said
    bool seconds = false;
    void start(int64_t ms) {
        minute  = ms >= 0 && ms < 60000;
        seconds = ms >= 0 && ms < 10000;
    }
};
inline constexpr int64_t MINUTE_MS  = 60000;
inline constexpr int64_t SECONDS_MS = 10000;
// What to say as the clock reads `ms` in a game whose clock began at `base_ms`: "minute", "seconds", or nothing.
[[nodiscard]] const char* clockCall(ClockCalls& calls, int64_t ms, int64_t base_ms);

// Every id moveClips(), endClips() and the clock can give, once each.
[[nodiscard]] std::vector<std::string> allClipIds();

// A pack's index (<lang>-<voice>.json): each clip's start and end in the pack's sound, in milliseconds.
struct Index {
    std::string language, voice;
    bool checked = false;  // a native speaker listened to it
    int gap_ms   = 0;
    std::map<std::string, std::pair<int, int>, std::less<>> clips;
};
// The index read; nullopt and why when it is damaged (not JSON, another version, a clip without its two times).
[[nodiscard]] std::optional<Index> readIndex(std::string_view json, std::string& error);

// The phrasebook's clips of one language (its "languages" entry): each id and what it says, in the pack's order, as
// make_voices.py's clips() makes them.
[[nodiscard]] std::vector<std::pair<std::string, std::string>> phrasebookClips(const nlohmann::json& language);
// A sentence written as it is said: its clips' words end to end, without the final stop ("Knight takes ee five,
// check"), spaced but in Chinese (`language` "zh"); empty when one is not in `words`.
[[nodiscard]] std::string sentenceText(const std::vector<std::string>& ids,
                                       const std::map<std::string, std::string, std::less<>>& words,
                                       std::string_view language);
// The same sentence as a player reads it, for the screen (#133): its squares, files and ranks as the board writes them
// ("Knight takes e5, check", "Cavalier prend e5, échec"), the other words as said; the clips' spellings ("ee five",
// "euh cinq") are for the voice. Empty when a clip is not in `words`.
[[nodiscard]] std::string writtenText(const std::vector<std::string>& ids,
                                      const std::map<std::string, std::string, std::less<>>& words,
                                      std::string_view language);

// The pack's language for the interface's ("fr", "pt", "zh"; "pt_BR" and "zh_CN" read as "pt" and "zh").
[[nodiscard]] std::string packLanguage(std::string_view interface_code);

}  // namespace fcg::voice
