// A position judged by fast games played out from it (#201, mockup M22, board 4): in place of the Board's tabs, as
// the games like this one are; an engine of the library against itself, a number of games at a time control, a few at
// once beside any tournament (which keeps its cores); what the games say as they come in; the games opened as a list,
// kept in a database or the result copied.

#include <algorithm>
#include <ctime>
#include <fstream>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include "app.hpp"
#include "board_text.hpp"
#include "databases.hpp"
#include "engine_lines.hpp"
#include "fast_games.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

struct TimeControl {
    int64_t base_ms, inc_ms;
    const char* label;
};
constexpr TimeControl TIME_CONTROLS[] = {
    {500, 50, "0.5 s + 0.05 s"}, {1000, 100, "1 s + 0.1 s"}, {3000, 300, "3 s + 0.3 s"}, {10000, 100, "10 s + 0.1 s"}};
constexpr int GAME_COUNTS[] = {20, 50, 100, 200, 500};

const char* endingName(EndingKind k) {
    switch (k) {
        case EndingKind::Rook:
            return TR("Rook endgames");
        case EndingKind::Minor:
            return TR("Minor pieces");
        case EndingKind::Queen:
            return TR("Queen endgames");
        case EndingKind::Pawn:
            return TR("Pawn endgames");
        case EndingKind::Mixed:
            return TR("Other endgames");
        default:
            return "";
    }
}

}  // namespace

void App::openFastGames() {
    if (variantRefuses(VariantOff::Analysis)) return;  // fast games of engines from a chess position (#215)
    if (aidsLocked()) {  // fair play (#48)
        boardToast(TR("Locked while one of your games is played on Lichess."));
        return;
    }
    fast_open_    = true;
    alike_open_   = false;
    problem_open_ = false;
}

void App::startFastGames() {
    auto& b = board_;
    if (aidsLocked()) return;
    const EngineEntry* engine = engineNamed(fast_engine_);
    if (!engine) engine = analysisEngine();
    if (!engine) {
        boardToast(TR("The fast games need an engine: add one on the Engines page"));
        return;
    }
    fast_engine_ = engine->name;
    // The Board's analysis stops meanwhile: the games take the cores.
    if (b.analysing) setBoardAnalysis(false);
    FastGames::Setup setup;
    setup.engine   = *engine;
    setup.start    = analysisPosition(b.game, b.chess960, b.ply);
    setup.games    = GAME_COUNTS[std::clamp(fast_count_, 0, 4)];
    const auto tc  = TIME_CONTROLS[std::clamp(fast_time_, 0, 3)];
    setup.base_ms  = tc.base_ms;
    setup.inc_ms   = tc.inc_ms;
    const int free = std::max(1, topology_.logical - tournamentCores());
    setup.at_once  = std::clamp(free / 2, 1, 8);
    setup.threads  = 1;
    fast_games_    = std::make_unique<FastGames>();
    fast_games_->start(std::move(setup));
}

void App::drawFastGamesPanel() {
    const ui::TopicRegion topic(guide::topics::FastGames);
    ImGui::TextUnformatted(TR("Judge the position by fast games"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Escape: the tabs again"));
    if (keyboard::available() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        fast_open_ = false;
        return;
    }
    const bool running = fast_games_ && fast_games_->state().running;
    // The engine, the games, the time control, the cores.
    ImGui::BeginDisabled(running);
    {
        const EngineEntry* engine = engineNamed(fast_engine_);
        if (!engine) engine = analysisEngine();
        const auto label = engine ? trf("{} against itself", engine->name) : std::string(TR("No engine"));
        ImGui::SetNextItemWidth(px(220));
        if (ImGui::BeginCombo("##fast_engine", label.c_str())) {
            for (const auto& e : engines_) {
                if (e.inactive) continue;
                if (ImGui::Selectable(trf("{} against itself", e.name).c_str(), engine && e.name == engine->name))
                    fast_engine_ = e.name;
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(130));
        if (ImGui::BeginCombo("##fast_count",
                              trn("{} game", "{} games", GAME_COUNTS[fast_count_], GAME_COUNTS[fast_count_]).c_str())) {
            for (int i = 0; i < 5; ++i)
                if (ImGui::Selectable(trn("{} game", "{} games", GAME_COUNTS[i], GAME_COUNTS[i]).c_str(),
                                      fast_count_ == i))
                    fast_count_ = i;
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(140));
        if (ImGui::BeginCombo("##fast_time", TIME_CONTROLS[fast_time_].label)) {
            for (int i = 0; i < 4; ++i)
                if (ImGui::Selectable(TIME_CONTROLS[i].label, fast_time_ == i)) fast_time_ = i;
            ImGui::EndCombo();
        }
    }
    ImGui::EndDisabled();
    const int free    = std::max(1, topology_.logical - tournamentCores());
    const int at_once = std::clamp(free / 2, 1, 8);
    const auto cores  = trf("{} games at once, 1 thread each", at_once);
    ui::sameLineOrWrap(cores.c_str());
    ImGui::TextDisabled("%s", cores.c_str());
    ImGui::PushTextWrapPos(0);
    ImGui::TextDisabled("%s", TR("Variety: the first 8 plies drawn among the moves within 0.30 of the best (4 lines), "
                                 "then the engine plays its move on the clock."));
    ImGui::PopTextWrapPos();

    if (!fast_games_) {
        if (ui::primaryButton(TR("Play them · Enter")) || (keyboard::available() && keyboard::enterPressed()))
            startFastGames();
        ImGui::TextDisabled("%s", TR("From the position on the Board. The Board's analysis stops meanwhile; a "
                                     "tournament that starts keeps its cores first."));
        return;
    }
    const auto st      = fast_games_->state();
    const auto& setup  = fast_games_->setup();
    const auto board   = positionBoard(setup.start);
    const auto summary = summarise(st.done, board.fullMoveNumber(), board.sideToMove() == chess::Color::WHITE);
    // How far they are, Stop.
    {
        ImGui::TextUnformatted(trf("{} games of {}", summary.games, setup.games).c_str());
        ImGui::SameLine();
        if (running)
            ImGui::TextDisabled("%s", trf("· {} under way · Escape closes, Stop ends them", st.under_way).c_str());
        else
            ImGui::TextDisabled("%s", TR("· done"));
        ImGui::SameLine();
        if (running ? ImGui::Button(TR("Stop")) : ImGui::Button(TR("Again"))) {
            if (running)
                fast_games_->stop();
            else
                startFastGames();
        }
        if (!st.error.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
            ImGui::TextWrapped("%s", st.error.c_str());
            ImGui::PopStyleColor();
        }
    }
    if (summary.games == 0) return;
    // The bar: White, draws, Black.
    {
        const float w = ImGui::GetContentRegionAvail().x, h = px(22);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        auto* dl       = ImGui::GetWindowDrawList();
        const float n  = static_cast<float>(summary.games);
        const float a = w * summary.white / n, d = w * summary.draws / n;
        const bool light = ui::currentTheme() == ui::Theme::Light;
        dl->AddRectFilled(p, ImVec2(p.x + a, p.y + h),
                          light ? IM_COL32(241, 243, 246, 255) : IM_COL32(230, 232, 236, 255));
        dl->AddRectFilled(ImVec2(p.x + a, p.y), ImVec2(p.x + a + d, p.y + h), IM_COL32(169, 185, 208, 255));
        dl->AddRectFilled(ImVec2(p.x + a + d, p.y), ImVec2(p.x + w, p.y + h), IM_COL32(43, 47, 54, 255));
        dl->AddRect(p, ImVec2(p.x + w, p.y + h), IM_COL32(213, 219, 228, 255));
        const auto pct = [&](int k) { return static_cast<int>(std::lround(100.0 * k / summary.games)); };
        const auto put = [&](float x0, float x1, const std::string& text, ImU32 colour) {
            const auto size = ImGui::CalcTextSize(text.c_str());
            if (x1 - x0 > size.x + px(6))
                dl->AddText(ImVec2((x0 + x1 - size.x) / 2, p.y + (h - size.y) / 2), colour, text.c_str());
        };
        put(p.x, p.x + a, trf("White {} %", pct(summary.white)), IM_COL32(31, 35, 41, 255));
        put(p.x + a, p.x + a + d, trf("draws {} %", pct(summary.draws)), IM_COL32(31, 35, 41, 255));
        put(p.x + a + d, p.x + w, trf("Black {} %", pct(summary.black)), IM_COL32(255, 255, 255, 255));
        ImGui::Dummy(ImVec2(w, h));
    }
    // The figures.
    if (ImGui::BeginTable("##fast_figures", 4, ImGuiTableFlags_SizingStretchSame)) {
        const auto tile = [&](const char* label, const std::string& big, const std::string& small) {
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", label);
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.3f);
            ImGui::TextUnformatted(big.c_str());
            ImGui::PopFont();
            ImGui::TextDisabled("%s", small.c_str());
        };
        tile(TR("White's score"), fmt::format("{:.1f} %", summary.score * 100),
             trf("± {:.0f} (95 %)", summary.margin * 100));
        tile(TR("An endgame reached"), fmt::format("{:.0f} %", 100.0 * summary.endings / summary.games),
             TR("of the games"));
        tile(TR("Length"), fmt::format("{:.0f}", summary.length), TR("moves from the position, on average"));
        tile(TR("White's wins"), summary.win_move > 0 ? trf("at move {:.0f}", summary.win_move) : std::string("–"),
             TR("on average"));
        ImGui::EndTable();
    }
    // By the first moves, and the endgames reached.
    if (ImGui::BeginTable("##fast_more", 2, ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(TR("By the first moves"));
        for (std::size_t i = 0; i < summary.openings.size() && i < 6; ++i) {
            const auto& o = summary.openings[i];
            ImGui::TextUnformatted(localLine(o.moves).c_str());
            ImGui::SameLine(px(150));
            ImGui::TextDisabled("%s", trn("{} game", "{} games", o.games, o.games).c_str());
            ImGui::SameLine(px(240));
            ImGui::TextUnformatted(trf("White {:.0f} %", o.score * 100).c_str());
        }
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(TR("The endgames reached"));
        for (int k = 1; k < 6; ++k) {
            const int n = summary.kinds[static_cast<std::size_t>(k)];
            if (n == 0) continue;
            ImGui::TextUnformatted(endingName(static_cast<EndingKind>(k)));
            ImGui::SameLine(px(170));
            ImGui::TextDisabled("%s", fmt::format("{:.0f} %", 100.0 * n / summary.games).c_str());
        }
        ImGui::EndTable();
    }
    // What to do with them.
    const auto pgn = [&] { return fastGamesPgn(st.done, setup.start, setup.engine.name, setup.base_ms, setup.inc_ms); };
    const auto file = [&]() -> std::filesystem::path {
        const auto dir = storage_.root() / "fast-games";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        const auto path = dir / fmt::format("fast-games-{}.pgn", static_cast<int64_t>(std::time(nullptr)));
        std::ofstream(path, std::ios::binary) << pgn();
        return path;
    };
    ImGui::BeginDisabled(running);
    if (ImGui::Button(TR("Open them as a list"))) {
        fast_open_ = false;
        openBoardPgn(file());
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", TR("Once they are done: Ctrl+← and Ctrl+→ from one game to the next."));
    ImGui::SameLine();
    if (ImGui::Button(TR("Keep them in a database (“Test games”)"))) {
        auto& s = shelf();
        std::optional<std::size_t> index;
        for (std::size_t i = 0; i < s.entries().size(); ++i)
            if (s.entries()[i].name == TR("Test games")) index = i;
        if (!index) index = s.create(TR("Test games"));
        if (s.startImport(*index, file())) boardToast(trf("{} games going into “{}”", summary.games, TR("Test games")));
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(TR("Copy the result"))) {
        std::string text = trf("{} against itself, {} games at {} from {}", setup.engine.name, summary.games,
                               TIME_CONTROLS[std::clamp(fast_time_, 0, 3)].label, board.getFen());
        text += "\n" + trf("White {} · draws {} · Black {} · White's score {:.1f} % ± {:.0f}", summary.white,
                           summary.draws, summary.black, summary.score * 100, summary.margin * 100);
        for (const auto& o : summary.openings)
            text += "\n" + trf("{}: {} games, White {:.0f} %", localLine(o.moves), o.games, o.score * 100);
        ImGui::SetClipboardText(text.c_str());
        boardToast(TR("The result copied"));
    }
    ImGui::PushTextWrapPos(0);
    ImGui::TextDisabled("%s",
                        TR("Played by RookStudio's engine client, beside any tournament: a tournament that starts "
                           "keeps its cores. Stopped, the games finished count; those under way are dropped."));
    ImGui::PopTextWrapPos();
}

}  // namespace fcg
