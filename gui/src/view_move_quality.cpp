// The quality of the moves over many games (#175, mockup M32, Quality): read in three places, a tournament's crosstable
// ("Their moves", a tab of its players' crosstable), the report on a database or a filter (a section, its most present
// players) and a player's dossier ("Their moves", Alt+5: where their errors fall, what they cost them, "Plays like").
// One analysis in the background for the three (quality_job.hpp): what is analysed already serves first, the reviews
// kept and the games' own [%eval]; the rest analysed by the engine chosen in place, "Plays like" read first by
// Maia-3's 5M; partial results as they come, Pause, Cancel. Statistics, never a suspicion: the agreement with an engine
// is shown, never interpreted.

#include <algorithm>
#include <cmath>
#include <map>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>  // SetKeyOwner

#include <study/background.hpp>
#include <study/search.hpp>

#include "app.hpp"
#include "console.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "review_bridge.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

std::string dash() { return "–"; }

std::string accuracyText(std::optional<double> a) { return a ? i18n::decimalText(*a, 1) : dash(); }

std::string lossText(std::optional<double> loss) {
    return loss ? std::to_string(static_cast<int>(std::lround(*loss))) : dash();
}

std::string shareText(std::optional<double> share) {
    return share ? fmt::format("{} %", static_cast<int>(std::lround(*share * 100))) : dash();
}

// A tooltip of several sentences, wrapped at a reading width.
void wrappedTip(const std::string& text) {
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 36.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

void tipHere(const std::string& text) {
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) wrappedTip(text);
}

const char* scaleText(study::PlaysLikeClass speed) {
    return speed == study::PlaysLikeClass::Blitz ? TR("a Lichess blitz rating") : TR("a Lichess rapid rating");
}

const char* clockText(study::PlaysLikeClass speed) {
    return speed == study::PlaysLikeClass::Blitz ? TR("in blitz") : TR("at a slower clock");
}

// "≈ 2 280 ± 230", or "over 2 500" beyond the ratings measured.
std::string estimateText(const study::PlaysLike& e) {
    const auto rating = ui::exactCount(static_cast<uint64_t>(std::max(0, e.rating)));
    if (e.beyond > 0) return trf("over {}", rating);
    if (e.beyond < 0) return trf("under {}", rating);
    return fmt::format("≈ {} ± {}", rating, e.margin);
}

// What the estimate is, said at the cursor wherever it is shown.
std::string playsLikeMethod() {
    return TR(
        "The rating at which Maia-3 (its 5M network) finds their moves most likely, calibrated on Lichess games "
        "of known ratings (Lichess's database, CC0): blitz games on Lichess's blitz scale, slower games on its "
        "rapid scale; bullet is not estimated. Over-the-board games were not measured, and above 2,400 it reads "
        "about 100 points high. An estimate with its margin at 95 %, not a measure.");
}

// The class a table shows: the one with an estimate and more games; else the one with more games to come.
struct ShownClass {
    study::PlaysLikeClass speed = study::PlaysLikeClass::Slow;
    std::optional<study::PlaysLike> estimate;
    const PlaysLikeTally* tally = nullptr;
};

ShownClass shownClass(const QualityPlayer& p) {
    ShownClass out;
    for (std::size_t k = 0; k < 2; ++k) {
        const auto speed  = k == 0 ? study::PlaysLikeClass::Blitz : study::PlaysLikeClass::Slow;
        const auto& t     = p.plays_like[k];
        const auto e      = t.estimate(speed);
        const bool better = !out.tally || (e && (!out.estimate || t.games > out.tally->games)) ||
                            (!e && !out.estimate && t.games + t.waiting > out.tally->games + out.tally->waiting);
        if (better) {
            out.speed    = speed;
            out.estimate = e;
            out.tally    = &t;
        }
    }
    return out;
}

// Whether a player has 20 games of one class, read or to read.
bool enoughForPlaysLike(const QualityPlayer& p) {
    return std::any_of(p.plays_like.begin(), p.plays_like.end(),
                       [](const PlaysLikeTally& t) { return t.games + t.waiting >= study::plays_like::MIN_GAMES; });
}

// A small rounded cell of text, the mockup's chips of figures.
void figureChip(const std::string& text, const std::string& tip) {
    const ImVec2 pad(px(8), px(2));
    const auto size = ImGui::CalcTextSize(text.c_str());
    const auto at   = ImGui::GetCursorScreenPos();
    const ImVec2 end(at.x + size.x + pad.x * 2, at.y + size.y + pad.y * 2);
    ImGui::GetWindowDrawList()->AddRectFilled(at, end, ImGui::GetColorU32(ImGuiCol_FrameBg), px(4));
    ImGui::GetWindowDrawList()->AddText(ImVec2(at.x + pad.x, at.y + pad.y), ImGui::GetColorU32(ImGuiCol_Text),
                                        text.c_str());
    ImGui::Dummy(ImVec2(end.x - at.x, end.y - at.y));
    tipHere(tip);
}

// "opening 94.1", its count said at the cursor.
void cellChip(const char* what, const QualityCell& cell) {
    const auto text = fmt::format("{} {}", what, accuracyText(cell.accuracy()));
    // The moves and the games each in their own plural: a language agrees each noun with its own number.
    figureChip(text, cell.moves > 0 ? trf("Their accuracy over {} of {}.",
                                          trn("{} move", "{} moves", static_cast<uint64_t>(cell.moves),
                                              ui::exactCount(static_cast<uint64_t>(cell.moves))),
                                          trn("{} game", "{} games", static_cast<uint64_t>(cell.games),
                                              ui::exactCount(static_cast<uint64_t>(cell.games))))
                                    : std::string(TR("None of their moves here.")));
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Read, and read again as the analysis goes on

std::unique_ptr<App::QualityView> App::qualityView(std::string place, std::vector<std::string> names, QualityAsk ask) {
    auto v   = std::make_unique<QualityView>();
    v->place = std::move(place);
    v->names = std::move(names);
    v->ask   = std::make_shared<const QualityAsk>(std::move(ask));
    return v;
}

void App::readQuality(QualityView& v) {
    if (!v.reading) v.reading = std::make_unique<Job<QualityRead, study::JobProgress>>(jobs_);
    v.version = quality_version_;
    v.read_at = ImGui::GetTime();
    v.reading->start([ask = v.ask, make = v.make, network = playsLikeNetworkId(storage_.root()),
                      analyses = storage_.root() / "analyses"](TaskState<study::JobProgress>& job) {
        study::enterBackground();  // the lowest priority: a tournament beside it loses no time
        QualityRead out;
        auto asked     = ask ? *ask : make(job.cancel);
        asked.network  = network;
        asked.analyses = analyses;
        out.ask        = std::make_shared<const QualityAsk>(std::move(asked));
        out.table      = collectQuality(*out.ask, job, job.cancel);
        return out;
    });
}

void App::followQuality(QualityView& v) {
    if (v.reading && v.reading->ready()) {
        v.took = ImGui::GetTime() - v.read_at;
        try {
            auto read = v.reading->take();
            if (!read.table.cancelled) v.read = std::move(read);
        } catch (const std::exception& e) {
            v.said = trf("Their games could not be read: {}", e.what());
        }
    }
    const bool idle = !v.reading || v.reading->idle();
    if (!idle) return;
    const double now = ImGui::GetTime();
    if (!v.read && v.said.empty() && v.read_at < 0) {
        readQuality(v);
        return;
    }
    // Read again as the analysis goes on (every two seconds at most, and idle three times as long as a reading
    // took: a large dossier's games are not read without a pause), and once the 5M came.
    if (v.read && now - v.read_at >= std::max(2.0, 4 * v.took) &&
        (v.version != quality_version_ || v.read->ask->network != playsLikeNetworkId(storage_.root())))
        readQuality(v);
}

std::shared_ptr<const study::Maia3Net> App::playsLikeNet(std::string& id) {
    id = playsLikeNetworkId(storage_.root());
    if (id.empty()) return nullptr;
    if (plays_like_net_ && plays_like_net_id_ == id) return plays_like_net_;
    std::string error;
    auto net = study::Maia3Net::load(playsLikeNetworkFile(storage_.root()), error);
    if (!net) {
        Console::instance().add(trf("Maia-3's 5M could not be read: {}", error), true);
        id.clear();
        return nullptr;
    }
    plays_like_net_    = std::make_shared<const study::Maia3Net>(std::move(*net));
    plays_like_net_id_ = id;
    return plays_like_net_;
}

void App::startQualityJob(QualityView& v) {
    v.said.clear();
    if (!v.read || v.read->table.todo.empty()) return;
    const auto& t   = v.read->table;
    const auto& ask = *v.read->ask;
    loadBoardSettings();
    const EngineEntry* engine = quality_engine_.empty() ? nullptr : engineNamed(quality_engine_);
    if (!engine) engine = analysisEngine();
    std::string network;
    auto net                = playsLikeNet(network);
    const bool needs_engine = std::any_of(t.todo.begin(), t.todo.end(), [](const auto& todo) { return todo.review; });
    if (needs_engine && !engine) {
        v.said = TR("No engine to analyse with: add one on the Engines page.");
        return;
    }
    std::vector<QualityJob::Game> games;
    for (const auto& todo : t.todo) {
        const auto& ref = ask.games[todo.game];
        QualityJob::Game g;
        g.snapshot = ref.source < ask.sources.size() ? ask.sources[ref.source] : nullptr;
        g.id       = ref.id;
        g.key      = todo.key;
        g.plies    = todo.plies;
        g.review   = todo.review;
        g.maia     = todo.maia;
        g.opponent = todo.opponent;
        games.push_back(std::move(g));
    }
    // One analysis for the three places: the games of another place join the one under way.
    if (quality_job_ && !quality_job_->done()) {
        quality_job_->add(std::move(games));
        if (quality_job_place_ != v.place) quality_job_place_ = trf("{} and {}", quality_job_place_, v.place);
        return;
    }
    const auto [at_once, processes] = queueCores();
    QualityJob::Setup s;
    if (engine) s.engine = *engine;
    s.settings         = board_.settings.analysis;
    s.budget           = quality_budget_;
    s.at_once          = at_once;
    s.processes        = processes;
    s.analyses         = storage_.root() / "analyses";
    s.known            = reviewKnown();
    s.second_lines     = [](const ReplayGame& game) { return secondLines(game, false); };
    s.net              = std::move(net);
    s.network          = network;
    s.maia_threads     = std::max(1, at_once * processes);
    quality_job_       = std::make_unique<QualityJob>(std::move(s), std::move(games));
    quality_job_place_ = v.place;
    quality_job_seen_  = 0;
}

void App::pollMoveQuality() {
    if (!quality_job_) return;
    // Fair play (R17): nothing during a live game; the Board's own analysis has the machine first.
    quality_job_->poll(liveGameOn() || aidsLocked(), board_.analysing || board_.reviewing());
    const auto p = quality_job_->progress();
    if (p.version != quality_job_seen_) {
        quality_version_ += p.version - quality_job_seen_;
        quality_job_seen_ = p.version;
    }
    if (quality_job_->done()) {
        Console::instance().add(
            trf("{} analysed: {} by the engine, {} sides read by Maia-3.", quality_job_place_, p.analysed, p.read));
        quality_job_.reset();
        ++quality_version_;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The table

void App::drawQualityTable(QualityView& v, const std::vector<QualityLine>& lines, const char* points_head,
                           bool plays_like, const std::function<void(uint32_t)>& dossier) {
    const auto& t = v.read->table;
    if (lines.empty()) {
        ImGui::TextDisabled("%s", TR("No player."));
        return;
    }
    v.row           = std::min(v.row, lines.size() - 1);
    const bool keys = keyboard::plain();
    if (keys) {
        const auto id = ImGui::GetID("##quality_keys");
        for (const auto key : {ImGuiKey_UpArrow, ImGuiKey_DownArrow}) ImGui::SetKeyOwner(key, id);
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) v.row = std::min(v.row + 1, lines.size() - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && v.row > 0) --v.row;
        if (ImGui::IsKeyPressed(ImGuiKey_D, false) && dossier) {
            dossier(lines[v.row].subject);
            return;
        }
    }
    const int columns    = plays_like ? 9 : 8;
    constexpr auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingFixedFit;
    std::optional<uint32_t> open;
    if (const ui::Table table("##quality_table", columns, flags); table) {
        ImGui::TableSetupColumn(TR("Pl."), ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn(TR("Player"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(points_head, ImGuiTableColumnFlags_WidthFixed, px(56));
        ImGui::TableSetupColumn(TR("Analysed"), ImGuiTableColumnFlags_WidthFixed, px(70));
        ImGui::TableSetupColumn(TR("Accuracy"), ImGuiTableColumnFlags_WidthFixed, px(70));
        ImGui::TableSetupColumn(TR("Loss"), ImGuiTableColumnFlags_WidthFixed, px(48));
        ImGui::TableSetupColumn(TR("Agreement"), ImGuiTableColumnFlags_WidthFixed, px(76));
        ImGui::TableSetupColumn(TR("?? /100"), ImGuiTableColumnFlags_WidthFixed, px(58));
        if (plays_like) ImGui::TableSetupColumn(TR("Plays like"), ImGuiTableColumnFlags_WidthFixed, px(128));
        ImGui::TableHeadersRow();
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const auto& line = lines[i];
            if (line.subject >= t.players.size()) continue;
            const auto& p = t.players[line.subject];
            const auto& f = p.figures;
            const ui::Id rid(static_cast<int>(i));
            ImGui::TableNextRow();
            if (i == v.row)
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, ImGui::GetColorU32(ImGuiCol_HeaderHovered));
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", line.rank.c_str());
            ImGui::TableNextColumn();
            const auto& name = line.subject < v.names.size() ? v.names[line.subject] : std::string("?");
            if (ImGui::Selectable(name.c_str(), false)) {
                v.row = i;
                open  = line.subject;
            }
            tipHere(TR("Their dossier (D): their moves over all their games, with “Plays like”."));
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(line.points.c_str());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", trf("{} of {}", f.games, p.games).c_str());
            tipHere(
                trf("{} of their {} games analysed: {} reviewed by an engine, {} from their own evaluations "
                    "([%eval]).",
                    f.games, p.games, f.from_reviews, f.from_evals));
            ImGui::TableNextColumn();
            if (f.accuracy) {
                ImGui::PushFont(ui::titleFont(), 0.0f);
                ImGui::TextUnformatted(accuracyText(f.accuracy).c_str());
                ImGui::PopFont();
            } else {
                ImGui::TextDisabled("%s", dash().c_str());
            }
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(lossText(f.average_loss).c_str());
            ImGui::TableNextColumn();
            if (f.agreement)
                ImGui::TextUnformatted(shareText(f.agreement).c_str());
            else
                ImGui::TextDisabled("%s", dash().c_str());
            if (!f.agreement && f.games > 0)
                tipHere(
                    TR("Their games' own evaluations give no engine's move: the agreement needs an engine's "
                       "analysis."));
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(f.blunders ? i18n::decimalText(*f.blunders, 1).c_str() : dash().c_str());
            if (plays_like) {
                ImGui::TableNextColumn();
                const auto shown = shownClass(p);
                if (shown.estimate) {
                    ImGui::TextDisabled("%s", estimateText(*shown.estimate).c_str());
                    tipHere(trf("{}, {}, on {} games.", estimateText(*shown.estimate), scaleText(shown.speed),
                                shown.estimate->games) +
                            "\n\n" + playsLikeMethod());
                } else if (shown.tally && shown.tally->games + shown.tally->waiting >= study::plays_like::MIN_GAMES) {
                    ImGui::TextDisabled("…");
                    tipHere(v.read->ask->network.empty()
                                ? std::string(TR("Maia-3's 5M reads their moves for it: its download is in their "
                                                 "dossier (D), and on the Play page."))
                                : trn("{} game to read by Maia-3: the analysis reads them first.",
                                      "{} games to read by Maia-3: the analysis reads them first.",
                                      static_cast<uint64_t>(shown.tally->waiting), shown.tally->waiting));
                } else {
                    ImGui::TextDisabled("%s", dash().c_str());
                    tipHere(trf("Too few games: {} at a slower clock, {} in blitz; 20 of one are needed.",
                                p.plays_like[1].games + p.plays_like[1].waiting,
                                p.plays_like[0].games + p.plays_like[0].waiting));
                }
            }
        }
    }
    if (open && dossier) dossier(*open);
}

// ---------------------------------------------------------------------------------------------------------------------
// "Their analysed games": what is analysed, and the analysis

void App::drawQualityJob(QualityView& v) {
    if (!v.read) return;
    const auto& t = v.read->table;
    const ui::Tinted card("##quality_job", ui::ACCENT);
    const ui::TextWrap wrap;
    ImGui::PushFont(ui::titleFont(), 0.0f);
    ImGui::TextUnformatted(TR("Their analysed games"));
    ImGui::PopFont();
    ImGui::TextDisabled("%s", TR("“Their moves” needs analysed games. What is analysed already serves first: the "
                                 "reviews made on the Board (and by the queues), then the games' own evaluations "
                                 "([%eval], Lichess's analysis and broadcasts), said apart. The rest is analysed "
                                 "here."));
    // What is analysed.
    const int not_yet = t.games - t.reviewed - t.from_evals;
    ImGui::TextUnformatted(
        trf("{} · {} reviewed · {} from their own evaluations · {} not analysed yet",
            trn("{} game", "{} games", static_cast<uint64_t>(t.games), ui::exactCount(static_cast<uint64_t>(t.games))),
            t.reviewed, t.from_evals, std::max(0, not_yet))
            .c_str());
    tipHere(TR("Their own evaluations: the [%eval] a game carries on 9 of its 10 moves at least (Lichess's analysis, "
               "a broadcast's, a ChessBase PGN's), read as the Review tab reads them. Games someone asked Lichess to "
               "analyse are often their worse ones: on Lichess's games, 0.7 to 3.8 points of accuracy below their "
               "others. A figure read from them alone flatters nobody.") +
            (t.partial_evals > 0 ? "\n\n" + trn("{} game has evaluations on some moves only: it is analysed by the "
                                                "engine, its own evaluations left aside.",
                                                "{} games have evaluations on some moves only: they are analysed by "
                                                "the engine, their own evaluations left aside.",
                                                static_cast<uint64_t>(t.partial_evals), t.partial_evals)
                                 : std::string()));
    if (t.left_out > 0)
        ImGui::TextDisabled("%s", trn("{} game left out: being played, without moves, or of another variant.",
                                      "{} games left out: being played, without moves, or of another variant.",
                                      static_cast<uint64_t>(t.left_out), t.left_out)
                                      .c_str());

    const auto [at_once, processes] = queueCores();
    const int cores                 = std::max(1, at_once * processes);
    const auto engineName           = [&]() -> std::string {
        const EngineEntry* e = quality_engine_.empty() ? nullptr : engineNamed(quality_engine_);
        if (!e) e = analysisEngine();
        return e ? e->name : std::string(TR("no engine"));
    };
    const char* times[] = {TR("0.3 s a move"), TR("1.3 s a move"), TR("5 s a move")};

    // The analysis under way: its two parts, Pause, Cancel.
    if (quality_job_) {
        const auto p = quality_job_->progress();
        ImGui::Dummy(ImVec2(0, px(2)));
        ImGui::TextUnformatted(trf("Analysing {}", quality_job_place_).c_str());
        const ui::StyleColor bar(ImGuiCol_PlotHistogram, ui::ACCENT);
        const float bar_w = std::min(px(480), ImGui::GetContentRegionAvail().x);
        // Each part: what it did, its bar under it.
        if (p.to_read > 0) {
            ImGui::TextDisabled("%s", trf("“Plays like”: {} of {} sides read by Maia-3{}", p.read, p.to_read,
                                          p.readDone() ? std::string(TR(" · ready")) : std::string())
                                          .c_str());
            const float f = static_cast<float>(p.read + p.unread) / static_cast<float>(std::max(1, p.to_read));
            ImGui::ProgressBar(f, ImVec2(bar_w, px(8)), "");
        }
        if (p.to_analyse > 0) {
            ImGui::TextDisabled(
                "%s", trf("Analysis: {} / {}{}", p.analysed, p.to_analyse,
                          p.readDone() || p.to_read == 0 ? std::string() : std::string(TR(" · after Maia-3's part")))
                          .c_str());
            const float f = static_cast<float>((p.analysed + p.failed + p.under_way) /
                                               static_cast<double>(std::max(1, p.to_analyse)));
            ImGui::ProgressBar(f, ImVec2(bar_w, px(8)), "");
        }
        std::string state;
        if (!p.error.empty())
            state = trf("Stopped: {}", p.error);
        else if (p.held)
            state = TR("Waiting while one of your games is played on Lichess.");
        else if (p.paused)
            state = TR("Paused.");
        else
            state = trf("About {} left · {} cores.", ui::formatDuration(p.seconds_left), cores);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", state.c_str());
        ImGui::SameLine();
        if (p.error.empty() &&
            ImGui::SmallButton(quality_job_->paused() ? TR("Resume##quality") : TR("Pause##quality")))
            quality_job_->setPaused(!quality_job_->paused());
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Cancel##quality"))) {
            quality_job_->stop();
            quality_job_.reset();
            ++quality_version_;
        }
        if (!p.error.empty())
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                               TR("Cancel, then change the engine and start again: what is done stays."));
        ImGui::TextDisabled("%s", TR("The tables fill as the games come; the analyses stay, one per game, as the "
                                     "reviews do."));
        if (quality_job_ && p.error.empty() && !t.todo.empty() &&
            quality_job_place_.find(v.place) == std::string::npos) {
            if (ImGui::SmallButton(trn("Add its {} game to it", "Add its {} games to it",
                                       static_cast<uint64_t>(t.todo.size()), t.todo.size())
                                       .c_str()))
                startQualityJob(v);
        }
        return;
    }

    // What is left, offered.
    if (t.todo.empty()) {
        ImGui::TextDisabled("%s", TR("Every game here is analysed."));
        return;
    }
    int reviews = 0, reads = 0;
    for (const auto& todo : t.todo) {
        reviews += todo.review ? 1 : 0;
        reads += todo.maia[0] || todo.maia[1] ? 1 : 0;
    }
    const double engine_s = static_cast<double>(t.plies_to_review + static_cast<uint64_t>(reviews)) *
                            qualitySecondsPerPosition(quality_budget_) / cores;
    const double maia_s   = static_cast<double>(t.plies_to_read) * MAIA_SECONDS_PER_MOVE / cores;
    std::string offer;
    if (reviews > 0)
        offer = trf("{} · {}, {}, {} cores · about {}",
                    trn("Analyse the {} game that is not", "Analyse the {} games that are not",
                        static_cast<uint64_t>(reviews), ui::exactCount(static_cast<uint64_t>(reviews))),
                    engineName(), times[std::clamp(quality_budget_, 0, QUALITY_BUDGETS - 1)], cores,
                    ui::formatDuration(engine_s + maia_s));
    else
        offer = trf("{} · Maia-3 5M, {} cores · about {}",
                    trn("Read {} game for “Plays like”", "Read {} games for “Plays like”", static_cast<uint64_t>(reads),
                        ui::exactCount(static_cast<uint64_t>(reads))),
                    cores, ui::formatDuration(maia_s));
    {
        const ui::Card box("##quality_offer");
        const ui::TextWrap box_wrap;
        ImGui::TextUnformatted(offer.c_str());
        if (reviews > 0 && reads > 0)
            ImGui::TextDisabled("%s", trn("“Plays like” first: Maia-3 reads {} game, about {}; then the engine.",
                                          "“Plays like” first: Maia-3 reads {} games, about {}; then the engine.",
                                          static_cast<uint64_t>(reads), ui::exactCount(static_cast<uint64_t>(reads)),
                                          ui::formatDuration(maia_s))
                                          .c_str());
        const bool enter = keyboard::plain() && keyboard::enterPressed();
        if (ui::primaryButton(fmt::format("{} · {}###quality_start", TR("Start"), TR("Enter")).c_str()) || enter)
            startQualityJob(v);
        ImGui::SameLine();
        if (ImGui::SmallButton(v.settings ? TR("Done##quality_settings") : TR("Change the engine or the time…")))
            v.settings = !v.settings;
        if (v.settings) {
            // In place, no box: the engine of the library, the time a move.
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(TR("Engine"));
            ImGui::SameLine();
            ImGui::SetNextItemWidth(px(220));
            if (ImGui::BeginCombo("##quality_engine", engineName().c_str())) {
                for (const auto& e : engines_) {
                    const bool chosen = e.name == engineName();
                    if (ImGui::Selectable(e.name.c_str(), chosen)) quality_engine_ = e.name;
                }
                ImGui::EndCombo();
            }
            ImGui::SameLine(0, px(16));
            ImGui::TextUnformatted(TR("Time"));
            for (int b = 0; b < QUALITY_BUDGETS; ++b) {
                ImGui::SameLine();
                if (ui::chip(times[b], quality_budget_ == b, fmt::format("##quality_budget{}", b).c_str()))
                    quality_budget_ = b;
                tipHere(trf(
                    "The review's passes up to {} nodes a position, one core each: its last pass about {} s "
                    "on a core of a thousand nodes a millisecond, the passes before it a third more. The "
                    "Board's review at the same nodes gives the same analysis.",
                    ui::exactCount(qualityNodes(b)), i18n::decimalText(static_cast<double>(qualityNodes(b)) / 1e6, 1)));
            }
        }
        if (!v.said.empty()) ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", v.said.c_str());
    }
    if (v.read->ask->network.empty() && std::any_of(t.players.begin(), t.players.end(), enoughForPlaysLike))
        ImGui::TextDisabled("%s", TR("“Plays like” waits for Maia-3's 5M: its download is in a player's dossier "
                                     "(Their moves), and on the Play page."));
}

// ---------------------------------------------------------------------------------------------------------------------
// A crosstable's "Their moves"

void App::drawCrosstableMoves() {
    auto& c       = *crosstable_;
    const auto& t = c.table;
    const ui::TopicRegion topic(guide::topics::MovesQuality);
    if (!c.quality) {
        QualityAsk ask;
        ask.sources  = {c.snapshot};
        ask.subjects = t.players.size();
        std::vector<std::string> names;
        for (const auto& p : t.players) names.push_back(p.elo > 0 ? trf("{} ({})", p.name, p.elo) : p.name);
        for (const auto& g : t.games) {
            if (g.ref == UINT64_MAX || g.source != 0 || g.live) continue;
            QualityGameRef ref;
            ref.id         = static_cast<study::GameId>(g.ref);
            ref.subject[0] = g.white == study::NO_PLAYER ? NO_SUBJECT : g.white;
            ref.subject[1] = g.black == study::NO_PLAYER ? NO_SUBJECT : g.black;
            ask.games.push_back(ref);
        }
        c.quality = qualityView(trf("the games of {}", c.title), std::move(names), std::move(ask));
    }
    auto& v = *c.quality;
    followQuality(v);
    if (!v.read) {
        if (!v.said.empty()) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", v.said.c_str());
            return;
        }
        const auto& state = v.reading->state();
        const auto total  = std::max<uint64_t>(state.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(state.done.load()) / static_cast<float>(total), ImVec2(px(360), 0),
                           TR("Reading their games and their analyses…"));
        return;
    }
    if (c.quality_start) {  // Ctrl+K's "Analyse the games of this tournament"
        c.quality_start = false;
        startQualityJob(v);
    }
    const auto& table = v.read->table;
    std::vector<QualityLine> lines;
    for (const auto& row : t.rows) {
        QualityLine l;
        l.subject = row.player;
        l.rank    = row.place_from == row.place_to ? std::to_string(row.place_from)
                                                   : fmt::format("{}–{}", row.place_from, row.place_to);
        l.points  = pointsText(row.points, row.unknown);
        lines.push_back(std::move(l));
    }
    // "Plays like" only when a player has 20 games of one speed here; else their dossier gives it.
    const bool plays_like = std::any_of(table.players.begin(), table.players.end(), enoughForPlaysLike);
    // The analysis's card under the table, as tall as what it says.
    const float job_lines =
        9.5f + (table.left_out > 0 ? 1.0f : 0.0f) + (v.settings ? 2.0f : 0.0f) + (quality_job_ ? 2.5f : 0.0f);
    const float job_h = ImGui::GetTextLineHeightWithSpacing() * job_lines;
    {
        const ui::Child body("##crosstable_moves",
                             ImVec2(0, std::max(px(120), ImGui::GetContentRegionAvail().y - job_h)));
        drawQualityTable(v, lines, TR("Points"), plays_like, [&](uint32_t p) {
            if (p < t.players.size() && !t.players[p].spellings.empty())
                openDossierOf(*c.snapshot, t.players[p].spellings.front());
        });
        const ui::TextWrap wrap;
        ImGui::TextDisabled("%s", TR("Accuracy: Lichess's formula, as a game's review gives it, the mean of their "
                                     "games'. Loss: the average loss a move, in hundredths of a pawn. Agreement: the "
                                     "share of their moves that are the engine's first choice. ?? /100: their "
                                     "blunders per 100 moves. A click on a name, or D on the line chosen (↑ ↓), opens "
                                     "their dossier."));
        if (!plays_like)
            ImGui::TextDisabled("%s", TR("“Plays like”: from 20 games; their dossier gives it over all their games "
                                         "(D opens it)."));
    }
    drawQualityJob(v);
}

// ---------------------------------------------------------------------------------------------------------------------
// The report's "The quality of the moves"

void App::drawReportQuality() {
    auto& rep     = *db_report_;
    const auto& r = *rep.report;
    if (r.players.empty() || !rep.snapshot) return;
    if (!rep.quality) {
        std::vector<std::string> names;
        for (std::size_t i = 0; i < r.players.size() && i < quality_rule::MOST_PLAYERS; ++i)
            names.push_back(r.players[i].name);
        auto v   = std::make_unique<QualityView>();
        v->place = trf("the games of the most present players of “{}”", rep.name);
        v->names = names;
        v->make  = [snap = rep.snapshot, ids = rep.ids, names](const std::atomic<bool>& cancel) {
            // Their games among the report's: those where one of them plays, by the names as written.
            QualityAsk ask;
            ask.sources      = {snap};
            ask.subjects     = names.size();
            const auto count = ids && !ids->empty() ? ids->size() : static_cast<std::size_t>(snap->games());
            for (std::size_t i = 0; i < count; ++i) {
                if ((i & 0xFFF) == 0 && cancel.load(std::memory_order_relaxed)) break;
                const study::GameId id = ids && !ids->empty() ? (*ids)[i] : static_cast<study::GameId>(i);
                if (id >= snap->games() || snap->deleted(id)) continue;
                const auto row = snap->row(id);
                QualityGameRef ref;
                ref.id = id;
                for (std::size_t s = 0; s < names.size(); ++s) {
                    if (row.white == names[s]) ref.subject[0] = static_cast<uint32_t>(s);
                    if (row.black == names[s]) ref.subject[1] = static_cast<uint32_t>(s);
                }
                if (ref.subject[0] != NO_SUBJECT || ref.subject[1] != NO_SUBJECT) ask.games.push_back(ref);
            }
            return ask;
        };
        rep.quality = std::move(v);
    }
    auto& v = *rep.quality;
    followQuality(v);
    const ui::TopicRegion topic(guide::topics::MovesQuality);
    const ui::Card card("report_quality");
    const ui::TextWrap wrap;
    ImGui::TextUnformatted(TR("The quality of the moves"));
    if (!v.read) {
        const auto& state = v.reading->state();
        const auto total  = std::max<uint64_t>(state.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(state.done.load()) / static_cast<float>(total), ImVec2(px(360), 0),
                           TR("Reading their games and their analyses…"));
        return;
    }
    if (rep.quality_start) {  // Ctrl+K's "Analyse the games of this filter"
        rep.quality_start = false;
        startQualityJob(v);
    }
    const auto& table = v.read->table;
    ImGui::TextDisabled("%s", trf("Its {} most present players, over {} of its games.", v.names.size(),
                                  ui::exactCount(static_cast<uint64_t>(table.games)))
                                  .c_str());
    std::vector<QualityLine> lines;
    for (std::size_t s = 0; s < v.names.size(); ++s) {
        QualityLine l;
        l.subject = static_cast<uint32_t>(s);
        l.rank    = std::to_string(s + 1);
        l.points  = s < table.players.size() ? ui::exactCount(static_cast<uint64_t>(table.players[s].games)) : "";
        lines.push_back(std::move(l));
    }
    drawQualityTable(v, lines, TR("Games"), true, [&](uint32_t s) {
        if (s >= v.names.size() || !rep.snapshot) return;
        study::DossierSubject subject;
        subject.name = v.names[s];
        openDossier(std::move(subject));
    });
    ImGui::TextDisabled("%s",
                        TR("Accuracy: Lichess's formula, as a game's review gives it, the mean of their games'. "
                           "Loss: the average loss a move, in hundredths of a pawn. Agreement: the share of their "
                           "moves that are the engine's first choice. ?? /100: their blunders per 100 moves. "
                           "“Plays like”: from 20 games of one speed."));
    drawQualityJob(v);
}

// ---------------------------------------------------------------------------------------------------------------------
// The dossier's "Their moves" (Alt+5)

void App::drawPlaysLike(const QualityPlayer& p) {
    const ui::Tinted card("##plays_like", ui::ACCENT);
    const ui::TextWrap wrap;
    const ui::TopicRegion topic(guide::topics::PlaysLike);
    ImGui::PushFont(ui::titleFont(), 0.0f);
    ImGui::TextUnformatted(TR("“Plays like”: an estimate, not a measure"));
    ImGui::PopFont();
    bool any = false;
    for (std::size_t k = 0; k < 2; ++k) {
        const auto speed = k == 0 ? study::PlaysLikeClass::Blitz : study::PlaysLikeClass::Slow;
        const auto e     = p.plays_like[k].estimate(speed);
        if (!e) continue;
        any = true;
        ImGui::PushFont(ui::titleFont(), ImGui::GetFontSize() * 1.35f);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", estimateText(*e).c_str());
        ImGui::PopFont();
        tipHere(playsLikeMethod());
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", trn("{}, on {} game", "{}, on {} games", static_cast<uint64_t>(e->games),
                                      scaleText(speed), ui::exactCount(static_cast<uint64_t>(e->games)))
                                      .c_str());
    }
    const bool network = !playsLikeNetworkId(storage_.root()).empty();
    for (std::size_t k = 0; k < 2; ++k) {
        const auto& tally = p.plays_like[k];
        const auto speed  = k == 0 ? study::PlaysLikeClass::Blitz : study::PlaysLikeClass::Slow;
        if (tally.waiting > 0 && network && tally.games + tally.waiting >= study::plays_like::MIN_GAMES)
            ImGui::TextDisabled("%s", trn("{} game {} to read by Maia-3: the analysis below reads them first.",
                                          "{} games {} to read by Maia-3: the analysis below reads them first.",
                                          static_cast<uint64_t>(tally.waiting), tally.waiting, clockText(speed))
                                          .c_str());
        if (tally.unrated > 0)
            ImGui::TextDisabled("%s", trn("{} game {} without their opponent's rating: left out (Maia-3 reads a move "
                                          "with both players' ratings).",
                                          "{} games {} without their opponent's rating: left out (Maia-3 reads a "
                                          "move with both players' ratings).",
                                          static_cast<uint64_t>(tally.unrated), tally.unrated, clockText(speed))
                                          .c_str());
    }
    if (!any) {
        const int slow = p.plays_like[1].games + p.plays_like[1].waiting;
        const int fast = p.plays_like[0].games + p.plays_like[0].waiting;
        if (slow < study::plays_like::MIN_GAMES && fast < study::plays_like::MIN_GAMES)
            ImGui::TextUnformatted(trf("Too few games: {} at a slower clock, {} in blitz; 20 of one speed are "
                                       "needed.",
                                       slow, fast)
                                       .c_str());
    }
    if (!network && enoughForPlaysLike(p)) {
        ImGui::TextUnformatted(trf("Their games can give it: {} at a slower clock, {} in blitz.",
                                   p.plays_like[1].waiting, p.plays_like[0].waiting)
                                   .c_str());
        // The 5M offered in place, never downloaded by itself: the Play page's download.
        if (const auto* set = maia3Catalogue()) {
            const catalogue::NetworkFile* five = nullptr;
            for (const auto& f : set->files)
                if (f.asset == PLAYS_LIKE_FILE) five = &f;
            if (!five) five = maia3Default(*set);
            ImGui::TextUnformatted(trf("Maia-3's {} reads their moves for it: {} MB from {}, {}, checked on arrival; "
                                       "never shipped with the program.",
                                       five ? five->model : std::string("5M"),
                                       five ? (five->size + 500000) / 1000000 : 21, set->source(), set->licence)
                                       .c_str());
            drawMaia3Download(five, false);
        }
    }
    ImGui::TextDisabled("%s", playsLikeMethod().c_str());
    if (p.too_fast > 0 || p.not_read > 0)
        ImGui::TextDisabled("%s", trf("Not read: {} bullet or correspondence games, {} from a position of their own "
                                      "or shorter than 30 moves of the two sides.",
                                      p.too_fast, p.not_read)
                                      .c_str());
}

void App::drawDossierMoves() {
    auto& d       = *dossier_;
    const auto& r = *d.report;
    const ui::TopicRegion topic(guide::topics::MovesQuality);
    if (!d.quality && r.dossier) {
        const auto& dossier = *r.dossier;
        QualityAsk ask;
        ask.subjects = 1;
        for (const auto& s : dossier.sources) ask.sources.push_back(s.snapshot);
        for (const auto& g : dossier.games) {
            if (g.online()) continue;  // the databases' games, as their style
            QualityGameRef ref;
            ref.source                   = g.source;
            ref.id                       = g.id;
            ref.subject[g.white ? 0 : 1] = 0;
            ask.games.push_back(ref);
        }
        d.quality = qualityView(trf("the games of {}", d.subject.name), {d.subject.name}, std::move(ask));
    }
    if (!d.quality) return;
    auto& v = *d.quality;
    followQuality(v);
    const ui::TextWrap wrap;
    if (!v.read) {
        if (!v.said.empty()) {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s", v.said.c_str());
            return;
        }
        const auto& state = v.reading->state();
        const auto total  = std::max<uint64_t>(state.total.load(), 1);
        ImGui::ProgressBar(static_cast<float>(state.done.load()) / static_cast<float>(total), ImVec2(px(360), 0),
                           TR("Reading their games and their analyses…"));
        return;
    }
    const auto& table = v.read->table;
    if (table.players.empty()) return;
    const auto& p = table.players.front();
    const auto& f = p.figures;
    std::optional<std::size_t> opened;  // a game of "See them"

    if (ImGui::BeginTable("##dossier_moves", 2, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("##left", ImGuiTableColumnFlags_WidthStretch, 1.15f);
        ImGui::TableSetupColumn("##right", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        {
            const ui::Card card("dossier_moves_card");
            const ui::TextWrap card_wrap;
            ImGui::PushFont(ui::titleFont(), 0.0f);
            ImGui::TextUnformatted(trn("Their moves · {} analysed game", "Their moves · {} analysed games",
                                       static_cast<uint64_t>(f.games), ui::exactCount(static_cast<uint64_t>(f.games)))
                                       .c_str());
            ImGui::PopFont();
            if (f.games == 0) {
                ImGui::TextDisabled("%s", TR("None of their games is analysed yet: the analysis is below."));
            } else {
                ImGui::TextUnformatted(trf("Accuracy {} · average loss {} · agreement {} · {} blunders per 100 moves",
                                           accuracyText(f.accuracy), lossText(f.average_loss), shareText(f.agreement),
                                           f.blunders ? i18n::decimalText(*f.blunders, 1) : dash())
                                           .c_str());
                tipHere(
                    trf("Over {} of their moves: {} games reviewed by an engine, {} from their own evaluations. "
                        "The agreement over the {} moves an engine's analysis gives its move for.",
                        ui::exactCount(static_cast<uint64_t>(f.moves)), f.from_reviews, f.from_evals,
                        ui::exactCount(static_cast<uint64_t>(f.agreement_moves))));
                if (f.games < 20)
                    ImGui::TextDisabled("%s", trn("{} game: hints, not trends.", "{} games: hints, not trends.",
                                                  static_cast<uint64_t>(f.games), f.games)
                                                  .c_str());
                // Where their errors fall: a line each, its cells with their counts at the cursor.
                ImGui::Dummy(ImVec2(0, px(4)));
                ImGui::PushFont(ui::titleFont(), 0.0f);
                ImGui::TextUnformatted(TR("Where their errors fall"));
                ImGui::PopFont();
                const auto line = [&](const char* what, const std::string& rule) {
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("%s", what);
                    tipHere(rule);
                    ImGui::SameLine(px(170));
                };
                line(TR("By phase"), TR("The phases as the review splits a game: the middlegame from the first "
                                        "capture of a piece or the end of development, the endgame once few pieces "
                                        "are left."));
                cellChip(TR("opening"), f.phase[0]);
                ImGui::SameLine();
                cellChip(TR("middlegame"), f.phase[1]);
                ImGui::SameLine();
                cellChip(TR("endgame"), f.phase[2]);
                line(TR("By the position"),
                     TR("Sharp: one move holds, or the evaluation swings from one depth to the next; calm: several "
                        "hold (the Review tab's difficulty). Measured where the Board's review measured how hard "
                        "the game was."));
                if (f.sharp_games > 0) {
                    cellChip(TR("sharp"), f.sharpness[0]);
                    ImGui::SameLine();
                    cellChip(TR("calm"), f.sharpness[1]);
                    ImGui::SameLine();
                    ImGui::TextDisabled(
                        "%s",
                        trn("on {} game", "on {} games", static_cast<uint64_t>(f.sharp_games), f.sharp_games).c_str());
                } else {
                    ImGui::TextDisabled("%s", TR("measured on the Board's reviews only: none of these yet"));
                }
                line(TR("Against"), trf("Players rated {} points or more below them, or above them, in the game.",
                                        quality_rule::STRONGER));
                cellChip(TR("weaker"), f.weaker);
                ImGui::SameLine();
                cellChip(TR("stronger"), f.stronger);
                line(TR("When they are"),
                     trf("Their evaluation before the move: winning from +{}, losing from −{}, equal between −{} and "
                         "+{}; the positions between are in neither.",
                         i18n::decimalText(quality_rule::WINNING / 100, 2),
                         i18n::decimalText(quality_rule::WINNING / 100, 2),
                         i18n::decimalText(quality_rule::EQUAL / 100, 2),
                         i18n::decimalText(quality_rule::EQUAL / 100, 2)));
                cellChip(TR("winning"), f.standing[0]);
                ImGui::SameLine();
                cellChip(TR("equal"), f.standing[1]);
                ImGui::SameLine();
                cellChip(TR("losing"), f.standing[2]);
                // What they cost them.
                ImGui::Dummy(ImVec2(0, px(4)));
                // The points in the plural their number asks: whole ones by themselves; with a half (1½), as 2,
                // which most languages say of a fraction (Russian's « очка »); a half alone in a message of its own.
                const auto whole  = static_cast<uint64_t>(std::floor(f.points_lost + 1e-9));
                const bool half   = f.points_lost - static_cast<double>(whole) > 0.25;
                const auto points = half && whole == 0
                                        ? std::string(TR("½ point"))
                                        : trn("{} point", "{} points", half ? 2 : whole, pointsText(f.points_lost));
                ImGui::TextUnformatted(trn("What they cost them: {} over {} game, winning positions drawn ({}) or "
                                           "lost ({}).",
                                           "What they cost them: {} over {} games, winning positions drawn ({}) or "
                                           "lost ({}).",
                                           static_cast<uint64_t>(f.games), points,
                                           ui::exactCount(static_cast<uint64_t>(f.games)), f.drawn, f.lost)
                                           .c_str());
                tipHere(
                    trf("A winning position: +{} or more for them before one of their moves. Of {} games where "
                        "they had one, {} drawn and {} lost; a game opens at the move that gave back the most "
                        "from a winning position.",
                        i18n::decimalText(quality_rule::WINNING / 100, 2), f.winning, f.drawn, f.lost));
                if (!f.slipped.empty()) {
                    ImGui::SameLine();
                    if (ImGui::SmallButton(v.see_cost ? TR("Hide them") : TR("See them"))) v.see_cost = !v.see_cost;
                }
                if (v.see_cost && !f.slipped.empty()) {
                    const auto& ask = *v.read->ask;
                    for (std::size_t k = 0; k < f.slipped.size() && k < 40; ++k) {
                        const auto& [game, ply] = f.slipped[k];
                        const auto& ref         = ask.games[game];
                        const auto& snap        = ask.sources[ref.source];
                        if (!snap) continue;
                        const auto row = snap->row(ref.id);
                        const ui::Id rid(static_cast<int>(k));
                        const auto text = trf("{} – {} · {} · move {}", row.white, row.black,
                                              row.result == '='   ? std::string("½-½")
                                              : row.result == '1' ? std::string("1-0")
                                                                  : std::string("0-1"),
                                              ply / 2 + 1);
                        if (ImGui::Selectable(text.c_str())) opened = k;
                    }
                }
            }
        }
        ImGui::TableNextColumn();
        drawPlaysLike(p);
        {
            const ui::Card card("dossier_moves_never");
            const ui::TextWrap card_wrap;
            ImGui::PushFont(ui::titleFont(), 0.0f);
            ImGui::TextUnformatted(TR("Statistics, never a suspicion"));
            ImGui::PopFont();
            ImGui::TextDisabled("%s", TR("The agreement with an engine depends on the engine, its time and the kind of "
                                         "positions: it is shown, never interpreted. These figures prove nothing about "
                                         "how a game was played; the guide (F1) says why. Nothing of an online game in "
                                         "progress is read."));
        }
        ImGui::EndTable();
    }
    if (opened) {
        // On the Board, these games as its list, each at its move.
        const auto& ask = *v.read->ask;
        auto all        = std::make_shared<std::vector<BoardOrigin::Listed>>();
        auto found      = std::make_shared<std::vector<study::SearchHit>>();
        for (const auto& [game, ply] : f.slipped) {
            const auto& ref = ask.games[game];
            BoardOrigin::Listed l;
            if (ref.source < d.folders.size()) {
                l.folder = d.folders[ref.source].first;
                l.name   = d.folders[ref.source].second;
            }
            l.snapshot = ask.sources[ref.source];
            l.id       = ref.id;
            all->push_back(std::move(l));
            found->push_back({ref.id, static_cast<uint32_t>(ply), 0});
        }
        std::sort(found->begin(), found->end(), [](const auto& a, const auto& b) { return a.id < b.id; });
        BoardOrigin origin;
        origin.listed    = std::move(all);
        origin.found     = std::move(found);
        origin.list_name = trf("What their errors cost {}", d.subject.name);
        board_origin_    = std::move(origin);
        openListRow(*opened);
        if (board_back_) board_back_->dossier = true;
        d.shown = false;
        return;
    }
    drawQualityJob(v);
}

}  // namespace fcg
