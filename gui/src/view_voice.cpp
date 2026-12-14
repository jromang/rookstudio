// The moves said aloud (#250, mockup M29, its fourteen points as proposed): the sounds' table's row and the voice's
// card (Settings › Appearance › Sounds), a move said where the row is ticked in place of its sound, the end and the
// user's clock said in a game, Alt+S and Ctrl+K, the line of the game's card. What is said is voice.hpp's; the packs
// and their playing, voice_pack.hpp's.

#include <algorithm>
#include <utility>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/game_tree.hpp>

#include "app.hpp"
#include "appearance.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "sound.hpp"
#include "ui.hpp"
#include "voice.hpp"
#include "voice_pack.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

using appearance::SoundPlace;

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The study Board: a move forward sooner than this after the one before is part of a run (a key held, the wheel),
// said nothing; the sentence under way is cut.
constexpr double RUN_SECONDS = 0.35;

// The pack's language: the interface's.
std::string voiceLanguage() { return voice::packLanguage(i18n::languageCode()); }

// A sentence's words, or `fallback` without the phrasebook's.
std::string spoken(const std::vector<std::string>& ids, const std::string& fallback = {}) {
    const auto language = voiceLanguage();
    auto text           = voice::sentenceText(ids, voice::words(language), language);
    return text.empty() ? fallback : text;
}

// A move said, as the screen shows it: its words with its squares as the board writes them ("Cavalier prend e5,
// échec"), not as the clips spell them for the voice ("euh cinq", #133); `fallback` without the phrasebook's words.
std::string written(const std::vector<std::string>& ids, const std::string& fallback) {
    const auto language = voiceLanguage();
    auto text           = voice::writtenText(ids, voice::words(language), language);
    return text.empty() ? fallback : text;
}

// The sample sentence: a knight taking on e5 with check, and before it e4 when both sides are said.
const std::vector<std::string> SAMPLE_MOVE = {"piece.N", "takes", "sq.e5.mid", "check"};
const std::vector<std::string> SAMPLE_PAWN = {"sq.e4.end"};

}  // namespace

const char* App::soundPlaceName(SoundPlace place) {
    switch (place) {
        case SoundPlace::Live:
            return TR("Live, big screen");
        case SoundPlace::Study:
            return TR("Study Board");
        case SoundPlace::Engine:
            return TR("Against an engine");
        case SoundPlace::Lichess:
            return TR("On Lichess");
        case SoundPlace::Training:
            return TR("Training");
    }
    return "";
}

std::optional<chess::Color> App::voiceUser(SoundPlace place) const {
    switch (place) {
        case SoundPlace::Engine:
            if (engine_game_) return engine_game_->kept.white ? chess::Color::WHITE : chess::Color::BLACK;
            break;
        case SoundPlace::Lichess:
            // A game of the user's; a bot's game or the TV are watched: every move.
            if (online_game_ && online_game_->shown)
                return online_game_->white ? chess::Color::WHITE : chess::Color::BLACK;
            break;
        case SoundPlace::Training:
            // Every session turns the board to the user's side: the opponent is the side at the top.
            return board_.flip ? chess::Color::BLACK : chess::Color::WHITE;
        default:
            break;
    }
    return std::nullopt;
}

bool App::voiceOn(SoundPlace place) const {
    const auto& s = appearance::current();
    return s.sounds && s.voice.at(place) && sound::ready() &&
           voice::prepare(voiceLanguage(), s.voice.voice()) != voice::State::Unavailable;
}

bool App::sayClips(const std::vector<std::string>& ids) {
    return voice::say(ids, voiceLanguage(), appearance::current().voice.voice());
}

void App::hearMove(SoundPlace place, const chess::Board& before, chess::Move move, const chess::Board& after, int ply) {
    if (!sound::ready()) return;
    const bool board   = ply >= 0;
    const auto& s      = appearance::current();
    const bool capture = before.isCapture(move);
    bool said          = false;
    if (voiceOn(place) && !(board && board_.variantGame())) {  // a variant's drops have no clips: its sounds
        const double now = ImGui::GetTime();
        // On the Board, a run of moves gone through (the study's, a broadcast's game followed): said nothing.
        const bool run = board && (place == SoundPlace::Study || place == SoundPlace::Live) &&
                         now - std::exchange(voice_step_at_, now) < RUN_SECONDS;
        if (run) {
            voice::hush();  // a run of moves gone through: nothing said, the sentence under way cut
        } else if (voice::saysMove(s.voice.both, voiceUser(place), before.sideToMove())) {
            auto ids = voice::moveClips(before, move);
            // The end of a game nobody plays against here, from its position (a game played says its own end,
            // pollBoardSounds()).
            const auto reason = voice::positionReason(after);
            if (s.voice.end && reason != voice::Reason::Other && place != SoundPlace::Engine &&
                place != SoundPlace::Lichess) {
                const char* result = reason != voice::Reason::Checkmate           ? "1/2-1/2"
                                     : before.sideToMove() == chess::Color::WHITE ? "1-0"
                                                                                  : "0-1";
                for (auto& id : voice::endClips(result, reason)) ids.push_back(std::move(id));
            }
            said = sayClips(ids);
            if (said && board) {
                voice_said_.ply  = ply;
                voice_said_.move = move;
                voice_said_.text = written(voice::moveClips(before, move), chess::uci::moveToSan(before, move));
            }
        }
    }
    if (!said) playGameSound(place, after, capture);
}

voice::Reason App::engineEndReason() const {
    const auto& g = *engine_game_;
    // Its reason in the interface's words, as the game wrote it; the board's own end otherwise.
    for (const auto& name : {g.me, g.kept.engine}) {
        if (name.empty()) continue;
        if (g.reason == trf("{} resigns", name)) return voice::Reason::Resignation;
        if (g.reason == trf("{} loses on time", name)) return voice::Reason::Time;
    }
    if (g.reason == TR("draw by agreement")) return voice::Reason::Agreement;
    if (study::lichessVariant(g.kept.variant)) return voice::Reason::Other;
    const auto& b = board_;
    return voice::positionReason(boardAt(b.game, b.chess960, static_cast<int>(b.game.moves.size())));
}

void App::sayLastMove() {
    const auto& b = board_;
    if (b.ply <= 0 || b.ply > static_cast<int>(b.game.moves.size()) || b.variantGame()) {
        boardToast(TR("No move to say here"));
        return;
    }
    const auto& s = appearance::current();
    if (!s.sounds || !sound::ready()) {
        boardToast(s.sounds ? TR("No sound device could be opened: the log says why.")
                            : TR("The sounds are off: Settings › Appearance › Sounds"));
        return;
    }
    if (voice::prepare(voiceLanguage(), s.voice.voice()) == voice::State::Unavailable) {
        boardToast(voice::why(voiceLanguage(), s.voice.voice()));
        return;
    }
    const auto before = boardAt(b.game, b.chess960, b.ply - 1);
    const auto move   = b.game.moves[static_cast<std::size_t>(b.ply - 1)].move;
    const auto ids    = voice::moveClips(before, move);
    voice::hush();  // asked for: at once
    if (sayClips(ids)) {
        voice_said_.ply  = b.ply - 1;
        voice_said_.move = move;
        voice_said_.text = written(ids, chess::uci::moveToSan(before, move));
    }
}

SoundPlace App::voicePlaceNow() const {
    switch (page_) {
        case Page::Board:
            return boardSoundPlace();
        case Page::Training:
            return SoundPlace::Training;
        case Page::Lichess:
            return SoundPlace::Lichess;
        case Page::Play:
            return online_game_ && online_game_->shown ? SoundPlace::Lichess : SoundPlace::Engine;
        case Page::Tournament:
            return SoundPlace::Live;
        default:
            break;
    }
    if (engine_game_ && !engine_game_->over) return SoundPlace::Engine;
    if (online_game_ && !online_game_->ended) return SoundPlace::Lichess;
    return SoundPlace::Study;
}

void App::toggleVoiceHere() {
    auto s           = appearance::current();
    const auto place = voicePlaceNow();
    const bool on    = !(s.sounds && s.voice.at(place));
    s.voice.set(place, on);
    if (on) s.sounds = true;  // asked to hear the moves: the sounds on too
    applyAppearance(s);
    boardToast(on ? trf("The moves are said aloud: {}", soundPlaceName(place))
                  : trf("The moves are no longer said aloud: {}", soundPlaceName(place)));
}

void App::setVoice(bool woman) {
    auto s        = appearance::current();
    s.voice.woman = woman;
    applyAppearance(s);
    boardToast(woman ? TR("The moves are said in a woman's voice") : TR("The moves are said in a man's voice"));
}

void App::addVoiceCommands(const PaletteAdd& add) {
    const auto& s    = appearance::current();
    const auto place = voicePlaceNow();
    const bool on    = s.sounds && s.voice.at(place);
    add(TR("Say the moves aloud"), fmt::format("{} · {}", soundPlaceName(place), on ? TR("on") : TR("off")),
        [this] { toggleVoiceHere(); });
    add(TR("Say the last move again"), keys::name("say_again"), [this] {
        toStudyBoard();
        sayLastMove();
    });
    add(TR("The voice: man"), s.voice.woman ? "" : TR("chosen"), [this] { setVoice(false); });
    add(TR("The voice: woman"), s.voice.woman ? TR("chosen") : "", [this] { setVoice(true); });
}

bool App::drawVoiceRow(appearance::Settings& s) {
    bool changed = false;
    // A rule over the row: the voice is not a sound of its own.
    ImGui::TableNextRow();
    for (int c = 0; c <= appearance::SOUND_PLACES; ++c) {
        ImGui::TableNextColumn();
        ImGui::Separator();
    }
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::AlignTextToFramePadding();
    const char* row = TR("The moves said aloud");
    ImGui::TextUnformatted(row);
    ImGui::SetItemTooltip("%s", TR("Ticked where the voice says the moves: a move said replaces its sound, the voice "
                                   "follows the volume. Unticked everywhere at first, as the sounds."));
    ui::topic(guide::topics::MovesAloud);
    ImGui::SameLine();
    const auto language = voiceLanguage();
    // Its pack decoded by Try, not by the page shown.
    const bool usable = sound::ready() && voice::why(language, s.voice.voice()).empty();
    ImGui::BeginDisabled(!usable);
    if (ImGui::SmallButton(TR("Try##voice"))) {
        voice::hush();
        if (s.voice.both) sayClips(SAMPLE_PAWN);
        sayClips(SAMPLE_MOVE);
    }
    ImGui::EndDisabled();
    for (int p = 0; p < appearance::SOUND_PLACES; ++p) {
        ImGui::TableNextColumn();
        ImGui::PushID(p);
        const auto place = static_cast<SoundPlace>(p);
        bool on          = s.voice.at(place);
        if (ImGui::Checkbox("##voice_on", &on)) {
            s.voice.set(place, on);
            changed = true;
        }
        ImGui::SetItemTooltip("%s · %s", row, soundPlaceName(place));
        ui::topic(guide::topics::MovesAloud);
        ImGui::PopID();
    }
    return changed;
}

bool App::drawVoiceCard(appearance::Settings& s) {
    bool changed        = false;
    const auto language = voiceLanguage();
    const auto& words   = voice::words(language);
    const auto said     = [&](const char* id, const char* english) {
        const auto text = voice::sentenceText({id}, words, language);
        return text.empty() ? std::string(english) : text;
    };
    const ui::TopicRegion topic(guide::topics::MovesAloud);
    const ui::Tinted card("##voice_card", ui::ACCENT);
    const ui::TextWrap wrap;
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("The voice of the moves"));
    ImGui::PopFont();
    const float label    = ImGui::CalcTextSize(TR("What is said")).x + px(24);
    const auto unchecked = voice::uncheckedLanguages();
    // The voice: a man's by default, or a woman's.
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("The voice"));
    ImGui::SameLine(label);
    if (ui::chip(TR("Man"), !s.voice.woman, "voice_m")) {
        s.voice.woman = false;
        changed       = true;
    }
    ImGui::SameLine();
    if (ui::chip(TR("Woman"), s.voice.woman, "voice_f")) {
        s.voice.woman = true;
        changed       = true;
    }
    if (std::find(unchecked.begin(), unchecked.end(), language) != unchecked.end()) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("not yet checked by ear"));
        ImGui::SetItemTooltip("%s", TR("Nobody who speaks the language has listened to this voice yet: a word may be "
                                       "said oddly. It will be checked before long."));
    }
    // What is said: the opponent's move by default, or both sides' (for blindfold games).
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("What is said"));
    ImGui::SameLine(label);
    if (ui::chip(TR("The opponent's move"), !s.voice.both, "voice_opponent")) {
        s.voice.both = false;
        changed      = true;
    }
    ui::sameLineOrWrap(TR("Both sides' moves"));
    if (ui::chip(TR("Both sides' moves"), s.voice.both, "voice_both")) {
        s.voice.both = true;
        changed      = true;
    }
    ImGui::SetItemTooltip("%s", TR("Your move too, said as you play it: for blindfold games."));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label);
    changed |= ImGui::Checkbox(trf("The end: “{}”, “{}”##voice_end", said("black_resigns", "Black resigns"),
                                   said("repetition", "Draw by repetition"))
                                   .c_str(),
                               &s.voice.end);
    ImGui::SetItemTooltip("%s", TR("The result and its reason, when a game ends."));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label);
    changed |= ImGui::Checkbox(trf("The clock: “{}”, then “{}”##voice_clock", said("minute", "One minute left"),
                                   said("seconds", "Ten seconds"))
                                   .c_str(),
                               &s.voice.clock);
    ImGui::SetItemTooltip("%s", TR("Your clock, in a game against an engine or on Lichess: in place of the two ticks "
                                   "of the clock running low."));
    // What will be heard.
    {
        const ui::Tinted sample("##voice_sample", ImGui::GetColorU32(ImGuiCol_TextDisabled),
                                ui::Tint{0.0f, 0.3f, true, ImVec2(12, 10)});
        ImGui::TextDisabled("%s", TR("What you will hear"));
        const auto move = fmt::format("“{}”", spoken(SAMPLE_MOVE, "Nxe5+"));
        const auto text = s.voice.both ? fmt::format("“{}” … {}", spoken(SAMPLE_PAWN, "e4"), move) : move;
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
        ui::wrapped(text);
        ImGui::PopFont();
        ui::wrapped(s.voice.both ? (s.voice.woman ? TR("Your move too, said as you play it: for blindfold games. In "
                                                       "a woman's voice.")
                                                  : TR("Your move too, said as you play it: for blindfold games. In "
                                                       "a man's voice."))
                                 : (s.voice.woman ? TR("The opponent's move only: yours, you have just played it. In "
                                                       "a woman's voice.")
                                                  : TR("The opponent's move only: yours, you have just played it. In "
                                                       "a man's voice.")),
                    true);
    }
    // The language: the interface's.
    {
        auto name = i18n::nameOf(language);
        if (name.empty()) name = language;
        ui::wrapped(trf("The language: the interface's ({} here).", name));
        if (!unchecked.empty()) {
            std::string names;
            for (const auto& l : unchecked) {
                auto n = i18n::nameOf(l);
                names += (names.empty() ? "" : ", ") + (n.empty() ? l : n);
            }
            ui::wrapped(trf("Not yet checked by ear: {}.", names), true);
        }
    }
    // How a move is said, in the language's own words.
    if (!words.empty()) {
        std::string letters;
        for (char f = 'a'; f <= 'h'; ++f) {
            const auto it = words.find(fmt::format("file.{}", f));
            if (it != words.end()) letters += (letters.empty() ? "" : ", ") + it->second;
        }
        ui::wrapped(trf("The squares said by their letters' names: {}. A piece, its capture, its square: “{}”; a "
                        "pawn, its square alone: “{}”, its file when it takes: “{}”.",
                        letters, spoken(SAMPLE_MOVE), spoken({"sq.e4.end"}), spoken({"file.d", "takes", "sq.e5.end"})),
                    true);
    }
    // What it costs and what it does not do (R12, R15, R16).
    {
        std::size_t bytes = 0;
        for (const auto& b : voice::builtIns()) bytes += b.opus.size();
        ui::wrapped(trf("The voices come with RookStudio ({} MB): nothing is downloaded, nothing leaves the machine, "
                        "nothing runs on the graphics card.",
                        i18n::decimalText(static_cast<double>(bytes) / 1e6, 1)),
                    true);
    }
    // Why it cannot speak (R6, R7).
    if (const auto why = voice::why(language, s.voice.voice()); !why.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ui::wrapped(why);
        ImGui::PopStyleColor();
    }
    return changed;
}

void App::drawVoiceGameLine(SoundPlace place) {
    const auto& s = appearance::current();
    if (!s.sounds || !s.voice.at(place)) return;
    const ui::TopicRegion topic(guide::topics::MovesAloud);
    ui::inlineIcon(ui::Icon::Volume, ui::ACCENT);
    ImGui::SameLine();
    const char* who = s.voice.both ? (s.voice.woman ? TR("Both sides' moves said aloud, a woman's voice")
                                                    : TR("Both sides' moves said aloud, a man's voice"))
                      : place == SoundPlace::Lichess
                          ? (s.voice.woman ? TR("Your opponent's moves said aloud, a woman's voice")
                                           : TR("Your opponent's moves said aloud, a man's voice"))
                      : s.voice.woman ? TR("Its moves said aloud, a woman's voice")
                                      : TR("Its moves said aloud, a man's voice");
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", who);
    ImGui::SameLine(0, 0);
    ImGui::TextDisabled(" · ");
    ImGui::SameLine(0, 0);
    if (ImGui::TextLink(TR("Settings › Sounds##voice_line"))) openSoundsSettings();
    if (const auto why = voice::why(voiceLanguage(), s.voice.voice()); !why.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ui::wrapped(why);
        ImGui::PopStyleColor();
    }
}

void App::drawVoiceSaid() {
    const auto& b = board_;
    if (voice_said_.ply != b.ply - 1 || b.ply <= 0 || b.ply > static_cast<int>(b.game.moves.size()) ||
        b.game.moves[static_cast<std::size_t>(b.ply - 1)].move != voice_said_.move)
        return;
    ui::inlineIcon(ui::Icon::Volume, ui::ACCENT);
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                       trf("Said aloud: “{}”", voice_said_.text).c_str());
    const auto again = trf("Say it again · {}", keys::name("say_again"));
    ui::sameLineOrWrap(again.c_str());
    if (ImGui::SmallButton(fmt::format("{}###voice_again", again).c_str())) sayLastMove();
}

}  // namespace fcg
