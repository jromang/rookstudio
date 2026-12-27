// An opponent that leaves the user tactics to find (#216, mockup M28, Main and Chances; tactics_left.hpp): the fourth
// way of playing's chips on the Play page (the kind of the winning move, how many), its game's checker, and the end's
// part: the tactics it left, found or missed, each opened on the Board with its winning line as a variation (a click,
// or ↓ then Enter). Nothing during the game says when; the missed ones are cards of the day's review.

#include <algorithm>
#include <fstream>
#include <map>
#include <string>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <json.hpp>
#include <study/game_tree.hpp>

#include "app.hpp"
#include "engine_play.hpp"
#include "game_analysis.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "tactics_left.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

using ui::chip;
using ui::wrapped;

void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// A row's label, then its chips beside it.
void rowLabel(const char* text, float width) {
    ImGui::AlignTextToFramePadding();
    const float x = ImGui::GetCursorPosX();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s", text);
    ImGui::SameLine();
    ImGui::SetCursorPosX(x + width);
}

}  // namespace

// ---------------------------------------------------------------------------
// The Play page

void App::drawPlayTactics(PlaySettings& s, bool& changed) {
    const ui::TopicRegion topic(guide::topics::TacticsLeft);
    const char* kind_label  = TR("The tactic");
    const char* often_label = TR("How many");
    const float label_w     = std::max(ImGui::CalcTextSize(kind_label).x, ImGui::CalcTextSize(often_label).x) + px(12);
    rowLabel(kind_label, label_w);
    ImGui::BeginGroup();
    bool first = true;
    for (const auto kind : {TacticKind::Easy, TacticKind::Medium, TacticKind::Hard}) {
        const auto label = tacticKindName(kind);
        if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(label.c_str()).x + px(24), px(4));
        first = false;
        if (chip(label.c_str(), s.tactics_kind == kind, fmt::format("play_tactic{}", static_cast<int>(kind)).c_str()) &&
            s.tactics_kind != kind) {
            s.tactics_kind = kind;
            changed        = true;
        }
        tip(tacticKindMeans(kind));
    }
    ImGui::EndGroup();
    rowLabel(often_label, label_w);
    ImGui::BeginGroup();
    const auto once  = std::string(TR("at most one a game"));
    const auto often = trf("whenever it can (one every {} moves at most)", TACTICS_GAP);
    if (chip(once.c_str(), !s.tactics_often, "play_tactics_once") && s.tactics_often) {
        s.tactics_often = false;
        changed         = true;
    }
    ui::sameLineOrWrap(ImGui::CalcTextSize(often.c_str()).x + px(24), px(4));
    if (chip(often.c_str(), s.tactics_often, "play_tactics_often") && !s.tactics_often) {
        s.tactics_often = true;
        changed         = true;
    }
    ImGui::EndGroup();
    ImGui::PushTextWrapPos();
    wrapped(trf("Easy: the winning move takes a man left undefended, or mates; medium: a check or a capture that "
                "starts a combination; hard: a quiet move. Only in a contested game (within 2 pawns), from move {} to "
                "move {}, checked by the analysis engine on the engine's own time. Measured on 30 Lichess games: 0.7 "
                "occasions a side and a game, mostly hard or medium; an easy one is rare.",
                TACTICS_FROM_MOVE, TACTICS_TO_MOVE),
            true);
    ImGui::PopTextWrapPos();
}

void App::tacticsSetup(BoardMatchSetup& setup, const KeptGame& kept, const EngineEntry& engine) {
    auto& t = setup.tactics;
    t.on    = true;
    t.kind  = kept.settings.tactics_kind;
    t.often = kept.settings.tactics_often;
    // The checks need a full-strength search: the analysis engine, as the hints and the warning ask it; without one,
    // the opponent's own program, its strength's options set aside for them.
    const auto* analysis = analysisEngine();
    t.checker            = analysis && !analysis->inactive ? *analysis : engine;
}

// ---------------------------------------------------------------------------
// The end

void App::drawTacticsEnd() {
    auto& g = *engine_game_;
    const ui::TopicRegion topic(guide::topics::TacticsLeft);
    ImGui::Dummy(ImVec2(0, px(4)));
    ui::beginTinted("##tactics_end", ui::ACCENT);
    ImGui::PushTextWrapPos();
    const auto kind = g.kept.settings.tactics_kind;
    const int left  = static_cast<int>(g.tactics.size());
    const int found = tacticsFound(g.tactics);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.1f);
    if (left == 0)
        wrapped(TR("No chance of this kind came up in this game."));
    else
        wrapped(trn("It left you {} tactic: {} found, {} missed", "It left you {} tactics: {} found, {} missed",
                    static_cast<uint64_t>(left), left, found, left - found));
    ImGui::PopFont();
    if (left == 0) {
        wrapped(trf("It leaves one ({}: {}) only in a contested game, from move {} to move {}, when a move that looks "
                    "sound allows it. The game is saved as any, and not counted with the others.",
                    tacticKindName(kind), tacticKindMeans(kind), TACTICS_FROM_MOVE, TACTICS_TO_MOVE),
                true);
    } else if (ImGui::BeginTable("##tactics_left", 4, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX)) {
        ImGui::TableSetupColumn(TR("Move"), ImGuiTableColumnFlags_WidthFixed, px(48));
        ImGui::TableSetupColumn(TR("It played"), ImGuiTableColumnFlags_WidthFixed, px(92));
        ImGui::TableSetupColumn(TR("The winning move"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn(TR("You"), ImGuiTableColumnFlags_WidthFixed, px(150));
        ImGui::TableNextRow();
        for (const char* head : {TR("Move"), TR("It played"), TR("The winning move"), TR("You")}) {
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", head);
        }
        const auto& game = g.final_game;
        for (int i = 0; i < left; ++i) {
            const auto& o     = g.tactics[static_cast<std::size_t>(i)];
            const auto& t     = o.tactic;
            const auto before = boardAt(game, g.kept.chess960, t.ply);
            const auto after  = boardAt(game, g.kept.chess960, t.ply + 1);
            const auto user   = after.sideToMove();
            const auto eval   = tacticEvalText(t, user);
            // What the line wins, from the commentary's facts: found once a game, a row and a language.
            static std::map<std::string, std::string> said;
            const auto key = fmt::format("{}|{}|{}", g.record.key, t.ply, static_cast<int>(i18n::language()));
            auto it        = said.find(key);
            if (it == said.end())
                it = said.emplace(key, fmt::format("{} {}: {}", tacticWinText(after, t), tacticKindText(t.kind),
                                                   tacticGainText(tacticGain(after, t), eval)))
                         .first;
            const auto& winning = it->second;
            std::string yours;
            if (o.found) {
                yours = TR("found");
            } else if (o.reply.empty()) {
                yours = TR("missed: the game ended there");
            } else {
                const auto reply = chess::uci::uciToMove(after, o.reply);
                yours            = trf("{}, missed", ui::numbered(after, reply));
                if (t.reply_cp) {
                    TacticLeft judged = t;
                    judged.best       = *t.reply_cp;
                    yours += fmt::format(" ({})", tacticEvalText(judged, user));
                }
            }
            ImGui::TableNextRow();
            ImGui::PushID(i);
            ImGui::TableNextColumn();
            const bool chosen = g.tactic_row == i;
            if (ImGui::Selectable(fmt::format("{}##tactic_row", t.number).c_str(), chosen,
                                  ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
                openTactic(i);
            tip(TR("Its position on the Board, the winning move as a variation and its line."));
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(tacticMoveText(before, t).c_str());
            ImGui::TableNextColumn();
            ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
            wrapped(winning);
            ImGui::PopStyleColor();
            ImGui::TableNextColumn();
            ImGui::PushStyleColor(ImGuiCol_Text, o.found ? ui::ACCENT : ui::WARN);
            wrapped(yours);
            ImGui::PopStyleColor();
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (left > 0) {
        wrapped(TR("A click, or ↓ then Enter, opens its position on the Board, the winning move as a variation and its "
                   "line."),
                true);
        const int missed = left - found;
        if (missed > 0)
            wrapped(
                trn("{} missed tactic is in the day's review, like your mistakes: its position, a single move wins.",
                    "{} missed tactics are in the day's review, like your mistakes: their positions, a single "
                    "move wins.",
                    static_cast<uint64_t>(missed), missed),
                true);
        wrapped(TR("In the saved game, a comment after each and the missed ones' winning lines as variations; tags "
                   "Chances and ChancesFound. Not counted with your other games: it erred on purpose."),
                true);
    }
    ImGui::PopTextWrapPos();
    ui::endTinted();
}

void App::openTactic(int row) {
    if (!engine_game_ || !engine_game_->over) return;
    auto& g = *engine_game_;
    if (row < 0 || row >= static_cast<int>(g.tactics.size())) return;
    g.tactic_row = row;
    if (reviewKey(board_.tree.main) != g.record.key) showEngineGameOnBoard();
    const auto& o = g.tactics[static_cast<std::size_t>(row)];
    // The position after the engine's move: on the winning line's variation when it has one, so that → plays it.
    showBoardLine(tacticVariation(board_.tree, o), o.tactic.ply + 1);
    toStudyBoard();
}

bool App::tacticsEndKeys(bool enter) {
    auto& g = *engine_game_;
    if (g.kept.settings.way != PlayWay::Tactics || g.tactics.empty() || reviewKey(board_.tree.main) != g.record.key)
        return false;
    const auto& io   = ImGui::GetIO();
    const bool plain = !io.KeyCtrl && !io.KeyAlt && !io.KeyShift;
    const int last   = static_cast<int>(g.tactics.size()) - 1;
    // ↓ into the list and through it; past its last row, the Board's ↓ again. ↑ back, out of the list at its first.
    if (plain && g.tactic_row < last && ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
        ++g.tactic_row;
        return true;
    }
    if (plain && g.tactic_row >= 0 && ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
        --g.tactic_row;
        return true;
    }
    if (enter && g.tactic_row >= 0) {
        openTactic(g.tactic_row);
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// A capture's game

void App::tacticsDemoEnd(const std::string& file) {
    if (engine_game_ && !engine_game_->over) return;  // a game being played stays
    std::ifstream in(file, std::ios::binary);
    const auto j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return;
    try {
        auto& s = playSettings();
        KeptGame kept;
        kept.settings               = s;
        kept.settings.way           = PlayWay::Tactics;
        kept.settings.tactics_kind  = j.value("kind", TacticKind::Medium);
        kept.settings.tactics_often = j.value("often", false);
        kept.settings.goal          = PlayGoal::None;
        kept.settings.handicap      = Handicap::None;
        kept.engine                 = j.value("engine", s.engine.empty() ? std::string("Gaia 4.5.1") : s.engine);
        kept.strength               = {j.value("elo", 1500), 0};
        kept.white                  = j.value("white", true);
        kept.start_fen              = j.value("fen", std::string(chess::constants::STARTPOS));
        kept.clocks                 = playClocks(kept.settings, kept.white);
        kept.openings_tag           = "engine";
        kept.openings_text          = TR("its own");
        kept.tactics                = j.value("tactics", std::vector<TacticLeft>{});
        const auto names            = userNames();
        const auto me               = names.empty() ? humanName() : names.front().name;
        ReplayGame game;
        game.start_fen = kept.start_fen;
        game.headers   = {{"Event", "RookStudio game against an engine"},
                          {"Site", "?"},
                          {"Date", "????.??.??"},
                          {"Round", "1"},
                          {"White", kept.white ? me : kept.engine},
                          {"Black", kept.white ? kept.engine : me},
                          {"TimeControl", pgnTimeControl(kept.clocks[0])},
                          {"Strength", strengthTag(kept.strength)},
                          {"Openings", kept.openings_tag}};
        chess::Board board(kept.start_fen);
        for (const auto& u : j.value("moves", std::vector<std::string>{})) {
            const auto move = chess::uci::uciToMove(board, u);
            chess::Movelist legal;
            chess::movegen::legalmoves(legal, board);
            if (move == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), move) == legal.end()) return;
            ReplayMove m;
            m.move  = move;
            m.mover = board.sideToMove();
            m.san   = chess::uci::moveToSan(board, move);
            board.makeMove<true>(move);
            game.moves.push_back(std::move(m));
        }
        game.result        = j.value("result", std::string("*"));
        game.final_comment = j.value("termination", std::string());
        if (!game.final_comment.empty()) game.headers.emplace_back("Termination", game.final_comment);
        engine_game_                = std::make_unique<EngineGame>();
        engine_game_->kept          = std::move(kept);
        engine_game_->me            = me;
        engine_game_->openings_text = TR("its own");
        endEngineGame(std::move(game), 0);
        showEngineGameOnBoard();
    } catch (const std::exception&) {
    }
}

}  // namespace fcg
