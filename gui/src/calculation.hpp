#pragma once

// Calculation exercises (#211, mockup M27, Calc; points 1, 18 and 19 of the batch's decisions). A position where the
// user lists the moves they would consider (the candidates, five at most), then calculates each one to its end, both
// sides' moves typed without the board moving, with a verdict at the end of each line (mate, wins, equal, loses); or
// the candidates alone; or one line typed from the start, blind. The analysis engine judges at the end, about a second
// a position on one thread:
//
// - a good move is within 0.3 pawn of the best; a mate keeps the result (a move that still mates is good, and when
//   mated the defence that lasts as long as the best);
// - the candidates: how many of the good moves were found, whether the best is one of them, the others named;
// - each line followed move by move, the user's moves good and the opponent's the best defence (the same rule from
//   the other side), up to the first move that is not, with the engine's better move and its line; the user's verdict
//   weighed against the engine's at the end of the line, or where it stopped.
//
// The points: 1 per good candidate found, 1 more for the best; for each line, 1 per correct move up to 3, counted only
// when the line's verdict is right (a line right to a mate or a stalemate has all 3); a hint takes one off the total.
// An exercise with less than half its points is missed: it comes back in the day's review.
//
// What the exercises come from: Lichess's puzzles of the database on the disk whose solution has 3 moves or more for
// the solver, near the user's puzzle rating, their themes kept; a collection's exercises (#128); the user's mistakes
// (#81). The profile's "calculation" folder keeps a line per exercise answered (results.jsonl: tried, solved, points,
// for the achievements to come) and the missed ones' cards (cards.json, FSRS as the other kinds').
//
// Without ImGui: calculation_page.hpp is the module, the Training page's part and the exercise on the Board.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <chess.hpp>
#include <json.hpp>
#include <study/fsrs.hpp>
#include <study/puzzles.hpp>
#include <types/score.hpp>

#include "i18n.hpp"

namespace fcg {

inline constexpr std::size_t CALC_CANDIDATES = 5;     // candidates at most
inline constexpr int CALC_GOOD_CP            = 30;    // a good move: within 0.3 pawn of the best (point 19)
inline constexpr int64_t CALC_SEARCH_MS      = 1000;  // the engine's time a position (point 19)
inline constexpr int64_t CALC_ROOT_MS        = 2000;  // the exercise's position, its five best moves at once
inline constexpr int CALC_ROOT_LINES         = 5;     // the exercise's position searched for this many moves
inline constexpr int CALC_LINE_POINTS        = 3;     // a line's points at most
inline constexpr int CALC_SOLVER_MOVES       = 3;     // a puzzle's solution, at least, in the solver's moves
// The verdicts' bands, in centipawns for the user: from CALC_WIN_CP a win (or a loss), within CALC_EDGE_CP equal; in
// between, both neighbours are right ("wins" and "equal" at +1.50).
inline constexpr int CALC_WIN_CP  = 200;
inline constexpr int CALC_EDGE_CP = 100;

// How the exercise is done, chosen at the start: the candidates alone; the candidates, then a line for each (the one
// proposed); one line typed from the start, without the candidates.
enum class CalcMode { Candidates, Lines, Blind };
[[nodiscard]] const char* calcModeKey(CalcMode mode);  // "candidates", "lines", "blind"
[[nodiscard]] std::optional<CalcMode> calcModeOf(std::string_view key);
[[nodiscard]] std::string calcModeName(CalcMode mode);  // "the candidates then the lines"

// Where the exercises come from.
enum class CalcSource { Puzzles, Collection, Mistakes, Position };
[[nodiscard]] const char* calcSourceKey(CalcSource source);  // "puzzles", "collection", "mistakes", "position"
[[nodiscard]] std::optional<CalcSource> calcSourceOf(std::string_view key);

// An exercise: its position, the user to move there, where it comes from.
struct CalcExercise {
    std::string id;  // "lichess:01FmQ", "collection:<id>#<place>", "mistake:<key>", "fen:<fen>"
    CalcSource source = CalcSource::Position;
    std::string fen;    // the position before `last`, else the exercise's own
    std::string last;   // the opponent's move just played (UCI): "White just played 32.e7"; empty when none
    std::string title;  // "Lichess 01FmQ (CC0) · 1643"
    int rating = 0;     // a puzzle's
    std::vector<std::string> themes;    // a puzzle's, Lichess's keys
    std::vector<std::string> solution;  // a puzzle's: its moves after `last` (UCI)
    std::string collection;             // a collection's id, and its exercise's place there
    std::size_t place = 0;
    uint64_t mistake  = 0;  // a mistake's key (its position, Polyglot)

    // The exercise's position (`last` played), and the side the user plays.
    [[nodiscard]] chess::Board board() const;
    [[nodiscard]] chess::Color side() const { return board().sideToMove(); }
    // The position before `last`, and `last` as a move there (none when there is no last move, or it does not play).
    [[nodiscard]] chess::Board before() const;
    [[nodiscard]] std::optional<chess::Move> lastMove() const;
    bool operator==(const CalcExercise&) const = default;
};
[[nodiscard]] nlohmann::json calcExerciseJson(const CalcExercise& exercise);
[[nodiscard]] std::optional<CalcExercise> calcExerciseOf(const nlohmann::json& j);

// An exercise of a position given as a FEN, and the move that led to it (UCI, from the FEN's position: none when
// empty); none when the FEN does not read or the move does not play.
[[nodiscard]] std::optional<CalcExercise> positionExercise(const std::string& fen, const std::string& last,
                                                           const std::string& title);

// ---------------------------------------------------------------------------
// The moves typed

// A move typed as the program's move field reads it (piece_letters.hpp): in the letters of `language`, then the
// interface's, then English ones; its number before it ("33.", "33…", "33...") and the signs after it (+ # ! ?) left
// aside; castling with O or 0; a capture's x and a promotion's = optional; a piece named more than it needs to be
// taken. Illegal: no legal move is written so; Ambiguous: several are (a knight on b1 and on f3 for "Nd2": `options`
// their moves); NotAMove: the text is no move at all.
enum class TypedStatus { Move, Illegal, Ambiguous, NotAMove };
struct TypedMoveRead {
    TypedStatus status = TypedStatus::NotAMove;
    chess::Move move   = chess::Move::NO_MOVE;
    std::vector<chess::Move> options;
};
[[nodiscard]] TypedMoveRead readTypedMove(const chess::Board& board, std::string_view token, i18n::Language language);

// A whole line typed: its moves one after the other, both sides', with their numbers or not ("33.Rxf2 Rd1+ 34.Ne1
// Rxe1#", "Rxf2 Rd1+ Ne1 Rxe1#"); a number alone, "…" and a result are passed over. The moves that play, up to the
// first that does not, which `error` says in place, numbered, as typed ("34.Ne2 cannot be played here"). A line typed
// for a candidate may begin with the candidate itself (`before` the exercise's position, `candidate` its move): it is
// left out then.
struct TypedLine {
    std::vector<chess::Move> moves;
    std::string error;             // empty when every move plays
    std::size_t error_at = 0;      // the move it is about, among the moves (moves.size())
    bool repeated        = false;  // the candidate typed first, left out
    [[nodiscard]] bool ok() const { return error.empty(); }
};
[[nodiscard]] TypedLine readTypedLine(const chess::Board& start, std::string_view text, i18n::Language language,
                                      const chess::Board* before = nullptr,
                                      chess::Move candidate      = chess::Move::NO_MOVE);

// A line written numbered, in the notation's letters: "33.Rxf2 Rd1+ 34.Ne1 Rxe1#", "32…Qxf2+ 33.Rxf2" (the first move
// numbered as Black's when it is Black's).
[[nodiscard]] std::string calcLineText(const chess::Board& start, const std::vector<chess::Move>& moves);
[[nodiscard]] std::string calcLineText(const chess::Board& start, const std::vector<std::string>& uci);

// ---------------------------------------------------------------------------
// Scores and verdicts

// The verdict of a line, the user's: at its end, the position is mate (the user mates), won, equal or lost.
enum class CalcVerdict { None, Mate, Wins, Equal, Loses };
[[nodiscard]] const char* calcVerdictKey(CalcVerdict verdict);  // "", "mate", "wins", "equal", "loses"
[[nodiscard]] CalcVerdict calcVerdictOf(std::string_view key);
// As the choice writes it, for the user's side: "mate", "Black wins", "equal", "Black loses".
[[nodiscard]] std::string calcVerdictName(CalcVerdict verdict, chess::Color side);

// A score as the side that played the move sees it, from the score of the position after it (the opponent's): a mate
// the opponent gets in n is a mate in n + 1 (0: mated now, a mate in 1).
[[nodiscard]] fastchess::Score parentScore(const fastchess::Score& child);
// A position's score for the user, from the side to move's (`user_to_move`: the user is that side); a position where
// the opponent is mated is a mate for the user.
[[nodiscard]] fastchess::Score userScore(const fastchess::Score& score, bool user_to_move);
// Whether a move scoring `move` keeps what the best move (`best`) gives, both for the side that plays: within
// CALC_GOOD_CP of it; when the best mates, a move that mates too; when the best is mated, a move that lasts as long or
// escapes.
[[nodiscard]] bool keepsResult(const fastchess::Score& best, const fastchess::Score& move);
// Whether an opponent's reply is the best defence (point 19 and the brief of #211): it keeps what the best gives
// (keepsResult()), or the best keeps a win (CALC_WIN_CP or more, not a mate) and the reply keeps one too: a side that
// wins anyway may win another way. A losing side must find the best defence, whatever it loses anyway.
[[nodiscard]] bool keepsDefence(const fastchess::Score& best, const fastchess::Score& move);
// Whether the user's verdict holds for a score of theirs: "mate" a mate of theirs; "wins" a mate or +1.00 and more;
// "equal" within 2 pawns, no mate; "loses" a mate against them or −1.00 and less.
[[nodiscard]] bool verdictHolds(CalcVerdict verdict, const fastchess::Score& user);
// The engine's verdict, as the verdict says it: a mate, from +2.00 a win, within ±1.00 equal, from −2.00 a loss;
// between, the nearer one (+1.50 a win).
[[nodiscard]] CalcVerdict engineVerdict(const fastchess::Score& user);
// A score as the verdict writes it, for the user: "+1.25", "−6.12", "mate in 3", "mated in 2".
[[nodiscard]] std::string calcScoreText(const fastchess::Score& user);

// ---------------------------------------------------------------------------
// The judge

// A position's search: the side to move's score, its best line (UCI).
struct CalcSearch {
    fastchess::Score score{fastchess::ScoreType::CP, 0};
    std::vector<std::string> pv;
};

// What the user gave: the candidates and a line after each (Lines), the candidates alone (Candidates), or one line
// from the start (Blind: its first move counted as a candidate, the rest as its line); a verdict for each line.
struct CalcAnswer {
    CalcMode mode = CalcMode::Lines;
    std::vector<chess::Move> candidates;
    std::vector<std::vector<chess::Move>> lines;  // one per candidate (Lines), one (Blind): the moves after it
    std::vector<CalcVerdict> verdicts;            // one per line
    int hints = 0;                                // the ladder's steps shown, a point each
};

struct CalcCandidateVerdict {
    chess::Move move = chess::Move::NO_MOVE;
    fastchess::Score score{fastchess::ScoreType::CP, 0};  // for the user
    bool good = false, best = false;
};

struct CalcLineVerdict {
    chess::Move candidate = chess::Move::NO_MOVE;
    std::vector<chess::Move> moves;        // typed after the candidate
    bool no_line        = false;           // the candidate ends the game: nothing to calculate, no points
    std::size_t correct = 0;               // the moves right, up to the first that is not
    bool complete       = false;           // every move right
    bool ends           = false;           // and the line ends the game (a mate, a stalemate)
    std::optional<std::size_t> stop;       // the first move not right, among `moves`
    bool stop_user = false;                // that move is the user's (else the opponent's)
    std::vector<std::string> engine_line;  // the engine's line where the line stopped (its better move first), or
                                           // after its end
    fastchess::Score at{fastchess::ScoreType::CP, 0};  // the engine's score there, for the user
    CalcVerdict said   = CalcVerdict::None;
    CalcVerdict engine = CalcVerdict::None;
    bool verdict_right = false;
    int points = 0, max = 0;
};

struct CalcReport {
    CalcMode mode = CalcMode::Lines;
    std::vector<CalcCandidateVerdict> candidates;
    std::vector<std::string> good;                   // the good moves known (UCI): the best first
    std::map<std::string, fastchess::Score> scores;  // each move scored (UCI): the position's best, the candidates'
                                                     // for the user
    std::string best;                                // the engine's best move (UCI)
    fastchess::Score best_score{fastchess::ScoreType::CP, 0};  // its score, for the user
    std::vector<CalcLineVerdict> lines;
    int candidate_points = 0, candidate_max = 0, line_points = 0, line_max = 0, hints = 0, points = 0, max = 0;
    // The good moves found among the candidates, and whether the best is one.
    [[nodiscard]] int found() const;
    [[nodiscard]] bool bestFound() const;
    // Less than half the points: back in the day's review.
    [[nodiscard]] bool missed() const { return points * 2 < max; }
};

// The judge of an answer: it says which positions it needs searched (the exercise's with its CALC_ROOT_LINES best
// moves, the others for their best move), takes their searches as they come, and gives the report once it has them
// all. A position's search is kept by its key (chess::Board::hash()): two lines through it ask it once. The positions
// a line needs are those up to its first move that is not right: it asks them one at a time, as the line goes.
class CalcJudge {
   public:
    CalcJudge(chess::Board start, CalcAnswer answer);

    // A position to search: the moves from the start, and how many best moves it is searched for.
    struct Query {
        std::vector<chess::Move> path;
        int lines    = 1;
        uint64_t key = 0;
    };
    // The next one needed (none once the report can be made).
    [[nodiscard]] std::optional<Query> next() const;
    // Every position the answer would need if each move typed were right, not searched yet: what may be searched while
    // the user thinks, and what is left to wait for.
    [[nodiscard]] std::vector<Query> ahead() const;
    // A search given: its lines, best first (one at least).
    void give(uint64_t key, std::vector<CalcSearch> lines);
    [[nodiscard]] bool has(uint64_t key) const { return searches_.contains(key); }
    [[nodiscard]] std::size_t searched() const { return searches_.size(); }
    // The searches of another judge of the same exercise (the answer changed, the searches kept).
    void take(const CalcJudge& other);
    [[nodiscard]] const std::map<uint64_t, std::vector<CalcSearch>>& searches() const { return searches_; }

    [[nodiscard]] bool done() const { return !next(); }
    // The report, once done.
    [[nodiscard]] CalcReport report() const;

    [[nodiscard]] const chess::Board& start() const { return start_; }
    [[nodiscard]] const CalcAnswer& answer() const { return answer_; }

   private:
    // The walk through the answer: the report when every search it needs is there, else the queries missing (the
    // first only, unless `ahead`: all of them, each move whose search is missing taken as right).
    struct Walk {
        std::vector<Query> missing;
        std::optional<CalcReport> report;
    };
    [[nodiscard]] Walk walk(bool ahead) const;

    chess::Board start_;
    CalcAnswer answer_;
    std::map<uint64_t, std::vector<CalcSearch>> searches_;
};

// What the verdict says, from a report (`start` the exercise's position).
// "5 points of 8".
[[nodiscard]] std::string calcPointsText(int points, int max);
// "candidates 2 of 2 · lines 3 of 9 · 1 hint −1" ("first move 2 of 2" for a blind line).
[[nodiscard]] std::string calcPartsText(const CalcReport& report);
// The candidates: "You found the only good move, 32…Qxf2+ (mate in 3). The others are not: 32…Bxf2+ −6.85; 32…Rd1,
// and White mates. The engine sees no other move within 0.3 pawn of the best."
[[nodiscard]] std::string calcCandidatesText(const chess::Board& start, const CalcReport& report);
// A line's title: "32…Qxf2+ 33.Rxf2 Rd1+ 34.Ne1 Rxe1# · right to the end · 3 points", "32…Rd1 · your line stops at
// 33.Rxd1 · 0 points", "32…Bxf2+ 33.Rxf2 Rd1+ · right, but not your verdict · 0 points".
[[nodiscard]] std::string calcLineTitle(const chess::Board& start, const CalcLineVerdict& line, CalcMode mode);
// What it says after: the engine's better move and its line where the line stopped ("White does not take: 33.Qe6+
// Kh8 34.e8=Q+ Bf8 35.Qxf8#."), the line's end and the engine's verdict against the user's ("34.Rf1 Rxf1+ 35.Kxf1,
// −6.12 for Black. You thought Black wins.").
[[nodiscard]] std::string calcLineExplanation(const chess::Board& start, const CalcLineVerdict& line, CalcMode mode);
// The position where a line's verdict was weighed: its end, or where it stopped (the moves from the start).
[[nodiscard]] std::vector<chess::Move> calcLineEnd(const CalcLineVerdict& line, CalcMode mode);

// ---------------------------------------------------------------------------
// The profile: the results, the cards, the choice

// An exercise answered, a line of calculation/results.jsonl.
struct CalcResult {
    int64_t at = 0;
    std::string id;
    CalcSource source = CalcSource::Position;
    CalcMode mode     = CalcMode::Lines;
    std::string fen, last;
    int points = 0, max = 0;
    int candidate_points = 0, candidate_max = 0, line_points = 0, line_max = 0;
    int hints   = 0;
    int found   = 0;      // good moves found among the candidates
    bool best   = false;  // the best among them
    int lines   = 0;      // lines typed
    bool solved = false;  // half the points or more
    bool review = false;  // a card of the day's review asked again
    int64_t ms  = 0;
    int rating  = 0;
    std::vector<std::string> themes;
    bool operator==(const CalcResult&) const = default;
};
[[nodiscard]] CalcResult calcResultOf(const CalcExercise& exercise, const CalcReport& report, int64_t at, int64_t ms,
                                      bool review);
[[nodiscard]] nlohmann::json calcResultJson(const CalcResult& result);
[[nodiscard]] std::optional<CalcResult> calcResultRead(const nlohmann::json& j);
void appendCalcResult(const std::filesystem::path& folder, const CalcResult& result);
[[nodiscard]] std::vector<CalcResult> readCalcResults(const std::filesystem::path& folder);

// The results counted: the exercises tried, those solved, the points won.
struct CalcTotals {
    int tried = 0, solved = 0, points = 0;
};
[[nodiscard]] CalcTotals calcTotals(const std::vector<CalcResult>& results);

// A missed exercise, a card of the day's review: the exercise kept with it (it needs no store to be asked again).
struct CalcCard {
    CalcExercise exercise;
    study::fsrs::Card card;
    int64_t since                          = 0;
    bool operator==(const CalcCard&) const = default;
};
// The card of an exercise just missed: graded Again, back once the training day ends.
[[nodiscard]] CalcCard missedCalcCard(const CalcExercise& exercise, int64_t now, int64_t day_end,
                                      const study::fsrs::Scheduler& scheduler);
// How an exercise asked again is graded: missed Again; with a hint, or under three quarters of its points, Hard;
// otherwise Good.
[[nodiscard]] study::fsrs::Rating calcRating(const CalcReport& report);
[[nodiscard]] std::map<std::string, CalcCard> readCalcCards(const std::filesystem::path& folder);
bool writeCalcCards(const std::filesystem::path& folder, const std::map<std::string, CalcCard>& cards);
// The cards due by `limit` (seconds since the epoch), the longest overdue first.
[[nodiscard]] std::vector<const CalcCard*> calcCardsDue(const std::map<std::string, CalcCard>& cards, int64_t limit);

// The part's choice (calculation/choice.json): where from, the collection, how.
struct CalcChoice {
    CalcSource from = CalcSource::Puzzles;
    std::string collection;
    CalcMode mode                            = CalcMode::Lines;
    bool operator==(const CalcChoice&) const = default;
};
[[nodiscard]] CalcChoice readCalcChoice(const std::filesystem::path& folder);
bool writeCalcChoice(const std::filesystem::path& folder, const CalcChoice& choice);

// ---------------------------------------------------------------------------
// The sources

// The solver's moves of a puzzle (its first move is the opponent's): 3 for "e6e7 c2f2 f1f2 d8d1 f3e1 d1e1".
[[nodiscard]] int puzzleSolverMoves(const study::Puzzle& puzzle);
// Whether a puzzle makes a calculation exercise: 3 solver moves or more, and its moves play.
[[nodiscard]] bool calcPuzzle(const study::Puzzle& puzzle);
// A puzzle of the store for calculation: of the themes "long" and "veryLong" (Lichess's three moves, four and more),
// near `rating`, one `seen` does not hold (the exercises tried), its solution of 3 moves or more; none when there is
// none.
[[nodiscard]] std::optional<study::Puzzle> pickCalcPuzzle(const study::PuzzleStore& store, int rating,
                                                          const std::set<std::string>& seen, uint64_t seed);
// A puzzle as an exercise: its position after the opponent's move.
[[nodiscard]] std::optional<CalcExercise> puzzleExercise(const study::Puzzle& puzzle);

}  // namespace fcg
