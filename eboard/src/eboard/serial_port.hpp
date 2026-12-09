#pragma once

// The link to an electronic board: a stream of bytes both ways. A serial port carries it: a USB board's CDC port
// (/dev/ttyACM0, COM3, /dev/cu.usbmodem…) or the serial profile of a board paired over Bluetooth (/dev/rfcomm0, the
// COM port Windows gives it, /dev/cu.DGT_BT…). The tests put a fake board in its place.

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace fcg::eboard {

// Why a link failed, said so that the interface can tell the user what to do (R7).
struct LinkError {
    enum class Kind {
        NotFound,          // the port is not there (unplugged, or the Bluetooth board not paired)
        PermissionDenied,  // the system refuses the port to this user: `group` names who may open it
        Busy,              // another program holds the port
        Lost,              // the port went away while it was open (unplugged, switched off, out of range)
        NoAnswer,          // the port opened, but nothing on it answered as a DGT board does
        Other,             // anything else: `detail` says what the system said
    };
    Kind kind = Kind::Other;
    std::string port;
    std::string group;   // PermissionDenied on Linux and macOS: the group that owns the port (uucp, dialout)
    std::string detail;  // the system's own message

    // In English, for logs and the probe; the interface writes its own, translated.
    [[nodiscard]] std::string describe() const;
};

class ByteStream {
   public:
    virtual ~ByteStream() = default;
    // Waits up to `timeout` for bytes and reads what came (at most buffer.size()): 0 when nothing came in time,
    // nullopt once the link is lost (error() says why).
    virtual std::optional<std::size_t> read(std::span<std::uint8_t> buffer, std::chrono::milliseconds timeout) = 0;
    // Sends the bytes, whole; false once the link is lost.
    virtual bool write(std::span<const std::uint8_t> bytes) = 0;
    [[nodiscard]] virtual LinkError error() const           = 0;
};

// A serial port, 9600 baud, 8 bits, no parity, one stop bit: what DGT's boards speak.
class SerialPort final : public ByteStream {
   public:
    // The port opened, or why it could not be.
    static std::unique_ptr<SerialPort> open(const std::string& port, LinkError& error);
    ~SerialPort() override;
    SerialPort(const SerialPort&)            = delete;
    SerialPort& operator=(const SerialPort&) = delete;

    std::optional<std::size_t> read(std::span<std::uint8_t> buffer, std::chrono::milliseconds timeout) override;
    bool write(std::span<const std::uint8_t> bytes) override;
    [[nodiscard]] LinkError error() const override { return error_; }

   private:
    SerialPort() = default;
    std::string port_;
    LinkError error_;
#ifdef _WIN32
    void* handle_         = nullptr;
    long long timeout_ms_ = -1;  // the read timeout the port was last set to
#else
    int fd_ = -1;
#endif
};

// A serial port that may hold a board.
struct PortInfo {
    std::string port;         // what SerialPort::open takes
    std::string description;  // what the system says the device is ("DGT Chessboard", "Bluetooth serial"), if known
    bool bluetooth    = false;
    bool likely_board = false;  // its name says DGT
};

// The serial ports there now, the likely boards first. Linux: USB serial ports and Bluetooth's rfcomm ports, named
// from sysfs; macOS: /dev/cu.*, Bluetooth's own and the incoming port left out; Windows: the registry's COM ports.
std::vector<PortInfo> listPorts();

}  // namespace fcg::eboard
