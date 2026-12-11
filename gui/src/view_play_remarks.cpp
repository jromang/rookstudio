// The opponent's remarks during a game against an engine (#220, mockup M28, Game and Main; point 25 of its decisions):
// the Play page's checkbox, the remarks each move brings (engine_remarks.hpp decides; here the game's state, the
// analysis engine's lines and the clocks are read), the bar under the opponent's name over the board, the game card's
// last three, and Ctrl+K's "Turn its remarks on / off". Never written in the saved game, spoken or sounded.

#include <algorithm>
#include <chrono>
#include <random>
#include <string>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <study/game_tree.hpp>

#include "app.hpp"
#include "engine_play.hpp"
#include "engine_remarks.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "play_rating.hpp"
#include "play_rules.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::mix;
using ui::wrapped;

// A tooltip for the item just drawn, also when it is disabled, its lines wrapped.
void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// The opponent as the bar names it: its name's first word ("Gaia", "Maia").
std::string shortName(const std::string& name) {
    const auto space = name.find(' ');
    return space == std::string::npos ? name : name.substr(0, space);
}

// "12." after White's move, "12…" after Black's.
std::string remarkNumber(const Remark& r) { return fmt::format("{}{}", r.number, r.black ? "…" : "."); }

// Whether a game starts from the usual position: its first four FEN fields.
bool initialStart(const std::string& fen) {
    if (fen.empty()) return true;
    const auto fields = [](const std::string& f) {
        std::string out;
        std::size_t at = 0;
        for (int i = 0; i < 4 && at != std::string::npos; ++i) {
            const auto end = f.find(' ', at);
            out += f.substr(at, end == std::string::npos ? std::string::npos : end - at + 1);
            at = end == std::string::npos ? end : end + 1;
        }
        return out;
    };
    return fields(fen) == fields(std::string(chess::constants::STARTPOS));
}

int userMoves(const ReplayGame& game, bool white) {
    const auto you = white ? chess::Color::WHITE : chess::Color::BLACK;
    return static_cast<int>(
        std::count_if(game.moves.begin(), game.moves.end(), [&](const ReplayMove& m) { return m.mover == you; }));
}

}  // namespace

// ---------------------------------------------------------------------------
// The Play page

void App::drawPlayRemarks(PlaySettings& s, bool& changed, bool counting) {
    const ui::TopicRegion topic(guide::topics::EngineRemarks);
    // Never while one of the user's games is played on Lichess (fair play); locked while "Count this game" applies.
    const bool fair = liveGameOn() != nullptr;
    // The rules (#215): none in a variant, whose facts are not chess's.
    const auto rules_off = remarksOff(s.rules);
    const bool off       = fair || counting || !rules_off.empty();
    bool on              = s.remarks && !off;
    ImGui::BeginDisabled(off);
    bool clicked = ImGui::Checkbox("##play_remarks", &on);
    const char* why =
        fair                 ? TR("Not while one of your games is played on Lichess: fair play.")
        : !rules_off.empty() ? rules_off.c_str()
        : counting
            ? TR("Locked while “Count this game” is ticked: a counted game has no remarks from its opponent.")
            : TR("Its own sentences, no language model: the opening once it is named; a good move of yours "
                 "praised (the only one that holds, a sacrifice that works); its mood when its evaluation "
                 "crosses one or three pawns; a warning when hints are allowed, the piece named, never the move. "
                 "One every three of your moves at most, none while your clock has less than 30 seconds. The "
                 "praise needs the analysis engine: it weighs your moves while you think, one thread.");
    tip(why);
    // Its words beside it, wrapped: a click on them ticks it too.
    ImGui::SameLine(0, ImGui::GetStyle().ItemInnerSpacing.x);
    // One line at 1600 × 1000, so that Play stays in sight with "Count this game" ticked (its tooltip says the rest).
    wrapped(TR("Its remarks during the game: a good move praised, its mood, a warning with hints allowed."));
    if (ImGui::IsItemClicked() && !off) {
        on      = !on;
        clicked = true;
    }
    tip(why);
    ImGui::EndDisabled();
    if (clicked && !off) {
        s.remarks = on;
        changed   = true;
    }
}

bool App::playRemarksLocked() {
    const auto& s = playSettings();
    return s.count && playCountWhy(s, engineNamed(s.engine)) == NotCounted::None;
}

// ---------------------------------------------------------------------------
// The game

bool App::engineGameRemarksOn() const {
    if (!engine_game_ || engine_game_->over) return false;
    const auto& k = engine_game_->kept;
    // Never in a variant's game (#215): its sentences are made from chess's facts.
    return k.settings.remarks && aidLocked(k, PlayAid::Remarks).empty() && !liveGameOn() &&
           !study::lichessVariant(k.variant);
}

void App::pollEngineGameRemarks() {
    auto& g        = *engine_game_;
    const auto& b  = board_;
    const auto& st = b.match_state;
    if (g.waiting || g.over || !b.match || !st.running) return;
    const int ply = static_cast<int>(st.current.moves.size());
    // From the next move on: the moves already played when they were turned on (or the game resumed), or a move taken
    // back, say nothing.
    if (g.remark_ply < 0 || ply < g.remark_ply || !engineGameRemarksOn()) {
        g.remark_ply = ply;
        return;
    }
    if (ply == g.remark_ply) return;
    RemarkGame rg;
    rg.on         = true;
    rg.counted    = g.kept.counted;
    rg.online     = liveGameOn() != nullptr;
    rg.hints      = g.kept.settings.hints && aidLocked(g.kept, PlayAid::Hint).empty();
    rg.user_white = g.kept.white;
    rg.chess960   = g.kept.chess960;
    rg.from_start = !g.kept.chess960 && g.kept.settings.handicap == Handicap::None && initialStart(g.kept.start_fen);
    const int you = g.kept.white ? 0 : 1;
    std::optional<int64_t> clock;
    if (st.timed(you)) clock = st.clockNow(you, std::chrono::steady_clock::now());
    for (int i = g.remark_ply; i < ply; ++i) {
        // The analysis engine's lines of the position the user's move was played in, its whole search (#209's).
        std::span<const AnalysisLine> lines;
        if (g.hint && g.hint->whole() && g.hint->position() == analysisPosition(st.current, b.chess960, i))
            lines = g.hint->lines();
        const auto moment = remarkMoment(rg, st.current, i, st.engine_cp, lines, st.tactics, clock);
        (void)remarkFor(moment, g.kept.remarks);
    }
    g.remark_ply = ply;
}

float App::engineRemarkHeight() const {
    if (!engine_game_ || engine_game_->waiting || !board_.watching || !engineGameRemarksOn() || !boardStrips())
        return 0.0f;
    return std::ceil(ImGui::GetTextLineHeight() + px(14) + ImGui::GetStyle().ItemSpacing.y);
}

void App::drawEngineRemark(float size, chess::Color side, bool shown) {
    const float h = engineRemarkHeight();
    if (h <= 0.0f) return;
    const auto& g = *engine_game_;
    if ((side == chess::Color::WHITE) == g.kept.white) return;  // under the opponent's name only
    const ui::TopicRegion topic(guide::topics::EngineRemarks);
    const float bar   = boardBarSpace(size);
    const float box_h = h - ImGui::GetStyle().ItemSpacing.y;
    const ImVec2 p    = ImGui::GetCursorScreenPos();
    const auto& game  = board_.match_state.current;
    const auto* r     = shownRemark(g.kept.remarks, userMoves(game, g.kept.white));
    // Its room is kept for the whole game, so that the board does not move when a remark comes and goes.
    ImGui::Dummy(ImVec2(size + bar, box_h));
    if (!r || !shown) return;
    auto* dl         = ImGui::GetWindowDrawList();
    const ImVec2 a   = ImVec2(p.x + bar, p.y);
    const ImVec2 z   = ImVec2(p.x + bar + size, p.y + box_h);
    const ImU32 back = ImGui::GetColorU32(ImGuiCol_WindowBg);
    dl->AddRectFilled(a, z, mix(back, ui::ACCENT, 0.10f), px(8));
    dl->AddRect(a, z, mix(back, ui::ACCENT, 0.55f), px(8));
    const float ty    = p.y + (box_h - ImGui::GetTextLineHeight()) / 2;
    float x           = a.x + px(12);
    const auto name   = shortName(g.kept.engine);
    const auto quoted = trf("“{}”", r->text);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    dl->AddText(ImVec2(x, ty), ui::ACCENT, name.c_str());
    x += ImGui::CalcTextSize(name.c_str()).x + px(8);
    ImGui::PopFont();
    const float end = z.x - px(12);
    ImGui::RenderTextEllipsis(dl, ImVec2(x, ty), ImVec2(end, ty + ImGui::GetTextLineHeight()), end, quoted.c_str(),
                              nullptr, nullptr);
    // The whole sentence at the pointer, when the bar cut it.
    if (ImGui::IsMouseHoveringRect(a, z) && x + ImGui::CalcTextSize(quoted.c_str()).x > end) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
        ImGui::TextUnformatted(fmt::format("{} {}", name, quoted).c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void App::drawEngineGameRemarks() {
    const auto& g    = *engine_game_;
    const auto& said = g.kept.remarks.said;
    const bool on    = engineGameRemarksOn();
    if (!on && (said.empty() || g.kept.counted)) return;
    const ui::TopicRegion topic(guide::topics::EngineRemarks);
    ImGui::PushTextWrapPos();
    if (!on)
        wrapped(liveGameOn() ? TR("Its remarks wait: one of your games is played on Lichess.")
                             : TR("Its remarks are off: Ctrl+K turns them on again, from its next move."),
                true);
    else if (said.empty())
        wrapped(TR("Its remarks: none so far; one every three of your moves at most."), true);
    else
        wrapped(TR("Its remarks, the last three:"), true);
    ImGui::PopTextWrapPos();
    if (said.empty()) return;
    if (ImGui::BeginTable("##engine_remarks", 3, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("##number", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("000…").x);
        float kinds = 0;
        for (const auto kind : {RemarkKind::Opening, RemarkKind::Praise, RemarkKind::Mood, RemarkKind::Warning})
            kinds = std::max(kinds, ImGui::CalcTextSize(remarkKindName(kind)).x);
        ImGui::TableSetupColumn("##kind", ImGuiTableColumnFlags_WidthFixed, kinds);
        ImGui::TableSetupColumn("##text", ImGuiTableColumnFlags_WidthStretch);
        for (std::size_t i = said.size() > 3 ? said.size() - 3 : 0; i < said.size(); ++i) {
            const auto& r = said[i];
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", remarkNumber(r).c_str());
            ImGui::TableNextColumn();
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", remarkKindName(r.kind));
            ImGui::TableNextColumn();
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(trf("“{}”", r.text).c_str());
            ImGui::PopTextWrapPos();
        }
        ImGui::EndTable();
    }
}

void App::toggleEngineRemarks() {
    if (engine_game_ && !engine_game_->over) {
        // The game's, from its next move; the Play page's follows, for the games after it.
        auto& g = *engine_game_;
        if (const auto locked = aidLocked(g.kept, PlayAid::Remarks); !locked.empty()) {
            boardToast(locked);  // a counted game (#217)
            return;
        }
        if (liveGameOn()) {
            boardToast(TR("No remarks while one of your games is played on Lichess: fair play"));
            return;
        }
        g.kept.settings.remarks = !g.kept.settings.remarks;
        if (g.kept.remarks.seed == 0) g.kept.remarks.seed = std::random_device{}();
        g.remark_ply           = -1;
        playSettings().remarks = g.kept.settings.remarks;
        savePlaySettings();
        keepEngineGame(false);
        boardToast(g.kept.settings.remarks ? TR("Its remarks are on, from its next move") : TR("Its remarks are off"));
        return;
    }
    // The Play page's, for the next game; while "Count this game" applies, the page says why they are locked.
    page_      = Page::Play;
    play_part_ = 0;
    if (playRemarksLocked()) return;
    playSettings().remarks = !playSettings().remarks;
    savePlaySettings();
}

// ---------------------------------------------------------------------------
// The captures

void App::engineRemarksDemo(const std::string& kind) {
    if (!engine_game_ || engine_game_->over) return;
    auto& g        = *engine_game_;
    const auto& st = board_.match_state;
    const int ply  = static_cast<int>(st.current.moves.size());
    const auto at  = boardAt(st.current, board_.chess960, ply);
    // A remark of each kind from the mockup's examples, as the rule makes them from given facts: the opening at move 9,
    // h3 praised at 11, its mood at 12 with the user's knight on f5; or one of `kind` now.
    RemarkMoment m;
    m.on           = true;
    m.user_moves   = userMoves(st.current, g.kept.white);
    m.ply          = ply;
    m.number       = static_cast<int>(at.fullMoveNumber());
    const auto add = [&](RemarkMoment moment) {
        // Each its own moment, REMARK_GAP of the user's moves apart.
        if (!g.kept.remarks.said.empty())
            moment.user_moves = std::max(moment.user_moves, g.kept.remarks.said.back().user_moves + REMARK_GAP);
        (void)remarkFor(moment, g.kept.remarks);
    };
    if (kind == "opening" || kind.empty()) {
        auto o                 = m;
        o.number               = kind.empty() ? 9 : m.number;
        o.opening              = OpeningSeen{"C50", "Italian Game: Giuoco Pianissimo", OpeningStyle::Quiet, 0};
        g.kept.remarks.opening = false;
        add(o);
    }
    if (kind == "praise" || kind.empty()) {
        auto p       = m;
        p.number     = kind.empty() ? 11 : m.number;
        p.after_user = true;
        p.praise     = PraiseSeen{PraiseKind::OnlyMove, "h3", std::nullopt};
        add(p);
    }
    if (kind == "mood" || kind.empty()) {
        auto d      = m;
        d.number    = kind.empty() ? 12 : m.number;
        d.engine_cp = -150;
        d.facts     = {NamedFact{RemarkFact::Outpost, false, "f5", true}};
        g.kept.remarks.band.reset();
        g.kept.remarks.mood = 0;
        add(d);
    }
    if (kind == "warning") {
        auto w    = m;
        w.hints   = true;
        w.warning = WarningSeen{false, chess::PieceType::KNIGHT, "f3", false, true};
        add(w);
    }
    // Shown now, under the opponent's name.
    if (!g.kept.remarks.said.empty()) g.kept.remarks.said.back().user_moves = m.user_moves;
    g.remark_ply = ply;
}

}  // namespace fcg
