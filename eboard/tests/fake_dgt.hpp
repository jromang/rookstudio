#pragma once

// A DGT board of the tests' own: it answers the commands a real e-Board answered (firmware 3.1, the same battery
// message), reports each square that changes once asked to, sends its answers a few bytes at a time as a serial port
// may, and can be unplugged and plugged in again.

#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <vector>

#include <eboard/dgt_protocol.hpp>
#include <eboard/serial_port.hpp>

namespace fcg::eboard::test {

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

class FakeDgt {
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
    };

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
            for (const auto command : bytes) answer(command);
            state_->ready.notify_all();
            return true;
        }
        [[nodiscard]] LinkError error() const override {
            LinkError error;
            error.port = "fake";
            std::lock_guard lock(state_->mutex);
            if (!state_->plugged) error.kind = LinkError::Kind::Lost;
            return error;
        }

       private:
        void send(std::uint8_t id, std::vector<std::uint8_t> data) {
            const auto bytes = dgt::encode(id, data);
            state_->out.insert(state_->out.end(), bytes.begin(), bytes.end());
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
                    error.port = "fake";
                    return nullptr;
                }
                ++state->opened;
                state->out.clear();
                state->updating = false;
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

}  // namespace fcg::eboard::test
