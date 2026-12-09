#include "dgt_protocol.hpp"

#include <algorithm>

namespace fcg::eboard::dgt {

namespace {

constexpr std::uint8_t TopBit = 0x80;

int bcd(std::uint8_t byte) { return (byte >> 4) * 10 + (byte & 0x0f); }

}  // namespace

std::vector<Message> Parser::feed(std::span<const std::uint8_t> bytes) {
    pending_.insert(pending_.end(), bytes.begin(), bytes.end());
    std::vector<Message> messages;
    std::size_t at = 0;
    while (pending_.size() - at >= 3) {
        const std::uint8_t id  = pending_[at];
        const std::size_t size = (std::size_t(pending_[at + 1] & 0x7f) << 7) | (pending_[at + 2] & 0x7f);
        // A message starts with its id's top bit set, and its size bytes have theirs clear; a size counts the header.
        if (!(id & TopBit) || (pending_[at + 1] & TopBit) || (pending_[at + 2] & TopBit) || size < 3 ||
            size > MaxMessageSize) {
            ++at;
            ++skipped_;
            continue;
        }
        if (pending_.size() - at < size) break;
        Message message;
        message.id = id & ~TopBit;
        message.data.assign(pending_.begin() + std::ptrdiff_t(at + 3), pending_.begin() + std::ptrdiff_t(at + size));
        messages.push_back(std::move(message));
        at += size;
    }
    pending_.erase(pending_.begin(), pending_.begin() + std::ptrdiff_t(at));
    return messages;
}

std::vector<std::uint8_t> encode(std::uint8_t id, std::span<const std::uint8_t> data) {
    const std::size_t size = data.size() + 3;
    std::vector<std::uint8_t> bytes{std::uint8_t(id | TopBit), std::uint8_t((size >> 7) & 0x7f),
                                    std::uint8_t(size & 0x7f)};
    bytes.insert(bytes.end(), data.begin(), data.end());
    return bytes;
}

std::optional<Battery> readBattery(const Message& message) {
    if (message.id != BatteryStatus || message.data.empty() || message.data[0] > 100) return std::nullopt;
    Battery battery;
    battery.percent  = message.data[0];
    battery.charging = message.data.size() >= 9 && (message.data.back() & 0x01);
    return battery;
}

std::optional<std::string> readVersion(const Message& message) {
    if (message.id != Version || message.data.size() < 2) return std::nullopt;
    return std::to_string(message.data[0]) + "." + std::to_string(message.data[1]);
}

std::optional<std::string> readSerial(const Message& message) {
    if (message.id != SerialNumber && message.id != LongSerial) return std::nullopt;
    std::string serial;
    for (const auto byte : message.data)
        if (byte >= 0x20 && byte < 0x7f) serial += char(byte);
    if (serial.empty()) return std::nullopt;
    return serial;
}

std::optional<std::array<std::uint8_t, 64>> readBoardDump(const Message& message) {
    if (message.id != BoardDump || message.data.size() != 64) return std::nullopt;
    std::array<std::uint8_t, 64> squares{};
    for (std::size_t i = 0; i < 64; ++i) squares[i] = message.data[i] <= BQueen ? message.data[i] : std::uint8_t(Empty);
    return squares;
}

std::optional<Field> readFieldUpdate(const Message& message) {
    if (message.id != FieldUpdate || message.data.size() != 2 || message.data[0] > 63) return std::nullopt;
    return Field{message.data[0], message.data[1] <= BQueen ? message.data[1] : std::uint8_t(Empty)};
}

namespace {

bool isBcd(std::uint8_t byte, int max_tens) { return (byte >> 4) <= max_tens && (byte & 0x0f) <= 9; }

bool isAck(const std::vector<std::uint8_t>& d) { return (d[0] & 0x0f) == 0x0a || (d[3] & 0x0f) == 0x0a; }

std::vector<std::uint8_t> clockCommand(std::uint8_t command, std::span<const std::uint8_t> data) {
    std::vector<std::uint8_t> bytes{ClockMessage, std::uint8_t(data.size() + 3), ClockStart, command};
    bytes.insert(bytes.end(), data.begin(), data.end());
    bytes.push_back(ClockStop);
    return bytes;
}

}  // namespace

std::optional<ClockReading> readClock(const Message& message) {
    if (message.id != ClockTimes || message.data.size() != 7) return std::nullopt;
    const auto& d = message.data;
    // The answer to a command sent to the clock: a hours nibble of 0x0a on either side.
    if (isAck(d)) return std::nullopt;
    ClockReading clock;
    clock.connected = !(d[6] & 0x20);
    if (!clock.connected) return clock;
    if ((d[0] & 0xf0) || (d[0] & 0x0f) > 9 || !isBcd(d[1], 5) || !isBcd(d[2], 5) || (d[3] & 0xf0) ||
        (d[3] & 0x0f) > 9 || !isBcd(d[4], 5) || !isBcd(d[5], 5))
        return std::nullopt;
    clock.right_seconds = (d[0] & 0x0f) * 3600 + bcd(d[1]) * 60 + bcd(d[2]);
    clock.left_seconds  = (d[3] & 0x0f) * 3600 + bcd(d[4]) * 60 + bcd(d[5]);
    clock.running       = d[6] & 0x01;
    clock.lever         = d[6] & 0x02;
    clock.battery_low   = d[6] & 0x04;
    return clock;
}

std::vector<std::uint8_t> clockSetAndRun(int left_seconds, int right_seconds, ClockRun run) {
    const auto hms = [](int s) {
        s = std::clamp(s, 0, 9 * 3600 + 59 * 60 + 59);
        return std::array<std::uint8_t, 3>{std::uint8_t(s / 3600), std::uint8_t(s / 60 % 60), std::uint8_t(s % 60)};
    };
    const auto l = hms(left_seconds), r = hms(right_seconds);
    const std::uint8_t data[7] = {l[0], l[1], l[2], r[0], r[1], r[2], std::uint8_t(run)};
    return clockCommand(ClockSetAndRun, data);
}

std::vector<std::uint8_t> clockText(std::string_view text, bool beep) {
    std::uint8_t data[9];
    for (std::size_t i = 0; i < 8; ++i) {
        const char c = i < text.size() ? text[i] : ' ';
        data[i]      = c >= 0x20 && c < 0x7f ? std::uint8_t(c) : std::uint8_t(' ');
    }
    data[8] = beep ? 0x03 : 0x00;
    return clockCommand(ClockAscii, data);
}

std::vector<std::uint8_t> clockShowTimes() { return clockCommand(ClockShowTimes, {}); }

std::vector<std::uint8_t> clockAskVersion() { return clockCommand(ClockVersion, {}); }

std::uint8_t clockCommandOf(std::span<const std::uint8_t> bytes) {
    return bytes.size() >= 4 && bytes[0] == ClockMessage && bytes[2] == ClockStart ? bytes[3] : 0;
}

std::optional<ClockAck> readClockAck(const Message& message) {
    if (message.id != ClockTimes || message.data.size() != 7 || !isAck(message.data)) return std::nullopt;
    const auto& d = message.data;
    // Each byte's top bit is carried in the hours' bytes, as DGT's own drivers read it.
    const std::uint8_t ack0 = (d[1] & 0x7f) | ((d[3] << 3) & 0x80);
    const std::uint8_t ack1 = (d[2] & 0x7f) | ((d[3] << 2) & 0x80);
    const std::uint8_t ack2 = (d[4] & 0x7f) | ((d[0] << 3) & 0x80);
    const std::uint8_t ack3 = (d[5] & 0x7f) | ((d[0] << 2) & 0x80);
    ClockAck ack;
    ack.ok      = ack0 == 0x10;
    ack.command = ack.ok ? ack1 : 0;
    ack.data[0] = ack2;
    ack.data[1] = ack3;
    return ack;
}

}  // namespace fcg::eboard::dgt
