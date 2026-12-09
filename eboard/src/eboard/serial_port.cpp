#include "serial_port.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <system_error>

#ifdef _WIN32
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#else
#    include <fcntl.h>
#    include <grp.h>
#    include <poll.h>
#    include <sys/file.h>
#    include <sys/stat.h>
#    include <termios.h>
#    include <unistd.h>
#    include <cerrno>
#    include <cstring>
#endif

namespace fcg::eboard {

#ifdef __linux__
bool setLinuxSpeed(int fd, unsigned speed);  // serial_speed_linux.cpp
#endif

namespace fs = std::filesystem;

std::string LinkError::describe() const {
    switch (kind) {
        case Kind::NotFound:
            return port + " is not there: is the board plugged in, switched on, or paired over Bluetooth?";
        case Kind::PermissionDenied:
            if (!group.empty())
                return "The system refuses " + port + " to this user: add yourself to the group " + group +
                       " (sudo usermod -aG " + group + " $USER), then log out and in again.";
            return "The system refuses " + port + " to this user.";
        case Kind::Busy:
            return port + " is used by another program: close it, then connect again.";
        case Kind::Lost:
            return "The board on " + port + " went away: plugged out, switched off or out of range.";
        case Kind::NoAnswer:
            return "Nothing on " + port + " answers as a DGT board: is it another device?";
        case Kind::Other:
            break;
    }
    return port + ": " + detail;
}

namespace {

bool likelyBoard(const std::string& text) {
    std::string upper = text;
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) { return char(std::toupper(c)); });
    return upper.find("DGT") != std::string::npos;
}

void sortPorts(std::vector<PortInfo>& ports) {
    std::sort(ports.begin(), ports.end(), [](const PortInfo& a, const PortInfo& b) {
        if (a.likely_board != b.likely_board) return a.likely_board;
        return a.port < b.port;
    });
}

}  // namespace

#ifdef _WIN32

namespace {

std::string systemMessage(DWORD code) {
    char* text = nullptr;
    const DWORD length =
        FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                       nullptr, code, 0, reinterpret_cast<char*>(&text), 0, nullptr);
    std::string message = length ? std::string(text, length) : "error " + std::to_string(code);
    if (text) LocalFree(text);
    while (!message.empty() && (message.back() == '\n' || message.back() == '\r' || message.back() == ' '))
        message.pop_back();
    return message;
}

LinkError windowsError(const std::string& port, DWORD code, bool opening) {
    LinkError error;
    error.port   = port;
    error.detail = systemMessage(code);
    switch (code) {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
            error.kind = opening ? LinkError::Kind::NotFound : LinkError::Kind::Lost;
            break;
        case ERROR_ACCESS_DENIED:  // a COM port another program has open
            error.kind = opening ? LinkError::Kind::Busy : LinkError::Kind::Lost;
            break;
        default:
            error.kind = opening ? LinkError::Kind::Other : LinkError::Kind::Lost;
    }
    return error;
}

}  // namespace

std::unique_ptr<SerialPort> SerialPort::open(const std::string& port, LinkError& error) {
    // COM10 and above are only reached through the device namespace; the lower ones work through it too.
    const std::string path = port.rfind("\\\\.\\", 0) == 0 ? port : "\\\\.\\" + port;
    const std::wstring wide(path.begin(), path.end());
    HANDLE handle = CreateFileW(wide.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        error = windowsError(port, GetLastError(), true);
        return nullptr;
    }
    DCB dcb{};
    dcb.DCBlength = sizeof dcb;
    if (!GetCommState(handle, &dcb)) {
        error = windowsError(port, GetLastError(), true);
        CloseHandle(handle);
        return nullptr;
    }
    dcb.BaudRate      = CBR_9600;
    dcb.ByteSize      = 8;
    dcb.Parity        = NOPARITY;
    dcb.StopBits      = ONESTOPBIT;
    dcb.fBinary       = TRUE;
    dcb.fParity       = FALSE;
    dcb.fOutxCtsFlow  = FALSE;
    dcb.fOutxDsrFlow  = FALSE;
    dcb.fDtrControl   = DTR_CONTROL_ENABLE;
    dcb.fRtsControl   = RTS_CONTROL_ENABLE;
    dcb.fOutX         = FALSE;
    dcb.fInX          = FALSE;
    dcb.fNull         = FALSE;
    dcb.fAbortOnError = FALSE;
    if (!SetCommState(handle, &dcb)) {
        error = windowsError(port, GetLastError(), true);
        CloseHandle(handle);
        return nullptr;
    }
    PurgeComm(handle, PURGE_RXCLEAR | PURGE_TXCLEAR);
    std::unique_ptr<SerialPort> serial(new SerialPort);
    serial->port_       = port;
    serial->error_.port = port;
    serial->handle_     = handle;
    return serial;
}

SerialPort::~SerialPort() {
    if (handle_) CloseHandle(static_cast<HANDLE>(handle_));
}

std::optional<std::size_t> SerialPort::read(std::span<std::uint8_t> buffer, std::chrono::milliseconds timeout) {
    if (!handle_ || error_.kind == LinkError::Kind::Lost) return std::nullopt;
    const HANDLE handle = static_cast<HANDLE>(handle_);
    if (timeout.count() != timeout_ms_) {
        // Return at once with what is there, else wait up to the timeout for the first byte.
        COMMTIMEOUTS timeouts{};
        timeouts.ReadIntervalTimeout         = MAXDWORD;
        timeouts.ReadTotalTimeoutMultiplier  = MAXDWORD;
        timeouts.ReadTotalTimeoutConstant    = DWORD(std::max<long long>(1, timeout.count()));
        timeouts.WriteTotalTimeoutConstant   = 2000;
        timeouts.WriteTotalTimeoutMultiplier = 0;
        if (!SetCommTimeouts(handle, &timeouts)) {
            error_ = windowsError(port_, GetLastError(), false);
            return std::nullopt;
        }
        timeout_ms_ = timeout.count();
    }
    DWORD got = 0;
    if (!ReadFile(handle, buffer.data(), DWORD(buffer.size()), &got, nullptr)) {
        error_ = windowsError(port_, GetLastError(), false);
        return std::nullopt;
    }
    return std::size_t(got);
}

bool SerialPort::write(std::span<const std::uint8_t> bytes) {
    if (!handle_ || error_.kind == LinkError::Kind::Lost) return false;
    DWORD sent = 0;
    if (!WriteFile(static_cast<HANDLE>(handle_), bytes.data(), DWORD(bytes.size()), &sent, nullptr) ||
        sent != bytes.size()) {
        error_      = windowsError(port_, GetLastError(), false);
        error_.kind = LinkError::Kind::Lost;
        return false;
    }
    return true;
}

std::vector<PortInfo> listPorts() {
    std::vector<PortInfo> ports;
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &key) != ERROR_SUCCESS)
        return ports;
    for (DWORD index = 0;; ++index) {
        wchar_t name[256];
        DWORD name_length = 256;
        wchar_t value[256];
        DWORD value_size = sizeof value;
        DWORD type       = 0;
        const LONG status =
            RegEnumValueW(key, index, name, &name_length, nullptr, &type, reinterpret_cast<BYTE*>(value), &value_size);
        if (status == ERROR_NO_MORE_ITEMS) break;
        if (status != ERROR_SUCCESS || type != REG_SZ) continue;
        const std::wstring device(name, name_length);
        const std::wstring com(value, wcsnlen(value, value_size / sizeof(wchar_t)));
        PortInfo info;
        info.port         = std::string(com.begin(), com.end());  // COM names are ASCII
        info.description  = std::string(device.begin(), device.end());
        info.bluetooth    = device.find(L"BthModem") != std::wstring::npos;
        info.likely_board = likelyBoard(info.description);
        ports.push_back(std::move(info));
    }
    RegCloseKey(key);
    sortPorts(ports);
    return ports;
}

#else  // POSIX: Linux and macOS

namespace {

std::string groupOf(const std::string& port) {
    struct stat st{};
    if (::stat(port.c_str(), &st) != 0) return {};
    if (const group* g = ::getgrgid(st.st_gid)) return g->gr_name;
    return {};
}

LinkError posixError(const std::string& port, int code, bool opening) {
    LinkError error;
    error.port   = port;
    error.detail = std::strerror(code);
    if (!opening) {
        error.kind = LinkError::Kind::Lost;
        return error;
    }
    switch (code) {
        case ENOENT:
        case ENODEV:
        case ENXIO:
            error.kind = LinkError::Kind::NotFound;
            break;
        case EACCES:
        case EPERM:
            error.kind  = LinkError::Kind::PermissionDenied;
            error.group = groupOf(port);
            break;
        case EBUSY:
        case EWOULDBLOCK:
            error.kind = LinkError::Kind::Busy;
            break;
        default:
            error.kind = LinkError::Kind::Other;
    }
    return error;
}

}  // namespace

std::unique_ptr<SerialPort> SerialPort::open(const std::string& port, LinkError& error) {
    const int fd = ::open(port.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        error = posixError(port, errno, true);
        return nullptr;
    }
    // Two programs reading one board would each lose half of its messages: the port is taken by one at a time, as
    // other serial programs take it (an advisory lock).
    if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
        error = posixError(port, errno == EWOULDBLOCK ? EBUSY : errno, true);
        ::close(fd);
        return nullptr;
    }
    termios tty{};
    if (::tcgetattr(fd, &tty) != 0) {
        error = posixError(port, errno, true);
        ::close(fd);
        return nullptr;
    }
    ::cfmakeraw(&tty);
#    ifndef __linux__
    ::cfsetispeed(&tty, B9600);
    ::cfsetospeed(&tty, B9600);
#    endif
    tty.c_cflag |= CLOCAL | CREAD;
    tty.c_cflag &= ~tcflag_t(CSTOPB | PARENB);
#    ifdef CRTSCTS
    tty.c_cflag &= ~tcflag_t(CRTSCTS);
#    endif
    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 0;
    if (::tcsetattr(fd, TCSANOW, &tty) != 0) {
        error = posixError(port, errno, true);
        ::close(fd);
        return nullptr;
    }
#    ifdef __linux__
    // 9600 baud (serial_speed_linux.cpp): a USB or Bluetooth board ignores it, a serial adapter's needs it.
    if (!setLinuxSpeed(fd, 9600)) {
        error = posixError(port, errno, true);
        ::close(fd);
        return nullptr;
    }
#    endif
    ::tcflush(fd, TCIOFLUSH);
    std::unique_ptr<SerialPort> serial(new SerialPort);
    serial->port_       = port;
    serial->error_.port = port;
    serial->fd_         = fd;
    return serial;
}

SerialPort::~SerialPort() {
    if (fd_ >= 0) ::close(fd_);
}

std::optional<std::size_t> SerialPort::read(std::span<std::uint8_t> buffer, std::chrono::milliseconds timeout) {
    if (fd_ < 0 || error_.kind == LinkError::Kind::Lost) return std::nullopt;
    pollfd p{fd_, POLLIN, 0};
    const int ready = ::poll(&p, 1, int(timeout.count()));
    if (ready < 0) {
        if (errno == EINTR) return 0;
        error_ = posixError(port_, errno, false);
        return std::nullopt;
    }
    if (ready == 0) return 0;
    if (p.revents & (POLLERR | POLLNVAL)) {
        error_ = posixError(port_, EIO, false);
        return std::nullopt;
    }
    const ssize_t got = ::read(fd_, buffer.data(), buffer.size());
    if (got > 0) return std::size_t(got);
    if (got < 0 && (errno == EAGAIN || errno == EINTR)) return 0;
    // Readable with nothing to read, or a hang-up: the device is gone.
    error_ = posixError(port_, got < 0 ? errno : EIO, false);
    return std::nullopt;
}

bool SerialPort::write(std::span<const std::uint8_t> bytes) {
    if (fd_ < 0 || error_.kind == LinkError::Kind::Lost) return false;
    std::size_t sent = 0;
    while (sent < bytes.size()) {
        const ssize_t n = ::write(fd_, bytes.data() + sent, bytes.size() - sent);
        if (n > 0) {
            sent += std::size_t(n);
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) {
            pollfd p{fd_, POLLOUT, 0};
            if (::poll(&p, 1, 2000) > 0 && !(p.revents & (POLLERR | POLLHUP | POLLNVAL))) continue;
        }
        error_ = posixError(port_, n < 0 ? errno : EIO, false);
        return false;
    }
    return true;
}

namespace {

std::string firstLine(const fs::path& file) {
    std::ifstream in(file);
    std::string line;
    std::getline(in, line);
    return line;
}

}  // namespace

std::vector<PortInfo> listPorts() {
    std::vector<PortInfo> ports;
    std::error_code ec;
#    ifdef __APPLE__
    for (const auto& entry : fs::directory_iterator("/dev", ec)) {
        const std::string name = entry.path().filename().string();
        if (name.rfind("cu.", 0) != 0 || name == "cu.Bluetooth-Incoming-Port") continue;
        PortInfo info;
        info.port         = entry.path().string();
        info.bluetooth    = name.find("usbmodem") == std::string::npos && name.find("usbserial") == std::string::npos;
        info.likely_board = likelyBoard(name);
        ports.push_back(std::move(info));
    }
#    else
    for (const auto& entry : fs::directory_iterator("/sys/class/tty", ec)) {
        const std::string name = entry.path().filename().string();
        const bool bluetooth   = name.rfind("rfcomm", 0) == 0;
        if (!bluetooth && name.rfind("ttyACM", 0) != 0 && name.rfind("ttyUSB", 0) != 0) continue;
        PortInfo info;
        info.port      = "/dev/" + name;
        info.bluetooth = bluetooth;
        if (!fs::exists(info.port, ec)) continue;
        if (bluetooth) {
            info.description = "Bluetooth serial";
        } else {
            // The USB device's own strings, one folder above the interface the tty hangs from.
            const fs::path device = fs::canonical(entry.path() / "device", ec);
            if (!ec) {
                const std::string product      = firstLine(device.parent_path() / "product");
                const std::string manufacturer = firstLine(device.parent_path() / "manufacturer");
                info.description               = product;
                if (!manufacturer.empty() && product.find(manufacturer) == std::string::npos)
                    info.description = manufacturer + (product.empty() ? "" : " " + product);
            }
            ec.clear();
        }
        info.likely_board = likelyBoard(info.description);
        ports.push_back(std::move(info));
    }
#    endif
    sortPorts(ports);
    return ports;
}

#endif

}  // namespace fcg::eboard
