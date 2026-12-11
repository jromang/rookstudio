#include "notation_view.hpp"

#include <algorithm>
#include <cfloat>
#include <cstring>

#include <imgui_internal.h>  // the field's scroll: GetInputTextState

#include "i18n.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The size of a tag and of a chip's text, to the notation's.
constexpr float TAG_SCALE = 0.8f;

}  // namespace

ImU32 variationColour(int depth) {
    const bool light = ui::currentTheme() == ui::Theme::Light;
    switch ((std::max(depth, 1) - 1) % 3) {
        case 0:
            return light ? IM_COL32(31, 85, 181, 255) : IM_COL32(122, 170, 255, 255);  // blue
        case 1:
            return light ? IM_COL32(46, 125, 79, 255) : IM_COL32(95, 200, 140, 255);  // green
        default:
            return light ? IM_COL32(122, 62, 157, 255) : IM_COL32(196, 148, 240, 255);  // violet
    }
}

std::optional<Figurine> figurineOf(const std::string& san) {
    if (san.empty()) return std::nullopt;
    switch (san.front()) {
        case 'K':
            return Figurine{chess::PieceType::KING, san.substr(1)};
        case 'Q':
            return Figurine{chess::PieceType::QUEEN, san.substr(1)};
        case 'R':
            return Figurine{chess::PieceType::ROOK, san.substr(1)};
        case 'B':
            return Figurine{chess::PieceType::BISHOP, san.substr(1)};
        case 'N':
            return Figurine{chess::PieceType::KNIGHT, san.substr(1)};
        case 'P':  // a pawn dropped (crazyhouse, #215): "P@d6", or "@d6" as other programs write it
            if (san.size() > 1 && san[1] == '@') return Figurine{chess::PieceType::PAWN, san.substr(1)};
            return std::nullopt;
        case '@':
            return Figurine{chess::PieceType::PAWN, san};
        default:
            return std::nullopt;
    }
}

std::vector<NotationItem> lineItems(chess::Board board, const std::vector<std::string>& pv, std::size_t max_moves) {
    std::vector<NotationItem> out;
    for (std::size_t i = 0; i < pv.size() && i < max_moves; ++i) {
        const auto move = chess::uci::uciToMove(board, pv[i]);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (move == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), move) == legal.end()) break;
        if (board.sideToMove() == chess::Color::WHITE || i == 0) {
            NotationItem number;
            number.kind = NotationItem::Kind::Number;
            number.text =
                std::to_string(board.fullMoveNumber()) + (board.sideToMove() == chess::Color::WHITE ? "." : "…");
            out.push_back(std::move(number));
        }
        NotationItem item;
        item.text = chess::uci::moveToSan(board, move);
        item.id   = static_cast<int>(i);
        out.push_back(std::move(item));
        board.makeMove<true>(move);
    }
    return out;
}

NotationEvents drawNotation(const char* id, const std::vector<NotationItem>& items, float width,
                            const PieceAtlas* figurines, int max_lines) {
    NotationEvents ev;
    ImGui::PushID(id);
    auto* dl                  = ImGui::GetWindowDrawList();
    auto* font                = ImGui::GetFont();
    const float fs            = ImGui::GetFontSize();
    const ImVec2 o            = ImGui::GetCursorScreenPos();
    const float room          = width > 0 ? width : ImGui::GetContentRegionAvail().x;
    const float lh            = ImGui::GetTextLineHeight() + px(7);
    const float pad           = px(3);
    const float gap           = px(4);
    const bool usable         = figurines && figurines->ready();
    const ImVec2 mouse        = ImGui::GetMousePos();
    const bool window_hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_None);
    const ImU32 text_col      = ImGui::GetColorU32(ImGuiCol_Text);

    // Each item's width: a move's figurine and text, its mark, the room around it.
    const auto measure = [&](const NotationItem& it, std::optional<Figurine>& fig) {
        fig.reset();
        float w = 0;
        if (it.kind == NotationItem::Kind::Move) {
            if (usable) fig = figurineOf(it.text);
            w = fig ? fs * 1.05f + ImGui::CalcTextSize(fig->rest.c_str()).x : ImGui::CalcTextSize(it.text.c_str()).x;
            if (!it.mark.empty()) w += ImGui::CalcTextSize(it.mark.c_str()).x + px(1);
            w += pad * 2;
        } else if (it.kind == NotationItem::Kind::Tag) {
            w = font->CalcTextSizeA(fs * TAG_SCALE, FLT_MAX, 0.0f, it.text.c_str()).x;
        } else if (it.icon) {
            w = fs;
        } else if (it.fold) {
            w = fs * 0.9f;
        } else if (it.chip) {
            w = font->CalcTextSizeA(fs * TAG_SCALE, FLT_MAX, 0.0f, it.text.c_str()).x + px(12);
        } else if (it.italic) {
            w = ui::italicFont()->CalcTextSizeA(fs, FLT_MAX, 0.0f, it.text.c_str()).x;
        } else {
            w = ImGui::CalcTextSize(it.text.c_str()).x + (it.kind == NotationItem::Kind::Number ? px(1) : 0.0f);
        }
        return w;
    };

    float x = o.x, y = o.y;
    int line          = 1;
    bool line_started = false;
    bool cut          = false;
    for (std::size_t i = 0; i < items.size() && !cut; ++i) {
        const auto& it = items[i];
        if (it.kind == NotationItem::Kind::Break) {
            if (max_lines > 0 && line >= max_lines) {
                cut = true;
                break;
            }
            x = o.x, y += lh, ++line, line_started = false;
            continue;
        }
        if (it.kind == NotationItem::Kind::Field) {
            if (line_started) y += lh, ++line;
            const float fx = o.x + it.indent;
            ImGui::SetCursorScreenPos(ImVec2(fx, y + px(1)));
            ImGui::SetNextItemWidth(std::max(px(80), o.x + room - fx));
            if (it.field_focus) ImGui::SetKeyboardFocusHere();
            if (it.colour) ImGui::PushStyleColor(ImGuiCol_Text, it.colour);
            // Its cursor put at its end on the frames it is given the keys, when asked (back from a link's card); its
            // text replaced while it keeps them (another language's tab, #190).
            struct FieldState {
                int end_frames     = 0;
                const char* reload = nullptr;
            };
            static FieldState state;
            if (it.field_focus && it.field_end) state.end_frames = 2;
            state.reload = it.field_reload ? it.field : nullptr;
            ImGui::InputTextWithHint(
                "##field", it.text.c_str(), it.field, it.field_size,
                ImGuiInputTextFlags_CallbackAlways | ImGuiInputTextFlags_CallbackCharFilter,
                [](ImGuiInputTextCallbackData* data) {
                    auto* st = static_cast<FieldState*>(data->UserData);
                    if (data->EventFlag == ImGuiInputTextFlags_CallbackCharFilter) {
                        // Alt+L is the next language's tab (#190), never an "l" typed; AltGr (the right Alt) types.
                        const auto& io = ImGui::GetIO();
                        return io.KeyAlt && !io.KeyCtrl && !io.KeyShift && ImGui::IsKeyDown(ImGuiKey_LeftAlt) &&
                                       ImGui::IsKeyDown(ImGuiKey_L)
                                   ? 1
                                   : 0;
                    }
                    if (st->reload) {
                        const std::string text = st->reload;
                        data->DeleteChars(0, data->BufTextLen);
                        data->InsertChars(0, text.c_str());
                        st->reload     = nullptr;
                        st->end_frames = std::max(st->end_frames, 1);
                    }
                    if (st->end_frames > 0) {
                        data->CursorPos = data->SelectionStart = data->SelectionEnd = data->BufTextLen;
                        --st->end_frames;
                    }
                    return 0;
                },
                &state);
            ev.field_active = ImGui::IsItemActive();
            ev.field_min    = ImGui::GetItemRectMin();
            ev.field_max    = ImGui::GetItemRectMax();
            // The spelling's words (#183): where a byte of the text is drawn, the field's scroll aside (a field that
            // does not have the keys shows its text from its start).
            {
                const auto& style = ImGui::GetStyle();
                const ImVec2 f0 = *ev.field_min, f1 = *ev.field_max;
                const auto* state   = ImGui::GetInputTextState(ImGui::GetItemID());
                const float text_x  = f0.x + style.FramePadding.x - (state ? state->Scroll.x : 0.0f);
                const std::size_t n = std::strlen(it.field);
                const auto x_at     = [&](std::size_t byte) {
                    return text_x + font->CalcTextSizeA(fs, FLT_MAX, 0.0f, it.field, it.field + std::min(byte, n)).x;
                };
                if (!it.underlines.empty()) {
                    dl->PushClipRect(ImVec2(f0.x + style.FramePadding.x * 0.5f, f0.y),
                                     ImVec2(f1.x - style.FramePadding.x * 0.5f, f1.y), true);
                    const float base = f0.y + style.FramePadding.y + fs + px(0.5f);
                    const float step = px(2), amp = px(1.2f);
                    for (const auto& [a, z] : it.underlines) {
                        if (a >= z || z > n) continue;
                        const float xa = x_at(a), xz = x_at(z);
                        ImVector<ImVec2> wave;
                        bool up = true;
                        for (float x = xa; x < xz; x += step, up = !up)
                            wave.push_back(ImVec2(x, base + (up ? -amp : amp)));
                        wave.push_back(ImVec2(xz, base + (up ? -amp : amp)));
                        if (wave.Size >= 2) dl->AddPolyline(wave.Data, wave.Size, ui::BAD, ImDrawFlags_None, px(1));
                    }
                    dl->PopClipRect();
                }
                if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
                    std::size_t at = 0;
                    while (at < n) {
                        std::size_t next = at + 1;
                        while (next < n && (static_cast<unsigned char>(it.field[next]) & 0xC0) == 0x80) ++next;
                        if (x_at(next) > mouse.x) break;
                        at = next;
                    }
                    ev.field_right_click = at;
                }
            }
            if (it.colour) ImGui::PopStyleColor();
            if (ImGui::IsItemDeactivated()) {
                if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                    ev.field_cancelled = true;
                else
                    ev.field_done = true;
            }
            y += std::max(lh, ImGui::GetFrameHeight() + px(4));
            x = o.x, ++line, line_started = false;
            continue;
        }
        if (it.kind == NotationItem::Kind::Diagram) {
            // A small board on a line of its own (#183), drawn only while in sight; a click goes to its move.
            if (line_started) y += lh, ++line;
            const float size = px(150);
            const ImVec2 d0(o.x + it.indent + px(4), y + px(4)), d1(d0.x + size, d0.y + size);
            if (it.diagram_atlas && it.diagram_atlas->ready() && ImGui::IsRectVisible(d0, d1)) {
                chess::Board board;
                board.setFen(it.diagram);
                ImGui::SetCursorScreenPos(d0);
                drawBoard(*it.diagram_atlas, board, size, it.diagram_decor);
            } else {
                dl->AddRect(d0, d1, ui::MUTED);
            }
            if (it.id >= 0 && window_hovered && mouse.x >= d0.x && mouse.x < d1.x && mouse.y >= d0.y &&
                mouse.y < d1.y) {
                ev.hovered = it.id;
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) ev.clicked = it.id;
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) ev.right_clicked = it.id;
            }
            y = d1.y + px(8), x = o.x, ++line, line_started = false;
            continue;
        }
        if (it.kind == NotationItem::Kind::Picture) {
            // A comment's picture on a line of its own (#186): a thumbnail, its caption under it; a click is its id's.
            if (line_started) y += lh, ++line;
            const float h  = px(96);
            const float bx = o.x + it.indent + px(4);
            const float w  = it.picture != ImTextureID_Invalid && it.picture_aspect > 0
                                 ? std::min(h * it.picture_aspect, std::max(px(60), o.x + room - bx - px(4)))
                                 : px(150);
            const float ih = it.picture != ImTextureID_Invalid && it.picture_aspect > 0 ? w / it.picture_aspect : h;
            const ImVec2 p0(bx, y + px(4)), p1(bx + w, y + px(4) + ih);
            if (it.picture != ImTextureID_Invalid) {
                dl->AddImageRounded(ImTextureRef(it.picture), p0, p1, ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE,
                                    px(6));
            } else {
                dl->AddRectFilled(p0, p1, ImGui::GetColorU32(ImGuiCol_FrameBg), px(6));
                dl->AddRect(p0, p1, ui::MUTED, px(6));
                const std::string name =
                    it.picture_missing ? it.text + "\n" + std::string(TR("missing · Find it…")) : it.text;
                dl->AddText(font, fs * 0.85f, ImVec2(p0.x + px(8), p0.y + px(8)),
                            it.picture_missing ? ui::WARN : ui::MUTED, name.c_str(), nullptr, w - px(16));
            }
            float bottom = p1.y;
            if (!it.title.empty()) {
                const float cs  = fs * 0.85f;
                const auto size = font->CalcTextSizeA(cs, FLT_MAX, std::max(w, px(200)), it.title.c_str());
                dl->AddText(font, cs, ImVec2(p0.x, p1.y + px(3)), ui::MUTED, it.title.c_str(), nullptr,
                            std::max(w, px(200)));
                bottom = p1.y + px(3) + size.y;
            }
            if (it.id >= 0 && window_hovered && mouse.x >= p0.x && mouse.x < p1.x && mouse.y >= p0.y &&
                mouse.y < p1.y) {
                ev.hovered = it.id;
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) ev.clicked = it.id;
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) ev.right_clicked = it.id;
            }
            y = bottom + px(8), x = o.x, ++line, line_started = false;
            continue;
        }
        if (it.kind == NotationItem::Kind::Block) {
            if (line_started) y += lh, ++line;
            const float bx = o.x + it.indent, bw = std::max(px(120), o.x + room - bx - px(2));
            const float padx = px(10), pady = px(6), wrap = bw - 2 * padx, hs = fs * 0.85f;
            const float th     = ImGui::GetTextLineHeight();
            const float body_h = font->CalcTextSizeA(fs, FLT_MAX, wrap, it.text.c_str()).y;
            const float hint_h =
                it.hint.empty() ? 0.0f : font->CalcTextSizeA(hs, FLT_MAX, wrap, it.hint.c_str()).y + px(3);
            const ImVec2 b0(bx, y + px(3)), b1(bx + bw, y + px(3) + pady + th + px(3) + body_h + hint_h + pady);
            const ImU32 tint = it.colour ? it.colour : ui::MUTED;
            dl->AddRectFilled(b0, b1, (tint & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 22), px(8));
            dl->AddRect(b0, b1, (tint & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 90), px(8));
            // The box answers the mouse as a comment's words do.
            if (it.id >= 0 && window_hovered && mouse.x >= b0.x && mouse.x < b1.x && mouse.y >= b0.y &&
                mouse.y < b1.y) {
                ev.hovered = it.id;
                ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) ev.clicked = it.id;
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) ev.right_clicked = it.id;
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) ev.double_clicked = it.id;
            }
            float tx = b0.x + padx, ty = b0.y + pady;
            if (it.icon) {
                ui::drawIcon(dl, *it.icon, ImVec2(tx + fs / 2, ty + th / 2), fs * 0.85f, tint);
                tx += fs + px(6);
            }
            dl->AddText(font, fs, ImVec2(tx, ty), tint, it.title.c_str());
            dl->AddText(font, fs, ImVec2(tx + 0.6f, ty), tint, it.title.c_str());
            tx = b0.x + padx;
            ty += th + px(3);
            dl->AddText(font, fs, ImVec2(tx, ty), text_col, it.text.c_str(), nullptr, wrap);
            if (!it.hint.empty())
                dl->AddText(font, hs, ImVec2(tx, ty + body_h + px(3)), ui::MUTED, it.hint.c_str(), nullptr, wrap);
            // The next item starts a line under the box.
            y = b1.y + px(5), x = o.x, ++line, line_started = false;
            continue;
        }
        std::optional<Figurine> fig;
        const float w = measure(it, fig);
        // A move number stays with its move, and a move with its tags: wrapped together.
        float keep       = w;
        std::size_t next = i + 1;
        if (it.kind == NotationItem::Kind::Number && next < items.size()) {
            std::optional<Figurine> next_fig;
            keep += measure(items[next], next_fig);
            ++next;
        }
        for (; next < items.size() && (items[next].kind == NotationItem::Kind::Tag || items[next].glue); ++next) {
            std::optional<Figurine> tag_fig;
            keep += gap + measure(items[next], tag_fig);
        }
        if (line_started && x + keep > o.x + room && it.kind != NotationItem::Kind::Tag && !it.glue) {
            if (max_lines > 0 && line >= max_lines) {
                cut = true;
                break;
            }
            x = o.x + it.indent, y += lh, ++line;
        } else if (!line_started) {
            x = o.x + it.indent;
        }
        line_started = true;
        const ImVec2 p0(x, y), p1(x + w, y + lh - px(2));
        if (it.kind == NotationItem::Kind::Move) {
            const bool hovered =
                window_hovered && mouse.x >= p0.x && mouse.x < p1.x && mouse.y >= p0.y && mouse.y < p1.y;
            if (it.current) {
                dl->AddRectFilled(p0, p1, ui::SELECT, px(4));
                dl->AddRect(p0, p1, ui::ACCENT, px(4));
                ev.current_min = p0, ev.current_max = p1;
            } else if (it.frame) {
                dl->AddRectFilled(p0, p1, (it.frame & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 40), px(4));
                dl->AddRect(p0, p1, it.frame, px(4));
            } else if (hovered) {
                dl->AddRectFilled(p0, p1, ui::SELECT, px(4));
            }
            if (hovered && it.id >= 0) {
                ev.hovered = it.id;
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) ev.clicked = it.id;
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) ev.right_clicked = it.id;
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) ev.double_clicked = it.id;
            }
            const ImU32 col = it.colour ? it.colour : text_col;
            float tx        = x + pad;
            const float ty  = y + (lh - px(2) - ImGui::GetTextLineHeight()) / 2;
            const auto put  = [&](const std::string& text, ImU32 c) {
                dl->AddText(font, fs, ImVec2(tx, ty), c, text.c_str());
                if (it.bold) dl->AddText(font, fs, ImVec2(tx + 0.6f, ty), c, text.c_str());
                tx += ImGui::CalcTextSize(text.c_str()).x;
            };
            if (fig) {
                ImVec2 uv0, uv1;
                figurines->uv(chess::Piece(fig->type, chess::Color::WHITE), uv0, uv1);
                const float s = fs * 1.05f;
                const ImVec2 a(tx - px(1), ty + (ImGui::GetTextLineHeight() - s) / 2 - px(1));
                const ImU32 tint = it.colour ? IM_COL32(255, 255, 255, 150) : IM_COL32_WHITE;
                dl->AddImage(figurines->texture(s * ImGui::GetIO().DisplayFramebufferScale.x), a,
                             ImVec2(a.x + s, a.y + s), uv0, uv1, tint);
                tx += s;
                put(fig->rest, col);
            } else {
                put(it.text, col);
            }
            if (!it.mark.empty()) {
                tx += px(1);
                put(it.mark, it.mark_colour ? it.mark_colour : col);
            }
            x += w + gap * 0.5f;
        } else if (it.kind == NotationItem::Kind::Tag) {
            // Smaller and muted, on the line of its move; the move's id, its clicks the move's.
            const bool hovered =
                window_hovered && mouse.x >= x && mouse.x < x + w + gap && mouse.y >= y && mouse.y < y + lh - px(2);
            if (hovered && it.id >= 0) {
                ev.hovered = it.id;
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) ev.clicked = it.id;
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) ev.right_clicked = it.id;
            }
            const float ts = fs * TAG_SCALE;
            const float ty = y + (lh - px(2) - ImGui::GetTextLineHeight()) / 2 + (fs - ts) * 0.7f;
            dl->AddText(font, ts, ImVec2(x, ty), it.colour ? it.colour : ui::MUTED, it.text.c_str());
            x += w + gap * 1.5f;
        } else {
            // No room inside the brackets of a variation.
            if (it.text == ")" && x > o.x + gap) x -= gap * 0.5f + pad;
            // A text with an id (a comment's word): the caret over it, its clicks given back.
            if (it.id >= 0 && window_hovered && mouse.x >= x && mouse.x < x + w + gap && mouse.y >= y &&
                mouse.y < y + lh - px(2)) {
                ev.hovered = it.id;
                ImGui::SetMouseCursor(it.chip || it.fold ? ImGuiMouseCursor_Hand : ImGuiMouseCursor_TextInput);
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) ev.clicked = it.id;
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) ev.right_clicked = it.id;
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) ev.double_clicked = it.id;
            }
            const ImU32 col = it.colour ? it.colour : ui::MUTED;
            const float ty  = y + (lh - px(2) - ImGui::GetTextLineHeight()) / 2;
            if (it.icon) {
                ui::drawIcon(dl, *it.icon, ImVec2(x + w / 2, ty + ImGui::GetTextLineHeight() / 2), fs * 0.85f, col);
            } else if (it.fold) {
                // ▸ folded, ▾ open: drawn, whatever the font has.
                const ImVec2 c(x + w / 2, ty + ImGui::GetTextLineHeight() / 2);
                const float r = fs * 0.28f;
                if (*it.fold)
                    dl->AddTriangleFilled(ImVec2(c.x - r * 0.6f, c.y - r), ImVec2(c.x - r * 0.6f, c.y + r),
                                          ImVec2(c.x + r * 0.9f, c.y), col);
                else
                    dl->AddTriangleFilled(ImVec2(c.x - r, c.y - r * 0.6f), ImVec2(c.x + r, c.y - r * 0.6f),
                                          ImVec2(c.x, c.y + r * 0.9f), col);
            } else if (it.chip) {
                const float ts = fs * TAG_SCALE, th = ImGui::GetTextLineHeight();
                const ImVec2 c0(x, ty + px(1)), c1(x + w, ty + th - px(1));
                if (it.frame) {  // the language shown, the tab written in (#190)
                    dl->AddRectFilled(c0, c1, (it.frame & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 40), px(6));
                    dl->AddRect(c0, c1, it.frame, px(6));
                } else {
                    dl->AddRectFilled(c0, c1, ImGui::GetColorU32(ImGuiCol_FrameBg), px(6));
                }
                dl->AddText(font, ts, ImVec2(x + px(6), ty + (th - ts) / 2), col, it.text.c_str());
            } else {
                dl->AddText(it.italic ? ui::italicFont() : font, fs, ImVec2(x, ty), col, it.text.c_str());
            }
            x += w + (it.kind == NotationItem::Kind::Number ? px(1) : it.text == "(" ? 0.0f : gap);
        }
    }
    if (cut) dl->AddText(font, fs, ImVec2(std::min(x, o.x + room - ImGui::CalcTextSize("…").x), y), ui::MUTED, "…");
    ImGui::SetCursorScreenPos(o);
    ImGui::Dummy(ImVec2(room, y + lh - o.y));
    ImGui::PopID();
    return ev;
}

}  // namespace fcg
