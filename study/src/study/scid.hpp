#pragma once

// Scid's databases, read in place and never written:
// - format 4: a .si4 of fixed records (one a game: its names' numbers, date, ratings, result, ECO, flags, and where
//   its data is), the names in .sn4 (players, events, sites, rounds; sorted and front-coded), the games in .sg4;
// - format 5: .si5 (56-byte records), .sn5 (the names one after the other, each with its kind), .sg5.
//
// A database is opened from any of its three files, then read record by record, in order or not: each game as a
// GameTree (tags, start position, moves with their comments, symbols and variations). The files are mapped and read
// where each record points, so a database of millions of games is never loaded whole.
//
// What a game brings:
// - the tags its record holds, those its data holds besides, and its flags as a ScidFlags tag (their letters, as
//   Scid writes them in PGN), the deleted mark left out;
// - comments before and after the moves, NAGs, variations to any depth; the squares and arrows Scid keeps in its
//   comments ([%draw ...], [%mark ...], [%arrow ...]) become the moves' coloured squares and arrows, as [%csl] and
//   [%cal] already are.
// What stays out: the games marked deleted, counted in the reader's report.
//
// The reader is written for RookStudio from the format as Scid's sources describe it; none of their code is copied.

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "game.hpp"
#include "import.hpp"
#include "imported_game.hpp"

namespace fcg::study {

enum class ScidFormat : uint8_t { Scid4, Scid5 };

// The file is one of a Scid database's (.si4, .sn4, .sg4, .si5, .sn5, .sg5), whatever the case of its name.
[[nodiscard]] bool isScid(const std::filesystem::path& file);

// One game of a database.
struct ScidGame {
    GameTree tree;
    bool chess960   = false;
    uint32_t record = 0;  // its record in the database, from 1
    bool damaged    = false;
    std::string problem;  // what could not be read, when damaged: the moves and notes before it are kept
};

// What the games read so far left out, and what could not be read.
struct ScidReport {
    uint64_t records    = 0;            // read
    uint64_t games      = 0;            // given
    uint64_t deleted    = 0;            // games marked deleted, left out
    uint64_t damaged    = 0;            // games given with what could be read of them
    uint64_t unreadable = 0;            // records whose data could not be read at all
    std::vector<std::string> problems;  // the first problems met, each naming its record
};

class ScidDatabase {
   public:
    // `file` is any of a database's three files. Throws std::runtime_error with a readable message when a file the
    // database needs is missing or is not of the format.
    explicit ScidDatabase(const std::filesystem::path& file);
    ~ScidDatabase();
    ScidDatabase(ScidDatabase&&) noexcept;
    ScidDatabase& operator=(ScidDatabase&&) noexcept;
    ScidDatabase(const ScidDatabase&)            = delete;
    ScidDatabase& operator=(const ScidDatabase&) = delete;

    [[nodiscard]] ScidFormat format() const noexcept;
    // Its records: games, deleted ones among them. Record numbers run from 1 to records().
    [[nodiscard]] uint32_t records() const noexcept;

    // Record `record`'s game; none for a deleted game or a record that cannot be read (the report says why). Throws
    // std::out_of_range for a record past the last.
    [[nodiscard]] std::optional<ScidGame> read(uint32_t record);

    // What the games read so far left out.
    [[nodiscard]] const ScidReport& report() const noexcept;
    // The size of the index file, and the bytes of it the records read so far end at: a progress.
    [[nodiscard]] uint64_t indexBytes() const noexcept;
    [[nodiscard]] uint64_t indexEnd(uint32_t record) const noexcept;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Scid's marks in a comment ([%draw full,d6,red], [%draw arrow,e2,e4,green], [%mark e4 green], [%arrow c3 d5 blue],
// a letter or a circle on a square) written as [%csl] and [%cal]: a square or an arrow in the nearest of their four
// colours (red when none is given). The rest of the comment is left as it is.
[[nodiscard]] std::string scidMarksAsCommands(std::string_view comment);

// Reads `file`'s games as importGames() reads a PGN file's: a batch at a time (of options.piece_bytes / 1024 games
// at most), in the database's order, from the calling thread; `progress` counts the index file's bytes. `cancel`
// stops it between batches. `left_out`, when given, receives what the games left out. The error of a database that
// cannot be opened is the report's.
ImportReport importScid(const std::filesystem::path& file, const ImportOptions& options, ImportProgress& progress,
                        const std::atomic<bool>& cancel, const std::function<void(std::vector<ImportedGame>&&)>& sink,
                        ScidReport* left_out = nullptr);

}  // namespace fcg::study
