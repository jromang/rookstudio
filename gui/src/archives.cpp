#include "archives.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <system_error>
#include <utility>
#include <vector>

#include <tour/files.hpp>

namespace fcg::archives {

namespace fs = std::filesystem;

namespace {

// `size` bytes of `in` into `out`, fewer only at its end; how many came.
std::size_t readFull(study::ByteSource& in, char* out, std::size_t size) {
    std::size_t n = 0;
    while (n < size) {
        const auto k = in.read(out + n, size - n);
        if (k == 0) break;
        n += k;
    }
    return n;
}

// A number of a tar header: octal digits, or base 256 when the first byte's high bit is set (GNU, big files).
uint64_t tarNumber(const char* p, std::size_t n) {
    if (static_cast<unsigned char>(p[0]) & 0x80) {
        uint64_t v = static_cast<unsigned char>(p[0]) & 0x7F;
        for (std::size_t i = 1; i < n; ++i) v = (v << 8) | static_cast<unsigned char>(p[i]);
        return v;
    }
    uint64_t v    = 0;
    std::size_t i = 0;
    while (i < n && (p[i] == ' ' || p[i] == '\0')) ++i;
    for (; i < n && p[i] >= '0' && p[i] <= '7'; ++i) v = v * 8 + static_cast<uint64_t>(p[i] - '0');
    return v;
}

std::string tarText(const char* p, std::size_t n) { return std::string(p, strnlen(p, n)); }

// The header's checksum: the sum of its bytes, its own field taken as spaces.
bool tarChecksum(const std::array<char, 512>& h) {
    uint64_t sum = 0;
    for (std::size_t i = 0; i < h.size(); ++i) sum += i >= 148 && i < 156 ? ' ' : static_cast<unsigned char>(h[i]);
    return sum == tarNumber(h.data() + 148, 8);
}

// The path a pax header gives the next file: records "<length> <key>=<value>\n".
std::string paxPath(std::string_view data) {
    std::string path;
    for (std::size_t i = 0; i < data.size();) {
        const auto space = data.find(' ', i);
        if (space == std::string_view::npos) break;
        std::size_t length = 0;
        std::from_chars(data.data() + i, data.data() + space, length);
        if (length == 0 || i + length > data.size() || space + 1 >= i + length) break;
        const auto record = data.substr(space + 1, i + length - space - 2);  // without its "\n"
        if (record.rfind("path=", 0) == 0) path = std::string(record.substr(5));
        i += length;
    }
    return path;
}

// The regular files of a tar stream (ustar, GNU long names, pax paths).
std::string readTar(study::ByteSource& in, const std::function<bool(std::string_view)>& wanted,
                    const std::function<bool(const std::string&, study::ByteSource&, uint64_t)>& each) {
    std::array<char, 512> h{};
    std::string next_name;  // a GNU long name or a pax path, for the file after it
    std::vector<char> skip(1 << 16);
    bool first = true;
    for (;; first = false) {
        const auto got = readFull(in, h.data(), h.size());
        if (got == 0) return first ? "it is not a tar archive" : "";
        if (got < h.size()) return "the archive is cut short";
        if (std::all_of(h.begin(), h.end(), [](char c) { return c == 0; })) return {};  // its end
        if (!tarChecksum(h)) return "it is not a tar archive";
        std::string name = tarText(h.data(), 100);
        if (std::memcmp(h.data() + 257, "ustar", 5) == 0) {
            const auto prefix = tarText(h.data() + 345, 155);
            if (!prefix.empty()) name = prefix + "/" + name;
        }
        if (!next_name.empty()) name = std::exchange(next_name, {});
        const char type       = h[156];
        const uint64_t size   = tarNumber(h.data() + 124, 12);
        const uint64_t padded = (size + 511) / 512 * 512;
        if (type == 'L' || type == 'x') {
            if (size > (1u << 20)) return "a damaged archive";
            std::string data(static_cast<std::size_t>(padded), '\0');
            if (readFull(in, data.data(), data.size()) < data.size()) return "the archive is cut short";
            data.resize(static_cast<std::size_t>(size));
            next_name = type == 'L' ? std::string(data.c_str()) : paxPath(data);
            continue;
        }
        while (name.rfind("./", 0) == 0) name.erase(0, 2);
        const bool regular = type == '0' || type == '\0' || type == '7';
        uint64_t left      = padded;
        if (regular && wanted(name)) {
            if (!each(name, in, size)) return {};
            left = padded - size;  // the padding after it
        }
        while (left > 0) {
            const auto want = static_cast<std::size_t>(std::min<uint64_t>(skip.size(), left));
            if (readFull(in, skip.data(), want) < want) return "the archive is cut short";
            left -= want;
        }
    }
}

}  // namespace

std::string writeFile(study::ByteSource& in, uint64_t size, const fs::path& file) {
    std::error_code ec;
    const auto part = fs::path(file).concat(".part");
    tour::File f(tour::openFile(part, "wb"));
    if (!f) return "cannot write " + part.string();
    std::vector<char> buffer(1 << 16);
    std::string error;
    for (uint64_t left = size; left > 0;) {
        const auto want = static_cast<std::size_t>(std::min<uint64_t>(buffer.size(), left));
        const auto n    = in.read(buffer.data(), want);
        if (n == 0) {
            if (size != WHOLE) error = "the archive is cut short";
            break;
        }
        if (std::fwrite(buffer.data(), 1, n, f.get()) != n) {
            error = "cannot write " + part.string() + " (is the disk full?)";
            break;
        }
        if (size != WHOLE) left -= n;
    }
    if (std::fclose(f.release()) != 0 && error.empty()) error = "cannot write " + part.string();
    if (error.empty()) {
        fs::rename(part, file, ec);
        if (ec) error = "cannot rename " + part.string() + ": " + ec.message();
    }
    if (!error.empty()) fs::remove(part, ec);
    return error;
}

std::string readFiles(const fs::path& archive, const std::function<bool(std::string_view)>& wanted,
                      const std::function<bool(const std::string&, study::ByteSource&, uint64_t)>& each) {
    try {
        std::array<unsigned char, 4> magic{};
        {
            const tour::File f(tour::openFile(archive, "rb"));
            if (!f || std::fread(magic.data(), 1, magic.size(), f.get()) != magic.size())
                return "cannot read " + archive.string();
        }
        if (magic[0] == 'P' && magic[1] == 'K' && magic[2] == 3 && magic[3] == 4) {
            const auto files = study::zipFiles(
                archive, [&](std::string_view name) { return !name.empty() && name.back() != '/' && wanted(name); });
            for (const auto& file : files)
                if (!each(file->name(), *file, WHOLE)) break;
            return {};
        }
        // A tar archive, compressed with gzip or not.
        const auto sources = study::openSources(archive);
        if (sources.size() != 1) return "it is not a tar archive";
        return readTar(*sources.front(), wanted, each);
    } catch (const std::exception& e) {
        return e.what();
    }
}

}  // namespace fcg::archives
