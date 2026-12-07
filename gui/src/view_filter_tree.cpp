// The Tree tab's list source (#172, mockup M21, board 5): the games of the list shown on the Databases page, a filter
// or a search's, through the Board's position; each move year by year and in a band of rating, its trend, the main
// line overtaken, and the move orders that lead into the position.

#include <algorithm>
#include <cmath>
#include <future>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include "app.hpp"
#include "board_text.hpp"
#include "i18n.hpp"
#include "ui.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

template <typename T>
bool ready(const std::future<T>& f) {
    return f.valid() && f.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

}  // namespace

void App::filterTreeRows(const std::string& fen) {
    auto& b         = board_;
    const auto view = db_view_;
    if (!view || !view->snapshot) return;
    const auto of = fmt::format("{}|{}|{}|{}", fen, static_cast<const void*>(view.get()), view->ids.size(),
                                view->snapshot->generation());
    if (filter_tree_of_ != of && (!filter_tree_job_ || filter_tree_job_->of != of)) {
        if (filter_tree_job_) *filter_tree_job_->cancel = true;  // its result is dropped
        filter_tree_job_.reset();
        study::ScanBoard scan;
        if (!scan.setFen(fen, b.chess960)) return;
        FilterTreeJob job;
        job.of           = of;
        job.cancel       = std::make_shared<std::atomic<bool>>(false);
        job.done         = std::make_shared<std::atomic<uint64_t>>(0);
        job.total        = view->ids.size();
        job.result       = std::async(std::launch::async, [view, scan, cancel = job.cancel, done = job.done] {
            return study::filterTree(*view->snapshot, view->ids, scan, 0, cancel.get(), done.get());
        });
        filter_tree_job_ = std::move(job);
    }
    if (filter_tree_job_ && ready(filter_tree_job_->result)) {
        filter_tree_    = filter_tree_job_->result.get();
        filter_tree_of_ = filter_tree_job_->of;
        filter_tree_job_.reset();
        filter_rows_of_.clear();
    }
    if (filter_tree_job_) {
        tree_rows_.clear();
        tree_rows_of_.clear();
        tree_summary_ = trf("Going through the list's games… {} of {}",
                            ui::exactCount(std::min(filter_tree_job_->done->load(), filter_tree_job_->total)),
                            ui::exactCount(filter_tree_job_->total));
        return;
    }
    if (!filter_tree_ || filter_tree_of_ != of) return;
    const auto rows_of = of + "|" + std::to_string(tree_band_);
    if (rows_of == filter_rows_of_) return;
    filter_rows_of_ = rows_of;
    tree_rows_of_   = rows_of;
    tree_rows_.clear();
    tree_row_  = -1;
    tree_book_ = false;
    tree_ctg_  = false;
    filter_tree_said_.clear();

    const auto& tree = *filter_tree_;
    const auto board = boardAt(b.game, b.chess960, b.ply);
    const auto mover = board.sideToMove();
    const bool white = mover == chess::Color::WHITE;
    study::ScanBoard scan;
    if (!scan.setFen(fen, b.chess960)) return;
    // The years the tree spans, every band.
    uint16_t first = 0, last = 0;
    for (const auto& m : tree.moves)
        for (const auto& [year, stats] : m.byYear())
            if (year && stats.games) {
                first = first ? std::min(first, year) : year;
                last  = std::max(last, year);
            }
    study::TreeStats total;
    for (std::size_t i = 0; i < tree.moves.size(); ++i) {
        const auto& m = tree.moves[i];
        const auto st = m.stats(tree_band_);
        total.add(st);
        if (m.code == study::TreeMove::END || st.games == 0) continue;
        const auto move = study::moveOfCode(board, scan, m.code);
        if (!move) continue;
        TreeRow row;
        row.move        = *move;
        row.san         = chess::uci::moveToSan(board, *move);
        row.games       = st.games;
        const auto done = st.white + st.draws + st.black;
        if (done > 0) {
            row.white            = static_cast<double>(st.white) / done;
            row.draws            = static_cast<double>(st.draws) / done;
            row.black            = static_cast<double>(st.black) / done;
            const double score   = (static_cast<double>(white ? st.white : st.black) + st.draws / 2.0) / done;
            row.score            = static_cast<int>(std::lround(100 * score));
            const auto own_rated = white ? st.white_rated : st.black_rated;
            const auto own_sum   = white ? st.white_elo : st.black_elo;
            const auto opp_rated = white ? st.black_rated : st.white_rated;
            const auto opp_sum   = white ? st.black_elo : st.white_elo;
            if (own_rated) row.elo = static_cast<int>(own_sum / own_rated);
            if (opp_rated) row.perf = static_cast<int>(opp_sum / opp_rated) + scoreDifference(score);
        }
        row.last = static_cast<int>(st.last >> 9);
        if (first) {
            const auto by_year = m.byYear(tree_band_);
            row.first_year     = first;
            row.years.assign(static_cast<std::size_t>(last - first + 1), 0);
            for (const auto& [year, stats] : by_year)
                if (year >= first && year <= last)
                    row.years[static_cast<std::size_t>(year - first)] = static_cast<uint32_t>(stats.games);
        }
        row.trend = static_cast<int>(study::trendOf(tree, i, tree_band_));
        tree_rows_.push_back(std::move(row));
    }
    tree_summary_      = trn("{} game", "{} games", static_cast<int>(std::min<uint64_t>(total.games, 1000000000)),
                             ui::exactCount(total.games));
    const auto decided = total.white + total.draws + total.black;
    if (decided > 0)
        tree_summary_ += trf(" · White {} % · draws {} % · Black {} %", std::lround(100.0 * total.white / decided),
                             std::lround(100.0 * total.draws / decided), std::lround(100.0 * total.black / decided));
    if (total.games == 0) tree_summary_ = TR("None of the list's games reaches this position.");
    // What the tree tells: the main line overtaken.
    if (const auto change = study::mainLineChange(tree, white, tree_band_)) {
        const auto san = [&](std::size_t i) {
            const auto move = study::moveOfCode(board, scan, tree.moves[i].code);
            return move ? localSan(chess::uci::moveToSan(board, *move)) : std::string("?");
        };
        filter_tree_said_ = trf("{}, the main line until {}, overtaken since by {}, which scores {} % against {} %.",
                                san(change->old_move), change->until, san(change->new_move),
                                std::lround(100 * change->new_score), std::lround(100 * change->old_score));
    }
}

void App::drawFilterTreeHead() {
    const char* bands[] = {TR("Every rating"), TR("Under 2200"), TR("2200 to 2400"), TR("2400 to 2600"),
                           TR("2600 and more")};
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", TR("Rating"));
    for (int i = 0; i < 5; ++i) {
        ui::sameLineOrWrap(ImGui::CalcTextSize(bands[i]).x + ImGui::GetFrameHeight() + px(8));
        // The bands: the players' average; -1 every one (the first button).
        const int band = i - 1;
        if (ImGui::RadioButton(bands[i], tree_band_ == band)) tree_band_ = band;
    }
    ImGui::SetItemTooltip("%s", TR("The two players' average rating; games without both ratings count in Every "
                                   "rating only."));
    if (!filter_tree_said_.empty()) {
        ImGui::PushTextWrapPos();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", filter_tree_said_.c_str());
        ImGui::PopTextWrapPos();
    }
}

void App::drawTreeYears(const TreeRow& row) {
    // A bar a year, as high as its share of the row's busiest year; then the trend.
    const float h    = ImGui::GetTextLineHeight();
    const float w    = std::clamp(px(120) / static_cast<float>(row.years.size()), 2.0f, px(8));
    const auto most  = std::max<uint32_t>(1, *std::max_element(row.years.begin(), row.years.end()));
    const ImVec2 at  = ImGui::GetCursorScreenPos();
    auto* dl         = ImGui::GetWindowDrawList();
    const ImU32 old  = IM_COL32(163, 179, 198, 255);
    const ImU32 late = ui::ACCENT;
    for (std::size_t i = 0; i < row.years.size(); ++i) {
        const float bar = row.years[i] ? std::max(1.0f, h * static_cast<float>(row.years[i]) / most) : 0.0f;
        const float x   = at.x + static_cast<float>(i) * w;
        dl->AddRectFilled(ImVec2(x, at.y + h - bar), ImVec2(x + std::max(1.0f, w - 1), at.y + h),
                          i * 3 >= row.years.size() * 2 ? late : old);
    }
    ImGui::Dummy(ImVec2(w * static_cast<float>(row.years.size()), h));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", trf("{} to {}, the last third in blue", row.first_year,
                                    row.first_year + static_cast<int>(row.years.size()) - 1)
                                    .c_str());
    const char* trend = nullptr;
    switch (static_cast<study::Trend>(row.trend)) {
        case study::Trend::Rising:
            trend = TR("rising");
            break;
        case study::Trend::Fading:
            trend = TR("fading");
            break;
        case study::Trend::Steady:
            trend = TR("steady");
            break;
        case study::Trend::Unknown:
            break;
    }
    if (trend) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", trend);
    }
}

void App::drawFilterTreeOrders() {
    if (!filter_tree_ || filter_tree_->orders.size() < 2) return;  // one order: nothing to tell
    const auto& view = db_view_;
    if (!view || !view->snapshot) return;
    ImGui::Spacing();
    ImGui::TextUnformatted(TR("The moves that lead here"));
    for (std::size_t i = 0; i < filter_tree_->orders.size(); ++i) {
        const auto& o = filter_tree_->orders[i];
        // The order's moves, replayed from its game's start.
        study::ScanBoard scan;
        const auto m = view->snapshot->gameMoves(o.game);
        if (!study::startOf(*view->snapshot, o.game, m.flags, scan)) continue;
        chess::Board board;
        board.set960(board_.chess960);
        if (!board.setFen(scan.fen())) continue;
        std::string line;
        std::vector<std::string> uci;
        for (std::size_t k = 0; k < o.codes.size(); ++k) {
            const auto move = study::moveOfCode(board, scan, o.codes[k]);
            if (!move) break;
            if (board.sideToMove() == chess::Color::WHITE) line += fmt::format("{}.", board.fullMoveNumber());
            line += localSan(chess::uci::moveToSan(board, *move)) + " ";
            uci.push_back(chess::uci::moveToUci(*move, board.chess960()));
            board.makeMove(*move);
            scan.play(scan.decode(o.codes[k]));
        }
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::Selectable(fmt::format("{}  ·  {}", line, ui::exactCount(o.games)).c_str())) {
            BoardPreview preview;
            preview.ply    = 0;
            preview.at     = board_.ply;
            preview.moves  = std::move(uci);
            preview.label  = line;
            board_.preview = std::move(preview);
        }
        ImGui::PopID();
    }
    ImGui::TextDisabled("%s", TR("A click shows the order on the board as a line; Escape: the game."));
}

}  // namespace fcg
