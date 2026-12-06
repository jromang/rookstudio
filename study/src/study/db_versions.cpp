#include "db_versions.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <vector>

#include <zlib.h>

#include <tour/files.hpp>
#include <tour/journal_events.hpp>

namespace fcg::study {

namespace fs = std::filesystem;

namespace {

// The database's files, relative to its folder, in a stable order: its lock left out; its opening tree too unless
// `tree` (a version keeps it, links costing nothing; a backup builds it again).
std::vector<fs::path> filesOf(const fs::path& folder, bool tree) {
    std::vector<fs::path> out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        const auto rel  = it->path().lexically_relative(folder);
        const auto top  = rel.begin()->string();
        const auto name = rel.filename().string();
        if (name == tour::LOCK_FILE) continue;
        if (!tree && (top.rfind("tree-", 0) == 0 || name == "tree.json")) continue;
        out.push_back(rel);
    }
    std::sort(out.begin(), out.end());
    return out;
}

void put16(std::vector<uint8_t>& b, uint32_t v) {
    b.push_back(static_cast<uint8_t>(v));
    b.push_back(static_cast<uint8_t>(v >> 8));
}
void put32(std::vector<uint8_t>& b, uint32_t v) {
    put16(b, v & 0xFFFF);
    put16(b, v >> 16);
}
uint32_t get16(const uint8_t* p) { return p[0] | p[1] << 8; }
uint32_t get32(const uint8_t* p) { return get16(p) | get16(p + 2) << 16; }

constexpr uint32_t LOCAL = 0x04034b50, CENTRAL = 0x02014b50, END = 0x06054b50;
constexpr uint32_t UTF8_NAMES = 0x0800;
constexpr uint64_t MAX_STORED = 0xFFFFFFFFull;  // a member past 4 GB would need ZIP64

}  // namespace

bool removeFolder(const fs::path& folder) {
    std::error_code ec;
    if (!fs::exists(folder, ec)) return true;
    fs::remove(folder / "version.json", ec);
    std::vector<fs::path> files, folders;
    for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec)) {
        if (it->is_directory(ec))
            folders.push_back(it->path());
        else
            files.push_back(it->path());
    }
    for (const auto& f : files) fs::remove(f, ec);
    // The deepest first: a folder is removed once empty.
    std::sort(folders.begin(), folders.end(),
              [](const fs::path& a, const fs::path& b) { return a.native().size() > b.native().size(); });
    for (const auto& d : folders) fs::remove(d, ec);
    fs::remove(folder, ec);
    return !fs::exists(folder, ec);
}

FolderCopy linkFolder(const fs::path& from, const fs::path& to, bool copy) {
    FolderCopy out;
    std::error_code ec;
    if (fs::exists(to, ec)) {
        out.error = to.string() + " is there already";
        return out;
    }
    for (const auto& rel : filesOf(from, true)) {
        const auto src = from / rel, dst = to / rel;
        fs::create_directories(dst.parent_path(), ec);
        // The manifest and the other small files of JSON copied: those are replaced by a rename, never written in
        // place.
        const bool small = rel.extension() == ".json";
        ec.clear();
        if (!small) fs::create_hard_link(src, dst, ec);
        if (small || ec) {
            if (!small) {
                out.copied = true;
                if (!copy) {
                    out.error = "cannot link " + src.string() + " into " + to.string() + ": " + ec.message();
                    removeFolder(to);
                    return out;
                }
            }
            ec.clear();
            fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
            if (ec) {
                out.error = "cannot copy " + src.string() + ": " + ec.message();
                removeFolder(to);
                return out;
            }
        }
        ++out.files;
        out.bytes += fs::file_size(src, ec);
    }
    return out;
}

FolderCopy zipFolder(const fs::path& folder, const fs::path& zip, JobProgress& progress,
                     const std::atomic<bool>& cancel) {
    FolderCopy out;
    const auto files = filesOf(folder, false);
    std::error_code ec;
    uint64_t total = 0;
    for (const auto& rel : files) total += fs::file_size(folder / rel, ec);
    progress.total = total;
    progress.done  = 0;
    const auto tmp = fs::path(zip).concat(".tmp");
    tour::File file(tour::openFile(tmp, "wb+"));
    const auto fail = [&](std::string why) {
        out.error = std::move(why);
        file.reset();
        fs::remove(tmp, ec);
        return out;
    };
    if (!file) return fail("cannot write " + tmp.string());
    std::vector<uint8_t> central;
    uint64_t offset = 0;
    std::vector<char> buffer(1 << 20);
    for (const auto& rel : files) {
        if (cancel) {
            out.cancelled = true;
            return fail({});
        }
        const auto src  = folder / rel;
        const auto size = fs::file_size(src, ec);
        if (ec || size > MAX_STORED || offset > MAX_STORED) return fail(src.string() + " is too large for a backup");
        const auto name = rel.generic_u8string();
        // Its CRC first, read once: the header written whole, without a descriptor after the data.
        tour::File in(tour::openFile(src, "rb"));
        if (!in) return fail("cannot read " + src.string());
        uLong crc = crc32(0L, Z_NULL, 0);
        for (std::size_t n; (n = std::fread(buffer.data(), 1, buffer.size(), in.get())) > 0;)
            crc = crc32(crc, reinterpret_cast<const Bytef*>(buffer.data()), static_cast<uInt>(n));
        std::vector<uint8_t> head;
        put32(head, LOCAL);
        put16(head, 20);
        put16(head, UTF8_NAMES);
        put16(head, 0);     // stored
        put16(head, 0);     // time
        put16(head, 0x21);  // date: 1980-01-01
        put32(head, static_cast<uint32_t>(crc));
        put32(head, static_cast<uint32_t>(size));
        put32(head, static_cast<uint32_t>(size));
        put16(head, static_cast<uint32_t>(name.size()));
        put16(head, 0);
        head.insert(head.end(), name.begin(), name.end());
        if (std::fwrite(head.data(), 1, head.size(), file.get()) != head.size())
            return fail("cannot write " + zip.string());
        std::rewind(in.get());
        for (std::size_t n; (n = std::fread(buffer.data(), 1, buffer.size(), in.get())) > 0;) {
            if (std::fwrite(buffer.data(), 1, n, file.get()) != n)
                return fail("cannot write " + zip.string() + " (is the disk full?)");
            progress.done.fetch_add(n);
        }
        put32(central, CENTRAL);
        put16(central, 20);
        put16(central, 20);
        put16(central, UTF8_NAMES);
        put16(central, 0);
        put16(central, 0);
        put16(central, 0x21);
        put32(central, static_cast<uint32_t>(crc));
        put32(central, static_cast<uint32_t>(size));
        put32(central, static_cast<uint32_t>(size));
        put16(central, static_cast<uint32_t>(name.size()));
        put16(central, 0);  // extra
        put16(central, 0);  // comment
        put16(central, 0);  // disk
        put16(central, 0);  // internal attributes
        put32(central, 0);  // external attributes
        put32(central, static_cast<uint32_t>(offset));
        central.insert(central.end(), name.begin(), name.end());
        offset += head.size() + size;
        ++out.files;
        out.bytes += size;
    }
    std::vector<uint8_t> end;
    put32(end, END);
    put16(end, 0);
    put16(end, 0);
    put16(end, static_cast<uint32_t>(out.files));
    put16(end, static_cast<uint32_t>(out.files));
    put32(end, static_cast<uint32_t>(central.size()));
    put32(end, static_cast<uint32_t>(offset));
    put16(end, 0);
    if (std::fwrite(central.data(), 1, central.size(), file.get()) != central.size() ||
        std::fwrite(end.data(), 1, end.size(), file.get()) != end.size() || !tour::syncFile(file.get()))
        return fail("cannot write " + zip.string() + " (is the disk full?)");
    if (std::fclose(file.release()) != 0) return fail("cannot write " + zip.string());
    fs::rename(tmp, zip, ec);
    if (ec) return fail("cannot write " + zip.string() + ": " + ec.message());
    tour::syncFolder(zip.parent_path());
    return out;
}

FolderCopy unzipFolder(const fs::path& zip, const fs::path& folder, JobProgress& progress,
                       const std::atomic<bool>& cancel) {
    FolderCopy out;
    std::error_code ec;
    if (fs::exists(folder, ec)) {
        out.error = folder.string() + " is there already";
        return out;
    }
    progress.total = fs::file_size(zip, ec);
    progress.done  = 0;
    tour::File in(tour::openFile(zip, "rb"));
    const auto fail = [&](std::string why) {
        out.error = std::move(why);
        removeFolder(folder);
        return out;
    };
    if (!in) return fail("cannot read " + zip.string());
    std::vector<char> buffer(1 << 20);
    for (;;) {
        if (cancel) {
            out.cancelled = true;
            return fail({});
        }
        std::array<uint8_t, 30> head{};
        if (std::fread(head.data(), 1, 4, in.get()) != 4) return fail(zip.string() + " is cut short");
        const auto sig = get32(head.data());
        if (sig == CENTRAL || sig == END) break;  // the files are over
        if (sig != LOCAL || std::fread(head.data() + 4, 1, 26, in.get()) != 26)
            return fail(zip.string() + " is not a backup of a database");
        const auto flags = get16(head.data() + 6), method = get16(head.data() + 8);
        const auto crc = get32(head.data() + 14), size = get32(head.data() + 18);
        const auto name_len = get16(head.data() + 26), extra_len = get16(head.data() + 28);
        if (method != 0 || (flags & 8))
            return fail(zip.string() + " was not written by RookStudio's backup (its files are compressed)");
        std::string name(name_len, '\0');
        if (std::fread(name.data(), 1, name_len, in.get()) != name_len) return fail(zip.string() + " is cut short");
        if (extra_len) std::fseek(in.get(), extra_len, SEEK_CUR);
        const auto rel = fs::path(std::u8string(name.begin(), name.end()));
        if (name.empty() || rel.is_absolute() || rel.has_root_name() ||
            std::any_of(rel.begin(), rel.end(), [](const fs::path& p) { return p == ".."; }))
            return fail(zip.string() + " holds a name out of its folder: " + name);
        const auto dst = folder / rel;
        if (rel.filename() == tour::LOCK_FILE) {  // the folder's lock, from a .zip written while it was open
            std::fseek(in.get(), static_cast<long>(size), SEEK_CUR);
            continue;
        }
        if (name.back() == '/') {  // a folder's own entry (the .zip written again by another tool)
            fs::create_directories(dst, ec);
            if (size != 0) std::fseek(in.get(), static_cast<long>(size), SEEK_CUR);
            continue;
        }
        fs::create_directories(dst.parent_path(), ec);
        tour::File outf(tour::openFile(dst, "wb"));
        if (!outf) return fail("cannot write " + dst.string());
        uLong sum     = crc32(0L, Z_NULL, 0);
        uint64_t left = size;
        while (left > 0) {
            const auto want = static_cast<std::size_t>(std::min<uint64_t>(left, buffer.size()));
            const auto n    = std::fread(buffer.data(), 1, want, in.get());
            if (n != want) return fail(zip.string() + " is cut short");
            sum = crc32(sum, reinterpret_cast<const Bytef*>(buffer.data()), static_cast<uInt>(n));
            if (std::fwrite(buffer.data(), 1, n, outf.get()) != n)
                return fail("cannot write " + dst.string() + " (is the disk full?)");
            left -= n;
            progress.done.fetch_add(n);
        }
        if (!tour::syncFile(outf.get()) || std::fclose(outf.release()) != 0)
            return fail("cannot write " + dst.string());
        if (sum != crc) return fail(zip.string() + " is damaged: " + name + " does not read as it was written");
        ++out.files;
        out.bytes += size;
    }
    if (out.files == 0) return fail(zip.string() + " holds no database");
    if (!fs::is_regular_file(folder / "manifest.json", ec))
        return fail(zip.string() + " is not a backup of a database");
    return out;
}

bool isDatabaseBackup(const fs::path& zip) {
    auto ext = zip.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (ext != ".zip") return false;
    // Its files read in turn, stored all, until its manifest (another tool may have put the folders first).
    tour::File in(tour::openFile(zip, "rb"));
    if (!in) return false;
    for (int files = 0; files < 256; ++files) {
        std::array<uint8_t, 30> head{};
        if (std::fread(head.data(), 1, head.size(), in.get()) != head.size() || get32(head.data()) != LOCAL ||
            get16(head.data() + 8) != 0 || (get16(head.data() + 6) & 8))
            return false;
        std::string name(get16(head.data() + 26), '\0');
        if (name.empty() || std::fread(name.data(), 1, name.size(), in.get()) != name.size()) return false;
        if (name == "manifest.json") return true;
        if (std::fseek(in.get(),
                       static_cast<long>(get16(head.data() + 28)) + static_cast<long>(get32(head.data() + 18)),
                       SEEK_CUR) != 0)
            return false;
    }
    return false;
}

}  // namespace fcg::study
