// fcg-eboard-probe: a DGT board tried by hand (#132). Without an argument it lists the serial ports; given a port it
// connects, prints the firmware and the battery, then follows a game from the start position as the program does
// (eboard::Follower): each move, take-back and correction, and the squares that differ while the pieces match
// nothing. A DGT clock plugged into the board (in its option 25) keeps five minutes a side, White's on the left: each
// move shown on it for a moment and its other side started; its lever presses are printed. Ctrl+C ends it.

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <eboard/dgt_board.hpp>
#include <eboard/follower.hpp>

using namespace fcg::eboard;

namespace {

std::atomic<bool> quit{false};

void printBoard(const Squares& squares) {
    static const char* letters = "PNBRQKpnbrqk";
    for (int rank = 7; rank >= 0; --rank) {
        std::printf("  %d ", rank + 1);
        for (int file = 0; file < 8; ++file) {
            const auto p = squares[std::size_t(rank * 8 + file)];
            std::printf(" %c", p == chess::Piece::NONE ? '.' : letters[int(p.internal())]);
        }
        std::printf("\n");
    }
    std::printf("     a b c d e f g h\n");
}

std::string squareName(chess::Square sq) { return static_cast<std::string>(sq); }

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        const auto ports = listPorts();
        if (ports.empty()) std::printf("No serial port.\n");
        for (const auto& p : ports)
            std::printf("%s%s%s%s\n", p.port.c_str(), p.description.empty() ? "" : "  ", p.description.c_str(),
                        p.likely_board ? "  (DGT)" : "");
        std::printf("Usage: %s PORT\n", argv[0]);
        return 0;
    }
    std::signal(SIGINT, [](int) { quit = true; });
    const auto board = DgtBoard::onPort(argv[1]);

    Follower follower;
    std::vector<std::string> line{std::string(chess::constants::STARTPOS)};  // the game's positions, as FENs
    std::size_t shown_differences = 0;
    // The clock's five minutes a side, counted here; the side to move runs once a move was made.
    using Steady         = std::chrono::steady_clock;
    int clock_generation = 0;
    double left_s = 300, right_s = 300;
    auto turn_start = Steady::now();
    std::optional<Steady::time_point> text_until;
    while (!quit) {
        if (const int g = board->snapshot().clock_generation; g != clock_generation) {
            clock_generation = g;
            board->sendClock(dgt::clockSetAndRun(300, 300, dgt::ClockRun::None));
        }
        if (text_until && Steady::now() > *text_until) {
            text_until.reset();
            board->sendClock(dgt::clockShowTimes());
        }
        for (const auto& event : board->takeEvents()) {
            const auto s = board->snapshot();
            switch (event.kind) {
                case BoardEvent::Kind::Connected:
                    std::printf("Connected: firmware %s, serial %s\n", s.version.c_str(), s.serial.c_str());
                    follower.reset();
                    break;
                case BoardEvent::Kind::Disconnected:
                    std::printf("Not connected: %s\n", s.error ? s.error->describe().c_str() : "");
                    break;
                case BoardEvent::Kind::Battery:
                    std::printf("Battery: %d %%%s\n", s.battery->percent, s.battery->charging ? ", charging" : "");
                    break;
                case BoardEvent::Kind::Clock:
                case BoardEvent::Kind::Lever:
                    if (!s.clock) {
                        std::printf("Clock: none\n");
                        break;
                    }
                    std::printf("Clock%s: left %d s, right %d s%s%s%s\n",
                                event.kind == BoardEvent::Kind::Lever ? " (lever pressed)" : "", s.clock->left_seconds,
                                s.clock->right_seconds, s.clock->running ? ", running" : "",
                                s.clock_version.empty() ? "" : (", version " + s.clock_version).c_str(),
                                s.clock_refused ? ", times refused: put the clock in its option 25" : "");
                    break;
                case BoardEvent::Kind::Squares:
                    break;
            }
        }
        const auto s = board->snapshot();
        const chess::Board game(line.back());
        std::vector<Squares> before;
        for (std::size_t i = 0; i + 1 < line.size(); ++i) before.push_back(squaresOf(chess::Board(line[i])));
        const chess::Board previous(line.size() > 1 ? line[line.size() - 2] : line.back());
        const auto step =
            follower.update(s, game, before, line.size() > 1 ? &previous : nullptr, Follower::Clock::now());
        if (step.take_back) {
            line.resize(line.size() - std::size_t(step.take_back));
            std::printf("Taken back: %d move(s)\n", step.take_back);
        }
        for (const auto move : step.moves) {
            chess::Board b(line.back());
            std::printf("%s%s\n", b.sideToMove() == chess::Color::WHITE ? "White: " : "Black: ",
                        chess::uci::moveToSan(b, move).c_str());
            const auto san = chess::uci::moveToSan(b, move);
            b.makeMove(move);
            line.push_back(b.getFen());
            const auto now   = Steady::now();
            const double ran = std::chrono::duration<double>(now - turn_start).count();
            if (line.size() > 2) (b.sideToMove() == chess::Color::WHITE ? right_s : left_s) -= ran;
            turn_start = now;
            board->sendClock(dgt::clockSetAndRun(
                int(left_s), int(right_s),
                b.sideToMove() == chess::Color::WHITE ? dgt::ClockRun::Left : dgt::ClockRun::Right));
            board->sendClock(dgt::clockText(san, true));
            text_until = now + std::chrono::milliseconds(1500);
        }
        const auto& state = follower.state();
        if (state.known && state.settled && !state.in_step && state.differences.size() != shown_differences) {
            std::printf("%sDiffers on:", state.waiting ? "Set the board as the game (no move taken until then). " : "");
            for (const auto& d : state.differences) std::printf(" %s", squareName(d.square).c_str());
            std::printf("\n");
            printBoard(state.found);
        }
        shown_differences = state.in_step ? 0 : state.differences.size();
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    board->stop();
    std::printf("\n%s\n", line.back().c_str());
    return 0;
}
