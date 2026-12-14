// The report on a database or on the list's filter (#165, mockup M18, board 3): a page in the list's place, its games
// by year, its results, ratings and lengths, the openings, players and events with the most games; an opening clicked
// filters the list, a player or an event opens its tab. Exported as a PDF or an HTML page by the Export sheet.

#include <algorithm>
#include <cmath>
#include <string>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/background.hpp>
#include <study/opening_names.hpp>

#include "app.hpp"
#include "dossier.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "publish_doc.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

int percent(uint64_t part, uint64_t whole) {
    return whole ? static_cast<int>(std::lround(100.0 * static_cast<double>(part) / static_cast<double>(whole))) : 0;
}

// "B90 Sicilian Defense: Najdorf Variation": the ECO code with its opening's most general name.
std::string openingText(const std::string& eco) {
    const auto& names = dossierOpenings();
    if (const auto i = names.shortest(eco)) return eco + " " + names[*i].name;
    return eco;
}

std::string resultsText(const study::GameReport& r) {
    const auto decided = r.white + r.draws + r.black;
    return trf("White {} % · draws {} % · Black {} %", percent(r.white, decided), percent(r.draws, decided),
               percent(r.black, decided));
}

std::string ratingsText(const study::GameReport& r) {
    if (r.ratings == 0) return TR("No rating known.");
    return trf("Average Elo {} · from {} to {}",
               ui::exactCount(static_cast<uint64_t>(std::lround(r.rating_sum / static_cast<double>(r.ratings)))),
               ui::exactCount(static_cast<uint64_t>(r.rating_min)),
               ui::exactCount(static_cast<uint64_t>(r.rating_max)));
}

std::string lengthText(const study::GameReport& r) {
    if (r.with_moves == 0) return TR("No game with moves.");
    const auto moves =
        static_cast<int>(std::lround(static_cast<double>(r.plies) / static_cast<double>(r.with_moves) / 2));
    return trn("Average length: {} move", "Average length: {} moves", moves, moves);
}

std::string titleOf(const std::string& name, const std::string& filter) {
    return filter.empty() ? trf("Report on “{}”", name) : trf("Report on “{}”, filtered by “{}”", name, filter);
}

// The years as bars: each year a column, its height its share of the busiest year's games.
void drawYears(const study::GameReport& r) {
    if (r.years.empty()) {
        ImGui::TextDisabled("%s", TR("No game with a year."));
        return;
    }
    // A long span: from the first year with games to the last, the empty years shown empty.
    const int first = r.years.front().first, last = r.years.back().first;
    const int span = last - first + 1;
    uint64_t most  = 1;
    for (const auto& [y, n] : r.years) most = std::max(most, n);
    const float width  = std::min(ImGui::GetContentRegionAvail().x, px(760));
    const float height = px(90);
    const float step   = std::min(px(28), width / static_cast<float>(std::max(span, 1)));
    const auto origin  = ImGui::GetCursorScreenPos();
    auto* draw         = ImGui::GetWindowDrawList();
    std::size_t k      = 0;
    int hovered        = -1;
    for (int y = first; y <= last; ++y) {
        uint64_t n = 0;
        while (k < r.years.size() && r.years[k].first < y) ++k;
        if (k < r.years.size() && r.years[k].first == y) n = r.years[k].second;
        const float h  = height * static_cast<float>(n) / static_cast<float>(most);
        const float x0 = origin.x + step * static_cast<float>(y - first);
        const ImVec2 a(x0 + std::max(step * 0.12f, 0.5f), origin.y + height - h);
        const ImVec2 b(x0 + std::max(step * 0.88f, 1.0f), origin.y + height);
        draw->AddRectFilled(a, b, ui::ACCENT);
        if (ImGui::IsMouseHoveringRect(ImVec2(x0, origin.y), ImVec2(x0 + step, origin.y + height))) {
            hovered = y;
            ImGui::SetTooltip("%s", trn("{}: {} game", "{}: {} games",
                                        static_cast<int>(std::min<uint64_t>(n, 1000000000)), y, ui::exactCount(n))
                                        .c_str());
        }
    }
    (void)hovered;
    const float used = step * static_cast<float>(std::max(span, 1));
    ImGui::Dummy(ImVec2(used, height));
    ImGui::TextDisabled("%d", first);
    if (last != first) {
        const auto text = std::to_string(last);
        ImGui::SameLine(
            std::max(ImGui::GetCursorPosX() + px(8), used - ImGui::CalcTextSize(text.c_str()).x + step * 0.5f));
        ImGui::TextDisabled("%s", text.c_str());
    }
    if (r.undated)
        ImGui::TextDisabled("%s",
                            trn("and {} game with no year", "and {} games with no year",
                                static_cast<int>(std::min<uint64_t>(r.undated, 1000000000)), ui::exactCount(r.undated))
                                .c_str());
}

}  // namespace

void App::openListReport(bool filter) {
    auto& s = shelf();
    if (db_selected_ < 0 || db_selected_ >= static_cast<int>(s.entries().size())) return;
    const auto index = static_cast<std::size_t>(db_selected_);
    std::shared_ptr<const study::Snapshot> snap;
    std::vector<study::GameId> ids;
    ListReport rep;
    rep.folder    = s.entries()[index].folder;
    rep.name      = s.entries()[index].name;
    rep.from_list = db_list_;
    // The list's filter: the games it shows, when the list is open and filtered.
    if (filter && db_list_ && db_view_ && db_view_->snapshot && db_filter_[0] != 0) {
        snap       = db_view_->snapshot;
        ids        = db_view_->ids;
        rep.filter = db_filter_.data();
    } else {
        const auto db = s.open(index);
        if (!db) return;
        snap = db->snapshot();
    }
    rep.snapshot = snap;
    rep.ids      = std::make_shared<const std::vector<study::GameId>>(ids);
    db_report_   = std::move(rep);
    db_report_job_.start([snap, ids = std::move(ids)](TaskState<study::JobProgress>& job) {
        study::enterBackground();
        return study::reportOn(*snap, ids, job, job.cancel);
    });
    page_ = Page::Databases;
}

void App::drawListReport() {
    if (!db_report_) return;
    auto& rep = *db_report_;
    if (db_report_job_.ready()) rep.report = db_report_job_.take();
    const auto close = [&] {
        db_report_job_.cancel();
        db_list_ = rep.from_list;
        db_report_.reset();
    };
    if (ImGui::SmallButton(fmt::format("‹ {}", rep.from_list ? TR("The list") : TR("Databases")).c_str()) ||
        (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape))) {
        close();
        return;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Esc"));
    ui::pageTitle(titleOf(rep.name, rep.filter).c_str());
    if (!rep.report) {
        const auto& job  = db_report_job_.state();
        const auto total = std::max<uint64_t>(job.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(job.done.load()) / static_cast<float>(total), ImVec2(px(320), 0));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel"))) close();
        return;
    }
    const auto& r = *rep.report;
    ImGui::TextDisabled("%s", (trn("{} game", "{} games", static_cast<int>(std::min<uint64_t>(r.games, 1000000000)),
                                   ui::exactCount(r.games)) +
                               (r.cancelled ? std::string(TR(" · stopped before the end")) : std::string()))
                                  .c_str());
    ImGui::SameLine(0, px(24));
    if (ImGui::SmallButton(TR("Export as PDF…"))) openListReportExport(false);
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("HTML page…"))) openListReportExport(true);
    ImGui::Dummy(ImVec2(0, px(6)));

    ImGui::BeginChild("##report_body", ImVec2(0, 0));
    if (!ImGui::BeginTable("##report_grid", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_PadOuterX)) {
        ImGui::EndChild();
        return;
    }
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    const float half = ImGui::GetContentRegionAvail().x;
    ui::beginCard("report_years");
    ImGui::TextUnformatted(TR("Games by year"));
    drawYears(r);
    ui::endCard();
    ImGui::TableNextColumn();
    ui::beginCard("report_results");
    ImGui::TextUnformatted(TR("Results"));
    ImGui::TextUnformatted(resultsText(r).c_str());
    {
        const auto decided = std::max<uint64_t>(r.white + r.draws + r.black, 1);
        const float w      = std::min(half, px(360));
        const auto at      = ImGui::GetCursorScreenPos();
        auto* draw         = ImGui::GetWindowDrawList();
        const float a      = w * static_cast<float>(r.white) / static_cast<float>(decided);
        const float b      = w * static_cast<float>(r.draws) / static_cast<float>(decided);
        draw->AddRectFilled(at, ImVec2(at.x + a, at.y + px(8)), IM_COL32(236, 238, 241, 255));
        draw->AddRectFilled(ImVec2(at.x + a, at.y), ImVec2(at.x + a + b, at.y + px(8)), IM_COL32(160, 168, 178, 255));
        draw->AddRectFilled(ImVec2(at.x + a + b, at.y), ImVec2(at.x + w, at.y + px(8)), IM_COL32(52, 58, 66, 255));
        draw->AddRect(at, ImVec2(at.x + w, at.y + px(8)), IM_COL32(160, 168, 178, 255));
        ImGui::Dummy(ImVec2(w, px(10)));
    }
    ImGui::TextUnformatted(ratingsText(r).c_str());
    ImGui::TextUnformatted(lengthText(r).c_str());
    ui::endCard();

    // The openings: a click filters the list by its ECO code.
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ui::beginCard("report_openings");
    ImGui::TextUnformatted(TR("The openings played most"));
    if (r.openings.empty()) ImGui::TextDisabled("%s", TR("No ECO code in these games."));
    for (const auto& o : r.openings) {
        ImGui::PushID(o.name.c_str());
        if (ImGui::Selectable(fmt::format("{} · {}", openingText(o.name), ui::exactCount(o.games)).c_str())) {
            db_filter_.fill(0);
            std::copy_n(o.name.begin(), std::min(o.name.size(), db_filter_.size() - 1), db_filter_.begin());
            db_report_job_.cancel();
            db_report_.reset();
            db_list_ = true;
            db_row_  = 0;
            ImGui::PopID();
            ui::endCard();
            ImGui::EndTable();
            ImGui::EndChild();
            return;
        }
        ImGui::PopID();
    }
    ImGui::TextDisabled("%s", TR("a click filters the list"));
    ui::endCard();

    // The players and the events: a click opens their tab.
    ImGui::TableNextColumn();
    ui::beginCard("report_names");
    ImGui::TextUnformatted(TR("Players and events"));
    if (ImGui::BeginTable("##report_names", 2, ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        for (const auto& p : r.players) {
            ImGui::PushID(("p" + p.name).c_str());
            if (ImGui::Selectable(trn("{} · {} game", "{} · {} games",
                                      static_cast<int>(std::min<uint64_t>(p.games, 1000000000)), p.name,
                                      ui::exactCount(p.games))
                                      .c_str())) {
                db_report_job_.cancel();
                db_report_.reset();
                db_list_        = true;
                db_names_tab_   = 2;
                db_tournaments_ = false;
                ImGui::PopID();
                ImGui::EndTable();
                ui::endCard();
                ImGui::EndTable();
                ImGui::EndChild();
                return;
            }
            ImGui::PopID();
        }
        ImGui::TableNextColumn();
        for (const auto& e : r.events) {
            ImGui::PushID(("e" + e.name).c_str());
            if (ImGui::Selectable(fmt::format("{} · {}", e.name, ui::exactCount(e.games)).c_str())) {
                db_report_job_.cancel();
                db_report_.reset();
                db_list_        = true;
                db_names_tab_   = 0;
                db_tournaments_ = true;
                ImGui::PopID();
                ImGui::EndTable();
                ui::endCard();
                ImGui::EndTable();
                ImGui::EndChild();
                return;
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::TextDisabled("%s", TR("a click opens the Players or Tournaments tab"));
    ui::endCard();
    ImGui::EndTable();
    // The quality of the moves of its most present players (#175).
    if (db_report_) drawReportQuality();
    ImGui::EndChild();
}

void App::openListReportExport(bool html) {
    if (!db_report_ || !db_report_->report) return;
    const auto& rep = *db_report_;
    const auto& r   = *rep.report;
    const auto look = exportLook();
    publish::Document d;
    d.title   = titleOf(rep.name, rep.filter);
    d.header  = d.title;
    d.letter  = exportSettings().paper < 0 ? publish::systemLetter() : exportSettings().paper == 1;
    d.pieces  = look.pieces;
    d.colours = look.colours;
    d.lang    = look.lang;
    d.blocks.push_back(publish::title(d.title));
    d.blocks.push_back(publish::subtitle(trn(
        "{} game", "{} games", static_cast<int>(std::min<uint64_t>(r.games, 1000000000)), ui::exactCount(r.games))));
    {
        auto h           = publish::heading(TR("Games by year"));
        h.keep_with_next = true;
        d.blocks.push_back(std::move(h));
        publish::Block bars;
        bars.kind     = publish::Block::Kind::Bars;
        uint64_t most = 1;
        for (const auto& [y, n] : r.years) most = std::max(most, n);
        for (const auto& [y, n] : r.years)
            bars.bars.push_back(
                {std::to_string(y), ui::exactCount(n), static_cast<float>(n) / static_cast<float>(most)});
        if (bars.bars.empty())
            d.blocks.push_back(publish::note(TR("No game with a year.")));
        else
            d.blocks.push_back(std::move(bars));
    }
    d.blocks.push_back(publish::heading(TR("Results")));
    d.blocks.push_back(publish::paragraph(resultsText(r)));
    d.blocks.push_back(publish::paragraph(ratingsText(r)));
    d.blocks.push_back(publish::paragraph(lengthText(r)));
    const auto table = [&](const char* head, const char* first, const std::vector<study::GameReport::Count>& counts,
                           bool openings) {
        if (counts.empty()) return;
        auto h           = publish::heading(head);
        h.keep_with_next = true;
        d.blocks.push_back(std::move(h));
        publish::Block b;
        b.kind        = publish::Block::Kind::Table;
        b.table.head  = {first, TR("Games")};
        b.table.align = {0, 1};
        for (const auto& c : counts)
            b.table.rows.push_back(
                {publish::Cell(openings ? openingText(c.name) : c.name), publish::Cell(ui::exactCount(c.games))});
        d.blocks.push_back(std::move(b));
    };
    table(TR("The openings played most"), TR("Opening"), r.openings, true);
    table(TR("Players"), TR("Player"), r.players, false);
    table(TR("Events"), TR("Event"), r.events, false);

    ExportSheet e;
    e.subject      = ExportSheet::Subject::Report;
    e.subject_text = d.title;
    e.stem         = publish::fileStem(trf("report {}", rep.name));
    if (e.stem.empty()) e.stem = "report";
    e.document = std::move(d);
    e.formats  = {ExportFormat::Html, ExportFormat::Pdf};
    showExport(std::move(e), static_cast<int>(html ? ExportFormat::Html : ExportFormat::Pdf));
}

}  // namespace fcg
