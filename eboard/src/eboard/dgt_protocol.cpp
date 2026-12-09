#include "dgt_protocol.hpp"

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

std::optional<ClockReading> readClock(const Message& message) {
    if (message.id != ClockTimes || message.data.size() != 7) return std::nullopt;
    const auto& d = message.data;
    // The answer to a command sent to the clock: a hours nibble of 0x0a on either side.
    if ((d[0] & 0x0f) == 0x0a || (d[3] & 0x0f) == 0x0a) return std::nullopt;
    ClockReading clock;
    clock.right_seconds = (d[0] & 0x0f) * 3600 + bcd(d[1]) * 60 + bcd(d[2]);
    clock.left_seconds  = (d[3] & 0x0f) * 3600 + bcd(d[4]) * 60 + bcd(d[5]);
    clock.running       = d[6] & 0x01;
    clock.left_high     = !(d[6] & 0x02);
    clock.battery_low   = d[6] & 0x04;
    clock.connected     = !(d[6] & 0x20);
    return clock;
}

}  // namespace fcg::eboard::dgt
