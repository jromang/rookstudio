// The Export sheet's positions (#214, mockup M34, boards 1 and 2; publish_sheet.hpp): where they come from (a
// collection, the user's mistakes, the games of the list at the position its search found, a game's marked diagrams or
// its positions every few moves), which are kept and in what order; the worksheet made of them, and the diagrams saved
// together, a folder of numbered pictures or a page of PDF. The rest of the sheet is view_export.cpp's.

#include <algorithm>
#include <filesystem>
#include <fstream>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/game_tree.hpp>
#include <study/pgn_export.hpp>
#include <study/pgn_reader.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "mistakes_page.hpp"
#include "publish_pdf.hpp"
#include "publish_sheet.hpp"
#include "puzzles_page.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

constexpr std::size_t MOST_POSITIONS = 600;  // in one file or folder: 100 pages of six

// `text` cut to `width` with "…".
std::string fitted(std::string text, float width) {
    if (ImGui::CalcTextSize(text.c_str()).x <= width) return text;
    while (!text.empty() && ImGui::CalcTextSize((text + "…").c_str()).x > width) {
        do text.pop_back();
        while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80);
        if (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0xC0) text.pop_back();
    }
    return text + "…";
}

// The pieces and marks of a position on the app's board.
BoardDecor decorOf(const publish::DiagramSpec& spec, bool flipped) {
    BoardDecor decor;
    decor.eval_white  = -1;
    decor.flipped     = flipped;
    decor.last_move   = spec.last_move;
    decor.coordinates = false;
    for (const auto& q : spec.squares)
        if (q.from >= 0) decor.tints.push_back({chess::Square(q.from), markColour(q.colour, true)});
    for (const auto& a : spec.arrows)
        if (a.from >= 0 && a.to >= 0)
            decor.arrows.push_back({chess::Move::make<chess::Move::NORMAL>(chess::Square(a.from), chess::Square(a.to)),
                                    markColour(a.colour, false)});
    return decor;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Where they come from

void App::findPositionSources(ExportSheet& e) {
    using Source = ExportSheet::PositionSource;
    e.sources.clear();
    const bool game = e.subject == ExportSheet::Subject::Board || e.subject == ExportSheet::Subject::Database;
    if (game) e.sources.push_back({Source::Kind::Shown, {}, TR("The position shown"), 1});
    if (e.found && !e.found->empty())
        e.sources.push_back(
            {Source::Kind::Found, {}, TR("The filter's games, at the position found"), e.found->size()});
    if (game && !e.game.tree.main.moves.empty()) {
        publish::PrintGame g;
        g.tree = e.game.tree;
        if (const auto marked = publish::diagramPlies(g, publish::DiagramsAt::MarkedComments); !marked.empty())
            e.sources.push_back({Source::Kind::Marked, {}, TR("This game, its marked diagrams"), marked.size()});
        e.sources.push_back({Source::Kind::Every, {}, TR("This game, every few moves"), 0});
    }
    if (puzzles_)
        for (const auto& c : puzzles_->collections())
            if (!c.exercises.empty())
                e.sources.push_back(
                    {Source::Kind::Collection, c.id, trf("Collection “{}”", c.name), c.exercises.size()});
    if (mistakes_)
        if (const auto n = mistakes_->mistakeExercises().size(); n > 0)
            e.sources.push_back({Source::Kind::Mistakes, {}, TR("Your mistakes"), n});
}

const App::ExportSheet::PositionSource* App::positionSource() const {
    if (!export_) return nullptr;
    const auto& e    = *export_;
    const bool sheet = export_settings_.format == static_cast<int>(ExportFormat::Sheet);
    const auto at    = sheet ? e.sheet_source : e.diagram_source;
    return at < e.sources.size() ? &e.sources[at] : nullptr;
}

bool App::exportSeries() const {
    using Source  = ExportSheet::PositionSource;
    const auto* s = positionSource();
    return s && export_settings_.format == static_cast<int>(ExportFormat::Diagram) && s->kind != Source::Kind::Shown;
}

// The positions of the source chosen, read again when it changes; then those kept, in their order.
void App::readExportPositions() {
    using Source   = ExportSheet::PositionSource;
    auto& e        = *export_;
    const auto& st = exportSettings();
    const auto* s  = positionSource();
    if (!s) {
        e.positions.clear();
        e.chosen_positions.clear();
        e.positions_of = e.order_of = std::string();
        return;
    }
    const auto of = fmt::format("{}|{}|{}|{}", static_cast<int>(s->kind), s->id, st.series_moves,
                                i18n::info(i18n::language()).code);
    if (of != e.positions_of) {
        e.positions_of = of;
        e.order_of.clear();
        e.left_out.clear();
        e.positions.clear();
        const auto colours = appearance::boardColours();
        const auto line    = lineOf(e.game.tree, e.game.line);
        switch (s->kind) {
            case Source::Kind::Shown:
                break;
            case Source::Kind::Collection:
                for (const auto& c : puzzles_->collections()) {
                    if (c.id != s->id) continue;
                    for (std::size_t i = 0; i < c.exercises.size() && i < MOST_POSITIONS; ++i)
                        e.positions.push_back(publish::sheetPosition(c.exercises[i], colours));
                }
                break;
            case Source::Kind::Mistakes:
                for (const auto* m : mistakes_->mistakeExercises()) {
                    if (e.positions.size() == MOST_POSITIONS) break;
                    e.positions.push_back(publish::sheetPosition(*m, colours));
                }
                break;
            case Source::Kind::Marked: {
                publish::PrintGame g;
                g.tree = e.game.tree;
                e.positions =
                    publish::gamePositions(e.game.tree.main, e.game.chess960, &e.game.start_notes,
                                           publish::diagramPlies(g, publish::DiagramsAt::MarkedComments), colours);
                break;
            }
            case Source::Kind::Every:
                e.positions =
                    publish::gamePositions(line, e.game.chess960, &e.game.start_notes,
                                           publish::everyMoves(line, e.game.chess960, st.series_moves), colours);
                break;
            case Source::Kind::Found:
                for (const auto& hit : *e.found) {
                    if (e.positions.size() == MOST_POSITIONS) break;
                    if (!e.snapshot || hit.id >= e.snapshot->games()) continue;
                    const auto r = study::readPgnGame(study::exportedPgn(*e.snapshot, hit.id, false));
                    if (!r.tree) continue;
                    auto one =
                        publish::gamePositions(r.tree->main, r.chess960, nullptr, {static_cast<int>(hit.ply)}, colours);
                    if (one.empty()) continue;
                    const auto ids = e.snapshot->rowIds(hit.id);
                    one[0].caption =
                        fmt::format("{} – {}", e.snapshot->shownName(ids.white), e.snapshot->shownName(ids.black));
                    e.positions.push_back(std::move(one[0]));
                }
                break;
        }
        // Numbered in their order, unless they are a game's moves.
        if (s->kind != Source::Kind::Marked && s->kind != Source::Kind::Every)
            for (std::size_t i = 0; i < e.positions.size(); ++i) e.positions[i].number = fmt::format("{:03}", i + 1);
    }
    const bool sheet  = st.format == static_cast<int>(ExportFormat::Sheet);
    std::string order = fmt::format("{}|{}|", sheet ? st.sheet_order : 0, e.shuffle);
    for (const auto i : e.left_out) order += fmt::format("{},", i);
    if (order == e.order_of && !e.order_of.empty()) return;
    e.order_of = order;
    e.chosen_positions.clear();
    for (std::size_t i = 0; i < e.positions.size(); ++i)
        if (!e.left_out.count(i)) e.chosen_positions.push_back(e.positions[i]);
    if (sheet)
        publish::orderPositions(e.chosen_positions, static_cast<publish::SheetOrder>(std::clamp(st.sheet_order, 0, 2)),
                                e.shuffle);
}

// ---------------------------------------------------------------------------------------------------------------------
// What is made of them

publish::SheetOptions App::sheetOptions(bool captions) {
    const auto& st = exportSettings();
    publish::SheetOptions o;
    o.title           = export_ ? std::string(export_->sheet_title.data()) : std::string();
    o.setup           = pageSetup(o.title);
    o.per_page        = st.sheet_per_page;
    o.solutions       = static_cast<publish::SolutionsAt>(std::clamp(st.sheet_solutions, 0, 2));
    o.name_line       = st.sheet_name_line;
    o.lines           = st.sheet_lines;
    o.levels          = st.sheet_levels;
    o.prompts         = st.sheet_prompts;
    o.solver_below    = st.sheet_solver_below;
    o.coordinates     = st.sheet_coordinates;
    o.black_and_white = st.sheet_grey;
    if (captions) {
        // A page of diagrams: the Diagram format's own settings, the subject for its title.
        o.captions        = true;
        o.title           = export_ ? export_->subject_text : std::string();
        o.setup           = pageSetup(o.title);
        o.per_page        = 6;
        o.coordinates     = st.coordinates;
        o.black_and_white = st.grey;
    }
    return o;
}

std::vector<publish::Page> App::exportPages() {
    if (exportSettings().format == static_cast<int>(ExportFormat::Sheet)) {
        readExportPositions();
        return publish::sheetPages(export_->chosen_positions, sheetOptions(false), exportLook());
    }
    if (export_->subject == ExportSheet::Subject::ScoreSheets) return scorePages();
    return publish::layOut(exportDocument());
}

std::string App::exportTitle() {
    if (exportSettings().format == static_cast<int>(ExportFormat::Sheet)) return export_->sheet_title.data();
    if (export_->subject == ExportSheet::Subject::ScoreSheets) return export_->subject_text;
    return exportDocument().title;
}

// The diagrams of a series: the pictures numbered in a new folder, in the background; nothing is written over.
void App::saveSeries(const fs::path& where) {
    if (!export_ || export_->job.valid()) return;
    auto& e  = *export_;
    auto& st = exportSettings();
    if (!folderWritable(where)) {
        e.problem      = ExportSheet::Problem::Folder;
        e.problem_path = where;
        return;
    }
    e.problem = ExportSheet::Problem::None;
    readExportPositions();
    if (e.chosen_positions.empty()) return;
    const auto u8 = where.u8string();
    st.folder     = std::string(u8.begin(), u8.end());
    keepExportSettings();
    fs::path folder = where / e.stem;
    std::error_code ec;
    for (int n = 2; fs::exists(folder, ec) && n < 1000; ++n) folder = where / fmt::format("{}-{}", e.stem, n);
    e.cancel = std::make_shared<std::atomic<bool>>(false);
    e.done   = std::make_shared<std::atomic<int>>(0);
    e.total  = std::make_shared<std::atomic<int>>(static_cast<int>(e.chosen_positions.size()));
    e.saving = folder;
    struct Look {
        bool svg, dense, coordinates, marks, last_move, side_dot, black_below, grey, captions;
    };
    const Look l{st.svg,      st.dense,       st.coordinates, st.diagram_marks,  st.last_move,
                 st.side_dot, st.black_below, st.grey,        st.series_captions};
    e.job = std::async(
        std::launch::async,
        [positions = e.chosen_positions, folder, stem = e.stem, l, pieces = exportPieces(),
         notice = exportLook().notice.line, cancel = e.cancel, done = e.done]() -> std::string {
            const auto unwritten = [](const fs::path& file) {
                const auto name = file.filename().u8string();
                return trf("“{}” could not be saved: the folder is full or read-only.",
                           std::string(name.begin(), name.end()));
            };
            std::error_code error;
            if (!fs::create_directories(folder, error)) return unwritten(folder);
            for (const auto& p : positions) {
                if (*cancel) return trf("Cancelled: {} pictures are in the folder.", done->load());
                auto spec            = p.spec;
                spec.coordinates     = l.coordinates;
                spec.side_dot        = l.side_dot;
                spec.black_and_white = l.grey;
                spec.flipped         = l.black_below && spec.side == chess::Color::BLACK;
                spec.caption         = l.captions ? p.caption : std::string();
                if (l.captions && spec.caption.empty())
                    spec.caption = spec.side == chess::Color::WHITE ? TR("White to play") : TR("Black to play");
                if (!l.marks) {
                    spec.arrows.clear();
                    spec.squares.clear();
                }
                if (!l.last_move) spec.last_move.reset();
                const auto file = folder / fmt::format("{}-{}{}", stem, p.number, l.svg ? ".svg" : ".png");
                const auto bytes =
                    l.svg ? publish::diagramSvg(spec, *pieces, false, 480)
                          : publish::pngBytes(publish::diagramImage(spec, *pieces, l.dense ? 960 : 480), notice);
                std::ofstream out(file, std::ios::binary | std::ios::trunc);
                out << bytes;
                out.close();
                if (!out) return unwritten(file);
                ++*done;
            }
            return {};
        });
}

void App::saveSeriesPage() {
    if (!export_) return;
    const auto& st = exportSettings();
    std::error_code ec;
    fs::path folder = st.folder.empty() ? fs::path() : fs::path(st.folder);
    if (folder.empty() || !fs::is_directory(folder, ec)) folder = storage_.root();
    const auto suggested = (folder / (export_->stem + ".pdf")).u8string();
    dialogs_.saveFile(
        [this](const std::string& path) {
            if (!export_) return;
            fs::path file = path;
            if (file.extension().empty()) file += ".pdf";
            writeSeriesPage(file);
        },
        {{"PDF", "pdf"}}, std::string(suggested.begin(), suggested.end()));
}

void App::writeSeriesPage(const fs::path& file) {
    auto& e = *export_;
    readExportPositions();
    const auto look = exportLook();
    const auto o    = sheetOptions(true);
    const auto pdf  = publish::pdfBytes(publish::sheetPages(e.chosen_positions, o, look), look.pieces.get(),
                                        {o.title, look.lang, "", look.notice.license});
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << pdf;
    out.close();
    if (!out) {
        e.problem      = ExportSheet::Problem::Folder;
        e.problem_path = file.parent_path();
        return;
    }
    e.problem       = ExportSheet::Problem::None;
    e.saved         = file;
    const auto name = file.filename().u8string();
    e.said          = trf("Saved: {}", std::string(name.begin(), name.end()));
}

// ---------------------------------------------------------------------------------------------------------------------
// The sheet of a collection, of the user's mistakes

void App::openWorksheet(const std::string& collection) {
    using Source = ExportSheet::PositionSource;
    ExportSheet e;
    e.subject = ExportSheet::Subject::Exercises;
    findPositionSources(e);
    std::string name = TR("Your mistakes");
    for (std::size_t i = 0; i < e.sources.size(); ++i) {
        const auto& s = e.sources[i];
        if (collection.empty() ? s.kind == Source::Kind::Mistakes
                               : s.kind == Source::Kind::Collection && s.id == collection)
            e.sheet_source = e.diagram_source = i;
    }
    if (!collection.empty())
        for (const auto& c : puzzles_->collections())
            if (c.id == collection) name = c.name;
    if (e.sources.empty()) return;
    e.subject_text = name;
    e.stem         = publish::fileStem(name);
    if (e.stem.empty()) e.stem = "exercises";
    e.formats = {ExportFormat::Sheet, ExportFormat::Diagram};
    showExport(std::move(e), static_cast<int>(ExportFormat::Sheet));
}

// ---------------------------------------------------------------------------------------------------------------------
// On the sheet

void App::drawPositionSources() {
    using Source     = ExportSheet::PositionSource;
    auto& e          = *export_;
    auto& st         = exportSettings();
    const bool sheet = st.format == static_cast<int>(ExportFormat::Sheet);
    auto& at         = sheet ? e.sheet_source : e.diagram_source;
    const auto text  = [&](const Source& s) {
        return s.count > 1 || s.kind == Source::Kind::Collection
                   ? fmt::format("{} · {}", s.label, ui::exactCount(s.count))
                   : s.label;
    };
    ImGui::TextUnformatted(TR("The positions"));
    ImGui::SetNextItemWidth(px(360));
    if (ImGui::BeginCombo("##position_source", at < e.sources.size() ? text(e.sources[at]).c_str() : "")) {
        for (std::size_t i = 0; i < e.sources.size(); ++i) {
            // An exercise asks for a position where something is to be found: not the one shown.
            if (sheet && e.sources[i].kind == Source::Kind::Shown) continue;
            const ui::Id id(static_cast<int>(i));
            if (ImGui::Selectable(text(e.sources[i]).c_str(), i == at)) at = i;
            if (i == at) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    const auto* s = positionSource();
    if (!s || s->kind == Source::Kind::Shown) return;
    if (s->kind == Source::Kind::Every) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Every"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(90));
        if (ImGui::InputInt("##series_moves", &st.series_moves)) {
            st.series_moves = std::clamp(st.series_moves, 1, 50);
            keepExportSettings();
        }
        ImGui::SameLine();
        ImGui::TextUnformatted(TR("moves, and the last position"));
    }
    readExportPositions();
    // Which of them: all, or those ticked in place of the preview.
    const auto kept = e.chosen_positions.size();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", trn("{} position", "{} positions", kept, ui::exactCount(kept)).c_str());
    if (!sheet) return;
    ImGui::SameLine();
    if (ImGui::SmallButton(e.choosing ? TR("Back to the preview") : TR("Choose…"))) e.choosing = !e.choosing;
}

void App::drawSheetOptions() {
    auto& e         = *export_;
    auto& st        = exportSettings();
    const auto keep = [&](bool changed) {
        if (changed) keepExportSettings();
    };
    // A choice among a few, as chips.
    const auto choice = [&](const char* id, int& value, const std::vector<std::pair<std::string, int>>& of) {
        const ui::Id scope(id);
        bool first = true;
        for (const auto& [label, v] : of) {
            if (!first) ui::sameLineOrWrap(label.c_str());
            first = false;
            if (ui::chip(label.c_str(), value == v, label.c_str()) && value != v) {
                value = v;
                keepExportSettings();
            }
        }
    };
    drawPositionSources();
    if (!export_ || e.sources.empty()) return;
    const auto missing =
        static_cast<std::size_t>(std::count_if(e.chosen_positions.begin(), e.chosen_positions.end(),
                                               [](const publish::SheetPosition& p) { return p.solution.empty(); }));
    if (missing > 0) {
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(360));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           trn("{} position has no solution: “no solution” is written at the end.",
                               "{} positions have no solution: “no solution” is written at the end.", missing, missing)
                               .c_str());
        ImGui::PopTextWrapPos();
        if (ImGui::SmallButton(TR("Leave them out")))
            for (std::size_t i = 0; i < e.positions.size(); ++i)
                if (e.positions[i].solution.empty()) e.left_out.insert(i);
    }
    ImGui::TextUnformatted(TR("In this order"));
    choice("sheet_order", st.sheet_order, {{TR("as they are"), 0}, {TR("the easiest first"), 1}, {TR("shuffled"), 2}});
    if (st.sheet_order == 1 && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("By the number of moves to find"));
    if (st.sheet_order == 2) {
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Shuffle again"))) ++e.shuffle;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("Another sheet of the same positions: two groups, two orders"));
    }
    ImGui::TextUnformatted(TR("Title"));
    ImGui::SetNextItemWidth(px(360));
    ImGui::InputText("##sheet_title", e.sheet_title.data(), e.sheet_title.size());
    keep(ImGui::Checkbox(TR("A line for the name and the date"), &st.sheet_name_line));
    ImGui::TextUnformatted(TR("Positions a page"));
    choice("sheet_per_page", st.sheet_per_page, {{"4", 4}, {"6", 6}, {"9", 9}, {"12", 12}});
    ImGui::TextUnformatted(TR("The solutions"));
    choice("sheet_solutions", st.sheet_solutions,
           {{TR("at the end"), 0}, {TR("as QR codes"), 1}, {TR("not given"), 2}});
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(360));
    ImGui::TextDisabled("%s", st.sheet_solutions == 0
                                  ? TR("On a page of their own, the last: to keep or to give later.")
                              : st.sheet_solutions == 1 ? TR("A code beside each position holds the solution itself: a "
                                                             "phone shows it without the Internet.")
                                                        : TR("The exercises alone."));
    ImGui::PopTextWrapPos();
    ImGui::TextUnformatted(TR("Under and over each diagram"));
    keep(ImGui::Checkbox(TR("Two lines to answer on"), &st.sheet_lines));
    keep(ImGui::Checkbox(TR("The level, by the moves to find"), &st.sheet_levels));
    keep(ImGui::Checkbox(TR("What to find (“Mate in 2”)"), &st.sheet_prompts));
    keep(ImGui::Checkbox(TR("The board from the side that plays"), &st.sheet_solver_below));
    keep(ImGui::Checkbox(TR("The coordinates"), &st.sheet_coordinates));
    keep(ImGui::Checkbox(TR("Black and white, for a photocopier"), &st.sheet_grey));
    drawPageStyle();
    ImGui::Dummy(ImVec2(0, px(4)));
    const ui::Disabled none(e.chosen_positions.empty());
    if (ui::primaryButton(TR("Open to print"), true, 0, ui::PrimaryHover::Translucent)) exportPrint();
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Enter · Ctrl+P"));
    ImGui::SameLine();
    if (ImGui::Button(TR("Save the PDF…"))) exportSave();
}

// The positions as small boards, each kept or left out by a click or Space.
void App::drawPositionChoice(float width) {
    auto& e = *export_;
    if (ImGui::SmallButton(TR("Keep all"))) e.left_out.clear();
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Leave all out")))
        for (std::size_t i = 0; i < e.positions.size(); ++i) e.left_out.insert(i);
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("A click or Space keeps a position or leaves it out."));
    const float side   = px(112);
    const float cell   = side + px(12);
    const int columns  = std::max(1, static_cast<int>(width / cell));
    const float row_h  = side + ImGui::GetTextLineHeightWithSpacing() + px(12);
    const float height = std::max(px(240), ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing());
    if (ImGui::BeginChild("##positions", ImVec2(width, height), ImGuiChildFlags_Borders)) {
        ImGuiListClipper clipper;
        clipper.Begin((static_cast<int>(e.positions.size()) + columns - 1) / columns, row_h);
        while (clipper.Step())
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const ImVec2 start = ImGui::GetCursorScreenPos();
                for (int c = 0; c < columns; ++c) {
                    const auto i = static_cast<std::size_t>(row * columns + c);
                    if (i >= e.positions.size()) break;
                    const auto& p   = e.positions[i];
                    const bool kept = !e.left_out.count(i);
                    const ui::Id id(static_cast<int>(i));
                    const ImVec2 o(start.x + static_cast<float>(c) * cell, start.y);
                    ImGui::SetCursorScreenPos(o);
                    if (ImGui::InvisibleButton("##position", ImVec2(side, row_h - px(8)))) {
                        if (kept)
                            e.left_out.insert(i);
                        else
                            e.left_out.erase(i);
                    }
                    const bool hot = ImGui::IsItemHovered() || ImGui::IsItemFocused();
                    if (ImGui::IsItemHovered() && !p.solution.empty()) ImGui::SetTooltip("%s", p.solution.c_str());
                    ImGui::SetCursorScreenPos(o);
                    drawBoard(atlas_, p.spec.pieces, side, decorOf(p.spec, p.spec.side == chess::Color::BLACK),
                              p.spec.check);
                    auto* dl = ImGui::GetWindowDrawList();
                    if (!kept)
                        dl->AddRectFilled(o, ImVec2(o.x + side, o.y + side),
                                          (ImGui::GetColorU32(ImGuiCol_WindowBg) & 0x00ffffff) | 0xc0000000);
                    if (hot) dl->AddRect(o, ImVec2(o.x + side, o.y + side), ui::ACCENT, 0, 0, 2.0f);
                    dl->AddText(
                        ImVec2(o.x, o.y + side + px(2)),
                        ImGui::GetColorU32(kept ? ImGuiCol_Text : ImGuiCol_TextDisabled),
                        (std::string(kept ? "" : "× ") + (p.caption.empty() ? std::to_string(i + 1) : p.caption))
                            .c_str());
                }
                ImGui::SetCursorScreenPos(start);
                ImGui::Dummy(ImVec2(0, row_h));
            }
    }
    ImGui::EndChild();
}

// The first pictures of a series, as they will be written.
void App::drawSeriesPreview(float width) {
    auto& e        = *export_;
    const auto& st = exportSettings();
    readExportPositions();
    ImGui::TextDisabled("%s", trn("Preview · {} picture", "Preview · {} pictures", e.chosen_positions.size(),
                                  ui::exactCount(e.chosen_positions.size()))
                                  .c_str());
    const int columns  = 3;
    const float gap    = px(14);
    const float side   = std::floor((width - gap * (columns - 1)) / columns);
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const float row_h  = side + ImGui::GetTextLineHeightWithSpacing() * 2 + px(8);
    const auto shown   = std::min<std::size_t>(e.chosen_positions.size(), 6);
    for (std::size_t i = 0; i < shown; ++i) {
        const auto& p = e.chosen_positions[i];
        const ImVec2 o(start.x + static_cast<float>(i % columns) * (side + gap),
                       start.y + static_cast<float>(i / columns) * row_h);
        ImGui::SetCursorScreenPos(o);
        auto spec = p.spec;
        if (!st.diagram_marks) {
            spec.arrows.clear();
            spec.squares.clear();
        }
        if (!st.last_move) spec.last_move.reset();
        auto decor        = decorOf(spec, st.black_below && spec.side == chess::Color::BLACK);
        decor.coordinates = st.coordinates;
        drawBoard(atlas_, spec.pieces, side, decor, spec.check);
        auto* dl         = ImGui::GetWindowDrawList();
        const auto muted = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        dl->AddText(ImVec2(o.x, o.y + side + px(2)), ImGui::GetColorU32(ImGuiCol_Text),
                    fitted(p.caption, side).c_str());
        const auto file = fmt::format("…-{}{}", p.number, st.svg ? ".svg" : ".png");
        dl->AddText(ImVec2(o.x, o.y + side + px(2) + ImGui::GetTextLineHeightWithSpacing()), muted,
                    fitted(file, side).c_str());
    }
    ImGui::SetCursorScreenPos(start);
    ImGui::Dummy(ImVec2(width, row_h * static_cast<float>((shown + columns - 1) / columns)));
    if (e.chosen_positions.size() > shown)
        ImGui::TextDisabled("%s", trn("and {} more", "and {} more", e.chosen_positions.size() - shown,
                                      ui::exactCount(e.chosen_positions.size() - shown))
                                      .c_str());
}

}  // namespace fcg
