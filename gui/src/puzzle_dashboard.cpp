#include "puzzle_dashboard.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>

#include <SDL3/SDL.h>
#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <json.hpp>

#include "app_context.hpp"
#include "board_text.hpp"
#include "board_view.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "profile_entries.hpp"
#include "puzzles.hpp"
#include "storage.hpp"
#include "training.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

// ---------------------------------------------------------------------------------------------------------------------
// puzzles/past.json

std::map<std::string, PastPuzzle> readPastPuzzles(const fs::path& folder) {
    std::map<std::string, PastPuzzle> out;
    const auto file = folder / "past.json";
    const auto j    = readProfileJson(file);
    if (!j) return out;
    ProfileEntries entries(file);
    if (const auto puzzles = j->find("puzzles"); puzzles != j->end() && puzzles->is_object()) {
        for (const auto& [id, p] : puzzles->items()) {
            if (!p.is_object()) continue;
            entries.entry("puzzles/" + id, [&] {
                PastPuzzle past;
                const auto strings = [&](const char* key, std::vector<std::string>& into) {
                    if (const auto it = p.find(key); it != p.end() && it->is_array())
                        for (const auto& s : *it)
                            if (s.is_string()) into.push_back(s.get<std::string>());
                };
                strings("openings", past.openings);
                strings("moves", past.moves);
                past.fen  = p.value("fen", "");
                past.game = p.value("game", "");
                out[id]   = std::move(past);
            });
        }
    }
    entries.sayUnread();
    return out;
}

bool writePastPuzzles(const fs::path& folder, const std::map<std::string, PastPuzzle>& past) {
    nlohmann::json puzzles = nlohmann::json::object();
    for (const auto& [id, p] : past) {
        nlohmann::json one = nlohmann::json::object();  // empty: not in the database
        if (!p.openings.empty()) one["openings"] = p.openings;
        if (!p.fen.empty()) one["fen"] = p.fen;
        if (!p.moves.empty()) one["moves"] = p.moves;
        if (!p.game.empty()) one["game"] = p.game;
        puzzles[id] = std::move(one);
    }
    std::error_code ec;
    fs::create_directories(folder, ec);
    return writeJson(folder / "past.json", {{"puzzles", std::move(puzzles)}});
}

// ---------------------------------------------------------------------------------------------------------------------

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// A tooltip for the item just drawn, its lines wrapped.
void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

const char* periodLabel(StatsPeriod p) {
    switch (p) {
        case StatsPeriod::Today:
            return TR("Today");
        case StatsPeriod::Week:
            return TR("7 days");
        case StatsPeriod::Month:
            return TR("30 days");
        case StatsPeriod::Quarter:
            return TR("90 days");
        case StatsPeriod::All:
            return TR("All time");
    }
    return "";
}

// "+64 over your rating", "−82 under your rating".
std::string againstRating(int delta) {
    if (delta > 0) return trf("+{} over your rating", delta);
    if (delta < 0) return trf("−{} under your rating", -delta);
    return TR("at your rating");
}

// "+12", "−9", "±0".
std::string signedInt(int n) { return n > 0 ? fmt::format("+{}", n) : n < 0 ? fmt::format("−{}", -n) : "±0"; }

std::string lineName(const std::string& key, bool opening) {
    return opening ? puzzleOpeningName(key) : puzzleThemeName(key);
}

// A puzzle's two first themes that say what it trains, in the page's order (the motifs first).
std::string historyThemes(const std::vector<std::string>& themes) {
    std::string out;
    int n = 0;
    for (const auto key : puzzleThemesShown()) {
        if (n == 2) break;
        if (!rankedTheme(key) || std::find(themes.begin(), themes.end(), key) == themes.end()) continue;
        out += (out.empty() ? "" : ", ") + puzzleThemeName(key);
        ++n;
    }
    return out;
}

// "Today 21:42", "Yesterday 18:12", "1 Dec 2026 22:03".
std::string whenAnswered(int64_t at, int64_t today_start) {
    const auto t = static_cast<std::time_t>(at);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    const auto clock = fmt::format("{:02}:{:02}", local.tm_hour, local.tm_min);
    if (at >= today_start) return trf("Today {}", clock);
    if (at >= today_start - 24 * 3600) return trf("Yesterday {}", clock);
    return ui::dayText(t) + " " + clock;
}

std::string minutesSeconds(int64_t ms) {
    const auto s = std::max<int64_t>(0, (ms + 500) / 1000);
    return fmt::format("{}:{:02}", s / 60, s % 60);
}

// A number in large figures, then what follows it on the same line (its comparison), in `tone`.
void bigFigure(const std::string& n, const std::string& after = {}, ImU32 tone = 0) {
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.6f);
    ImGui::TextUnformatted(n.c_str());
    ImGui::PopFont();
    if (after.empty()) return;
    ImGui::SameLine(0, px(8));
    ImGui::AlignTextToFramePadding();
    if (tone)
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(tone), "%s", after.c_str());
    else
        ImGui::TextUnformatted(after.c_str());
}

// The rating's curve over the period, `size` large: a point a puzzle, or the last of each of 40 stretches of the
// period's time when there are more (a tendency, not every step).
void sparkline(const std::vector<std::pair<int64_t, double>>& all, ImVec2 size) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::Dummy(size);
    constexpr std::size_t POINTS = 40;
    std::vector<std::pair<int64_t, double>> curve;
    if (all.size() <= POINTS) {
        curve = all;
    } else {
        const auto first = all.front().first, span = std::max<int64_t>(1, all.back().first - first);
        for (std::size_t i = 0; i < all.size(); ++i) {
            const auto stretch =
                static_cast<std::size_t>((all[i].first - first) * static_cast<int64_t>(POINTS - 1) / span);
            const bool last =
                i + 1 == all.size() || static_cast<std::size_t>((all[i + 1].first - first) *
                                                                static_cast<int64_t>(POINTS - 1) / span) != stretch;
            if (last) curve.push_back(all[i]);
        }
    }
    if (curve.size() < 2) return;
    double low = curve.front().second, high = low;
    for (const auto& [_, r] : curve) {
        low  = std::min(low, r);
        high = std::max(high, r);
    }
    const double span = std::max(1.0, high - low);
    std::vector<ImVec2> points;
    points.reserve(curve.size());
    for (std::size_t i = 0; i < curve.size(); ++i) {
        const float x = at.x + size.x * static_cast<float>(i) / static_cast<float>(curve.size() - 1);
        const float y = at.y + size.y - 2.0f - static_cast<float>((curve[i].second - low) / span) * (size.y - 4.0f);
        points.emplace_back(x, y);
    }
    ImGui::GetWindowDrawList()->AddPolyline(points.data(), static_cast<int>(points.size()), ui::ACCENT,
                                            ImDrawFlags_None, px(1.6f));
}

// A ranked line, the whole row clickable: its name, a bar from the user's rating to its performance (±300 at the
// ends), its performance, its puzzles and its share right at the first try. True on a click.
bool rankedRow(const StatsLine& l, bool opening, int rating, bool chosen) {
    const float h   = ImGui::GetFrameHeight();
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const float w   = ImGui::GetContentRegionAvail().x;
    ImGui::PushID(l.key.c_str());
    const bool clicked = ImGui::Selectable("##ranked", chosen, ImGuiSelectableFlags_None, ImVec2(w, h));
    ImGui::PopID();
    tip(TR("A click chooses it for the next series, in the block above."));
    auto* dl            = ImGui::GetWindowDrawList();
    const float ty      = p0.y + (h - ImGui::GetTextLineHeight()) / 2;
    const float gap     = px(8);
    const float count_w = px(86), perf_w = px(44), bar_w = std::min(px(150), w * 0.3f);
    const float name_w = std::max(px(40), w - count_w - perf_w - bar_w - 3 * gap);
    const ImU32 text   = ImGui::GetColorU32(ImGuiCol_Text);
    const auto name    = lineName(l.key, opening);
    dl->PushClipRect(p0, ImVec2(p0.x + name_w, p0.y + h), true);
    dl->AddText(ImVec2(p0.x + px(4), ty), text, name.c_str());
    dl->PopClipRect();
    const float bx  = p0.x + name_w + gap;
    const float cy  = p0.y + h / 2;
    const float mid = bx + bar_w / 2;
    dl->AddRectFilled(ImVec2(bx, cy - px(4)), ImVec2(bx + bar_w, cy + px(4)), ImGui::GetColorU32(ImGuiCol_FrameBg),
                      px(4));
    const int perf = l.performance.value_or(rating);
    const float d  = static_cast<float>(std::clamp(perf - rating, -300, 300)) / 300.0f * bar_w / 2;
    if (d < 0)
        dl->AddRectFilled(ImVec2(mid + d, cy - px(3.5f)), ImVec2(mid, cy + px(3.5f)), ui::WARN, px(3.5f));
    else if (d > 0)
        dl->AddRectFilled(ImVec2(mid, cy - px(3.5f)), ImVec2(mid + d, cy + px(3.5f)), ui::ACCENT, px(3.5f));
    dl->AddLine(ImVec2(mid, cy - px(7)), ImVec2(mid, cy + px(7)), ui::MUTED, 1.0f);
    const auto perf_text = std::to_string(perf);
    const float pw       = ImGui::CalcTextSize(perf_text.c_str()).x;
    dl->AddText(ImVec2(bx + bar_w + gap + perf_w - pw, ty), perf < rating ? ui::WARN : ui::ACCENT, perf_text.c_str());
    const auto count = fmt::format("{} · {} %", l.tried, l.rate());
    const float cw   = ImGui::CalcTextSize(count.c_str()).x;
    dl->AddText(ImVec2(p0.x + w - cw - px(4), ty), ImGui::GetColorU32(ImGuiCol_TextDisabled), count.c_str());
    return clicked;
}

}  // namespace

PuzzleDashboard::PuzzleDashboard(PuzzlesContext& app, fs::path folder) : app_(app), folder_(std::move(folder)) {}

PuzzleDashboard::~PuzzleDashboard() {
    if (search_) search_->stop = true;
    if (search_job_.valid()) search_job_.wait();
}

int64_t PuzzleDashboard::todayStart() const { return trainingDayEnd(app_.now()) - 24 * 3600; }

const PuzzleStats& PuzzleDashboard::stats(const PuzzleRecord& record) {
    if (!past_read_) {
        past_      = readPastPuzzles(folder_);
        past_read_ = true;
        ++past_version_;
    }
    const auto today = todayStart();
    if (stats_results_ != record.results.size() || stats_period_ != period_ || stats_today_ != today ||
        stats_past_ != past_version_) {
        const PastOpenings openings = [this](const std::string& id) -> const std::vector<std::string>* {
            const auto it = past_.find(id);
            return it == past_.end() || it->second.openings.empty() ? nullptr : &it->second.openings;
        };
        stats_         = puzzleStats(record.results, statsPeriodStart(period_, today), openings);
        stats_results_ = record.results.size();
        stats_period_  = period_;
        stats_today_   = today;
        stats_past_    = past_version_;
    }
    return stats_;
}

std::optional<std::string> PuzzleDashboard::weakestTheme(const PuzzleRecord& record, int rating) {
    const auto ranked = rankLines(stats(record).themes, rating, true);
    if (ranked.work.empty()) return std::nullopt;
    return ranked.work.front().key;
}

std::optional<study::Puzzle> PuzzleDashboard::puzzleOf(const PuzzleRecord& record, std::size_t result) const {
    if (result >= record.results.size()) return std::nullopt;
    const auto& r = record.results[result];
    study::Puzzle p;
    p.id       = r.id;
    p.rating   = r.rating;
    p.themes   = r.themes;
    p.openings = r.openings;
    p.fen      = r.fen;
    p.moves    = r.moves;
    p.game     = r.game;
    if (p.fen.empty() || p.moves.size() < 2) {
        if (const auto it = past_.find(r.id); it != past_.end() && !it->second.fen.empty()) {
            p.fen   = it->second.fen;
            p.moves = it->second.moves;
            p.game  = it->second.game;
            if (p.openings.empty()) p.openings = it->second.openings;
        } else if (const auto card = record.cards.find(r.id); card != record.cards.end()) {
            return card->second.puzzle;  // a puzzle missed keeps its puzzle with its card
        }
    }
    if (p.fen.empty() || p.moves.size() < 2) return std::nullopt;
    return p;
}

// ---------------------------------------------------------------------------------------------------------------------
// The past puzzles, found once in the database

std::set<std::string> PuzzleDashboard::wantedPast(const PuzzleRecord& record) const {
    std::set<std::string> out;
    for (const auto& r : record.results)
        if (countsInStats(r) && r.fen.empty() && !past_.count(r.id) && !record.cards.count(r.id)) out.insert(r.id);
    return out;
}

void PuzzleDashboard::startSearch(const PuzzleRecord& record, std::shared_ptr<const study::PuzzleStore> store) {
    auto wanted = wantedPast(record);
    if (wanted.empty() || !store || search_) return;
    auto search    = std::make_shared<Search>();
    search->size   = store->size();
    search->wanted = std::move(wanted);
    search_        = search;
    // Every puzzle's id read once (the store has no index by id), the puzzle itself only for those wanted.
    search_job_ = std::async(std::launch::async, [search, store] {
        std::size_t left = search->wanted.size();
        for (uint32_t n = 0; n < search->size && left > 0 && !search->stop; ++n) {
            if ((n & 4095) == 0) search->walked = n;
            const auto id = store->idOf(n);
            if (!search->wanted.count(id)) continue;
            const auto p = store->puzzle(n);
            PastPuzzle past{p.openings, p.fen, p.moves, p.game};
            const std::lock_guard<std::mutex> lock(search->mutex);
            search->found[id] = std::move(past);
            --left;
        }
        search->walked = search->size;
    });
}

void PuzzleDashboard::endSearch(bool finished) {
    if (!search_) return;
    if (finished) {
        // Looked for in the whole database: those it does not hold are not looked for again.
        for (const auto& id : search_->wanted) past_.try_emplace(id);
    }
    search_.reset();
    search_job_ = {};
    ++past_version_;
    (void)writePastPuzzles(folder_, past_);
}

void PuzzleDashboard::poll() {
    if (!search_) return;
    // What it found so far: the lists and the history fill as it goes.
    const auto take = [this] {
        const std::lock_guard<std::mutex> lock(search_->mutex);
        if (search_->found.empty()) return;
        for (auto& [id, p] : search_->found) past_[id] = std::move(p);
        search_->found.clear();
        ++past_version_;
    };
    take();
    if (search_job_.valid() && search_job_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        search_job_.get();
        take();
        endSearch(!search_->stop);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The card

PuzzleDashboard::Asked PuzzleDashboard::draw(const Inputs& in) {
    Asked asked;
    if (!in.record) return asked;
    const auto& record = *in.record;
    const auto& s      = stats(record);
    card_top_          = ImGui::GetCursorScreenPos().y;
    if (scroll_offset_) {
        ImGui::SetScrollFromPosY(card_top_ - ImGui::GetWindowPos().y + *scroll_offset_, 0.2f);
        scroll_offset_.reset();
    } else if (focus_) {
        ImGui::SetScrollHereY(0.0f);
    }
    focus_ = false;
    const ui::TopicRegion topic(guide::topics::YourPuzzles);
    const ui::Card card("##puzzle_dashboard");
    ImGui::PushTextWrapPos();

    // The title, then the periods, at the right when there is room.
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Your puzzles"));
    ImGui::PopFont();
    ImGui::SameLine(0, px(10));
    ImGui::TextDisabled("%s", TR("series offline and Lichess batches, at the first try"));
    float periods_w = 0;
    for (const auto p : STATS_PERIODS) periods_w += ImGui::CalcTextSize(periodLabel(p)).x + px(22) + px(4);
    ImGui::SameLine();
    const float room = ImGui::GetContentRegionAvail().x;
    if (room > periods_w + px(12))
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + room - periods_w);
    else
        ImGui::NewLine();
    for (const auto p : STATS_PERIODS) {
        if (ui::chip(periodLabel(p), period_ == p, statsPeriodKey(p))) period_ = p;
        if (p != StatsPeriod::All) ImGui::SameLine(0, px(4));
    }

    if (s.played == 0) {
        ImGui::Dummy(ImVec2(0, px(2)));
        if (s.last == 0) {
            ImGui::TextUnformatted(TR("No puzzle yet: your first series fills this card."));
        } else {
            ImGui::TextUnformatted(period_ == StatsPeriod::Today
                                       ? TR("No puzzle today.")
                                       : trf("No puzzle in {} days.", statsPeriodDays(period_)).c_str());
            ImGui::TextDisabled("%s", TR("A series offline or a Lichess batch solved here counts; the day's review, "
                                         "races, Woodpecker cycles and collections keep figures of their own."));
            if (ImGui::Button(TR("All time"))) period_ = StatsPeriod::All;
            ImGui::SameLine();
            ImGui::TextDisabled("%s", trf("the last one on {}", ui::dayText(static_cast<std::time_t>(s.last))).c_str());
        }
        ImGui::PopTextWrapPos();
        return asked;
    }

    ImGui::Dummy(ImVec2(0, px(4)));
    drawFigures(in, s, asked);
    ImGui::Dummy(ImVec2(0, px(4)));
    ImGui::Separator();
    drawRanked(in, s, asked);

    // The folded parts, and Lichess's own page.
    ImGui::Separator();
    const auto lines = by_opening_ ? s.openings.size() : s.themes.size();
    const auto table_label =
        fmt::format("{} {}", table_open_ ? "▾" : "▸",
                    by_opening_ ? trf("All the openings ({})", lines) : trf("All the themes ({})", lines));
    if (ImGui::Button(fmt::format("{}##dash_table", table_label).c_str())) table_open_ = !table_open_;
    ImGui::SameLine();
    const auto history_label = fmt::format(
        "{} {}", history_open_ ? "▾" : "▸",
        trn("The {} puzzle of the period", "The {} puzzles of the period", static_cast<uint64_t>(s.played), s.played));
    if (ImGui::Button(fmt::format("{}##dash_history", history_label).c_str())) history_open_ = !history_open_;
    if (app_.lichessAccount()) {
        const char* link = TR("Your dashboard on lichess.org");
        ImGui::SameLine();
        const float lw = ImGui::CalcTextSize(link).x;
        if (ImGui::GetContentRegionAvail().x > lw + px(8))
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - lw);
        if (ImGui::TextLink(link)) {
            const int days = period_ == StatsPeriod::All ? 90 : statsPeriodDays(period_);
            SDL_OpenURL(fmt::format("https://lichess.org/training/dashboard/{}", days).c_str());
        }
        tip(TR("Lichess's page, in your browser: nothing is sent from here."));
    }
    if (table_open_) drawTable(in, s, asked);
    if (history_open_) drawHistory(in, s, asked);

    // The past answers' openings and positions, once, when the card needs them.
    if ((by_opening_ || history_open_) && !search_) {
        const auto wanted = wantedPast(record);
        if (!wanted.empty()) {
            if (!in.store) {
                ImGui::TextDisabled("%s", TR("Without the database on the disk, your answers from before this version "
                                             "stay without their opening and position."));
            } else if (search_stopped_) {
                if (ImGui::SmallButton(TR("Look for the openings and positions of your answers from before")))
                    search_stopped_ = false;
            } else {
                startSearch(record, in.store);
            }
        }
    }
    if (search_) {
        const float done = search_->size ? static_cast<float>(search_->walked.load()) / search_->size : 0.0f;
        ImGui::TextUnformatted(trn("The opening and position of your {} answer from before, looked for in the database",
                                   "The openings and positions of your {} answers from before, looked for in the "
                                   "database",
                                   static_cast<uint64_t>(search_->wanted.size()), search_->wanted.size())
                                   .c_str());
        ImGui::ProgressBar(done, ImVec2(px(220), 0));
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel"))) {
            search_->stop   = true;
            search_stopped_ = true;
        }
    }
    ImGui::PopTextWrapPos();
    return asked;
}

void PuzzleDashboard::drawFigures(const Inputs& in, const PuzzleStats& s, Asked& asked) {
    if (!ImGui::BeginTable("##dash_figures", 5, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_BordersInnerV))
        return;
    ImGui::TableNextRow();

    ImGui::TableNextColumn();
    bigFigure(ui::exactCount(static_cast<uint64_t>(s.played)));
    const auto n = static_cast<uint64_t>(s.played);
    std::string played;
    switch (period_) {
        case StatsPeriod::Today:
            played = trn("puzzle today", "puzzles today", n);
            break;
        case StatsPeriod::All: {
            int64_t first = s.last;
            for (const auto i : s.history) first = std::min(first, in.record->results[i].at);
            played = trn("puzzle since {}", "puzzles since {}", n, ui::dayText(static_cast<std::time_t>(first)));
            break;
        }
        default:
            played = trn("puzzle in {} days", "puzzles in {} days", n, statsPeriodDays(period_));
            break;
    }
    ImGui::TextDisabled("%s", played.c_str());

    ImGui::TableNextColumn();
    bigFigure(fmt::format("{} %", s.rate()));
    ImGui::TextDisabled("%s", TR("right at the first try"));

    ImGui::TableNextColumn();
    if (s.performance) {
        const int d = *s.performance - in.rating;
        bigFigure(std::to_string(*s.performance), againstRating(d), d < 0 ? ui::WARN : ui::ACCENT);
    } else {
        bigFigure("—");
    }
    ImGui::TextDisabled("%s", TR("performance"));
    ImGui::SameLine(0, px(4));
    ui::help(trf("The rating at which your answers at the first try were expected against these puzzles, as a "
                 "tournament's performance. Over the period chosen; under {} puzzles, none. All right or all wrong: "
                 "400 over the hardest or under the easiest. It does not move your rating.",
                 STATS_RANKED)
                 .c_str());

    ImGui::TableNextColumn();
    bigFigure(std::to_string(in.rating),
              s.rating_curve.empty() ? std::string() : signedInt(static_cast<int>(std::lround(s.rating_change))),
              ui::ACCENT);
    ImGui::TextDisabled("%s", TR("your rating"));
    if (s.rating_curve.size() >= 2) {
        ImGui::SameLine(0, px(8));
        sparkline(s.rating_curve, ImVec2(px(90), ImGui::GetTextLineHeight()));
        tip(TR("Your rating after each puzzle of the period solved offline."));
    }

    ImGui::TableNextColumn();
    bigFigure(std::to_string(in.to_review));
    if (ImGui::TextLink(TR("to review today"))) asked.review = true;
    tip(TR("The day's review: the puzzles you missed, back when they are due."));
    ImGui::EndTable();
}

void PuzzleDashboard::drawRanked(const Inputs& in, const PuzzleStats& s, Asked& asked) {
    if (ui::chip(TR("By theme"), !by_opening_, "dash_themes")) by_opening_ = false;
    ImGui::SameLine(0, px(4));
    if (ui::chip(TR("By opening"), by_opening_, "dash_openings")) by_opening_ = true;
    ImGui::SameLine(0, px(10));
    ImGui::AlignTextToFramePadding();
    if (by_opening_)
        ImGui::TextDisabled("%s", trn("ranked from {} puzzles · {} puzzle of the period has no opening (after move 20)",
                                      "ranked from {} puzzles · {} puzzles of the period have no opening (after move "
                                      "20)",
                                      static_cast<uint64_t>(s.without_opening), STATS_RANKED, s.without_opening)
                                      .c_str());
    else
        ImGui::TextDisabled("%s", trn("ranked from {} puzzles in the period · {} theme played",
                                      "ranked from {} puzzles in the period · {} themes played",
                                      static_cast<uint64_t>(s.themes.size()), STATS_RANKED, s.themes.size())
                                      .c_str());

    const auto& lines    = by_opening_ ? s.openings : s.themes;
    const auto ranked    = rankLines(lines, in.rating, !by_opening_);
    const auto chosenKey = [&](const std::string& key) { return by_opening_ ? "opening:" + key : key; };
    if (ranked.work.empty() && ranked.strong.empty()) {
        // Too few to rank: said, with a longer period.
        const auto longer = period_ == StatsPeriod::Today || period_ == StatsPeriod::Week ? StatsPeriod::Month
                            : period_ == StatsPeriod::Month                               ? StatsPeriod::Quarter
                                                                                          : StatsPeriod::All;
        if (s.played < STATS_RANKED)
            ImGui::TextUnformatted(trn("{} puzzle: a performance and the themes from {}.",
                                       "{} puzzles: a performance and the themes from {}.",
                                       static_cast<uint64_t>(s.played), s.played, STATS_RANKED)
                                       .c_str());
        else
            ImGui::TextUnformatted(by_opening_
                                       ? trf("No opening has {} puzzles in this period yet.", STATS_RANKED).c_str()
                                       : trf("No theme has {} puzzles in this period yet.", STATS_RANKED).c_str());
        if (period_ != StatsPeriod::All) {
            ImGui::SameLine();
            if (ImGui::SmallButton(periodLabel(longer))) period_ = longer;
        }
        return;
    }
    if (!ImGui::BeginTable("##dash_ranked", 2, ImGuiTableFlags_SizingStretchSame)) return;
    const auto column = [&](const char* title, const char* what, const std::vector<StatsLine>& rows) {
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(title);
        ImGui::SameLine(0, px(8));
        ImGui::TextDisabled("%s", what);
        if (rows.empty()) ImGui::TextDisabled("%s", TR("None in this period."));
        for (const auto& l : rows)
            if (rankedRow(l, by_opening_, in.rating, in.chosen == chosenKey(l.key))) asked.choose = chosenKey(l.key);
    };
    ImGui::TableNextRow();
    column(TR("To work on"), TR("under your rating"), ranked.work);
    column(TR("Strengths"), TR("over your rating"), ranked.strong);
    ImGui::EndTable();
}

void PuzzleDashboard::drawTable(const Inputs& in, const PuzzleStats& s, Asked& asked) {
    const auto& lines = by_opening_ ? s.openings : s.themes;
    const ImGuiTableFlags flags =
        ImGuiTableFlags_Sortable | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_ScrollY;
    const float height = std::min(static_cast<float>(lines.size() + 1) * ImGui::GetFrameHeight() + px(8), px(360));
    if (!ImGui::BeginTable("##dash_all", 5, flags, ImVec2(0, height))) return;
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn(by_opening_ ? TR("Opening") : TR("Puzzle theme"), ImGuiTableColumnFlags_WidthStretch, 2.4f);
    ImGui::TableSetupColumn(TR("Puzzles"),
                            ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortDescending);
    ImGui::TableSetupColumn(TR("At the first try"), ImGuiTableColumnFlags_PreferSortDescending);
    ImGui::TableSetupColumn(TR("Performance"), ImGuiTableColumnFlags_PreferSortDescending);
    ImGui::TableSetupColumn(TR("Average rating"), ImGuiTableColumnFlags_PreferSortDescending);
    ImGui::TableHeadersRow();
    if (auto* specs = ImGui::TableGetSortSpecs(); specs && specs->SpecsDirty) {
        if (specs->SpecsCount > 0) {
            table_column_     = specs->Specs[0].ColumnIndex;
            table_descending_ = specs->Specs[0].SortDirection == ImGuiSortDirection_Descending;
        }
        specs->SpecsDirty = false;
    }
    std::vector<const StatsLine*> rows;
    for (const auto& l : lines) rows.push_back(&l);
    const auto value = [&](const StatsLine& l) -> long {
        switch (table_column_) {
            case 2:
                return l.rate();
            case 3:
                return l.performance.value_or(-1);
            case 4:
                return l.averageRating();
            default:
                return l.tried;
        }
    };
    std::stable_sort(rows.begin(), rows.end(), [&](const StatsLine* a, const StatsLine* b) {
        if (table_column_ == 0) {
            const auto na = lineName(a->key, by_opening_), nb = lineName(b->key, by_opening_);
            return table_descending_ ? nb < na : na < nb;
        }
        return table_descending_ ? value(*a) > value(*b) : value(*a) < value(*b);
    });
    for (const auto* l : rows) {
        const bool few = l->tried < STATS_RANKED;
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        const auto key = by_opening_ ? "opening:" + l->key : l->key;
        if (few) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        if (ImGui::Selectable(fmt::format("{}##{}", lineName(l->key, by_opening_), l->key).c_str(), in.chosen == key,
                              ImGuiSelectableFlags_SpanAllColumns))
            asked.choose = key;
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(std::to_string(l->tried).c_str());
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(fmt::format("{} %", l->rate()).c_str());
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(l->performance ? std::to_string(*l->performance).c_str() : "—");
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(std::to_string(l->averageRating()).c_str());
        if (few) ImGui::PopStyleColor();
    }
    ImGui::EndTable();
    ImGui::TextDisabled("%s", trf("Greyed: fewer than {} puzzles in the period, no performance. A click on a row "
                                  "chooses it, as in the lists.",
                                  STATS_RANKED)
                                  .c_str());
}

void PuzzleDashboard::drawHistory(const Inputs& in, const PuzzleStats& s, Asked& asked) {
    const auto& results = in.record->results;
    ImGui::Checkbox(TR("Missed only"), &missed_only_);
    const auto today = todayStart();
    const float w    = ImGui::GetContentRegionAvail().x;
    // The columns: when, the themes, the puzzle's rating, the result, the time, the user's rating.
    const float x_themes = px(150), x_rating = w * 0.58f, x_result = w * 0.62f, x_time = w * 0.80f;
    // The headers where the rows put their texts: from the left of a column, or up to its right edge.
    const float base  = ImGui::GetCursorPosX();
    const auto header = [&](float x, const char* text, bool right, bool first) {
        const float at = right ? x - ImGui::CalcTextSize(text).x - px(4) : x + px(4);
        if (first)
            ImGui::SetCursorPosX(base + at);
        else
            ImGui::SameLine(base + at);
        ImGui::TextDisabled("%s", text);
    };
    header(0, TR("When"), false, true);
    header(x_themes, TR("Themes"), false, false);
    header(x_rating, TR("Rating"), true, false);
    header(x_result, TR("Result"), false, false);
    header(x_time, TR("Time taken"), true, false);
    header(w, TR("Your rating"), true, false);
    std::size_t shown = 0, left = 0;
    for (const auto i : s.history) {
        const auto& r = results[i];
        if (missed_only_ && r.win) continue;
        if (shown == history_shown_) {
            ++left;
            continue;
        }
        ++shown;
        const bool open = open_ == i;
        const float h   = ImGui::GetFrameHeight();
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImGui::PushID(static_cast<int>(i));
        const bool activated = ImGui::Selectable("##answer", open, ImGuiSelectableFlags_None, ImVec2(w, h));
        ImGui::PopID();
        if (open && scroll_open_) {  // a puzzle opened from a focus word: brought into view
            scroll_offset_ = p0.y - card_top_;
            scroll_open_   = false;
        }
        if (activated) {
            // Enter on the row shown plays it again; a click folds it, or shows another.
            const bool enter = ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter);
            if (open && enter && in.lock.empty()) {
                if (auto p = puzzleOf(*in.record, i)) asked.replay = std::move(*p);
            } else {
                open_ = open ? std::nullopt : std::optional<std::size_t>(i);
            }
        }
        auto* dl         = ImGui::GetWindowDrawList();
        const float ty   = p0.y + (h - ImGui::GetTextLineHeight()) / 2;
        const ImU32 text = ImGui::GetColorU32(ImGuiCol_Text), muted = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        const auto put = [&](float x, const std::string& t, ImU32 c, bool right) {
            const float tw = right ? ImGui::CalcTextSize(t.c_str()).x : 0;
            dl->AddText(ImVec2(p0.x + (right ? x - tw - px(4) : x + px(4)), ty), c, t.c_str());
        };
        put(0, whenAnswered(r.at, today), text, false);
        dl->PushClipRect(ImVec2(p0.x + x_themes, p0.y), ImVec2(p0.x + x_rating - px(60), p0.y + h), true);
        put(x_themes, historyThemes(r.themes), text, false);
        dl->PopClipRect();
        put(x_rating, std::to_string(r.rating), text, true);
        put(x_result, r.win ? TR("Right") : TR("Missed"), r.win ? ui::GOOD : ui::WARN, false);
        put(x_time, minutesSeconds(r.ms), text, true);
        put(w,
            r.online ? std::string(TR("Lichess batch")) : signedInt(static_cast<int>(std::lround(r.after - r.before))),
            muted, true);
        if (open) drawPuzzle(in, i, asked);
    }
    if (left > 0) {
        if (ImGui::SmallButton(trn("{} more", "{} more", static_cast<uint64_t>(std::min<std::size_t>(left, 50)),
                                   std::min<std::size_t>(left, 50))
                                   .c_str()))
            history_shown_ += 50;
    }
    ImGui::TextDisabled("%s", TR("A click on a row shows its position and solution here; Enter on it again plays it "
                                 "again."));
}

void PuzzleDashboard::drawPuzzle(const Inputs& in, std::size_t result, Asked& asked) {
    const auto& r     = in.record->results[result];
    const auto puzzle = puzzleOf(*in.record, result);
    const auto play   = puzzle ? puzzlePlay(*puzzle) : std::nullopt;
    ImGui::Indent(px(8));
    if (!play) {
        ImGui::TextDisabled("%s", in.store ? TR("Its position was not kept: answered before this version, and the "
                                                "database does not hold it.")
                                           : TR("Its position was not kept: answered before this version, and the "
                                                "database is not on the disk."));
        ImGui::Unindent(px(8));
        return;
    }
    auto board = play->before;
    board.makeMove(play->opponent);
    BoardDecor decor;
    decor.eval_white = -1.0f;
    decor.flipped    = board.sideToMove() == chess::Color::BLACK;
    decor.last_move  = play->opponent;
    if (!play->solution.empty()) decor.arrows.push_back(BoardArrow{play->solution.front(), ui::GOOD});
    std::optional<chess::Move> played;
    if (!r.win && !r.played.empty()) {
        const auto m = chess::uci::uciToMove(board, r.played);
        if (m != chess::Move::NO_MOVE) {
            played = m;
            decor.arrows.push_back(BoardArrow{m, ui::WARN});
        }
    }
    drawBoard(app_.pieces(), board, px(200), decor);
    ImGui::SameLine(0, px(16));
    ImGui::BeginGroup();
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(board.sideToMove() == chess::Color::WHITE ? TR("White to play.") : TR("Black to play."));
    if (played)
        ImGui::TextUnformatted(
            trf("Your move, in orange: {}", localSan(chess::uci::moveToSan(board, *played))).c_str());
    std::string line;
    auto b = board;
    for (std::size_t k = 0; k < play->solution.size(); ++k) {
        const auto m = play->solution[k];
        line += (line.empty() ? "" : " ") + (k == 0 || b.sideToMove() == chess::Color::WHITE
                                                 ? ui::numbered(b, m)
                                                 : localSan(chess::uci::moveToSan(b, m)));
        b.makeMove(m);
    }
    ImGui::TextUnformatted(trf("The solution, in green: {}", line).c_str());
    auto facts = historyThemes(r.themes);
    facts += (facts.empty() ? "" : " · ") + trf("rating {}", r.rating) + " · " + minutesSeconds(r.ms);
    ImGui::TextDisabled("%s", facts.c_str());
    const bool can = in.lock.empty();
    if (ui::primaryButton(TR("Play it again, without counting"), can)) asked.replay = *puzzle;
    if (!can) tip(in.lock);
    ImGui::SameLine();
    if (ImGui::Button(TR("Analyse here"))) asked.analyse = *puzzle;
    if (const auto url = puzzle->gameUrl(); !url.empty()) {
        ImGui::SameLine();
        if (ImGui::TextLink(TR("The game on lichess.org"))) SDL_OpenURL(url.c_str());
    }
    ImGui::TextDisabled("%s", TR("Played again, it counts neither for your rating nor for these figures; missed, it "
                                 "is already in the day's review."));
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();
    ImGui::Unindent(px(8));
}

}  // namespace fcg
