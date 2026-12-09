#include "dgt_board.hpp"

#include <utility>

namespace fcg::eboard {

using Clock = std::chrono::steady_clock;

DgtBoard::DgtBoard(Opener opener, Timing timing) : opener_(std::move(opener)), timing_(timing) {
    thread_ = std::thread([this] { run(); });
}

DgtBoard::~DgtBoard() { stop(); }

std::unique_ptr<DgtBoard> DgtBoard::onPort(const std::string& port) {
    return std::make_unique<DgtBoard>(
        [port](LinkError& error) -> std::unique_ptr<ByteStream> { return SerialPort::open(port, error); });
}

BoardSnapshot DgtBoard::snapshot() const {
    std::lock_guard lock(mutex_);
    return snapshot_;
}

std::vector<BoardEvent> DgtBoard::takeEvents() {
    std::lock_guard lock(mutex_);
    return std::exchange(events_, {});
}

void DgtBoard::askBattery() { battery_asked_ = true; }

void DgtBoard::stop() {
    {
        std::lock_guard lock(mutex_);
        stop_ = true;
    }
    wake_.notify_all();
    if (thread_.joinable()) thread_.join();
}

void DgtBoard::push(BoardEvent::Kind kind) { events_.push_back({kind}); }  // under the lock

bool DgtBoard::waitStop(std::chrono::milliseconds duration) {
    std::unique_lock lock(mutex_);
    return wake_.wait_for(lock, duration, [this] { return stop_; });
}

void DgtBoard::run() {
    std::optional<LinkError::Kind> last_failure;
    while (true) {
        {
            std::lock_guard lock(mutex_);
            if (stop_) return;
        }
        LinkError error;
        std::unique_ptr<ByteStream> stream = opener_(error);
        if (stream) {
            const bool answered = session(*stream);
            error               = stream->error();
            if (!answered && error.kind != LinkError::Kind::Lost) error.kind = LinkError::Kind::NoAnswer;
            stream.reset();
            std::lock_guard lock(mutex_);
            if (stop_) return;
            const bool was_connected = snapshot_.connected;
            snapshot_.connected      = false;
            snapshot_.error          = error;
            // The same failure again and again (a board left unplugged) is said once.
            if (was_connected || last_failure != error.kind) push(BoardEvent::Kind::Disconnected);
            last_failure = error.kind;
        } else {
            std::lock_guard lock(mutex_);
            snapshot_.error = error;
            if (last_failure != error.kind) push(BoardEvent::Kind::Disconnected);
            last_failure = error.kind;
        }
        if (waitStop(timing_.reopen)) return;
    }
}

// One opened link, until it is lost or the board is stopped: true if the board answered.
bool DgtBoard::session(ByteStream& stream) {
    const auto send = [&](std::uint8_t command) { return stream.write(std::span(&command, 1)); };
    // Its firmware, its serial number, all its squares, then every square that changes, and its battery.
    for (const std::uint8_t command :
         {dgt::SendVersion, dgt::SendSerialNumber, dgt::SendBoard, dgt::SendUpdateBoard, dgt::SendBatteryStatus})
        if (!send(command)) return false;
    {
        // What stood on the board before the link was lost may have changed meanwhile: unknown until it says.
        std::lock_guard lock(mutex_);
        snapshot_.squares_known = false;
    }
    dgt::Parser parser;
    bool answered      = false;
    const auto opened  = Clock::now();
    auto battery_asked = opened;
    std::array<std::uint8_t, 256> buffer{};
    while (true) {
        {
            std::lock_guard lock(mutex_);
            if (stop_) return answered;
        }
        const auto got = stream.read(buffer, timing_.read);
        if (!got) return answered;
        const auto messages = parser.feed(std::span(buffer.data(), *got));
        if (!messages.empty() && !answered) {
            answered = true;
            std::lock_guard lock(mutex_);
            snapshot_.connected = true;
            snapshot_.error.reset();
            push(BoardEvent::Kind::Connected);
        }
        for (const auto& message : messages) handle(message);
        const auto now = Clock::now();
        if (!answered && now - opened > timing_.answer) return false;
        if (battery_asked_.exchange(false) || now - battery_asked > timing_.battery) {
            battery_asked = now;
            if (!send(dgt::SendBatteryStatus)) return answered;
        }
    }
}

void DgtBoard::handle(const dgt::Message& message) {
    std::lock_guard lock(mutex_);
    if (const auto codes = dgt::readBoardDump(message)) {
        snapshot_.codes         = *codes;
        snapshot_.squares_known = true;
        snapshot_.changed       = Clock::now();
        push(BoardEvent::Kind::Squares);
    } else if (const auto field = dgt::readFieldUpdate(message)) {
        snapshot_.codes[std::size_t(field->field)] = field->code;
        snapshot_.changed                          = Clock::now();
        if (snapshot_.squares_known) push(BoardEvent::Kind::Squares);
    } else if (const auto battery = dgt::readBattery(message)) {
        snapshot_.battery = *battery;
        push(BoardEvent::Kind::Battery);
    } else if (const auto clock = dgt::readClock(message)) {
        snapshot_.clock = *clock;
        push(BoardEvent::Kind::Clock);
    } else if (const auto version = dgt::readVersion(message)) {
        snapshot_.version = *version;
    } else if (const auto serial = dgt::readSerial(message)) {
        snapshot_.serial = *serial;
    }
}

}  // namespace fcg::eboard
