// How hard the game shown was to play for each side (#202, mockup M22, board 2): its short pass once the game is
// analysed (game_difficulty.hpp), a strip per side under the review's curve (theory, calm, technical, sharp, very
// sharp, one cell per position where that side had the move), the Review tab's figures (its sharp positions, its
// accuracy in them, its longest difficult stretch, easy to play or demanding) and the key moments' word.

#include <algorithm>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include "app.hpp"
#include "engine_lines.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "review_bridge.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

bool light() { return ui::currentTheme() == ui::Theme::Light; }

ImU32 levelColour(int level) {
    switch (level) {
        case 0:
            return light() ? IM_COL32(227, 231, 238, 255) : IM_COL32(58, 64, 76, 255);
        case 1:
            return light() ? IM_COL32(169, 185, 208, 255) : IM_COL32(92, 112, 142, 255);
        case 2:
            return IM_COL32(240, 163, 92, 255);
        default:
            return light() ? IM_COL32(154, 74, 6, 255) : IM_COL32(196, 104, 30, 255);
    }
}

}  // namespace

void App::pollGameDifficulty() {
    if (board_.variantGame()) return;  // its moves are no chess engine's to weigh (#215)
    auto& b          = board_;
    const auto& main = b.tree.main;
    const auto dir   = storage_.root() / "difficulty";
    // Fair play (#48): nothing searched while a live game lasts or the aids are locked.
    if (difficulty_runner_ && (liveGameOn() || aidsLocked())) difficulty_runner_.reset();
    // Its end: kept with its game, and the game shown's read.
    if (difficulty_runner_) {
        difficulty_runner_->setPaused(b.analysing);
        const auto st = difficulty_runner_->state();
        if (!st.running) {
            if (st.error.empty() && st.result.complete(difficulty_game_.moves.size())) {
                (void)saveDifficulty(dir, difficulty_game_, st.result);
                if (difficulty_runner_->key() == board_difficulty_key_) board_difficulty_ = st.result;
            }
            difficulty_runner_.reset();
        }
    }
    if (!chessBoard()) return;
    // The game shown changed (another game, a move added): its difficulty read again.
    const auto key = reviewKey(main);
    if (key != board_difficulty_key_) {
        board_difficulty_key_ = key;
        board_difficulty_     = loadDifficulty(dir, main);
        if (board_difficulty_ && !board_difficulty_->complete(main.moves.size())) board_difficulty_.reset();
        difficulty_asked_ = false;
    }
    // A game analysed whose difficulty is not known: its short pass, once, in the background.
    if (difficulty_runner_ || board_difficulty_ || difficulty_asked_ || main.moves.empty() || b.reviewing() ||
        b.reviews.empty() || !b.reviews.front().complete(main.moves.size()) || b.review_key != key || liveGameOn() ||
        aidsLocked() || b.chess960)
        return;
    difficulty_asked_ = true;
    const auto* entry = engineNamed(b.reviews.front().engine);
    if (!entry) return;
    // Theory is left out: the game's book moves, or the review's.
    int first = 0;
    while (first < static_cast<int>(main.moves.size()) && main.moves[static_cast<std::size_t>(first)].book) ++first;
    if (const auto commentary = boardCommentaryReview(); commentary && commentary->report.complete)
        for (const auto& m : commentary->report.moves)
            if (m.book) first = std::max(first, static_cast<int>(m.ply));
    DifficultyRunner::Setup setup;
    setup.engine       = *entry;
    setup.game         = main;
    setup.chess960     = b.chess960;
    setup.first        = first;
    difficulty_game_   = main;
    difficulty_runner_ = std::make_unique<DifficultyRunner>();
    difficulty_runner_->start(std::move(setup));
}

void App::drawDifficultyStrips() {
    auto& b          = board_;
    const auto& main = b.tree.main;
    const int plies  = std::max(1, static_cast<int>(main.moves.size()));
    if (difficulty_runner_ && difficulty_runner_->key() == board_difficulty_key_) {
        const auto st = difficulty_runner_->state();
        ImGui::TextDisabled("%s", trf("How hard each position was: {} of {} searched…", st.done, st.total).c_str());
        return;
    }
    if (!board_difficulty_) return;
    const auto levels = difficulties(*board_difficulty_);
    // The same scale as the curve above: one cell per position, between its pads.
    const float w = ImGui::GetContentRegionAvail().x, pad = px(8), row = px(9), gap = px(2);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##difficulty_strips", ImVec2(w, row * 2 + gap));
    const bool hovered = ImGui::IsItemHovered();
    auto* dl           = ImGui::GetWindowDrawList();
    const auto x_of    = [&](int ply) { return p0.x + pad + (w - 2 * pad) * static_cast<float>(ply) / plies; };
    int under          = -1;
    for (int i = 0; i < static_cast<int>(main.moves.size()); ++i) {
        const int side = main.moves[static_cast<std::size_t>(i)].mover == chess::Color::WHITE ? 0 : 1;
        const float y  = p0.y + static_cast<float>(side) * (row + gap);
        const ImVec2 a(x_of(i), y), z(std::max(x_of(i + 1) - 1.0f, x_of(i) + 1.0f), y + row);
        const bool theory = i < board_difficulty_->first;
        if (theory) {
            dl->AddRectFilled(a, z, levelColour(0));
            for (float x = a.x; x < z.x; x += px(4))
                dl->AddLine(ImVec2(x, z.y), ImVec2(std::min(x + row, z.x), a.y),
                            light() ? IM_COL32(255, 255, 255, 255) : IM_COL32(32, 36, 43, 255));
        } else if (static_cast<std::size_t>(i) < levels.size() && levels[static_cast<std::size_t>(i)]) {
            dl->AddRectFilled(a, z, levelColour(static_cast<int>(levels[static_cast<std::size_t>(i)]->level)));
        }
        if (hovered && ImGui::GetIO().MousePos.x >= a.x && ImGui::GetIO().MousePos.x < x_of(i + 1)) under = i;
        if (i == boardMainPly() && b.line < 0) dl->AddRect(a, z, ImGui::GetColorU32(ImGuiCol_Text), 0, 0, 1.5f);
    }
    if (under >= 0) {
        auto tip = boardMoveLabel(under + 1);
        if (under < board_difficulty_->first)
            tip += " · " + std::string(TR("theory"));
        else if (const auto said = momentDifficulty(under + 1); !said.empty())
            tip += " · " + said;
        tip += "\n" + std::string(TR("Above, White's positions; below, Black's. A click shows the move."));
        ImGui::SetTooltip("%s", tip.c_str());
        if (ImGui::IsItemClicked()) showBoardLine(-1, under + 1);
    }
    // The legend.
    const auto swatch = [&](ImU32 colour, const char* word) {
        const ImVec2 q = ImGui::GetCursorScreenPos();
        const float s  = ImGui::GetTextLineHeight() * 0.7f;
        const float y  = q.y + (ImGui::GetTextLineHeight() - s) / 2;
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(q.x, y), ImVec2(q.x + s, y + s), colour, px(2));
        ImGui::Dummy(ImVec2(s, ImGui::GetTextLineHeight()));
        ImGui::SameLine(0, px(4));
        ImGui::TextDisabled("%s", word);
        ImGui::SameLine(0, px(12));
    };
    swatch(light() ? IM_COL32(243, 245, 248, 255) : IM_COL32(32, 36, 43, 255), TR("theory"));
    for (int level = 0; level < 4; ++level)
        swatch(levelColour(level), sharpnessWord(static_cast<commentary::Sharpness>(level)));
    ImGui::NewLine();
}

std::string App::momentDifficulty(int ply) {
    if (!board_difficulty_ || ply <= 0) return {};
    const auto i = static_cast<std::size_t>(ply - 1);
    if (i >= board_difficulty_->positions.size() || !board_difficulty_->positions[i]) return {};
    const auto levels = difficulties(*board_difficulty_);
    if (!levels[i]) return {};
    const auto& d    = *levels[i];
    const auto& l    = *board_difficulty_->positions[i];
    std::string out  = sharpnessLabel(d.level);
    const bool every = static_cast<int>(l.scores.size()) >= l.legal;
    if (d.forced)
        out += ": " + std::string(TR("a single legal move"));
    else if (every)
        out += ": " + trn("{} move of {} held", "{} moves of {} held", d.holding, d.holding, l.legal);
    else if (!d.more)
        out += ": " + trn("{} move of the {} searched held", "{} moves of the {} searched held", d.holding, d.holding,
                          d.counted);
    // Whether the move played was one of those.
    const auto& main = board_.tree.main;
    if (i < main.moves.size() && !d.forced) {
        const auto played = chess::uci::moveToUci(main.moves[i].move, board_.chess960);
        const auto it     = std::find(l.moves.begin(), l.moves.end(), played);
        const bool held = it != l.moves.end() &&
                          commentary::holds(l.scores.front(), l.scores[static_cast<std::size_t>(it - l.moves.begin())]);
        if (d.holding <= 2) out += held ? TR(", and it was played") : TR(", and it was missed");
    }
    return out;
}

void App::drawGameDifficulty() {
    auto& b          = board_;
    const auto& main = b.tree.main;
    if (!board_difficulty_ || b.reviews.empty()) return;
    const ui::TopicRegion topic(guide::topics::GameDifficulty);
    const auto sides = sideDifficulty(main, b.chess960, *board_difficulty_, b.reviews.front());
    if (sides[0].positions == 0 && sides[1].positions == 0) return;
    ImGui::Spacing();
    ImGui::TextDisabled("%s", TR("HOW HARD IT WAS TO PLAY"));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s",
                          trf("Each position out of theory searched again with {} lines, {} nodes, on one thread: "
                              "how many moves held (within 0.50 of the best), how far the evaluation moved from "
                              "one depth to the next. Sharp: one move only held, or the evaluation swung.",
                              DIFFICULTY_LINES, ui::formatCount(DIFFICULTY_NODES))
                              .c_str());
    const auto name_of = [&](int side) {
        auto name = main.header(side == 0 ? "White" : "Black");
        return name.empty() || name == "?" ? std::string(side == 0 ? TR("White") : TR("Black")) : name;
    };
    const auto board_at = [&](int ply) { return boardAt(main, b.chess960, ply); };
    if (ImGui::BeginTable("##difficulty", 3, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.4f);
        ImGui::TableSetupColumn(name_of(0).c_str(), ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn(name_of(1).c_str(), ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableHeadersRow();
        const auto row = [&](const char* label, const auto& value) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", label);
            for (int side = 0; side < 2; ++side) {
                ImGui::TableNextColumn();
                ImGui::TextWrapped("%s", value(sides[static_cast<std::size_t>(side)]).c_str());
            }
        };
        row(TR("Sharp positions to move"),
            [](const SideDifficulty& s) { return trf("{} of {}", s.sharp, s.positions); });
        row(TR("Accuracy in them"), [](const SideDifficulty& s) {
            return s.accuracy ? fmt::format("{:.0f} %", *s.accuracy) : std::string("–");
        });
        row(TR("Moves that held in them"),
            [](const SideDifficulty& s) { return s.sharp > 0 ? trf("{} of {}", s.found, s.sharp) : std::string("–"); });
        row(TR("Longest difficult stretch"), [&](const SideDifficulty& s) {
            if (s.stretch <= 0) return std::string("–");
            if (s.stretch == 1)
                return trf("1 move, {}", ui::numbered(board_at(s.stretch_from),
                                                      main.moves[static_cast<std::size_t>(s.stretch_from)].move));
            return trf(
                "{} moves, from {} to {}", s.stretch,
                ui::numbered(board_at(s.stretch_from), main.moves[static_cast<std::size_t>(s.stretch_from)].move),
                ui::numbered(board_at(s.stretch_to), main.moves[static_cast<std::size_t>(s.stretch_to)].move));
        });
        row(TR("Its game"), [](const SideDifficulty& s) {
            return std::string(s.positions == 0 ? "–" : s.demanding() ? TR("demanding") : TR("easy to play"));
        });
        ImGui::EndTable();
    }
    if (const auto said = difficultySentence(main, b.chess960, sides); !said.empty()) {
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted(said.c_str());
        ImGui::PopTextWrapPos();
    }
}

}  // namespace fcg
