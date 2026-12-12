// Settings > Appearance: the boards' colours for each theme, the pieces and the move sounds, beside a small board that
// shows them. The engines' logos: chosen on the engine's card, drawn beside its name. The sound of the moves of the
// game followed.

#include <algorithm>
#include <cmath>
#include <system_error>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include "app.hpp"
#include "appearance.hpp"
#include "console.hpp"
#include "engine_logos.hpp"
#include "i18n.hpp"
#include "piece_letters.hpp"
#include "renderer.hpp"
#include "sound.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The small logo, for names drawn in the text's size.
constexpr int SMALL_LOGO = 48;

// The preview: a Ruy Lopez after 3...a6, the pieces of both sides and the last move on the board.
const chess::Board& previewBoard() {
    static const chess::Board board = [] {
        chess::Board b;
        b.setFen("r1bqkbnr/1ppp1ppp/p1n5/1B2p3/4P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 0 4");
        return b;
    }();
    return board;
}

}  // namespace

ImTextureID App::LogoTexture::texture(float pixels) const {
    return pixels <= SMALL_LOGO && small != ImTextureID_Invalid ? small : large;
}

void App::loadAppearance() {
    const auto settings = storage_.appearance();
    appearance::set(settings);
    // Not in scripted screenshots: nothing listens to them, and no sound device is to be looked for.
    sound::configure(settings.sounds && !options_.scripted, settings.volume);
}

void App::applyAppearance(const appearance::Settings& settings) {
    const auto before = appearance::current();
    if (settings == before) return;
    appearance::set(settings);
    if (settings.pieces != before.pieces ||
        (settings.pieces == appearance::FOLDER && settings.piece_folder != before.piece_folder)) {
        pieces_dirty_ = true;
    }
    if (!settings.board3d.on && before.board3d.on) board3d_.release();  // its memory back on the graphics card
    if (settings.sounds != before.sounds || settings.volume != before.volume)
        sound::configure(settings.sounds && !options_.scripted, settings.volume);
    appearance_save_due_ = std::chrono::steady_clock::now() + std::chrono::seconds(1);
}

void App::rebuildPieces() {
    pieces_dirty_ = false;
    if (!initGraphics()) Console::instance().add(TR("Cannot draw the pieces."), true);
}

void App::drawBoardPreview(ui::Theme theme, float size) {
    BoardDecor decor;
    decor.eval_white = chessBoard() && appearance::current().eval_bar ? 0.5f : -1.0f;  // the Board's bar (#246)
    decor.last_move  = chess::Move::make<chess::Move::NORMAL>(chess::Square(chess::File(0), chess::Rank(6)),
                                                              chess::Square(chess::File(0), chess::Rank(5)));
    decor.colours    = appearance::boardColours(theme);
    if (chessBoard()) chessBoardDisplay(decor);  // its coordinates (#192)
    // The 3D board when it is on: its light, varnish and exposure seen as they are changed.
    if (appearance::current().board3d.on && board3d_.available()) {
        (void)board3d_.draw(previewBoard(), size, decor);
        return;
    }
    drawBoard(atlas_, previewBoard(), size, decor);
}

bool App::drawChessDisplaySettings(appearance::Settings& s, float label) {
    bool changed = false;
    // One choice among a few, as radio buttons side by side.
    const auto choices = [&](const char* id, auto& value,
                             std::initializer_list<std::pair<std::decay_t<decltype(value)>, const char*>> items) {
        ImGui::PushID(id);
        bool first = true;
        for (const auto& [v, name] : items) {
            if (!first) ImGui::SameLine();
            first = false;
            if (ImGui::RadioButton(name, value == v) && value != v) {
                value   = v;
                changed = true;
            }
        }
        ImGui::PopID();
    };

    ImGui::Spacing();
    ui::label(TR("Coordinates"), label);
    choices("coordinates", s.coordinates,
            {{appearance::Coordinates::None, TR("No coordinates")},
             {appearance::Coordinates::Inside, TR("In the squares")},
             {appearance::Coordinates::Outside, TR("Around the board")}});
    ui::topic(guide::topics::BoardDisplay);

    // The evaluation bar beside the Board (#246): shown, or its room given to the board.
    ImGui::Spacing();
    if (scroll_to_eval_bar_) {
        ImGui::SetScrollHereY(0.3f);
        scroll_to_eval_bar_ = false;
    }
    ui::label(TR("Evaluation bar"), label);
    ImGui::BeginGroup();
    choices("eval_bar", s.eval_bar, {{true, TR("Beside the board")}, {false, TR("Hidden")}});
    ImGui::EndGroup();
    ImGui::SetItemTooltip("%s", TR("The bar at the left of the Board: the analysis's score, else that of the last move "
                                   "that has one. Hidden, its room goes to the board; the Analysis tab, the graph and "
                                   "the arrows stay. The Engines space keeps its bar. Also from a right click on the "
                                   "bar, and in Ctrl+K."));
    ui::topic(guide::topics::BoardDisplay);

    ImGui::Spacing();
    ui::label(TR("Moves"), label);
    choices("animation", s.animation_ms,
            {{0, TR("Not animated")}, {80, TR("Fast")}, {160, TR("Normal")}, {300, TR("Slow")}});
    ImGui::SetItemTooltip("%s", TR("A piece slides to its square: the moves played, those gone through, the "
                                   "opponent's."));

    ImGui::Spacing();
    ui::label(TR("Input"), label);
    ImGui::BeginGroup();
    changed |= ImGui::Checkbox(TR("One click is enough"), &s.one_click);
    ImGui::SetItemTooltip("%s", TR("A piece that has a single legal move plays it on a click; a square that a single "
                                   "piece can reach receives it on a click."));
    changed |= ImGui::Checkbox(TR("Always promote to a queen"), &s.auto_queen);
    ImGui::SetItemTooltip("%s", TR("A pawn reaching the last rank becomes a queen. Hold Alt as it lands to choose "
                                   "another piece."));
    ImGui::EndGroup();

    ImGui::Spacing();
    ui::label(TR("Notation"), label);
    ImGui::BeginGroup();
    choices("font", s.notation_font,
            {{appearance::NotationFont::Interface, TR("The interface's font")},
             {appearance::NotationFont::Serif, TR("With serifs")},
             {appearance::NotationFont::Mono, TR("Fixed width")}});
    if (s.notation_font == appearance::NotationFont::Serif && !ui::serifFont()) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("(no such font on this system: the interface's is used)"));
    }
    choices("size", s.notation_size, {{90, "90 %"}, {100, "100 %"}, {115, "115 %"}, {130, "130 %"}});
    // Small diagrams in the notation (#183): after the moves marked with Ctrl+D, and the review's key moments.
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Diagrams:"));
    ImGui::SameLine();
    choices("diagrams", s.notation_diagrams,
            {{appearance::NotationDiagrams::Marked, TR("The marked ones")},
             {appearance::NotationDiagrams::KeyMoments, TR("Marked, and the review's key moments")},
             {appearance::NotationDiagrams::None, TR("None")}});
    ImGui::SetItemTooltip("%s", TR("A small board after a move marked with Ctrl+D (or ⊞ in the symbols' bar), as the "
                                   "PDF draws one; with the review's key moments, after its mistakes and blunders too. "
                                   "A click on a diagram goes to its move."));
    ui::topic(guide::topics::AnnotatorTools);
    // The pieces: the set's figurines, or the letters of a language.
    std::string current = s.figurines ? TR("Figurines") : TR("The interface's letters");
    if (!s.figurines && !s.letters.empty())
        for (const auto& l : i18n::languages())
            if (s.letters == l.code) current = l.name;
    ImGui::SetNextItemWidth(px(220));
    if (ImGui::BeginCombo(TR("Pieces##notation_letters"), current.c_str())) {
        if (ImGui::Selectable(TR("Figurines"), s.figurines)) {
            s.figurines = true;
            changed     = true;
        }
        if (ImGui::Selectable(TR("The interface's letters"), !s.figurines && s.letters.empty())) {
            s.figurines = false;
            s.letters.clear();
            changed = true;
        }
        for (const auto& l : i18n::languages()) {
            if (l.language == i18n::Language::Chinese) continue;  // no letters of its own in use
            const auto& letters = pieceLetters(l.language);
            const auto row      = fmt::format("{} ({} {} {} {} {})##{}", l.name, letters[0], letters[1], letters[2],
                                              letters[3], letters[4], l.code);
            if (ImGui::Selectable(row.c_str(), !s.figurines && s.letters == l.code)) {
                s.figurines = false;
                s.letters   = l.code;
                changed     = true;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("%s", TR("The pieces in the moves of the notation and of the analysis: the figurines of the "
                                   "set chosen above, or letters, those of another language than the interface's to "
                                   "read a book written in it. The PGN keeps the English letters."));
    ImGui::EndGroup();
    drawSpellingSettings(label);  // the comments' dictionaries (#183)
    // The section back to its defaults (#226).
    ImGui::Spacing();
    ui::label("", label);
    drawDefaultsCard(DefaultsScope::Appearance);
    return changed;
}

bool App::drawMicrophoneSetting(appearance::Settings& s, float label) {
    bool changed     = false;
    mic_meter_drawn_ = ImGui::GetFrameCount();  // the test stops once the page is left
    ImGui::Spacing();
    ui::label(TR("Microphone"), label);
    ImGui::BeginGroup();
    if (!mic_listed_) {
        mic_list_   = lesson::microphones();
        mic_listed_ = true;
    }
    const std::string current = s.microphone.empty() ? std::string(TR("The system's default")) : s.microphone;
    ImGui::SetNextItemWidth(px(280));
    if (ImGui::BeginCombo("##microphone", current.c_str())) {
        if (ImGui::Selectable(TR("The system's default"), s.microphone.empty())) {
            s.microphone.clear();
            changed = true;
        }
        for (const auto& m : mic_list_)
            if (ImGui::Selectable(m.c_str(), s.microphone == m)) {
                s.microphone = m;
                changed      = true;
            }
        if (!s.microphone.empty() && std::find(mic_list_.begin(), mic_list_.end(), s.microphone) == mic_list_.end()) {
            ImGui::BeginDisabled();
            ImGui::Selectable(trf("{} (not connected)", s.microphone).c_str(), true);
            ImGui::EndDisabled();
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28);
        ImGui::TextUnformatted(
            TR("The microphone a lesson recorded on the Board listens to (Ctrl+R there). Its voice "
               "stays on this computer, in the game's media folder. Other programs call this the "
               "recording device, for a voice-over or an audio commentary."));
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
    ui::topic(guide::topics::LessonRecorded);
    ImGui::SameLine();
    if (ImGui::SmallButton("↻##microphones")) mic_listed_ = false;
    ImGui::SetItemTooltip("%s", TR("The microphones looked for again, one just connected among them"));
    ImGui::SameLine();
    if (ImGui::Button(mic_meter_.on() ? TR("Stop the test") : TR("Test the microphone"))) {
        mic_error_.clear();
        if (mic_meter_.on())
            mic_meter_.stop();
        else if (!mic_meter_.start(s.microphone, mic_error_))
            mic_meter_.stop();
    }
    ImGui::SetItemTooltip("%s", TR("Its level shown while you speak; nothing is recorded. The test stops when you "
                                   "leave this page."));
    ui::topic(guide::topics::LessonRecorded);
    if (changed && mic_meter_.on() && !mic_meter_.start(s.microphone, mic_error_)) mic_meter_.stop();
    if (mic_meter_.on()) {
        const float level = mic_meter_.level();
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, IM_COL32(46, 125, 79, 255));
        ImGui::ProgressBar(level, ImVec2(px(280), px(10)), "");
        ImGui::PopStyleColor();
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("Speak: the bar follows your voice"));
    }
    if (!mic_error_.empty()) {
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(520));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", mic_error_.c_str());
        ImGui::PopTextWrapPos();
    } else if (mic_list_.empty()) {
        ImGui::TextDisabled("%s", TR("No microphone was found: connect one, then ↻."));
    }
    ImGui::EndGroup();
    return changed;
}

bool App::drawSoundTable(appearance::Settings& s, float label) {
    using appearance::SoundKind;
    using appearance::SoundPlace;
    bool changed = false;
    // Asked from a lesson's card (#186): this section brought into sight.
    if (scroll_to_sounds_) {
        ImGui::SetScrollHereY(0.15f);
        scroll_to_sounds_ = false;
    }
    ImGui::Spacing();
    ui::label(TR("Sounds"), label);
    ImGui::BeginGroup();
    const float column = ImGui::GetCursorPosX();
    changed |= ImGui::Checkbox(TR("Sounds in your games"), &s.sounds);
    ImGui::SetItemTooltip("%s", TR("Made by the program, without a sound file: a knock for a move, a heavier one for a "
                                   "capture, a sharp one for a check, two ticks when your clock runs low, two soft "
                                   "notes at the end of a game. Where each is heard is chosen below."));
    ui::topic(guide::topics::Sounds);
    if (s.sounds) {
        ImGui::SameLine(0, px(16));
        ImGui::SetNextItemWidth(px(150));
        changed |= ImGui::SliderInt("##volume", &s.volume, 0, 100, TR("Volume %d %%"));
        if (!sound::ready() && appearance::current().sounds && !options_.scripted) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                               TR("No sound device could be opened: the log says why."));
        }
        const char* places[] = {TR("Live, big screen"), TR("Study Board"), TR("Against an engine"), TR("On Lichess"),
                                TR("Training")};
        const char* kinds[]  = {TR("A move"), TR("A capture"), TR("A check"), TR("The clock running low"),
                                TR("The end of the game")};
        const sound::Kind heard[] = {sound::Kind::Move, sound::Kind::Capture, sound::Kind::Check, sound::Kind::LowClock,
                                     sound::Kind::End};
        // As wide as its columns: the voice's card beside it when the page has room (#250).
        constexpr auto flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg | ImGuiTableFlags_NoHostExtendX;
        if (ImGui::BeginTable("##sound_table", 1 + appearance::SOUND_PLACES, flags)) {
            ImGui::TableSetupColumn("##kind");
            for (const char* p : places) ImGui::TableSetupColumn(p);
            ImGui::TableHeadersRow();
            for (int k = 0; k < appearance::SOUND_KINDS; ++k) {
                ImGui::PushID(k);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(kinds[k]);
                ImGui::SameLine();
                ImGui::BeginDisabled(!sound::ready());
                if (ImGui::SmallButton(TR("Try"))) sound::play(heard[k]);
                ImGui::EndDisabled();
                for (int p = 0; p < appearance::SOUND_PLACES; ++p) {
                    ImGui::TableNextColumn();
                    ImGui::PushID(p);
                    const auto kind  = static_cast<SoundKind>(k);
                    const auto place = static_cast<SoundPlace>(p);
                    bool on          = s.sound_table.has(kind, place);
                    if (ImGui::Checkbox("##on", &on)) {
                        s.sound_table.set(kind, place, on);
                        changed = true;
                    }
                    ImGui::SetItemTooltip("%s · %s", kinds[k], places[p]);
                    ImGui::PopID();
                }
                ImGui::PopID();
            }
            changed |= drawVoiceRow(s);  // the moves said aloud (#250)
            ImGui::EndTable();
        }
        changed |= ImGui::Checkbox(TR("A sound when the analysis swings"), &s.eval_swing_sound);
        ImGui::SetItemTooltip("%s", TR("On the study Board: the evaluation moving by a pawn or more, or a mate found, "
                                       "to look up in time. Never during a game."));
    }
    ImGui::EndGroup();
    // The voice of the moves said aloud (#250, mockup M29): its card beside the table when there is room, else under
    // it, in the table's column.
    if (s.sounds) {
        ImGui::SameLine(0, px(24));
        float width = ImGui::GetContentRegionAvail().x;
        if (width < px(380)) {
            ImGui::NewLine();
            ImGui::SetCursorPosX(column);
            width = std::min(ImGui::GetContentRegionAvail().x, px(640));
        }
        if (const ui::Child holder("##voice_holder", ImVec2(width, 0), ImGuiChildFlags_AutoResizeY); holder)
            changed |= drawVoiceCard(s);
    }
    changed |= drawMicrophoneSetting(s, label);  // a lesson's voice (#186)
    return changed;
}

void App::drawAppearanceSettings(float label) {
    auto s       = appearance::current();
    bool changed = false;
    if (!appearance_theme_set_) {
        appearance_theme_     = ui::currentTheme();
        appearance_theme_set_ = true;
    }

    ImGui::PushID("appearance");
    if (scroll_to_appearance_) {
        ImGui::SetScrollHereY(0.0f);
        scroll_to_appearance_ = false;
    }
    ui::pageTitle(TR("Appearance"), guide::topics::Appearance);
    const float preview = std::floor(px(appearance::current().board3d.on && board3d_.available() ? 320 : 200));

    // In the group, the widgets' column is placed from the group's left: where the other rows have it.
    label -= ImGui::GetCursorPosX();
    ImGui::BeginGroup();
    // The board of one theme at a time: each has its own colours, those of the theme in use on every board.
    ui::label(TR("Board"), label);
    ImGui::BeginGroup();
    if (ImGui::RadioButton(TR("Light theme"), appearance_theme_ == ui::Theme::Light))
        appearance_theme_ = ui::Theme::Light;
    ImGui::SetItemTooltip("%s", TR("The colours of the boards while the theme is light."));
    ImGui::SameLine();
    if (ImGui::RadioButton(TR("Dark theme"), appearance_theme_ == ui::Theme::Dark)) appearance_theme_ = ui::Theme::Dark;
    ImGui::SetItemTooltip("%s", TR("The colours of the boards while the theme is dark."));

    auto& board        = s.board(appearance_theme_);
    const auto colours = appearance::colours(board);
    const auto* preset = appearance::boardPreset(board.preset);
    const auto presets = appearance::boardPresets();
    ImGui::SetNextItemWidth(px(220));
    if (ImGui::BeginCombo("##board_preset", board.preset == appearance::CUSTOM
                                                ? TR("Custom")
                                                : TR(preset ? preset->name : presets.front().name))) {
        for (const auto& p : presets) {
            // The grains are the Chess space's (#192): the Engines space's list is as it was.
            if (p.colours.texture != appearance::Texture::Flat && !chessBoard() && board.preset != p.id) continue;
            // Each preset with its two squares, at the right of its row.
            const ImVec2 at   = ImGui::GetCursorScreenPos();
            const float sq    = ImGui::GetTextLineHeight();
            const float right = at.x + ImGui::GetContentRegionAvail().x;
            if (ImGui::Selectable(fmt::format("{}##{}", TR(p.name), p.id).c_str(), board.preset == p.id)) {
                board.preset = p.id;
                board.custom = p.colours;
                changed      = true;
            }
            auto* dl = ImGui::GetWindowDrawList();
            dl->AddRectFilled(ImVec2(right - 2 * sq, at.y), ImVec2(right - sq, at.y + sq), p.colours.light);
            dl->AddRectFilled(ImVec2(right - sq, at.y), ImVec2(right, at.y + sq), p.colours.dark);
        }
        if (ImGui::Selectable(TR("Custom"), board.preset == appearance::CUSTOM) && board.preset != appearance::CUSTOM) {
            board.custom = colours;
            board.preset = appearance::CUSTOM;
            changed      = true;
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("%s", TR("The colours of the squares on every board of the program, for the theme chosen "
                                   "above. Changing a colour below makes them Custom."));
    ui::topic(guide::topics::Appearance);
    // A colour changed makes the board a custom one, from the colours it had.
    const auto edit = [&](const char* name, ImU32 value, bool alpha, ImU32 appearance::BoardColours::* field) {
        ImVec4 c   = ImGui::ColorConvertU32ToFloat4(value);
        float f[4] = {c.x, c.y, c.z, c.w};
        const auto flags =
            ImGuiColorEditFlags_NoInputs |
            (alpha ? ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreviewHalf : ImGuiColorEditFlags_None);
        if (alpha ? ImGui::ColorEdit4(name, f, flags) : ImGui::ColorEdit3(name, f, flags)) {
            board.custom        = colours;
            board.custom.*field = ImGui::ColorConvertFloat4ToU32(ImVec4(f[0], f[1], f[2], alpha ? f[3] : 1.0f));
            board.preset        = appearance::CUSTOM;
            changed             = true;
        }
    };
    edit(TR("Light squares"), colours.light, false, &appearance::BoardColours::light);
    ImGui::SameLine(0, px(16));
    edit(TR("Dark squares"), colours.dark, false, &appearance::BoardColours::dark);
    ImGui::SameLine(0, px(16));
    edit(TR("Last move"), colours.highlight, true, &appearance::BoardColours::highlight);
    ImGui::SetItemTooltip("%s", TR("Laid over the two squares of the last move: its transparency lets the square's "
                                   "colour through."));
    ImGui::EndGroup();

    // The pieces: a set built in, or the user's folder.
    ImGui::Spacing();
    ui::label(TR("Pieces"), label);
    ImGui::BeginGroup();
    const auto sets      = appearance::pieceSets();
    const auto* set      = appearance::pieceSet(s.pieces);
    const char* set_name = s.pieces == appearance::FOLDER ? TR("Your own folder") : set ? set->name : sets.front().name;
    ImGui::SetNextItemWidth(px(220));
    if (ImGui::BeginCombo("##pieces", set_name)) {
        for (const auto& p : sets) {
            if (ImGui::Selectable(p.name, s.pieces == p.id)) {
                s.pieces = p.id;
                changed  = true;
            }
            ImGui::SetItemTooltip("%s", trf("By {}, under the {} license.", p.author, p.license).c_str());
        }
        if (ImGui::Selectable(TR("Your own folder…"), s.pieces == appearance::FOLDER)) {
            if (s.piece_folder.empty()) {
                dialogs_.openFolder(Dialogs::Purpose::PieceFolder);
            } else {
                s.pieces = appearance::FOLDER;
                changed  = true;
            }
        }
        ImGui::SetItemTooltip("%s", TR("A folder of 12 SVG pictures named wK.svg, wQ.svg, wR.svg, wB.svg, wN.svg, "
                                       "wP.svg and bK.svg … bP.svg: the white and black king, queen, rook, bishop, "
                                       "knight and pawn."));
        ImGui::EndCombo();
    }
    if (set && s.pieces != appearance::FOLDER) {
        ImGui::SetItemTooltip("%s", trf("By {}, under the {} license.", set->author, set->license).c_str());
    }
    if (s.pieces == appearance::FOLDER) {
        ImGui::SameLine();
        if (ImGui::Button(TR("Choose…##pieces"))) dialogs_.openFolder(Dialogs::Purpose::PieceFolder, s.piece_folder);
        ImGui::SameLine();
        if (ImGui::Button(TR("Read again##pieces"))) pieces_dirty_ = true;
        ImGui::SetItemTooltip("%s", TR("After the folder's files were changed."));
        ImGui::TextDisabled("%s", s.piece_folder.c_str());
        if (!pieces_error_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(440));
            ImGui::TextUnformatted(trf("{} The default pieces are drawn meanwhile.", pieces_error_).c_str());
            ImGui::PopTextWrapPos();
            ImGui::PopStyleColor();
        }
    }
    ImGui::EndGroup();

    if (chessBoard()) changed |= drawChessDisplaySettings(s, label);

    // The sounds: in the Chess space, the table of which sound where (#193); the Engines space's line as it was.
    if (chessBoard()) changed |= drawSoundTable(s, label);
    // The move sounds.
    if (!chessBoard()) {
        ImGui::Spacing();
        ui::label(TR("Move sounds"), label);
        ImGui::BeginGroup();
        changed |= ImGui::Checkbox(TR("A sound for each move"), &s.sounds);
        ImGui::SetItemTooltip("%s",
                              TR("A short knock for each move of the game followed, in Live and on the big screen, "
                                 "a heavier one for a capture; not for every game of the mosaic."));
        if (s.sounds) {
            ImGui::SameLine(0, px(16));
            ImGui::SetNextItemWidth(px(150));
            changed |= ImGui::SliderInt("##volume", &s.volume, 0, 100, TR("Volume %d %%"));
            ImGui::SameLine();
            ImGui::BeginDisabled(!sound::ready());
            if (ImGui::SmallButton(TR("Try a move"))) sound::play(sound::Kind::Move);
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Try a capture"))) sound::play(sound::Kind::Capture);
            ImGui::EndDisabled();
            if (!sound::ready() && appearance::current().sounds && !options_.scripted) {
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                                   TR("No sound device could be opened: the log says why."));
            }
        }
        ImGui::EndGroup();
    }

    // The buttons under the boards that show a game.
    ImGui::Spacing();
    ui::label(TR("Boards"), label);
    ImGui::BeginGroup();
    if (ImGui::Checkbox(TR("Navigation buttons under the boards"), &setup_.nav_buttons)) saveSetupSoon();
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", TR("Start position, previous move, next move, last move and Flip, under the boards "
                                   "that show a game: Games, Live, the detached boards and the Board page. Without "
                                   "them, the keys do the same: the left and right arrows, Home, End, and F to flip."));
    }
    // The wheel over the study Board's board (#187): a setting of the Chess space, the Engines space's unchanged.
    if (chessBoard()) {
        loadBoardSettings();
        if (ImGui::Checkbox(TR("The mouse wheel over the board goes through the moves"), &board_.settings.wheel_moves))
            saveBoardSettings();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Down: the next move, up: the move before, on the Board page. Unticked, the "
                                       "wheel scrolls the page."));
    }
    // The analysis's lines on the Board page as arrows, or not: some find them distracting.
    if (ImGui::Checkbox(TR("The analysis's arrows on the Board page"), &board_.settings.arrows)) saveBoardSettings();
    ImGui::SetItemTooltip("%s", TR("The first move of each line of the Board page's analysis drawn as an arrow on the "
                                   "board, in 2D as in 3D. Without them the lines still show the moves."));
    ui::topic(guide::topics::Analysis);
    // On the study Board, a move where the game went another way: a variation at once, or the question.
    if (ImGui::Checkbox(TR("Ask what to do with a move that leaves the game"), &board_.settings.ask_new_move))
        saveBoardSettings();
    ImGui::SetItemTooltip("%s", TR("On the study Board: a variation, a new main line, or the moves after replaced, "
                                   "chosen each time. Without it, such a move starts a variation (Ctrl+Z takes it "
                                   "away); held while the move is made, Ctrl asks all the same and Shift replaces "
                                   "the moves after."));
    if (!chessBoard()) {  // the Chess space's choice is with its notation's (#192)
        changed |= ImGui::Checkbox(TR("Figurines in the notation"), &s.figurines);
        ImGui::SetItemTooltip("%s", TR("The moves of the Board page written with the pieces of the set chosen above "
                                       "(Nf3 becomes a knight and f3), in its moves and its analysis's lines."));
    }
    ImGui::EndGroup();

    // The engines' logos beside their names, off unless asked for.
    ImGui::Spacing();
    ui::label(TR("Logos"), label);
    ImGui::BeginGroup();
    changed |= ImGui::Checkbox(TR("The engines' logos in Live and on the big screen"), &s.engine_logos);
    ImGui::SetItemTooltip("%s", TR("The picture chosen on an engine's card (Engines page) beside its name: in Live, on "
                                   "its cards, and on the big screen. Without them, the names alone; the broadcast "
                                   "web page keeps its logos."));
    ImGui::EndGroup();

    // The Board page's board in 3D, and its light.
    ImGui::Spacing();
    ui::label(TR("3D board"), label);
    ImGui::BeginGroup();
    const bool opengl = render::path() == render::Path::OpenGL;
    ImGui::BeginDisabled(!opengl);
    changed |= ImGui::Checkbox(TR("The Board page's board in 3D"), &s.board3d.on);
    ImGui::SetItemTooltip("%s", TR("The board of the Board page drawn in three dimensions, lit as in a photographer's "
                                   "studio. Hold the right button to turn round it, the wheel to come closer, a click "
                                   "of the wheel to come back. The picture refines for a few seconds while nothing "
                                   "moves, using the graphics card, then rests."));
    ui::topic(guide::topics::Board3d);
    if (s.board3d.on) {
        ImGui::SameLine(0, px(16));
        ImGui::SetNextItemWidth(px(180));
        const int lighting = studioIndex(s.board3d.lighting);
        const auto studios = board3d::studios();
        if (ImGui::BeginCombo("##lighting", studioName(lighting))) {
            for (int i = 0; i < static_cast<int>(studios.size()); ++i) {
                if (ImGui::Selectable(studioName(i), i == lighting)) {
                    s.board3d.lighting = studios[static_cast<std::size_t>(i)].id;
                    changed            = true;
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SetItemTooltip("%s", TR("How the board is lit, as photographers light a still life."));

        // The picture: its exposure and quality, the board's varnish and gloss.
        const float slider = px(200);
        const auto flags   = ImGuiSliderFlags_AlwaysClamp;
        const appearance::Board3d first;
        ImGui::SetNextItemWidth(slider);
        changed |= ImGui::SliderFloat("##exposure", &s.board3d.exposure, -2.0f, 2.0f, TR("Exposure %+.1f"), flags);
        ImGui::SetItemTooltip("%s", TR("Brighter or darker than the lighting makes it, in stops: each one doubles or "
                                       "halves the light."));
        ImGui::SameLine(0, px(16));
        ImGui::SetNextItemWidth(slider);
        changed |= ImGui::SliderInt("##samples", &s.board3d.samples, 32, 4096, TR("Quality %d samples"),
                                    flags | ImGuiSliderFlags_Logarithmic);
        ImGui::SetItemTooltip("%s", TR("The samples the picture is made of before it rests: more is finer, and keeps "
                                       "the graphics card at work longer. Fewer spare a processor's graphics during "
                                       "tournaments."));
        float varnish = s.board3d.varnish * 100.0f;
        ImGui::SetNextItemWidth(slider);
        if (ImGui::SliderFloat("##varnish", &varnish, 0.0f, 100.0f, TR("Varnish %.0f %%"), flags)) {
            s.board3d.varnish = varnish / 100.0f;
            changed           = true;
        }
        ImGui::SetItemTooltip("%s", TR("How much varnish covers the board: none for waxed, matt wood, all of it for a "
                                       "coat that shows the lights."));
        ImGui::SameLine(0, px(16));
        float gloss = s.board3d.gloss * 100.0f;
        ImGui::BeginDisabled(s.board3d.varnish <= 0.0f);
        ImGui::SetNextItemWidth(slider);
        if (ImGui::SliderFloat("##gloss", &gloss, 0.0f, 100.0f, TR("Gloss %.0f %%"), flags)) {
            s.board3d.gloss = gloss / 100.0f;
            changed         = true;
        }
        ImGui::SetItemTooltip("%s", TR("How sharp the varnish's reflections are: satin at 0, a mirror at 100."));
        ImGui::EndDisabled();
        ImGui::SameLine();
        const bool initial = s.board3d.exposure == first.exposure && s.board3d.varnish == first.varnish &&
                             s.board3d.gloss == first.gloss && s.board3d.samples == first.samples;
        ImGui::BeginDisabled(initial);
        if (ImGui::SmallButton(TR("Default##board3d"))) {
            s.board3d.exposure = first.exposure;
            s.board3d.varnish  = first.varnish;
            s.board3d.gloss    = first.gloss;
            s.board3d.samples  = first.samples;
            changed            = true;
        }
        ImGui::SetItemTooltip("%s", TR("The exposure, quality, varnish and gloss as they were at first; the lighting "
                                       "stays."));
        ImGui::EndDisabled();
        // Whose the pieces are, as the 2D sets say it.
        constexpr const char* PIECES_URL = "https://github.com/clarkerubber/Staunton-Pieces";
        ImGui::TextDisabled("%s", TR("The 3D pieces:"));
        ImGui::SameLine();
        ImGui::TextLinkOpenURL("Staunton-Pieces", PIECES_URL);
        ImGui::SetItemTooltip("%s", PIECES_URL);
        ImGui::SameLine();
        ImGui::TextDisabled("%s", trf("by {}, under the {} license.", "clarkerubber", "MIT").c_str());
    }
    ImGui::EndDisabled();
    // Why it cannot be: the window drawn without OpenGL, or a driver that cannot draw it.
    if (!opengl || (s.board3d.on && !board3d_.available())) {
        (void)board3d_.available();
        ImGui::PushStyleColor(ImGuiCol_Text, opengl ? ui::WARN : ImGui::GetColorU32(ImGuiCol_TextDisabled));
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(440));
        ImGui::TextUnformatted(board3d_.why().c_str());
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
    }
    ImGui::EndGroup();
    ImGui::EndGroup();

    // The board of the theme chosen above, as every board will show it.
    ui::sameLineOrWrap(preview + (chessBoard() && s.eval_bar ? evalBarSpace(preview) : 0.0f), px(32));
    drawBoardPreview(appearance_theme_, preview);
    ImGui::PopID();

    if (changed) applyAppearance(s);
}

void App::playGameSound(appearance::SoundPlace place, const chess::Board& after, bool capture) {
    if (!sound::ready()) return;
    using appearance::SoundKind;
    const auto& table = appearance::current().sound_table;
    // The strongest of what the move did, among the sounds wanted here: the end, a check, a capture, a move.
    if (table.has(SoundKind::End, place) && after.isGameOver().second != chess::GameResult::NONE) {
        sound::play(sound::Kind::End);
    } else if (table.has(SoundKind::Check, place) && after.inCheck()) {
        sound::play(sound::Kind::Check);
    } else if (capture) {
        if (table.has(SoundKind::Capture, place)) sound::play(sound::Kind::Capture);
    } else if (table.has(SoundKind::Move, place)) {
        sound::play(sound::Kind::Move);
    }
}

void App::hearMoves(int slot) {
    if (slot < 0 || slot >= static_cast<int>(slot_views_.size())) return;
    const auto& v      = slot_views_[static_cast<std::size_t>(slot)];
    const int frame    = ImGui::GetFrameCount();
    const auto plies   = v.state.has_game ? v.state.moves.size() : std::size_t{0};
    auto& heard        = heard_[slot];
    const bool follows = heard.frame >= frame - 1 && heard.game == v.state.game_id;
    if (follows && plies > heard.plies && heard_frame_ != frame && sound::ready()) {
        // Its last move said aloud where the voice is ticked for Live (#250), else its sound.
        const auto move = v.state.moves.back().move;
        auto before     = v.board;
        before.unmakeMove(move);
        hearMove(appearance::SoundPlace::Live, before, move, v.board, -1);
        heard_frame_ = frame;
    }
    heard = {v.state.game_id, plies, frame};
}

// ---------------------------------------------------------------------------
// Engine logos

const App::LogoTexture* App::engineLogo(const std::string& engine) {
    const auto e =
        std::find_if(engines_.begin(), engines_.end(), [&](const EngineEntry& x) { return x.name == engine; });
    if (e == engines_.end() || e->logo.empty()) return nullptr;
    const auto [it, made] = logo_textures_.try_emplace(e->logo);
    auto& logo            = it->second;
    if (made) {
        std::string error;
        if (!logos::plainName(e->logo)) {
            error = trf("{} is not a file of the logos folder.", e->logo);
        } else if (const auto image = logos::load(storage_.logosDir() / e->logo, logos::TEXTURE_SIDE, error)) {
            logo.large  = render::createTexture(image->width, image->height, image->rgba.data());
            logo.width  = image->width;
            logo.height = image->height;
            if (logo.large == ImTextureID_Invalid) error = TR("The picture could not be made a texture.");
            if (!render::mipmapped()) {
                if (const auto small = logos::load(storage_.logosDir() / e->logo, SMALL_LOGO, error))
                    logo.small = render::createTexture(small->width, small->height, small->rgba.data());
            }
        }
        logo.error = error;
        if (!error.empty()) Console::instance().add(trf("The logo of {} cannot be shown: {}", engine, error), true);
    }
    return logo.large != ImTextureID_Invalid ? &logo : nullptr;
}

float App::drawEngineLogo(const std::string& engine, float height) {
    const auto* logo = engineLogo(engine);
    if (!logo || logo->width <= 0 || logo->height <= 0) return 0.0f;
    const float w   = std::min(height * logo->width / logo->height, height * 2.5f);
    const float h   = w * logo->height / logo->width;
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, height));
    ImGui::GetWindowDrawList()->AddImage(logo->texture(h * ImGui::GetIO().DisplayFramebufferScale.y),
                                         ImVec2(at.x, at.y + (height - h) / 2),
                                         ImVec2(at.x + w, at.y + (height + h) / 2));
    return w;
}

void App::drawLogoRow(int index, float label) {
    if (index < 0 || index >= static_cast<int>(engines_.size())) return;
    const auto& e = engines_[static_cast<std::size_t>(index)];
    ui::label(TR("Logo"), label);
    if (drawEngineLogo(e.name, ImGui::GetFrameHeight()) > 0) {
        ImGui::SameLine();
    } else if (e.logo.empty()) {
        ImGui::TextDisabled("%s", TR("None"));
        ImGui::SameLine();
    }
    if (ImGui::Button(TR("Choose…##logo"))) {
        dialogs_.openFile(Dialogs::Purpose::EngineLogo,
                          {{TR("Pictures (PNG, JPEG, SVG)"), "png;jpg;jpeg;svg"}, {TR("All files"), "*"}});
    }
    ImGui::SetItemTooltip("%s",
                          TR("A PNG, JPEG or SVG picture of 2 MB at most, shown beside the engine's name in Live "
                             "and on the big screen (when the logos are on, in Settings › Appearance) and on the "
                             "broadcast web page. A copy is kept in the profile's folder logos: the picture chosen "
                             "can be moved or deleted."));
    if (!e.logo.empty()) {
        ImGui::SameLine();
        if (ImGui::Button(TR("Remove##logo"))) {
            removeEngineLogo(index);
            return;
        }
        ImGui::SetItemTooltip("%s", TR("Takes the logo away from this engine, and its copy from the profile's folder "
                                       "logos unless another engine has it."));
    }
    if (!e.logo.empty() && !appearance::current().engine_logos) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label);
        ImGui::TextDisabled("%s", TR("Not shown: the logos are off in Settings › Appearance."));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Show the logos"))) {
            auto s         = appearance::current();
            s.engine_logos = true;
            applyAppearance(s);
        }
    }
    // Why it is not shown: the copy in the logos folder gone or damaged, or the picture chosen refused.
    std::string problem;
    if (const auto it = logo_textures_.find(e.logo); !e.logo.empty() && it != logo_textures_.end())
        problem = it->second.error;
    if (logo_error_for_ == e.name && !logo_error_.empty()) problem = logo_error_;
    if (!problem.empty()) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label);
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(problem.c_str());
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
    }
}

void App::setEngineLogo(int index, const std::string& picture) {
    if (index < 0 || index >= static_cast<int>(engines_.size())) return;
    auto& e = engines_[static_cast<std::size_t>(index)];
    std::string error;
    const auto name = logos::import(fs::path(picture), storage_.logosDir(), e.name, error);
    logo_error_for_ = e.name;
    logo_error_     = error.empty() ? std::string() : trf("The logo was not changed: {}", error);
    if (name.empty()) return;
    const auto old = e.logo;
    e.logo         = name;
    // The same picture chosen again, or one whose copy could not be read before: read anew.
    if (const auto it = logo_textures_.find(name); it != logo_textures_.end()) {
        stale_textures_.push_back(it->second.large);
        stale_textures_.push_back(it->second.small);
        logo_textures_.erase(it);
    }
    storage_.saveEngines(engines_);
    if (old != name) forgetLogoFile(old);
    ++logos_version_;
}

void App::removeEngineLogo(int index) {
    if (index < 0 || index >= static_cast<int>(engines_.size())) return;
    auto& e        = engines_[static_cast<std::size_t>(index)];
    const auto old = e.logo;
    e.logo.clear();
    logo_error_.clear();
    storage_.saveEngines(engines_);
    forgetLogoFile(old);
    ++logos_version_;
}

void App::forgetLogoFile(const std::string& file) {
    if (file.empty()) return;
    // A duplicated engine has the same file.
    if (std::any_of(engines_.begin(), engines_.end(), [&](const EngineEntry& e) { return e.logo == file; })) return;
    if (const auto it = logo_textures_.find(file); it != logo_textures_.end()) {
        stale_textures_.push_back(it->second.large);
        stale_textures_.push_back(it->second.small);
        logo_textures_.erase(it);
    }
    std::error_code ec;
    if (logos::plainName(file)) fs::remove(storage_.logosDir() / file, ec);
}

}  // namespace fcg
