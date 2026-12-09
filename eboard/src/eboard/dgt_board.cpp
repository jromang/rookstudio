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

namespace {

// The kind of a clock's command, for one waiting to replace another: the times, or what the display shows.
int clockKind(std::span<const std::uint8_t> command) {
    const auto what = dgt::clockCommandOf(command);
    if (what == dgt::ClockSetAndRun) return 1;
    if (what == dgt::ClockAscii || what == dgt::ClockShowTimes || what == dgt::ClockDisplay) return 2;
    return 0;
}

}  // namespace

void DgtBoard::sendClock(std::vector<std::uint8_t> command) {
    std::lock_guard lock(mutex_);
    if (!snapshot_.connected || !snapshot_.clock) return;
    const int kind = clockKind(command);
    if (kind) std::erase_if(clock_queue_, [&](const auto& queued) { return clockKind(queued) == kind; });
    clock_queue_.push_back(std::move(command));
}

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
    for (const std::uint8_t command : {dgt::SendVersion, dgt::SendSerialNumber, dgt::SendBoard, dgt::SendClock,
                                       dgt::SendUpdateNice, dgt::SendBatteryStatus})
        if (!send(command)) return false;
    {
        // What stood on the board before the link was lost may have changed meanwhile: unknown until it says. The
        // clock too, and what it was told.
        std::lock_guard lock(mutex_);
        snapshot_.squares_known = false;
        snapshot_.clock.reset();
        snapshot_.clock_version.clear();
        snapshot_.clock_refused = false;
        clock_queue_.clear();
        clock_sent_.clear();
        clock_gone_at_.reset();
        clock_asked_at_.reset();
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
        const auto now = Clock::now();
        for (const auto& message : messages) handle(message, now);
        if (!answered && now - opened > timing_.answer) return false;
        if (battery_asked_.exchange(false) || now - battery_asked > timing_.battery) {
            battery_asked = now;
            if (!send(dgt::SendBatteryStatus)) return answered;
        }
        // The clock: a command not acknowledged in time is dropped; the next one sent once none is waiting.
        // A reading said no clock: the board asked again, a moment later.
        std::vector<std::uint8_t> next;
        bool ask_clock = false;
        {
            std::lock_guard lock(mutex_);
            if (clock_gone_at_ && !clock_asked_at_ && now - *clock_gone_at_ > timing_.clock_ask) {
                clock_asked_at_ = now;
                ask_clock       = true;
            }
            if (clock_asked_at_ && now - *clock_asked_at_ > timing_.clock_gone) clockGone();
            if (!clock_sent_.empty() && now - clock_sent_at_ > timing_.clock_ack) clock_sent_.clear();
            if (clock_sent_.empty() && !clock_queue_.empty()) {
                next = clock_queue_.front();
                clock_queue_.erase(clock_queue_.begin());
                clock_sent_    = next;
                clock_sent_at_ = now;
            }
        }
        if (ask_clock && !send(dgt::SendClock)) return answered;
        if (!next.empty() && !stream.write(next)) return answered;
    }
}

void DgtBoard::clockGone() {  // under the lock
    clock_gone_at_.reset();
    clock_asked_at_.reset();
    if (!snapshot_.clock) return;
    snapshot_.clock.reset();
    snapshot_.clock_version.clear();
    clock_queue_.clear();
    clock_sent_.clear();
    push(BoardEvent::Kind::Clock);
}

void DgtBoard::handle(const dgt::Message& message, Clock::time_point now) {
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
        if (!clock->connected) {
            // One comes alone now and then: believed when the board, asked again, says it again.
            if (!snapshot_.clock) return;
            if (clock_asked_at_) {
                clockGone();
            } else if (!clock_gone_at_) {
                clock_gone_at_ = now;
            }
            return;
        }
        clock_gone_at_.reset();
        clock_asked_at_.reset();
        const bool arrived = !snapshot_.clock;
        const bool pressed = !arrived && snapshot_.clock->lever != clock->lever;
        snapshot_.clock    = *clock;
        if (arrived) {
            ++snapshot_.clock_generation;
            snapshot_.clock_refused = false;
            clock_queue_.clear();
            clock_queue_.push_back(dgt::clockAskVersion());
        }
        push(pressed ? BoardEvent::Kind::Lever : BoardEvent::Kind::Clock);
    } else if (const auto ack = dgt::readClockAck(message)) {
        if (ack->command & 0x80) return;  // something the clock says by itself (a button), not an answer
        const auto sent = dgt::clockCommandOf(clock_sent_);
        if (sent == dgt::ClockSetAndRun) snapshot_.clock_refused = !ack->ok;
        if (ack->ok && ack->command == dgt::ClockVersion)
            snapshot_.clock_version = std::to_string(ack->data[0] >> 4) + "." + std::to_string(ack->data[0] & 0x0f);
        clock_sent_.clear();
    } else if (const auto version = dgt::readVersion(message)) {
        snapshot_.version = *version;
    } else if (const auto serial = dgt::readSerial(message)) {
        snapshot_.serial = *serial;
    }
}

}  // namespace fcg::eboard
