#pragma once

// RookStudio offered to open .pgn, .fen and .epd files from the file manager (#227, mockup M18, board 5). The program
// comes as an archive, without an installer: it declares itself, for the types the user ticked (at the first start,
// or in Settings). On Windows, in the user's classes of the registry (HKEY_CURRENT_USER\Software\Classes): RookStudio
// among the programs that open the type, its default when no other program has it. On Linux, a desktop file in the
// user's applications (with the program's icon) and the types FEN and EPD, which the system does not know; the file
// manager then offers RookStudio, and the user chooses it. On macOS, the bundle declares the types itself (its
// Info.plist): nothing to write. Kept in the profile (file-types.json), declared again at each start: the archive may
// have moved.

#include <filesystem>
#include <set>
#include <string>

namespace fcg::file_types {

// Whether the program declares itself here (Windows, Linux), rather than its bundle (macOS).
[[nodiscard]] bool declares() noexcept;

// The types ticked, kept in the profile: ".pgn", ".fen", ".epd".
[[nodiscard]] std::set<std::string> chosen(const std::filesystem::path& profile);
// Ticked and declared for `program` (the executable); those no longer ticked taken back. Empty when done, else what
// failed.
std::string choose(const std::filesystem::path& profile, const std::set<std::string>& types,
                   const std::filesystem::path& program);
// At each start: the types kept declared again, for `program` where it is now.
void refresh(const std::filesystem::path& profile, const std::filesystem::path& program);

// What is written, for the tests: in `data` (Linux: XDG_DATA_HOME's place).
std::string declareIn(const std::filesystem::path& data, const std::set<std::string>& types,
                      const std::filesystem::path& program);
// The desktop file's text for these types.
[[nodiscard]] std::string desktopFile(const std::set<std::string>& types, const std::filesystem::path& program);

}  // namespace fcg::file_types
