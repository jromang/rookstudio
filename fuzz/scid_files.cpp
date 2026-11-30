// A Scid database in its own files, read as importInto() reads it (#127): the input's first byte chooses the format
// (even: 4, odd: 5), then it holds the three files, each its size in four bytes (little-endian) then its bytes, in
// this order: the index (.si4 or .si5), the names (.sn4 or .sn5), the games (.sg4 or .sg5). A file the input ends
// before is left out, a size past the input's end takes the rest. Each game read is written as PGN as a database's
// game is (importedPgn()) and given its key for the duplicates. The seeds are our own test games' Scid databases
// (study/tests/data/scid/) so packed: whole, and without their games' file.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include <study/import.hpp>
#include <study/scid.hpp>
#include <study/store.hpp>

#include "fuzz_file.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, std::size_t size) {
    static const auto dir = fcg::fuzz::ownFolder("scid-files");
    if (size == 0) return 0;
    const char version = (data[0] & 1) ? '5' : '4';
    std::size_t at     = 1;
    for (const char kind : {'i', 'n', 'g'}) {
        for (const char v : {'4', '5'}) {  // the other format's files go, so that only one database is there
            std::error_code ec;
            if (v != version) std::filesystem::remove(dir / (std::string("Base.s") + kind + v), ec);
        }
        const auto file = dir / (std::string("Base.s") + kind + version);
        if (size - at < 4) {
            std::error_code ec;
            std::filesystem::remove(file, ec);  // left out: the last input's copy goes
            continue;
        }
        std::size_t bytes = data[at] | std::size_t{data[at + 1]} << 8 | std::size_t{data[at + 2]} << 16 |
                            std::size_t{data[at + 3]} << 24;
        at += 4;
        if (bytes > size - at) bytes = size - at;
        fcg::fuzz::writeFile(file, std::string(reinterpret_cast<const char*>(data + at), bytes));
        at += bytes;
    }
    fcg::study::ImportProgress progress;
    const std::atomic<bool> cancel{false};
    fcg::study::ScidReport report;
    (void)fcg::study::importScid(
        dir / (std::string("Base.si") + version), fcg::study::ImportOptions{1, 4096}, progress, cancel,
        [](std::vector<fcg::study::ImportedGame>&& batch) {
            for (const auto& game : batch) {
                (void)fcg::study::importedPgn(game);
                (void)fcg::study::duplicateKey(game);
            }
        },
        &report);
    return 0;
}
