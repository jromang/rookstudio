#pragma once

// The state of the Board page (view_board.cpp) and of the engine console of the Engines page
// (view_engine_console.cpp): what they show, apart from the App that draws them.

#include <array>
#include <atomic>
#include <filesystem>
#include <future>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>
#include <json.hpp>
#include <types/score.hpp>

#include <study/comment_langs.hpp>
#include <study/comment_links.hpp>
#include <study/game_clean.hpp>
#include <study/game_tree.hpp>
#include <tour/pgn_index.hpp>

#include "analysis.hpp"
#include "annotate_settings.hpp"
#include "board_game.hpp"
#include "earlier_settings.hpp"
#include "engine_client.hpp"
#include "game_analysis.hpp"
#include "game_difficulty.hpp"
#include "game_graph.hpp"
#include "lichess_studies.hpp"
#include "pgn_store.hpp"
#include "review_runner.hpp"
#include "side_by_side.hpp"

namespace fcg {

// The console of an engine of the library: the lines exchanged with it, typed by the user.
struct EngineConsole {
    std::string engine;  // the library engine, by name
    bool raw = false;    // a WinBoard engine spoken to in its own protocol, without the adapter
    EngineProcess process;
    std::vector<EngineProcess::Line> log;
    std::string input;
    std::vector<std::string> history;
    int history_pos = -1;  // browsing the history with Up and Down; -1: the line being typed
    bool follow     = true;
    bool focus      = true;  // the input line takes the keyboard on the next frame
    bool shown      = true;  // in the engine's card, instead of its settings
    // UCI: the library's option values are sent once the engine answers uciok.
    std::vector<std::pair<std::string, std::string>> options;
    bool options_due = false;
};

// The quick commands of the console, as typed: UCI's, or WinBoard's when spoken to in its own protocol.
[[nodiscard]] const std::vector<const char*>& consoleCommands(bool winboard);

// An electronic board (#132, mockup M25, board 7): Settings › Electronic board.
struct EboardSettings {
    std::string port;  // the port last used: connected again whenever it is there, unless `reconnect` is off
    bool reconnect   = true;
    int orientation  = 0;     // which way round the board lies: 0 read by itself, 1 normal, 2 turned round
    int delay_ms     = 300;   // how long the pieces stand still before a move is taken: 0, 300 or 1000
    bool agree_sound = true;  // a short sound when the two boards agree again
    int battery_warn = 0;     // 0 at 20 % and 10 %, 1 at 10 %, 2 never
    // A DGT clock plugged into the board: the game's clocks shown on it (against an engine, on Lichess), White's on
    // its left side or its right; the opponent's move shown on it; its times written into a game entered on the board
    // ([%clk]) at each press of its lever.
    bool clock_show       = true;
    bool clock_white_left = true;
    bool move_on_clock    = true;
    bool clock_clk        = true;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(EboardSettings, port, reconnect, orientation, delay_ms, agree_sound,
                                                battery_warn, clock_show, clock_white_left, move_on_clock, clock_clk)

// What the Board page keeps between two launches (board.json in the profile): the analysis's own settings.
struct BoardSettings {
    // The analysis's engine (the review's, the assistant's and the threat's too) and its settings; its threads are the
    // analysis's: the engine's in the engines' Board, shared between the study Board's engines side by side.
    AnalysisSettings analysis;
    // The study Board's engines side by side (#78, mockup M11, board 3): the first is `analysis`, whose threads set by
    // hand there are first_threads (0: its share); the others, up to MAX_SIDE_ENGINES in all.
    int first_threads = 0;
    std::vector<SideEngine> side_engines;
    bool arrows = true;  // the first move of each line drawn on the board
    // The analysis of a whole game, refined pass after pass up to this time per position; 0: until stopped.
    int64_t review_ceiling_ms = 5120;
    // A game played from the board: the two engines, their clocks, and a second game with the colours reversed.
    std::string game_first, game_second;
    GameClock first_clock, second_clock;
    bool same_clock = true;
    bool game_pair  = false;
    int game_human  = -1;  // the user plays the first side (0) or the second (1), in place of its engine
    GraphView graph;       // the game graph's tab, hidden curves, folded
    // In the Chess space, a move where the game went another way: asked about (a variation, a new main line, or the
    // moves after replaced) as Ctrl does, rather than made a variation at once.
    bool ask_new_move = false;
    std::string save_database;  // the folder of the database a game from elsewhere was last saved into
    // Beside each move of a tournament's game in the study Board's notation (#87, mockup M12, board 8): 0 its engine's
    // evaluation and depth, 1 and its time, 2 nothing (EngineTags).
    int engine_tags = 0;
    // The Analysis tab's practical moves (#94): on, against a human of this level (practical.hpp), at this speed.
    bool practical              = false;
    int practical_level         = 1500;
    std::string practical_speed = "rapid";
    bool nag_more               = true;  // the bar's third group of symbols, the play's, unfolded (#182)
    bool wheel_moves            = false;  // the mouse wheel over the board goes through the moves (#187)
    unsigned clean_parts        = 0;      // what the last cleaning took out (a bit each, by CleanPart: #184)
    int clean_plies             = CUT_PLIES;  // the length its long variations were cut to (#183)
    int replay_pace             = 2;      // a game replayed by itself (#196): seconds a move, 1, 2, 4 or 8
    bool display_loop           = true;   // the display of a list starting again after its last game
    AnnotateSettings annotate;            // what "Annotate the game" writes (#205)
    EarlierSettings earlier;              // what "Annotate with earlier games" writes (#188)
    EboardSettings eboard;                // an electronic board (#132)
};
// GCC 15 at -O3 takes the macro's default copy of the settings for maybe uninitialised as it inlines its strings'
// destructors (-Wmaybe-uninitialized): a false positive, the copy being value-initialised.
#if defined(__GNUC__) && !defined(__clang__)
#    pragma GCC diagnostic push
#    pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(BoardSettings, analysis, first_threads, side_engines, arrows,
                                                review_ceiling_ms, game_first, game_second, first_clock, second_clock,
                                                same_clock, game_pair, game_human, graph, ask_new_move, save_database,
                                                engine_tags, practical, practical_level, practical_speed, nag_more,
                                                wheel_moves, clean_parts, clean_plies, replay_pace, display_loop,
                                                annotate, earlier, eboard)
#if defined(__GNUC__) && !defined(__clang__)
#    pragma GCC diagnostic pop
#endif

// The analysis's engines in their order (#78): the first from `analysis` (none while it names no engine) and
// first_threads, then side_engines; each engine once, MAX_SIDE_ENGINES at most.
[[nodiscard]] std::vector<SideEngine> analysisEngines(const BoardSettings& settings);
// The other way: the first into `analysis` (its threads, the analysis's total, kept) and first_threads, the others
// into side_engines.
void setAnalysisEngines(BoardSettings& settings, std::vector<SideEngine> engines);

// Fair play (#48): whether a board shows what the analysis's search says (its arrows, its evaluation, the threat), the
// search the lock stopped included. The study Board hides it while the aids are locked (a game played live, or a
// correspondence game's position on its line, #78); the engines' Board while a game is played live.
[[nodiscard]] constexpr bool searchShown(bool study_board, bool aids_locked, bool live_game) noexcept {
    return study_board ? !aids_locked : !live_game;
}

// The same, for the analysis engine: the start position and the moves to it.
[[nodiscard]] AnalysisPosition analysisPosition(const ReplayGame& game, bool chess960, int ply);

// A score from the side to move's point of view, from White's.
[[nodiscard]] fastchess::Score whiteScore(const fastchess::Score& score, chess::Color side_to_move);

// The Syzygy tablebases' result of each position of `game` (the side to move's: 1 win, 0 draw, -1 loss, -2 not
// known), with the tables of the folders `paths` (fastchess' probing code, whose tables are the process's: loaded
// again when the folders changed or a tournament let them go). Each position is probed as if a capture or a pawn
// move had just been played: exact but where the 50-move rule is near.
[[nodiscard]] std::vector<int8_t> tablebaseResults(const ReplayGame& game, bool chess960, const std::string& paths);

// A tablebase result (`result` of the side `stm`: 1 win, 0 draw, -1 loss) as a score: "1-0", "½-½", "0-1".
[[nodiscard]] const char* tablebaseScore(int result, chess::Color stm);

// Each move's mover's clock after it: from its [%clk] when the game has them, else rebuilt from the TimeControl tag
// ("base+increment" in seconds, or "base") and the moves' times, book moves taking none; nullopt where neither tells.
[[nodiscard]] std::vector<std::optional<int64_t>> moveClocks(const ReplayGame& game);

// The legal moves of the piece on `from`, the target squares as the board shows them (castling on the king's square).
[[nodiscard]] std::vector<chess::Move> movesFrom(const chess::Board& board, chess::Square from);

// The square a move goes to on the board: castling, stored as the king taking its rook, goes to the king's square.
[[nodiscard]] chess::Square shownTarget(const chess::Move& move);

// A PGN of several games, opened or pasted: its games listed, filtered by their tags, one shown at a time.
struct PgnSource {
    std::string name;                         // the file's, or "clipboard"
    std::filesystem::path file;               // empty for a pasted text
    std::shared_ptr<const std::string> text;  // the pasted text
    std::shared_ptr<const tour::PgnIndex> index;
    std::string filter;
    std::vector<uint32_t> shown;  // the games the filter keeps
    bool filter_dirty = true;
    int selected      = -1;  // the game on the board
};

// A game's changes since it was opened or saved: + a change or a redo, − an undo. Once a change follows undos back
// past the saved state, no redo brings that state back: `lost`.
struct GameChanges {
    int count = 0;
    bool lost = false;
    std::string saved_in;  // where it was saved last ("“Mega”", a file's name), said while nothing changed
    [[nodiscard]] bool any() const noexcept { return count != 0 || lost; }
    void change() noexcept {
        if (count < 0) lost = true;
        ++count;
    }
    void undone(bool redo) noexcept { count += redo ? 1 : -1; }
    void saved(std::string where) {
        count    = 0;
        lost     = false;
        saved_in = std::move(where);
    }
    // Whether undos or redos bring the saved (or opened) state back, from histories of these sizes.
    [[nodiscard]] bool reversible(std::size_t undos, std::size_t redos) const noexcept {
        return !lost &&
               (count >= 0 ? undos >= static_cast<std::size_t>(count) : redos >= static_cast<std::size_t>(-count));
    }
};

// The text of one game of a source.
[[nodiscard]] std::optional<std::string> pgnSourceGame(const PgnSource& source, std::size_t game);

// A PGN file being read in the background.
struct PgnReading {
    std::filesystem::path file;
    uint64_t size = 0;
    std::future<tour::PgnIndex> result;
    std::shared_ptr<std::atomic<bool>> cancel;
    std::shared_ptr<std::atomic<uint64_t>> done;
};

// The position editor: a placement of pieces, any while it is edited, and the rest of a FEN.
struct PositionEditor {
    std::array<chess::Piece, 64> squares{};  // a1 = 0 ... h8 = 63
    chess::Color stm   = chess::Color::WHITE;
    bool castle[4]     = {true, true, true, true};  // K Q k q
    int ep_file        = -1;                        // the en passant square's file, -1 none
    int fullmove       = 1;
    bool chess960      = false;
    chess::Piece brush = chess::Piece(chess::PieceType::QUEEN, chess::Color::WHITE);
    bool erase         = false;
    std::string fen_text;  // as typed in its field
    bool free      = false;  // a free board (#195): Done keeps any placement, as a diagram when it cannot occur
    int chess960_n = 518;    // the Chess960 start typed (#197)
    std::string said;        // what the last transformation did
};

// The editor's position as a FEN: the castling rights its kings and rooks allow, the en passant square only when a
// pawn just moved two squares there.
[[nodiscard]] std::string editorFen(const PositionEditor& editor);
// The editor set to a FEN's position; false (unchanged) when the board cannot read it.
bool editorLoad(PositionEditor& editor, const std::string& fen);
// Whether the castling right (0 K, 1 Q, 2 k, 3 q) is possible: the king, and a rook on that side, on their first
// rank (where they start in Chess960; on e1 and h1 or a1 otherwise).
[[nodiscard]] bool editorCanCastle(const PositionEditor& editor, int right);
// The editor's transformations (#197): the position mirrored left to right (castling sides and the en passant file
// with it), turned top to bottom with the colours swapped (the side to move with them), or its colours alone swapped
// (no en passant left: its pawn now goes the other way).
void editorMirror(PositionEditor& editor);
void editorFlip(PositionEditor& editor);
void editorSwapColours(PositionEditor& editor);

// The game and the position of the Board page, and its analysis.
// A line laid on the board without touching the game (Show, a line hovered): the position `ply` of the game, then
// the line's moves.
struct BoardPreview {
    int ply = 0;
    int at  = 0;                     // the board's ply when it was shown: moving through the game ends it
    std::vector<std::string> moves;  // UCI
    std::string label;               // what it is, over the board
    bool hover = false;              // shown while the mouse is on it: gone when it leaves
    int moves_played = -1;                 // how many of its moves are on the board; -1: all, its last position
};

// A link of a comment as the notation shows it (#185): a web address, or a quoted game.
struct CommentLink {
    bool web = false;
    std::string url;
    study::GameLink game;
};

struct BoardPage {
    ReplayGame game;
    bool chess960 = false;
    // The game's rules (#215): Chess960 with `chess960`, standard chess, or one of Lichess's variants, whose positions
    // are VariantBoard's (board_variant.hpp), never a chess::Board's.
    study::Variant variant = study::Variant::Standard;
    [[nodiscard]] bool variantGame() const noexcept { return study::lichessVariant(variant); }
    std::string title;  // what the game is ("Alpha – Charlie · Round robin · round 12"), empty for the user's
    // The game with the variations played on the board; `game` is the line shown (the game itself for line -1).
    GameTree tree;
    int line          = -1;
    int menu_line     = -1;                   // the variation a menu is open for
    int ply      = 0;                    // moves played on the board
    int followed      = -1;                   // the ply the move list was last scrolled to
    int followed_line = -1;                   // and its line
    bool flip    = false;
    std::optional<chess::Square> selected;  // a piece picked up
    // A piece pressed with the left button, followed until the button is released: where from, whether the mouse
    // moved enough for a drag, whether it was picked up before the press (a click on it then puts it down).
    struct Drag {
        chess::Square from;
        bool moved         = false;
        bool picked_before = false;
    };
    std::optional<Drag> drag;
    std::optional<chess::Square> drag_over;  // the square under it, as the last frame saw it
    std::optional<chess::Move> promotion;   // a pawn's move waiting for the piece it becomes
    // Crazyhouse (#215): a piece of the reserve picked up (its kind), to drop it; dragged from the reserve.
    std::optional<int> selected_drop;
    bool drop_dragged = false;
    // A move sliding on the board (#192): the position shown before, the move between the two, when it started.
    std::optional<chess::Board> slide_from;
    std::optional<std::pair<chess::Square, chess::Square>> slide;  // from, to
    double slide_start = 0;
    bool slide_skip    = false;             // the next move is a piece dropped by the mouse: it does not slide
    std::optional<BoardPreview> preview;    // a line shown on the board instead of the game
    bool preview_hovered = false;           // a hovered line asked for it this frame
    std::string message;                    // what the last paste or file gave, or why it gave nothing
    bool message_error = false;

    BoardSettings settings;
    bool settings_loaded = false;
    // The analysis's engine; the study Board's others beside it (#78), in the order of settings.side_engines. Held by
    // pointer, so that an engine moved in the list keeps its process.
    std::unique_ptr<Analyser> analyser = std::make_unique<Analyser>();
    std::vector<std::unique_ptr<Analyser>> side;
    bool side_new_game = true;   // another game came: the engines beside get ucinewgame at their next search
    bool analysing     = false;  // asked for: the analysis follows the board while the page is shown
    // An engine of the analysis kept on a position while the game is gone through, and the moves left out of its
    // search (#198, mockup M22, board 1), by the engine's name.
    struct EngineHold {
        std::optional<AnalysisPosition> kept;
        int kept_line = -1;  // where it is in the game, to go back there
        int kept_ply  = 0;
        AnalysisPosition excluded_at;                // the position the moves left out are of
        std::vector<std::string> excluded;           // UCI, in the order they were left out
        std::optional<fastchess::Score> best_score;  // the best line's when the first was left out
    };
    std::map<std::string, EngineHold> holds;
    // Every legal move evaluated at once (#198): the engine that searches them all, where, and their lines once done.
    struct AllMoves {
        std::string engine;
        AnalysisPosition position;
        bool searching      = true;
        int64_t movetime_ms = 0;
        std::vector<AnalysisLine> lines;  // best first, once done
        std::vector<std::pair<int, fastchess::Score>> depths;
        std::vector<std::string> does;  // what each move does, by the lines
        double seconds = 0;             // how long the search took
    };
    std::optional<AllMoves> all_moves;
    // Each engine's evaluations along the game shown, for the graph's thin lines (#78): the positions of the game its
    // search reached, by engine, for the game whose reviewKey() is trails_key.
    std::map<std::string, GameReview> trails;
    std::string trails_key;
    Analyser threat;         // the opponent's best move were it to move again (X), on an engine of its own
    bool threat_on = false;
    bool overlay_bar = false;  // the overlays' bar over the board, open (Alt+O, #194)
    // The game replayed by itself (#196): on, and when the next move comes.
    bool replaying     = false;
    double replay_next = 0;
    // A free board (#195): its men in place of the game's, the one taken up, held by the mouse.
    std::optional<std::array<chess::Piece, 64>> free_board;
    std::optional<chess::Square> free_pick;
    bool free_drag = false;
    bool new_game  = true;   // another game came: the engine gets ucinewgame

    std::optional<PgnSource> pgn;          // the games of a file or a paste
    std::optional<PgnReading> reading;     // a file being read
    std::optional<PositionEditor> editor;  // the position being set up
    int game_tab = 0;                      // the game card: 0 its moves, 1 the games of the file
    int open_tab = -1;                     // a tab to select on the next frame

    // The game analysed in passes (the continuous analysis), by one engine or several, each on a thread of its own.
    struct ReviewTask {
        std::string engine;
        std::unique_ptr<ReviewRunner> runner;
        ReviewRunner::State state;  // copied when it changes
        uint64_t version = 0;
        int saved        = 0;  // its passes kept in the profile
    };
    std::vector<ReviewTask> review_tasks;
    ReplayGame review_game;  // the game they analyse
    bool review_chess960 = false;
    std::string review_game_key;  // reviewKey(review_game)
    int64_t review_offered = 0;   // the time of the board's search last offered to them
    [[nodiscard]] bool reviewing() const { return !review_tasks.empty(); }
    // The tablebases' result of each position of the game (the side to move's: 1 win, 0 draw, -1 loss; -2 not
    // known), with the Syzygy folders of the setup.
    std::vector<int8_t> tb;
    std::string tb_key;               // the game they are of, and the folders
    std::vector<GameReview> reviews;  // the analyses of the game shown, the judging one first
    std::string review_key;           // the game they are of (reviewKey)
    bool judged_chess = false;        // `judged` is the commentary's (the Chess space), not the analysis's own
    std::vector<MoveReview> judged;   // its moves judged by the first, for the game shown

    // Games played from the board's position between two engines.
    bool play_open   = false;  // their settings shown
    bool play_anyway = false;  // asked to play on a machine the tournament and the analysis fill
    std::unique_ptr<BoardMatch> match;
    BoardMatch::State match_state;
    uint64_t match_version = 0;
    bool watching          = false;  // the board shows the game being played
    int flipped_game       = -1;     // the game the board was turned for, the user's side at the bottom
    // The user plays the game being played, and it is their move.
    [[nodiscard]] bool humanGame() const { return match && match_state.running && match_state.you.has_value(); }
    // Their move awaited: not during a pause (#218), both clocks stopped.
    [[nodiscard]] bool humanTurn() const {
        return humanGame() && match_state.thinking == match_state.you && !match_state.paused;
    }

    // The Chess space's notation written in place and its marks (mockup M2).
    std::optional<chess::Square> mark_from;   // 2D: the right button pressed on this square, a mark being drawn
    std::optional<chess::Square> mark_hover;  // the square under the pointer meanwhile
    MoveNotes start_notes;                    // the marks of the start position
    struct CommentEdit {
        int line = -1, ply = 0;  // the move leading to position `ply` of `line`
        bool before    = false;  // the comment before the move, else after it
        bool assistant = false;  // the assistant's after it (#60): corrected, it becomes the user's
        std::array<char, 2048> text{};
        bool focus = true;  // the field takes the keys on its first frame
        bool end   = false;  // its cursor at the end then (back from a link's card, #185)
        // A comment in several languages (#190, mockup M24, board "Languages"): a tab per language, the untagged
        // text's code empty (it counts as the interface's), and the one written in, whose text is `text` meanwhile.
        struct Tab {
            std::string lang, text;
        };
        std::vector<Tab> tabs;
        int tab = 0;
        std::string ui_lang;  // the interface's language when it was opened ("fr")
        bool tabbed = false;  // its tabs show: a language marked, or one added
        bool reload = false;  // the field's text replaced by `text` on its next frame: another tab
    };
    std::optional<CommentEdit> comment_edit;
    // The comment's language list (#190): "+ a language", Alt+L on the last tab, Ctrl+K; the language chosen in it, a
    // code typed, why that code is none; asked from the palette, it opens on the next frame.
    bool lang_card       = false;
    bool lang_card_asked = false;
    int lang_pick        = 0;
    std::array<char, 16> lang_code{};
    std::string lang_error;
    bool lang_code_focus = false;  // the code field given the keys again, to correct what it holds
    // A pill clicked (#190): the language a comment shows, by its texts, for the session (never written).
    std::map<std::size_t, std::string> lang_shown;
    struct Snapshot {
        GameTree tree;
        MoveNotes start_notes;
        int line = -1, ply = 0;
    };
    std::vector<Snapshot> undo, redo;  // the game before each change, and the changes undone
    GameChanges changes;               // since it was opened or saved: the strip and the recent games say so
    // The game sent as a chapter of a Lichess study, or a chapter of the user's opened from there (#79): the strip
    // says so, and how many changes since, with "Send the changes".
    std::optional<lichess::SentRecord> sent;
    GameChanges since_sent;
    std::string nag_typed;             // the signs typed in a row on a move (! ?, = + - / ~)
    double nag_time     = 0;           // when the last of them was
    uint8_t nag_applied = 0;           // the symbol they made last, replaced by the next sign's in the same change
    // Above the moves (#187): a move asked for by its number (Ctrl+G), a move or a word found in the game (Ctrl+F),
    // its matches in the notation's order, the one shown.
    bool go_open = false, find_open = false, find_focus = false;
    std::array<char, 24> go_text{};
    std::array<char, 96> find_text{};
    std::string find_of;
    std::vector<std::pair<int, int>> find_hits;
    int find_at = -1;
    std::string go_error;
    // The cleaning's sheet in place of the moves (#184): over the whole game or after the move shown.
    bool clean_open  = false;
    bool clean_after = false;
    // The sheet that annotates the game with earlier games, in place of the moves (#188).
    bool earlier_open = false;
    // Games merged into this one, two games compared, in place of the moves (#189).
    bool merge_open   = false;
    bool compare_open = false;
    // Ctrl+L in a comment (#185): the card that inserts a link, its tab (0 a game, 1 a web page), the game picked.
    bool link_card = false;
    int link_tab   = 0;
    int link_pick  = 0;
    std::array<char, 256> link_text{}, link_url{};
    std::string toast;                 // a change said for a moment over the moves
    double toast_time = -100;
    // The move being typed (the Chess space): opened by its first letter, played by Enter, Escape closing it; the legal
    // moves it may be offered under it, in the letters of the interface's language and in English ones (#66), the one
    // chosen with the arrows (its index among them, for the text `move_choice_of`).
    std::optional<std::array<char, 40>> move_typed;  // room for its times too: "Bd3 1:12:30 +3:40"
    bool move_focus = false;  // the field takes the keys on its next frame
    std::string move_error;
    int move_choice = 0;
    std::string move_choice_of;
    // A score sheet typed (#166, mockup M24, board 1): what the move field is for besides a move played (the first
    // move waiting corrected by hand, the other side's move of a pair forgotten typed, two moves inserted before a
    // move), the move it is about (its line, and the position before it), the repair panel left for later (Escape)
    // or asked for (Ctrl+K), the candidate chosen in it.
    enum class MoveFor : uint8_t { Play, Correct, PairFirst, Insert, Retype };
    MoveFor move_for  = MoveFor::Play;
    int move_for_line = -1, move_for_ply = 0;
    bool repair_hidden = false;
    int repair_choice  = 0;
};

// The notation's ids of the moves waiting of a score sheet (#166): from here, by their index; beyond those of the
// moves, the comments and their links (view_board.cpp).
inline constexpr int PENDING_IDS = (1 << 30) + (1 << 29) + (1 << 28);
// The ids of the variations' fold marks (#183), by their number; past the comment editor's tabs (view_board.cpp).
inline constexpr int FOLD_IDS = PENDING_IDS + (1 << 27) + (1 << 26) + (1 << 25);
// The ids of the video's marks before their moves (#186), by their index; past the fold marks.
inline constexpr int VIDEO_MARK_IDS = FOLD_IDS + (1 << 24);
// The ids of the comments' pictures (#186), by their number in the notation; past the video's marks.
inline constexpr int PICTURE_IDS = VIDEO_MARK_IDS + (1 << 23);

// The board's game before a change, which Ctrl+Z brings back.
[[nodiscard]] BoardPage::Snapshot boardSnapshot(const BoardPage& b);
// A change made to the board's game: `before` kept for Ctrl+Z (200 at most), what was undone forgotten, the change
// counted (since the game was opened or saved, and since it was sent to Lichess).
void boardChanged(BoardPage& b, BoardPage::Snapshot before);
// Ctrl+Z, or Ctrl+Y with `redo`: the game as it was before the last change, or after the last one undone; false when
// there is none.
bool boardUndo(BoardPage& b, bool redo);
// The comment field left with `text`, its spaces at either end taken off: the comment before the move, after it, or the
// assistant's, which becomes the user's when it is corrected (#60). With tabs (#190), `text` is the shown tab's: each
// language's text goes to its slot, the untagged one to the untagged text; an emptied tab removes its language, and
// the one language left when one was emptied, if it is the interface's, becomes untagged again. False when nothing
// changed.
bool editComment(GameTree& tree, const BoardPage::CommentEdit& edit, std::string text);

// The comment editor opened on a move's comment (#190): a tab for its untagged text when it has one, then one per
// language in their order, on the language shown (`chosen`: a pill clicked); the assistant's comment one tab, its
// untagged text or the language shown. `ui_lang` is the interface's language.
[[nodiscard]] BoardPage::CommentEdit commentEditor(const MoveNotes& notes, bool before, bool assistant,
                                                   std::string_view ui_lang, std::string_view chosen = {});
// The language a tab is written in: its code, the interface's for the untagged text.
[[nodiscard]] std::string tabLanguage(const BoardPage::CommentEdit& edit, int tab);
// A comment's key, made of its texts: what the language a pill chose for it is kept under.
[[nodiscard]] std::size_t commentKey(const std::string& untagged, const LangTexts& langs);
// Another tab written in: what was typed in the one left kept, the field given the new one's text.
void commentTab(BoardPage::CommentEdit& edit, int tab);
// A language added to the comment, or its tab shown when it has one: the untagged text is given the interface's
// language when another joins it, and the tabs show. False when `code` is no language's code (two or three letters,
// a region after a hyphen).
bool commentLanguage(BoardPage::CommentEdit& edit, std::string_view code);
// Alt+L: the next tab; on the last, English added when the comment has none. False when it has: the list opens.
bool commentNextTab(BoardPage::CommentEdit& edit);
// The untagged text's tab beside a text marked in the interface's language (a comment read from elsewhere): "No
// mark", every reader sees it.
[[nodiscard]] bool noMarkTab(const BoardPage::CommentEdit& edit, int tab);
// The tabs' names: each language's own name ("Français"), the untagged text's the interface's or "No mark"; never two
// alike (a code read in another case or with a region gets its code).
[[nodiscard]] std::vector<std::string> tabNames(const BoardPage::CommentEdit& edit);

}  // namespace fcg
