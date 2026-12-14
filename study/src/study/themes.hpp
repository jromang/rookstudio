#pragma once

// Games classified by themes (#162, mockup M32, Main): eighteen themes found in a game from its moves alone, without
// an engine (its positions, its material, the castlings, the kings and the pawns), each by a rule said in one sentence
// at the cursor and in the guide; found in the background on the cores the machine leaves, kept beside the database
// (theme_data.hpp), found again when the rules change. Read by the list's Themes tab, its column and the search's
// criterion, and by a player's dossier (their score by theme against the database's, #174).
//
// The rules reuse what the searches and the commentary already tell: the character of the pawns and bishops
// (search.hpp, #168), the kings on opposite wings (#169), the sacrifices of the Striking column (striking.hpp, #170),
// the pawn formations the commentary names (commentary/formation.cpp), written again here on the databases' fast
// board (scan_board.hpp).

#include <array>
#include <atomic>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "opening_names.hpp"
#include "scan_board.hpp"
#include "store.hpp"
#include "theme_data.hpp"

namespace fcg::study {

// The themes, in the Themes tab's order (their bit in a game's themes is their number).
enum class Theme : uint8_t {
    KingAttack,           // the attack
    OppositeCastling,     //
    WinningSacrifice,     // material given
    Gambit,               //
    IsolatedQueenPawn,    // the pawns
    Carlsbad,             //
    Maroczy,              //
    Hedgehog,             //
    MinorityAttack,       //
    BishopPair,           // the pieces
    OppositeBishops,      //
    Fianchetto,           //
    OpenCentre,           // the centre
    ClosedCentre,         //
    QueenlessMiddlegame,  // without the queens
    RookEndgame,          // the endgames
    MinorPieceEndgame,    //
    PawnEndgame,          //
};
inline constexpr std::size_t THEME_COUNT = 18;

enum class ThemeGroup : uint8_t { Attack, Material, Pawns, Pieces, Centre, Queenless, Endgames };
inline constexpr std::size_t THEME_GROUP_COUNT = 7;

// The rules' version: a rule changed, the themes kept under another version are found again in the background.
inline constexpr uint32_t THEME_RULES = 1;

[[nodiscard]] ThemeGroup themeGroup(Theme theme) noexcept;
// A side has it (the side that attacks, gives, has the pawn or the pair); else the game has it.
[[nodiscard]] bool themeSided(Theme theme) noexcept;
// Its word in a link or a kept search, never translated: "king-attack".
[[nodiscard]] std::string_view themeKey(Theme theme) noexcept;
[[nodiscard]] std::optional<Theme> themeOfKey(std::string_view key) noexcept;
[[nodiscard]] constexpr uint32_t themeBit(Theme theme) noexcept { return uint32_t{1} << static_cast<int>(theme); }

// The numbers the rules use, in plies (a game's position after so many half-moves; move N starts at ply 2N - 2): the
// sentences that say the rules (the window's) say them.
namespace theme_rule {
// The attack on the king: three pieces of a side or more, its queen among them, attack the squares around the other
// king (where it stands and those next to it), for 6 plies in a row, between moves 9 and 40.
inline constexpr uint32_t ATTACK_FROM = 16, ATTACK_TO = 80, ATTACK_PLIES = 6;
inline constexpr int ATTACK_PIECES = 3;
// A winning sacrifice: a capture or a check by a side not behind by more than a pawn, after which it stays two pawns
// or more behind (a knight or a bishop counts three, a rook five, a queen nine) after the opponent's reply and after
// the next one (as the Striking column finds them), with a check of its own then or in its next two moves, by the side
// that won the game within twenty moves.
inline constexpr int SACRIFICE_GIVEN             = 2;
inline constexpr uint32_t SACRIFICE_CHECK_WITHIN = 2, SACRIFICE_WON_WITHIN = 40;
// A gambit: a pawn pushed in one of a side's first ten moves and taken at once, the side then a pawn behind, and still
// behind five moves later.
inline constexpr uint32_t GAMBIT_BEFORE = 20, GAMBIT_PLIES = 10;
// The isolated d-pawn (the commentary's isolani): a pawn on d4 (d5 for Black) without a c- or e-pawn of its side, the
// other side without a d-pawn and with a c- or e-pawn, kept 16 plies in a row between moves 12 and 30.
inline constexpr uint32_t IQP_FROM = 22, IQP_TO = 60, IQP_PLIES = 16;
// The formations (Carlsbad, Maroczy, hedgehog), the fianchetto and opposite-coloured bishops: 10 plies in a row.
inline constexpr uint32_t SHAPE_PLIES = 10;
// The bishop pair: a side's two bishops against an opponent without both, 20 plies in a row from move 11.
inline constexpr uint32_t PAIR_FROM = 20, PAIR_PLIES = 20;
// The centre open (no pawn on the d- and e-files) or closed (each of White's d- and e-pawns blocked by a black pawn),
// 16 plies in a row between moves 9 and 40.
inline constexpr uint32_t CENTRE_FROM = 16, CENTRE_TO = 80, CENTRE_PLIES = 16;
// A middlegame without queens: no queen on the board, each side keeping 13 or more in pieces (two rooks and a minor
// piece), the material even within a pawn, 10 plies in a row starting before move 26.
inline constexpr uint32_t QUEENLESS_BY = 50, QUEENLESS_PLIES = 10;
inline constexpr int QUEENLESS_PIECES = 13;
// An endgame reached: 4 plies in a row, or the game's last position.
inline constexpr uint32_t ENDGAME_PLIES = 4;
}  // namespace theme_rule

// A game's themes: each side's, a theme of the game in both.
struct GameThemes {
    uint32_t white = 0;
    uint32_t black = 0;
    [[nodiscard]] uint32_t any() const noexcept { return white | black; }
    [[nodiscard]] bool has(Theme t) const noexcept { return (any() & themeBit(t)) != 0; }
    [[nodiscard]] uint64_t kept() const noexcept { return keptThemes(white, black); }
    bool operator==(const GameThemes&) const = default;
};
[[nodiscard]] inline GameThemes themesOfKept(uint64_t kept) noexcept { return {whiteThemes(kept), blackThemes(kept)}; }

// A game's themes from its start, its moves' codes (Cursor's) and its result ('1', '0', '=', '*').
[[nodiscard]] GameThemes classifyGame(ScanBoard start, std::span<const uint8_t> codes, uint32_t plies, char result);
// A database's game: none for a variant's game, or one whose start position cannot be set. Never throws.
[[nodiscard]] GameThemes classifyGame(const Snapshot& snapshot, GameId id);

// The games whose themes are still to find: those (not deleted) never looked at, those replaced since they were, all
// of them when the kept themes are of other rules.
[[nodiscard]] std::vector<GameId> themesToFind(const Snapshot& snapshot, const FoundThemes& kept);
// The themes a database keeps, those that still hold: of these rules, the games replaced since left out; the others
// read as not looked at (no THEMES_FOUND). One entry a game of the snapshot.
[[nodiscard]] std::vector<uint64_t> validThemes(const Snapshot& snapshot, const FoundThemes& kept);

// Finds the themes of a snapshot's games that need it (themesToFind()), on threads of their own in the background,
// what it found readable as it goes; paused, resumed or cancelled. When it ends (done, or cancelled after it found
// some), `keep` receives the themes as the database keeps them, on its last thread: the window commits them there.
class ThemeFinder {
   public:
    using Keep = std::function<void(FoundThemes)>;
    ThemeFinder(std::shared_ptr<const Snapshot> snapshot, int threads = 0, Keep keep = {});
    ~ThemeFinder();  // cancelled, its threads joined
    ThemeFinder(const ThemeFinder&)            = delete;
    ThemeFinder& operator=(const ThemeFinder&) = delete;

    void cancel() noexcept { cancel_ = true; }
    void setPaused(bool paused) noexcept { paused_ = paused; }
    [[nodiscard]] bool paused() const noexcept { return paused_; }
    [[nodiscard]] bool cancelled() const noexcept { return cancel_; }
    // Its threads ended, and `keep` with them.
    [[nodiscard]] bool done() const noexcept { return ended_; }
    [[nodiscard]] uint64_t total() const noexcept;  // 0 until the games to look at are listed
    [[nodiscard]] uint64_t looked() const noexcept { return looked_; }
    // The time it worked, its pauses left out.
    [[nodiscard]] double seconds() const noexcept;
    // Each game's themes so far, as kept (theme_data.hpp): one still to find without THEMES_FOUND.
    [[nodiscard]] std::vector<uint64_t> words() const;
    // What `keep` received or would have: the themes found, of these rules.
    [[nodiscard]] FoundThemes result() const;
    // What a thread threw, or `keep` (the commit): none when nothing did.
    [[nodiscard]] std::exception_ptr error() const;
    [[nodiscard]] const std::shared_ptr<const Snapshot>& snapshot() const noexcept { return snapshot_; }

   private:
    void prepare(int threads);
    void work();
    void finish();

    std::shared_ptr<const Snapshot> snapshot_;
    Keep keep_;
    std::vector<GameId> todo_;
    std::unique_ptr<std::atomic<uint64_t>[]> words_;
    std::size_t size_ = 0;
    std::atomic<bool> cancel_{false};
    std::atomic<bool> paused_{false};
    std::atomic<bool> ended_{false};
    std::atomic<uint64_t> next_{0};
    std::atomic<uint64_t> looked_{0};
    std::atomic<int64_t> worked_us_{0};
    std::atomic<std::size_t> running_{0};
    std::atomic<std::size_t> workers_{1};
    std::atomic<bool> prepared_{false};  // words_ and todo_ made: read by the window from then on
    mutable std::mutex mutex_;
    std::exception_ptr error_;
    std::thread first_;                 // lists the games, starts the others, then works with them
    std::vector<std::thread> threads_;  // the others, the first's own
};

// How a side did: its wins, draws and losses.
struct ThemeScore {
    uint64_t wins = 0, draws = 0, losses = 0;
    void add(char result, int side) noexcept;  // a game's result ('1', '0', '='; others pass) for `side`
    void add(const ThemeScore& other) noexcept;
    [[nodiscard]] uint64_t games() const noexcept { return wins + draws + losses; }
    // Its points over its games, 0 to 1; 0 without a game.
    [[nodiscard]] double score() const noexcept;
};

// A theme across a database: its games, and how the side that had it did (a theme of the game: White).
struct ThemeTally {
    uint64_t games = 0;
    ThemeScore side;      // the side that had it, a game where both had it counting for each
    ThemeScore as_white;  // the side that had it, when White
    ThemeScore as_black;  // when Black
};
struct ThemeStats {
    uint64_t games  = 0;  // the database's games, the deleted ones left out
    uint64_t looked = 0;  // of them, those looked at
    ThemeScore white;     // White's in the games looked at
    std::array<ThemeTally, THEME_COUNT> themes{};
};
// The tallies of a snapshot's games, from their themes as kept (words(), validThemes()); empty when cancelled.
[[nodiscard]] ThemeStats themeStats(const Snapshot& snapshot, std::span<const uint64_t> words,
                                    const std::atomic<bool>* cancel = nullptr);
// The games (not deleted) that have a theme; with `outcome` 1 those the side that had it won, 2 lost (a theme of the
// game: White).
[[nodiscard]] std::vector<GameId> gamesWithTheme(const Snapshot& snapshot, std::span<const uint64_t> words, Theme theme,
                                                 int outcome = 0);
// The games (not deleted) of one of the user's themes, and how White did in them.
[[nodiscard]] std::vector<GameId> ownThemeGames(const Snapshot& snapshot, const OwnTheme& theme);
[[nodiscard]] ThemeScore whiteScore(const Snapshot& snapshot, std::span<const GameId> games);
// A game's first three themes, found ones then the user's: for the list's column.
[[nodiscard]] std::vector<Theme> firstThemes(uint64_t kept, std::size_t at_most = 3);

// A player's score by theme against the database's (#174, the dossier's "by theme" card): their games given with the
// side they played. For each theme, the player's games where they had it (a theme of the game: where it was), their
// score there, and the database's in the same colours (each of their games weighed by what the side that had it, or
// that colour, scored in the database).
struct PlayerTheme {
    Theme theme    = Theme::KingAttack;
    uint64_t games = 0;
    ThemeScore player;
    double database = 0;  // 0 to 1
};
[[nodiscard]] std::vector<PlayerTheme> playerThemes(const Snapshot& snapshot, std::span<const uint64_t> words,
                                                    std::span<const std::pair<GameId, int>> games);

// ECO codes and opening names filled in (#162, mockup M32, Main: Maintenance): the games without an ECO code or an
// opening name, each named by its positions with Lichess's table (opening_names.hpp): the last named position of its
// first 40 plies, a transposition named too. Left aside: a game of fewer than four moves, a game from a set-up
// position (Chess960 and the variants among them), one no position of which has a name.
struct EcoPlan {
    struct Fill {
        GameId id        = 0;
        uint32_t opening = 0;      // in the table
        bool eco         = false;  // its ECO is to write
        bool name        = false;  // its opening name
    };
    uint64_t missing = 0;  // the games without an ECO or a name
    std::vector<Fill> found;
    uint64_t short_games = 0, set_up = 0, unnamed = 0;  // left aside
};
inline constexpr uint32_t ECO_MIN_PLIES = 7;  // four moves: White's fourth played
[[nodiscard]] EcoPlan planEco(const Snapshot& snapshot, const OpeningNames& names, JobProgress& progress,
                              const std::atomic<bool>& cancel);
// The opening a game reaches, by its positions: its index in the table; none when no position of its first 40 plies
// has a name.
[[nodiscard]] std::optional<std::size_t> openingByPositions(const Snapshot& snapshot, GameId id,
                                                            const OpeningNames& names);

}  // namespace fcg::study
