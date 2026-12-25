// The Export sheet's tables (#221, mockup M34, board 5): a repertoire printed as tables of theory, and an event's score
// sheets, blank, with a round's names or filled with the moves played. The rest of the sheet is view_export.cpp's, the
// pages publish_tables.hpp's.

#include <algorithm>
#include <set>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/crosstable.hpp>
#include <study/pgn_export.hpp>
#include <study/pgn_reader.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "publish_tables.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

}  // namespace

// An event's games: what its score sheets are made of; without snapshot, blank ones only.
struct App::ScoreSource {
    std::string title;
    std::shared_ptr<const study::Snapshot> snapshot;
    std::vector<study::CrossPlayer> players;
    std::vector<study::CrossGame> games;
    std::set<int> rounds;
    int round = 0;  // 0: every round's
};

void App::drawTheoryOptions() {
    auto& e  = *export_;
    auto& st = exportSettings();
    auto& r  = repertoires();
    if (e.repertoire < 0 || static_cast<std::size_t>(e.repertoire) >= r.entries().size()) return;
    const bool several = publish::theoryLines(r.entries()[static_cast<std::size_t>(e.repertoire)].lines) > 1;
    ImGui::TextUnformatted(TR("The repertoire"));
    if (ui::chip(TR("in lines"), !st.theory_table || !several, "theory_lines") && st.theory_table) {
        st.theory_table = false;
        keepExportSettings();
    }
    ImGui::SameLine();
    {
        const ui::Disabled off(!several);
        if (ui::chip(TR("as a table"), st.theory_table && several, "theory_table") && !st.theory_table) {
            st.theory_table = true;
            keepExportSettings();
        }
    }
    if (!several) {
        ImGui::TextDisabled("%s", TR("A table needs two lines at least."));
        return;
    }
    if (!st.theory_table) return;
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(360));
    ImGui::TextDisabled("%s", TR("A row a line, a column a move; a move already given above is not said again. A large "
                                 "repertoire gets a table for each branch, on a page of its own."));
    ImGui::PopTextWrapPos();
    if (ImGui::Checkbox(TR("A single table for everything"), &st.theory_one)) keepExportSettings();
    if (ImGui::Checkbox(TR("Your notes in the last column"), &st.theory_notes)) keepExportSettings();
}

void App::openScoreSheets(bool event) {
    ExportSheet e;
    e.subject = ExportSheet::Subject::ScoreSheets;
    e.score   = std::make_shared<ScoreSource>();
    if (event && crosstable_ && crosstable_->input) {
        auto& s    = *e.score;
        s.title    = crosstable_->title;
        s.snapshot = crosstable_->snapshot;
        s.players  = crosstable_->input->players;
        s.games    = crosstable_->input->games;
        for (const auto& g : s.games)
            if (g.round.round > 0) s.rounds.insert(g.round.round);
        if (!s.rounds.empty()) s.round = *s.rounds.rbegin();
    }
    e.subject_text =
        e.score->title.empty() ? std::string(TR("blank score sheets")) : trf("the score sheets of {}", e.score->title);
    e.stem = publish::fileStem(e.score->title.empty() ? std::string("score sheets") : e.score->title + " score sheets");
    if (e.stem.empty()) e.stem = "score-sheets";
    e.formats = {ExportFormat::Pdf};
    showExport(std::move(e), static_cast<int>(ExportFormat::Pdf));
}

std::vector<publish::Page> App::scorePages() {
    const auto& st = exportSettings();
    const auto& s  = *export_->score;
    publish::ScoreSheetOptions o;
    o.setup  = pageSetup(s.title);
    o.moves  = st.score_moves;
    o.two_up = st.score_two_up;
    o.times  = st.score_times;
    std::vector<publish::ScoreSheet> sheets;
    const int kind = s.games.empty() ? 0 : st.score_kind;
    if (kind == 0) {
        publish::ScoreSheet blank;
        blank.event = s.title;
        sheets.assign(static_cast<std::size_t>(std::clamp(st.score_count, 1, 400)), blank);
        return publish::scoreSheetPages(sheets, o);
    }
    const auto name = [&](uint32_t player) {
        if (player >= s.players.size()) return std::string();
        const auto& p = s.players[player];
        return p.elo > 0 ? fmt::format("{} ({})", p.name, p.elo) : p.name;
    };
    for (const auto& g : s.games) {
        if (s.round > 0 && g.round.round != s.round) continue;
        if (g.white == study::NO_PLAYER || g.black == study::NO_PLAYER) continue;  // a bye
        if (sheets.size() == 600) break;
        publish::ScoreSheet sheet;
        sheet.event = s.title;
        if (g.round.round > 0) sheet.round = trf("round {}", g.round.round);
        if (const int board = g.board > 0 ? g.board : g.round.board; board > 0)
            sheet.round += (sheet.round.empty() ? "" : ", ") + trf("board {}", board);
        if (g.date) sheet.date = study::dateText(g.date);
        sheet.white = name(g.white);
        sheet.black = name(g.black);
        if (kind == 2) {
            sheet.result = g.result == '1' ? "1-0" : g.result == '0' ? "0-1" : g.result == '=' ? "½-½" : "";
            if (s.snapshot && g.source == 0 && g.ref < s.snapshot->games()) {
                const auto read = study::readPgnGame(study::exportedPgn(*s.snapshot, g.ref, false));
                if (read.tree)
                    for (const auto& m : read.tree->main.moves) sheet.moves.push_back(localSan(m.san));
            }
        }
        sheets.push_back(std::move(sheet));
    }
    return publish::scoreSheetPages(sheets, o);
}

void App::drawScoreOptions() {
    auto& e         = *export_;
    auto& s         = *e.score;
    auto& st        = exportSettings();
    const bool any  = !s.games.empty();
    const auto keep = [&](bool changed) {
        if (changed) keepExportSettings();
        return changed;
    };
    ImGui::TextUnformatted(TR("The sheets"));
    const std::pair<const char*, int> kinds[] = {
        {TR("blank"), 0}, {TR("with the round's names"), 1}, {TR("filled with the moves played"), 2}};
    for (const auto& [label, v] : kinds) {
        if (v > 0 && !any) break;
        if (v > 0) ui::sameLineOrWrap(label);
        if (ui::chip(label, (any ? st.score_kind : 0) == v, label)) {
            st.score_kind = v;
            keepExportSettings();
        }
    }
    const int kind = any ? st.score_kind : 0;
    if (kind == 0) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("How many:"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(110));
        if (keep(ImGui::InputInt("##score_count", &st.score_count)))
            st.score_count = std::clamp(st.score_count, 1, 400);
    } else if (!s.rounds.empty()) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(TR("Round:"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(140));
        const auto text = [](int r) { return r == 0 ? std::string(TR("every round")) : std::to_string(r); };
        if (ImGui::BeginCombo("##score_round", text(s.round).c_str())) {
            if (ImGui::Selectable(text(0).c_str(), s.round == 0)) s.round = 0;
            for (const int r : s.rounds)
                if (ImGui::Selectable(text(r).c_str(), s.round == r)) s.round = r;
            ImGui::EndCombo();
        }
        const auto n = static_cast<std::size_t>(std::count_if(s.games.begin(), s.games.end(), [&](const auto& g) {
            return (s.round == 0 || g.round.round == s.round) && g.white != study::NO_PLAYER &&
                   g.black != study::NO_PLAYER;
        }));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", trn("{} game", "{} games", n, ui::exactCount(n)).c_str());
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(360));
        ImGui::TextDisabled("%s", TR("The pairings are those of the games in the database."));
        ImGui::PopTextWrapPos();
    } else {
        ImGui::TextDisabled("%s", TR("These games name no round: a sheet for each."));
    }
    const auto of = fmt::format("|round{}", s.round);
    if (e.text_of != of) {
        e.text_of = of;
        e.pages_of.clear();
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Moves a sheet:"));
    for (const int n : {40, 60, 80}) {
        ImGui::SameLine();
        if (ui::chip(std::to_string(n).c_str(), st.score_moves == n, fmt::format("moves{}", n).c_str())) {
            st.score_moves = n;
            keepExportSettings();
        }
    }
    keep(ImGui::Checkbox(TR("Two sheets on a page, to cut"), &st.score_two_up));
    keep(ImGui::Checkbox(TR("A column for the time"), &st.score_times));
}

}  // namespace fcg
