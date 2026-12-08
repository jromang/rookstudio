#pragma once

// A game annotated with the earlier games of its line (#188, mockup M24, board "References", point 12): the user's
// choices, kept with the Board's settings; the words written, in the interface's language; Lichess's masters as a
// source asked position by position; the edit the many-games sheet gives startListEdit(). Without ImGui. The walk
// itself is the commentary's (earlier_games.hpp); the sheets are view_board_earlier.cpp.

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include <commentary/earlier_games.hpp>
#include <study/imported_game.hpp>

#include "earlier_settings.hpp"
#include "lichess_http.hpp"

namespace fcg {

// The walk's options for a game: its date, its players' mean rating and names, the settings' theory and length.
[[nodiscard]] commentary::EarlierOptions earlierOptions(const EarlierSettings& settings, const ReplayGame& game);

// The first comment: "Earlier games of My databases: 1,860 games up to 10…Kb8; the game leaves theory at 11.Bh3.",
// in the interface's language and piece letters; empty when no earlier game reached the game's first position.
[[nodiscard]] std::string earlierHead(const commentary::EarlierFindings& findings, const ReplayGame& game,
                                      bool chess960, const std::string& sources);
// The words written, the first comment given.
[[nodiscard]] commentary::EarlierWords earlierWords(std::string head, std::vector<std::string> bases);
// The sheet's button: "Write 4 references and N", "Write 3 comments and N", "Write the first comment".
[[nodiscard]] std::string earlierButton(const commentary::EarlierWritten& written, int mode);

// Lichess's masters (#188), asked with the account's token: one request a position, its games of the years before
// the game's (the explorer's "until"), the fifteen strongest listed; one more request for a reference's moves (its
// PGN). What it said when it stopped answering is kept, for the sheet.
struct MastersAsking {
    std::string token;
    int year                        = 0;        // the game's; 0: every year
    const std::atomic<bool>* cancel = nullptr;  // the walk's: its requests stop with it
    std::mutex mutex;
    lichess::Failure failure;  // the last request that failed (its status and kind)
};
[[nodiscard]] commentary::OuterSource mastersSource(std::shared_ptr<MastersAsking> asking);

// The many-games path (#188, point 12): one game of a database annotated in place, as startListEdit() asks. Its own
// record in `bases` is `self` (the database annotated, when it is one of the sources). False when nothing was
// written, the game left as it was.
struct EarlierBatch {
    std::vector<commentary::ReferenceBase> bases;
    std::optional<std::size_t> self;  // the database annotated, among `bases`
    EarlierSettings settings;
    std::string sources;  // their name in the first comment
};
bool annotateWithEarlier(const EarlierBatch& batch, study::GameId id, study::ImportedGame& game);

}  // namespace fcg
