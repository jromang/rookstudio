#pragma once

// A database's versions and backups (#157, mockup M18, board 5). A version is the database's folder as it is now, its
// files linked into another folder (hard links: instant and taking no room, since a database never writes a segment
// again, a commit only replacing its manifest; copies where the disk makes no links), what a big change (an import, a
// compaction, the headers of many games) is preceded by. A backup is the database in one .zip file (its files stored
// as they are), to be opened elsewhere. Either is restored into a new folder, the database it came from untouched. The
// folder's lock is never part of them; a backup leaves out the opening tree too (built again).

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <string>

#include "background.hpp"

namespace fcg::study {

struct FolderCopy {
    uint64_t files = 0;
    uint64_t bytes = 0;
    bool copied    = false;  // a version made of copies: the disk refused the links
    bool cancelled = false;
    std::string error;  // empty when done; what was written then removed
};

// The database's files linked into `to`, which must not be there yet; copied where the disk makes no links when
// `copy`, else nothing kept (`copied` set, with the error).
[[nodiscard]] FolderCopy linkFolder(const std::filesystem::path& from, const std::filesystem::path& to,
                                    bool copy = true);
// The database's files in the .zip `zip` (replaced when there), its opening tree left out; `progress` counts bytes.
[[nodiscard]] FolderCopy zipFolder(const std::filesystem::path& folder, const std::filesystem::path& zip,
                                   JobProgress& progress, const std::atomic<bool>& cancel);
// A backup's files into `folder`, which must not be there yet; an error for a .zip this program did not write (another
// method than stored, a name out of the folder) or damaged (its checksums).
[[nodiscard]] FolderCopy unzipFolder(const std::filesystem::path& zip, const std::filesystem::path& folder,
                                     JobProgress& progress, const std::atomic<bool>& cancel);

// A folder and what it holds removed a file at a time, its version.json first (a version leaves the list even when
// some of its files stay): what cannot be removed now (a file a database has open, on Windows) left for later. True
// when nothing is left. Never std::filesystem::remove_all, which can loop over a file it cannot remove.
bool removeFolder(const std::filesystem::path& folder);

// A .zip that zipFolder() wrote: its first file a database's, stored.
[[nodiscard]] bool isDatabaseBackup(const std::filesystem::path& zip);

}  // namespace fcg::study
