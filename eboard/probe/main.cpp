// fcg-eboard-probe: a DGT board tried by hand (#132). Without an argument it lists the serial ports; given a port it
// connects, prints the firmware, the battery and the pieces, then, once the pieces stand in the start position
// (either way round), follows the game made on the board: each move, take-back and correction, and the squares that
// differ while it matches nothing. Ctrl+C ends it.

#include <atomic>
#include <csignal>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include <eboard/dgt_board.hpp>
#include <eboard/position_match.hpp>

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

    std::optional<Orientation> orientation;
    std::vector<chess::Board> before;
    chess::Board game;
    std::size_t shown_differences = 0;
    while (!quit) {
        for (const auto& event : board->takeEvents()) {
            const auto s = board->snapshot();
            switch (event.kind) {
                case BoardEvent::Kind::Connected:
                    std::printf("Connected: firmware %s, serial %s\n", s.version.c_str(), s.serial.c_str());
                    break;
                case BoardEvent::Kind::Disconnected:
                    std::printf("Not connected: %s\n", s.error ? s.error->describe().c_str() : "");
                    break;
                case BoardEvent::Kind::Battery:
                    std::printf("Battery: %d %%%s\n", s.battery->percent, s.battery->charging ? ", charging" : "");
                    break;
                case BoardEvent::Kind::Clock:
                    std::printf("Clock: left %d s, right %d s%s\n", s.clock->left_seconds, s.clock->right_seconds,
                                s.clock->running ? ", running" : "");
                    break;
                case BoardEvent::Kind::Squares: {
                    if (!s.squares_known) break;
                    if (!orientation) {
                        orientation = orientationOf(s.codes, squaresOf(chess::Board()));
                        if (orientation) {
                            std::printf("Start position, %s: the game begins.\n", *orientation == Orientation::Normal
                                                                                      ? "White near the cable's side"
                                                                                      : "the board turned round");
                        } else if (event.kind == BoardEvent::Kind::Squares && shown_differences == 0) {
                            std::printf("Waiting for the start position:\n");
                            printBoard(fromBoard(s.codes, Orientation::Normal));
                            shown_differences = 1;
                        }
                        break;
                    }
                    const auto found   = fromBoard(s.codes, *orientation);
                    const auto reading = read(game, before, found);
                    using K            = Reading::Kind;
                    if (reading.kind == K::TakeBack || reading.kind == K::Replaced) {
                        for (int i = 0; i < reading.take_back; ++i) {
                            game = before.back();
                            before.pop_back();
                        }
                        std::printf("Taken back: %d move(s)\n", reading.take_back);
                    }
                    for (const auto move : reading.moves) {
                        std::printf("%s%s\n", game.sideToMove() == chess::Color::WHITE ? "White: " : "Black: ",
                                    chess::uci::moveToSan(game, move).c_str());
                        before.push_back(game);
                        game.makeMove(move);
                    }
                    if (reading.kind == K::Unknown) {
                        const auto diff = differences(squaresOf(game), found);
                        if (diff.size() != shown_differences) {
                            std::printf("Differs on:");
                            for (const auto& d : diff) std::printf(" %s", squareName(d.square).c_str());
                            std::printf("\n");
                        }
                        shown_differences = diff.size();
                    } else {
                        shown_differences = 0;
                    }
                    break;
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    board->stop();
    std::printf("\n%s\n", game.getFen().c_str());
    return 0;
}
