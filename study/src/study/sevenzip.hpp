#pragma once

// A 7z archive's PGN files, read as one stream of text: its folders decoded as they are read (LZMA, LZMA2, or stored),
// nothing unpacked onto the disk, the PGN files given one after the other (a line break between two), the other files
// passed over. Lumbra's Gigabase comes so. Other files of an archive (a Scid database's) are unpacked in memory. Uses
// the LZMA SDK's reader of the archive's headers (public domain).

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "sources.hpp"

namespace fcg::study {

// Throws std::runtime_error with a readable message for a file that is no 7z archive, one compressed in a way this
// reader does not decode (PPMd, BZip2, filters, encryption), or one without a PGN file.
[[nodiscard]] std::unique_ptr<ByteSource> sevenZipSource(const std::filesystem::path& file);

// The names of a 7z archive's files (UTF-8, its folders' names left out), in the archive's order. Only its headers
// are read. Throws std::runtime_error for a file that is no 7z archive.
[[nodiscard]] std::vector<std::string> sevenZipNames(const std::filesystem::path& file);
// The files of a 7z archive whose names `wanted` takes, each unpacked whole in memory, in the archive's order: the
// folders that hold them decoded, the others passed over. Throws std::runtime_error as sevenZipSource() does, for a
// file cut short, or when the files take more than `most` bytes unpacked.
[[nodiscard]] std::vector<std::pair<std::string, std::vector<uint8_t>>> sevenZipFiles(
    const std::filesystem::path& file, const std::function<bool(const std::string& name)>& wanted, uint64_t most);

}  // namespace fcg::study
