// The Board page's functions of RookStudio's own, out of view_board.cpp so that it stays close to fastchess-gui's and
// its releases merge without conflicts (#108): a move played as a variation, in place of the moves after or as asked,
// the notation's symbols, its changes undone and made again, its marks and comments, the keys of the moves, the field
// a move is typed in.

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>  // ImTextCharToUtf8

#include <SDL3/SDL.h>
#include <fmt/include/fmt/format.h>

#include <study/comment_langs.hpp>
#include <study/comment_links.hpp>
#include <study/game_clean.hpp>
#include <study/game_marks.hpp>
#include <study/nags.hpp>
#include <study/query.hpp>
#include <study/score_sheet.hpp>

#include "app.hpp"
#include "board_nav.hpp"
#include "board_text.hpp"
#include "clean_labels.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "notation_view.hpp"
#include "piece_letters.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

}  // namespace

void App::boardPlayAsked(chess::Move move) {
    if (boardSessionMove(move)) return;               // the answer to a training session's question (#76, #80–#82)
    if (visit_) return visitAnswer(move);             // the answer to the guided visit's question (#94)
    if (liveGuessTakes(move)) return;                 // a guess of a live game's next move, apart from it (#210)
    if (onlineShown()) return onlineMoveAsked(move);  // a game on Lichess: sent, waiting for Enter or its turn (#84)
    if (botShown()) {                                 // the Lichess bot's game: its engine plays it (#85)
        boardToast(TR("The bot plays this game: its moves are its engine's"));
        return;
    }
    auto& b = board_;
    // In a game the user plays, a move typed is theirs, at their turn only (#83); a game kept waits for Resume.
    if (b.humanGame()) {
        if (b.humanTurn())
            boardMove(move);
        else if (b.match_state.paused)
            boardToast(TR("The game is paused: P resumes it"));  // (#218)
        return;
    }
    if (engine_game_ && engine_game_->waiting) {
        boardToast(TR("The game waits: Resume it first (Enter)"));
        return;
    }
    if (!chessBoard()) return boardPlay(move);
    // Only a move that would start a variation is asked about: the line's next move, or one a variation starts with,
    // is played as it is.
    auto trial            = b.tree;
    const auto variations = trial.variations.size();
    (void)playInTree(trial, b.variant, b.line, b.ply, move);
    if (trial.variations.size() == variations) return boardPlay(move);
    const auto& io = ImGui::GetIO();
    if (io.KeyShift) return boardPlayAs(move, NewMove::Replace);
    if (io.KeyCtrl || b.settings.ask_new_move) {
        new_move_       = move;
        new_move_at_    = io.MousePos;
        new_move_frame_ = ImGui::GetFrameCount();
        return;
    }
    boardPlay(move);
}

void App::boardPlayAs(chess::Move move, NewMove as) {
    auto& b = board_;
    if (as == NewMove::Variation) return boardPlay(move);
    auto before = boardSnapshot();
    int line = b.line, ply = b.ply;
    if (as == NewMove::Replace) {
        // The moves after the position taken away in the line that holds them, then the move played there.
        std::tie(line, ply) = truncateAt(b.tree, ownerOf(b.tree, b.line, b.ply), b.ply + 1);
        std::tie(line, ply) = playInTree(b.tree, b.variant, line, ply, move);
        boardToast(TR("The moves after replaced · Ctrl+Z gives them back"));
    } else {
        std::tie(line, ply) = playInTree(b.tree, b.variant, line, ply, move);
        line                = promoteVariation(b.tree, line);
        boardToast(TR("New main line · the moves it replaces became a variation · Ctrl+Z undoes it"));
    }
    b.game = lineOf(b.tree, line);
    showBoardLine(line, ply);
    boardChanged(std::move(before));
}

void App::drawNewMoveQuestion() {
    constexpr const char* kId = "##new_move";
    if (!new_move_) return;
    // Opened the frame after the move: the click that made it does not close it.
    if (!ImGui::IsPopupOpen(kId)) {
        if (ImGui::GetFrameCount() <= new_move_frame_ + 1) return;
        ImGui::OpenPopup(kId);
        ImGui::SetNextWindowPos(new_move_at_, ImGuiCond_Appearing);
    }
    std::optional<NewMove> as;
    chess::Move move;
    {
        const ui::Popup popup(kId);
        if (!popup) {  // a click elsewhere: the move is not played
            new_move_.reset();
            return;
        }
        const auto& b  = board_;
        const auto san = localSan(GamePosition(b.game, b.chess960, b.variant, b.ply).san(*new_move_));  // #215
        ImGui::TextDisabled("%s", trf("{}: the game went another way here", san).c_str());
        struct Choice {
            NewMove as;
            const char* label;
            const char* key;
            ImGuiKey imgui_key;
        };
        static constexpr Choice choices[] = {{NewMove::Variation, N_("A variation"), "V", ImGuiKey_V},
                                             {NewMove::MainLine, N_("A new main line"), "M", ImGuiKey_M},
                                             {NewMove::Replace, N_("Replace the moves after"), "R", ImGuiKey_R}};
        for (const auto& c : choices) {
            if (ImGui::Selectable(TR(c.label), c.as == NewMove::Variation, 0, ImVec2(px(240), 0))) as = c.as;
            ImGui::SameLine(px(250));
            ImGui::TextDisabled("%s", c.key);
            if (ImGui::IsKeyPressed(c.imgui_key, false)) as = c.as;
        }
        ImGui::TextDisabled("%s", TR("Enter: a variation · Esc: not played"));
        if (keyboard::enterPressed()) as = NewMove::Variation;
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            new_move_.reset();
            ImGui::CloseCurrentPopup();
        }
        if (as) {
            move = *new_move_;
            new_move_.reset();
            ImGui::CloseCurrentPopup();
        }
    }
    if (as) boardPlayAs(move, *as);  // once the popup is ended
}


std::string nagText(uint8_t nag) {
    const auto sign = nag == study::DIAGRAM_NAG ? std::string_view("⊞") : study::nagSign(nag);  // #183
    if (sign.empty()) return fmt::format("${}", nag);
    // A sign the font lacks: written as in plain text.
    static const std::pair<std::string_view, const char*> plain[] = {
        {"⩲", "+="},  {"⩱", "=+"},  {"⨀", "(.)"}, {"⟳", "@"},   {"⇆", "<=>"}, {"⨁", "(+)"}, {"⌓", ">="},
        {"∆", "/\\"}, {"∇", "\\/"}, {"≅", "=/∞"}, {"⟷", "<->"}, {"⇗", "/^"},  {"⊥", "_|_"}, {"⊞", "[#]"}};
    unsigned int c = 0;
    ImTextCharFromUtf8(&c, sign.data(), sign.data() + sign.size());
    if (c >= 0x80 && !ImGui::GetFont()->IsGlyphInFont(static_cast<ImWchar>(c)))
        for (const auto& [from, to] : plain)
            if (from == sign) return to;
    return std::string(sign);
}

ImU32 nagColour(uint8_t nag) {
    switch (nag) {
        case 1:
            return IM_COL32(40, 150, 70, 255);
        case 2:
            return IM_COL32(230, 120, 30, 255);
        case 3:
            return IM_COL32(26, 165, 160, 255);
        case 4:
            return IM_COL32(210, 50, 50, 255);
        case 5:
            return IM_COL32(80, 130, 215, 255);
        case 6:
            return IM_COL32(200, 155, 30, 255);
        default:
            return 0;
    }
}

BoardPage::Snapshot App::boardSnapshot() const { return fcg::boardSnapshot(board_); }

void App::boardChanged(BoardPage::Snapshot before) { fcg::boardChanged(board_, std::move(before)); }

void App::boardUndo(bool redo) {
    if (!fcg::boardUndo(board_, redo)) return;
    boardToast(redo ? TR("Change made again") : TR("Change undone · Ctrl+Y makes it again"));
}

MoveNotes* App::boardNotes() {
    auto& b = board_;
    return b.ply == 0 ? &b.start_notes : notesAt(b.tree, b.line, b.ply);
}

void App::boardClearMarks() {
    auto& b          = board_;
    MoveNotes* notes = boardNotes();
    if (!notes || (notes->arrows.empty() && notes->squares.empty())) return;
    auto before = boardSnapshot();
    notes->arrows.clear();
    notes->squares.clear();
    boardChanged(std::move(before));
    b.game = lineOf(b.tree, b.line);
    boardToast(TR("Marks cleared · Ctrl+Z brings them back"));
}

void App::boardToast(std::string text) {
    board_.toast      = std::move(text);
    board_.toast_time = ImGui::GetTime();
}

void App::boardComment(bool before, bool assistant) {
    auto& b = board_;
    if (b.ply <= 0) return;
    const MoveNotes* notes = notesAt(b.tree, b.line, b.ply);
    if (!notes) return;
    // On the language the notation shows, a pill's choice too (#190).
    const auto place  = before      ? study::CommentPlace::Before
                        : assistant ? study::CommentPlace::Assistant
                                    : study::CommentPlace::After;
    const auto chosen = b.lang_shown.find(commentKey(study::untaggedOf(*notes, place), study::langsOf(*notes, place)));
    auto e = commentEditor(*notes, before, assistant, i18n::languageCode(),
                           chosen == b.lang_shown.end() ? std::string_view{} : std::string_view(chosen->second));
    e.line = ownerOf(b.tree, b.line, b.ply - 1);
    e.ply  = b.ply;
    b.comment_edit = std::move(e);
    b.lang_card    = false;
}

void App::boardCommentDone() {
    auto& b = board_;
    if (!b.comment_edit) return;
    const auto e = *b.comment_edit;
    b.comment_edit.reset();
    auto before = boardSnapshot();
    if (!editComment(b.tree, e, e.text.data())) return;
    boardChanged(std::move(before));
    b.game = lineOf(b.tree, b.line);
}

void App::boardSetNag(uint8_t nag) {
    auto& b = board_;
    if (b.ply <= 0) return;
    auto before      = boardSnapshot();
    MoveNotes* notes = notesAt(b.tree, b.line, b.ply);
    if (!notes) return;
    toggleNag(notes->nags, nag);
    boardChanged(std::move(before));
    b.game = lineOf(b.tree, b.line);
}

void App::boardToggleCritical() {
    auto& b = board_;
    if (b.ply <= 0) return;
    auto before      = boardSnapshot();
    MoveNotes* notes = notesAt(b.tree, b.line, b.ply);
    if (!notes) return;
    // A critical position (#161, M18): a command of the move's comment, kept with the game as arrows are.
    auto& commands = notes->commands;
    const auto it  = std::find(commands.begin(), commands.end(), std::string(study::CRITICAL_MARK));
    const bool on  = it == commands.end();
    if (on)
        commands.emplace_back(study::CRITICAL_MARK);
    else
        commands.erase(it);
    boardChanged(std::move(before));
    b.game = lineOf(b.tree, b.line);
    boardToast(on ? TR("A critical position, kept with the game · Alt+K takes it off")
                  : TR("No longer a critical position · Ctrl+Z brings it back"));
}

void App::boardTypeNag(unsigned int sign) {
    auto& b = board_;
    if (b.ply <= 0) return;
    char utf8[8]{};
    ImTextCharToUtf8(utf8, sign);
    const double now     = ImGui::GetTime();
    const bool following = !b.nag_typed.empty() && now - b.nag_time < 0.8;
    auto typed           = following ? b.nag_typed + utf8 : std::string(utf8);
    auto made            = study::nagTyped(typed);
    if (!made.nag && !made.prefix) {  // not one with those before: a new start
        typed = utf8;
        made  = study::nagTyped(typed);
    }
    const bool continued = typed.size() > std::string_view(utf8).size() && b.nag_applied != 0;
    b.nag_typed          = typed;
    b.nag_time           = now;
    if (!made.nag) {
        if (!continued) b.nag_applied = 0;
        return;  // the next sign says which
    }
    auto before      = boardSnapshot();
    MoveNotes* notes = notesAt(b.tree, b.line, b.ply);
    if (!notes) return;
    if (continued) {
        // The second sign of "!!", "=+", "+/-": its symbol in place of the first's, in the same change.
        std::erase(notes->nags, b.nag_applied);
        if (std::find(notes->nags.begin(), notes->nags.end(), *made.nag) == notes->nags.end())
            toggleNag(notes->nags, *made.nag);
    } else {
        toggleNag(notes->nags, *made.nag);
        boardChanged(std::move(before));
    }
    b.nag_applied = *made.nag;
    b.game        = lineOf(b.tree, b.line);
}

void App::boardSetSymbol(const BarSymbol& symbol, bool other) {
    auto& b = board_;
    if (b.ply <= 0) return;
    uint8_t nag = symbol.nag;
    if (symbol.white) {
        // The side that played the move shown; the side to move for zugzwang; Shift: the other.
        const bool mover_black =
            GamePosition(b.game, b.chess960, b.variant, b.ply - 1).sideToMove() == chess::Color::BLACK;  // #215
        bool black             = symbol.to_move ? !mover_black : mover_black;
        if (other) black = !black;
        nag = study::nagOfSide(symbol.nag, black);
    }
    boardSetNag(nag);
}

void App::boardEditKeys() {
    auto& b        = board_;
    const auto& io = ImGui::GetIO();
    if (io.WantTextInput) return;  // a field has the keys: the move typed, a comment
    if (question_edit_) return;    // the author's question being written has Enter, Esc and Del (#130)
    // A game against an engine (#83): its keys while it lasts (Ctrl+Z takes back, Alt+H a hint, the moves typed);
    // Enter reviews it once it is over.
    if (engineGameKeys()) return;
    // A game on Lichess (#84): Enter sends the move waiting, Escape takes it back; the moves typed.
    if (onlineGameKeys()) return;
    // The repair panel of a score sheet's moves waiting (#166) has Enter, 1 to 4 and Escape while it shows; an
    // event's game, Ctrl+Enter and Ctrl+← Ctrl+→.
    const bool repairing = repairTakesKeys();
    if (repairing) repairKeys();
    eventKeys();
    // Enter writes a comment, unless a move of the tree is chosen (Up, Down): it plays it then.
    const bool tree_chosen = board_side_tab_ == 2 && tree_row_ >= 0;
    if (b.ply > 0 && !io.KeyCtrl && !io.KeyAlt && !tree_chosen && !b.clean_open && !b.earlier_open && !b.merge_open &&
        !b.compare_open && !linkCardTakesKeys() && !toRepertoireKeys() && !repairing && !spellHoldsKeys() &&
        !video_attach_ && !lesson_card_ && keyboard::enterPressed())  // a video's or a lesson's card has Enter (#186)
        boardComment(io.KeyShift);
    // Ctrl+Z: the game put into the repertoire taken back while its panel shows it (#178), else the game's last change.
    // While a lesson records (#186), the game's edits are not undone: the steps already said would point elsewhere.
    const auto refused = [&] {
        if (!lesson_rec_) return false;
        boardToast(TR("Not while recording: it would rewrite what the lesson has said"));
        return true;
    };
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z) && !refused()) {
        if (to_rep_.open && to_rep_.undo)
            undoToRepertoire();
        else
            boardUndo(false);
    }
    if (chessBoard() && keys::pressedAnywhere("to_repertoire")) openToRepertoire();  // #178
    if (chessBoard() && !lesson_rec_ && keys::pressedAnywhere("comment")) commentBoardMove();  // M5, board 3
    if (chessBoard() && keys::pressedAnywhere("why_not")) whyNotHere();            // #94
    if (chessBoard() && keys::pressedAnywhere("critical")) boardToggleCritical();  // #161
    if (chessBoard() && keys::pressedAnywhere("guess_next")) toggleLiveGuess();    // #210
    if (chessBoard()) annotatorKeys();  // folds, a diagram, a null move (#183)
    if ((ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Y) ||
         ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z)) &&
        !refused())
        boardUndo(true);
    if (b.ply > 0 && ImGui::IsKeyPressed(ImGuiKey_Delete, false) && !refused()) {
        auto before            = boardSnapshot();
        const auto [line, ply] = truncateAt(b.tree, b.line, b.ply);
        boardChanged(std::move(before));
        b.line = line;
        b.game = lineOf(b.tree, line);
        b.ply  = std::clamp(ply, 0, static_cast<int>(b.game.moves.size()));
        b.selected.reset();
        boardToast(TR("Moves deleted · Ctrl+Z brings them back"));
    }
    if (const int owner = b.ply > 0 ? ownerOf(b.tree, b.line, b.ply - 1) : -1;
        owner >= 0 && ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_UpArrow)) {
        auto before    = boardSnapshot();
        const int line = promoteVariation(b.tree, owner);
        boardChanged(std::move(before));
        b.line = line;
        b.game = lineOf(b.tree, line);
        b.ply  = std::clamp(b.ply, 0, static_cast<int>(b.game.moves.size()));
        boardToast(line < 0 ? TR("The main line now · Ctrl+Z undoes it") : TR("Variation moved up · Ctrl+Z undoes it"));
    }
    for (const ImWchar c : io.InputQueueCharacters)  // − and + are the repertoire panel's while it shows (#178)
        if (study::nagSignChar(static_cast<char32_t>(c)) && !(toRepertoireKeys() && (c == '-' || c == '+')))
            boardTypeNag(c);
    // Through a long game (#187): ↓ into the variation of the next move (again: the next one), ↑ out of it; Ctrl+G a
    // move by its number, Ctrl+F a move or a word. The Tree tab's chosen line keeps ↑ ↓.
    // A sheet's list of games keeps ↑ ↓ (#189).
    const bool plain = !io.KeyCtrl && !io.KeyAlt && !io.KeyShift && !boardSheetTakesArrows();
    if (plain && !tree_chosen && ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
        if (const auto into = enterVariation(b.tree, b.line, b.ply))
            showBoardLine(into->first, into->second);
        else
            boardToast(TR("No variation replaces the next move"));
    }
    if (plain && !tree_chosen && ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
        if (const auto out = leaveVariation(b.tree, b.line, b.ply)) showBoardLine(out->first, out->second);
    }
    if (keys::pressedAnywhere("go_to_move")) {
        b.go_open    = true;
        b.find_open  = false;
        b.find_focus = true;
        b.go_text.fill(0);
        b.go_error.clear();
    }
    if (keys::pressedAnywhere("find")) {
        b.find_open  = true;
        b.go_open    = false;
        b.find_focus = true;
    }
    boardMoveKeys();
}

void App::boardFindHits() {
    auto& b   = board_;
    b.find_of = b.find_text.data();
    b.find_hits.clear();
    std::string query = b.find_of;
    while (!query.empty() && query.back() == ' ') query.pop_back();
    while (!query.empty() && query.front() == ' ') query.erase(0, 1);
    if (query.empty()) return;
    // A move as the notation writes it, in the language's letters or in English ones, its check sign aside; a word of
    // the comments, case and accents aside.
    const auto bare = [](std::string text) {
        std::erase_if(text, [](char c) { return c == '+' || c == '#' || c == '!' || c == '?'; });
        for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return text;
    };
    const auto move_q = bare(query);
    const auto word_q = study::foldText(query);
    for (const auto& [line, ply] : treeOrder(b.tree)) {
        const auto& moves = line < 0 ? b.tree.main.moves : b.tree.variations[static_cast<std::size_t>(line)].moves;
        const int base    = line < 0 ? 0 : b.tree.variations[static_cast<std::size_t>(line)].from;
        const auto& m     = moves[static_cast<std::size_t>(ply - base - 1)];
        const bool move   = !m.san.empty() && (bare(m.san) == move_q || bare(localSan(m.san)) == move_q);
        const bool word =
            word_q.size() >= 2 &&
            study::foldText(study::allText(m.notes.before, m.notes.before_langs) + " " +  // every language (#190)
                            study::allText(m.notes.after, m.notes.after_langs) + " " +
                            study::allText(m.notes.assistant, m.notes.assistant_langs))
                    .find(word_q) != std::string::npos;
        if (move || word) b.find_hits.emplace_back(line, ply);
    }
}

void App::drawBoardFindBar() {
    auto& b = board_;
    if (!b.go_open && !b.find_open) return;
    const bool focus = std::exchange(b.find_focus, false);
    if (b.go_open) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Go to move"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(90));
        if (focus) ImGui::SetKeyboardFocusHere();
        const bool enter  = ImGui::InputTextWithHint("##go_move", "34…", b.go_text.data(), b.go_text.size(),
                                                     ImGuiInputTextFlags_EnterReturnsTrue);
        const bool escape = ImGui::IsItemActive() && ImGui::IsKeyPressed(ImGuiKey_Escape);
        ImGui::SameLine();
        if (!b.go_error.empty())
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s", b.go_error.c_str());
        else
            ImGui::TextDisabled("%s", TR("34: White's move · 34… or 34b: Black's · in the line shown · Enter · Esc"));
        if (enter) {
            const auto asked = moveNumber(b.go_text.data());
            const GamePosition start(b.game, b.chess960, b.variant, 0);  // a variant's too (#215)
            const int ply = asked ? plyOfMove(start.fullMoveNumber(), start.sideToMove() == chess::Color::BLACK,
                                              asked->first, asked->second)
                                  : 0;
            if (ply >= 1 && ply <= static_cast<int>(b.game.moves.size())) {
                b.ply = ply;
                b.preview.reset();
                b.go_open = false;
                b.go_error.clear();
            } else {
                b.go_error   = asked ? trf("No move {}{} in the line shown", asked->first, asked->second ? "…" : ".")
                                     : std::string(TR("A move's number: 34, or 34… for Black's"));
                b.find_focus = true;
            }
        }
        if (escape) {
            b.go_open = false;
            b.go_error.clear();
        }
        return;
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Find in the game"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(180));
    if (focus) ImGui::SetKeyboardFocusHere();
    const bool enter   = ImGui::InputTextWithHint("##find_game", TR("a move or a word"), b.find_text.data(),
                                                  b.find_text.size(), ImGuiInputTextFlags_EnterReturnsTrue);
    const bool active  = ImGui::IsItemActive() || enter;
    const bool escape  = ImGui::IsItemActive() && ImGui::IsKeyPressed(ImGuiKey_Escape);
    const bool changed = b.find_of != b.find_text.data();
    if (changed) {
        boardFindHits();
        b.find_at = b.find_hits.empty() ? -1 : 0;
    }
    if (enter && !b.find_hits.empty()) {
        const int n  = static_cast<int>(b.find_hits.size());
        b.find_at    = ((ImGui::GetIO().KeyShift ? b.find_at - 1 : b.find_at + 1) % n + n) % n;
        b.find_focus = true;  // Enter leaves the field: it is given the keys back for the next one
    }
    if ((changed || enter) && b.find_at >= 0) {
        const auto [line, ply] = b.find_hits[static_cast<std::size_t>(b.find_at)];
        showBoardLine(line, ply);
    }
    ImGui::SameLine();
    if (b.find_of.empty())
        ImGui::TextDisabled("%s", TR("a move (Qc2) or a word of the comments · Enter: the next · Shift+Enter: the "
                                     "one before · Esc"));
    else if (b.find_hits.empty())
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", TR("Not in this game"));
    else
        ImGui::TextUnformatted(trf("{} of {}", b.find_at + 1, b.find_hits.size()).c_str());
    (void)active;
    if (escape) b.find_open = false;
}

void App::drawBoardClean() {
    auto& b = board_;
    loadBoardSettings();
    auto& parts = b.settings.clean_parts;
    ImGui::TextUnformatted(TR("Clean the game"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("in place of the moves · Esc: back to them"));
    // The scope: the whole game, or after the move shown.
    if (b.ply <= 0) b.clean_after = false;
    if (ImGui::RadioButton(TR("The whole game"), !b.clean_after)) b.clean_after = false;
    ImGui::SameLine();
    ImGui::BeginDisabled(b.ply <= 0);
    const auto shown =
        b.ply > 0 && b.ply <= static_cast<int>(b.game.moves.size())
            ? fmt::format("{}{}{}", GamePosition(b.game, b.chess960, b.variant, b.ply - 1).fullMoveNumber(),
                          b.game.moves[static_cast<std::size_t>(b.ply - 1)].mover == chess::Color::WHITE ? "." : "…",
                          localSan(b.game.moves[static_cast<std::size_t>(b.ply - 1)].san))
            : std::string();
    // At the start there is no move shown: the choice greyed, without its brackets.
    if (ImGui::RadioButton(shown.empty() ? TR("After the move shown") : trf("After the move shown ({})", shown).c_str(),
                           b.clean_after))
        b.clean_after = true;
    ImGui::EndDisabled();
    auto& plies            = b.settings.clean_plies;
    plies                  = std::clamp(plies, CUT_PLIES_MIN, CUT_PLIES_MAX);
    const CleanScope scope = b.clean_after ? CleanScope{b.line, b.ply, plies} : CleanScope{-1, -1, plies};
    const auto count       = cleanCount(b.tree, scope);
    if (ImGui::BeginTable("##clean_parts", 2, ImGuiTableFlags_SizingStretchSame)) {
        for (std::size_t p = 0; p < CLEAN_PARTS; ++p) {
            const auto part = static_cast<CleanPart>(p);
            if (part == CleanPart::LongVariations) continue;  // a line of its own, under the others
            ImGui::TableNextColumn();
            bool on = (parts & cleanBit(part)) != 0;
            if (ImGui::Checkbox(fmt::format("{}##clean{}", cleanPartLabel(part), p).c_str(), &on)) {
                parts = on ? parts | cleanBit(part) : parts & ~cleanBit(part);
                saveBoardSettings();
            }
            ImGui::SameLine();
            ImGui::TextDisabled("%d", count[part]);
        }
        ImGui::EndTable();
    }
    // The long variations cut to a length (#183, mockup M24, board "Annotator", point 6), the first of them named.
    std::string example;
    if (count.cut_example >= 0) {
        const auto& var  = b.tree.variations[static_cast<std::size_t>(count.cut_example)];
        const auto line  = lineOf(b.tree, count.cut_example);
        const auto named = [&](int ply) {
            if (ply < 0 || ply >= static_cast<int>(line.moves.size())) return std::string();
            const auto at = boardAt(line, b.chess960, ply);
            return fmt::format("{}{}{}", at.fullMoveNumber(), at.sideToMove() == chess::Color::WHITE ? "." : "…",
                               localSan(line.moves[static_cast<std::size_t>(ply)].san));
        };
        example = trf("{}… ends at {}", named(var.from), named(var.from + plies - 1));
    }
    if (drawCleanCut(parts, plies, &count, example, "##clean_cut")) saveBoardSettings();
    const auto going = cleanSummary(count, parts);
    ImGui::PushTextWrapPos();
    if (going.empty())
        ImGui::TextUnformatted(TR("Nothing ticked here: nothing goes."));
    else
        ImGui::TextUnformatted(trf("Going: {}", going).c_str());
    ImGui::TextDisabled("%s", TR("The game keeps its moves, its headers and its database; the assistant's comments "
                                 "are written again in one gesture."));
    ImGui::PopTextWrapPos();
    ImGui::BeginDisabled(going.empty());
    const bool go = ImGui::Button(fmt::format("{} · {}", TR("Clean"), TR("Enter")).c_str()) ||
                    (!going.empty() && !ImGui::GetIO().WantTextInput && keyboard::enterPressed());
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(fmt::format("{} · {}", TR("Cancel"), TR("Esc")).c_str()) || ImGui::IsKeyPressed(ImGuiKey_Escape))
        b.clean_open = false;
    if (go) {
        auto before      = boardSnapshot();
        const int line   = cleanedLine(b.tree, parts, scope, b.line);
        const int branch = line < 0 && b.line >= 0 ? branchPly(b.tree, b.line, b.ply) : b.ply;  // the line goes
        cleanTree(b.tree, parts, scope);
        boardChanged(std::move(before));
        b.ply  = branch;
        b.line = line;
        b.game = lineOf(b.tree, b.line);
        b.ply  = std::clamp(b.ply, 0, static_cast<int>(b.game.moves.size()));
        b.selected.reset();
        b.clean_open = false;
        boardToast(trf("Cleaned: {} · Ctrl+Z brings them back", going));
    }
}

void App::openCommentLink(const CommentLink& link) {
    if (link.web) {
        SDL_OpenURL(link.url.c_str());
        return;
    }
    const auto& g   = link.game;
    auto& s         = shelf();
    const auto same = [&](const study::Snapshot& snap, study::GameId id) {
        if (id >= snap.games() || snap.deleted(id)) return false;
        const auto row = snap.row(id);
        return row.white == g.white && row.black == g.black && study::dateText(row.date) == g.date &&
               row.round == g.round;
    };
    const auto open = [&](std::size_t index, const std::shared_ptr<const study::Snapshot>& snap, study::GameId id) {
        readOnBoard(study::importedPgn(snap->game(id)), g.label);
        board_.ply = std::clamp(g.ply, 0, static_cast<int>(board_.game.moves.size()));
        BoardOrigin origin;
        origin.folder = s.entries()[index].folder;
        origin.name   = s.entries()[index].name;
        origin.id     = id;
        board_origin_ = std::move(origin);
        page_         = Page::Board;
    };
    // Its database, under its number.
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        if (s.entries()[i].source || s.entries()[i].name != g.database) continue;
        if (const auto db = s.open(i)) {
            const auto snap = db->snapshot();
            if (same(*snap, g.number)) {
                open(i, snap, g.number);
                return;
            }
        }
    }
    // Else by its headers, in every database of the user's.
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        if (s.entries()[i].source) continue;
        const auto db = s.open(i);
        if (!db) continue;
        const auto snap = db->snapshot();
        for (study::GameId id = 0; id < snap->games(); ++id)
            if (same(*snap, id)) {
                const auto where = s.entries()[i].name;
                open(i, snap, id);
                boardToast(trf("Not under its number in “{}”: found in “{}”", g.database, where));
                return;
            }
    }
    boardToast(trf("The game quoted is in none of your databases: {} – {}, {}", g.white, g.black, g.date));
}

void App::drawCommentLinkCard() {
    auto& b = board_;
    if (!b.link_card) return;
    if (!ImGui::BeginPopup("##comment_link")) {
        // Closed by a click elsewhere: back to the comment.
        b.link_card = false;
        if (b.comment_edit) b.comment_edit->focus = b.comment_edit->end = true;
        return;
    }
    // The games it may quote: the one chosen in the Databases page's list, then the recent ones from a database.
    struct Pick {
        study::GameLink link;
        std::string where;
    };
    std::vector<Pick> picks;
    const auto& s     = shelf();
    const auto linkOf = [&](std::size_t index, const study::Snapshot& snap, study::GameId id, int ply) {
        study::GameLink l;
        const auto row  = snap.row(id);
        l.database      = s.entries()[index].name;
        l.number        = id;
        l.white         = std::string(row.white);
        l.black         = std::string(row.black);
        l.date          = study::dateText(row.date);
        l.round         = std::string(row.round);
        l.ply           = ply;
        const auto year = row.date >> 9;
        l.label         = year ? fmt::format("{} – {}, {} {}", row.white, row.black, row.event, year)
                               : fmt::format("{} – {}, {}", row.white, row.black, row.event);
        return l;
    };
    if (db_selected_ >= 0 && db_selected_ < static_cast<int>(s.entries().size()) && db_view_ && db_view_->snapshot &&
        db_row_ < db_view_->ids.size() && !s.entries()[static_cast<std::size_t>(db_selected_)].source)
        picks.push_back({linkOf(static_cast<std::size_t>(db_selected_), *db_view_->snapshot, db_view_->ids[db_row_], 0),
                         TR("chosen in the list")});
    for (const auto& r : recent_games_) {
        if (!r.origin || r.origin->linked || picks.size() >= 6) continue;
        for (std::size_t i = 0; i < s.entries().size(); ++i)
            if (s.entries()[i].folder == r.origin->folder)
                if (const auto db = shelf().open(i)) {
                    const auto snap = db->snapshot();
                    if (r.origin->id < snap->games())
                        picks.push_back({linkOf(i, *snap, r.origin->id, r.ply), TR("recent")});
                }
    }
    ImGui::TextUnformatted(TR("A link in the comment"));
    const int was_tab = b.link_tab;
    if (ImGui::RadioButton(TR("A game"), b.link_tab == 0)) b.link_tab = 0;
    ImGui::SameLine();
    if (ImGui::RadioButton(TR("A web page"), b.link_tab == 1)) b.link_tab = 1;
    ImGui::SameLine();
    // A picture (#186): copied into the game's media folder, shown under the comment.
    if (ImGui::RadioButton(TR("A picture…"), b.link_tab == 2)) b.link_tab = 2;
    ImGui::SetItemTooltip("%s", TR("A JPEG or PNG picture, copied into the game's media folder and shown under the "
                                   "comment; a click on it enlarges it. Other programs call this an image in a "
                                   "comment."));
    ui::topic(guide::topics::CommentPicture);
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("← →"));
    // ← → from one to the other, no field having the keys.
    if (!ImGui::GetIO().WantTextInput) {
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) b.link_tab = std::max(0, b.link_tab - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) b.link_tab = std::min(2, b.link_tab + 1);
    }
    const bool tab_changed = b.link_tab != was_tab;
    bool insert            = false;
    std::string text;
    if (b.link_tab == 0) {
        if (picks.empty())
            ImGui::TextDisabled("%s", TR("No game to quote: choose one in a database's list, or open one first."));
        b.link_pick = std::clamp(b.link_pick, 0, std::max(0, static_cast<int>(picks.size()) - 1));
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
            b.link_pick = std::min(b.link_pick + 1, static_cast<int>(picks.size()) - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) b.link_pick = std::max(b.link_pick - 1, 0);
        for (int i = 0; i < static_cast<int>(picks.size()); ++i) {
            const auto& p = picks[static_cast<std::size_t>(i)];
            if (ImGui::Selectable(fmt::format("{}  ·  {}##pick{}", p.link.label, p.where, i).c_str(), i == b.link_pick,
                                  0, ImVec2(ImGui::GetFontSize() * 30, 0))) {
                b.link_pick = i;
                insert      = true;
            }
        }
        if (!picks.empty() && keyboard::enterPressed()) insert = true;
        if (insert && !picks.empty()) {
            const auto& l = picks[static_cast<std::size_t>(b.link_pick)].link;
            text          = l.label + " " + study::gameLinkCommand(l);
        }
    } else if (b.link_tab == 2) {
        // Its caption, then the system's file dialog; the command goes in the comment once the file is copied.
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24);
        if (ImGui::IsWindowAppearing() || tab_changed) ImGui::SetKeyboardFocusHere();
        const bool enter =
            ImGui::InputTextWithHint("##picture_caption", TR("Its caption (none is fine)"), b.link_text.data(),
                                     b.link_text.size(), ImGuiInputTextFlags_EnterReturnsTrue);
        if (ImGui::Button(TR("Choose the picture…")) || enter) {
            b.link_card = false;
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            askCommentPicture();
            return;
        }
        ui::topic(guide::topics::CommentPicture);
        ImGui::TextDisabled("%s", TR("JPEG or PNG, copied into the game's media folder"));
        ui::topic(guide::topics::CommentPicture);
    } else {
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24);
        if (ImGui::IsWindowAppearing() || tab_changed) ImGui::SetKeyboardFocusHere();
        ImGui::InputTextWithHint("##link_text", TR("The link's words"), b.link_text.data(), b.link_text.size());
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24);
        const bool enter = ImGui::InputTextWithHint("##link_url", "https://…", b.link_url.data(), b.link_url.size(),
                                                    ImGuiInputTextFlags_EnterReturnsTrue);
        std::string url  = b.link_url.data();
        const bool good  = url.rfind("https://", 0) == 0 || url.rfind("http://", 0) == 0;
        if (!url.empty() && !good)
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                               TR("The address begins with https:// (or http://)"));
        if (ImGui::Button(TR("Insert")) || enter) insert = good;
        if (insert) {
            const std::string words = b.link_text.data();
            text                    = (words.empty() ? "" : words + " ") + "<" + url + ">";
        }
    }
    ImGui::TextDisabled("%s", TR("Enter: inserted at the end of the comment · Esc: back to it"));
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape);
    if ((insert && !text.empty()) || escape) {
        if (insert && b.comment_edit) {
            auto& buffer    = b.comment_edit->text;
            std::string now = buffer.data();
            now += (now.empty() || now.back() == ' ' ? "" : " ") + text;
            if (now.size() < buffer.size()) {
                buffer.fill(0);
                std::copy(now.begin(), now.end(), buffer.begin());
            }
        }
        b.link_card = false;
        if (b.comment_edit) b.comment_edit->focus = b.comment_edit->end = true;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void App::openCommentLangCard() {
    auto& b = board_;
    if (!b.comment_edit || b.comment_edit->assistant) return;
    b.lang_card       = true;
    b.lang_card_asked = true;  // opened where the notation draws it
    b.lang_code.fill(0);
    b.lang_error.clear();
    // The first of the program's languages the comment does not have, English first.
    const auto& e  = *b.comment_edit;
    const auto has = [&](const char* code) {
        for (int i = 0; i < static_cast<int>(e.tabs.size()); ++i)
            if (study::sameLanguage(tabLanguage(e, i), code)) return true;
        return false;
    };
    const auto& langs = i18n::languages();
    b.lang_pick       = 0;
    for (int i = 0; i < static_cast<int>(langs.size()); ++i)
        if (!has(langs[static_cast<std::size_t>(i)].code)) {
            b.lang_pick = i;
            break;
        }
    for (int i = 0; i < static_cast<int>(langs.size()); ++i)
        if (std::string_view(langs[static_cast<std::size_t>(i)].code) == "en" && !has("en")) b.lang_pick = i;
}

void App::drawCommentLangCard(std::optional<ImVec2> at) {
    auto& b = board_;
    if (!b.lang_card) return;
    if (std::exchange(b.lang_card_asked, false)) {
        if (at) ImGui::SetNextWindowPos(*at);
        ImGui::OpenPopup("##comment_lang");
    }
    if (!ImGui::BeginPopup("##comment_lang")) {
        // Closed by a click elsewhere: back to the comment.
        b.lang_card = false;
        if (b.comment_edit) b.comment_edit->focus = b.comment_edit->end = true;
        return;
    }
    ui::requestCjkFont();  // 中文 among the names
    std::optional<ui::TopicRegion> topic(std::in_place, guide::topics::CommentLanguages);
    const auto& langs = i18n::languages();
    const int count   = static_cast<int>(langs.size());
    ImGui::TextUnformatted(TR("The comment in another language"));
    ImGui::TextDisabled("%s", TR("A tab each: nothing is translated, the texts are yours"));
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) b.lang_pick = std::min(b.lang_pick + 1, count - 1);
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) b.lang_pick = std::max(b.lang_pick - 1, 0);
    std::string chosen;
    // The row highlighted is the one Enter takes: never the keyboard navigation's, which would frame another.
    ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
    for (int i = 0; i < count; ++i) {
        const auto& l = langs[static_cast<std::size_t>(i)];
        bool has      = false;  // a tab of it already: chosen, it is shown
        if (b.comment_edit)
            for (int t = 0; t < static_cast<int>(b.comment_edit->tabs.size()); ++t)
                has = has || study::sameLanguage(tabLanguage(*b.comment_edit, t), l.code);
        if (ImGui::Selectable(fmt::format("{}{}##lang{}", l.name, has ? "  ✓" : "", i).c_str(), i == b.lang_pick, 0,
                              ImVec2(ImGui::GetFontSize() * 16, 0)))
            chosen = l.code;
    }
    ImGui::PopItemFlag();
    ImGui::Separator();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Another, by its code:"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7);
    if (ImGui::IsWindowAppearing() || std::exchange(b.lang_code_focus, false)) ImGui::SetKeyboardFocusHere();
    // The field keeps ↑ and ↓ from the navigation (the history callback), for the list above.
    const bool typed =
        ImGui::InputTextWithHint("##lang_code", "nl, pl, el…", b.lang_code.data(), b.lang_code.size(),
                                 ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackHistory,
                                 [](ImGuiInputTextCallbackData*) { return 0; });
    std::string code = b.lang_code.data();
    while (!code.empty() && code.back() == ' ') code.pop_back();
    while (!code.empty() && code.front() == ' ') code.erase(0, 1);
    if (!b.lang_error.empty()) ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", b.lang_error.c_str());
    ImGui::TextDisabled("%s", TR("↑ ↓ and Enter: a language · a code and Enter: another · Esc: back to the comment"));
    if (chosen.empty() && (typed || keyboard::enterPressed()))
        chosen = code.empty() ? langs[static_cast<std::size_t>(std::clamp(b.lang_pick, 0, count - 1))].code : code;
    const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape);
    if (!chosen.empty() && b.comment_edit && !commentLanguage(*b.comment_edit, chosen)) {
        b.lang_error      = TR("A language's code is two or three letters, a region after a hyphen: nl, pl, pt-br");
        b.lang_code_focus = true;
        chosen.clear();
    }
    if (!chosen.empty() || escape) {
        b.lang_card = false;
        b.lang_error.clear();
        if (b.comment_edit) b.comment_edit->focus = b.comment_edit->end = true;
        ImGui::CloseCurrentPopup();
    }
    topic.reset();  // its group ends inside the popup
    ImGui::EndPopup();
}

void App::boardMoveKeys() {
    auto& b        = board_;
    const auto& io = ImGui::GetIO();
    if (io.WantTextInput) return;
    // On the study Board, a digit opens it too (#166): a time for the move shown ("1:12"), a result ("1-0"); not the
    // digits the overlays' bar or the repair panel takes.
    const bool sheet = sheetBoard() && !b.overlay_bar;
    const bool panel = repairTakesKeys();
    for (const ImWchar c : io.InputQueueCharacters) {
        const bool digit = sheet && c >= '0' && c <= '9' && !(panel && c >= '1' && c <= '4');
        const bool drops = b.variant == study::Variant::Crazyhouse;  // "@d6", "P@d6" (#215)
        if (!b.move_typed && !io.KeyCtrl && !io.KeyAlt && (beginsMove(c, i18n::language(), drops) || digit)) {
            // Its letter as UTF-8: the Russian letters are two bytes (#66).
            b.move_typed.emplace();
            ImTextCharToUtf8(b.move_typed->data(), c);
            b.move_focus = true;
            b.move_for   = BoardPage::MoveFor::Play;
            b.move_error.clear();
        }
    }
}

void App::drawMoveField() {
    auto& b = board_;
    if (!b.move_typed) return;
    if (b.variantGame()) return drawVariantMoveField();  // its rules' moves (#215, view_board_variant.cpp)
    const auto language = i18n::language();
    // The study Board's own game: a score sheet typed (#166), its times, its moves kept waiting (Tab), its repairs.
    const bool sheet = sheetBoard();
    if (!sheet) b.move_for = BoardPage::MoveFor::Play;
    // During the opponent's turn of a live game on Lichess, the user's moves, made in advance (#84).
    const auto board = boardForPicking(boardAt(b.game, b.chess960, b.ply));
    // Focused, the field would select its text, which the next letter would replace: the cursor after it instead. The
    // arrows choose among the moves offered. On the study Board, Tab keeps a move waiting, and 1 to 4 in the empty
    // field choose among the repair panel's moves.
    struct Keys {
        bool at_end = false;
        int step    = 0;
        bool tab    = false;
        bool choose = false;
        int digit   = 0;
    };
    static Keys keys;
    keys.step   = 0;
    keys.tab    = false;
    keys.digit  = 0;
    keys.choose = sheet && b.move_for == BoardPage::MoveFor::Play && b.move_typed->data()[0] == 0 && repairShown();
    if (b.move_focus) {
        ImGui::SetKeyboardFocusHere();
        b.move_focus = false;
        keys.at_end  = true;
    }
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * (sheet ? 11 : 8));
    const ImGuiInputTextFlags sheet_flags =
        sheet ? ImGuiInputTextFlags_CallbackCompletion | ImGuiInputTextFlags_CallbackCharFilter : 0;
    const bool enter = ImGui::InputTextWithHint(
        "##move_typed", TR("A move"), b.move_typed->data(), b.move_typed->size(),
        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackAlways |
            ImGuiInputTextFlags_CallbackHistory | sheet_flags,
        [](ImGuiInputTextCallbackData* data) {
            auto* k = static_cast<Keys*>(data->UserData);
            if (data->EventFlag == ImGuiInputTextFlags_CallbackHistory) {
                k->step += data->EventKey == ImGuiKey_UpArrow ? -1 : 1;
            } else if (data->EventFlag == ImGuiInputTextFlags_CallbackCompletion) {
                k->tab = true;
            } else if (data->EventFlag == ImGuiInputTextFlags_CallbackCharFilter) {
                if (k->choose && data->EventChar >= '1' && data->EventChar <= '4') {
                    k->digit = static_cast<int>(data->EventChar - '0');
                    return 1;
                }
            } else if (k->at_end) {
                data->CursorPos = data->SelectionStart = data->SelectionEnd = data->BufTextLen;
                k->at_end                                                   = false;
            }
            return 0;
        },
        &keys);
    if (sheet && ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride))
        ImGui::SetTooltip("%s", TR("A move, then its time if the sheet has one: “Bd3 1:12” the time left, “Bd3 "
                                   "+3:40” the time spent. A time alone goes on the move shown; “1-0”, “0-1” or "
                                   "“1/2” is the result. Tab keeps a move that cannot be played as written."));
    if (keys.digit > 0) b.repair_choice = keys.digit - 1;
    if (ImGui::IsItemDeactivated() && !enter && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        b.move_typed.reset();
        b.move_for = BoardPage::MoveFor::Play;
        return;
    }
    // The legal moves it may be, as the notation writes them: in the language's letters first, then those English
    // letters find (#66). On the study Board, the move without the times typed after it.
    const std::string typed     = b.move_typed->data();
    const std::string move_text = sheet ? typedMoveText() : typed;
    const auto matches = sheet && b.move_for != BoardPage::MoveFor::Play ? std::vector<TypedMove>{}
                                                                         : typedMoves(board, move_text, language);
    if (typed != b.move_choice_of) {
        b.move_choice    = 0;
        b.move_choice_of = typed;
        if (sheet) b.move_error.clear();  // what was said of the text before (#166)
    }
    if (!matches.empty())
        b.move_choice = std::clamp(b.move_choice + keys.step, 0, static_cast<int>(matches.size()) - 1);
    std::optional<chess::Move> play;
    // The study Board's own: a result, a time, a move kept waiting, a repair, a pair inserted (#166).
    bool handled = false;
    if (sheet && (enter || keys.tab)) handled = sheetFieldEnter(typed, keys.tab && !enter, play);
    if (!b.move_typed) return;  // closed by it
    // A null move typed as the PGN writes it (#183), never in check.
    if (enter && !handled && !play && sheet && (move_text == "--" || move_text == "Z0")) {
        if (board.inCheck()) {
            b.move_error = TR("No null move in check: the side to move must answer the check");
            b.move_focus = true;
            return;
        }
        b.move_typed.reset();
        b.move_for = BoardPage::MoveFor::Play;
        boardNullMove();
        return;
    }
    if (enter && !handled && !play) {
        // The move chosen with the arrows; else the text read as a whole move, in the language's letters, then in
        // English ones (a piece named on two files where one would do); else the first move offered.
        if (b.move_choice > 0 && b.move_choice < static_cast<int>(matches.size()))
            play = matches[static_cast<std::size_t>(b.move_choice)].move;
        for (const auto as : {language, i18n::Language::English}) {
            if (play) break;
            auto san = englishTyped(move_text, as);
            std::erase_if(san, [](char c) { return c == '!' || c == '?'; });  // a symbol typed after it
            try {
                const auto m = chess::uci::parseSan(board, san);
                chess::Movelist legal;
                chess::movegen::legalmoves(legal, board);
                if (m != chess::Move::NO_MOVE && std::find(legal.begin(), legal.end(), m) != legal.end()) play = m;
            } catch (...) {
            }
        }
        if (!play && !matches.empty()) play = matches.front().move;
        if (!play) {
            b.move_error = TR("Not a legal move here");
            // At the end of a line, a score sheet's move is kept as written and the sheet goes on (#166).
            if (sheet && b.ply == static_cast<int>(b.game.moves.size()))
                b.move_error += " · " + std::string(TR("Tab keeps it as written"));
            b.move_focus = true;
        }
    }
    ImGui::SameLine();
    if (!b.move_error.empty()) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s", b.move_error.c_str());
    } else if (sheet && drawSheetFieldHint(typed)) {
        // what Enter does with a result, a time, a move kept waiting, or in the field's other uses
    } else if (matches.empty()) {
        ImGui::TextDisabled("%s", TR("No legal move begins so"));
    } else {
        // The moves offered, the one Enter plays in the accent; a click plays one. Those English letters find where
        // the language reads another piece, after their piece's name: "rook (English)".
        static const char* const english_names[] = {N_("king (English)"), N_("queen (English)"), N_("rook (English)"),
                                                    N_("bishop (English)"), N_("knight (English)")};

        const auto& style = ImGui::GetStyle();
        bool marked       = false;
        for (std::size_t i = 0; i < matches.size() && i < 8; ++i) {
            const auto& m = matches[i];
            if (m.english && !marked) {
                marked           = true;
                const int index  = m.english == chess::PieceType::KING     ? 0
                                   : m.english == chess::PieceType::QUEEN  ? 1
                                   : m.english == chess::PieceType::ROOK   ? 2
                                   : m.english == chess::PieceType::BISHOP ? 3
                                                                           : 4;
                const auto label = trf("· {}", TR(english_names[index]));
                ui::sameLineOrWrap(ImGui::CalcTextSize(label.c_str()).x, px(6));
                ImGui::TextDisabled("%s", label.c_str());
            }
            const float w = ImGui::CalcTextSize(m.shown.c_str()).x + style.FramePadding.x * 2;
            if (i > 0 || marked) ui::sameLineOrWrap(w, px(4));
            const bool chosen = static_cast<int>(i) == b.move_choice;
            if (chosen) {
                ImGui::PushStyleColor(ImGuiCol_Button, ui::ACCENT);
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32_WHITE);
            }
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::SmallButton(m.shown.c_str())) play = m.move;
            ImGui::PopID();
            if (chosen) ImGui::PopStyleColor(2);
        }
        if (matches.size() > 8) {
            ui::sameLineOrWrap(ImGui::CalcTextSize("…").x, px(4));
            ImGui::TextDisabled("…");
        }
        // How to choose, and the English letters that find the same moves ("Ng" for the German "Sg"), said when they
        // do: the Russian "К" finds the king's moves too, which "N" does not.
        std::string note   = TR("↑ ↓ choose, Enter plays");
        const auto english = englishTyped(typed, language);
        if (english != englishTyped(typed, i18n::Language::English)) {
            const auto raw = [](const std::vector<TypedMove>& list) {
                std::vector<uint16_t> out;
                for (const auto& m : list) out.push_back(m.move.move());
                std::sort(out.begin(), out.end());
                return out;
            };
            if (raw(typedMoves(board, english, i18n::Language::English)) == raw(matches))
                note += " · " + trf("“{}” gives the same", english);
        }
        ui::sameLineOrWrap(ImGui::CalcTextSize(note.c_str()).x, px(8));
        ImGui::TextDisabled("%s", note.c_str());
    }
    if (play) {
        // The times typed after it go on the move once it is played (#166).
        std::optional<int64_t> clock, emt;
        if (sheet) {
            const auto entry = study::readTypedEntry(typed, study::clockReading(b.tree.main.header("TimeControl")));
            clock            = entry.clock_ms;
            emt              = entry.emt_ms;
        }
        auto before        = sheet && (clock || emt) ? boardSnapshot() : BoardPage::Snapshot{};
        const auto undos   = b.undo.size();
        const int was_line = b.line;
        const int was_ply  = b.ply;
        b.move_typed.reset();
        b.move_for = BoardPage::MoveFor::Play;
        boardPlayAsked(*play);
        if (sheet && (clock || emt) && (b.ply != was_ply || b.line != was_line))
            sheetMovePlayed(std::move(before), undos, clock, emt);
    }
}

namespace {

// The notation's keys, under the symbol bar; in a tooltip while a video takes the room (#186).
const char* notationKeysHelp() {
    return TR(
        "Enter: a comment after the move · Shift+Enter: before it · ! and ?: the move's "
        "symbols, = + - ~: the position's (+=, +/-, +-…), the others from the bar or Ctrl+K · "
        "↓ ↑: into and out of the variations · Ctrl+G: a move by its number · Ctrl+F: find · "
        "Del: the moves from here · Alt+↑: the variation up · Ctrl+Z, Ctrl+Y · another move: "
        "a variation, with Shift it replaces the moves after, with Ctrl a choice · the right "
        "button on the board: arrows and squares (Shift red, Alt blue, both yellow)");
}

}  // namespace

void App::drawBoardNagBar() {
    const float top     = ImGui::GetCursorPosY();
    const bool compact  = videoCompact();
    const auto measured = [&] { video_.bar_h[compact ? 1 : 0] = ImGui::GetCursorPosY() - top; };
    // A video's panel above takes the room (#186): the symbols a click away, the keys in a tooltip and at F1.
    if (compact) {
        if (ImGui::SmallButton(video_.bars ? TR("Symbols ▾") : TR("Symbols ▸"))) video_.bars = !video_.bars;
        ImGui::SetItemTooltip("%s", video_.bars ? TR("Fold the symbols' bar, to give the moves room under the video")
                                                : TR("The symbols' bar, folded while the video takes the room"));
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered() && ImGui::BeginTooltip()) {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30);
            ImGui::TextUnformatted(notationKeysHelp());
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
        if (!video_.bars) {
            drawTheoryChip();  // what the theory studies say here: the Tree tab (#77)
            measured();
            drawBoardToast();
            return;
        }
    }
    auto& b                = board_;
    const MoveNotes* notes = b.ply > 0 && b.ply <= static_cast<int>(b.game.moves.size())
                                 ? &b.game.moves[static_cast<std::size_t>(b.ply - 1)].notes
                                 : nullptr;
    // In three groups: the move, the position, the play; the third folded under More… (#182, mockup M19, board 1).
    static const char* const groups[] = {N_("The move"), N_("The position"), N_("The play")};
    const auto has                    = [&](uint8_t nag) {
        return notes && std::find(notes->nags.begin(), notes->nags.end(), nag) != notes->nags.end();
    };
    ImGui::BeginDisabled(!notes);
    for (int g = 0; g < 3; ++g) {
        if (g == 2 && !b.settings.nag_more) break;
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR(groups[g]));
        ImGui::SameLine(px(100));
        bool first = true;
        for (const auto& s : barSymbols()) {
            if (s.group != g) continue;
            const bool on = has(s.nag) || (s.white && has(static_cast<uint8_t>(s.nag + 1)));
            if (!first) ui::sameLineOrWrap(px(30), px(2));
            first = false;
            if (on) ImGui::PushStyleColor(ImGuiCol_Button, ui::ACCENT);
            ImGui::PushID(s.nag);
            if (ImGui::Button(nagText(s.nag).c_str(), ImVec2(px(30), 0))) boardSetSymbol(s, ImGui::GetIO().KeyShift);
            ImGui::PopID();
            if (on) ImGui::PopStyleColor();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                std::string tip = TR(s.name);
                if (s.white)
                    tip += "\n" + std::string(s.to_move ? TR("For the side to move; Shift+click: the other side")
                                                        : TR("For the side that just moved; Shift+click: the other "
                                                             "side"));
                if (study::nagBefore(s.nag)) tip += "\n" + std::string(TR("Shown before the move"));
                tip += "\n" + (s.white ? trf("Standard numbers ${} and ${}", s.nag, s.nag + 1)
                                       : trf("Standard number ${}", s.nag));
                ImGui::SetTooltip("%s", tip.c_str());
            }
        }
        if (g == 0) {
            // A diagram after the move (#183): $220, drawn small in the notation and in the PDF.
            const bool on = has(study::DIAGRAM_NAG);
            ui::sameLineOrWrap(px(30), px(2));
            if (on) ImGui::PushStyleColor(ImGuiCol_Button, ui::ACCENT);
            if (ImGui::Button("##diagram_mark", ImVec2(px(30), 0))) boardToggleDiagram();
            if (on) ImGui::PopStyleColor();
            const ImVec2 a = ImGui::GetItemRectMin(), z = ImGui::GetItemRectMax();
            ui::drawIcon(ImGui::GetWindowDrawList(), ui::Icon::Grid, ImVec2((a.x + z.x) / 2, (a.y + z.y) / 2),
                         ImGui::GetFontSize() * 0.85f, ImGui::GetColorU32(ImGuiCol_Text));
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", (nagName(study::DIAGRAM_NAG) + "\n" +
                                         TR("Drawn small in the notation and in the PDF; a click on it goes to its "
                                            "move. Other programs call it a diagram mark.") +
                                         "\n" + trf("Standard number ${}", static_cast<int>(study::DIAGRAM_NAG)))
                                            .c_str());
            ui::topic(guide::topics::AnnotatorTools);
        }
        if (g == 1 || g == 2) {
            if (g == 1 && b.settings.nag_more) continue;
            ImGui::SameLine(0, px(10));
            ImGui::EndDisabled();
            if (ImGui::SmallButton(b.settings.nag_more ? TR("Less") : TR("More…"))) {
                b.settings.nag_more = !b.settings.nag_more;
                saveBoardSettings();
            }
            ImGui::BeginDisabled(!notes);
        }
    }
    ImGui::EndDisabled();
    drawTheoryChip();  // what the theory studies say here: the Tree tab (#77)
    if (!compact) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetColorU32(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%s", notationKeysHelp());
        ImGui::PopStyleColor();
    }
    measured();
    drawBoardToast();
}

void App::drawBoardToast() {
    // A change said for a moment; its line not counted in what surrounds the moves (layoutVideo(), #186).
    const float top = ImGui::GetCursorPosY();
    if (ImGui::GetTime() - board_.toast_time < 4.0)
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", board_.toast.c_str());
    video_.toast_h = ImGui::GetCursorPosY() - top;
}

}  // namespace fcg
