// The Export sheet's words (#221, mockup M34, board 4): a game as a Word file, copied with its formatting for a
// document already open, or as plain text; and the QR code of a position or a game, which opens it on lichess.org's
// analysis board: the moves are in the address, so that nothing is sent by making it. The rest of the sheet is
// view_export.cpp's, the files publish_word.hpp's.

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>

#include <SDL3/SDL_clipboard.h>
#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/game_tree.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "lichess_share.hpp"
#include "publish_word.hpp"
#include "qr.hpp"
#include "ui.hpp"
#include "widgets.hpp"

#ifdef _WIN32
#    include <windows.h>
#endif

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// What the clipboard holds until another program takes its place: the text with its formatting, twice, and without.
struct Copied {
    std::string rtf, html, text;
};
const void* copiedData(void* userdata, const char* mime, std::size_t* size) {
    const auto* c    = static_cast<const Copied*>(userdata);
    const auto* data = !mime                                 ? &c->text
                       : std::strstr(mime, "rtf")            ? &c->rtf
                       : std::strcmp(mime, "text/html") == 0 ? &c->html
                                                             : &c->text;
    *size            = data->size();
    return data->data();
}
void copiedCleanup(void* userdata) { delete static_cast<Copied*>(userdata); }

#ifdef _WIN32
// SDL gives Windows the plain text and the pictures only: the formats Word and the others read are put beside it.
bool addFormatted(const Copied& c) {
    const auto put = [](UINT format, const std::string& bytes) {
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes.size() + 1);
        if (!memory) return false;
        if (void* to = GlobalLock(memory)) {
            std::memcpy(to, bytes.c_str(), bytes.size() + 1);
            GlobalUnlock(memory);
        }
        if (SetClipboardData(format, memory)) return true;
        GlobalFree(memory);
        return false;
    };
    // "HTML Format": the fragment and where it begins and ends, in bytes, before it.
    const std::string open = "<html><body>\r\n<!--StartFragment-->", close = "<!--EndFragment-->\r\n</body></html>";
    const auto header = [&](std::size_t base) {
        return fmt::format(
            "Version:0.9\r\nStartHTML:{:010}\r\nEndHTML:{:010}\r\nStartFragment:{:010}\r\nEndFragment:{:010}"
            "\r\n",
            base, base + open.size() + c.html.size() + close.size(), base + open.size(),
            base + open.size() + c.html.size());
    };
    if (!OpenClipboard(GetActiveWindow())) return false;
    const bool ok = put(RegisterClipboardFormatW(L"Rich Text Format"), c.rtf) &&
                    put(RegisterClipboardFormatW(L"HTML Format"), header(header(0).size()) + open + c.html + close);
    CloseClipboard();
    return ok;
}
#endif

// Tried with Word, LibreOffice and WordPad's formats on Linux and Windows; not on a Mac yet: not offered there.
constexpr bool FORMATTED_COPY =
#ifdef __APPLE__
    false;
#else
    true;
#endif

}  // namespace

publish::Document App::textDocument() {
    const auto& st = exportSettings();
    auto& e        = *export_;
    publish::PrintGame g;
    g.tree        = e.game.tree;
    g.chess960    = e.game.chess960;
    g.start_notes = e.game.start_notes;
    g.white       = e.game.white;
    g.black       = e.game.black;
    g.key_plies   = e.key_plies;
    g.media       = e.media_folder;
    if (!st.text_variations) g.tree.variations.clear();
    if (!st.text_comments) {
        g.tree.main.pre_comment.clear();
        g.tree.main.pre_langs.clear();
        const auto strip = [](std::vector<ReplayMove>& moves) {
            for (auto& m : moves) {
                m.notes.before.clear();
                m.notes.before_langs.clear();
                m.notes.after.clear();
                m.notes.after_langs.clear();
            }
        };
        strip(g.tree.main.moves);
        for (auto& v : g.tree.variations) strip(v.moves);
    }
    publish::GamePrintOptions o;
    o.columns  = 1;
    o.diagrams = st.text_diagrams == 0   ? publish::DiagramsAt::KeyMoments
                 : st.text_diagrams == 1 ? publish::DiagramsAt::MarkedComments
                                         : publish::DiagramsAt::None;
    o.evals    = st.text_evals;
    o.letters  = static_cast<publish::GamePrintOptions::Letters>(std::clamp(st.text_letters, 0, 2));
    if (st.game_qr) o.qr = qrAddress(true);
    auto d  = publish::gameDocument(g, o, exportLook());
    d.setup = pageSetup(d.title);
    return d;
}

void App::drawTextPreview(float width) {
    auto& e        = *export_;
    const auto& st = exportSettings();
    const auto of  = fmt::format("text|{}|{}|{}|{}|{}|{}|{}", st.text_letters, st.text_diagrams, st.text_comments,
                                 st.text_variations, st.text_evals, st.game_qr, i18n::info(i18n::language()).code);
    if (of != e.text_of) {
        const auto doc = textDocument();
        // The diagrams said where they are: the file has them.
        std::string text;
        for (const auto& b : doc.blocks) {
            publish::Document one;
            one.blocks = {b};
            if (b.kind == publish::Block::Kind::Diagram)
                text += std::string("[") + TR("diagram") + (b.caption.empty() ? "" : ", " + b.caption) + "]\n";
            else if (b.kind == publish::Block::Kind::Qr)
                text += std::string("[") + TR("QR code") + "]\n";
            else
                text += publish::plainText(one);
        }
        e.text_preview = text;
        e.text_of      = of;
    }
    ImGui::TextDisabled("%s", trf("Preview · {}: its words", exportFileName(ExportFormat::Text)).c_str());
    ui::beginCard("export_text_preview", ImVec2(width, 0));
    if (ImFont* serif = ui::pageSerifFont(false, false)) ImGui::PushFont(serif, ImGui::GetFontSize());
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width - px(24));
    const float room = std::max(px(380), ImGui::GetContentRegionAvail().y - px(60));
    if (ImGui::BeginChild("##text_preview", ImVec2(width - px(24), room))) {
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted(e.text_preview.c_str());
        ImGui::PopTextWrapPos();
    }
    ImGui::EndChild();
    ImGui::PopTextWrapPos();
    ImGui::PopFont();
    ui::endCard();
}

void App::copyText(bool formatted) {
    auto& e        = *export_;
    const auto doc = textDocument();
    if (!formatted) {
        ImGui::SetClipboardText(publish::plainText(doc).c_str());
        e.said = TR("The text is in the clipboard");
        return;
    }
    auto* copied        = new Copied{publish::rtfText(doc), publish::pastedHtml(doc), publish::plainText(doc)};
    const char* mimes[] = {"text/rtf", "application/rtf", "text/html", "text/plain;charset=utf-8", "text/plain"};
#ifdef _WIN32
    const Copied kept = *copied;
#endif
    bool ok = SDL_SetClipboardData(copiedData, copiedCleanup, copied, mimes, 5);
#ifdef _WIN32
    ok = ok && addFormatted(kept);
#endif
    e.said = ok ? std::string(TR("The game is in the clipboard with its formatting: paste it in your document"))
                : trf("The clipboard refused it: {}", SDL_GetError());
}

void App::drawTextOptions() {
    auto& e         = *export_;
    auto& st        = exportSettings();
    const auto keep = [&](bool changed) {
        if (changed) keepExportSettings();
    };
    const auto choice = [&](const char* id, int& value, const std::vector<std::string>& of) {
        const ui::Id scope(id);
        for (std::size_t i = 0; i < of.size(); ++i) {
            if (i > 0) ui::sameLineOrWrap(of[i].c_str());
            if (ui::chip(of[i].c_str(), value == static_cast<int>(i), of[i].c_str()) && value != static_cast<int>(i)) {
                value = static_cast<int>(i);
                keepExportSettings();
            }
        }
    };
    ImGui::TextUnformatted(TR("What it holds"));
    keep(ImGui::Checkbox(TR("The comments"), &st.text_comments));
    keep(ImGui::Checkbox(TR("The variations"), &st.text_variations));
    keep(ImGui::Checkbox(TR("The evaluations, beside the moves"), &st.text_evals));
    if (!qrAddress(true).empty())
        keep(ImGui::Checkbox(TR("A QR code that opens the game on lichess.org"), &st.game_qr));
    ImGui::TextUnformatted(TR("The pieces in the moves"));
    choice("letters", st.text_letters,
           {trf("your letters, {}", localSan("Nf3")), trf("English, {}", "Nf3"),
            trf("figurines, {}", publish::sanIn(publish::GamePrintOptions::Letters::Figurines, "Nf3"))});
    ImGui::TextUnformatted(TR("Diagrams, in the Word file"));
    choice("text_diagrams", st.text_diagrams, {TR("at the key moments"), TR("at each marked comment"), TR("none")});
    ImGui::Dummy(ImVec2(0, px(4)));
    if (ui::primaryButton(TR("Save the Word document…"), true, 0, ui::PrimaryHover::Translucent)) exportSave();
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Enter"));
    if (FORMATTED_COPY) {
        if (ImGui::Button(TR("Copy with the formatting"))) copyText(true);
        ImGui::SameLine();
    }
    if (ImGui::Button(TR("Copy the text"))) copyText(false);
    if (!export_) return;
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(360));
    ImGui::TextDisabled("%s", TR("Word, LibreOffice, Pages and Google Docs open it. Its styles are named (Chess moves, "
                                 "Chess comment…): change one in the document and the whole game follows. Save it as "
                                 ".txt for the words alone."));
    ImGui::PopTextWrapPos();
    (void)e;
}

// ---------------------------------------------------------------------------------------------------------------------
// The QR code

std::string App::qrAddress(bool game) {
    if (!export_) return {};
    const auto& e    = *export_;
    const bool board = e.subject == ExportSheet::Subject::Board;
    if (!board && e.subject != ExportSheet::Subject::Database) return {};
    // Nothing that leads to an analysis of a game being played on Lichess (R17), as "lichess.org…" does.
    if (board && toLichessLock(game)) return {};
    const auto line = lineOf(e.game.tree, e.game.line);
    if (!game) {
        const auto at = boardAt(line, e.game.chess960, std::clamp(e.game.ply, 0, static_cast<int>(line.moves.size())));
        return lichess::analysisUrl(at.getFen(), e.game.chess960, false);
    }
    // The site's address of a game starts from the standard position.
    const auto& start = e.game.tree.main.start_fen;
    if (e.game.chess960 || (!start.empty() && start != chess::constants::STARTPOS)) return {};
    std::vector<std::string> sans;
    for (const auto& m : e.game.tree.main.moves) sans.push_back(m.san);
    const auto url = lichess::gameUrl(sans);
    return !url.empty() && makeQr(url).size > 0 ? url : std::string();
}

void App::drawQrOptions() {
    auto& e = *export_;
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("A QR code:"));
    const std::pair<const char*, int> of[] = {{TR("no"), 0}, {TR("of the position"), 1}, {TR("of the game"), 2}};
    for (const auto& [label, v] : of) {
        if (v > 0 && qrAddress(v == 2).empty()) continue;
        ui::sameLineOrWrap(label);
        if (ui::chip(label, e.qr == v, label)) e.qr = v;
    }
    if (e.qr == 0) return;
    const auto url  = qrAddress(e.qr == 2);
    const auto code = makeQr(url);
    if (url.empty() || code.size == 0) {
        e.qr = 0;
        return;
    }
    const float side = px(150), m = std::floor(side / static_cast<float>(code.size + 8));
    const ImVec2 o   = ImGui::GetCursorScreenPos();
    auto* dl         = ImGui::GetWindowDrawList();
    const float full = m * static_cast<float>(code.size + 8);
    dl->AddRectFilled(o, ImVec2(o.x + full, o.y + full), IM_COL32_WHITE);
    for (int y = 0; y < code.size; ++y)
        for (int x = 0; x < code.size; ++x)
            if (code.at(x, y)) {
                const ImVec2 p(o.x + m * static_cast<float>(x + 4), o.y + m * static_cast<float>(y + 4));
                dl->AddRectFilled(p, ImVec2(p.x + m, p.y + m), IM_COL32_BLACK);
            }
    ImGui::Dummy(ImVec2(full, full));
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(230));
    ImGui::TextUnformatted(TR("A phone opens it on lichess.org's board."));
    ImGui::TextDisabled("%s",
                        TR("Nothing is sent by making it: the moves are in the address, without the names nor the "
                           "comments. Lichess sees them when someone scans the code."));
    // Beyond a hundred modules a side, a small print of it is not read.
    if (code.size > 100)
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           TR("A long game: print it at least 5 cm wide, or take the position's."));
    ImGui::PopTextWrapPos();
    if (ImGui::SmallButton(TR("Save the code…"))) saveQr();
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Copy its address"))) {
        ImGui::SetClipboardText(url.c_str());
        e.said = TR("The address is in the clipboard");
    }
    ImGui::EndGroup();
    ImGui::Separator();
}

void App::saveQr() {
    const auto& st = exportSettings();
    std::error_code ec;
    fs::path folder = st.folder.empty() ? fs::path() : fs::path(st.folder);
    if (folder.empty() || !fs::is_directory(folder, ec)) folder = storage_.root();
    const auto suggested = (folder / (export_->stem + "-qr.png")).u8string();
    dialogs_.saveFile(
        [this](const std::string& path) {
            if (export_) writeQr(path);
        },
        {{TR("PNG image"), "png"}, {TR("SVG image"), "svg"}}, std::string(suggested.begin(), suggested.end()));
}

void App::writeQr(const fs::path& chosen) {
    auto& e       = *export_;
    fs::path file = chosen;
    if (file.extension().empty()) file += ".png";
    const auto code = makeQr(qrAddress(e.qr == 2));
    if (code.size == 0) return;
    publish::Drawing d;
    d.width = d.height = static_cast<float>(code.size + 8);
    d.rect(0, 0, d.width, d.height, {255, 255, 255, 255});
    std::vector<publish::PageRect> rects;
    publish::qrRects(rects, code, 4, 4, static_cast<float>(code.size));
    for (const auto& r : rects) d.rect(r.x, r.y, r.w, r.h, {0, 0, 0, 255});
    const auto bytes = file.extension() == ".svg"
                           ? publish::svgDocument(publish::svgElements(d, "q"), d.width, d.height, false)
                           : publish::pngBytes(publish::rasterize(d, 10));
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << bytes;
    out.close();
    if (!out) {
        e.problem      = ExportSheet::Problem::Folder;
        e.problem_path = file.parent_path();
        return;
    }
    e.saved         = file;
    const auto name = file.filename().u8string();
    e.said          = trf("Saved: {}", std::string(name.begin(), name.end()));
}

}  // namespace fcg
