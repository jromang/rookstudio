// A Scid database in an archive someone gives the program to import into a database (#127): a zip archive, or a 7z
// archive, told by its first bytes. The archive is checked as the window checks a file dropped on it (isScid()), then
// its games are read as importScid() reads them, each written as PGN as a database's game is (importedPgn()) and given
// its key for the duplicates; a 7z's files are unpacked in memory up to 64 MiB. The seeds are our own test games'
// Scid databases in a zip and in two 7z archives (study/tests/data/scid/).

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>

#include <study/chessbase.hpp>
#include <study/import.hpp>
#include <study/scid.hpp>
#include <study/store.hpp>

#include "fuzz_file.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, std::size_t size) {
    const bool seven = size >= 6 && std::memcmp(data, "7z\xBC\xAF\x27\x1C", 6) == 0;
    const auto file  = fcg::fuzz::inputFile(data, size, seven ? ".7z" : ".zip");
    (void)fcg::study::isScid(file);
    try {
        fcg::study::ScidDatabase db(file, uint64_t{64} << 20);
        for (uint32_t record = 1; record <= db.records(); ++record) {
            if (auto game = db.read(record)) {
                const auto imported = fcg::study::importedGame(game->tree, game->chess960, game->damaged);
                (void)fcg::study::importedPgn(imported);
                (void)fcg::study::duplicateKey(imported);
            }
        }
    } catch (const std::exception&) {
    }
    return 0;
}
