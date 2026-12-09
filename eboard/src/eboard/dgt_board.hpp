#pragma once

// A DGT board followed in the background (#132): a thread of its own opens the link, asks the board for its
// squares, its firmware, its battery, then keeps the squares as the board reports each change, and opens the link
// again when it is lost (a cable pulled, a board switched off or out of Bluetooth's range). The interface reads a
// snapshot each frame and the events since the last one; it never waits on the board.

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "dgt_protocol.hpp"
#include "serial_port.hpp"

namespace fcg::eboard {

struct BoardSnapshot {
    bool connected = false;
    std::optional<LinkError> error;                 // why it is not connected, while it is not
    std::array<std::uint8_t, 64> codes{};           // what stands on each square, the board's codes, a8 first
    bool squares_known = false;                     // false until the board has sent its squares
    std::chrono::steady_clock::time_point changed;  // when a square last changed
    std::string version;                            // the firmware's, "3.1"
    std::string serial;
    std::optional<dgt::Battery> battery;     // boards without a battery never answer
    std::optional<dgt::ClockReading> clock;  // a DGT clock connected to the board
};

struct BoardEvent {
    enum class Kind {
        Connected,  // the link is open and the board answered
        Squares,    // a square changed, or the board sent all of them
        Battery,
        Clock,
        Disconnected,  // the link was lost or could not be opened: the snapshot's error says why
    };
    Kind kind;
};

class DgtBoard {
   public:
    // Opens the link, or says why it cannot: SerialPort::open for a port, a fake board in the tests.
    using Opener = std::function<std::unique_ptr<ByteStream>(LinkError&)>;

    struct Timing {
        std::chrono::milliseconds reopen{1000};    // between two attempts to open a lost link
        std::chrono::milliseconds answer{3000};    // a board that has not answered by then is not one
        std::chrono::milliseconds battery{60000};  // between two readings of the battery
        std::chrono::milliseconds read{50};        // one wait for bytes, what stop() waits at most
    };

    explicit DgtBoard(Opener opener) : DgtBoard(std::move(opener), Timing{}) {}
    DgtBoard(Opener opener, Timing timing);
    ~DgtBoard();
    DgtBoard(const DgtBoard&)            = delete;
    DgtBoard& operator=(const DgtBoard&) = delete;

    // A board on a serial port.
    static std::unique_ptr<DgtBoard> onPort(const std::string& port);

    [[nodiscard]] BoardSnapshot snapshot() const;
    // The events since the last call, oldest first.
    std::vector<BoardEvent> takeEvents();
    // Asks for the battery's state now, rather than at the next reading.
    void askBattery();
    // Stops the thread and closes the link; the destructor does it too.
    void stop();

   private:
    void run();
    bool session(ByteStream& stream);
    void handle(const dgt::Message& message);
    void push(BoardEvent::Kind kind);
    bool waitStop(std::chrono::milliseconds duration);

    Opener opener_;
    Timing timing_;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    BoardSnapshot snapshot_;
    std::vector<BoardEvent> events_;
    bool stop_ = false;
    std::atomic<bool> battery_asked_{false};
    std::thread thread_;
};

}  // namespace fcg::eboard
