// An electronic board (#132, mockup M25): a DGT board on a serial port, USB or Bluetooth, connected when the user
// says so or when the board used last is there again; the Board page's game following the moves made on it; what
// differs between the two boards shown square by square until it is set right; its state in a pill on the Board's
// title line and in a detail in the column; what goes wrong said where it happens, with what to do (R7). A DGT clock
// plugged into the board shows the game's clocks and the opponent's move, and writes its times into a game entered
// on the board. The Chess space only: the Engines space does not change.

#include <algorithm>
#include <array>
#include <chrono>
#include <ctime>
#include <optional>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include "app.hpp"
#include "eboard_state.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "keyboard.hpp"
#include "lichess_board.hpp"
#include "sound.hpp"
#include "ui.hpp"
#include "widgets.hpp"

namespace fcg {

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }
ImVec4 colour(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

constexpr ui::Tint BANNER{.edge = 0.45f, .soft_edge = true, .padding = ImVec2(14, 12)};

// The green of a piece to put down, the red of one to take away, the orange of another piece (M25, board 2).
constexpr ImU32 RING_PUT   = IM_COL32(22, 163, 74, 235);
constexpr ImU32 RING_TAKE  = IM_COL32(220, 38, 38, 235);
constexpr ImU32 RING_OTHER = IM_COL32(234, 140, 30, 235);

const char* pieceName(chess::Piece piece) {
    switch (piece.type().internal()) {
        case chess::PieceType::underlying::KING:
            return TR("king");
        case chess::PieceType::underlying::QUEEN:
            return TR("queen");
        case chess::PieceType::underlying::ROOK:
            return TR("rook");
        case chess::PieceType::underlying::BISHOP:
            return TR("bishop");
        case chess::PieceType::underlying::KNIGHT:
            return TR("knight");
        default:
            return TR("pawn");
    }
}

std::string squareText(chess::Square square) { return static_cast<std::string>(square); }

std::string clockText() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return fmt::format("{:02}:{:02}", local.tm_hour, local.tm_min);
}

// The opponent's move as a DGT 3000 shows it: the move alone, eight characters at most. Its display makes dots
// look like "q" ("1...b5" read "IqqqB5" on a real one), so no move number.
std::string clockMoveText(const std::string& san) { return san.substr(0, 8); }

int secondsOf(int64_t ms) { return int((std::max<int64_t>(0, ms) + 500) / 1000); }

// White to move in a Lichess game's state: the side of its first move, then each move.
bool whiteToMove(const lichess::BoardState& s) {
    const auto space = s.initial_fen.find(' ');
    const bool first_w =
        space == std::string::npos || space + 1 >= s.initial_fen.size() || s.initial_fen[space + 1] != 'b';
    return first_w == (s.moves.size() % 2 == 0);
}

std::chrono::milliseconds delayOf(int ms) { return std::chrono::milliseconds(std::clamp(ms, 0, 2000)); }

eboard::OrientationChoice orientationOf(int setting) {
    return setting == 1   ? eboard::OrientationChoice::Normal
           : setting == 2 ? eboard::OrientationChoice::Rotated
                          : eboard::OrientationChoice::Auto;
}

// A corner notice's window, as the other notices at the window's corner are drawn.
bool beginCornerNotice(const char* id, ImU32 tone) {
    const auto* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - px(18),
                                   viewport->WorkPos.y + viewport->WorkSize.y - px(18)),
                            ImGuiCond_Always, ImVec2(1.0f, 1.0f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(px(300), 0), ImVec2(px(440), FLT_MAX));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, colour(ui::mix(ui::CARD_BG, tone, 0.10f)));
    ImGui::PushStyleColor(ImGuiCol_Border, colour(tone));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(14), px(12)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, px(10));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    return ImGui::Begin(id, nullptr,
                        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                            ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDocking);
}

void endCornerNotice() {
    ImGui::End();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

}  // namespace

bool App::eboardShown() const { return chessBoard() && eboard_ && (eboard_->board || !eboard_->offered.empty()); }

bool App::eboardTakesMoves() const {
    // The moves of the board go into the game shown on the Board page, as the mouse's do: the study Board's game, a
    // game against an engine, a game on Lichess (M25, board 5). Not the training sessions, the guided visit, the
    // Lichess bot's games nor the games between engines, whose moves are not the user's.
    // Nor a variant's game (#215): a board knows no drop, no reserve, no explosion.
    const auto& b = board_;
    return chessBoard() && page_ == Page::Board && !display_ && !b.editor && !boardSession() && !visit_ &&
           !botShown() && !b.variantGame() && (b.humanGame() || !(b.watching && b.match));
}

bool App::eboardInGame() const { return eboardTakesMoves() && (board_.humanGame() || onlineShown() || engine_game_); }

std::optional<chess::Move> App::eboardMoveToPlay() const {
    // The opponent's move, on the screen and not yet on the board: the board stands as the position before it.
    if (!eboard_ || !eboard_->board || !eboardInGame()) return std::nullopt;
    const auto& b      = board_;
    const auto& st     = eboard_->follower.state();
    const bool my_turn = (b.humanGame() && b.humanTurn()) || (onlineShown() && onlineMyTurn());
    if (!my_turn || !st.known || st.in_step || b.ply == 0 || b.ply != int(b.game.moves.size()) ||
        eboard_->before.empty() || st.found != eboard_->before.back())
        return std::nullopt;
    return b.game.moves[std::size_t(b.ply - 1)].move;
}

void App::connectEboard(const std::string& port) {
    if (!eboard_) eboard_ = std::make_unique<EboardState>();
    auto& e = *eboard_;
    e.board.reset();
    e.simulated.reset();
    e.board          = eboard::DgtBoard::onPort(port);
    e.port           = port;
    e.ever_connected = false;
    e.stopped        = false;
    e.offered.clear();
    e.follower.setOrientation(orientationOf(board_.settings.eboard.orientation));
    e.follower.reset();
    e.battery_warned = 101;
    auto& s          = board_.settings.eboard;
    if (s.port != port) {
        s.port = port;
        saveBoardSettings();
    }
}

void App::disconnectEboard() {
    if (!eboard_) return;
    auto& e = *eboard_;
    e.board.reset();
    e.simulated.reset();
    e.port.clear();
    e.stopped = true;  // until the user connects it again
    e.unplugged_at.clear();
    e.battery_notice.clear();
}

void App::connectSimulatedEboard(const std::string& scene) {
    if (!eboard_) eboard_ = std::make_unique<EboardState>();
    auto& e     = *eboard_;
    e.simulated = std::make_shared<eboard::SimulatedDgt>();
    if (scene == "denied") {
        // The refusal of a port the user is not allowed (M25, board 6).
        e.board =
            std::make_unique<eboard::DgtBoard>([](eboard::LinkError& error) -> std::unique_ptr<eboard::ByteStream> {
                error.kind  = eboard::LinkError::Kind::PermissionDenied;
                error.port  = "/dev/ttyACM0";
                error.group = "uucp";
                return nullptr;
            });
    } else {
        e.simulated->with([&](eboard::SimulatedDgt::State& st) {
            st.battery  = 97;
            st.charging = false;
            // A DGT 3000 plugged into the board, in its option 25, for a game and the detail (M25, boards 1 and 5).
            st.clock          = scene == "game" || scene == "detail" || scene == "refused";
            st.clock_left     = 15 * 60;
            st.clock_right    = 15 * 60;
            st.clock_option25 = scene != "refused";
            // The board as the game on the screen, then a move the rules forbid (the rook through its pawn), or
            // pieces knocked over.
            if (scene == "impossible") {
                st.codes[std::size_t(eboard::field("a3"))] = st.codes[std::size_t(eboard::field("a1"))];
                st.codes[std::size_t(eboard::field("a1"))] = eboard::dgt::Empty;
            } else if (scene == "editor") {
                // A rook endgame set up on the board, for the editor to follow (M25, board 4).
                st.codes = {};
                for (const auto& [sq, code] : {std::pair{"g2", eboard::dgt::WKing}, std::pair{"a7", eboard::dgt::WRook},
                                               std::pair{"f2", eboard::dgt::WPawn}, std::pair{"g7", eboard::dgt::BKing},
                                               std::pair{"b2", eboard::dgt::BRook}, std::pair{"f7", eboard::dgt::BPawn},
                                               std::pair{"h5", eboard::dgt::BPawn}})
                    st.codes[std::size_t(eboard::field(sq))] = code;
            } else if (scene == "knocked") {
                for (const char* sq : {"d7", "e7", "f7", "c8"}) st.codes[std::size_t(eboard::field(sq))] = 0;
                st.codes[std::size_t(eboard::field("e5"))] = eboard::dgt::BPawn;
            }
            return 0;
        });
        e.board = std::make_unique<eboard::DgtBoard>(e.simulated->opener());
    }
    if (scene == "play") {
        // A game begun on the board, then one move taken back and another played instead: 1.e4 e5 2.Nf3, ...Nc6
        // put back, ...d6.
        const double t = ImGui::GetTime();
        e.hands        = {{t + 0.6, "e2", "e4"}, {t + 1.2, "e7", "e5"}, {t + 1.8, "g1", "f3"},
                          {t + 2.4, "b8", "c6"}, {t + 3.0, "c6", "b8"}, {t + 3.6, "d7", "d6"}};
    }
    e.port           = "/dev/ttyACM0";
    e.ever_connected = false;
    e.stopped        = false;
    e.follower.reset();
    e.panel       = scene == "detail" || scene == "game" || scene == "refused";
    e.open_editor = scene == "editor";                      // once the Board shows, the view being switched first
    e.start_game  = scene == "game" || scene == "refused";  // a game against the Play page's engine, 1.e4 made
    if (e.start_game) e.hands = {{ImGui::GetTime() + 1.5, "e2", "e4"}};
}

void App::pollEboard() {
    if (!eboard_) eboard_ = std::make_unique<EboardState>();
    auto& e          = *eboard_;
    auto& b          = board_;
    const auto& set  = b.settings.eboard;
    const double now = ImGui::GetTime();

    // No board: the ports looked at every two seconds, in the Chess space only, never in a scripted run (no device
    // is opened there). Only a port that names a DGT board is offered; none is opened without the user's word, but
    // the board used last, when it is back.
    eboardHoldClock();
    if (!e.board) {
        if (!chessBoard() || options_.scripted || now - e.scanned_at < 2.0) return;
        e.scanned_at     = now;
        e.ports          = eboard::listPorts();
        const auto there = [&](const std::string& port) {
            return std::any_of(e.ports.begin(), e.ports.end(), [&](const auto& p) { return p.port == port; });
        };
        if (!e.stopped && set.reconnect && !set.port.empty() && there(set.port)) {
            connectEboard(set.port);
            return;
        }
        if (!e.offered.empty() && !there(e.offered)) e.offered.clear();
        if (e.offered.empty())
            for (const auto& p : e.ports)
                if (p.likely_board && !e.declined.count(p.port)) {
                    e.offered = p.port;
                    break;
                }
        return;
    }

    if (e.open_editor && chessBoard() && page_ == Page::Board && ImGui::GetFrameCount() > 2) {
        e.open_editor = false;
        openPositionEditor();
    }
    if (e.start_game && chessBoard() && page_ == Page::Board && ImGui::GetFrameCount() > 2) {
        e.start_game = false;
        if (startEngineGame(chess::Color::WHITE)) page_ = Page::Board;
    }
    while (e.simulated && !e.hands.empty() && now >= e.hands.front().at) {
        e.simulated->move(e.hands.front().from.c_str(), e.hands.front().to.c_str());
        e.hands.erase(e.hands.begin());
    }
    for (const auto& event : e.board->takeEvents()) {
        using K = eboard::BoardEvent::Kind;
        switch (event.kind) {
            case K::Connected:
                e.ever_connected = true;
                e.unplugged_at.clear();
                e.follower.reset();
                break;
            case K::Disconnected: {
                const auto snap = e.board->snapshot();
                // Lost while a game was on the screen: said at the corner; it reconnects by itself (M25, board 6).
                if (e.ever_connected && snap.error && snap.error->kind == eboard::LinkError::Kind::Lost &&
                    !b.game.moves.empty())
                    e.unplugged_at = clockText();
                break;
            }
            case K::Battery: {
                const auto snap = e.board->snapshot();
                if (!snap.battery || set.battery_warn == 2) break;
                const int level = snap.battery->percent;
                if (snap.battery->charging) {
                    e.battery_warned = 101;
                    e.battery_notice.clear();
                    break;
                }
                for (const int threshold : {10, 20}) {
                    if (threshold == 20 && set.battery_warn == 1) continue;
                    if (level <= threshold && e.battery_warned > threshold) {
                        e.battery_warned = threshold;
                        e.battery_notice =
                            trf("Battery of the DGT board: {} %. Plug in its USB cable; it keeps working while it "
                                "charges.",
                                level);
                        break;
                    }
                }
                break;
            }
            case K::Clock: {
                // The side whose time runs, from two readings in a row: what a press of the lever stops.
                const auto snap = e.board->snapshot();
                if (!snap.clock) {
                    e.clock_last.reset();
                    e.clock_running = -1;
                    break;
                }
                if (e.clock_last) {
                    const auto &l = *e.clock_last, &r = *snap.clock;
                    if (r.left_seconds < l.left_seconds && r.right_seconds == l.right_seconds) e.clock_running = 0;
                    if (r.right_seconds < l.right_seconds && r.left_seconds == l.left_seconds) e.clock_running = 1;
                }
                e.clock_last = snap.clock;
                break;
            }
            case K::Lever:
                eboardLever();
                break;
            case K::Squares:
                break;
        }
    }
    driveEboardClock();

    if (!chessBoard()) return;
    const auto snap = e.board->snapshot();
    // The position editor open: it follows the board's pieces, live (M25, board 4); the game waits.
    if (b.editor) {
        if (!e.editor_open) e.editor_follow = true;
        e.editor_open = true;
        if (!e.editor_follow || !snap.connected || !snap.squares_known) return;
        auto orientation = e.follower.state().orientation_known
                               ? std::optional(e.follower.state().orientation)
                               : eboard::orientationOf(snap.codes, eboard::squaresOf(chess::Board()));
        const auto found = eboard::fromBoard(snap.codes, orientation.value_or(eboard::Orientation::Normal));
        if (found != b.editor->squares) {
            b.editor->squares = found;
            b.editor->ep_file = -1;
            b.editor->said.clear();
            b.editor->fen_text = editorFen(*b.editor);
        }
        return;
    }
    e.editor_open = false;
    // The game shown following the board: the positions before the one shown, made again when the game changes. Not a
    // variant's game (#215), whose positions are no chess::Board's.
    e.follower.setDelay(delayOf(set.delay_ms));
    if (!snap.connected || b.variantGame()) return;
    const chess::Board shown = boardAt(b.game, b.chess960, b.ply);
    const std::uint64_t key  = shown.hash() ^ (std::uint64_t(b.ply) << 48) ^ std::uint64_t(b.game.moves.size());
    if (key != e.before_key) {
        e.before_key = key;
        e.before.clear();
        chess::Board walk = boardAt(b.game, b.chess960, 0);
        for (int i = 0; i < b.ply && i < int(b.game.moves.size()); ++i) {
            e.before.push_back(eboard::squaresOf(walk));
            if (i == b.ply - 1) e.previous = walk;
            walk.makeMove(b.game.moves[std::size_t(i)].move);
        }
    }
    const bool was_in_step = e.follower.state().in_step;
    const auto step =
        e.follower.update(snap, shown, e.before, b.ply > 0 ? &e.previous : nullptr, eboard::Follower::Clock::now());
    const auto& state = e.follower.state();
    if (state.known && !state.in_step && state.settled) e.differed = true;
    if (state.in_step && !was_in_step && e.differed) {
        e.differed      = false;
        e.agreed_at     = now;
        e.banner_hidden = false;
        if (set.agree_sound && sound::ready()) sound::play(sound::Kind::Notify);
    }
    if (step.kind == eboard::Follower::Step::Kind::None || !eboardTakesMoves()) return;
    if (eboardInGame()) {
        // A game played: one move of the user's at a time, as a click plays it (sent to Lichess at once, to the
        // engine at its turn); a take-back on the board takes back nothing, the board is set again.
        if (step.kind == eboard::Follower::Step::Kind::Moves && step.moves.size() == 1) boardPlayAsked(step.moves[0]);
        return;
    }
    if (step.take_back > 0) showBoardLine(b.line, std::max(0, b.ply - step.take_back));
    for (const auto move : step.moves) boardPlay(move);
    // A move made: the clock's time for it, when its lever was pressed a moment before (else at the next press).
    if (step.take_back == 0 && step.moves.size() == 1) {
        e.board_move = {now, b.line, b.ply};
        if (e.lever && now - e.lever->at < 3.0 && eboardClockTimes(e.lever->left_s, e.lever->right_s, e.lever->side))
            e.board_move.at = -1e9;
        e.lever.reset();
    }
}

void App::eboardHoldClock() {
    // Against an engine, the user's clock does not run until the engine's move stands on the board (M25, board 5).
    auto& b = board_;
    if (!b.match || !b.humanGame()) return;
    auto& e            = *eboard_;
    const auto& st     = e.follower.state();
    const bool follows = e.board && !b.editor && eboardTakesMoves() && st.known && e.board->snapshot().connected;
    b.match->followedByBoard(follows);
    const int moves = int(b.game.moves.size());
    if (follows && b.humanTurn() && st.in_step && b.ply == moves && int(b.match_state.current.moves.size()) == moves)
        b.match->releaseClock(moves);
}

void App::driveEboardClock() {
    auto& e          = *eboard_;
    const auto& b    = board_;
    const auto& set  = b.settings.eboard;
    const auto snap  = e.board->snapshot();
    const double now = ImGui::GetTime();
    using eboard::dgt::ClockRun;
    if (!snap.connected || !snap.clock) {
        e.clock_key.clear();
        e.clock_text.clear();
        return;
    }
    // A clock come (again): it knows nothing of what it was told.
    if (snap.clock_generation != e.clock_generation) {
        e.clock_generation = snap.clock_generation;
        e.clock_key.clear();
        e.clock_text.clear();
    }
    // The game's clocks, White's and Black's now, and the side running (-1 none): set on the clock each time they
    // change course (a move, a turn held or begun); it counts by itself meanwhile.
    std::optional<std::array<int64_t, 2>> times;
    int running = -1;
    std::string key;
    if (set.clock_show && eboardInGame()) {
        const auto steady = std::chrono::steady_clock::now();
        if (b.humanGame() && b.match_state.timed(0) && b.match_state.timed(1)) {
            const auto& st = b.match_state;
            times          = std::array<int64_t, 2>{st.clockNow(0, steady), st.clockNow(1, steady)};
            if (st.thinking && !st.held && !st.paused) running = *st.thinking == chess::Color::WHITE ? 0 : 1;
            // A delay (#218): the clock is set running once it has passed, from one period to the next as from one
            // move to the next; stopped by a pause.
            bool waits = false;
            if (running >= 0) {
                const auto delay = clockDelayMs(st.controls[std::size_t(running)], st.madeBy(running));
                const auto spent =
                    st.think_used +
                    std::chrono::duration_cast<std::chrono::milliseconds>(steady - st.think_start).count();
                if (spent < delay) {
                    waits   = true;
                    running = -1;
                }
            }
            key =
                fmt::format("engine:{}:{}:{}:{}:{}", st.current.moves.size(), running, st.takebacks, st.paused, waits);
        } else if (onlineShown() && online_game_->state.clock_ms >= 0) {
            // Lichess's clocks, as it last told them; they run once both sides have moved.
            const auto& gs = online_game_->state;
            times          = std::array<int64_t, 2>{gs.white_ms, gs.black_ms};
            if (gs.moves.size() >= 2 && gs.status == "started") {
                running = whiteToMove(gs) ? 0 : 1;
                (*times)[std::size_t(running)] -=
                    std::chrono::duration_cast<std::chrono::milliseconds>(steady - gs.told).count();
            }
            key =
                fmt::format("lichess:{}:{}:{}:{}", gs.id, gs.moves.size(), running, gs.told.time_since_epoch().count());
        }
    }
    // Refused (the clock out of its option 25): tried again now and then, until the user sets it.
    if (snap.clock_refused && now - e.clock_sent.at > 3.0) e.clock_key.clear();
    if (times) {
        if (key != e.clock_key) {
            e.clock_key       = key;
            const bool wl     = set.clock_white_left;
            const int left_s  = secondsOf((*times)[wl ? 0 : 1]);
            const int right_s = secondsOf((*times)[wl ? 1 : 0]);
            const auto run    = running < 0 ? ClockRun::None : (running == 0) == wl ? ClockRun::Left : ClockRun::Right;
            e.board->sendClock(eboard::dgt::clockSetAndRun(left_s, right_s, run));
            e.clock_sent = {left_s, right_s, run, now};
        }
    } else if (!e.clock_key.empty()) {
        // The game over, or left: the clock stopped where it stands.
        e.clock_key.clear();
        auto sent     = e.clock_sent;
        const int ran = int(now - sent.at);
        if (sent.run == ClockRun::Left) sent.left_s = std::max(0, sent.left_s - ran);
        if (sent.run == ClockRun::Right) sent.right_s = std::max(0, sent.right_s - ran);
        e.board->sendClock(eboard::dgt::clockSetAndRun(sent.left_s, sent.right_s, ClockRun::None));
    }
    // The opponent's move over the times, with a beep, until it stands on the board (M25, board 5).
    std::string text;
    if (set.move_on_clock && eboardMoveToPlay()) text = clockMoveText(b.game.moves[std::size_t(b.ply - 1)].san);
    if (text != e.clock_text) {
        e.clock_text = text;
        e.board->sendClock(text.empty() ? eboard::dgt::clockShowTimes() : eboard::dgt::clockText(text, true));
    }
}

void App::eboardLever() {
    auto& e         = *eboard_;
    const auto snap = e.board->snapshot();
    if (!snap.clock) return;
    const auto r      = *snap.clock;
    const int stopped = e.clock_running;
    e.clock_running   = stopped < 0 ? -1 : 1 - stopped;
    e.clock_last      = r;
    // A game entered on the board, the clock counting by itself: the time of the side it stopped goes on the move
    // just made, or on the one the board takes next (the lever pressed before the pieces stood still).
    if (!board_.settings.eboard.clock_clk || eboardInGame() || !eboardTakesMoves() || !e.clock_key.empty()) return;
    const double now = ImGui::GetTime();
    if (now - e.board_move.at < 5.0 && eboardClockTimes(r.left_seconds, r.right_seconds, stopped)) {
        e.board_move.at = -1e9;
        return;
    }
    e.lever = EboardState::LeverPress{now, r.left_seconds, r.right_seconds, stopped};
}

bool App::eboardClockTimes(int left_s, int right_s, int side) {
    auto& b = board_;
    auto& e = *eboard_;
    auto* m = moveAt(b.tree, e.board_move.line, e.board_move.ply);
    if (!m || m->clock_ms) return false;
    if (side < 0) side = (m->mover == chess::Color::WHITE) == b.settings.eboard.clock_white_left ? 0 : 1;
    // Written in place: the move's own change carries it (Ctrl+Z takes both away).
    m->clock_ms = int64_t(side == 0 ? left_s : right_s) * 1000;
    b.game      = lineOf(b.tree, b.line);
    return true;
}

float App::eboardPillWidth() {
    if (!eboardShown() || !eboard_->board) return 0;
    return ImGui::CalcTextSize("DGT · 100 %  ").x + px(40);
}

void App::drawEboardPill() {
    if (!eboardShown() || !eboard_->board) return;
    auto& e         = *eboard_;
    const auto snap = e.board->snapshot();
    const auto& st  = e.follower.state();
    std::string text;
    ImU32 tone = ui::GOOD;
    if (snap.connected) {
        text = "DGT";
        if (snap.battery) text += fmt::format(" · {} %", snap.battery->percent);
        if (eboardMoveToPlay()) {
            text = TR("DGT · their move");
            tone = ui::ACCENT;
        } else if (st.known && !st.in_step && st.settled && e.differed) {
            text = trn("DGT · ≠ {} square", "DGT · ≠ {} squares", st.differences.size(), st.differences.size());
            tone = ui::WARN;
        }
    } else if (snap.error && (snap.error->kind == eboard::LinkError::Kind::PermissionDenied ||
                              snap.error->kind == eboard::LinkError::Kind::Busy ||
                              snap.error->kind == eboard::LinkError::Kind::NoAnswer)) {
        text = TR("DGT · not connected");
        tone = ui::BAD;
    } else {
        text = e.ever_connected ? TR("Reconnecting…") : TR("Connecting…");
        tone = ui::WARN;
    }
    ImGui::PushStyleColor(ImGuiCol_Button, colour(ui::mix(ui::CARD_BG, tone, 0.18f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, colour(ui::mix(ui::CARD_BG, tone, 0.30f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, colour(ui::mix(ui::CARD_BG, tone, 0.40f)));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, px(12));
    const ImVec2 at         = ImGui::GetCursorScreenPos();
    const std::string label = "      " + text + "###eboard_pill";
    if (ImGui::Button(label.c_str())) e.panel = !e.panel;
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    const float h = ImGui::GetItemRectSize().y;
    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(at.x + px(14), at.y + h / 2), px(4), tone);
    if (snap.connected && snap.battery && snap.battery->charging)
        ImGui::GetWindowDrawList()->AddText(ImVec2(at.x + ImGui::GetItemRectSize().x - px(14), at.y + px(3)),
                                            ImGui::GetColorU32(ImGuiCol_Text), "+");
    ui::topic(guide::topics::ElectronicBoards);
    if (ImGui::IsItemHovered()) {
        std::string tip = trf("Electronic board DGT, {}{}.", e.port,
                              snap.battery ? trf(", battery {} %{}", snap.battery->percent,
                                                 snap.battery->charging ? TR(", charging") : "")
                                           : std::string());
        tip += "\n";
        tip += TR("Click: its detail. Also called an e-board.");
        ImGui::SetTooltip("%s", tip.c_str());
    }
}

void App::eboardDecor(BoardDecor& decor) {
    if (!eboardShown() || !eboard_->board) return;
    // The opponent's move to play on the board: an arrow, dashed, and its two squares (M25, board 5).
    if (const auto move = eboardMoveToPlay()) {
        decor.arrows.push_back({*move, RING_PUT, true});
        return;
    }
    if (eboard_->banner_hidden) return;
    const auto& st = eboard_->follower.state();
    if (!st.known || st.in_step || !st.settled) return;
    for (const auto& d : st.differences) {
        if (d.found == chess::Piece::NONE) {
            decor.rings.push_back({d.square, RING_PUT, true});
        } else if (d.wanted == chess::Piece::NONE) {
            decor.rings.push_back({d.square, RING_TAKE, false});
        } else {
            decor.rings.push_back({d.square, RING_OTHER, false});
        }
    }
}

void App::takeEboardPosition() {
    if (!eboard_ || !eboard_->board) return;
    const auto& st = eboard_->follower.state();
    if (!st.known) return;
    auto& b = board_;
    PositionEditor editor;
    editor.squares  = st.found;
    editor.chess960 = b.chess960;
    editor.stm      = boardAt(b.game, b.chess960, b.ply).sideToMove();
    // Castling where the king and the rook stand on their squares.
    const auto at = [&](const char* sq, chess::Piece p) {
        return st.found[std::size_t(chess::Square(sq).index())] == p;
    };
    using P          = chess::Piece;
    editor.castle[0] = at("e1", P::WHITEKING) && at("h1", P::WHITEROOK);
    editor.castle[1] = at("e1", P::WHITEKING) && at("a1", P::WHITEROOK);
    editor.castle[2] = at("e8", P::BLACKKING) && at("h8", P::BLACKROOK);
    editor.castle[3] = at("e8", P::BLACKKING) && at("a8", P::BLACKROOK);
    b.editor         = editor;
    b.selected.reset();
    page_ = Page::Board;
}

void App::eboardEditorTouched() {
    if (eboard_) eboard_->editor_follow = false;
}

void App::drawEboardEditorSource() {
    if (!chessBoard() || !eboard_ || !eboard_->board || !board_.editor) return;
    auto& e         = *eboard_;
    auto& editor    = *board_.editor;
    const auto snap = e.board->snapshot();
    const ui::TopicRegion topic(guide::topics::ElectronicBoards);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Source"));
    ImGui::SameLine();
    if (ImGui::RadioButton(TR("The mouse##editor_source"), !e.editor_follow)) e.editor_follow = false;
    ImGui::SameLine();
    if (ImGui::RadioButton(TR("The electronic board##editor_source"), e.editor_follow)) e.editor_follow = true;
    if (e.editor_follow) {
        ImGui::SameLine();
        ImGui::TextColored(colour(snap.connected ? ui::GOOD : ui::WARN), "%s", snap.connected ? "●" : "○");
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("%s", TR("The editor follows the electronic board: set the pieces, the screen shows them "
                                     "at once. The board does not know who is to move: N changes it. A click on the "
                                     "board here takes the editor back to the mouse."));
        ImGui::PopTextWrapPos();
        if (keyboard::available() && ImGui::IsKeyPressed(ImGuiKey_N, false) && !ImGui::GetIO().KeyCtrl &&
            !ImGui::GetIO().KeyAlt) {
            editor.stm      = editor.stm == chess::Color::WHITE ? chess::Color::BLACK : chess::Color::WHITE;
            editor.fen_text = editorFen(editor);
        }
    }
    ImGui::Spacing();
}

void App::drawEboardBanner() {
    if (!eboardShown() || !eboard_->board) return;
    auto& e         = *eboard_;
    const auto snap = e.board->snapshot();
    const ui::TopicRegion topic(guide::topics::ElectronicBoards);

    // A port the board cannot be reached on: what to do (R7).
    if (!snap.connected && snap.error) {
        using K       = eboard::LinkError::Kind;
        const auto& r = *snap.error;
        if (r.kind != K::PermissionDenied && r.kind != K::Busy && r.kind != K::NoAnswer) return;
        const ui::Tinted banner("eboard_error", ui::BAD, BANNER);
        ui::inlineIcon(ui::Icon::Alert, ui::BAD);
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::PushTextWrapPos(0.0f);
        if (r.kind == K::PermissionDenied) {
            ImGui::TextColored(colour(ui::BAD), "%s", trf("{}: access refused", r.port).c_str());
            const std::string command = fmt::format("sudo usermod -aG {} $USER", r.group.empty() ? "uucp" : r.group);
            if (!r.group.empty()) {
                ImGui::TextWrapped("%s", trf("The DGT board's port belongs to the group {}, which you are not in. Add "
                                             "yourself to the group, then log out and in again:",
                                             r.group)
                                             .c_str());
            } else {
                ImGui::TextWrapped("%s", TR("The system refuses the DGT board's port to you. Add yourself to the "
                                            "group that owns it, then log out and in again:"));
            }
            ImGui::TextDisabled("%s", command.c_str());
            if (ImGui::SmallButton(TR("Copy the command"))) ImGui::SetClipboardText(command.c_str());
            ImGui::SameLine();
        } else if (r.kind == K::Busy) {
            ImGui::TextColored(colour(ui::BAD), "%s", trf("{} is already open in another program", r.port).c_str());
            ImGui::TextWrapped("%s", TR("Close the program that uses the DGT board (another chess program, a clock "
                                        "driver), then try again."));
        } else {
            ImGui::TextColored(colour(ui::BAD), "%s", trf("{} does not answer as a DGT board", r.port).c_str());
            ImGui::TextWrapped("%s", TR("No answer at 9600 baud: this port probably holds another device."));
        }
        if (ImGui::SmallButton(TR("Try again"))) connectEboard(e.port);
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Disconnect"))) disconnectEboard();
        ImGui::SameLine();
        ui::guideLink("eboard_error_help", guide::topics::ElectronicBoards);
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
        return;
    }

    // The game's clocks sent to a DGT clock that refuses them: it is not in its option 25 (R7).
    if (snap.connected && snap.clock && snap.clock_refused && eboardInGame() && board_.settings.eboard.clock_show) {
        const ui::Tinted banner("eboard_clock_refused", ui::WARN, BANNER);
        ui::inlineIcon(ui::Icon::Alert, ui::WARN);
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextColored(colour(ui::WARN), "%s", TR("The DGT clock does not take the game's times"));
        ImGui::TextDisabled("%s", TR("Put it in its option 25: switch it off and on, choose 25 with + and −, then "
                                     "confirm with the middle button. The times are sent again by themselves."));
        if (ImGui::SmallButton(TR("Leave the clock alone"))) {
            board_.settings.eboard.clock_show = false;
            saveBoardSettings();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", TR("The game's clocks are no longer shown on the DGT clock (Settings › Electronic "
                                       "board)."));
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
    }

    if (!snap.connected || board_.editor) return;  // the editor follows the board: nothing to set right
    const auto& st   = e.follower.state();
    const double now = ImGui::GetTime();
    if (st.in_step) {
        if (now - e.agreed_at < 1.0) {
            const ui::Tinted banner("eboard_agreed", ui::GOOD, BANNER);
            ui::inlineIcon(ui::Icon::Check, ui::GOOD);
            ImGui::SameLine();
            ImGui::TextColored(colour(ui::GOOD), "%s", TR("The two boards agree"));
        }
        return;
    }
    if (const auto move = eboardMoveToPlay()) {
        // Its move, shown large until it stands on the board (M25, board 5).
        const auto& b         = board_;
        const auto before     = boardAt(b.game, b.chess960, b.ply - 1);
        const std::string who = onlineShown()  ? onlineOpponent()
                                : engine_game_ ? engine_game_->kept.engine
                                               : std::string(TR("Your opponent"));
        const ui::Tinted banner("eboard_their_move", ui::ACCENT, BANNER);
        ui::inlineIcon(ui::Icon::Board, ui::ACCENT);
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.4f);
        ImGui::TextUnformatted(
            fmt::format("{}  {} → {}", ui::numbered(before, *move), squareText(move->from()), squareText(move->to()))
                .c_str());
        ImGui::PopFont();
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("%s", trf("{} played it: play it for them on the electronic board.", who).c_str());
        if (onlineShown()) ImGui::TextDisabled("%s", TR("Your clock is already running on Lichess."));
        ImGui::PopTextWrapPos();
        drawVoiceSaid();  // said aloud as it was played, Alt+S again (#250)
        ImGui::EndGroup();
        return;
    }
    if (!st.known || !st.settled || e.banner_hidden) return;
    const int n = int(st.differences.size());
    const ui::Tinted banner("eboard_differs", ui::WARN, BANNER);
    ui::inlineIcon(ui::Icon::Board, ui::WARN);
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::PushTextWrapPos(0.0f);
    if (st.impossible) {
        const auto& m = *st.impossible;
        ImGui::TextColored(colour(ui::WARN), "%s",
                           trf("Impossible move: the {} on {} cannot go to {}. Put it back on {}.", pieceName(m.piece),
                               squareText(m.from), squareText(m.to), squareText(m.from))
                               .c_str());
        ImGui::TextDisabled("%s", TR("Nothing goes into the game. If the move is meant (a game copied wrongly), take "
                                     "the board's position."));
    } else if (const auto& b = board_; st.waiting && eboardInGame() && b.ply > 0 && b.ply == int(b.game.moves.size()) &&
                                       ((b.humanGame() && b.humanTurn()) || (onlineShown() && onlineMyTurn()))) {
        // Another move than the opponent's made for them (M25, board 6).
        const auto move   = b.game.moves[std::size_t(b.ply - 1)].move;
        const auto before = boardAt(b.game, b.chess960, b.ply - 1);
        ImGui::TextColored(colour(ui::WARN), "%s",
                           trf("That is not your opponent's move: they played {} ({} → {}). Set the board as the "
                               "screen.",
                               ui::numbered(before, move), squareText(move.from()), squareText(move.to()))
                               .c_str());
        ImGui::TextDisabled("%s", TR("Nothing is sent while the two boards differ."));
    } else if (st.waiting) {
        ImGui::TextColored(colour(ui::WARN), "%s",
                           trn("Set the electronic board as the screen: {} square differs",
                               "Set the electronic board as the screen: {} squares differ", n, n)
                               .c_str());
        ImGui::TextDisabled("%s", TR("No move is taken from the board until then. The mouse and the keyboard work as "
                                     "usual, and the squares to set right follow the screen."));
    } else {
        ImGui::TextColored(
            colour(ui::WARN), "%s",
            trn("The board moved: {} square differs", "The board moved: {} squares differ", n, n).c_str());
        ImGui::TextDisabled("%s", TR("Set the pieces as on the screen; no move is taken while they differ."));
    }
    // The squares, as text too: green to put down, red to take away, orange another piece.
    std::string squares;
    for (const auto& d : st.differences) {
        if (!squares.empty()) squares += "  ";
        squares += squareText(d.square);
    }
    ImGui::TextDisabled("%s", squares.c_str());
    if (ImGui::SmallButton(TR("Take the board's position…"))) takeEboardPosition();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("The position editor opens with the board's pieces; the game is not touched, and "
                                   "the editor can be cancelled."));
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Hide · Esc")) || (keyboard::available() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)))
        e.banner_hidden = true;
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();
}

void App::drawEboardPanel() {
    if (!eboardShown() || !eboard_->board || !eboard_->panel) return;
    auto& e         = *eboard_;
    const auto snap = e.board->snapshot();
    const ui::TopicRegion topic(guide::topics::ElectronicBoards);
    const ui::Tinted card("eboard_panel", ui::ACCENT, BANNER);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Electronic board"));
    ImGui::PopFont();
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - px(16));
    if (ImGui::SmallButton("×##eboard_close")) e.panel = false;
    const float label = px(110);
    const auto row    = [&](const char* name, const std::string& value) {
        ImGui::TextDisabled("%s", name);
        ImGui::SameLine(label);
        ImGui::TextUnformatted(value.c_str());
    };
    row(TR("Board"), snap.serial.empty() ? std::string("DGT") : trf("DGT · no. {}", snap.serial));
    if (!snap.version.empty()) row(TR("Firmware"), snap.version);
    row(TR("Port"), e.port);
    std::string state = snap.connected ? TR("Connected") : e.ever_connected ? TR("Reconnecting…") : TR("Connecting…");
    if (snap.connected && snap.battery)
        state += trf(" · battery {} %{}", snap.battery->percent, snap.battery->charging ? TR(", charging") : "");
    row(TR("State"), state);
    if (snap.connected) {
        std::string clock = TR("none plugged into the board");
        if (snap.clock) {
            const auto hms = [](int t) { return fmt::format("{}:{:02}:{:02}", t / 3600, t / 60 % 60, t % 60); };
            clock          = trf("left {} · right {}", hms(snap.clock->left_seconds), hms(snap.clock->right_seconds));
            if (snap.clock->running) clock += TR(" · running");
            if (!snap.clock_version.empty()) clock = trf("DGT, version {} · ", snap.clock_version) + clock;
        }
        row(TR("Clock"), clock);
        if (snap.clock && snap.clock_refused) {
            ImGui::SameLine();
            ImGui::TextColored(colour(ui::WARN), "%s", TR("not in its option 25"));
        }
    }
    const auto& st = e.follower.state();
    row(TR("Lies"), !st.orientation_known ? std::string(TR("not known yet: set up the start position"))
                    : st.orientation == eboard::Orientation::Normal ? std::string(TR("normally"))
                                                                    : std::string(TR("turned round")));
    if (ImGui::SmallButton(TR("Turn the board round"))) e.follower.flip();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("Read the board the other way round, until it is connected again."));
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Disconnect"))) disconnectEboard();
    ImGui::SameLine();
    if (ImGui::SmallButton(TR("Settings…"))) page_ = Page::Settings;
}

void App::drawEboardNotice() {
    if (!chessBoard() || !eboard_ || liveGameOn()) return;
    auto& e = *eboard_;
    // One at a time: a board unplugged during a game, the battery, a DGT board plugged in.
    if (!e.unplugged_at.empty() && e.board) {
        if (beginCornerNotice("##eboard_unplugged", ui::WARN)) {
            const ui::TopicRegion topic(guide::topics::ElectronicBoards);
            ImGui::PushTextWrapPos(px(420));
            ui::inlineIcon(ui::Icon::WifiOff, ui::WARN);
            ImGui::SameLine();
            ImGui::TextUnformatted(trf("DGT board unplugged at {}", e.unplugged_at).c_str());
            ImGui::TextDisabled("%s", TR("The game goes on on the screen: play with the mouse, or plug the board in "
                                         "again; its position will be compared with the game's."));
            if (ImGui::Button(TR("OK##eboard_unplugged"))) e.unplugged_at.clear();
            ImGui::SameLine();
            if (ImGui::Button(TR("Disconnect##eboard_unplugged"))) disconnectEboard();
            ImGui::PopTextWrapPos();
        }
        endCornerNotice();
        return;
    }
    if (!e.battery_notice.empty()) {
        if (beginCornerNotice("##eboard_battery", ui::WARN)) {
            ImGui::PushTextWrapPos(px(420));
            ui::inlineIcon(ui::Icon::Zap, ui::WARN);
            ImGui::SameLine();
            ImGui::TextUnformatted(e.battery_notice.c_str());
            if (ImGui::Button(TR("Understood"))) e.battery_notice.clear();
            ImGui::PopTextWrapPos();
        }
        endCornerNotice();
        return;
    }
    if (!e.offered.empty() && !e.board) {
        if (beginCornerNotice("##eboard_offered", ui::ACCENT)) {
            const ui::TopicRegion topic(guide::topics::ElectronicBoards);
            ImGui::PushTextWrapPos(px(420));
            ui::inlineIcon(ui::Icon::Board, ui::ACCENT);
            ImGui::SameLine();
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
            ImGui::TextUnformatted(TR("A DGT board is plugged in"));
            ImGui::PopFont();
            ImGui::TextDisabled("%s", trf("On {}. Use it to enter games, set up positions and analyse with real "
                                          "pieces.",
                                          e.offered)
                                          .c_str());
            const std::string port = e.offered;
            const bool enter =
                keyboard::available() && ImGui::IsKeyPressed(ImGuiKey_Enter, false) && page_ == Page::Board;
            if (ui::primaryButton(TR("Use it · Enter")) || enter) connectEboard(port);
            ImGui::SameLine();
            if (ImGui::Button(TR("Not now"))) {
                e.declined.insert(port);
                e.offered.clear();
            }
            ImGui::PopTextWrapPos();
        }
        endCornerNotice();
    }
}

void App::drawEboardSettings(float label) {
    if (!eboard_) eboard_ = std::make_unique<EboardState>();
    auto& e = *eboard_;
    auto& s = board_.settings.eboard;
    ui::label(TR("Electronic board"), label);
    ui::topic(guide::topics::ElectronicBoards);
    ImGui::BeginGroup();
    ImGui::TextDisabled("%s", TR("For this profile, in every view. A DGT board on USB, or paired over Bluetooth in the "
                                 "system's settings first."));
    bool changed = false;
    // The ports: the one in use, the others, each with what the system says it is.
    if (!options_.scripted && ImGui::GetTime() - e.scanned_at > 2.0) {
        e.scanned_at = ImGui::GetTime();
        e.ports      = eboard::listPorts();
    }
    if (e.ports.empty() && !e.board) ImGui::TextDisabled("%s", TR("No serial port: plug the board in."));
    if (ImGui::BeginTable("##eboard_ports", 3, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg)) {
        std::vector<eboard::PortInfo> ports = e.ports;
        if (e.board && std::none_of(ports.begin(), ports.end(), [&](const auto& p) { return p.port == e.port; }))
            ports.insert(ports.begin(), eboard::PortInfo{e.port, "DGT", false, true});
        for (const auto& p : ports) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(p.port.c_str());
            ImGui::TableNextColumn();
            const std::string what = p.description.empty() ? std::string(TR("unknown serial device"))
                                     : p.bluetooth         ? p.description + " · Bluetooth"
                                                           : p.description;
            ImGui::TextDisabled("%s", what.c_str());
            ImGui::TableNextColumn();
            ImGui::PushID(p.port.c_str());
            if (e.board && e.port == p.port) {
                const auto snap = e.board->snapshot();
                ImGui::TextColored(colour(snap.connected ? ui::GOOD : ui::WARN), "%s",
                                   snap.connected ? TR("Connected") : TR("Connecting…"));
                ImGui::SameLine();
                if (ImGui::SmallButton(TR("Disconnect"))) disconnectEboard();
            } else if (ImGui::SmallButton(p.likely_board ? TR("Use") : TR("Test"))) {
                connectEboard(p.port);
            }
            if (!p.likely_board && ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", TR("Asks the device on this port whether it is a DGT board: a port may hold "
                                           "another device."));
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    changed |= ImGui::Checkbox(TR("Connect this board again as soon as it is there"), &s.reconnect);
    ui::topic(guide::topics::ElectronicBoards);
    ImGui::TextDisabled("%s", TR("Which way round it lies"));
    for (const auto& [value, name] :
         {std::pair{0, N_("Read by itself")}, std::pair{1, N_("Normally")}, std::pair{2, N_("Turned round")}}) {
        ImGui::SameLine();
        if (ImGui::RadioButton(fmt::format("{}##eboard_lies{}", TR(name), value).c_str(), s.orientation == value)) {
            s.orientation = value;
            e.follower.setOrientation(orientationOf(value));
            changed = true;
        }
    }
    ImGui::TextDisabled("%s", TR("Take a move"));
    for (const auto& [value, name] : {std::pair{300, N_("after 0.3 s without moving")}, std::pair{0, N_("at once")},
                                      std::pair{1000, N_("after 1 s")}}) {
        ImGui::SameLine();
        if (ImGui::RadioButton(fmt::format("{}##eboard_delay{}", TR(name), value).c_str(), s.delay_ms == value)) {
            s.delay_ms = value;
            changed    = true;
        }
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("A piece slid across the board or held over a square makes no move."));
    changed |= ImGui::Checkbox(TR("A sound when the two boards agree"), &s.agree_sound);
    ImGui::TextDisabled("%s", TR("Battery"));
    for (const auto& [value, name] :
         {std::pair{0, N_("warn at 20 % and 10 %")}, std::pair{1, N_("at 10 %")}, std::pair{2, N_("never")}}) {
        ImGui::SameLine();
        if (ImGui::RadioButton(fmt::format("{}##eboard_battery{}", TR(name), value).c_str(), s.battery_warn == value)) {
            s.battery_warn = value;
            changed        = true;
        }
    }
    // The DGT clock plugged into the board (M25, board 7).
    ImGui::TextDisabled("%s", TR("DGT clock"));
    ImGui::SameLine();
    changed |= ImGui::Checkbox(TR("Show the game's clocks on it, against an engine or on Lichess"), &s.clock_show);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("The clock must be in its option 25 (a computer's clock): switch it on, choose 25 "
                                   "with + and −, confirm with the middle button."));
    if (s.clock_show) {
        ImGui::Indent();
        ImGui::TextDisabled("%s", TR("White's time"));
        for (const auto& [value, name] : {std::pair{true, N_("on its left")}, std::pair{false, N_("on its right")}}) {
            ImGui::SameLine();
            if (ImGui::RadioButton(fmt::format("{}##eboard_white_left{}", TR(name), value).c_str(),
                                   s.clock_white_left == value)) {
                s.clock_white_left = value;
                e.clock_key.clear();  // sent again, the sides swapped
                changed = true;
            }
        }
        changed |= ImGui::Checkbox(TR("Show the opponent's move on it, with a beep"), &s.move_on_clock);
        ImGui::Unindent();
    }
    changed |= ImGui::Checkbox(TR("Write its times into a game entered on the board ([%clk]), at each press of its "
                                  "lever"),
                               &s.clock_clk);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("The clock counts by itself then, in any of its options but 25."));
    ImGui::EndGroup();
    if (changed) saveBoardSettings();
}

void App::addEboardCommands(const PaletteAdd& add) {
    const char* where = TR("Board");
    if (eboard_ && eboard_->board) {
        add(TR("Electronic board: disconnect"), where, [this] { disconnectEboard(); });
        add(TR("Electronic board: show its state"), where, [this] {
            page_          = Page::Board;
            eboard_->panel = true;
        });
        add(TR("Electronic board: turn it round"), where, [this] {
            if (eboard_) eboard_->follower.flip();
        });
        add(TR("Take the electronic board's position"), TR("Position editor"), [this] { takeEboardPosition(); });
        add(TR("DGT clock: swap White's and Black's sides"), where, [this] {
            board_.settings.eboard.clock_white_left = !board_.settings.eboard.clock_white_left;
            saveBoardSettings();
            if (eboard_) eboard_->clock_key.clear();
        });
    } else {
        add(TR("Electronic board: connect"), where, [this] {
            if (!eboard_) eboard_ = std::make_unique<EboardState>();
            auto& e          = *eboard_;
            const auto ports = eboard::listPorts();
            std::string port = !e.offered.empty() ? e.offered : board_.settings.eboard.port;
            if (port.empty())
                for (const auto& p : ports)
                    if (p.likely_board) {
                        port = p.port;
                        break;
                    }
            if (port.empty()) {
                page_ = Page::Settings;  // no DGT board seen: the ports, to choose one
                return;
            }
            connectEboard(port);
            page_ = Page::Board;
        });
    }
    add(TR("Settings › Electronic board"), TR("Settings"), [this] { page_ = Page::Settings; });
}

}  // namespace fcg
