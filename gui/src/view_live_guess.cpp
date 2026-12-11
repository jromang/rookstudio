// Guessing a live game's next move (#210, mockup M27, Guess, point 17): App's side of live_guess.hpp. While the Board
// follows a broadcast's game, Alt+Shift+G (Ctrl+K "Guess the next move", or the strip's button in the Board's column)
// turns it on; the user's move on the board is then a guess, in blue, never entered into the game, until the game's
// next move arrives and the analysis engine scores it. The strip says the guess, the last one scored and the counts of
// the game and of the round. The training's lock applies: never while a game of the user's is live on Lichess.

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <study/game_tree.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "board_view.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "live_guess.hpp"
#include "pgn_store.hpp"
#include "training_page.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

// Pawns for White, from pawns for the side that played: "+0.28".
std::string whiteText(double pawns, chess::Color mover) {
    const double white = mover == chess::Color::WHITE ? pawns : -pawns;
    if (std::abs(white) >= 50) return white > 0 ? "#+" : "#-";
    return fmt::format("{:+.2f}", white);
}

std::string pointsText(int points) {
    return trn("{} point", "{} points", static_cast<uint64_t>(std::max(0, points)), points);
}

// What a guess scored says: "Played: 12.Ng3 · you: 12.Bc2 · as good by the engine (12.Bc2 +0.33, 12.Ng3 +0.23) · 2
// points".
std::string resultText(const LiveResult& r) {
    if (r.same) return trf("Played: {} · as you guessed · {}", r.played_text, pointsText(r.points));
    if (!r.scored)
        return trf("Played: {} · you: {} · not scored: no engine could weigh it", r.played_text, r.guess_text);
    const auto evals  = fmt::format("{} {}, {} {}", r.guess_text, whiteText(r.guess_pawns, r.mover), r.played_text,
                                    whiteText(r.played_pawns, r.mover));
    const char* words = r.points >= 2   ? N_("as good by the engine")
                        : r.points == 1 ? N_("playable by the engine")
                                        : N_("worse by the engine");
    return trf("Played: {} · you: {} · {} ({}) · {}", r.played_text, r.guess_text, TR(words), evals,
               pointsText(r.points));
}

}  // namespace

std::string App::liveGuessLock() const {
    if (!board_broadcast_)
        return TR(
            "Only while the Board follows a live game: Follow on the board, from a broadcast's mosaic, Lichess TV "
            "or a followed player's games.");
    return training_->lock();  // a game of the user's live on Lichess: fair play
}

void App::toggleLiveGuess() {
    if (!live_guess_) live_guess_ = std::make_unique<LiveGuesser>();
    if (live_guess_->on()) {
        live_guess_->setOn(false);
        return;
    }
    if (const auto why = liveGuessLock(); !why.empty()) {
        boardToast(why);
        return;
    }
    if (!analysisEngine()) {
        boardToast(TR("The guesses are scored by the analysis engine: add one on the Engines page"));
        return;
    }
    live_guess_->setOn(true);
    pollLiveGuess();  // the game followed from now on
}

bool App::liveGuessTakes(chess::Move move) {
    if (!live_guess_ || !live_guess_->on() || !board_broadcast_) return false;
    auto& b        = board_;
    const int last = static_cast<int>(b.tree.main.moves.size());
    // The game's last position only: a move elsewhere would change the game, and end its following.
    if (b.line >= 0 || b.ply != last) {
        boardToast(TR("A guess is played at the game's last position: Back to live first"));
        return true;
    }
    if (live_guess_->guess(last, move)) {
        b.selected.reset();
        b.move_typed.reset();
    }
    return true;
}

void App::pollLiveGuess() {
    if (!live_guess_ || !live_guess_->on()) return;
    // Off once the Board no longer follows a broadcast, or a game of the user's goes live on Lichess.
    if (!liveGuessLock().empty()) {
        live_guess_->setOn(false);
        return;
    }
    if (!live_counts_)
        live_counts_ = std::make_unique<LiveCounts>(storage_.root() / "guess" / "live.json", options_.scripted);
    live_guess_->follow(board_broadcast_->round, board_broadcast_->url, board_.tree.main, board_.chess960);
    loadBoardSettings();
    live_guess_->poll(analysisEngine(), board_.settings.analysis.hash, *live_counts_);
}

void App::liveGuessDecor(BoardDecor& decor) const {
    if (!live_guess_ || !live_guess_->on() || !board_broadcast_) return;
    const auto& b = board_;
    if (b.line >= 0) return;
    const int last         = static_cast<int>(b.tree.main.moves.size());
    const auto blue_square = IM_COL32(47, 111, 222, 110);
    const auto blue_arrow  = IM_COL32(47, 111, 222, 200);
    if (const auto& guess = live_guess_->guessMove(); guess && b.ply == last && live_guess_->guessPly() == last) {
        // The guess waiting, in blue: the game does not change.
        decor.tints.push_back({guess->from(), blue_square});
        decor.tints.push_back({shownTarget(*guess), blue_square});
        decor.arrows.push_back({*guess, blue_arrow});
        return;
    }
    // The last guess scored: its squares in blue on the position after the move that came.
    const auto& r = live_guess_->last();
    if (!r || b.ply != r->ply + 1 || r->ply + 1 > last) return;
    try {
        const auto before = boardAt(b.tree.main, b.chess960, r->ply);
        const auto guess  = chess::uci::uciToMove(before, r->guess);
        if (!r->same) {
            decor.tints.push_back({guess.from(), blue_square});
            decor.tints.push_back({shownTarget(guess), blue_square});
        }
    } catch (const std::exception&) {
    }
}

void App::drawLiveGuessCard() {
    if (!board_broadcast_ || !chessBoard()) return;
    const ui::TopicRegion topic(guide::topics::LiveGuess);
    const bool on  = live_guess_ && live_guess_->on();
    const auto key = keys::name("guess_next");
    if (!on) {
        // The offer, on a line: its key; why not, when it cannot be on.
        const auto lock = liveGuessLock();
        ImGui::BeginDisabled(!lock.empty());
        if (ImGui::SmallButton(trf("Guess the next move · {}", key).c_str())) toggleLiveGuess();
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", lock.empty() ? TR("Your move on the board becomes a guess of the game's next move, "
                                                      "kept apart from the game; the engine scores it when the move "
                                                      "arrives.")
                                                 : lock.c_str());
        return;
    }
    const auto& main  = board_.tree.main;
    const auto mover  = boardAt(main, board_.chess960, static_cast<int>(main.moves.size())).sideToMove();
    const auto& round = board_broadcast_->round;
    const auto game   = live_counts_ ? live_counts_->game(round, board_broadcast_->url) : LiveCount{};
    const auto all    = live_counts_ ? live_counts_->round(round) : LiveCount{};
    ui::beginTinted("##live_guess", ui::ACCENT);
    ImGui::PushTextWrapPos();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Guess the next move"));
    ImGui::PopFont();
    ImGui::SameLine(0, px(10));
    if (ui::chip(trf("on · {}", key).c_str(), true, "live_guess_on")) toggleLiveGuess();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", trf("A click, or {}, turns it off.", key).c_str());
    // The counts: this game's, the round's.
    ImGui::TextDisabled(
        "%s",
        (trn("this game: {} guess, {} as played, {}", "this game: {} guesses, {} as played, {}",
             static_cast<uint64_t>(game.guesses), game.guesses, game.same, pointsText(game.points)) +
         " · " + trn("the round: {} guess", "the round: {} guesses", static_cast<uint64_t>(all.guesses), all.guesses))
            .c_str());
    if (live_guess_->guessMove()) {
        const auto& text = live_guess_->guessText();
        ui::wrapped(mover == chess::Color::WHITE
                        ? trf("Your guess for White: {} (in blue on the board; the game does not change). Waiting for "
                              "the move…",
                              text)
                        : trf("Your guess for Black: {} (in blue on the board; the game does not change). Waiting for "
                              "the move…",
                              text));
    } else if (live_guess_->queued() > 0) {
        ui::wrapped(TR("The engine weighs your guess against the move played…"));
    } else {
        ui::wrapped(mover == chess::Color::WHITE
                        ? TR("Play your guess for White on the board: it is not entered into the game, and you may "
                             "change it until the move arrives.")
                        : TR("Play your guess for Black on the board: it is not entered into the game, and you may "
                             "change it until the move arrives."),
                    true);
    }
    if (const auto& r = live_guess_->last()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        ui::wrapped(resultText(*r));
        ImGui::PopStyleColor();
    }
    if (live_guess_->skipped() > 0)
        ui::wrapped(trn("{} guess left out: the moves came faster than the engine weighs them.",
                        "{} guesses left out: the moves came faster than the engine weighs them.",
                        static_cast<uint64_t>(live_guess_->skipped()), live_guess_->skipped()),
                    true);
    ui::wrapped(TR("The engine scores after the move, with the scale of Guess the moves (as played 3, as good 2, "
                   "playable 1), one thread, about a second each. Each game's and round's guesses are kept with the "
                   "broadcast in your profile."),
                true);
    ImGui::PopTextWrapPos();
    ui::endTinted();
}

}  // namespace fcg
