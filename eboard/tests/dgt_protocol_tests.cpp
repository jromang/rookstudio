// The DGT protocol (#132): messages cut out of bytes that come in pieces, and the answers a real e-Board (firmware
// 3.1) sent on 2026-12-06..07, byte for byte: its version, its battery while charging and once charged.

#include <doctest/doctest.hpp>

#include <vector>

#include <eboard/dgt_protocol.hpp>

using namespace fcg::eboard::dgt;

namespace {

std::vector<Message> feedAll(Parser& parser, const std::vector<std::uint8_t>& bytes, std::size_t piece) {
    std::vector<Message> all;
    for (std::size_t at = 0; at < bytes.size(); at += piece) {
        const std::size_t n = std::min(piece, bytes.size() - at);
        for (auto& m : parser.feed(std::span(bytes.data() + at, n))) all.push_back(std::move(m));
    }
    return all;
}

}  // namespace

TEST_CASE("dgt: the answers of a real board, read whole or a byte at a time") {
    const std::vector<std::uint8_t> bytes = {
        0x93, 0x00, 0x05, 0x03, 0x01,                                            // version 3.1
        0xa0, 0x00, 0x0c, 0x26, 0x7f, 0x7f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,  // battery 38 %, charging
        0xa0, 0x00, 0x0c, 0x63, 0x7f, 0x7f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // battery 99 %, charged
    };
    for (const std::size_t piece : {bytes.size(), std::size_t(1), std::size_t(4)}) {
        CAPTURE(piece);
        Parser parser;
        const auto messages = feedAll(parser, bytes, piece);
        REQUIRE(messages.size() == 3);
        CHECK(readVersion(messages[0]) == "3.1");
        const auto charging = readBattery(messages[1]);
        REQUIRE(charging);
        CHECK(charging->percent == 38);
        CHECK(charging->charging);
        const auto full = readBattery(messages[2]);
        REQUIRE(full);
        CHECK(full->percent == 99);
        CHECK_FALSE(full->charging);
        CHECK(parser.skipped() == 0);
    }
}

TEST_CASE("dgt: a reply cut short ends the next read, and bytes that start nothing are skipped") {
    Parser parser;
    // The end of a serial number's reply that an earlier reader left, then a board dump.
    std::vector<std::uint8_t> bytes = {'6', '2'};
    std::vector<std::uint8_t> squares(64, Empty);
    squares[0]      = BRook;
    squares[63]     = WRook;
    const auto dump = encode(BoardDump, squares);
    bytes.insert(bytes.end(), dump.begin(), dump.end());
    const auto messages = feedAll(parser, bytes, 7);
    REQUIRE(messages.size() == 1);
    CHECK(parser.skipped() == 2);
    const auto codes = readBoardDump(messages[0]);
    REQUIRE(codes);
    CHECK((*codes)[0] == BRook);
    CHECK((*codes)[63] == WRook);
    CHECK((*codes)[1] == Empty);
}

TEST_CASE("dgt: a header whose size cannot be right is skipped") {
    Parser parser;
    // A size of 2 (smaller than its header), then one above the largest message, then a field update.
    std::vector<std::uint8_t> bytes = {0x8e, 0x00, 0x02, 0x8e, 0x7f, 0x7f};
    const auto update               = encode(FieldUpdate, std::vector<std::uint8_t>{36, WPawn});
    bytes.insert(bytes.end(), update.begin(), update.end());
    const auto messages = parser.feed(bytes);
    REQUIRE(messages.size() == 1);
    const auto field = readFieldUpdate(messages[0]);
    REQUIRE(field);
    CHECK(field->field == 36);
    CHECK(field->code == WPawn);
}

TEST_CASE("dgt: special pieces read as empty squares, and a field past h1 is refused") {
    CHECK(readFieldUpdate(Message{FieldUpdate, {10, 13}})->code == Empty);
    CHECK_FALSE(readFieldUpdate(Message{FieldUpdate, {64, WPawn}}));
    CHECK_FALSE(readBattery(Message{BatteryStatus, {101}}));
    CHECK(readSerial(Message{SerialNumber, {'2', '1', '2', '6', '2'}}) == "21262");
}

TEST_CASE("dgt: a DGT clock's times, and the acknowledgement of a clock command") {
    // Right 1:05:30, left 0:59:07, running, the lever's bit clear.
    const auto clock = readClock(Message{ClockTimes, {0x01, 0x05, 0x30, 0x00, 0x59, 0x07, 0x01}});
    REQUIRE(clock);
    CHECK(clock->right_seconds == 3600 + 5 * 60 + 30);
    CHECK(clock->left_seconds == 59 * 60 + 7);
    CHECK(clock->running);
    CHECK_FALSE(clock->lever);
    CHECK(clock->connected);
    // As a DGT 3000 sent them: 0:03:00 and 0:04:51 running, the lever pressed.
    const auto pressed = readClock(Message{ClockTimes, {0x00, 0x03, 0x00, 0x00, 0x04, 0x51, 0x13}});
    REQUIRE(pressed);
    CHECK(pressed->lever);
    CHECK(pressed->left_seconds == 4 * 60 + 51);
    CHECK_FALSE(readClock(Message{ClockTimes, {0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}}));
    CHECK_FALSE(readClock(Message{ClockTimes, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20}})->connected);
    // Garbled readings, as the clock sent them once switched on and while a button was pressed: no times.
    CHECK_FALSE(readClock(Message{ClockTimes, {0x0b, 0x3b, 0x3b, 0x0b, 0x3b, 0x3b, 0x10}}));
    CHECK_FALSE(readClock(Message{ClockTimes, {0x0b, 0x06, 0x6c, 0x08, 0x04, 0x45, 0x10}}));
}

TEST_CASE("dgt: the clock's commands, and its acknowledgements as a DGT 3000 sent them") {
    // Left 1:30:45, right 0:25:47, the left side running: plain numbers, not BCD.
    CHECK(clockSetAndRun(5445, 1547, ClockRun::Left) ==
          std::vector<std::uint8_t>{0x2b, 0x0a, 0x03, 0x0a, 0x01, 0x1e, 0x2d, 0x00, 0x19, 0x2f, 0x01, 0x00});
    CHECK(clockSetAndRun(-5, 99999, ClockRun::None)[6] == 0);
    CHECK(clockSetAndRun(-5, 99999, ClockRun::None)[7] == 9);
    CHECK(clockText("Nf6", true) ==
          std::vector<std::uint8_t>{0x2b, 0x0c, 0x03, 0x0c, 'N', 'f', '6', ' ', ' ', ' ', ' ', ' ', 0x03, 0x00});
    CHECK(clockText("é9 longer than eight", false)[4] == ' ');
    CHECK(clockShowTimes() == std::vector<std::uint8_t>{0x2b, 0x03, 0x03, 0x03, 0x00});
    CHECK(clockAskVersion() == std::vector<std::uint8_t>{0x2b, 0x03, 0x03, 0x09, 0x00});
    CHECK(clockCommandOf(clockShowTimes()) == ClockShowTimes);
    CHECK(clockCommandOf(std::vector<std::uint8_t>{0x42}) == 0);

    const auto version = readClockAck(Message{ClockTimes, {0x0a, 0x10, 0x09, 0x0a, 0x20, 0x00, 0x00}});
    REQUIRE(version);
    CHECK(version->ok);
    CHECK(version->command == ClockVersion);
    CHECK((version->data[0] >> 4) == 2);
    const auto taken = readClockAck(Message{ClockTimes, {0x0a, 0x10, 0x0a, 0x0a, 0x00, 0x02, 0x00}});
    REQUIRE(taken);
    CHECK(taken->ok);
    CHECK(taken->command == ClockSetAndRun);
    // The times refused, out of option 25.
    const auto refused = readClockAck(Message{ClockTimes, {0x0a, 0x40, 0x00, 0x0a, 0x00, 0x00, 0x00}});
    REQUIRE(refused);
    CHECK_FALSE(refused->ok);
    // A button pressed: something the clock says by itself.
    const auto button = readClockAck(Message{ClockTimes, {0x0a, 0x10, 0x08, 0x2a, 0x36, 0x33, 0x00}});
    REQUIRE(button);
    CHECK(button->command == (ClockButton | 0x80));
    CHECK_FALSE(readClockAck(Message{ClockTimes, {0x00, 0x03, 0x00, 0x00, 0x04, 0x51, 0x13}}));
}
