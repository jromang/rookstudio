#pragma once

// A simulated DGT board: it answers the commands a real e-Board answered (firmware 3.1, the same battery message),
// reports each square that changes once asked to, sends its answers a few bytes at a time as a serial port may, and
// can be unplugged and plugged in again. A DGT 3000 can be plugged into it: it answers as the real one did (its
// times, its acknowledgements, its times refused out of option 25, its lever). The tests play on it, and so do the
// program's scripted captures.

#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "dgt_protocol.hpp"
#include "serial_port.hpp"

namespace fcg::eboard {

// The start position in the board's codes, a8 first.
inline std::array<std::uint8_t, 64> startCodes() {
    using namespace dgt;
    std::array<std::uint8_t, 64> c{};
    const std::uint8_t back_black[8] = {BRook, BKnight, BBishop, BQueen, BKing, BBishop, BKnight, BRook};
    const std::uint8_t back_white[8] = {WRook, WKnight, WBishop, WQueen, WKing, WBishop, WKnight, WRook};
    for (int f = 0; f < 8; ++f) {
        c[std::size_t(f)]      = back_black[f];
        c[std::size_t(8 + f)]  = BPawn;
        c[std::size_t(48 + f)] = WPawn;
        c[std::size_t(56 + f)] = back_white[f];
    }
    return c;
}

// The board's field of a square named "e4", the board lying normally.
inline int field(const char* square) { return (7 - (square[1] - '1')) * 8 + (square[0] - 'a'); }

class SimulatedDgt {
   public:
    struct State {
        std::mutex mutex;
        std::condition_variable ready;
        std::deque<std::uint8_t> out;
        std::vector<std::uint8_t> commands;
        std::array<std::uint8_t, 64> codes = startCodes();
        bool updating                      = false;
        bool plugged                       = true;
        bool mute                          = false;  // a device that is not a board: it never answers
        int battery                        = 38;
        bool charging                      = true;
        std::size_t chunk                  = 5;  // the most bytes one read returns
        int opened                         = 0;  // how many times a link was opened
        int attempts                       = 0;  // how many times one was tried, opened or not
        // The clock plugged into the board: in its option 25 (it takes times), its two sides, which runs, its lever,
        // the text it shows, and the commands it received.
        bool clock          = false;
        bool clock_option25 = true;
        int clock_left = 0, clock_right = 0;
        dgt::ClockRun clock_run = dgt::ClockRun::None;
        bool clock_lever        = false;
        std::string clock_text;
        std::vector<std::vector<std::uint8_t>> clock_commands;
        std::vector<std::uint8_t> clock_partial;  // a command being received
    };

    // The clock's reading as the board sends it (under the lock).
    static void sendClockTimes(State& st) {
        const auto bcd = [](int v) { return std::uint8_t(((v / 10) << 4) | (v % 10)); };
        std::vector<std::uint8_t> d(7, 0);
        if (!st.clock) {
            d[6] = 0x20;
        } else {
            d    = {std::uint8_t(st.clock_right / 3600),
                    bcd(st.clock_right / 60 % 60),
                    bcd(st.clock_right % 60),
                    std::uint8_t(st.clock_left / 3600),
                    bcd(st.clock_left / 60 % 60),
                    bcd(st.clock_left % 60),
                    0x10};
            d[6] = std::uint8_t(d[6] | (st.clock_run != dgt::ClockRun::None ? 0x01 : 0) | (st.clock_lever ? 0x02 : 0));
        }
        const auto bytes = dgt::encode(dgt::ClockTimes, d);
        st.out.insert(st.out.end(), bytes.begin(), bytes.end());
    }

    class Stream final : public ByteStream {
       public:
        explicit Stream(std::shared_ptr<State> state) : state_(std::move(state)) {}
        std::optional<std::size_t> read(std::span<std::uint8_t> buffer, std::chrono::milliseconds timeout) override {
            std::unique_lock lock(state_->mutex);
            state_->ready.wait_for(lock, timeout, [&] { return !state_->out.empty() || !state_->plugged; });
            if (!state_->plugged) return std::nullopt;
            const std::size_t n = std::min({buffer.size(), state_->out.size(), state_->chunk});
            for (std::size_t i = 0; i < n; ++i) {
                buffer[i] = state_->out.front();
                state_->out.pop_front();
            }
            return n;
        }
        bool write(std::span<const std::uint8_t> bytes) override {
            std::lock_guard lock(state_->mutex);
            if (!state_->plugged) return false;
            for (const auto byte : bytes) {
                // A clock's command: its bytes gathered, then answered whole.
                auto& partial = state_->clock_partial;
                if (!partial.empty() || byte == dgt::ClockMessage) {
                    partial.push_back(byte);
                    if (partial.size() >= 2 && partial.size() == std::size_t(partial[1]) + 2) {
                        answerClock(partial);
                        partial.clear();
                    }
                    continue;
                }
                answer(byte);
            }
            state_->ready.notify_all();
            return true;
        }
        [[nodiscard]] LinkError error() const override {
            LinkError error;
            error.port = "simulated";
            std::lock_guard lock(state_->mutex);
            if (!state_->plugged) error.kind = LinkError::Kind::Lost;
            return error;
        }

       private:
        void send(std::uint8_t id, std::vector<std::uint8_t> data) {
            const auto bytes = dgt::encode(id, data);
            state_->out.insert(state_->out.end(), bytes.begin(), bytes.end());
        }
        void ack(bool ok, std::uint8_t command, std::uint8_t data = 0) {
            send(dgt::ClockTimes,
                 {0x0a, std::uint8_t(ok ? 0x10 : 0x40), std::uint8_t(ok ? command : 0), 0x0a, data, 0x00, 0x00});
        }
        void answerClock(const std::vector<std::uint8_t>& bytes) {  // under the lock
            auto& st = *state_;
            st.clock_commands.push_back(bytes);
            if (st.mute || !st.clock) return;
            const auto what = dgt::clockCommandOf(bytes);
            switch (what) {
                case dgt::ClockSetAndRun:
                    if (!st.clock_option25 || bytes.size() < 12) {
                        ack(false, what);
                        return;
                    }
                    st.clock_left  = bytes[4] * 3600 + bytes[5] * 60 + bytes[6];
                    st.clock_right = bytes[7] * 3600 + bytes[8] * 60 + bytes[9];
                    st.clock_run   = dgt::ClockRun(bytes[10]);
                    ack(true, what);
                    if (st.updating) SimulatedDgt::sendClockTimes(st);
                    return;
                case dgt::ClockAscii:
                    st.clock_text.assign(bytes.begin() + 4,
                                         bytes.begin() + std::ptrdiff_t(std::min<std::size_t>(12, bytes.size())));
                    ack(true, what);
                    return;
                case dgt::ClockShowTimes:
                    st.clock_text.clear();
                    ack(true, what);
                    return;
                case dgt::ClockVersion:
                    ack(true, what, 0x20);
                    return;
                default:
                    ack(true, what);
                    return;
            }
        }
        void answer(std::uint8_t command) {  // under the lock
            state_->commands.push_back(command);
            if (state_->mute) return;
            switch (command) {
                case dgt::SendReset:
                    state_->updating = false;
                    break;
                case dgt::SendBoard:
                    send(dgt::BoardDump, {state_->codes.begin(), state_->codes.end()});
                    break;
                case dgt::SendClock:
                    SimulatedDgt::sendClockTimes(*state_);
                    break;
                case dgt::SendUpdateBoard:
                case dgt::SendUpdate:
                case dgt::SendUpdateNice:
                    state_->updating = true;
                    break;
                case dgt::SendVersion:
                    send(dgt::Version, {3, 1});
                    break;
                case dgt::SendSerialNumber:
                    send(dgt::SerialNumber, {'0', '0', '0', '4', '2'});
                    break;
                case dgt::SendBatteryStatus:
                    send(dgt::BatteryStatus, {std::uint8_t(state_->battery), 0x7f, 0x7f, 0, 0, 0, 0, 0,
                                              std::uint8_t(state_->charging ? 1 : 0)});
                    break;
                default:
                    break;
            }
        }
        std::shared_ptr<State> state_;
    };

    // What DgtBoard opens: a stream onto this board, or NotFound while it is unplugged.
    [[nodiscard]] auto opener() const {
        return [state = state_](LinkError& error) -> std::unique_ptr<ByteStream> {
            {
                std::lock_guard lock(state->mutex);
                ++state->attempts;
                if (!state->plugged) {
                    error.kind = LinkError::Kind::NotFound;
                    error.port = "simulated";
                    return nullptr;
                }
                ++state->opened;
                state->out.clear();
                state->updating = false;
                state->clock_partial.clear();
            }
            return std::make_unique<Stream>(state);
        };
    }

    // A piece put on a square (dgt::Empty: lifted), reported if the board was asked for updates.
    void set(const char* square, std::uint8_t code) {
        std::lock_guard lock(state_->mutex);
        const int f                   = field(square);
        state_->codes[std::size_t(f)] = code;
        if (state_->updating && state_->plugged && !state_->mute) {
            const auto bytes = dgt::encode(dgt::FieldUpdate, std::vector<std::uint8_t>{std::uint8_t(f), code});
            state_->out.insert(state_->out.end(), bytes.begin(), bytes.end());
            state_->ready.notify_all();
        }
    }
    // A piece moved by hand: lifted, then put down.
    void move(const char* from, const char* to) {
        std::uint8_t code;
        {
            std::lock_guard lock(state_->mutex);
            code = state_->codes[std::size_t(field(from))];
        }
        set(from, dgt::Empty);
        set(to, code);
    }

    // The clock plugged into the board (or taken away), and its lever pressed: said if updates are on.
    void plugClock(bool plugged) {
        std::lock_guard lock(state_->mutex);
        state_->clock = plugged;
        if (state_->updating && state_->plugged && !state_->mute) {
            sendClockTimes(*state_);
            state_->ready.notify_all();
        }
    }
    void pressLever() {
        std::lock_guard lock(state_->mutex);
        state_->clock_lever = !state_->clock_lever;
        if (state_->updating && state_->plugged && !state_->mute) {
            sendClockTimes(*state_);
            state_->ready.notify_all();
        }
    }

    void unplug() {
        std::lock_guard lock(state_->mutex);
        state_->plugged = false;
        state_->ready.notify_all();
    }
    void plugIn() {
        std::lock_guard lock(state_->mutex);
        state_->plugged = true;
    }
    template <typename F>
    auto with(F&& f) {
        std::lock_guard lock(state_->mutex);
        return f(*state_);
    }

   private:
    std::shared_ptr<State> state_ = std::make_shared<State>();
};

}  // namespace fcg::eboard
