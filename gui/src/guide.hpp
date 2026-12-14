#pragma once

// The user guide (docs/guide.md) and its translations (docs/guide.<code>.md), embedded in the program: their sections,
// the anchors GitHub gives their headings, which translated section is up to date, and the topics the program opens.
// docs/design/help.md describes the rules; tools/guide_sync.py checks them on the files with the same slug and hash.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace fcg::guide {

// The ids of the English sections the program opens (F1, the `?` beside a title, the messages). A test checks each
// is a section of docs/guide.md.
namespace topics {
inline constexpr const char* Intro              = "rookstudio-user-guide";
inline constexpr const char* QuickStart         = "quick-start";
inline constexpr const char* Window             = "the-window";
inline constexpr const char* Pages              = "the-pages";  // and the rail, folded away (#251)
inline constexpr const char* Help               = "help-in-the-program";
inline constexpr const char* Palette            = "the-command-palette";
inline constexpr const char* Language           = "language-theme-and-size";
inline constexpr const char* BoardButtons       = "boards-and-their-buttons";
inline constexpr const char* Version            = "version-and-new-versions";
inline constexpr const char* Report             = "reporting-a-problem";
inline constexpr const char* Drawing            = "drawing-the-window";
inline constexpr const char* Appearance         = "appearance";
inline constexpr const char* Board3d            = "the-3d-board";
// Batch 3 of #232 (mockup M20): the board and its display.
inline constexpr const char* BoardDisplay       = "the-boards-display-and-input";
inline constexpr const char* Sounds             = "sounds-in-your-games";
inline constexpr const char* MovesAloud         = "the-moves-said-aloud";  // #250, mockup M29
inline constexpr const char* BoardLayout        = "the-board-pages-layout";
inline constexpr const char* Overlays           = "overlays-what-attacks-and-defends";
inline constexpr const char* FreeBoard          = "a-free-board-chess960-mirror-and-colours";
inline constexpr const char* Replay             = "replaying-a-game-by-itself";
inline constexpr const char* YourKeys           = "your-keys-and-settings-back-to-their-defaults";
// Batch 4 of #232 (mockup M21): the search.
inline constexpr const char* Character          = "the-character-of-the-pawns-and-bishops";
inline constexpr const char* AlikeGames         = "games-like-the-one-on-the-board";
inline constexpr const char* Sacrifices         = "sacrifices-and-combinations";
inline constexpr const char* FilterTree         = "the-tree-of-a-filter-by-year-and-rating";
inline constexpr const char* Shortcuts          = "keyboard-shortcuts";
inline constexpr const char* Home               = "the-home-page";  // a view's Home page
inline constexpr const char* TournamentsPage    = "the-tournaments-page";
inline constexpr const char* StudyingGames      = "studying-your-games";
inline constexpr const char* Views              = "views";
inline constexpr const char* FirstStart         = "the-first-start";
inline constexpr const char* Engines            = "engines";
inline constexpr const char* EngineChecks       = "adding-and-checking-engines";
inline constexpr const char* Library            = "a-large-library";
inline constexpr const char* StartingEngines    = "starting-engines";
inline constexpr const char* Rebuilt            = "rebuilt-programs";
inline constexpr const char* Import             = "importing-engines-and-ratings";
inline constexpr const char* PopularEngines     = "popular-engines";
inline constexpr const char* WinBoard           = "winboard-engines";
inline constexpr const char* LichessBot         = "a-lichess-bot";
inline constexpr const char* LichessEngine      = "your-engine-on-lichessorg";
inline constexpr const char* EngineVersions     = "an-engines-versions";
inline constexpr const char* Books              = "books";
inline constexpr const char* BookChecks         = "checking-a-book";
inline constexpr const char* CreatingBooks      = "creating-books";
inline constexpr const char* Board              = "board";
inline constexpr const char* BoardOpen          = "opening-pasting-and-setting-up-a-position";
inline constexpr const char* Analysis           = "the-analysis";
inline constexpr const char* GameAnalysis       = "analysing-a-whole-game";
inline constexpr const char* BoardPlayers       = "the-players";
inline constexpr const char* GameGraph          = "the-game-graph";
inline constexpr const char* ThisMove           = "this-move";
inline constexpr const char* Variations         = "variations";
inline constexpr const char* BoardMoves         = "the-moves-the-table-and-the-review";
inline constexpr const char* BoardTablebases    = "tablebases-on-the-board-page";
inline constexpr const char* BoardPlay          = "playing-a-game-from-a-position";
inline constexpr const char* StudyBoard         = "the-study-board";
inline constexpr const char* ElectronicBoards   = "electronic-boards";
inline constexpr const char* SideBySide         = "several-engines-side-by-side";
inline constexpr const char* PracticalMoves     = "practical-moves";
inline constexpr const char* KeepNextEvery      = "an-engine-kept-on-a-position-the-next-move-every-move";
inline constexpr const char* Sharpness          = "how-sharp-a-position-is";
inline constexpr const char* GameDifficulty     = "how-hard-the-game-was-to-play";
inline constexpr const char* Annotation         = "what-the-annotation-writes";
inline constexpr const char* FastGames          = "fast-games-from-a-position";
inline constexpr const char* Problems           = "mates-and-problems";
inline constexpr const char* GameQueue          = "a-queue-of-games";
inline constexpr const char* Notation           = "notation";
inline constexpr const char* Marks              = "arrows-and-squares";
inline constexpr const char* Headers            = "headers";
inline constexpr const char* SavingGame         = "saving-a-game";
inline constexpr const char* RecentGames        = "recent-games-and-the-list";
inline constexpr const char* TreeTab            = "the-tree-tab";
inline constexpr const char* ReferenceGames     = "reference-games";
inline constexpr const char* EndgamesTab        = "the-endgames-tab";
inline constexpr const char* GameReview         = "the-review-of-a-game";
inline constexpr const char* ExplainedMoves     = "every-move-explained";
inline constexpr const char* GuidedVisit        = "the-guided-visit-and-why-not";
inline constexpr const char* Databases          = "databases";
inline constexpr const char* ImportingGames     = "importing-games";
inline constexpr const char* GameList           = "the-game-list";
inline constexpr const char* Searching          = "searching";
inline constexpr const char* Patterns           = "patterns";
inline constexpr const char* PatternLanguage    = "the-pattern-language";
inline constexpr const char* Manoeuvres         = "manoeuvres";
inline constexpr const char* PawnStructures     = "pawn-structures";
inline constexpr const char* ReadWithoutCopy    = "tournaments-and-pgn-files";
inline constexpr const char* OpeningsPage       = "the-openings-page";
inline constexpr const char* TheoryStudies      = "theory-studies";
inline constexpr const char* Training           = "training-a-repertoire";
// Batch 6 (mockup M23): the openings.
inline constexpr const char* OpeningsCatalogue  = "the-openings-catalogue";
inline constexpr const char* OpeningCharacter   = "an-openings-character";
inline constexpr const char* NewRepertoire      = "a-new-repertoire";
inline constexpr const char* RepertoireTree     = "the-repertoires-tree-and-important-moves";
inline constexpr const char* ToRepertoire       = "a-game-into-the-repertoire";
inline constexpr const char* InYourLines        = "in-your-lines-and-followed-positions";
inline constexpr const char* Novelties          = "novelties-along-a-line";
inline constexpr const char* BookEditing        = "editing-a-book-and-a-book-that-learns";
// Batch 7 (mockup M24): the notation, further.
inline constexpr const char* CommentLanguages   = "a-comment-in-several-languages";
inline constexpr const char* AnnotatorTools     = "the-annotators-tools";
inline constexpr const char* MergeCompare       = "merging-and-comparing-games";
inline constexpr const char* ScoreSheets        = "a-score-sheet-typed-and-an-events-games";
inline constexpr const char* VideoBesideGame    = "a-video-beside-the-game";
inline constexpr const char* LessonRecorded     = "a-lesson-recorded-on-the-board";
inline constexpr const char* CommentPicture     = "a-picture-in-a-comment";
inline constexpr const char* EarlierGames       = "a-game-annotated-with-earlier-games";
inline constexpr const char* TrainingPage       = "the-training-page";
inline constexpr const char* DayReview          = "the-days-review";
inline constexpr const char* Puzzles            = "puzzles";
inline constexpr const char* PuzzlesOnline      = "lichess-puzzles-online";
inline constexpr const char* YourPuzzles        = "your-puzzles";
inline constexpr const char* AnalysisProjects   = "analysis-projects";
inline constexpr const char* Races              = "races";
inline constexpr const char* Collections        = "collections-of-exercises";
inline constexpr const char* Woodpecker         = "woodpecker";
inline constexpr const char* Mistakes           = "your-mistakes-as-exercises";
inline constexpr const char* GuessMoves         = "guessing-the-moves";
inline constexpr const char* Endgames           = "endgames-against-the-tables";
inline constexpr const char* EndgameTables      = "tables-for-the-endgames";
inline constexpr const char* Mates              = "mates";
inline constexpr const char* Vision             = "board-vision";
// Batch 8 (mockup M27): the ladder of hints (#209).
inline constexpr const char* Hints              = "hints-one-step-at-a-time";
// Guessing a live game's next move (#210).
inline constexpr const char* LiveGuess          = "guessing-a-live-games-next-move";
// The courses (#130): annotated games asking "What would you play?", the endgame lessons; the author's questions
// written in the notation.
inline constexpr const char* Courses            = "courses";
inline constexpr const char* CourseQuestions    = "a-question-of-yours-in-the-notation";
// A position played out against the engine with a goal, each move graded (#208).
inline constexpr const char* PlayingPosition    = "playing-a-position";
// Calculation (#211): candidate moves, then whole lines typed without moving the pieces, checked by the engine.
inline constexpr const char* Calculation        = "calculation";
// Exercises drawn from a database's games (#212): the panel under the list, the search in the background, the
// collection it fills.
inline constexpr const char* DatabaseExercises  = "exercises-from-a-database";
// The achievements (#213): eleven milestones of the training, three levels each, counted from its records; Home's line
// and the Today card.
inline constexpr const char* Achievements       = "achievements";
inline constexpr const char* YourNames          = "your-names";
inline constexpr const char* PlayPage           = "the-play-page";
inline constexpr const char* PlayEngine         = "against-an-engine";
inline constexpr const char* EngineGame         = "the-game-against-an-engine";
inline constexpr const char* AfterGame          = "after-the-game";
// The Play page's time controls (#218): the chips, "Other…" (periods, a delay, a fixed time a move), the line under
// the board.
inline constexpr const char* TimeControls       = "time-controls";
// The human-like opponent (#129; Maia-3 since #252): the way of playing, its rating and its opponent's, its thinking
// time, its models and their download, Maia 1's networks, where it serves (the endgames' defender, the Board's "played
// at" column, practical chances, a tournament of your own).
inline constexpr const char* HumanLike = "a-human-like-opponent";
// An engine that plays for practical chances (#129): the rule (the moves that keep the evaluation, the user's replies
// that lose, weighed by Maia-3 when it is there; no repetition, no dead draw, no material given back while it is
// not worse), its time, where it serves (the Play page, "Play this position", the endgames' opponent).
inline constexpr const char* PracticalChances   = "practical-chances";
// An engine that leaves the user tactics to find (#216): when it leaves one (a contested game, moves 10 to 40, the
// frequency), what a chance is (a sound-looking move, a single winning move), the three kinds, its time; the end's
// list, the missed ones in the day's review, the saved game's variations and tags.
inline constexpr const char* TacticsLeft = "tactics-left-to-find";
// The user's rating against engines (#217): what counts ("Count this game", the aids it locks, the pause hiding the
// board), the scale (Glicko-2, its start, the engines' and Maia's scales), "At your level", the history, the end of a
// counted game, Home's card.
inline constexpr const char* RatingAgainstEngines = "your-rating-against-engines";
// The opponent's remarks during a game (#220): the Play page's checkbox and what locks it, the four kinds, the rules
// (one every three moves, none under 30 s, never in a counted game nor on Lichess, after a tactic left), where they
// show, what they cost.
inline constexpr const char* EngineRemarks = "the-opponents-remarks";
// The variants (#215): the Play page's rules (Chess960 by its number, Lichess's seven against an engine that knows
// them, Fairy-Stockfish offered, the pawn games of "From", what a variant turns off and why); the Board's and the
// databases' part (a variant's game opened, its drops, its extras drawn, its end, its analysis by an engine that knows
// it, the Variant column and filter, what an older RookStudio shows of such a database).
inline constexpr const char* Variants = "chess-variants";
// A tournament of the user's own among engines (#219): the Play page's "A tournament" part (the field proposed, the
// forms, the time control, the rules, the count), the tournament in progress (its next game, what a round waits for,
// the standings and their tie-breaks, the crosstable, the rounds), the engines' games in the background, at your pace,
// giving it up, what is kept.
inline constexpr const char* TournamentOfYourOwn = "a-tournament-of-your-own";
inline constexpr const char* PlayLichess        = "on-lichess";
inline constexpr const char* LichessGame        = "a-game-on-lichess";
inline constexpr const char* PlayTournaments    = "arenas-and-swiss-tournaments";
inline constexpr const char* LichessPage        = "the-lichess-page";
inline constexpr const char* LichessLink        = "linking-your-account";
inline constexpr const char* LichessGames       = "a-players-games";
inline constexpr const char* LichessBroadcasts  = "official-broadcasts";
inline constexpr const char* LichessOnline      = "online-for-the-analysis";
inline constexpr const char* OfflineEvals       = "lichesss-evaluations-offline";
inline constexpr const char* LichessLinks       = "lichess-links";
inline constexpr const char* LichessStudies     = "your-lichess-studies";
inline constexpr const char* FairPlay           = "fair-play";
inline constexpr const char* FinishedGames      = "your-finished-games";
inline constexpr const char* FollowedPlayers    = "followed-players";
inline constexpr const char* LichessTv          = "lichess-tv";
inline constexpr const char* LichessTournaments = "lichess-tournaments";
inline constexpr const char* LichessCast        = "your-own-lichess-broadcast";
inline constexpr const char* Prep               = "preparing-a-game";
inline constexpr const char* OpeningSuite       = "books-from-the-named-openings";
inline constexpr const char* EvaluatedSuite     = "books-from-the-evaluated-positions";
inline constexpr const char* ToLichess          = "positions-and-games-to-lichess";
inline constexpr const char* BroadcastMore      = "more-of-a-broadcast";
inline constexpr const char* ExplorerMore       = "the-explorer-more";
inline constexpr const char* FideCards          = "fide-cards";
inline constexpr const char* CtgBooks           = "ctg-books";
inline constexpr const char* Twic               = "twic";
inline constexpr const char* LichessMonths      = "lichess-months";
inline constexpr const char* ChessCom           = "a-chesscom-player";
inline constexpr const char* ChessBaseImport    = "chessbase-databases";
inline constexpr const char* ScidImport         = "scid-databases";
inline constexpr const char* Lumbra             = "lumbras-gigabase";
inline constexpr const char* Maintenance        = "maintenance";
inline constexpr const char* DuplicateGames     = "duplicate-games";
inline constexpr const char* PlayersNames       = "players-names";
inline constexpr const char* Dossier            = "a-players-dossier";
inline constexpr const char* Crosstables        = "tournaments-and-crosstables";
// Batch 10 of #232 (mockup M32, Main, #162): the themes of the games. Added to allTopics() by the guide's commit.
inline constexpr const char* GameThemes         = "themes-of-the-games";
inline constexpr const char* YourThemes         = "your-own-themes";
inline constexpr const char* EcoFill            = "the-eco-and-the-opening-filled-in";
// Batch 10 (M32, Texts, #163): a database's texts, read and written. Added to allTopics() by the guide's commit.
inline constexpr const char* DatabaseTexts      = "a-databases-texts";
inline constexpr const char* WritingText        = "writing-a-text";
// Batch 10 (M32, Teams, #164): a team event's and a knockout's crosstables. Added to allTopics() by the guide's commit.
inline constexpr const char* TeamEvents         = "team-events";
inline constexpr const char* Knockouts          = "knockouts";
// Batch 10 (M32, Style, #174): a player's style in their dossier. Added to allTopics() by the guide's commit.
inline constexpr const char* DossierStyle       = "a-players-style";
// Batch 10 (M32, Quality, #175): the quality of the moves over many games, and "Plays like". Added to allTopics() by
// the guide's commit.
inline constexpr const char* MovesQuality       = "the-quality-of-the-moves";
inline constexpr const char* PlaysLike          = "plays-like";
// Batch 10 (M32, Players, #225): a FIDE card's photo and rating history, FIDE's list browsed, the places played. Added
// to allTopics() by the guide's commit.
inline constexpr const char* FidePhotoHistory   = "a-players-photo-and-fide-history";
inline constexpr const char* FideBrowse         = "fides-list-browsed";
inline constexpr const char* PlacesPlayed       = "the-places-played";
inline constexpr const char* OpeningReport      = "the-opening-report";
inline constexpr const char* Export             = "exporting-and-printing";
inline constexpr const char* Tiebreaks          = "tie-breaks-performance-and-rating-change";
inline constexpr const char* FideList           = "fides-rating-list";
inline constexpr const char* CheckCompact       = "checking-and-compacting";
inline constexpr const char* Assistant          = "the-assistant";
inline constexpr const char* AssistantModel     = "its-model";
inline constexpr const char* Questions          = "questions";
inline constexpr const char* AssistantComments  = "comments-by-the-assistant";
inline constexpr const char* Suites             = "test-suites";
inline constexpr const char* NewTournament      = "new-tournament";
inline constexpr const char* Summary            = "the-summary-and-its-checks";
inline constexpr const char* Profiles           = "profiles-and-templates";
inline constexpr const char* Format             = "format";
inline constexpr const char* Participants       = "participants-and-the-library";
inline constexpr const char* OwnBooks           = "participants-own-books";
inline constexpr const char* EngineSettings     = "engine-settings";
inline constexpr const char* TimeControl        = "time-control";
inline constexpr const char* Concurrency        = "concurrency";
inline constexpr const char* Openings           = "openings";
inline constexpr const char* Chess960           = "chess960";
inline constexpr const char* Adjudication       = "adjudication";
inline constexpr const char* PgnMisc            = "pgn-and-misc";
inline constexpr const char* Tips               = "tips-for-the-settings";
inline constexpr const char* Running            = "running-a-tournament";
inline constexpr const char* Overview           = "overview";
inline constexpr const char* Standings          = "standings";
inline constexpr const char* Teams              = "teams";
inline constexpr const char* Schedule           = "bracket-and-schedule";
inline constexpr const char* Live               = "live";
inline constexpr const char* BigScreen          = "big-screen";
inline constexpr const char* Games              = "games";
inline constexpr const char* OpeningsTab        = "the-openings-tab";
inline constexpr const char* Panels             = "panels-and-layouts";
inline constexpr const char* Processor          = "processor-use";
inline constexpr const char* PauseStop          = "pause-stop-and-resume";
inline constexpr const char* Several            = "several-tournaments-at-once";
inline constexpr const char* CannotStart        = "an-engine-that-cannot-start";
inline constexpr const char* Changing           = "changing-a-running-tournament";
inline constexpr const char* Queue              = "queue-and-relaunch";
inline constexpr const char* EndgameCheck       = "checking-the-endgames-against-the-tables";
inline constexpr const char* Ratings            = "ratings";
inline constexpr const char* RatingList         = "rating-list";
inline constexpr const char* EngineCard         = "engine-card";
inline constexpr const char* HeadToHead         = "head-to-head";
inline constexpr const char* Progress           = "progress";
inline constexpr const char* Broadcast          = "broadcast";
inline constexpr const char* LiveFiles          = "live-files";
inline constexpr const char* Tlcs               = "tlcs-server";
inline constexpr const char* WebPage            = "web-page";
inline constexpr const char* Lichess            = "lichess";
inline constexpr const char* Tunnel             = "putting-the-web-page-on-the-internet";
inline constexpr const char* Chat               = "where-the-viewers-talk";
inline constexpr const char* Headless           = "headless-mode";
inline constexpr const char* Machines           = "machines";
inline constexpr const char* RemoteEngines      = "engines-played-from-this-computer";
inline constexpr const char* Files              = "files";
inline constexpr const char* Portable           = "portable-mode";
inline constexpr const char* CommandLine        = "command-line";
inline constexpr const char* Troubleshooting    = "troubleshooting";
inline constexpr const char* TroubleStart       = "the-program-does-not-start";
inline constexpr const char* TroubleEngine      = "an-engine-does-not-start";
inline constexpr const char* TroubleGames       = "games-are-lost-or-look-wrong";
inline constexpr const char* TroubleBroadcast   = "broadcasting";
inline constexpr const char* Glossary           = "glossary";
}  // namespace topics

// Every topic above, for the test.
[[nodiscard]] const std::vector<const char*>& allTopics();

// The anchor GitHub gives a heading: lower case (ASCII, Latin-1, Latin Extended-A, Greek and Cyrillic letters),
// spaces become dashes, punctuation and symbols go away (ASCII ones but - and _, and the usual ones outside ASCII:
// « » ¿ — ’ “ ” …, the CJK and full-width ones); other letters, digits and characters stay.
[[nodiscard]] std::string slug(std::string_view heading);

// FNV-1a, 32 bits: the hash of an English section a translation was made from.
[[nodiscard]] uint32_t fnv1a(std::string_view text);
[[nodiscard]] std::string hex8(uint32_t value);

// A heading of a guide and the section it starts: its text up to the next heading, outside fenced code blocks.
struct Heading {
    int level = 0;
    std::string title;
    std::string anchor;  // in its own file, "-1", "-2"... added to a heading met again, as on GitHub
    std::string id;      // the English section's: the anchor in English, the stamp's in a translation ("" without)
    std::string stamp;   // a translation's: the hash of the English text it was made from
    std::size_t line  = 0;  // where its heading line starts in the text
    std::size_t body  = 0;  // where its text starts (after the heading line and the stamp)
    std::size_t end   = 0;  // where the next heading line starts, or the end of the text
};

// The headings of a guide, in order. `translation`: a `<!-- en: <id> <hash> -->` line right after a heading gives
// its id and stamp (English headings are their own id).
[[nodiscard]] std::vector<Heading> headings(std::string_view markdown, bool translation);

// The anchors of every heading of a Markdown text, in order.
[[nodiscard]] std::vector<std::string> anchors(std::string_view markdown);

// What an English section's hash is made from: its heading line and its text, each line without trailing spaces,
// without the blank lines at both ends, joined by "\n".
[[nodiscard]] std::string sectionText(std::string_view markdown, const Heading& heading);

// The inline code spans of a section's text, sorted, and its fenced code blocks, in order: what a translation keeps.
[[nodiscard]] std::vector<std::string> codeSpans(std::string_view text);
[[nodiscard]] std::vector<std::string> codeBlocks(std::string_view text);
// The targets of its links to a section: "[text](#target)".
[[nodiscard]] std::vector<std::string> sectionLinks(std::string_view text);

// An embedded guide.
struct Doc {
    std::string code;  // "en", "fr", "pt_BR"…
    std::string text;
    std::vector<Heading> headings;
    // The heading of an English id, or of an anchor of this file; -1 when none.
    [[nodiscard]] int byId(std::string_view id) const;
    [[nodiscard]] int byAnchor(std::string_view anchor) const;
};

// The guide of a language ("en" or "" for English), read and parsed at its first use; nullptr when the program has
// none in that language.
[[nodiscard]] const Doc* doc(std::string_view code);
// The codes of the embedded translations.
[[nodiscard]] std::vector<std::string> translations();
// The bytes of an embedded picture ("screenshots/appearance.png"), nullopt when there is none of that name.
[[nodiscard]] std::optional<std::string_view> picture(std::string_view name);

// Why an English section is shown in English in another language.
enum class Fallback { None, Missing, Stale };

// What the guide of a language shows of an English section: its translation when it has one made from the current
// English text, else the English section.
struct Shown {
    const Doc* doc         = nullptr;
    const Heading* heading = nullptr;
    Fallback fallback      = Fallback::None;
};
[[nodiscard]] Shown shown(std::string_view code, std::size_t english_index);

// The English sections of the page an English section is on: the `#` or `##` heading at or before it and the
// headings under it, as [first, last).
[[nodiscard]] std::pair<std::size_t, std::size_t> page(std::size_t english_index);

// The guide on GitHub, for the version that runs, in a language, at the section of an English id:
// https://github.com/jromang/rookstudio/blob/v0.6.0/docs/guide.fr.md#nouveau-tournoi
[[nodiscard]] std::string url(std::string_view code, std::string_view id);

// The interface language's code for the guide: "fr", "pt_BR"…, "en".
[[nodiscard]] std::string currentCode();

}  // namespace fcg::guide
