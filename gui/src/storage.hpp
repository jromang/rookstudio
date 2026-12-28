#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "appearance.hpp"
#include "layout.hpp"
#include "model.hpp"
#include "update_check.hpp"
#include "window_place.hpp"

namespace fcg {

// Where the GUI keeps its files: engines.json, books.json, setup.json, profiles.json, layout.ini, layouts.json,
// settings.json and the tournaments (runs/ unless settings.json names another folder). Defaults to SDL_GetPrefPath(),
// or the folder data beside the program in the portable mode (portable.hpp: the paths of the program's folder are then
// kept relative to it in these files); --profile <dir> overrides it.
class Storage {
   public:
    explicit Storage(std::filesystem::path root);

    [[nodiscard]] const std::filesystem::path& root() const noexcept { return root_; }
    [[nodiscard]] std::filesystem::path runsDir() const { return runs_dir_.empty() ? defaultRunsDir() : runs_dir_; }
    [[nodiscard]] std::filesystem::path defaultRunsDir() const { return root_ / "runs"; }
    // Another folder for new tournaments and the lists, empty for the default; kept in settings.json.
    void setRunsDir(const std::filesystem::path& dir);
    // The window drawn by SDL's software renderer rather than with OpenGL, from the next launch (settings.json).
    [[nodiscard]] bool softwareRendering() const noexcept { return software_rendering_; }
    void setSoftwareRendering(bool on);
    // Window layout. Named layout.ini since the windows got language independent ids;
    // the imgui.ini of earlier versions is removed at startup.
    [[nodiscard]] std::filesystem::path iniFile() const { return root_ / "layout.ini"; }

    [[nodiscard]] std::vector<EngineEntry> loadEngines() const;
    void saveEngines(const std::vector<EngineEntry>& engines) const;

    // PGN files whose games count in the ratings too (settings.json).
    [[nodiscard]] std::vector<std::filesystem::path> ratingPgns() const;
    void setRatingPgns(const std::vector<std::filesystem::path>& files) const;
    // The players of those files the user said are no library engine (settings.json).
    [[nodiscard]] std::vector<std::string> separatePlayers() const;
    void setSeparatePlayers(const std::vector<std::string>& players) const;

    // The folder engines were last imported from, which Refresh looks in again for new ones (settings.json); empty
    // when none.
    [[nodiscard]] std::filesystem::path engineFolder() const;
    void setEngineFolder(const std::filesystem::path& folder) const;

    // The lichess API token, in settings.json: never in a tournament's files or in the log.
    [[nodiscard]] std::string lichessToken() const;
    void setLichessToken(const std::string& token) const;

    // The tester's name and site written in the exports for a rating list, in settings.json.
    [[nodiscard]] std::pair<std::string, std::string> submissionTester() const;
    void setSubmissionTester(const std::string& name, const std::string& site) const;

    // The main window as it was left (settings.json); nullopt when none was kept.
    [[nodiscard]] std::optional<WindowPlace> windowPlace() const;
    void setWindowPlace(const WindowPlace& place) const;

    // What the tournaments may use of the machine (settings.json, see MachineBudget).
    [[nodiscard]] MachineBudget machineBudget() const;
    void setMachineBudget(const MachineBudget& budget) const;

    // The check for a new version (settings.json): whether it is wanted, when it was last made and what it found.
    [[nodiscard]] update::Settings updateSettings() const;
    void setUpdateSettings(const update::Settings& updates) const;

    // The guide panel's width in font sizes (0: the default) and the home page's Getting started card hidden
    // (settings.json).
    struct GuideSettings {
        float width_em              = 0;
        bool getting_started_hidden = false;
    };
    [[nodiscard]] GuideSettings guideSettings() const;
    void setGuideSettings(const GuideSettings& guide) const;

    // The space shown last, "engines" or "chess" (settings.json), as a profile of before the views kept it; empty
    // otherwise. Read once, as two views.
    [[nodiscard]] std::string space() const;
    // The views (views.hpp, settings.json "views") and the one shown last ("view"); null when the profile has none
    // (the first start's choice makes them).
    [[nodiscard]] nlohmann::json viewsJson() const;
    [[nodiscard]] int shownView() const;
    void setViews(const nlohmann::json& views, int shown) const;
    // The rail folded away (#251), for every view (settings.json "rail_folded"): unfolded when the profile does not
    // say.
    [[nodiscard]] bool railFolded() const;
    void setRailFolded(bool folded) const;
    // The pages a view made before them was offered once (settings.json "pages_offered"): "training" (#80), whatever
    // the answer.
    [[nodiscard]] std::vector<std::string> pagesOffered() const;
    void setPagesOffered(const std::vector<std::string>& pages) const;

    // The names the user plays under, as their databases write them (settings.json "player_names"): their games are
    // those where one of them plays (#81).
    [[nodiscard]] std::vector<std::string> playerNames() const;
    void setPlayerNames(const std::vector<std::string>& names) const;
    // Their chess.com accounts (#235), as chess.com's API takes a name.
    [[nodiscard]] std::vector<std::string> chesscomNames() const;
    void setChesscomNames(const std::vector<std::string>& names) const;
    // The one of them whose ratings the Home page shows, chess.com asked for them from there (#237); empty until the
    // user's first click.
    [[nodiscard]] std::string chesscomRatings() const;
    void setChesscomRatings(const std::string& name) const;

    // The FIDE players' photos (#225): "ask" (on request, the default), "always" or "never"; and the federation the
    // FIDE list's chip shows, when the user chose one ("FRA"; empty: none chosen).
    [[nodiscard]] std::string fidePhotos() const;
    void setFidePhotos(const std::string& photos) const;
    [[nodiscard]] std::string fideFederation() const;
    void setFideFederation(const std::string& federation) const;
    // How the boards look and sound (settings.json): colours, pieces, move sounds.
    [[nodiscard]] appearance::Settings appearance() const;
    void setAppearance(const appearance::Settings& settings) const;
    // The engines' logos, copies of the pictures chosen on their cards (EngineEntry::logo is a file name in it).
    [[nodiscard]] std::filesystem::path logosDir() const { return root_ / "logos"; }

    [[nodiscard]] std::vector<BookEntry> loadBooks() const;
    void saveBooks(const std::vector<BookEntry>& books) const;

    [[nodiscard]] MatchSetup loadSetup() const;
    void saveSetup(const MatchSetup& setup) const;

    // The user's profiles of the setup's sections (profiles.json, see ProfileStore::toJson); an empty object when
    // there are none.
    [[nodiscard]] nlohmann::json loadProfiles() const;
    void saveProfiles(const nlohmann::json& profiles) const;

    // The user's own layouts of the tournament workspace (layouts.json).
    [[nodiscard]] std::vector<layout::Layout> loadLayouts() const;
    void saveLayouts(const std::vector<layout::Layout>& layouts) const;

    // Tournaments waiting to be started one after the other (queue.json).
    [[nodiscard]] std::vector<QueuedTournament> loadQueue() const;
    void saveQueue(const std::vector<QueuedTournament>& queue) const;

    // The tournaments playing now (running.json, see RunningMarker), in the order they started. A running.json of
    // earlier versions names one.
    [[nodiscard]] std::vector<RunningMarker> runningMarkers() const;
    // The marker of `dir`, nullopt when there is none.
    [[nodiscard]] std::optional<RunningMarker> runningMarker(const std::string& dir) const;
    // Adds the marker, or replaces the one of its tournament.
    void setRunningMarker(const RunningMarker& marker) const;
    // Removes the marker of the tournament in `dir`, if any.
    void clearRunningMarker(const std::string& dir) const;

   private:
    // settings.json, an empty object when it is missing, unreadable or not an object.
    [[nodiscard]] nlohmann::json settings() const;

    std::filesystem::path root_;
    std::filesystem::path runs_dir_;
    bool software_rendering_ = false;
};

// Reads a JSON file into T, nullopt when it is missing or unreadable.
template <typename T>
std::optional<T> readJson(const std::filesystem::path& file);
// A setup the program saved in the profile (a template), as readJson() reads it, then upgradeSavedSetup(); a setup
// file given to --run is read by readJson(), as it is.
std::optional<MatchSetup> readSavedSetup(const std::filesystem::path& file);

// Writes through a temporary file synced to the disk, so a crash or a power cut never leaves half a file behind
// (see tour::replaceFile: the file keeps its permissions). False on failure, with the reason in `error`. With
// `backup`, the previous content is kept as <file>.bak. With `owner_only`, the file is readable by its owner only
// (POSIX) before anything is written to it.
bool writeJson(const std::filesystem::path& file, const nlohmann::json& value, std::string* error = nullptr,
               bool backup = false, bool owner_only = false);

// JSON lines (#117): `line` appended to `file` as one line, made if need be, and synced to the disk (#230); false when
// it could not be written, said on the Console with the reason, as a profile file that cannot be saved is. A last line
// cut short (a crash while it was written) is ended first: the new line is not lost glued to it (#136).
bool appendJsonLine(const std::filesystem::path& file, const nlohmann::json& line);
// Each line of `file` that is a JSON object, in order; the others (a line cut short by a crash) passed over, their
// number returned (empty lines not counted). Nothing when the file is missing.
std::size_t forEachJsonLine(const std::filesystem::path& file, const std::function<void(const nlohmann::json&)>& line);

}  // namespace fcg
