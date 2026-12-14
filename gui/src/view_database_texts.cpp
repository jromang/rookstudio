// A database's texts (#163, mockup M32, Texts, points 6 to 8): an introduction, articles and surveys kept in its folder
// with its games (study/db_texts.hpp). Listed on its card ("Its texts · N"), read in place of the page (Esc back) with
// their headings, lists, diagrams and links (a game opens on the Board at its move, a diagram in the database's tree;
// a game the database no longer has stays grey, "game removed"), found by their words (Ctrl+F in a text, a word across
// them from the card), written in place with the preview beside the source (a heading, the Board's position as a
// diagram, Ctrl+D, a link to the chosen game, Ctrl+L; Ctrl+S saves; Esc with changes asks in place), exported as a PDF
// or a page with the games they link. The introduction is shown folded above the list when it opens.

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <fstream>
#include <iterator>

#include <SDL3/SDL_misc.h>
#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <stb_image.h>  // compiled in engine_logos.cpp

#include <study/db_texts.hpp>
#include <study/imported_game.hpp>
#include <study/pgn_export.hpp>
#include <study/pgn_reader.hpp>

#include "app.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "publish_html.hpp"
#include "renderer.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }
float em() { return ImGui::GetFontSize(); }

// The program's own marks on a run, past md::Style's: a link to a game the database no longer has, and the words
// that say so after it.
constexpr uint8_t GONE      = 64;
constexpr uint8_t GONE_NOTE = 128;

ImFont* fontFor(uint8_t style, bool heading) {
    if (style & md::Code) return ui::monoFont();
    if (heading || (style & md::Bold)) return ui::titleFont() ? ui::titleFont() : ImGui::GetIO().FontDefault;
    if (style & (md::Italic | GONE_NOTE)) return ui::italicFont();
    return ImGui::GetIO().FontDefault;
}

float sizeFor(uint8_t style, float size) { return (style & md::Code) ? size * 0.92f : size; }

float measureText(std::string_view text, uint8_t style, float size, bool heading) {
    ImFont* font = fontFor(style, heading);
    return font->CalcTextSizeA(sizeFor(style, size), FLT_MAX, 0.0f, text.data(), text.data() + text.size()).x;
}

float lineHeight(float size, bool heading) { return heading ? size * 1.3f : size * 1.5f; }

float headingSize(int level) {
    const float base = ImGui::GetStyle().FontSizeBase;
    return level <= 1 ? base * 1.45f : level == 2 ? base * 1.25f : level == 3 ? base * 1.1f : base;
}

template <std::size_t N>
void copyTo(std::array<char, N>& to, std::string_view from) {
    to.fill(0);
    std::copy_n(from.begin(), std::min(from.size(), N - 1), to.begin());
}

std::string trimmedText(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.remove_suffix(1);
    return std::string(s);
}

// What a picture's file name may be in a text: in the texts' folder, neither absolute nor going up.
bool pictureName(const std::string& src) {
    return !src.empty() && src.front() != '/' && src.front() != '\\' && src.find("..") == std::string::npos &&
           src.find(':') == std::string::npos;
}

// The source's callback: its buffer grown, and what a button or a key put there inserted at the cursor (an edit of
// the field's own, which Ctrl+Z undoes).
struct SourceEdit {
    std::string* text   = nullptr;
    int* cursor         = nullptr;
    int* restore        = nullptr;
    std::string* insert = nullptr;
    int* kind           = nullptr;
};

int sourceCallback(ImGuiInputTextCallbackData* data) {
    auto* s = static_cast<SourceEdit*>(data->UserData);
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
        s->text->resize(static_cast<std::size_t>(data->BufTextLen));
        data->Buf = s->text->data();
        return 0;
    }
    if (data->EventFlag != ImGuiInputTextFlags_CallbackAlways) return 0;
    if (*s->restore >= 0) {
        data->CursorPos      = std::clamp(*s->restore, 0, data->BufTextLen);
        data->SelectionStart = data->SelectionEnd = data->CursorPos;
        *s->restore                               = -1;
    }
    if (!s->insert->empty()) {
        int at           = std::clamp(data->CursorPos, 0, data->BufTextLen);
        std::string text = *s->insert;
        const char* buf  = data->Buf;
        if (*s->kind == 1) {  // on a line of its own, an empty line around it
            if (at > 0 && buf[at - 1] != '\n')
                text = "\n\n" + text;
            else if (at > 1 && buf[at - 2] != '\n')
                text = "\n" + text;
            text += at < data->BufTextLen && buf[at] == '\n' ? "\n" : "\n\n";
        } else if (*s->kind == 2) {  // at the line's start
            while (at > 0 && buf[at - 1] != '\n') --at;
        } else if (at > 0 && buf[at - 1] != ' ' && buf[at - 1] != '\n') {
            text = " " + text;
        }
        data->InsertChars(at, text.c_str(), text.c_str() + text.size());
        data->CursorPos      = at + static_cast<int>(text.size());
        data->SelectionStart = data->SelectionEnd = data->CursorPos;
        s->insert->clear();
    }
    *s->cursor = data->CursorPos;
    return 0;
}

// A game link of the database's game `id` as Ctrl+L writes it, at ply `ply`.
study::GameLink linkTo(const std::string& database, const study::Snapshot& snap, study::GameId id, int ply) {
    study::GameLink l;
    const auto row  = snap.row(id);
    l.database      = database;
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
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// The texts kept

App::TextsShown* App::databaseTexts(std::size_t index, bool again) {
    auto& s = shelf();
    if (index >= s.entries().size() || s.entries()[index].source) return nullptr;
    const auto& folder = s.entries()[index].folder;
    if (!again && db_texts_ && db_texts_->folder == folder) return &*db_texts_;
    if (!db_texts_ || db_texts_->folder != folder) {  // another database: nothing of the other one's chosen
        db_text_row_ = -1;
        db_text_find_.fill(0);
    }
    TextsShown t;
    t.folder = folder;
    t.texts  = study::readTexts(folder);
    for (const auto& x : t.texts.texts) t.bodies.push_back(study::readTextBody(folder, x.id).value_or(std::string()));
    db_texts_ = std::move(t);
    if (db_text_row_ >= static_cast<int>(db_texts_->texts.texts.size())) db_text_row_ = -1;
    return &*db_texts_;
}

bool App::introHidden(const fs::path& folder) {
    if (!intro_hidden_read_) {
        intro_hidden_read_ = true;
        if (const auto j = readJson<nlohmann::json>(storage_.root() / "intro-hidden.json"); j && j->is_array())
            for (const auto& v : *j)
                if (v.is_string()) intro_hidden_.insert(v.get<std::string>());
    }
    return intro_hidden_.count(folder.string()) > 0;
}

void App::setIntroHidden(const fs::path& folder, bool hidden) {
    (void)introHidden(folder);  // the kept ones read
    if (hidden)
        intro_hidden_.insert(folder.string());
    else
        intro_hidden_.erase(folder.string());
    auto j = nlohmann::json::array();
    for (const auto& f : intro_hidden_) j.push_back(f);
    (void)writeJson(storage_.root() / "intro-hidden.json", j);
}

bool App::textsTakeNew() const {
    if (page_ != Page::Databases || keys::chord("new_game") != (ImGuiMod_Ctrl | ImGuiKey_N)) return false;
    if (care_ || db_report_ || db_list_ || (export_ && export_->over == page_)) return false;
    if (db_reader_ || db_editor_) return true;  // nothing made while a text is read or written
    return shelf_ && db_selected_ >= 0 && static_cast<std::size_t>(db_selected_) < shelf_->entries().size() &&
           !shelf_->entries()[static_cast<std::size_t>(db_selected_)].source;
}

// ---------------------------------------------------------------------------------------------------------------------
// Links

std::optional<App::TextLinkTarget> App::textLinkTarget(std::size_t index, const study::GameLink& g) {
    auto& s         = shelf();
    const auto same = [&](const study::Snapshot& snap, study::GameId id) {
        if (id >= snap.games() || snap.deleted(id)) return false;
        const auto row = snap.row(id);
        return row.white == g.white && row.black == g.black && study::dateText(row.date) == g.date &&
               row.round == g.round;
    };
    // The database it names (another of the list), else the text's own; under its number first, then by its headers
    // in the text's own database (a database tidied since), when that is not too long to look through.
    std::vector<std::size_t> where;
    for (std::size_t i = 0; i < s.entries().size(); ++i)
        if (!s.entries()[i].source && i != index && !g.database.empty() && s.entries()[i].name == g.database)
            where.push_back(i);
    where.push_back(index);
    for (const auto i : where) {
        const auto db = s.open(i);
        if (!db) continue;
        const auto snap = db->snapshot();
        if (same(*snap, g.number)) return TextLinkTarget{static_cast<int>(i), g.number};
    }
    if (const auto db = s.open(index)) {
        const auto snap = db->snapshot();
        if (snap->games() <= 500'000)
            for (study::GameId id = 0; id < snap->games(); ++id)
                if (same(*snap, id)) return TextLinkTarget{static_cast<int>(index), id};
    }
    return std::nullopt;
}

void App::followTextGame(const TextLinkTarget& target, const study::GameLink& link) {
    auto& s = shelf();
    if (target.database < 0 || static_cast<std::size_t>(target.database) >= s.entries().size()) return;
    const auto i  = static_cast<std::size_t>(target.database);
    const auto db = s.open(i);
    if (!db) return;
    const auto snap = db->snapshot();
    if (target.id >= snap->games()) return;
    readOnBoard(study::importedPgn(snap->game(target.id)), gameLinkWords(link));
    board_.ply = std::clamp(link.ply, 0, static_cast<int>(board_.game.moves.size()));
    BoardOrigin origin;
    origin.folder = s.entries()[i].folder;
    origin.name   = s.entries()[i].name;
    origin.id     = target.id;
    board_origin_ = std::move(origin);
    page_         = Page::Board;
    if (board_back_) board_back_->text = db_reader_.has_value();
}

void App::openTextPosition(std::size_t index, const std::string& fen, const std::string& title) {
    auto& s = shelf();
    if (index >= s.entries().size()) return;
    openPositionOnBoard(fullFen(fen), false, title, false);
    tree_database_request_ = s.entries()[index].folder;  // its tree, when it has one
    board_side_tab_        = 2;
    if (board_back_) board_back_->text = db_reader_.has_value();
}

ImTextureID App::textPicture(const fs::path& file, ImVec2& size) {
    const auto key = file.string();
    auto it        = text_pictures_.find(key);
    if (it == text_pictures_.end()) {
        std::pair<ImTextureID, ImVec2> p{ImTextureID_Invalid, ImVec2(0, 0)};
        std::ifstream in(file, std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        int w = 0, h = 0, channels = 0;
        if (!bytes.empty() && bytes.size() < (std::size_t{32} << 20))
            if (stbi_uc* pixels = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()),
                                                        static_cast<int>(bytes.size()), &w, &h, &channels, 4)) {
                p.first  = render::createTexture(w, h, pixels);
                p.second = ImVec2(static_cast<float>(w), static_cast<float>(h));
                stbi_image_free(pixels);
            }
        it = text_pictures_.emplace(key, p).first;
    }
    size = it->second.second;
    return it->second.first;
}

// ---------------------------------------------------------------------------------------------------------------------
// A text drawn

void App::drawTextDoc(const TextDoc& doc, std::size_t index, const std::vector<std::optional<TextLinkTarget>>* targets,
                      float width, const std::vector<std::u32string>& highlight, int match, float* match_y,
                      int* matches) {
    auto& s = shelf();
    if (index >= s.entries().size()) return;
    const fs::path folder = s.entries()[index].folder;
    const float size      = ImGui::GetStyle().FontSizeBase;
    auto* dl              = ImGui::GetWindowDrawList();
    const bool window_hot = ImGui::IsWindowHovered();
    int seen              = 0;
    // What a click asks, done once the text is drawn.
    std::optional<std::size_t> follow;
    std::optional<std::string> open_fen, open_url;
    std::string open_title;
    const auto targetOf = [&](std::size_t token) -> std::optional<TextLinkTarget> {
        if (!targets || token >= targets->size()) return std::nullopt;
        return (*targets)[token];
    };
    // Without the links' places (a text being written): a game found under its number, at each frame (the search by
    // headers waits for the text read).
    const auto underItsNumber = [&](const study::GameLink& g) {
        for (std::size_t i = 0; i < s.entries().size(); ++i) {
            if (s.entries()[i].source || (i != index && s.entries()[i].name != g.database)) continue;
            const auto db = s.open(i);
            if (!db) continue;
            const auto snap = db->snapshot();
            if (g.number >= snap->games() || snap->deleted(g.number)) continue;
            const auto row = snap->row(g.number);
            if (row.white == g.white && row.black == g.black && study::dateText(row.date) == g.date &&
                row.round == g.round)
                return true;
        }
        return false;
    };
    const auto tokenAt = [&](const std::string& link) -> const study::TextToken* {
        const auto t = tokenOfLink(link);
        return t && *t < doc.tokens.size() ? &doc.tokens[*t] : nullptr;
    };

    // Runs drawn on their lines, the matches of the search marked, the links followed.
    const auto drawRuns = [&](const std::vector<md::Run>& runs, const std::vector<md::Line>& lines, ImVec2 origin,
                              float bsize, bool heading) {
        const float line_h   = lineHeight(bsize, heading);
        const ImU32 text_col = ImGui::GetColorU32(ImGuiCol_Text);
        for (std::size_t k = 0; k < lines.size(); ++k) {
            const float y = origin.y + static_cast<float>(k) * line_h;
            for (const auto& p : lines[k].pieces) {
                if (p.run >= runs.size() || p.end > runs[p.run].text.size() || p.begin > p.end) continue;
                const auto& run = runs[p.run];
                const std::string_view text(run.text.data() + p.begin, p.end - p.begin);
                ImFont* font       = fontFor(run.style, heading);
                const float sz     = sizeFor(run.style, bsize);
                const float x      = origin.x + p.x;
                const float text_y = y + (line_h - sz) * 0.5f;
                const ImVec2 min(x, y + line_h * 0.08f), max(x + p.width, y + line_h * 0.92f);
                if (run.style & md::Code)
                    dl->AddRectFilled(ImVec2(min.x - bsize * 0.1f, min.y), ImVec2(max.x + bsize * 0.1f, max.y),
                                      ImGui::GetColorU32(ImGuiCol_FrameBg), bsize * 0.18f);
                if (!highlight.empty()) {
                    for (const auto& [a, b] : md::matches(text, highlight)) {
                        const bool current = seen == match;
                        if (current && match_y) *match_y = y - ImGui::GetWindowPos().y + ImGui::GetScrollY();
                        ++seen;
                        const float xa = x + font->CalcTextSizeA(sz, FLT_MAX, 0, text.data(), text.data() + a).x;
                        const float xb = x + font->CalcTextSizeA(sz, FLT_MAX, 0, text.data(), text.data() + b).x;
                        dl->AddRectFilled(ImVec2(xa, min.y), ImVec2(xb, max.y),
                                          current ? IM_COL32(255, 150, 0, 170) : IM_COL32(255, 205, 0, 110),
                                          bsize * 0.12f);
                    }
                }
                ImU32 col = text_col;
                if (run.style & (GONE | GONE_NOTE)) {
                    col = ImGui::GetColorU32(ImGuiCol_TextDisabled);
                    if ((run.style & GONE) && window_hot && ImGui::IsMouseHoveringRect(min, max))
                        ImGui::SetTooltip("%s", TR("This game is no longer in the database: deleted, or its headers "
                                                   "changed since the link was written."));
                } else if (run.style & md::Link) {
                    col            = ui::ACCENT;
                    const bool hot = window_hot && ImGui::IsMouseHoveringRect(min, max);
                    if (hot) {
                        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                        dl->AddLine(ImVec2(x, text_y + sz), ImVec2(x + p.width, text_y + sz), col,
                                    std::max(1.0f, bsize * 0.06f));
                        const auto* token = tokenAt(run.link);
                        if (token && token->kind == study::TextToken::Kind::Game)
                            ImGui::SetTooltip("%s",
                                              (token->game.ply > 0
                                                   ? trf("Opens the game on the Board, at move {}; Back returns here",
                                                         (token->game.ply + 1) / 2)
                                                   : std::string(TR("Opens the game on the Board; Back returns here")))
                                                  .c_str());
                        else if (token)
                            ImGui::SetTooltip("%s", TR("Opens this position on the Board, in this database's tree"));
                        else if (run.link.rfind("http", 0) == 0)
                            ImGui::SetTooltip("%s", run.link.c_str());
                        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                            if (token && token->kind == study::TextToken::Kind::Game) {
                                follow = tokenOfLink(run.link);
                            } else if (token) {
                                open_fen   = token->fen;
                                open_title = token->label;
                            } else if (run.link.rfind("https://", 0) == 0 || run.link.rfind("http://", 0) == 0) {
                                open_url = run.link;
                            }
                        }
                    }
                }
                dl->AddText(font, sz, ImVec2(x, text_y), col, text.data(), text.data() + text.size());
            }
        }
        return static_cast<float>(lines.size()) * line_h;
    };

    for (std::size_t bi = 0; bi < doc.blocks.size(); ++bi) {
        const auto& tb = doc.blocks[bi];
        ImGui::PushID(static_cast<int>(bi));
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        if (tb.kind == TextBlock::Kind::Diagram) {
            const float board_w = std::min(px(260), width * 0.8f);
            chess::Board board;
            try {
                board = chess::Board(fullFen(tb.fen));
            } catch (...) {
                board = chess::Board();
            }
            BoardDecor decor;
            decor.eval_white = -1.0f;
            if (ImGui::IsRectVisible(pos, ImVec2(pos.x + board_w, pos.y + board_w)))
                drawBoard(atlas_, board, board_w, decor);
            else
                ImGui::Dummy(ImVec2(board_w, board_w));
            if (window_hot && ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + board_w, pos.y + board_w))) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                ImGui::SetTooltip("%s", TR("A click opens it on the Board, in this database's tree"));
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                    open_fen   = tb.fen;
                    open_title = TR("A diagram of the text");
                }
            }
            ImGui::TextDisabled("%s",
                                board.sideToMove() == chess::Color::WHITE ? TR("White to play") : TR("Black to play"));
            ImGui::Dummy(ImVec2(width, size * 0.4f));
            ImGui::PopID();
            continue;
        }
        const auto& m = tb.block;
        switch (m.kind) {
            case md::BlockKind::Heading:
            case md::BlockKind::Paragraph:
            case md::BlockKind::ListItem: {
                // A link to a game the database no longer has: grey, and said after it.
                std::vector<md::Run> runs;
                runs.reserve(m.runs.size() + 2);
                for (std::size_t i = 0; i < m.runs.size(); ++i) {
                    runs.push_back(m.runs[i]);
                    const auto& r = m.runs[i];
                    if (!(r.style & md::Link)) continue;
                    const auto* token = tokenAt(r.link);
                    if (!token || token->kind != study::TextToken::Kind::Game) continue;
                    if (targets ? targetOf(*tokenOfLink(r.link)).has_value() : underItsNumber(token->game)) continue;
                    runs.back().style |= GONE;
                    if (i + 1 < m.runs.size() && m.runs[i + 1].link == r.link) continue;
                    runs.push_back(md::Run{" · " + std::string(TR("game removed")), GONE_NOTE, {}});
                }
                const bool heading = m.kind == md::BlockKind::Heading;
                const bool item    = m.kind == md::BlockKind::ListItem;
                const float bsize  = heading ? headingSize(m.level) : size;
                const float indent = item ? em() * 1.4f * static_cast<float>(m.level) : 0.0f;
                const auto lines =
                    md::wrap(runs, std::max(em() * 4.0f, width - indent),
                             [&](std::string_view t, uint8_t st) { return measureText(t, st, bsize, heading); });
                const float h     = static_cast<float>(lines.size()) * lineHeight(bsize, heading);
                const float space = item ? size * 0.25f : size * 0.55f;
                if (heading && bi > 0) {
                    ImGui::Dummy(ImVec2(width, size * 0.3f));
                }
                const ImVec2 at = ImGui::GetCursorScreenPos();
                if (ImGui::IsRectVisible(at, ImVec2(at.x + width, at.y + h)) || !highlight.empty()) {
                    if (item && !m.marker.empty()) {
                        const ImVec2 ms = ImGui::CalcTextSize(m.marker.c_str());
                        dl->AddText(
                            ImVec2(at.x + indent - em() * 0.5f - ms.x, at.y + (lineHeight(size, false) - ms.y) * 0.5f),
                            ImGui::GetColorU32(ImGuiCol_TextDisabled), m.marker.c_str());
                    }
                    drawRuns(runs, lines, ImVec2(at.x + indent, at.y), bsize, heading);
                }
                ImGui::Dummy(ImVec2(width, h + space));
                break;
            }
            case md::BlockKind::Code: {
                ImGui::PushFont(ui::monoFont(), 0.0f);
                ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
                const ImVec2 at = ImGui::GetCursorScreenPos();
                const ImVec2 ts = ImGui::CalcTextSize(m.text.c_str(), nullptr, false, width);
                dl->AddRectFilled(ImVec2(at.x - px(4), at.y - px(2)), ImVec2(at.x + width, at.y + ts.y + px(2)),
                                  ImGui::GetColorU32(ImGuiCol_FrameBg), px(4));
                ImGui::TextUnformatted(m.text.c_str());
                ImGui::PopTextWrapPos();
                ImGui::PopFont();
                ImGui::Dummy(ImVec2(width, size * 0.4f));
                break;
            }
            case md::BlockKind::Table: {
                const int cols = m.rows.empty() ? 0 : static_cast<int>(m.rows.front().size());
                if (cols > 0 && cols < 64 &&
                    ImGui::BeginTable(
                        "##text_table", cols,
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchSame,
                        ImVec2(width, 0))) {
                    for (std::size_t r = 0; r < m.rows.size(); ++r) {
                        ImGui::TableNextRow(r == 0 ? ImGuiTableRowFlags_Headers : ImGuiTableRowFlags_None);
                        for (int c = 0; c < cols; ++c) {
                            ImGui::TableNextColumn();
                            if (static_cast<std::size_t>(c) < m.rows[r].size())
                                ImGui::TextWrapped("%s", md::plain(m.rows[r][static_cast<std::size_t>(c)]).c_str());
                        }
                    }
                    ImGui::EndTable();
                }
                ImGui::Dummy(ImVec2(width, size * 0.4f));
                break;
            }
            case md::BlockKind::Image: {
                ImVec2 natural;
                const ImTextureID texture = pictureName(m.src)
                                                ? textPicture(study::textsFolder(folder) / fs::path(m.src), natural)
                                                : ImTextureID_Invalid;
                if (texture == ImTextureID_Invalid || natural.x <= 0 || natural.y <= 0) {
                    ImGui::TextDisabled("%s", trf("A picture not found: {}", m.src).c_str());
                    break;
                }
                const float shown_w = std::min(width, natural.x);
                const float shown_h = shown_w * natural.y / natural.x;
                ImGui::Image(ImTextureRef(texture), ImVec2(shown_w, shown_h));
                if (!m.text.empty()) {
                    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
                    ImGui::TextDisabled("%s", m.text.c_str());
                    ImGui::PopTextWrapPos();
                }
                ImGui::Dummy(ImVec2(width, size * 0.4f));
                break;
            }
            case md::BlockKind::Rule:
                ImGui::Separator();
                break;
        }
        ImGui::PopID();
    }
    if (matches) *matches = seen;
    if (follow && *follow < doc.tokens.size()) {
        const auto& link = doc.tokens[*follow].game;
        const auto found = targets ? targetOf(*follow) : textLinkTarget(index, link);
        if (found) {
            followTextGame(*found, link);
        } else {
            db_texts_said_    = trf("{}: this game is no longer in the database.", gameLinkWords(link));
            db_texts_said_at_ = ImGui::GetTime();
        }
    } else if (open_fen) {
        openTextPosition(index, *open_fen, open_title.empty() ? std::string(TR("A position of the text")) : open_title);
    } else if (open_url) {
        SDL_OpenURL(open_url->c_str());
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The card's texts

void App::drawDatabaseTexts(std::size_t index) {
    auto* t = databaseTexts(index);
    if (!t) return;
    auto& s              = shelf();
    const auto db        = s.open(index);
    const bool writable  = db && !db->readOnly();
    const auto& io       = ImGui::GetIO();
    const bool typing    = io.WantTextInput;
    const bool free_keys = !typing && !db_renaming_ && !db_describing_ && !db_deleting_ && !db_naming_ &&
                           !db_trash_refused_ && db_named_frame_ != ImGui::GetFrameCount() &&
                           !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
    const int n          = static_cast<int>(t->texts.texts.size());
    ImGui::Dummy(ImVec2(0, px(4)));
    ui::beginCard("db_texts");
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(n ? trf("Its texts · {}", n).c_str() : TR("Its texts"));
    ui::topic(guide::topics::DatabaseTexts);
    ImGui::SameLine(0, px(16));
    ImGui::BeginDisabled(!writable);
    const bool make = ImGui::SmallButton(fmt::format("{} · Ctrl+N##text_new", TR("New text…")).c_str()) ||
                      (writable && free_keys && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_N));
    ImGui::EndDisabled();
    if (!writable && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetItemTooltip("%s", TR("Read-only while another program writes to the database: written once it lets "
                                       "it go."));
    if (make && writable) {
        openTextEditor(index, std::nullopt);
        ImGui::PopTextWrapPos();
        ui::endCard();
        return;
    }
    if (n == 0)
        ImGui::TextDisabled("%s", TR("None yet: an introduction, a survey of an opening, a lesson, kept with its "
                                     "games and linking to them, wherever the database goes."));

    // The keys: ↑ ↓ choose a text (Enter reads it, E edits it), Alt+↑ ↓ move it; Esc chooses none (Enter then opens
    // the list).
    std::optional<std::size_t> read, edit;
    if (free_keys && n > 0) {
        const auto owner = ImGui::GetID("##db_texts_keys");
        ImGui::SetKeyOwner(ImGuiKey_UpArrow, owner);
        ImGui::SetKeyOwner(ImGuiKey_DownArrow, owner);
        const bool alt = io.KeyAlt;
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, ImGuiInputFlags_Repeat, owner)) {
            if (alt && writable && db_text_row_ >= 0 && db_text_row_ + 1 < n) {
                if (study::moveText(t->texts, static_cast<std::size_t>(db_text_row_),
                                    static_cast<std::size_t>(db_text_row_) + 1)) {
                    std::swap(t->bodies[static_cast<std::size_t>(db_text_row_)],
                              t->bodies[static_cast<std::size_t>(db_text_row_) + 1]);
                    ++db_text_row_;
                    std::string error;
                    if (!study::writeTexts(t->folder, t->texts, &error)) {
                        db_texts_said_    = trf("Not moved: {}", error);
                        db_texts_said_at_ = ImGui::GetTime();
                        databaseTexts(index, true);
                    }
                }
            } else if (!alt) {
                db_text_row_ = std::min(db_text_row_ + 1, n - 1);
            }
        }
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, ImGuiInputFlags_Repeat, owner)) {
            if (alt && writable && db_text_row_ > 0) {
                if (study::moveText(t->texts, static_cast<std::size_t>(db_text_row_),
                                    static_cast<std::size_t>(db_text_row_) - 1)) {
                    std::swap(t->bodies[static_cast<std::size_t>(db_text_row_)],
                              t->bodies[static_cast<std::size_t>(db_text_row_) - 1]);
                    --db_text_row_;
                    std::string error;
                    if (!study::writeTexts(t->folder, t->texts, &error)) {
                        db_texts_said_    = trf("Not moved: {}", error);
                        db_texts_said_at_ = ImGui::GetTime();
                        databaseTexts(index, true);
                    }
                }
            } else if (!alt) {
                db_text_row_ = std::max(db_text_row_ - 1, -1);
            }
        }
        if (db_text_row_ >= 0) {
            if (keyboard::enterPressed()) read = static_cast<std::size_t>(db_text_row_);
            if (ImGui::IsKeyPressed(ImGuiKey_E, false) && !io.KeyCtrl && !io.KeyAlt && writable)
                edit = static_cast<std::size_t>(db_text_row_);
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) db_text_row_ = -1;
        }
    }
    for (int i = 0; i < n; ++i) {
        const auto& text = t->texts.texts[static_cast<std::size_t>(i)];
        const auto label =
            text.intro && text.title != TR("Introduction") ? trf("{} · introduction", text.title) : text.title;
        const bool chosen = i == db_text_row_;
        if (ImGui::Selectable(fmt::format("{}##text{}", label, i).c_str(), chosen,
                              ImGuiSelectableFlags_AllowDoubleClick,
                              ImVec2(std::min(px(520), ImGui::GetContentRegionAvail().x), 0))) {
            db_text_row_ = i;
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) read = static_cast<std::size_t>(i);
        }
        if (chosen) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", writable ? TR("Read · Enter — Edit · E — Alt+↑ ↓ moves it") : TR("Read · Enter"));
        }
    }
    if (n > 0) {
        if (db_text_row_ < 0) ImGui::TextDisabled("%s", TR("↓ chooses a text: Enter reads it, E edits it"));
        if (ImGui::SmallButton(TR("Read##text_read")) && n > 0)
            read = static_cast<std::size_t>(std::max(db_text_row_, 0));
        ImGui::SameLine();
        ImGui::BeginDisabled(!writable);
        if (ImGui::SmallButton(TR("Edit##text_edit")) && n > 0)
            edit = static_cast<std::size_t>(std::max(db_text_row_, 0));
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Export…##texts_export"))) openTextsExport(index, std::nullopt, false);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Its texts as a PDF or a page, with the games they link after them."));
        // The introduction no longer shown above the list: shown again from here.
        if (t->texts.intro() && introHidden(t->folder)) {
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Show the introduction above the list again"))) setIntroHidden(t->folder, false);
        }
        // A word across its texts.
        ImGui::SetNextItemWidth(std::min(px(320), ImGui::GetContentRegionAvail().x));
        const bool find_enter =
            ImGui::InputTextWithHint("##text_find", TR("Find words in its texts"), db_text_find_.data(),
                                     db_text_find_.size(), ImGuiInputTextFlags_EnterReturnsTrue);
        if (db_text_find_[0]) {
            // Looked for again when the words or the texts change, not at each frame.
            static std::string hits_of;
            static std::vector<TextHit> found;
            std::string of = t->folder.string() + '\n' + db_text_find_.data();
            for (const auto& b : t->bodies) of += fmt::format("\n{}", std::hash<std::string>{}(b));
            if (of != hits_of) {
                hits_of = std::move(of);
                found   = searchTexts(t->bodies, db_text_find_.data());
            }
            const auto hits = found;
            if (hits.empty()) ImGui::TextDisabled("%s", TR("No text has these words."));
            for (std::size_t h = 0; h < hits.size() && h < 12; ++h) {
                const auto& hit = hits[h];
                if (ImGui::Selectable(fmt::format("{}##hit{}", t->texts.texts[hit.text].title, h).c_str()))
                    openTextReader(index, hit.text, db_text_find_.data());
                ImGui::SameLine();
                ImGui::TextDisabled("%s", hit.snippet.c_str());
            }
            if (find_enter && !hits.empty()) openTextReader(index, hits.front().text, db_text_find_.data());
        }
    }
    // A text deleted: Ctrl+Z (or its button) puts it back.
    if (db_text_removed_ && db_text_removed_->folder == t->folder) {
        ImGui::TextUnformatted(trf("“{}” deleted.", db_text_removed_->text.title).c_str());
        ImGui::SameLine();
        if ((ImGui::SmallButton(TR("Put it back · Ctrl+Z")) ||
             (free_keys && keyboard::shortcut(ImGuiMod_Ctrl | ImGuiKey_Z))) &&
            writable) {
            const auto back = *db_text_removed_;
            std::string error;
            if (study::saveText(back.folder, t->texts, back.text, back.body, &error)) {
                if (const auto at = t->texts.find(back.text.id))
                    if (study::moveText(t->texts, *at, std::min(back.place, t->texts.texts.size() - 1)))
                        (void)study::writeTexts(back.folder, t->texts, &error);
                db_text_removed_.reset();
                databaseTexts(index, true);
                db_texts_said_ = trf("“{}” is back.", back.text.title);
            } else {
                db_texts_said_ = trf("Not put back: {}", error);
            }
            db_texts_said_at_ = ImGui::GetTime();
        }
    }
    if (!db_texts_said_.empty() && ImGui::GetTime() - db_texts_said_at_ < 8)
        ImGui::TextDisabled("%s", db_texts_said_.c_str());
    ImGui::PopTextWrapPos();
    ui::endCard();
    if (read)
        openTextReader(index, *read);
    else if (edit)
        openTextEditor(index, *edit);
}

// ---------------------------------------------------------------------------------------------------------------------
// The introduction above the list

void App::drawListIntroduction(std::size_t index) {
    auto* t = databaseTexts(index);
    if (!t) return;
    const auto at = t->texts.intro();
    if (!at || introHidden(t->folder)) return;
    const auto& text    = t->texts.texts[*at];
    const auto& body    = t->bodies[*at];
    const bool unfolded = intro_unfolded_ == t->folder.string();
    ui::beginCard("db_intro");
    ImGui::TextUnformatted(text.title.c_str());
    ui::topic(guide::topics::DatabaseTexts);
    ImGui::SameLine(0, px(16));
    if (ImGui::SmallButton(unfolded ? TR("Fold it") : TR("Read more")))
        intro_unfolded_ = unfolded ? std::string() : t->folder.string();
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Do not show it again"))) {
        setIntroHidden(t->folder, true);
        db_notice_ =
            TR("The introduction is no longer shown above the list: it stays among the database's texts, "
               "on its card, which can show it here again; Ctrl+K reads it.");
        db_notice_at_ = ImGui::GetTime();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("For this database, in your profile: the database itself is left as it is."));
    const float width = ImGui::GetContentRegionAvail().x;
    if (!unfolded) {
        // Its first three lines: the words of its paragraphs and lists, without their marks (all of them when it has
        // only headings).
        const auto doc = parseText(body);
        std::string words;
        for (const auto& b : doc.blocks)
            if (b.kind == TextBlock::Kind::Markdown &&
                (b.block.kind == md::BlockKind::Paragraph || b.block.kind == md::BlockKind::ListItem))
                words += (words.empty()                             ? ""
                          : b.block.kind == md::BlockKind::ListItem ? " · "
                                                                    : " ") +
                         md::plain(b.block.runs);
        if (words.empty()) words = textWords(doc);
        std::replace(words.begin(), words.end(), '\n', ' ');
        const std::vector<md::Run> runs{md::Run{words, md::Plain, {}}};
        const float size = ImGui::GetStyle().FontSizeBase;
        const auto lines = md::wrap(runs, std::max(em() * 4.0f, width - px(4)),
                                    [&](std::string_view w, uint8_t st) { return measureText(w, st, size, false); });
        for (std::size_t k = 0; k < lines.size() && k < 3; ++k) {
            if (lines[k].pieces.empty()) continue;
            const auto begin = lines[k].pieces.front().begin, end = lines[k].pieces.back().end;
            auto line = words.substr(begin, end - begin);
            if (k == 2 && lines.size() > 3) line += "…";
            ImGui::TextUnformatted(line.c_str());
        }
        if (lines.size() > 3 && ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (lines.size() > 3 && ImGui::IsItemClicked()) intro_unfolded_ = t->folder.string();
    } else {
        // Unfolded: read whole, its links followed, in a frame of its own when long.
        const auto db = shelf().open(index);
        const auto of = fmt::format("{}|{}|{}", t->folder.string(), db ? db->snapshot()->generation() : 0,
                                    std::hash<std::string>{}(body));
        if (intro_doc_of_ != of) {
            intro_doc_of_ = of;
            intro_doc_    = parseText(body);
            intro_targets_.assign(intro_doc_.tokens.size(), std::nullopt);
            for (std::size_t k = 0; k < intro_doc_.tokens.size(); ++k)
                if (intro_doc_.tokens[k].kind == study::TextToken::Kind::Game)
                    intro_targets_[k] = textLinkTarget(index, intro_doc_.tokens[k].game);
        }
        // As tall as it is, up to about half the window: past it, it scrolls.
        ImGui::SetNextWindowSizeConstraints(
            ImVec2(0, 0), ImVec2(FLT_MAX, std::max(px(200), ImGui::GetMainViewport()->Size.y * 0.45f)));
        ImGui::BeginChild("##db_intro_text", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY);
        drawTextDoc(intro_doc_, index, &intro_targets_, ImGui::GetContentRegionAvail().x - px(8), {});
        ImGui::EndChild();
    }
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(4)));
}

// ---------------------------------------------------------------------------------------------------------------------
// Reading

void App::openTextReader(std::size_t index, std::size_t text, const std::string& find) {
    auto* t = databaseTexts(index, true);
    if (!t || text >= t->texts.texts.size()) return;
    TextReader r;
    r.folder = t->folder;
    r.name   = shelf().entries()[index].name;
    r.id     = t->texts.texts[text].id;
    r.title  = t->texts.texts[text].title;
    r.body   = t->bodies[text];
    r.doc    = parseText(r.body);
    if (!find.empty()) {
        copyTo(r.find, find);
        r.finding      = true;
        r.scroll_match = true;
    }
    db_reader_ = std::move(r);
    db_editor_.reset();
    db_text_row_ = static_cast<int>(text);
    db_list_     = false;
    care_.reset();
    db_report_.reset();
    db_selected_ = static_cast<int>(index);
    page_        = Page::Databases;
}

bool App::drawTextReader() {
    if (!db_reader_) return false;
    auto& s = shelf();
    std::optional<std::size_t> index;
    for (std::size_t i = 0; i < s.entries().size(); ++i)
        if (s.entries()[i].folder == db_reader_->folder) index = i;
    if (!index) {
        db_reader_.reset();
        return false;
    }
    auto& r             = *db_reader_;
    const auto db       = s.open(*index);
    const bool writable = db && !db->readOnly();
    // The links' games, found again when the database changed.
    if (db && r.targets_of != db->snapshot()->generation()) {
        r.targets_of = db->snapshot()->generation();
        r.targets.assign(r.doc.tokens.size(), std::nullopt);
        for (std::size_t k = 0; k < r.doc.tokens.size(); ++k)
            if (r.doc.tokens[k].kind == study::TextToken::Kind::Game)
                r.targets[k] = textLinkTarget(*index, r.doc.tokens[k].game);
    }
    const auto& io    = ImGui::GetIO();
    const bool popup  = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
    const bool escape = !popup && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    if (escape && r.finding) {
        r.finding = false;
        r.find.fill(0);
    } else if (ui::iconButton("text_back", ui::Icon::Back, TR("Back")) || escape) {
        db_reader_.reset();
        return false;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Esc"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", trf("{} ›", r.name).c_str());
    ImGui::SameLine();
    ui::pageTitle(r.title.c_str(), guide::topics::DatabaseTexts);
    // Its tools, on the title's line.
    {
        const char* edit_label = TR("Edit · E");
        const char* exp_label  = TR("Export…");
        const char* print      = TR("Print…");
        float w                = px(40);
        for (const char* l : {edit_label, exp_label, print}) w += ImGui::CalcTextSize(l).x + px(24);
        ImGui::SameLine(std::max(ImGui::GetCursorPosX() + px(16), ImGui::GetContentRegionMax().x - w));
        ImGui::BeginDisabled(!writable);
        const bool edit =
            ImGui::SmallButton(edit_label) || (writable && !io.WantTextInput && !popup &&
                                               ImGui::IsKeyPressed(ImGuiKey_E, false) && !io.KeyCtrl && !io.KeyAlt);
        ImGui::EndDisabled();
        ImGui::SameLine();
        const bool exp = ImGui::SmallButton(exp_label);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("This text as a PDF or a page, the games it links after it, each link a "
                                       "reference to its game."));
        ImGui::SameLine();
        const bool printed = ImGui::SmallButton(print);
        const auto at      = databaseTexts(*index) ? databaseTexts(*index)->texts.find(r.id) : std::nullopt;
        if (at && edit) {
            openTextEditor(*index, *at);
            return true;
        }
        if (at && (exp || printed)) {
            openTextsExport(*index, *at, false, printed);
            return true;
        }
    }
    // Ctrl+F: its words found, Enter the next one, Shift+Enter the one before.
    if (!popup && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_F)) {
        r.finding    = true;
        r.find_focus = true;
    }
    std::vector<std::u32string> highlight;
    if (r.finding) {
        ImGui::SetNextItemWidth(std::min(px(320), ImGui::GetContentRegionAvail().x));
        if (r.find_focus) {
            ImGui::SetKeyboardFocusHere();
            r.find_focus = false;
        }
        const char* before = r.find.data();
        const std::string was(before);
        const bool enter = ImGui::InputTextWithHint("##text_find_in", TR("Find in the text"), r.find.data(),
                                                    r.find.size(), ImGuiInputTextFlags_EnterReturnsTrue);
        if (was != r.find.data()) {
            r.match        = 0;
            r.scroll_match = true;
        }
        if (enter && r.matches > 0) {
            r.match        = (r.match + (io.KeyShift ? r.matches - 1 : 1)) % r.matches;
            r.scroll_match = true;
            ImGui::SetKeyboardFocusHere(-1);
        }
        ImGui::SameLine();
        highlight = md::queryWords(r.find.data());
        if (!highlight.empty())
            ImGui::TextDisabled(
                "%s",
                r.matches == 0
                    ? TR("Not in this text")
                    : trf("{} of {} · Enter the next, Shift+Enter the one before", r.match + 1, r.matches).c_str());
        else
            ImGui::TextDisabled("%s", TR("Esc closes the search"));
    } else {
        ImGui::TextDisabled("%s", TR("Ctrl+F finds words in the text; a link opens its game on the Board, Back returns "
                                     "here; a diagram opens in the database's tree"));
    }
    ImGui::Separator();
    ImGui::BeginChild("##text_read", ImVec2(0, 0), ImGuiChildFlags_None);
    const float width = std::min(ImGui::GetContentRegionAvail().x - px(8), em() * 46.0f);
    float match_y     = -1;
    int matches       = 0;
    drawTextDoc(r.doc, *index, &r.targets, width, highlight, r.match, &match_y, &matches);
    if (!db_reader_) {  // a link followed: the reader stays, the Board shows
        ImGui::EndChild();
        return true;
    }
    r.matches = matches;
    if (r.match >= matches) r.match = 0;
    if (r.scroll_match && match_y >= 0) {
        ImGui::SetScrollY(std::max(0.0f, match_y - ImGui::GetWindowHeight() * 0.3f));
        r.scroll_match = false;
    }
    if (!db_texts_said_.empty() && ImGui::GetTime() - db_texts_said_at_ < 8)
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", db_texts_said_.c_str());
    ImGui::EndChild();
    return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Writing

void App::openTextEditor(std::size_t index, std::optional<std::size_t> text) {
    auto* t = databaseTexts(index, true);
    if (!t) return;
    TextEditor e;
    e.folder = t->folder;
    e.name   = shelf().entries()[index].name;
    if (text && *text < t->texts.texts.size()) {
        e.text = t->texts.texts[*text];
        e.body = t->bodies[*text];
    } else {
        // A new one: the introduction when the database has none and no text yet.
        e.fresh      = true;
        e.text.id    = study::newTextId(t->folder);
        e.text.intro = t->texts.empty();
        e.text.title = t->texts.empty() ? std::string(TR("Introduction")) : std::string();
        e.saved_body = e.body;
    }
    e.saved_body  = e.fresh ? std::string() : e.body;
    e.saved_title = e.fresh ? std::string() : e.text.title;
    e.saved_intro = e.fresh ? false : e.text.intro;
    copyTo(e.title, e.text.title);
    db_editor_ = std::move(e);
    db_list_   = false;
    care_.reset();
    db_report_.reset();
    db_selected_ = static_cast<int>(index);
    page_        = Page::Databases;
}

bool App::saveTextEditor() {
    if (!db_editor_) return false;
    auto& e = *db_editor_;
    auto& s = shelf();
    std::optional<std::size_t> index;
    for (std::size_t i = 0; i < s.entries().size(); ++i)
        if (s.entries()[i].folder == e.folder) index = i;
    const auto db = index ? s.open(*index) : nullptr;
    if (!db || db->readOnly()) {
        e.said =
            TR("Not saved: the database is read-only while another program writes to it; save once it "
               "lets it go.");
        e.said_error = true;
        return false;
    }
    auto title = trimmedText(e.title.data());
    if (title.empty()) title = study::firstHeading(e.body);
    if (title.empty()) title = TR("Untitled text");
    e.text.title = title;
    auto* t      = databaseTexts(*index, true);
    std::string error;
    if (!t || !study::saveText(e.folder, t->texts, e.text, e.body, &error)) {
        e.said       = trf("Not saved: {}", error);
        e.said_error = true;
        return false;
    }
    t = databaseTexts(*index, true);
    if (const auto at = t->texts.find(e.text.id)) db_text_row_ = static_cast<int>(*at);
    e.fresh       = false;
    e.saved_body  = e.body;
    e.saved_title = title;
    e.saved_intro = e.text.intro;
    copyTo(e.title, title);
    e.said       = TR("Saved.");
    e.said_error = false;
    intro_doc_of_.clear();
    // The text read before, read again as saved.
    if (db_reader_ && db_reader_->folder == e.folder && db_reader_->id == e.text.id) {
        db_reader_->title      = title;
        db_reader_->body       = e.body;
        db_reader_->doc        = parseText(e.body);
        db_reader_->targets_of = ~uint64_t{0};
    }
    return true;
}

bool App::drawTextEditor() {
    if (!db_editor_) return false;
    auto& s = shelf();
    std::optional<std::size_t> index;
    for (std::size_t i = 0; i < s.entries().size(); ++i)
        if (s.entries()[i].folder == db_editor_->folder) index = i;
    if (!index) {
        db_editor_.reset();
        return false;
    }
    auto& e              = *db_editor_;
    const bool changed   = e.body != e.saved_body || trimmedText(e.title.data()) != e.saved_title ||
                           e.text.intro != e.saved_intro || e.fresh;
    const bool empty     = e.fresh && e.body.empty();
    const auto source_id = ImGui::GetID("##text_source");
    const auto title_id  = ImGui::GetID("##text_title");
    const bool editing   = ImGui::GetActiveID() == source_id || ImGui::GetActiveID() == title_id;
    const bool popup     = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
    // Escape is the editor's, not the fields' (which would put their text back as it was).
    bool escape = !popup && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    if (escape && editing)
        ImGui::SetKeyOwner(ImGuiKey_Escape, ImGui::GetID("##text_editor_keys"), ImGuiInputFlags_LockThisFrame);
    const bool save_key = !popup && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_S);
    const auto close    = [&] {
        db_editor_.reset();
        if (db_reader_) db_reader_->targets_of = ~uint64_t{0};
    };

    // Leaving with changes, asked in place over the text: Enter (or Ctrl+S) saves and leaves, a click leaves them
    // unsaved, Esc keeps writing. Its deletion, shown the same way: Enter deletes it (Ctrl+Z on the card puts it
    // back), Esc keeps it.
    const bool asking = e.leaving || e.deleting;
    if (e.leaving) {
        ui::beginCard("text_leaving");
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           trf("“{}” has changes not saved.", e.title[0] ? e.title.data() : TR("This text")).c_str());
        const bool save = ui::primaryButton(TR("Save and leave · Enter")) || save_key || keyboard::enterPressed();
        ImGui::SameLine();
        const bool leave = ImGui::Button(TR("Leave without saving"));
        ImGui::SameLine();
        const bool keep = ImGui::Button(TR("Keep writing · Esc")) || escape;
        ui::endCard();
        if ((save && saveTextEditor()) || leave) {
            close();
            return false;
        }
        if (keep) {
            e.leaving = false;
            e.focus   = true;
        }
    } else if (e.deleting) {
        ui::beginCard("text_deleting");
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", trf("Delete “{}”?", e.saved_title).c_str());
        ImGui::TextDisabled("%s", TR("Its file leaves the database's folder; on the database's card, Ctrl+Z puts it "
                                     "back while the program runs."));
        const bool go = ui::primaryButton(TR("Delete · Enter")) || keyboard::enterPressed();
        ImGui::SameLine();
        const bool keep = ImGui::Button(TR("Keep it · Esc")) || escape;
        ui::endCard();
        if (go) {
            auto* t = databaseTexts(*index, true);
            std::string error;
            const auto place = t ? t->texts.find(e.text.id) : std::nullopt;
            if (t && study::removeText(e.folder, t->texts, e.text.id, &error)) {
                TextRemoved removed;
                removed.folder     = e.folder;
                removed.text       = e.text;
                removed.text.title = e.saved_title;
                removed.text.intro = e.saved_intro;
                removed.body       = e.saved_body;
                removed.place      = place.value_or(0);
                db_text_removed_   = std::move(removed);
                databaseTexts(*index, true);
                db_text_row_ = -1;
                if (db_reader_ && db_reader_->id == e.text.id) db_reader_.reset();
                db_editor_.reset();
                intro_doc_of_.clear();
                return false;
            }
            e.said       = trf("Not deleted: {}", error);
            e.said_error = true;
            e.deleting   = false;
        }
        if (keep) e.deleting = false;
    } else {
        if (save_key) saveTextEditor();
        if (escape) {
            if (changed && !empty) {
                e.leaving = true;
                ImGui::ClearActiveID();  // the source no longer takes the keys: Enter is the question's
            } else {
                close();
                return false;
            }
        }
    }
    ImGui::BeginDisabled(asking);

    // Its title, whether it is the introduction, Save and Delete.
    if (ui::iconButton("text_editor_back", ui::Icon::Back, TR("Back"))) {
        if (changed && !empty) {
            e.leaving = true;
        } else {
            ImGui::EndDisabled();
            close();
            return false;
        }
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("Esc; with changes, asked first"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", trf("{} ›", e.name).c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(std::min(px(380), ImGui::GetContentRegionAvail().x * 0.45f));
    ImGui::InputTextWithHint("##text_title", TR("The text's title"), e.title.data(), e.title.size());
    ImGui::SameLine();
    ImGui::Checkbox(TR("The database's introduction"), &e.text.intro);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("Shown folded above the list when it opens; one text of the database at most is."));
    ImGui::SameLine();
    if (ui::primaryButton(TR("Save · Ctrl+S"), changed)) saveTextEditor();
    if (!e.fresh) {
        ImGui::SameLine();
        if (ImGui::Button(TR("Delete…"))) {
            e.deleting = true;
            ImGui::ClearActiveID();
        }
    }
    ui::topic(guide::topics::WritingText);
    if (!e.said.empty()) {
        ImGui::SameLine();
        if (e.said_error)
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::BAD), "%s", e.said.c_str());
        else
            ImGui::TextDisabled("%s", e.said.c_str());
    }

    // The buttons: a heading, the Board's position as a diagram (Ctrl+D), a link to the chosen game (Ctrl+L), a link
    // to the Board's position.
    std::optional<study::GameLink> chosen;
    {
        const auto db         = s.open(*index);
        const auto folder_key = e.folder.string();
        if (db && db_view_ && db_view_->snapshot && db_selected_ == static_cast<int>(*index) &&
            db_view_of_.substr(0, db_view_of_.find('|')) == folder_key && db_row_ < db_view_->ids.size())
            chosen = linkTo(e.name, *db_view_->snapshot, db_view_->ids[db_row_], 0);
        else if (db && board_origin_ && board_origin_->folder == e.folder &&
                 board_origin_->id < db->snapshot()->games())
            chosen = linkTo(e.name, *db->snapshot(), board_origin_->id, board_.ply);
    }
    const auto insert = [&](std::string text, int kind) {
        e.insert      = std::move(text);
        e.insert_kind = kind;
        if (ImGui::GetActiveID() != source_id) e.restore = e.cursor;
        e.focus = true;
    };
    if (ImGui::Button(TR("Heading"))) insert("## ", 2);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", trf("“{} ” at the start of the line: a heading.", "##").c_str());
    ImGui::SameLine();
    const bool variant = board_.variantGame();
    ImGui::BeginDisabled(variant);
    if (ImGui::Button(TR("Diagram of the Board's position · Ctrl+D")) ||
        (!variant && !popup && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_D)))
        insert(study::diagramToken(boardFen()), 1);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", variant ? TR("The Board shows a variant's game: its positions are not diagrams here.")
                                        : TR("The position on the Board now, drawn where the cursor is. Other programs "
                                             "call this a diagram or a board in the text."));
    ImGui::SameLine();
    ImGui::BeginDisabled(!chosen);
    if (ImGui::Button(TR("Link to the chosen game · Ctrl+L")) ||
        (chosen && !popup && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_L)))
        insert(study::gameLinkCommand(*chosen), 0);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", chosen ? trf("{}: a click on the link opens it on the Board.", chosen->label).c_str()
                                       : TR("No game chosen: choose one in the database's list, or open one of its "
                                            "games on the Board, then come back."));
    ImGui::SameLine();
    ImGui::BeginDisabled(variant);
    if (ImGui::Button(TR("Link to the Board's position")))
        insert(study::positionLinkCommand({TR("this position"), boardFen()}), 0);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", TR("Words that open the Board's position, in the database's tree; change “this "
                                   "position” in the source to your own words."));
    ImGui::TextDisabled("%s",
                        chosen ? trf("The chosen game: {}", chosen->label).c_str() : TR("No game chosen in the list."));
    ImGui::SameLine(0, px(16));
    ImGui::TextDisabled("%s", TR("**bold**, *italic*, “- ” a list; Ctrl+Z undoes"));

    // The source and its preview, side by side.
    const float avail_w = ImGui::GetContentRegionAvail().x;
    const float avail_h = ImGui::GetContentRegionAvail().y;
    const float half    = (avail_w - px(14)) * 0.5f;
    ImGui::BeginGroup();
    if (e.focus) {
        ImGui::SetKeyboardFocusHere();
        e.focus = false;
    }
    SourceEdit edit{&e.body, &e.cursor, &e.restore, &e.insert, &e.insert_kind};
    ImGui::PushFont(ui::monoFont(), 0.0f);
    ImGui::InputTextMultiline(
        "##text_source", e.body.data(), e.body.capacity() + 1, ImVec2(half, avail_h),
        ImGuiInputTextFlags_CallbackResize | ImGuiInputTextFlags_CallbackAlways | ImGuiInputTextFlags_WordWrap,
        sourceCallback, &edit);
    ImGui::PopFont();
    ImGui::EndGroup();
    ImGui::SameLine(0, px(14));
    ImGui::BeginChild("##text_preview", ImVec2(0, avail_h), ImGuiChildFlags_Borders);
    if (e.preview_of != e.body) {
        e.preview    = parseText(e.body);
        e.preview_of = e.body;
    }
    ImGui::TextDisabled("%s", TR("Preview"));
    drawTextDoc(e.preview, *index, nullptr, ImGui::GetContentRegionAvail().x - px(8), {});
    ImGui::EndChild();
    ImGui::EndDisabled();
    return db_editor_.has_value();
}

// ---------------------------------------------------------------------------------------------------------------------
// Exported

void App::openTextsExport(std::size_t index, std::optional<std::size_t> one, bool html, bool print) {
    auto* t = databaseTexts(index, true);
    if (!t || t->texts.empty()) return;
    std::vector<PrintedText> texts;
    for (std::size_t i = 0; i < t->texts.texts.size(); ++i)
        if (!one || *one == i) texts.push_back({t->texts.texts[i].title, t->bodies[i]});
    if (texts.empty()) return;
    const auto& name        = shelf().entries()[index].name;
    const LinkedGames games = [this, index](const study::GameLink& link) -> std::optional<LinkedGame> {
        const auto target = textLinkTarget(index, link);
        if (!target) return std::nullopt;
        const auto db = shelf().open(static_cast<std::size_t>(target->database));
        if (!db) return std::nullopt;
        const auto snap = db->snapshot();
        auto r          = study::readPgnGame(study::exportedPgn(*snap, target->id, false));
        if (!r.tree) return std::nullopt;
        LinkedGame g;
        g.key           = fmt::format("{}#{}", target->database, target->id);
        g.game.tree     = std::move(*r.tree);
        g.game.chess960 = r.chess960;
        const auto ids  = snap->rowIds(target->id);
        g.game.white    = std::string(snap->shownName(ids.white));
        g.game.black    = std::string(snap->shownName(ids.black));
        return g;
    };
    const auto letter = exportSettings().paper < 0 ? publish::systemLetter() : exportSettings().paper == 1;
    ExportSheet e;
    e.subject      = ExportSheet::Subject::Report;
    e.subject_text = one ? trf("the text “{}”", texts.front().title) : trf("the texts of “{}”", name);
    e.stem         = publish::fileStem(one ? texts.front().title : name);
    if (e.stem.empty()) e.stem = "texts";
    e.document = textsDocument(texts, name, games, study::textsFolder(t->folder), letter, exportLook());
    e.formats  = {ExportFormat::Html, ExportFormat::Pdf};
    showExport(std::move(e), static_cast<int>(html ? ExportFormat::Html : ExportFormat::Pdf));
    if (print) exportPrint();
}

}  // namespace fcg

namespace fcg {

// ---------------------------------------------------------------------------------------------------------------------
// The introduction a PGN began with, offered once it is imported

void App::drawImportIntroduction(std::size_t index) {
    if (!db_outcome_ || !db_outcome_->intro) return;
    auto& o = *db_outcome_;
    auto* t = databaseTexts(index);
    if (!t) return;
    const auto title = o.intro->title.empty() ? std::string(TR("Introduction")) : o.intro->title;
    const auto db    = shelf().open(index);
    if (o.intro_done == 2) return;
    if (o.intro_done == 1) {
        ImGui::TextUnformatted(
            trf("“{}” is the database's introduction: shown above its list, read among its texts.", title).c_str());
        if (o.intro_game) ImGui::TextDisabled("%s", TR("The game without moves that held it is marked deleted."));
        return;
    }
    ImGui::TextUnformatted(
        trf("The file begins with an introduction: “{}”, the comment of a game without moves.", title).c_str());
    ui::topic(guide::topics::DatabaseTexts);
    const auto current = t->texts.intro();
    ImGui::BeginDisabled(!db || db->readOnly());
    if (ImGui::SmallButton(current ? TR("Make it the database's introduction")
                                   : TR("Keep it as the database's introduction"))) {
        study::DbText text;
        text.id    = study::newTextId(t->folder);
        text.title = title;
        text.intro = true;
        std::string error;
        if (study::saveText(t->folder, t->texts, text, o.intro->body, &error)) {
            if (o.intro_game) {
                try {
                    db->setDeleted(std::vector<study::GameId>{*o.intro_game}, true);
                    shelf().rebuildTree(index);  // its opening tree without it
                } catch (const std::exception& e) {
                    db_texts_said_    = trf("The game without moves stays: {}.", storeErrorText(e));
                    db_texts_said_at_ = ImGui::GetTime();
                    o.intro_game.reset();
                }
            }
            databaseTexts(index, true);
            intro_doc_of_.clear();
            o.intro_done = 1;
        } else {
            db_texts_said_    = trf("Not kept: {}", error);
            db_texts_said_at_ = ImGui::GetTime();
        }
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip(
            "%s", current ? trf("In place of “{}”, which stays among its texts; the game without moves that held it is "
                                "marked deleted.",
                                t->texts.texts[*current].title)
                                .c_str()
                          : TR("Kept among its texts and shown above its list; the game without moves that held it is "
                               "marked deleted."));
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Leave it as a game"))) o.intro_done = 2;
}

}  // namespace fcg
