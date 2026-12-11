// Mates and problems solved (#203, mockup M22, board 5): in place of the Board's tabs, the position shown solved as a
// problem by a search of RookStudio's own, exhaustive (study/problems.hpp), not the analysis's engine: a direct mate's
// keys (the cooks), threat, defences with their mates (the duals) and tries; a helpmate's solutions counted; a
// selfmate's keys. In the background, with its progress and Cancel; the solution written into the game as variations.

#include <algorithm>
#include <chrono>
#include <map>

#include <imgui.h>

#include <fmt/include/fmt/format.h>

#include <study/comment_langs.hpp>
#include <study/game_tree.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// A move of `board` numbered as the interface writes it, after `plies` plies from it: "1.Be4", "1…g5", "2.Qxg6#".
std::string moveText(chess::Board board, const std::vector<chess::Move>& before, chess::Move move) {
    for (const auto m : before) board.makeMove(m);
    return ui::numbered(board, move);
}

// A key's threat as the interface writes it: the attacker's move, were the defender to pass ("2.Qxg6#").
std::string threatText(chess::Board board, chess::Move key, chess::Move threat) {
    board.makeMove(key);
    board.makeNullMove();
    return ui::numbered(board, threat);
}

}  // namespace

std::string problemKeyText(const chess::Board& board, chess::Move key) { return moveText(board, {}, key) + "!"; }

std::string problemTryText(const chess::Board& board, chess::Move move, const std::vector<chess::Move>& refutations) {
    std::string text = moveText(board, {}, move) + "?";
    if (refutations.empty()) return text;
    text += " " + moveText(board, {move}, refutations.front()) + "!";
    if (refutations.size() > 1) text += " (" + trf("and {}", moveText(board, {move}, refutations[1]) + "!") + ")";
    return text;
}

void App::openProblems() {
    if (variantRefuses(VariantOff::Other)) return;  // a variant's game (#215)
    problem_open_ = true;
    fast_open_    = false;
    alike_open_   = false;
}

void App::solveProblem() {
    if (variantRefuses(VariantOff::Other)) return;  // a variant's game (#215)
    const auto stip = study::parseStipulation(problem_text_);
    if (!stip) {
        boardToast(TR("A stipulation as #2, h#3 or s#4"));
        return;
    }
    auto& b = board_;
    if (problem_job_) problem_job_->progress->cancel = true;
    ProblemJob job;
    job.stipulation = *stip;
    job.board       = boardAt(b.game, b.chess960, b.ply);
    job.progress    = std::make_shared<study::SolveProgress>();
    job.started     = ImGui::GetTime();
    job.result      = std::async(std::launch::async, [stip = *stip, board = job.board, progress = job.progress] {
        ProblemResult r;
        if (stip.kind == study::ProblemKind::Direct)
            r.direct = study::solveDirect(board, stip.moves, *progress);
        else if (stip.kind == study::ProblemKind::Help)
            r.lines = study::solveHelp(board, stip.moves, *progress);
        else
            r.lines = study::solveSelf(board, stip.moves, *progress);
        r.cancelled = progress->cancel.load();
        return r;
    });
    problem_job_    = std::move(job);
    problem_done_.reset();
}

void App::writeProblem() {
    if (variantRefuses(VariantOff::Other)) return;  // a variant's game (#215)
    if (!problem_done_ || !problem_done_->result.direct) return;
    auto& b          = board_;
    const auto& keys = problem_done_->result.direct->keys;
    const auto here  = boardAt(b.game, b.chess960, b.ply);
    if (keys.empty() || here.getFen() != problem_done_->board.getFen()) {
        boardToast(TR("The Board shows another position now: solve it again"));
        return;
    }
    auto before    = boardSnapshot();
    const int line = b.line, ply = b.ply;
    for (const auto& key : keys) {
        // The key, its threat said beside it, then each defence with its first mate.
        for (const auto& d : key.defences) {
            auto [l, p] = playInTree(b.tree, b.chess960, line, ply, key.move);
            if (auto* notes = notesAt(b.tree, l, p); notes && !study::hasText(notes->after, notes->after_langs)) {
                std::string said = TR("key");
                if (!key.threats.empty())
                    said += ", " + trf("threat {}", threatText(problem_done_->board, key.move, key.threats.front()));
                notes->after = said;
            }
            std::tie(l, p) = playInTree(b.tree, b.chess960, l, p, d.move);
            for (std::size_t i = 0; i < d.mates.size() && i < 1; ++i) {
                std::tie(l, p) = playInTree(b.tree, b.chess960, l, p, d.mates[i]);
                if (d.mates.size() > 1)
                    if (auto* notes = notesAt(b.tree, l, p); notes && !study::hasText(notes->after, notes->after_langs))
                        notes->after = TR("dual");
            }
        }
    }
    boardChanged(std::move(before));
    b.game = lineOf(b.tree, b.line);
    showBoardLine(line, ply);
    boardToast(TR("The solution written as variations · Ctrl+Z takes it back"));
}

void App::drawProblemsPanel() {
    const ui::TopicRegion topic(guide::topics::Problems);
    auto& b = board_;
    ImGui::TextUnformatted(TR("Solve as a problem"));
    ImGui::SameLine();
    ImGui::TextDisabled("%s", TR("Escape: the tabs again"));
    if (keyboard::available() && ImGui::IsKeyPressed(ImGuiKey_Escape, false) && !ImGui::GetIO().WantTextInput) {
        problem_open_ = false;
        return;
    }
    // The stipulation, typed or chosen.
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("Stipulation"));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(60));
        char buffer[16] = {};
        problem_text_.copy(buffer, sizeof(buffer) - 1);
        const bool enter =
            ImGui::InputText("##stipulation", buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue);
        problem_text_          = buffer;
        const auto stip        = study::parseStipulation(problem_text_);
        const int n            = stip ? stip->moves : 2;
        const char* kinds[]    = {TR("#N, direct mate"), TR("h#N, helpmate"), TR("s#N, selfmate")};
        const char* prefixes[] = {"#", "h#", "s#"};
        // Wrapped where the column is narrow (the layout side by side).
        for (int i = 0; i < 3; ++i) {
            ui::sameLineOrWrap(ImGui::CalcTextSize(kinds[i]).x + ImGui::GetFrameHeight() + px(8));
            const bool on = stip && static_cast<int>(stip->kind) == i;
            if (ImGui::RadioButton(kinds[i], on)) problem_text_ = prefixes[i] + std::to_string(n);
        }
        ui::sameLineOrWrap(TR("Solve · Enter"));
        if (ui::primaryButton(TR("Solve · Enter")) || enter) solveProblem();
        ImGui::PushTextWrapPos(0);
        if (stip && stip->kind == study::ProblemKind::Help)
            ImGui::TextDisabled("%s", TR("The side to move starts, and both sides cooperate so that it is mated by "
                                         "the other's N-th move."));
        else if (stip && stip->kind == study::ProblemKind::Self)
            ImGui::TextDisabled("%s", TR("The side to move forces the other to mate it in N moves, whatever the other "
                                         "does."));
        else
            ImGui::TextDisabled("%s", TR("The side to move mates in N moves, whatever the other does."));
        ImGui::PopTextWrapPos();
    }
    // A solve is for its position: the Board on another (another game, another move), one under way there is
    // cancelled and one done is not shown, until the Board is back on its position.
    const auto here = boardAt(b.game, b.chess960, b.ply).getFen();
    if (problem_job_ && problem_job_->board.getFen() != here) {
        problem_job_->progress->cancel = true;
        problem_job_.reset();
    }
    // Under way: its progress, Cancel.
    if (problem_job_) {
        if (isReady(problem_job_->result)) {
            ProblemDone done;
            done.stipulation = problem_job_->stipulation;
            done.board       = problem_job_->board;
            done.result      = problem_job_->result.get();
            done.nodes       = problem_job_->progress->nodes.load();
            done.seconds     = ImGui::GetTime() - problem_job_->started;
            problem_done_    = std::move(done);
            problem_job_.reset();
        } else {
            ImGui::TextUnformatted(
                trf("Searching every line… {} positions", ui::formatCount(problem_job_->progress->nodes.load()))
                    .c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton(TR("Cancel"))) problem_job_->progress->cancel = true;
            return;
        }
    }
    if (!problem_done_ || problem_done_->board.getFen() != here) {
        ImGui::PushTextWrapPos(0);
        ImGui::TextDisabled("%s", TR("RookStudio itself searches, not the analysis's engine: an exhaustive search "
                                     "that finds every key (so the cooks), every defence and every mate. An engine "
                                     "finds one mate, not the others."));
        ImGui::PopTextWrapPos();
        return;
    }
    const auto& d    = *problem_done_;
    const auto& from = d.board;
    ImGui::TextDisabled(
        "%s", trf("{} · {} positions · {:.1f} s{}", study::stipulationText(d.stipulation), ui::formatCount(d.nodes),
                  d.seconds, d.result.cancelled ? " · " + std::string(TR("cancelled")) : "")
                  .c_str());
    std::string copy = study::stipulationText(d.stipulation) + " · " + from.getFen() + "\n";
    if (d.result.direct) {
        const auto& r = *d.result.direct;
        if (r.keys.empty()) {
            ImGui::TextUnformatted(TR("No solution: no first move mates in time whatever the defence."));
            copy += TR("No solution.");
        }
        for (const auto& key : r.keys) {
            ImGui::PushID(static_cast<int>(&key - r.keys.data()));
            const auto key_text = problemKeyText(from, key.move);
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", TR("Key"));
            ImGui::SameLine();
            if (ImGui::Button(key_text.c_str())) {
                BoardPreview preview;
                preview.ply = preview.at = b.ply;
                preview.moves            = {chess::uci::moveToUci(key.move, b.chess960)};
                preview.label            = key_text;
                b.preview                = std::move(preview);
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR("A click shows it on the board; Escape hides it."));
            copy += key_text;
            if (!key.threats.empty()) {
                const auto threat = trf("threatens {}", threatText(from, key.move, key.threats.front()));
                ui::sameLineOrWrap(threat.c_str());
                ImGui::TextUnformatted(threat.c_str());
                copy += " " + threat;
            } else if (d.stipulation.moves > 1) {
                ui::sameLineOrWrap(TR("no threat: a zugzwang"));
                ImGui::TextUnformatted(TR("no threat: a zugzwang"));
            }
            if (key.quiet) {
                ui::sameLineOrWrap(TR("· a quiet key: neither a capture nor a check"));
                ImGui::TextDisabled("%s", TR("· a quiet key: neither a capture nor a check"));
            }
            copy += "\n";
            // The defences: those answered as the threat is, together; the others each with its mates.
            const auto same = [&](const std::vector<chess::Move>& mates) {
                return !key.threats.empty() && mates.size() == 1 && mates.front() == key.threats.front();
            };
            int as_threat = 0;
            if (ImGui::BeginTable("##defences", 2, ImGuiTableFlags_SizingStretchProp)) {
                ImGui::TableSetupColumn(TR("Defence"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
                ImGui::TableSetupColumn(TR("Mate"), ImGuiTableColumnFlags_WidthStretch, 1.6f);
                ImGui::TableHeadersRow();
                for (const auto& def : key.defences) {
                    if (same(def.mates)) {
                        ++as_threat;
                        continue;
                    }
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    const auto def_text = moveText(from, {key.move}, def.move);
                    ImGui::TextUnformatted(def_text.c_str());
                    ImGui::TableNextColumn();
                    std::string mates;
                    for (std::size_t i = 0; i < def.mates.size(); ++i)
                        mates += (i > 0 ? " " + std::string(TR("or")) + " " : std::string()) +
                                 moveText(from, {key.move, def.move}, def.mates[i]);
                    if (def.mates.size() > 1) {
                        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                                           (mates + " " + TR("(dual)")).c_str());
                    } else {
                        ImGui::TextUnformatted(mates.c_str());
                    }
                    copy +=
                        def_text + "  " + mates + (def.mates.size() > 1 ? " " + std::string(TR("(dual)")) : "") + "\n";
                }
                if (as_threat > 0) {
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(trn("the {} other", "the {} others", as_threat, as_threat).c_str());
                    ImGui::TableNextColumn();
                    const auto threat_text = moveText(from, {key.move, key.defences.front().move}, key.threats.front());
                    ImGui::TextUnformatted(trf("{}, the threat", threat_text).c_str());
                }
                ImGui::EndTable();
            }
            ImGui::PopID();
        }
        // The cooks, the tries.
        ImGui::Spacing();
        ImGui::TextUnformatted(TR("Cooks"));
        ImGui::SameLine();
        if (r.keys.size() <= 1)
            ImGui::TextDisabled("%s", TR("none: the key is unique."));
        else
            ImGui::TextColored(
                ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                trn("{} key: the problem is cooked", "{} keys: the problem is cooked", r.keys.size(), r.keys.size())
                    .c_str());
        if (!r.tries.empty()) {
            std::string tries;
            for (std::size_t i = 0; i < r.tries.size() && i < 5; ++i)
                tries += (tries.empty() ? "" : " · ") + problemTryText(from, r.tries[i].move, r.tries[i].refutations);
            ImGui::TextUnformatted(TR("Tries"));
            ImGui::SameLine();
            ImGui::PushTextWrapPos(0);
            ImGui::TextUnformatted(tries.c_str());
            ImGui::PopTextWrapPos();
            copy += trf("Tries: {}", tries) + "\n";
        }
    } else if (d.result.lines) {
        const auto& r   = *d.result.lines;
        const bool help = d.stipulation.kind == study::ProblemKind::Help;
        ImGui::TextUnformatted(r.count == 0 ? trf("{}: no solution", study::stipulationText(d.stipulation)).c_str()
                                            : trn("{} solution", "{} solutions", r.count, r.count).c_str());
        copy += trn("{} solution", "{} solutions", r.count, r.count) + "\n";
        for (const auto& line : r.some) {
            std::string text;
            std::vector<chess::Move> before;
            for (const auto m : line) {
                text += (text.empty() ? "" : " ") + moveText(from, before, m);
                before.push_back(m);
            }
            ImGui::TextUnformatted(text.c_str());
            copy += text + "\n";
        }
        if (help && r.count > 2) {
            ImGui::PushTextWrapPos(0);
            ImGui::TextDisabled("%s", TR("A problem has one or two: this is likely a game's position, not a helpmate. "
                                         "The others would be cooks."));
            ImGui::PopTextWrapPos();
        }
    }
    ImGui::Spacing();
    ImGui::BeginDisabled(!d.result.direct || d.result.direct->keys.empty());
    if (ImGui::Button(TR("Write the solution into the game"))) writeProblem();
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", TR("The key and each defence with its mate as variations, the threat said beside the "
                                   "key; Ctrl+Z takes it back."));
    ImGui::SameLine();
    if (ImGui::Button(TR("Copy"))) {
        ImGui::SetClipboardText(copy.c_str());
        boardToast(TR("The solution copied"));
    }
}

}  // namespace fcg
