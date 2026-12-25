#pragma once

// The files of an archive downloaded, a .tar.gz, a .tar or a .zip told by its first bytes: an engine's program
// (engine_downloads.hpp), a new version of RookStudio (self_update.hpp). Read as a stream, whatever their size.

#include <cstdint>
#include <filesystem>
#include <functional>
#include <limits>
#include <string>
#include <string_view>

#include <study/sources.hpp>

namespace fcg::archives {

inline constexpr uint64_t WHOLE = std::numeric_limits<uint64_t>::max();  // to the end of the stream

// Each regular file of `archive` whose path in it `wanted` takes, in the archive's order, given to `each` with the
// stream of its data and its size (WHOLE for a zip's); `each` reads it whole, or returns false to stop there. Why the
// archive cannot be read, in English for the log; empty when it was. Links and special files are left out.
[[nodiscard]] std::string readFiles(
    const std::filesystem::path& archive, const std::function<bool(std::string_view name)>& wanted,
    const std::function<bool(const std::string& name, study::ByteSource& in, uint64_t size)>& each);

// `size` bytes of `in` (WHOLE: to its end) written to `file`, through <file>.part; why not, empty when done.
[[nodiscard]] std::string writeFile(study::ByteSource& in, uint64_t size, const std::filesystem::path& file);

}  // namespace fcg::archives
