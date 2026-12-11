// The analysis of a variant's game on the Board (#215, mockup M28, board "Variants", point 10): an engine of the
// library that announces the variant (its UCI_Variant lists it: Fairy-Stockfish, or any other) searches the position
// shown, told the variant and the position in the standard's FEN with the moves in UCI (drops "N@d4"); its lines in the
// variant's SAN, in the interface's letters or figurines, a drop with its piece's; its score, White's; its best move
// laid on the board, a drop as its piece's mark on the square. Without such an engine the tab says how to get one, and
// offers Fairy-Stockfish in place. The rest of chess's analysis (the threat, the engines side by side, the review, the
// kept lines) stays off: its positions are never a chess::Board's.

#include <algorithm>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include "app.hpp"
#include "appearance.hpp"
#include "board_text.hpp"
#include "board_variant.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "notation_view.hpp"
#include "piece_letters.hpp"
#include "play_rules.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

using study::Variant;
using study::VariantBoard;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// The engine's lines' colours, as chess's analysis draws them: the best strong, the others lighter.
ImU32 lineColour(int rank) {
    static constexpr int alpha[] = {215, 130, 95, 75};
    return IM_COL32(30, 110, 200, alpha[std::min(rank, 3)]);
}

constexpr chess::PieceType KINDS[5] = {chess::PieceType::PAWN, chess::PieceType::KNIGHT, chess::PieceType::BISHOP,
                                       chess::PieceType::ROOK, chess::PieceType::QUEEN};

}  // namespace

const EngineEntry* App::variantAnalysisEngine(Variant variant) {
    // The one chosen for the variants this session, else the analysis's when it plays the variant, else the library's
    // first that does.
    loadBoardSettings();
    for (const auto* name : {&variant_engine_, &board_.settings.analysis.engine})
        if (const auto* e = engineNamed(*name); e && !e->inactive && enginePlays(*e, variant)) return e;
    for (const auto& e : engines_)
        if (!e.inactive && enginePlays(e, variant)) return &e;
    return nullptr;
}

AnalysisPosition App::variantAnalysisPosition() const {
    const auto& b = board_;
    AnalysisPosition position;
    position.variant = std::string(study::uciVariantName(b.variant));
    auto board       = boardPosition(b.game, b.variant, 0);
    position.fen     = board.fen(study::FenForm::Standard);
    const int n      = std::clamp(b.ply, 0, static_cast<int>(b.game.moves.size()));
    for (int i = 0; i < n; ++i) {
        const auto move = b.game.moves[static_cast<std::size_t>(i)].move;
        if (!board.isLegal(move)) break;
        position.moves.push_back(study::variantUci(board, move));
        board.play(move);
    }
    return position;
}

void App::setVariantAnalysis(bool on) {
    auto& b = board_;
    if (!on) {
        b.analysing = false;
        b.analyser->halt();
        return;
    }
    if (aidsLocked()) {  // fair play (#48)
        b.message       = TR("Locked while one of your games is played on Lichess.");
        b.message_error = false;
        return;
    }
    if (engineGameHidesAids()) {  // a game against an engine (#83)
        boardToast(engineGameHiddenText());
        return;
    }
    const auto* engine = variantAnalysisEngine(b.variant);
    if (!engine) {
        boardToast(variantOffText(b.variant, VariantOff::Analysis));
        board_side_tab_ = 1;  // the tab says how to get one
        return;
    }
    if (!b.analyser->active() || b.analyser->engine() != engine->name) {
        auto settings   = b.settings.analysis;
        settings.engine = engine->name;
        b.analyser->start(*engine, settings);
        b.new_game = true;
    }
    b.analysing = true;
}

void App::pollVariantAnalysis() {
    auto& b = board_;
    // The engines of chess's analysis wait: the threat, those side by side.
    b.threat_on = false;
    if (b.threat.state() == Analyser::State::Searching) b.threat.halt();
    for (auto& a : b.side)
        if (a && a->state() == Analyser::State::Searching) a->halt();
    const auto* engine = variantAnalysisEngine(b.variant);
    // The analysis on, its engine one that plays the variant: the one running gives way when it does not.
    if (b.analysing && engine && b.analyser->engine() != engine->name) setVariantAnalysis(true);
    if (b.analysing && (!engine || b.analyser->state() == Analyser::State::Failed)) b.analysing = false;
    const bool shown = b.analysing && page_ == Page::Board && !b.editor && !aidsLocked() && !engineGameHidesAids();
    if (shown) {
        b.analyser->analyse(variantAnalysisPosition(), {}, b.new_game);
        b.new_game = false;
    } else if (b.analyser->state() == Analyser::State::Searching) {
        b.analyser->halt();
    }
}

void App::drawVariantAnalysisMark(const VariantBoard& board, ImVec2 origin, float size, const BoardDecor& decor) {
    auto& b = board_;
    if (!b.analysing || b.analyser->position() != variantAnalysisPosition()) return;
    const auto& lines = b.analyser->lines();
    if (lines.empty() || lines.front().pv.empty()) return;
    const auto move = study::parseVariantUci(board, lines.front().pv.front());
    if (!move || !study::isDrop(*move)) return;  // a move of the board: its arrow is in the decor
    // A drop: its piece faint on its square, framed.
    const float sq = size / 8.0f;
    const ImVec2 corner =
        ImVec2(origin.x + (decor.coordinates && decor.coordinates_outside ? coordinatesMargin(size) : 0.0f), origin.y);
    const ImVec2 centre = squareCentre(move->to(), corner, size, decor.flipped);
    const ImVec2 p0(centre.x - sq / 2, centre.y - sq / 2), p1(centre.x + sq / 2, centre.y + sq / 2);
    auto* dl = ImGui::GetWindowDrawList();
    ImVec2 uv0, uv1;
    atlas_.uv(chess::Piece(KINDS[study::dropKind(*move)], board.sideToMoveColor()), uv0, uv1);
    dl->AddImage(atlas_.texture(sq), p0, p1, uv0, uv1, IM_COL32(255, 255, 255, 120));
    dl->AddRect(ImVec2(p0.x + px(2), p0.y + px(2)), ImVec2(p1.x - px(2), p1.y - px(2)), lineColour(0), px(3), 0, px(3));
}

void App::drawVariantAnalysis() {
    auto& b        = board_;
    auto& a        = *b.analyser;
    const auto* e  = variantAnalysisEngine(b.variant);
    const auto lbl = variantLabel(b.variant);
    ui::beginCard("board_analysis_variant");
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(trf("Analysis · {}", lbl).c_str());
    ui::topic(guide::topics::Variants);
    if (!e) {
        // No engine of the library plays it: how to get one, Fairy-Stockfish offered in place.
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("%s", variantOffText(b.variant, VariantOff::Analysis).c_str());
        ImGui::PopTextWrapPos();
        ui::endCard();
        (void)drawVariantEngineOffer(b.variant,
                                     keyboard::plain() && keyboard::enterPressed() && !ImGui::IsAnyItemActive(), false);
        return;
    }
    // The engine, among those of the library that play the variant.
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(190));
    if (ImGui::BeginCombo("##variant_engine", e->name.c_str(), ImGuiComboFlags_HeightLargest)) {
        for (const auto& x : engines_) {
            if (x.inactive) continue;
            const auto refused = enginePlaysText(x, b.variant);
            ImGui::BeginDisabled(!refused.empty());
            if (ImGui::Selectable(x.name.c_str(), x.name == e->name) && refused.empty() && x.name != e->name) {
                variant_engine_ = x.name;
                a.stop();
                if (b.analysing) setVariantAnalysis(true);
            }
            ImGui::EndDisabled();
            if (!refused.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", refused.c_str());
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", trf("The engines of your library that play {}: their UCI_Variant setting offers it. "
                                    "The others are greyed, with why.",
                                    variantInSentence(b.variant))
                                    .c_str());
    ImGui::SameLine();
    if (b.analysing ? ImGui::Button(TR("Stop##variant_analysis")) : ui::primaryButton(TR("Analyse##variant_analysis")))
        setVariantAnalysis(!b.analysing);
    ImGui::SameLine(0, px(4));
    ImGui::TextDisabled("A");

    const auto board = boardPosition(b.game, b.variant, b.ply);
    const bool fresh = a.position() == variantAnalysisPosition();
    ImGui::PushTextWrapPos(0.0f);
    if (a.state() == Analyser::State::Failed) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
        ImGui::TextWrapped("%s", a.error().c_str());
        ImGui::PopStyleColor();
    } else if (!b.analysing) {
        ImGui::TextDisabled("%s", trf("Press A, or Analyse, for {}'s best moves here, by the rules of {}.", e->name,
                                      variantInSentence(b.variant))
                                      .c_str());
    } else if (a.state() == Analyser::State::Starting) {
        ImGui::TextDisabled("%s", trf("Starting {}…", a.engine()).c_str());
    } else if (board.end().over()) {
        ImGui::TextDisabled("%s", TR("The game is over here: nothing to search."));
    } else if (!fresh || a.lines().empty()) {
        ImGui::TextDisabled("…");
    } else {
        const auto& best = a.lines().front();
        ImGui::TextDisabled(
            "%s", trf("{} · depth {} · {} nodes", a.engine(), best.depth, ui::formatCount(best.nodes)).c_str());
        const auto* figurines = appearance::current().figurines ? &atlas_ : nullptr;
        const auto letters    = pieceLetters(notationLanguage());
        const float badge_w   = ImGui::CalcTextSize("+00.00").x + px(10);
        const auto stm        = board.sideToMoveColor();
        for (std::size_t i = 0; i < a.lines().size(); ++i) {
            const auto& line = a.lines()[i];
            if (line.pv.empty()) continue;
            ImGui::PushID(static_cast<int>(i));
            // Its score, White's; its moves in the variant's SAN, two lines at most.
            std::string score;
            if (line.score) score = ui::formatScore(whiteScore(*line.score, stm));
            ImGui::AlignTextToFramePadding();
            const ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::GetWindowDrawList()->AddText(ImVec2(p.x, p.y + px(3)),
                                                i == 0 ? ImGui::GetColorU32(ImGuiCol_Text) : ui::MUTED, score.c_str());
            ImGui::SetCursorScreenPos(ImVec2(p.x + badge_w, p.y));
            std::vector<NotationItem> items;
            auto at         = board;
            const auto sans = variantLineSan(board, line.pv, 24);
            for (std::size_t k = 0; k < sans.size(); ++k) {
                if (at.sideToMove() == study::WHITE_SIDE || k == 0) {
                    NotationItem number;
                    number.kind = NotationItem::Kind::Number;
                    number.text =
                        std::to_string(at.fullMoveNumber()) + (at.sideToMove() == study::WHITE_SIDE ? "." : "…");
                    items.push_back(std::move(number));
                }
                const auto move = study::parseVariantUci(at, line.pv[k]);
                NotationItem item;
                // In English letters for the figurines, which say the piece; else in the notation's letters.
                item.text = figurines ? sans[k] : study::variantSan(at, *move, letters);
                item.id   = static_cast<int>(k);
                items.push_back(std::move(item));
                at.play(*move);
            }
            (void)drawNotation("##variant_line", items, ImGui::GetContentRegionAvail().x, figurines, 2);
            ImGui::PopID();
        }
        ImGui::TextDisabled("%s", TR("Scores are White's."));
    }
    ImGui::PopTextWrapPos();
    ui::endCard();
}

}  // namespace fcg
