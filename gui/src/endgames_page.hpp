#pragma once

// Endgames against the tablebases and the mates (#82, mockup M12, board 3), a module of its own out of App (#107;
// endgames.hpp is their data): the Training page's part "Endgames" and its cards (a kind of training of the page's,
// training_kind.hpp: what answers, the catalogue, the endgames of the user's games, the mates of Lichess's puzzles),
// the tables missing (download those of 3 to 5 pieces, a folder already on the disk, Lichess's online), and an endgame
// played on the Board page, whose column becomes the endgame's (a session of the Board's, board_session.hpp): the
// tables answer each move, a fault is said with the moves that kept the result, the position before it comes back in
// the day's review; the record endgames/record.json; the Home page's line; its palette commands and --focus words.
//
// What it needs of the program around it, it asks of its context (EndgamesContext, app_context.hpp): App's, or a
// test's. The tables of the disk and their download stay App's (the Board's Endgames tab and a tournament's endgame
// check probe them too): context::DiskTables.

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <chess.hpp>
#include <study/maia3.hpp>

#include "app_context.hpp"
#include "endgames.hpp"
#include "focus_words.hpp"
#include "notice.hpp"
#include "repairs.hpp"
#include "review_queue.hpp"
#include "training_kind.hpp"

namespace fcg {

class EndgamesPage final : public TrainingKind {
   public:
    explicit EndgamesPage(EndgamesContext& app);
    ~EndgamesPage() override;
    EndgamesPage(const EndgamesPage&)            = delete;
    EndgamesPage& operator=(const EndgamesPage&) = delete;

    // Once a frame, whatever shows: Lichess's answers, a question that gave nothing asked again, the tables' move half
    // a second after the user's, the line of "See the win".
    void poll();
    // The Training page's part "Endgames" (TrainingKind): what answers, the tables missing and their download, the
    // catalogue, the endgames of the user's games, the mates; its cards on the Today part, the endgames and the mates
    // (the user's rate at the puzzles' mates in 2, a click to the part's mates).
    [[nodiscard]] Part part() const override;
    void drawPart() override;
    void drawTodayCards(TodayCards& cards) override;
    // The Home page's "In progress", while an endgame is played: where it is, Back to the endgame.
    void drawHomeLine() override;
    // Its entries of the command palette (Ctrl+K): the part and its mates (in the view `training_view`), each endgame
    // of the catalogue, the missed ones due, those of the user's games, the tables' download or its Cancel.
    void addCommands(const PaletteAdd& add, const std::string& training_view) override;
    // Its --focus words, tried where the Training page has them (training_page.cpp): endgame=ID, endgames-review.
    // `word` is the word `words` was made with.
    void addFocusWords(FocusWords& words, const std::string& word) override;

    // Why the tables' download stopped, as its card says it under "The download stopped at…" (#146): a file that
    // could not be written or read named in the tooltip, with Open the folder (Go on, under it, asks for the rest);
    // none while it did not fail. Its fix carried out by the program.
    [[nodiscard]] std::optional<Notice> tablesDownloadNotice() const;

    // The day's review: the endgames missed due today and after, how long one takes; their session, the longest overdue
    // first (false when none is due, or none can be played now); their share of "Review all" (TrainingKind): one step,
    // last of all, "Next: 2 missed endgames".
    [[nodiscard]] ReviewCount reviewCount() override;
    bool startReview();
    [[nodiscard]] std::optional<ReviewKind> reviewKind() const override { return ReviewKind::Endgames; }
    bool startReviewStep(std::size_t) override { return startReview(); }
    [[nodiscard]] std::string reviewNextLabel(std::size_t) override;
    [[nodiscard]] std::string dueWords(std::size_t n) const override;
    // The record (endgames/record.json), read once; kept (not by a run for screenshots), a failure said in the console.
    [[nodiscard]] EndgameRecord& endgameRecord();
    void saveEndgameRecord();
    // The endgames of the catalogue done (the Today part's card).
    [[nodiscard]] std::size_t doneCount();
    // The endgames that have a lesson in the Courses part (#130).
    [[nodiscard]] std::size_t lessonCount() const;
    // The part brought to its mates at its next draw (the Today part's card "Mates").
    void showMates() { endgame_scroll_mates_ = true; }

    // Why Lichess's tables did not answer the session's position, as its column says it (#146), its words saying what
    // is kept: an outage, Lichess in trouble or its pause with Try again (the pause counted down, a click queued
    // through it); none while they answer. A fix of it carried out: Try again the module's own, the others the
    // program's.
    [[nodiscard]] std::optional<Notice> waitingNotice() const;
    void repair(const Fix& fix);

    // An endgame holds the Board; it, while it does.
    [[nodiscard]] bool onBoard() const override { return endgame_ != nullptr; }
    // The human-like defender (#129, point 6): Maia-3 (#252), when the endgame played is lost for the defender, the
    // choice is "like a human" and Maia-3 is in the profile; none otherwise (the tables defend). It plays at the Play
    // page's rating, told the user's (HumanOpponent). The choice's chips, under the question.
    [[nodiscard]] std::shared_ptr<const study::Maia3Net> humanDefender();
    void drawDefenderChoice();
    // The opponent playing for practical chances (#129, point 5): chosen, and the endgame played against the disk's
    // tables (Lichess's online answer one position at a time: the tables play then). Its move: the defender's that
    // keeps the tables' result and leaves the user the most replies that throw the win away, the attacker's in a drawn
    // endgame the most that lose, weighed by Maia-3 at the user's rating when it is in the profile; none otherwise.
    [[nodiscard]] bool practicalOpponent();
    [[nodiscard]] std::optional<std::string> practicalMove();
    [[nodiscard]] const EndgameRun* session() const { return endgame_.get(); }

    // The Board's hooks while an endgame holds it (BoardSession).
    void sessionMove(chess::Move move) override { endgameAnswer(move); }
    void drawSessionPage() override { drawEndgamePage(); }
    void sessionDropped() override { dropEndgame(); }
    void closeSession(bool back) override { closeEndgame(back); }
    [[nodiscard]] bool hidesAids() const override;
    [[nodiscard]] bool keptAside() const override { return endgame_ && endgame_->aside; }
    [[nodiscard]] const char* guideTopic() const override;
    [[nodiscard]] bool hintOffered() const override {
        return endgame_ && endgame_->phase == EndgameRun::Phase::Asking && endgame_->answer;
    }
    void sessionHint() override { endgameHint(); }

   private:
    [[nodiscard]] std::filesystem::path endgamesFolder() const { return app_.profileDir() / "endgames"; }
    // Why the position cannot be played against the tables now, empty when it can: the tables it needs.
    [[nodiscard]] std::string endgameNeed(const std::string& fen);
    [[nodiscard]] std::string endgameLock() const;  // why a session cannot start, empty when it can
    void startSyzygyDownload();                     // the tables of 3 to 5 pieces, its pace measured from now
    // The Training page's part.
    void drawEndgameCatalogue(bool& enter);
    void drawEndgameTablesCard(bool& enter);  // the tables missing: download them, a folder, Lichess's online
    void drawSyzygyDownloadCard();
    void drawEndgamesFromGames();
    void drawMatesCard();
    [[nodiscard]] std::vector<EndgameTask> gameEndgames();  // the user's mistakes in positions of 7 pieces or fewer
    [[nodiscard]] std::string endgameState(const EndgameEntry& entry);  // "done in 9 (the tables: 7)", "5 pieces"…
    // A session.
    bool startEndgame(const EndgameEntry& entry);
    bool startGameEndgames();
    void startEndgameRun(std::unique_ptr<EndgameRun> run);
    void beginEndgameTask();
    void showEndgamePosition();  // the task's start and its moves on the board
    void askEndgameTables();     // the tables' answer for the board's position: the disk's at once, Lichess's coming
    void endgameAnswered();      // an answer came: a move kept judged, the tables' move
    void endgameAnswer(chess::Move move);
    void endgameJudge(chess::Move move);
    void endgameTablesMove();
    void endgameTakeBack();
    void endgameHint();        // the ladder's next step (#209), as Alt+H gives it
    bool syncEndgameLadder();  // the ladder of the board's position, once the tables answered there; false before
    void endgameRestart();
    void endgameContinue();
    void endgameSeeWin();
    void endgameNext();
    void endgameEnded(EndgameOutcome outcome);
    void finishEndgames(bool stopped);
    void closeEndgame(bool to_training);
    void dropEndgame();
    void leaveEndgameQuestions();  // the questions to Lichess of a session left: cancelled, parked in the jobs
    // The Board page during an endgame.
    void endgameKeys();
    void drawEndgamePage();
    void drawEndgameBoard(float size);
    void drawEndgameColumn();
    void drawEndgameEnd();
    void askAgain(Retry what);  // its own Try again: the position asked of Lichess's tables now

    EndgamesContext& app_;
    OwnRetries retries_;
    std::optional<EndgameRecord> endgame_record_;
    // The Training page's part.
    std::string endgame_need_;           // the endgame whose tables are missing: the card says what it needs
    int endgame_tables_choice_ = 0;      // 0 download the tables, 1 a folder already there, 2 Lichess's online
    int endgame_selected_      = 0;      // the catalogue's endgame the arrows move over
    bool endgame_keys_         = false;  // the arrows and Enter go to the catalogue: one of its endgames was clicked
    bool endgame_scroll_mates_ = false;  // the page brought to its mates (the Today part's card)
    std::string endgame_error_;
    // The tables' download, as its card measures its pace: since when, from how many bytes.
    std::chrono::steady_clock::time_point syzygy_since_{};
    uint64_t syzygy_from_ = 0;
    // An endgame on the Board page.
    std::unique_ptr<EndgameRun> endgame_;
};

}  // namespace fcg
