// Games like the one on the Board (#169, mockup M21, board 3): a likeness chosen in one click (the same endgame, the
// same attack, the same players in this opening, the same structure after the opening, a like evaluation curve),
// searched in the background in your databases, the games found listed with what they share, and opened as a list. In
// place of the Board's tabs; Alt+L and Ctrl+K.

#include <algorithm>

#include <imgui.h>

#include <fmt/include/fmt/format.h>
#include <study/query.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

constexpr int OPENING_PLIES     = 12;   // where the players' likeness takes the opening's position
constexpr int STRUCTURE_PLIES   = 30;   // where the structure's takes the pawns
constexpr std::size_t LISTED    = 200;  // the games listed
constexpr double FOLLOW_SECONDS = 0.4;  // a position shown that long is looked for

// The game's evaluations, White's: those of its moves.
std::vector<int> whiteEvals(const ReplayGame& game) {
    std::vector<int> evals;
    for (const auto& m : game.moves) {
        if (!m.score || m.score->type != fastchess::ScoreType::CP) continue;
        const int cp = static_cast<int>(m.score->value);
        evals.push_back(m.mover == chess::Color::WHITE ? cp : -cp);
    }
    return evals;
}

}  // namespace

App::AlikeAsk App::alikeAsk(int kind) const {
    const auto& b = board_;
    AlikeAsk ask;
    // The likeness's query, from the Board's game.
    const auto plies  = static_cast<int>(b.game.moves.size());
    const auto scanAt = [&](int ply) {
        study::ScanBoard scan;
        (void)scan.setFen(boardAt(b.game, b.chess960, std::clamp(ply, 0, plies)).getFen(), b.chess960);
        return scan;
    };
    switch (kind) {
        case 0:
            ask.query = study::endgameOf(scanAt(b.ply));
            break;
        case 1:
            if (const auto attack = study::attackOf(scanAt(b.ply)))
                ask.query = *attack;
            else
                ask.said =
                    TR("No attack here: the kings are not on opposite wings, or no pawn goes up against "
                       "the other king. Show a position of the attack on the board.");
            break;
        case 2: {
            // The opening's position (twelve plies in, or the game's end before), played by one of its players.
            for (const char* side : {"White", "Black"}) {
                const auto name = b.game.header(side);
                if (!name.empty() && name != "?") ask.players.push_back(study::foldText(name));
            }
            if (ask.players.empty())
                ask.said = TR("The game's players are not known: its headers name none.");
            else
                ask.query = study::PositionQuery{scanAt(std::min(OPENING_PLIES, plies)), {}};
            break;
        }
        case 3: {
            // The pawns after the opening: fifteen moves in, or the game's end before.
            study::StructureQuery q;
            const auto scan = scanAt(std::min(STRUCTURE_PLIES, plies));
            q.pawns    = {scan.pieces(study::WHITE_SIDE, study::PAWN), scan.pieces(study::BLACK_SIDE, study::PAWN)};
            q.distance = 1;
            q.plies    = 4;
            ask.query       = q;
            break;
        }
        default:
            if (const auto curve = study::curveOf(whiteEvals(b.game)))
                ask.query = study::CurveQuery{*curve, 60};
            else
                ask.said = TR("The game has too few evaluations: analyse it first (Analyse the game).");
            break;
    }
    return ask;
}

std::string App::alikeKey() const {
    const auto& b    = board_;
    const auto plies = static_cast<int>(b.game.moves.size());
    // The game its list leaves out, then what the likeness is taken from.
    std::string key = fmt::format("{}|", alike_kind_);
    if (board_origin_) key += fmt::format("{}|{}|", board_origin_->folder.string(), board_origin_->id);
    const auto position = [&](int ply) {
        return boardAt(b.game, b.chess960, std::clamp(ply, 0, plies)).getFen(false);  // without its move counters
    };
    switch (alike_kind_) {
        case 0:
        case 1:
            return key + position(b.ply);
        case 2:
            return key + position(OPENING_PLIES) + "|" + b.game.header("White") + "|" + b.game.header("Black");
        case 3:
            return key + position(STRUCTURE_PLIES);
        default:
            // Once the game has its evaluations, not again at each one an analysis sharpens.
            return key + (study::curveOf(whiteEvals(b.game)) ? "curve" : "none");
    }
}

void App::openAlike(int kind) {
    if (variantRefuses(VariantOff::Tree)) return;  // the databases' games are looked for as chess's (#215)
    alike_open_ = true;
    alike_kind_ = kind;
    alike_jobs_.clear();
    auto ask       = alikeAsk(kind);
    alike_said_    = std::move(ask.said);
    alike_players_ = std::move(ask.players);
    alike_of_ = alike_next_ = alikeKey();
    if (!ask.query) return;
    // Every database of yours, a search each.
    auto& s = shelf();
    for (std::size_t i = 0; i < s.entries().size(); ++i) {
        if (s.entries()[i].source) continue;
        const auto db = s.open(i);
        if (!db) continue;
        AlikeJob job;
        job.folder   = s.entries()[i].folder;
        job.name     = s.entries()[i].name;
        job.snapshot = db->snapshot();
        job.search   = std::make_unique<study::Search>(job.snapshot, *ask.query, 2);
        alike_jobs_.push_back(std::move(job));
    }
    if (alike_jobs_.empty()) alike_said_ = TR("No database of yours to look in: import games on the Databases page.");
}

// The likeness follows the Board, once it has stayed on a position a moment: going through a game quickly does not
// search the databases at each move.
void App::followAlike() {
    auto now = alikeKey();
    if (now != alike_next_) {
        alike_next_       = std::move(now);
        alike_next_since_ = ImGui::GetTime();
    }
    if (alike_next_ != alike_of_ && ImGui::GetTime() - alike_next_since_ >= FOLLOW_SECONDS) openAlike(alike_kind_);
}

// The hits that came since the last frame: the Board's own game left out; the players' games only for the players'
// likeness.
void App::readAlike(AlikeJob& job) {
    std::vector<study::SearchHit> more;
    job.search->hitsFrom(job.part, more);
    for (const auto& hit : more) {
        if (board_origin_ && board_origin_->folder == job.folder && board_origin_->id == hit.id) continue;
        if (alike_kind_ == 2) {
            const auto row    = job.snapshot->row(hit.id);
            const auto folded = study::foldText(row.white) + "\n" + study::foldText(row.black);
            if (std::none_of(alike_players_.begin(), alike_players_.end(),
                             [&](const std::string& p) { return folded.find(p) != std::string::npos; }))
                continue;
        }
        ++job.found;
        if (job.hits.size() < LISTED) job.hits.push_back(hit);
    }
}

std::string alikeSharedText(int kind, uint32_t ply, std::string_view player) {
    const auto move = (ply + 2) / 2;
    switch (kind) {
        case 0:
            return trf("the same men, the pawns near, at move {}", move);
        case 1:
            return trf("the kings on opposite wings, the pawns going up, at move {}", move);
        case 2:
            return player.empty() ? std::string(TR("this opening")) : trf("{}, in this opening", std::string(player));
        case 3:
            return trf("the pawns of this game after the opening, at move {}", move);
        default:
            return TR("a like evaluation curve");
    }
}

std::string App::alikeShared(const study::HeaderRow& row, uint32_t ply) const {
    if (alike_kind_ == 2)
        for (const auto& name : {row.white, row.black})
            for (const auto& p : alike_players_)
                if (study::foldText(name).find(p) != std::string::npos) return alikeSharedText(2, ply, name);
    return alikeSharedText(alike_kind_, ply);
}

void App::drawAlikePanel() {
    ui::TopicRegion topic(guide::topics::AlikeGames);
    ImGui::TextUnformatted(TR("Games like this one"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Escape: the tabs again"));
    if (keyboard::available() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        alike_open_ = false;
        alike_jobs_.clear();
        return;
    }
    const char* kinds[] = {TR("The same endgame"), TR("The same attack"), TR("The same players, this opening"),
                           TR("The same structure after the opening"), TR("A like evaluation curve")};
    for (int i = 0; i < 5; ++i) {
        if (i > 0) ui::sameLineOrWrap(ImGui::CalcTextSize(kinds[i]).x + ImGui::GetFrameHeight() + px(8));
        if (ImGui::RadioButton(kinds[i], alike_kind_ == i) && alike_kind_ != i) openAlike(i);
    }
    followAlike();
    if (!alike_said_.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::TextDisabled("%s", alike_said_.c_str());
        ImGui::PopTextWrapPos();
    }
    // The games found so far, the first ones listed.
    struct Row {
        const AlikeJob* job;
        study::SearchHit hit;
    };
    std::vector<Row> rows;
    uint64_t looked = 0, total = 0, found = 0;
    bool going = false;
    for (auto& job : alike_jobs_) {
        looked += job.search->searched();
        total += job.search->total();
        const bool done = job.search->done();
        readAlike(job);  // after done(): the last hits are read then
        going = going || !done;
        found += job.found;
        for (const auto& hit : job.hits)
            if (rows.size() < LISTED) rows.push_back({&job, hit});
    }
    if (going)
        ImGui::ProgressBar(total ? static_cast<float>(looked) / static_cast<float>(total) : 0.0f, ImVec2(-1, 0),
                           trf("{} found so far", ui::exactCount(found)).c_str());
    else if (found > rows.size())
        ImGui::TextDisabled("%s",
                            trf("{} games found, the first {} listed", ui::exactCount(found), rows.size()).c_str());
    else if (found > 0)
        ImGui::TextDisabled("%s", trn("{} game found", "{} games found", static_cast<int>(found), found).c_str());
    constexpr auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit;
    if (!rows.empty() && ImGui::BeginTable("##alike", 4, flags, ImVec2(0, ImGui::GetContentRegionAvail().y - px(60)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn(TR("Game"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(TR("Year"));
        ImGui::TableSetupColumn(TR("Result"));
        ImGui::TableSetupColumn(TR("What it shares"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        for (std::size_t r = 0; r < rows.size(); ++r) {
            const auto row = rows[r].job->snapshot->row(rows[r].hit.id);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::PushID(static_cast<int>(r));
            if (ImGui::Selectable(fmt::format("{} – {}", row.white, row.black).c_str(), false,
                                  ImGuiSelectableFlags_SpanAllColumns))
                openAlikeList(rows.size(), r);
            ImGui::PopID();
            ImGui::TableNextColumn();
            if (row.date >> 9) ImGui::Text("%u", row.date >> 9);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(row.result == '1'   ? "1-0"
                                   : row.result == '0' ? "0-1"
                                   : row.result == '=' ? "½-½"
                                                       : "*");
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", alikeShared(row, rows[r].hit.ply).c_str());
        }
        ImGui::EndTable();
    } else if (!going && alike_said_.empty()) {
        ImGui::TextDisabled("%s", TR("No game like it in your databases."));
    }
    // Opened as a list: Ctrl+Left and Ctrl+Right from one to the next.
    alike_rows_.clear();
    for (const auto& r : rows)
        alike_rows_.push_back({r.job->folder, r.job->name, r.job->snapshot, r.hit.id, r.hit.ply});
    if (!rows.empty() && ImGui::Button(TR("Open them as a list"))) openAlikeList(rows.size(), 0);
}

void App::openAlikeList(std::size_t count, std::size_t row) {
    if (alike_rows_.empty()) return;
    auto listed = std::make_shared<std::vector<BoardOrigin::Listed>>();
    for (std::size_t i = 0; i < alike_rows_.size() && i < count; ++i)
        listed->push_back({alike_rows_[i].folder, alike_rows_[i].name, alike_rows_[i].snapshot, alike_rows_[i].id});
    const auto ply = alike_rows_[std::min(row, alike_rows_.size() - 1)].ply;
    BoardOrigin origin;
    origin.listed    = listed;
    origin.list_name = TR("Games like it");
    origin.folder    = (*listed)[0].folder;
    origin.name      = (*listed)[0].name;
    board_origin_    = std::move(origin);
    alike_open_      = false;
    openListRow(std::min(row, listed->size() - 1));
    board_.ply = std::min(static_cast<int>(ply), static_cast<int>(board_.game.moves.size()));
    alike_jobs_.clear();
}

}  // namespace fcg
