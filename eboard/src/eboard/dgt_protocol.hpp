#pragma once

// The serial protocol of DGT's electronic boards (#132), as DGT published it (the "DGT Electronic Board Protocol
// Description") and as a real e-Board, firmware 3.1, answered it. The program sends one-byte commands; the board
// answers with messages of a three-byte header (the message's id with its top bit set, then the message's whole size,
// header included, in two 7-bit bytes, high first) and their data. The same bytes come over USB (a CDC serial port)
// and over Bluetooth's serial profile.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace fcg::eboard::dgt {

// The commands, each one byte.
enum Command : std::uint8_t {
    SendReset         = 0x40,  // back to idle: no updates until asked again
    SendClock         = 0x41,  // the clock's times, once
    SendBoard         = 0x42,  // the 64 squares, once
    SendUpdate        = 0x43,  // from now on: every square that changes, and the clock's times
    SendUpdateBoard   = 0x44,  // from now on: every square that changes
    SendSerialNumber  = 0x45,
    SendTrademark     = 0x47,
    SendUpdateNice    = 0x4b,  // from now on: every square that changes, and the clock's times when they change
    SendBatteryStatus = 0x4c,
    SendVersion       = 0x4d,
    SendLongSerial    = 0x55,
};

// The messages' ids, without the top bit the board sets on them.
enum MessageId : std::uint8_t {
    BoardDump     = 0x06,  // 64 squares, a8 first
    ClockTimes    = 0x0d,  // 7 bytes: the clock's two times and its state
    FieldUpdate   = 0x0e,  // 2 bytes: a square and what is on it now
    SerialNumber  = 0x11,  // 5 ASCII digits
    Trademark     = 0x12,
    Version       = 0x13,  // 2 bytes: major, minor
    BatteryStatus = 0x20,  // 9 bytes (see Battery)
    LongSerial    = 0x22,  // 10 ASCII characters
};

// What a square holds, in the board's codes.
enum Code : std::uint8_t {
    Empty   = 0,
    WPawn   = 1,
    WRook   = 2,
    WKnight = 3,
    WBishop = 4,
    WKing   = 5,
    WQueen  = 6,
    BPawn   = 7,
    BRook   = 8,
    BKnight = 9,
    BBishop = 10,
    BKing   = 11,
    BQueen  = 12,
    // 13 to 15: the special pieces some boards can tell (a draw or a resign piece); read as empty squares.
};

// One message as the board sent it: its id (top bit cleared) and its data, header removed.
struct Message {
    std::uint8_t id = 0;
    std::vector<std::uint8_t> data;
};

// Cuts the bytes read from the board into messages. Bytes arrive in pieces of any size (a reply may span several
// reads, and one read may hold the end of one reply and the start of the next), so the parser keeps what it has not
// yet made a message of. A byte that cannot start a message (its top bit clear) or a header whose size cannot be
// right is skipped, one byte at a time, until the stream makes sense again.
class Parser {
   public:
    // The messages completed by these bytes, in the order they were sent.
    std::vector<Message> feed(std::span<const std::uint8_t> bytes);
    // Bytes skipped because no message could start there, since the start.
    [[nodiscard]] std::size_t skipped() const { return skipped_; }

   private:
    std::vector<std::uint8_t> pending_;
    std::size_t skipped_ = 0;
};

// The largest message a board sends is a board dump (67 bytes); the parser refuses sizes above this.
inline constexpr std::size_t MaxMessageSize = 512;

// A message's bytes, header included: what a board sends, for the tests' fake boards.
std::vector<std::uint8_t> encode(std::uint8_t id, std::span<const std::uint8_t> data);

// The battery's state. Read from a real e-Board: the first byte is the charge in percent, the last one's lowest bit
// is set while it charges; the second and third were 0x7f (unknown) and are not read.
struct Battery {
    int percent   = 0;
    bool charging = false;
};
std::optional<Battery> readBattery(const Message& message);

// The firmware's version, "3.1".
std::optional<std::string> readVersion(const Message& message);

// The serial number, short or long, as text.
std::optional<std::string> readSerial(const Message& message);

// The 64 squares of a board dump, in the board's codes, a8 first (the board's field order).
std::optional<std::array<std::uint8_t, 64>> readBoardDump(const Message& message);

// A square that changed: its field (0 = a8 ... 63 = h1) and its code.
struct Field {
    int field         = 0;
    std::uint8_t code = Empty;
};
std::optional<Field> readFieldUpdate(const Message& message);

// The times of a DGT clock connected to the board, right side first in the message (the hours, then the minutes and
// the seconds in BCD), then its state. The left and right sides are the clock's; which one is White's depends on
// how the clock stands. Read from a DGT 3000 (version 2.0) on an e-Board: the board sends them when asked
// (SendClock), and every second while the clock runs once updates are on (SendUpdateNice); a press of the lever
// changes the state's bit 0x02 whichever side it goes down on (in option 25 the clock runs on as it was told); a
// reading now and then comes garbled (a button pressed in option 25, the clock switched on), and one saying no clock
// may come alone between two good ones. An acknowledgement of a command sent to the clock comes as the same
// message: it is not read as times, nor is a reading whose digits cannot be a time.
struct ClockReading {
    int left_seconds  = 0;
    int right_seconds = 0;
    bool running      = false;
    bool lever        = false;  // the state's bit 0x02: it changes at each press of the lever
    bool battery_low  = false;
    bool connected    = true;  // false when the board says no clock is there
};
std::optional<ClockReading> readClock(const Message& message);

// A DGT clock driven through the board (DGT 3000, DGT XL): a command is ClockMessage, the count of the bytes after
// it, ClockStart, what the command is, its data, then ClockStop. The clock acknowledges each one in a ClockTimes
// message and takes the next only then. Read from a DGT 3000: it sets and runs its times only in its option 25 (a
// computer's clock: its lever and buttons then do nothing to the times) and refuses them otherwise with an
// acknowledgement of error; it shows a text in any option. The times are plain numbers here, not BCD.
enum ClockByte : std::uint8_t { ClockMessage = 0x2b, ClockStart = 0x03, ClockStop = 0x00 };
enum ClockCommand : std::uint8_t {
    ClockDisplay   = 0x01,  // a DGT XL's six segments
    ClockShowTimes = 0x03,  // the text put away, the times shown again
    ClockButton    = 0x08,  // in an acknowledgement (with its top bit): a button pressed
    ClockVersion   = 0x09,
    ClockSetAndRun = 0x0a,
    ClockAscii     = 0x0c,  // a DGT 3000's eight characters
};
// Which side runs after a ClockSetAndRun.
enum class ClockRun : std::uint8_t { Left = 0x01, Right = 0x02, None = 0x04 };

// The commands' bytes. The times are cut at 9:59:59; the text at eight characters, those a DGT 3000 shows (ASCII).
std::vector<std::uint8_t> clockSetAndRun(int left_seconds, int right_seconds, ClockRun run);
std::vector<std::uint8_t> clockText(std::string_view text, bool beep);
std::vector<std::uint8_t> clockShowTimes();
std::vector<std::uint8_t> clockAskVersion();
// What a command is (ClockSetAndRun...), from its bytes; 0 for none.
std::uint8_t clockCommandOf(std::span<const std::uint8_t> bytes);

// An acknowledgement from the clock: the command it answers (top bit set: something the clock says by itself, as
// ClockButton | 0x80 for a button), whether it was taken, and its two bytes of data (a version: major in the high
// nibble of the first). A refused command comes back with `ok` false and no command.
struct ClockAck {
    std::uint8_t command = 0;
    bool ok              = false;
    std::uint8_t data[2]{};
};
std::optional<ClockAck> readClockAck(const Message& message);

}  // namespace fcg::eboard::dgt
