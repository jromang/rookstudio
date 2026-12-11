// A game of one of Lichess's variants on the Board (#215, mockup M28, board "Variants", points 8 to 10): drawn from its
// own board (board_variant.hpp), crazyhouse's reserves above and below it, three-check's checks given and the king of
// the hill's distance to the centre beside the players' names, the four centre squares ringed, racing kings' last rank
// marked; its moves made by a click, a drag, a piece dropped from the reserve or a move typed; its rule and its end
// under it. Its positions never go to a chess::Board.

#include <algorithm>
#include <optional>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>  // ImTextCharToUtf8

#include <fmt/include/fmt/format.h>

#include "app.hpp"
#include "appearance.hpp"
#include "board_nav.hpp"
#include "board_text.hpp"
#include "board_variant.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "piece_letters.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

using study::Variant;
using study::VariantBoard;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The colour of the mark the right button draws, as the chess board's: green; Shift (or Ctrl) red, Alt blue, both
// yellow.
char markColourKey() {
    const auto& io = ImGui::GetIO();
    if (io.KeyShift && io.KeyAlt) return 'Y';
    if (io.KeyShift || io.KeyCtrl) return 'R';
    if (io.KeyAlt) return 'B';
    return 'G';
}

// A variant's move as the board marks it, from one square to another: chess.hpp's types know no drop nor king.
chess::Move markedMove(chess::Move move) {
    if (study::isDrop(move) || study::isKingPromotion(move))
        return chess::Move::make<chess::Move::NORMAL>(move.from(), move.to());
    return move;
}

// The accent's blue, faint: what the variant adds to the board, as the mockup tints it.
ImU32 soft(int alpha) { return (ui::ACCENT & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha) << IM_COL32_A_SHIFT); }

constexpr chess::PieceType KINDS[5] = {chess::PieceType::PAWN, chess::PieceType::KNIGHT, chess::PieceType::BISHOP,
                                       chess::PieceType::ROOK, chess::PieceType::QUEEN};

const char* kindName(int kind) {
    static const char* const names[] = {N_("pawn"), N_("knight"), N_("bishop"), N_("rook"), N_("queen")};
    return TR(names[std::clamp(kind, 0, 4)]);
}

}  // namespace

bool App::variantRefuses(VariantOff what) {
    if (!board_.variantGame()) return false;
    boardToast(variantOffText(board_.variant, what));
    return true;
}

float App::variantReserveHeight() const {
    return board_.variant == Variant::Crazyhouse ? ImGui::GetFrameHeight() * 1.3f + ImGui::GetStyle().ItemSpacing.y
                                                 : 0.0f;
}

float App::variantLineHeight() const {
    return board_.variantGame() ? (ImGui::GetTextLineHeightWithSpacing() + px(10)) * 2 : 0.0f;
}

void App::drawVariantReserve(const VariantBoard& board, int side, float size) {
    if (board_.variant != Variant::Crazyhouse) return;
    auto& b           = board_;
    auto* dl          = ImGui::GetWindowDrawList();
    const float h     = ImGui::GetFrameHeight() * 1.3f;
    const ImVec2 p0   = ImGui::GetCursorScreenPos();
    const auto colour = side == study::WHITE_SIDE ? chess::Color::WHITE : chess::Color::BLACK;
    // Its pieces may be picked at its turn, in a game edited here (not a game followed or played live), or in the
    // user's game against an engine at their turn (#215).
    const bool playing = b.humanGame();
    const bool live    = !playing && ((b.match && b.match_state.running && b.watching) || onlineShown() || botShown());
    const bool mine    = board.sideToMove() == side && !live && (!playing || b.humanTurn());
    const char* label = TR("Reserve");
    const ImVec2 ls   = ImGui::CalcTextSize(label);
    dl->AddText(ImVec2(p0.x + px(4), p0.y + (h - ls.y) / 2), ui::MUTED, label);
    float x  = p0.x + px(4) + ls.x + px(12);
    bool any = false;
    for (int kind = study::PAWN; kind <= study::QUEEN; ++kind) {
        const int count = board.inReserve(side, kind);
        if (count <= 0) continue;
        any                = true;
        const auto piece   = chess::Piece(KINDS[kind], colour);
        const bool picked  = mine && b.selected_drop == kind;
        const auto counted = count > 1 ? fmt::format("×{}", count) : std::string();
        const float cw     = counted.empty() ? 0.0f : ImGui::CalcTextSize(counted.c_str()).x + px(2);
        const float w      = h + cw + px(4);
        ImGui::SetCursorScreenPos(ImVec2(x, p0.y));
        ImGui::PushID(side * 8 + kind);
        const bool pressed = ImGui::InvisibleButton("##reserve", ImVec2(w, h));
        const bool hovered = ImGui::IsItemHovered();
        // Pressed, it is picked up: released on a square it may go to, it is dropped there; else it stays picked,
        // for a click on that square.
        if (mine && ImGui::IsItemActivated()) {
            b.selected.reset();
            b.selected_drop = picked && !ImGui::IsMouseDragging(ImGuiMouseButton_Left) ? std::optional<int>{} : kind;
            if (b.selected_drop) b.drop_dragged = true;
        }
        (void)pressed;
        if (picked || (hovered && mine))
            dl->AddRectFilled(ImVec2(x, p0.y), ImVec2(x + w, p0.y + h), picked ? soft(90) : soft(40), px(5));
        ImVec2 uv0, uv1;
        atlas_.uv(piece, uv0, uv1);
        const bool lifted = picked && b.drop_dragged && ImGui::IsMouseDragging(ImGuiMouseButton_Left);
        dl->AddImage(atlas_.texture(h), ImVec2(x + px(2), p0.y), ImVec2(x + px(2) + h, p0.y + h), uv0, uv1,
                     lifted ? IM_COL32(255, 255, 255, 90) : IM_COL32_WHITE);
        if (!counted.empty())
            dl->AddText(ImVec2(x + px(2) + h, p0.y + h - ImGui::GetTextLineHeight() - px(1)),
                        ImGui::GetColorU32(ImGuiCol_Text), counted.c_str());
        if (hovered)
            ImGui::SetTooltip("%s", mine ? trf("A {} of the reserve: a click, then a square, drops it there; or drag "
                                               "it. Typed: {}.",
                                               kindName(kind), kind == study::PAWN ? "@d6" : "N@d4")
                                               .c_str()
                                         : trf("A {} of the reserve, {} of them.", kindName(kind), count).c_str());
        ImGui::PopID();
        x += w + px(4);
    }
    if (!any) {
        const char* none = TR("empty");
        dl->AddText(ImVec2(x, p0.y + (h - ImGui::GetTextLineHeight()) / 2), ui::MUTED, none);
    }
    ImGui::SetCursorScreenPos(p0);
    ImGui::Dummy(ImVec2(size, h));
}

void App::variantBoardClick(const VariantBoard& board, chess::Square square) {
    auto& b = board_;
    // The user's game against an engine (#215, as chess's #83): their pieces at their turn only, on the game's
    // position; a click elsewhere in the game brings the board back to it.
    if (b.humanGame()) {
        const int last = static_cast<int>(b.game.moves.size());
        if (b.line >= 0 || b.ply != last) {
            showBoardLine(-1, last);
            return;
        }
        if (!b.humanTurn()) {
            b.selected.reset();
            b.selected_drop.reset();
            return;
        }
    } else if ((b.match && b.match_state.running && b.watching) || onlineShown() || botShown()) {
        // A game followed live: its moves are not the user's to make.
        b.selected.reset();
        b.selected_drop.reset();
        return;
    }
    const auto play = [&](const std::vector<chess::Move>& moves) {
        b.selected.reset();
        b.selected_drop.reset();
        if (moves.size() == 1) {
            boardPlayAsked(moves.front());
            return;
        }
        // A promotion: a queen at once when asked (#192), unless Alt is held; else the piece is chosen.
        if (chessBoard() && appearance::current().auto_queen && !ImGui::GetIO().KeyAlt)
            for (const auto& m : moves)
                if (m.typeOf() == chess::Move::PROMOTION && !study::isKingPromotion(m) &&
                    m.promotionType() == chess::PieceType::QUEEN) {
                    boardPlayAsked(m);
                    return;
                }
        b.promotion = moves.front();
        ImGui::OpenPopup("##variant_promotion");
    };
    if (b.selected || b.selected_drop) {
        const auto moves = clickMoves(board, b.selected, b.selected_drop, square);
        if (!moves.empty()) return play(moves);
    }
    b.selected_drop.reset();
    const int on   = board.on(square.index());
    const bool own = on != 0 && ((on > 6) == (board.sideToMove() == study::BLACK_SIDE));
    if (own && b.selected != square && !movesFrom(board, square).empty())
        b.selected = square;
    else
        b.selected.reset();
}

void App::variantBoardPointer(const VariantBoard& board, std::optional<chess::Square> press,
                              std::optional<chess::Square> hover, bool right) {
    auto& b = board_;
    if (right) {
        b.selected.reset();
        b.selected_drop.reset();
        b.drag.reset();
        return;
    }
    // A piece dragged from the reserve, released: dropped where it may go (`hover` is then the square under the
    // pointer, the reserve's button holding the mouse).
    if (b.drop_dragged && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        b.drop_dragged = false;
        if (b.selected_drop && hover) {
            const auto moves = clickMoves(board, std::nullopt, b.selected_drop, *hover);
            if (!moves.empty()) {
                b.slide_skip = true;
                variantBoardClick(board, *hover);
            }
        }
        return;
    }
    if (press) {
        b.replaying = false;  // a click on the board stops a replay (#196)
        if (b.selected == *press) {
            b.drag = BoardPage::Drag{*press, false, true};
        } else {
            variantBoardClick(board, *press);
            if (b.selected == *press)
                b.drag = BoardPage::Drag{*press, false, false};
            else
                b.drag.reset();
        }
    }
    if (!b.drag) return;
    b.drag_over = hover;
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) b.drag->moved = true;
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) return;
    const auto drag = *b.drag;
    b.drag.reset();
    b.drag_over.reset();
    if (drag.moved) {
        if (!hover || *hover == drag.from || b.selected != drag.from) return;
        if (!clickMoves(board, drag.from, std::nullopt, *hover).empty()) variantBoardClick(board, *hover);
    } else if (drag.picked_before) {
        b.selected.reset();
    }
}

void App::drawVariantPromotionPopup(const VariantBoard& board) {
    auto& b = board_;
    if (!ImGui::BeginPopup("##variant_promotion")) {
        if (b.promotion && !ImGui::IsPopupOpen("##variant_promotion")) b.promotion.reset();
        return;
    }
    // The pieces a pawn may become here: antichess's king among them.
    std::vector<chess::Move> choices;
    if (b.promotion)
        for (const auto& m : movesFrom(board, b.promotion->from()))
            if (variantTarget(m) == variantTarget(*b.promotion)) choices.push_back(m);
    const auto colour = board.sideToMoveColor();
    for (const auto& m : choices) {
        const auto type = study::isKingPromotion(m) ? chess::PieceType::KING : m.promotionType();
        ImVec2 uv0, uv1;
        atlas_.uv(chess::Piece(type, colour), uv0, uv1);
        ImGui::PushID(static_cast<int>(m.move()));
        if (ImGui::ImageButton("##piece", atlas_.texture(px(44)), ImVec2(px(44), px(44)), uv0, uv1)) {
            b.promotion.reset();
            ImGui::CloseCurrentPopup();
            ImGui::PopID();
            ImGui::EndPopup();
            boardPlayAsked(m);
            return;
        }
        if (ImGui::IsItemHovered() && study::isKingPromotion(m))
            ImGui::SetTooltip("%s", TR("A king: in antichess a pawn may become one."));
        ImGui::PopID();
        ImGui::SameLine();
    }
    ImGui::NewLine();
    ImGui::EndPopup();
}

void App::drawVariantLine(const VariantBoard& board, float size) {
    auto& b       = board_;
    auto* dl      = ImGui::GetWindowDrawList();
    const auto& g = b.tree.main;
    // The end, after the moves: the variant, the result, why it ended.
    std::string first = variantEndText(g, b.variant);
    // The checks given or the kings' distances, when no players' strips show them.
    if (!boardStrips()) {
        for (const int side : {study::WHITE_SIDE, study::BLACK_SIDE}) {
            const auto said = variantPlayerText(board, side);
            if (!said.empty())
                first += fmt::format("  ·  {} {}", side == study::WHITE_SIDE ? TR("White") : TR("Black"), said);
        }
    }
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const float h   = ImGui::GetTextLineHeightWithSpacing() * 2 + px(16);
    dl->AddRectFilled(p0, ImVec2(p0.x + size, p0.y + h), soft(28), px(8));
    dl->AddRect(p0, ImVec2(p0.x + size, p0.y + h), soft(140), px(8));
    ImGui::SetCursorScreenPos(ImVec2(p0.x + px(10), p0.y + px(6)));
    ImGui::PushTextWrapPos(p0.x + size - px(10));
    ImGui::TextUnformatted(first.c_str());
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip(
            "%s",
            trf("Lichess's name, and the PGN's Variant tag: {}", std::string(study::variantName(b.variant))).c_str());
    ImGui::SetCursorScreenPos(ImVec2(p0.x + px(10), ImGui::GetCursorScreenPos().y));
    ImGui::TextDisabled("%s", variantRule(b.variant).c_str());
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", trf("{} (Lichess: {}). The Analysis, Tree, References, Questions and Endgames tabs "
                                    "are for chess only: locked for this game.",
                                    variantLabel(b.variant), std::string(study::variantName(b.variant)))
                                    .c_str());
    ImGui::PopTextWrapPos();
    ImGui::SetCursorScreenPos(p0);
    ImGui::Dummy(ImVec2(size, h));
}

void App::drawVariantBoardColumn(float size) {
    const ui::TopicRegion topic(guide::topics::Variants);  // F1 over its board, reserves and rule
    auto& b = board_;
    b.preview.reset();  // a line laid on the board is an engine's or the tree's: chess's
    const auto board = boardPosition(b.game, b.variant, b.ply);
    const int stm    = board.sideToMove();
    if (b.selected_drop && board.inReserve(stm, *b.selected_drop) <= 0) b.selected_drop.reset();
    if (b.selected && board.on(b.selected->index()) == 0) b.selected.reset();

    BoardDecor decor;
    decor.flipped    = b.flip;
    decor.eval_white = -1.0f;  // no engine has analysed it: no bar
    if (b.ply > 0) decor.last_move = markedMove(b.game.moves[static_cast<std::size_t>(b.ply - 1)].move);
    if (chessBoard()) chessBoardDisplay(decor);
    // The variant's own marks: the four centre squares ringed (king of the hill), the goal rank (racing kings),
    // crazyhouse's promoted pieces (back to pawns once taken) with a dot.
    if (b.variant == Variant::KingOfTheHill)
        for (const int sq : {27, 28, 35, 36})
            decor.rings.push_back({chess::Square(sq), IM_COL32(47, 111, 222, 255), false, true});
    if (b.variant == Variant::RacingKings)
        for (int sq = 56; sq < 64; ++sq) decor.under.push_back({chess::Square(sq), IM_COL32(47, 111, 222, 50)});
    if (b.variant == Variant::Crazyhouse)
        for (int sq = 0; sq < 64; ++sq)
            if (board.on(sq) != 0 && board.promoted(sq))
                decor.dots.push_back({chess::Square(sq), IM_COL32(214, 106, 40, 230)});
    // A piece picked, a reserve's piece picked: where it may go.
    decor.selected = b.selected;
    if (b.selected) {
        for (const auto& m : movesFrom(board, *b.selected)) decor.targets.push_back(variantTarget(m));
    } else if (b.selected_drop) {
        for (const auto& m : dropsOf(board, *b.selected_drop)) decor.targets.push_back(m.to());
    } else if (b.move_typed && chessBoard()) {
        // A move being typed: where the moves offered go, the one Enter plays in the accent's blue.
        const auto typed = typedMoves(board, typedMoveText(), i18n::language());
        for (const auto& m : typed) decor.targets.push_back(variantTarget(m.move));
        if (b.move_choice >= 0 && b.move_choice < static_cast<int>(typed.size()) &&
            b.move_choice_of == b.move_typed->data())
            decor.arrows.push_back(
                {markedMove(typed[static_cast<std::size_t>(b.move_choice)].move), IM_COL32(47, 111, 222, 190)});
    }
    // The marks of the move shown, and the arrow being drawn (the Chess space).
    if (chessBoard()) {
        const MoveNotes& notes = b.ply > 0 ? b.game.moves[static_cast<std::size_t>(b.ply - 1)].notes : b.start_notes;
        for (const auto& a : notes.arrows)
            if (a.from >= 0 && a.to >= 0)
                decor.arrows.push_back(
                    {chess::Move::make<chess::Move::NORMAL>(chess::Square(a.from), chess::Square(a.to)),
                     markColour(a.colour, false)});
        for (const auto& s : notes.squares)
            if (s.from >= 0) decor.tints.push_back({chess::Square(s.from), markColour(s.colour, true)});
        if (b.mark_from && b.mark_hover && *b.mark_from != *b.mark_hover)
            decor.arrows.push_back({chess::Move::make<chess::Move::NORMAL>(*b.mark_from, *b.mark_hover),
                                    (markColour(markColourKey(), false) & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 120)});
    }
    // The analysis's lines (#215): an arrow for each first move, the best strong; a drop is marked on its square once
    // the board is drawn.
    if (b.analysing && b.analyser->position() == variantAnalysisPosition()) {
        const auto& lines = b.analyser->lines();
        for (std::size_t i = 0; i < lines.size() && i < 3; ++i) {
            if (lines[i].pv.empty()) continue;
            if (const auto m = study::parseVariantUci(board, lines[i].pv.front()); m && !study::isDrop(*m))
                decor.arrows.push_back({markedMove(*m), IM_COL32(30, 110, 200, i == 0 ? 215 : 110)});
        }
    }
    // A piece dragged: off its square; where it would land, tinted.
    const bool dragging = b.drag && b.drag->moved && b.selected == b.drag->from;
    const bool dropping = b.drop_dragged && b.selected_drop && ImGui::IsMouseDragging(ImGuiMouseButton_Left);
    if (dragging) decor.lifted = b.drag->from;
    if ((dragging || dropping) && b.drag_over &&
        std::find(decor.targets.begin(), decor.targets.end(), *b.drag_over) != decor.targets.end())
        decor.drop = b.drag_over;

    // A game against an engine (#215, as chess's #218): the pause's band over the board.
    drawEnginePause(size);
    const bool strips = boardStrips();
    std::vector<std::optional<int64_t>> clocks;
    const auto top_side = b.flip ? chess::Color::WHITE : chess::Color::BLACK;
    const int top       = top_side == chess::Color::WHITE ? study::WHITE_SIDE : study::BLACK_SIDE;
    if (strips) {
        clocks = moveClocks(b.game);
        drawPlayerStrip(top_side, size, clocks);
    }
    drawVariantReserve(board, top, size);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    if (appearance::current().board3d.on) board3d_.release();  // a variant's board is drawn flat
    drawBoard(atlas_, boardPieces(board), size, decor, checkedKing(board));
    drawVariantAnalysisMark(board, origin, size, decor);  // a drop the analysis plays (#215)
    const auto hover = boardSquareAt(ImGui::GetMousePos(), origin, size, decor);
    board_hover_     = ImGui::IsItemHovered() ? hover : std::nullopt;
    if (dropping) b.drag_over = hover;
    // The wheel through the moves, when asked (#187).
    if (chessBoard() && b.settings.wheel_moves && ImGui::IsItemHovered()) {
        ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
        if (const float wheel = ImGui::GetIO().MouseWheel; wheel != 0)
            b.ply =
                stepPly(wheel < 0 ? NavStep::Next : NavStep::Previous, b.ply, static_cast<int>(b.game.moves.size()));
    }
    const bool left = ImGui::IsItemClicked(ImGuiMouseButton_Left), right = ImGui::IsItemClicked(ImGuiMouseButton_Right);
    // The right button: a square's mark where it is released on the square it pressed, an arrow elsewhere.
    if (chessBoard()) {
        if (right && hover) b.mark_from = hover;
        if (b.mark_from) {
            b.mark_hover = hover;
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
                if (hover) boardMark(*b.mark_from, *hover);
                b.mark_from.reset();
                b.mark_hover.reset();
            }
        }
        if (left && hover && !b.selected && !b.selected_drop && board.on(hover->index()) == 0) boardClearMarks();
    }
    variantBoardPointer(board, left ? hover : std::nullopt,
                        ImGui::IsItemHovered() || b.drop_dragged ? hover : std::nullopt, right);
    // The piece dragged, at the pointer: a board's, or the reserve's.
    if (dragging && b.drag)
        drawDraggedPiece(atlas_, boardPieces(board)[static_cast<std::size_t>(b.drag->from.index())], size);
    if (dropping) drawDraggedPiece(atlas_, chess::Piece(KINDS[*b.selected_drop], board.sideToMoveColor()), size);
    drawVariantPromotionPopup(board);
    drawVariantReserve(board, 1 - top, size);
    if (strips) drawPlayerStrip(~top_side, size, clocks);
    drawEnginePeriod(size);  // a game with periods or a delay: the user's period (#218)
    drawVariantLine(board, size);

    // Through the moves, and the position as text.
    const int total = static_cast<int>(b.game.moves.size());
    const bool live = (b.match && b.match_state.running && b.watching) || onlineShown() || botShown();
    if (setup_.nav_buttons || (live && b.ply < total)) {
        const float copy = ImGui::CalcTextSize(TR("Copy FEN")).x + ImGui::GetStyle().FramePadding.x * 2 +
                           ImGui::GetStyle().ItemSpacing.x;
        const auto click =
            drawBoardNav("##board_nav", b.ply, total, b.flip, setup_.nav_buttons, live, size - copy, !chessBoard());
        b.ply = stepPly(click.step, b.ply, total);
        if (click.hide) {
            setup_.nav_buttons = false;
            saveSetupSoon();
        }
        ImGui::SameLine();
    }
    const auto fen = board.fen();
    if (ImGui::Button(TR("Copy FEN"))) ImGui::SetClipboardText(fen.c_str());
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", trf("{}\nAs Lichess writes it: {}", fen,
                                    b.variant == Variant::Crazyhouse   ? TR("the reserve in brackets.")
                                    : b.variant == Variant::ThreeCheck ? TR("the checks given at its end.")
                                                                       : TR("the same as a chess FEN."))
                                    .c_str());
    if (b.line >= 0) {
        ImGui::SameLine();
        if (ImGui::Button(TR("Back to the game"))) showBoardLine(-1, boardMainPly());
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The game's position this variation leaves it at; the variation stays in the "
                                       "moves."));
    }
    drawBoardBackButton();
}

void App::drawVariantMoveField() {
    auto& b = board_;
    if (!b.move_typed) return;
    const auto language = i18n::language();
    b.move_for          = BoardPage::MoveFor::Play;
    const auto board    = boardPosition(b.game, b.variant, b.ply);
    struct Keys {
        bool at_end = false;
        int step    = 0;
    };
    static Keys keys;
    keys.step = 0;
    if (b.move_focus) {
        ImGui::SetKeyboardFocusHere();
        b.move_focus = false;
        keys.at_end  = true;
    }
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8);
    const bool enter = ImGui::InputTextWithHint(
        "##move_typed", TR("A move"), b.move_typed->data(), b.move_typed->size(),
        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackAlways | ImGuiInputTextFlags_CallbackHistory,
        [](ImGuiInputTextCallbackData* data) {
            auto* k = static_cast<Keys*>(data->UserData);
            if (data->EventFlag == ImGuiInputTextFlags_CallbackHistory) {
                k->step += data->EventKey == ImGuiKey_UpArrow ? -1 : 1;
            } else if (k->at_end) {
                data->CursorPos = data->SelectionStart = data->SelectionEnd = data->BufTextLen;
                k->at_end                                                   = false;
            }
            return 0;
        },
        &keys);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", b.variant == Variant::Crazyhouse
                                    ? TR("A move as the notation writes it; a piece of the reserve dropped with @ and "
                                         "its square: “@d6” a pawn, “N@d4” a knight, in your letters too.")
                                    : TR("A move as the notation writes it, in your letters or in English ones."));
    if (ImGui::IsItemDeactivated() && !enter && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        b.move_typed.reset();
        return;
    }
    const std::string typed = b.move_typed->data();
    const auto matches      = typedMoves(board, typed, language);
    if (typed != b.move_choice_of) {
        b.move_choice    = 0;
        b.move_choice_of = typed;
        b.move_error.clear();
    }
    if (!matches.empty())
        b.move_choice = std::clamp(b.move_choice + keys.step, 0, static_cast<int>(matches.size()) - 1);
    std::optional<chess::Move> play;
    if (enter) {
        // The move chosen with the arrows; else the text read as a whole move; else the first move offered.
        if (b.move_choice > 0 && b.move_choice < static_cast<int>(matches.size()))
            play = matches[static_cast<std::size_t>(b.move_choice)].move;
        if (!play) play = typedMove(board, typed, language);
        if (!play && !matches.empty()) play = matches.front().move;
        if (!play) {
            b.move_error = TR("Not a legal move here");
            b.move_focus = true;
        }
    }
    ImGui::SameLine();
    if (!b.move_error.empty()) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s", b.move_error.c_str());
    } else if (matches.empty()) {
        ImGui::TextDisabled("%s", TR("No legal move begins so"));
    } else {
        const auto& style = ImGui::GetStyle();
        for (std::size_t i = 0; i < matches.size() && i < 8; ++i) {
            const auto& m = matches[i];
            const float w = ImGui::CalcTextSize(m.shown.c_str()).x + style.FramePadding.x * 2;
            if (i > 0) ui::sameLineOrWrap(w, px(4));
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
        const char* note = TR("↑ ↓ choose, Enter plays");
        ui::sameLineOrWrap(ImGui::CalcTextSize(note).x, px(8));
        ImGui::TextDisabled("%s", note);
    }
    if (play) {
        b.move_typed.reset();
        boardPlayAsked(*play);
    }
}

}  // namespace fcg
