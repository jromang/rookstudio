// The puzzles' module (#107), built and driven without App: a context of the test's own answers what it asks of the
// program (a Board that only keeps the position it is given and the moves played on it, a Training page and a day's
// review that only remember what they were told), Lichess is a server on this machine, and the module's pages are drawn
// in an ImGui context of the test's, a key pressed as the user presses it. Lichess's database prepared from a small
// file of puzzles of our own (random games); a series of it on the Board, as its --focus word starts it: a puzzle set,
// a right answer and a wrong one, both kept in the profile (the rating, the results, the missed one's card of the day's
// review), the Board given back at the end as it was taken; a batch of the Lichess account solved, its answers sent
// back in one request; a token Lichess refuses: the answers kept, sent again only when the user asks, or once the
// account is linked again; why they were not taken said with its repair, Try again queued through Lichess's pause.
#include <doctest/doctest.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <imgui.h>
#include <chess.hpp>
#include <json.hpp>
#include <study/game.hpp>
#include <study/game_tree.hpp>

#include "app_context.hpp"
#include "board_view.hpp"
#include "collections_page.hpp"
#include "databases.hpp"
#include "focus_words.hpp"
#include "guide.hpp"
#include "https.hpp"
#include "jobs.hpp"
#include "lichess_account.hpp"
#include "lichess_api.hpp"
#include "lichess_puzzles.hpp"
#include "mock_engines.hpp"
#include "noon_clock.hpp"
#include "puzzle_stats.hpp"
#include "puzzles.hpp"
#include "puzzles_page.hpp"
#include "scripted_server.hpp"
#include "test_support.hpp"
#include "training.hpp"

using namespace fcg;
using namespace fcg::test;
namespace fs = std::filesystem;

namespace {

// What the module asks of App, answered by the test: the profile of a scratch folder, a Board that keeps the position
// the module gives it and plays the moves it is told on it, a Training page, a day's review and file dialogs that only
// count what they were told, the user's account set by the test, a right answer going on by Enter alone.
class FakeApp : public PuzzlesContext {
   public:
    explicit FakeApp(const fs::path& profile) : profile_(profile), shelf_(jobs_, profile) { settings_.advance_ms = 0; }

    // The engine that judges an exercise without a solution (#128): none until a test gives one.
    const EngineEntry* analysisEngine() override { return engine; }
    const AnalysisSettings& analysisSettings() override { return analysis_settings; }
    const EngineEntry* engine = nullptr;
    AnalysisSettings analysis_settings;

    // The program.
    int frame() const override { return frame_; }
    double seconds() const override { return 100; }
    bool shortcutPressed(int) const override { return false; }
    bool scripted() const override { return false; }
    fs::path profileDir() const override { return profile_; }
    DatabaseShelf& shelf() override { return shelf_; }
    void toast(const std::string& text) override { toasts.push_back(text); }
    JobGroup& jobs() override { return jobs_; }
    int64_t now() const override { return clock_.now(); }  // noon: far from the training day's end

    // The Board taken by a session: what it was before, as the test made it, given back at the end.
    std::string sessionLock() const override { return live_game ? "Locked" : ""; }
    BoardTaken takeBoard(const std::string& title, bool tree) override {
        ++taken;
        board_title    = title;
        board_tree     = tree;
        game           = ReplayGame{};
        game.start_fen = std::string(chess::constants::STARTPOS);
        ply            = 0;
        return before;
    }
    void giveBoardBack(const BoardTaken& board, bool to_training) override {
        given_back.emplace_back(board, to_training);
    }
    void leaveBoard(const BoardTaken& board) override { left.push_back(board); }
    void showSession() override { ++board_page; }
    const ReplayGame& sessionGame() const override { return game; }
    int sessionPly() const override { return ply; }
    void showSessionGame(ReplayGame g) override {
        game = std::move(g);
        ply  = static_cast<int>(game.moves.size());
    }
    void playSessionMove(chess::Move move) override { ply = playOnGame(game, false, ply, move); }
    void setFlip(bool f) override { flip = f; }
    void dropPick() override { ++picks_dropped; }
    void dropTypedMove() override { ++typed_dropped; }
    void beginSessionPage() override { ImGui::TextUnformatted("Board"); }
    void drawBoardMessage() override {}
    void drawSessionBoard(float size, const BoardDecor& marks, bool moves) override {
        board_moves = moves;
        arrows      = marks.arrows.size();
        ImGui::Dummy(ImVec2(size, size));
    }
    void drawMoveField() override {}
    void moveKeys() override {}
    void drawBoardTabs() override { ++tabs_drawn; }
    void drawFairPlayBanner() override {}
    void analyse(bool on) override { analysing = on; }
    bool analysisKey() override { return false; }

    // The Training page and its day's review.
    const TrainingSettings& trainingSettings() override { return settings_; }
    void setTrainingSettings(const TrainingSettings&) override {}
    void showTrainingPage(TrainingPart part) override { training_part = part; }
    bool trainingShown() const override { return training_part.has_value(); }
    void setEnterStartsPuzzles(bool puzzles) override { enter_puzzles = puzzles; }
    void reviewOnly(ReviewKind) override {}
    bool reviewRunning() const override { return false; }
    bool nextReview() override { return false; }
    void stopReview() override { ++review_stopped; }
    void drawReviewNext(bool) override {}
    std::string paletteQuery() const override { return palette_query; }

    // The user's mistakes; the file dialogs.
    std::map<std::string, std::size_t> mistakeKinds(uint32_t) override { return {}; }
    std::vector<const MistakeExercise*> mistakeExercises() override { return {}; }
    void choosePuzzleFile() override { ++file_dialogs; }

    // The user's Lichess account, its link; fair play.
    const lichess::Account* lichessAccount() const override { return own ? &*own : nullptr; }
    bool lichessLinking() const override { return false; }
    const lichess::Failure& lichessLinkError() const override { return link_error_; }
    void startLichessLink(std::vector<std::string> scopes, std::string) override { links.push_back(std::move(scopes)); }
    std::string scopeAsked() const override { return {}; }
    void askScope(const std::string&) override {}
    void dropScopeAsk() override {}
    const lichess::Profile* lichessProfile() const override { return nullptr; }
    void askLichessProfile() override {}
    bool liveGameOn() const override { return live_game; }

    // The repairs (#146): the account the test links, the hosts' pauses it sets, the fixes the program was given.
    LichessAccess lichessAccess(const std::string& needs) const override {
        LichessAccess a;
        a.linked = own.has_value();
        if (own) a.scopes = own->scopes;
        a.needs = needs;
        return a;
    }
    std::chrono::milliseconds pausedFor(const std::string& host) const override {
        const auto it = pauses.find(host);
        return it == pauses.end() ? std::chrono::milliseconds(0) : it->second;
    }
    void repair(const Fix& fix) override { repairs.push_back(fix); }

    // context::Pieces, context::GamesOnBoard ("Your puzzles", #155)
    const PieceAtlas& pieces() const override { return atlas_; }
    void openDatabaseGame(const std::string&, const std::string&, const fs::path&, const std::string&, uint64_t,
                          int) override {}
    void openGameOnBoard(ReplayGame g, int at, std::string title) override {
        opened.push_back({std::move(g), at, std::move(title)});
    }

    // What the module was told, and what the test sets.
    int frame_ = 0;
    std::vector<std::string> toasts;
    std::string palette_query;         // what the command palette has typed
    BoardTaken before{true, true, 3};  // the Board before a series: a game put aside, Black below, the Tree's tab
    int taken = 0, board_page = 0, picks_dropped = 0, typed_dropped = 0, tabs_drawn = 0;
    std::string board_title;
    bool board_tree = false, board_moves = false, flip = false, analysing = false;
    std::size_t arrows = 0;
    ReplayGame game;
    int ply = 0;
    std::vector<std::pair<BoardTaken, bool>> given_back;
    std::vector<BoardTaken> left;
    std::optional<TrainingPart> training_part;
    int review_stopped = 0, file_dialogs = 0;
    bool enter_puzzles = false;
    std::vector<std::vector<std::string>> links;
    std::optional<lichess::Account> own;
    bool live_game = false;
    std::map<std::string, std::chrono::milliseconds> pauses;
    std::vector<Fix> repairs;
    struct Opened {
        ReplayGame game;
        int ply = 0;
        std::string title;
    };
    std::vector<Opened> opened;  // games opened on the Board

   private:
    PieceAtlas atlas_;  // no textures: the boards are drawn without pieces
    fs::path profile_;
    JobGroup jobs_;
    fcg::test::NoonClock clock_;
    DatabaseShelf shelf_;  // after its jobs: gone before them
    TrainingSettings settings_;
    lichess::Failure link_error_;
};

// An ImGui context of the test's own, without a window: a frame draws a page of the module, a key pressed before it
// (and let go after it, in a frame of its own: Dear ImGui takes one change of a key a frame).
class Frames {
   public:
    Frames() : context_(ImGui::CreateContext()) {
        auto& io = ImGui::GetIO();
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(1280, 900);
        io.DeltaTime   = 1.0f / 60.0f;
        // On macOS Dear ImGui swaps Ctrl and Cmd by default: the Ctrl the tests send is meant as Ctrl.
        io.ConfigMacOSXBehaviors = false;
    }
    ~Frames() { ImGui::DestroyContext(context_); }
    Frames(const Frames&)            = delete;
    Frames& operator=(const Frames&) = delete;

    void draw(FakeApp& app, const std::function<void()>& page, ImGuiKey key = ImGuiKey_None, bool ctrl = false) {
        if (ctrl) ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
        if (key != ImGuiKey_None) ImGui::GetIO().AddKeyEvent(key, true);
        frame(app, page);
        if (key != ImGuiKey_None) {
            ImGui::GetIO().AddKeyEvent(key, false);
            if (ctrl) ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
            frame(app, page);
        }
    }

   private:
    static void frame(FakeApp& app, const std::function<void()>& page) {
        ++app.frame_;
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("page", nullptr, ImGuiWindowFlags_NoDecoration);
        page();
        ImGui::End();
        ImGui::Render();
    }
    ImGuiContext* context_;
};

// A move that does not mate: Lichess takes any mate as the solution.
bool mates(const chess::Board& board, chess::Move move) {
    auto after = board;
    after.makeMove(move);
    chess::Movelist replies;
    chess::movegen::legalmoves(replies, after);
    return replies.empty() && after.inCheck();
}

// A position of a random game of our own, its side to move having another move than `solution` that does not mate:
// the game's moves, the board, the solution.
struct Made {
    std::vector<chess::Move> moves;  // from the start, the last one the opponent's
    chess::Board board;              // after them
    chess::Move solution;
};
Made madePosition(std::mt19937& rng) {
    for (;;) {
        Made made;
        bool over = false;
        for (int ply = 0, plies = 12 + static_cast<int>(rng() % 30); ply < plies; ++ply) {
            chess::Movelist moves;
            chess::movegen::legalmoves(moves, made.board);
            if (moves.empty()) {
                over = true;
                break;
            }
            const auto m = moves[static_cast<int>(rng() % static_cast<uint32_t>(moves.size()))];
            made.moves.push_back(m);
            made.board.makeMove(m);
        }
        if (over) continue;
        chess::Movelist moves;
        chess::movegen::legalmoves(moves, made.board);
        if (moves.size() < 2) continue;
        made.solution = moves[static_cast<int>(rng() % static_cast<uint32_t>(moves.size()))];
        if (mates(made.board, made.solution)) continue;
        const bool other = std::any_of(moves.begin(), moves.end(), [&](const chess::Move& m) {
            return m != made.solution && !mates(made.board, m);
        });
        if (other) return made;
    }
}

constexpr char DIGITS[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

// Puzzles of our own for the database: the position before the opponent's move, the move, then a solution of one move;
// rated about 1500, where a new player's rating starts.
std::vector<study::Puzzle> madePuzzles(std::size_t n, uint32_t seed) {
    std::mt19937 rng(seed);
    std::vector<study::Puzzle> out;
    std::set<std::string> ids;
    while (out.size() < n) {
        const auto made = madePosition(rng);
        chess::Board before;
        for (std::size_t i = 0; i + 1 < made.moves.size(); ++i) before.makeMove(made.moves[i]);
        study::Puzzle p;
        p.fen   = before.getFen();
        p.moves = {chess::uci::moveToUci(made.moves.back()), chess::uci::moveToUci(made.solution)};
        for (int i = 0; i < 5; ++i) p.id += DIGITS[rng() % 62];
        if (!ids.insert(p.id).second) continue;
        for (int i = 0; i < 8; ++i) p.game += DIGITS[rng() % 62];
        p.rating     = 1450 + static_cast<int>(rng() % 100);
        p.deviation  = 75;
        p.popularity = 90;
        p.themes     = {"fork", "short"};
        out.push_back(std::move(p));
    }
    return out;
}

// A zstd frame of raw blocks, as the format allows: what a test writes without a compressor.
std::string rawFrame(std::string_view text) {
    std::string out;
    const auto put32 = [&](uint32_t v) {
        for (int i = 0; i < 4; ++i) out += static_cast<char>((v >> (8 * i)) & 0xFF);
    };
    put32(0xFD2FB528);
    out += static_cast<char>(0xA0);  // its content's size on 4 bytes, a single segment
    put32(static_cast<uint32_t>(text.size()));
    constexpr std::size_t BLOCK = 1 << 17;
    for (std::size_t at = 0;;) {
        const auto n      = std::min(BLOCK, text.size() - at);
        const bool last   = at + n >= text.size();
        const auto header = (last ? 1u : 0u) | (static_cast<uint32_t>(n) << 3);  // a raw block
        out += static_cast<char>(header & 0xFF);
        out += static_cast<char>((header >> 8) & 0xFF);
        out += static_cast<char>((header >> 16) & 0xFF);
        out.append(text.substr(at, n));
        at += n;
        if (last) return out;
    }
}

// Lichess's puzzle database of these puzzles, as database.lichess.org writes it.
std::string database(const std::vector<study::Puzzle>& all) {
    std::string text =
        "PuzzleId,FEN,Moves,Rating,RatingDeviation,Popularity,NbPlays,Themes,GameUrl,OpeningTags,DailyDate\n";
    for (const auto& p : all) {
        std::string openings;
        for (const auto& o : p.openings) openings += (openings.empty() ? "" : " ") + o;
        text += fmt::format("{},{},{} {},{},{},{},{},fork short,{},{},\n", p.id, p.fen, p.moves[0], p.moves[1],
                            p.rating, p.deviation, p.popularity, 500, p.gameUrl(), openings);
    }
    return rawFrame(text);
}

// The move `uci` at the Board's position; a move there other than `uci` that does not mate.
chess::Move moveAt(const FakeApp& app, const std::string& uci) {
    return chess::uci::uciToMove(boardAt(app.game, false, app.ply), uci);
}
chess::Move wrongMove(const FakeApp& app, const std::string& uci) {
    const auto board = boardAt(app.game, false, app.ply);
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    for (const auto m : moves)
        if (chess::uci::moveToUci(m) != uci && !mates(board, m)) return m;
    return chess::Move::NO_MOVE;
}

std::string reply(int status, const std::string& body) {
    return fmt::format(
        "HTTP/1.1 {} X\r\nContent-Type: application/json\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{}", status,
        body.size(), body);
}

// Lichess on this machine, for the user's token: a batch of two puzzles of our own a theme, one of them in two themes'
// batches ("mix" and "fork", as Lichess gives again a puzzle it was not told of), its results taken in one request, or
// refused as a revoked token's while the test says so; the last 30 days by theme. Every name invented.
class FakeLichess {
   public:
    FakeLichess() : server_(0, [this](const std::string& head, net::TcpConnection& c) { serve(head, c); }) {
        const auto base    = fmt::format("http://127.0.0.1:{}", server_.port());
        lichess::servers() = lichess::Servers{base, base + "/tb", base + "/explorer", base + "/engine"};
    }
    ~FakeLichess() { lichess::servers() = lichess::Servers{}; }
    FakeLichess(const FakeLichess&)            = delete;
    FakeLichess& operator=(const FakeLichess&) = delete;

    struct Seen {
        std::string method, path, authorization, body;
    };

    [[nodiscard]] bool ok() const { return server_.ok(); }
    [[nodiscard]] std::vector<Seen> seen(const std::string& method, const std::string& prefix) {
        std::lock_guard lock(mutex_);
        std::vector<Seen> out;
        for (const auto& s : seen_)
            if (s.method == method && s.path.rfind(prefix, 0) == 0) out.push_back(s);
        return out;
    }
    void refuse(bool refused) { refuseWith(refused ? 401 : 0); }
    // The status the answers are refused with (0: taken), Lichess refusing the token, in trouble or asking a pause.
    void refuseWith(int status) {
        std::lock_guard lock(mutex_);
        refused_ = status;
    }

   private:
    // A batch as the API gives one: each puzzle's game in SAN up to the opponent's move, its solution in UCI.
    std::string batch(uint32_t seed) {
        std::mt19937 rng(seed);
        auto puzzles = nlohmann::json::array();
        for (int i = 0; i < 2; ++i) {
            const auto made = madePosition(rng);
            chess::Board board;
            std::string pgn;
            for (const auto m : made.moves) {
                pgn += (pgn.empty() ? "" : " ") + chess::uci::moveToSan(board, m);
                board.makeMove(m);
            }
            const auto id = fmt::format("pz{:03}", seed + static_cast<uint32_t>(i));
            puzzles.push_back({{"game",
                                {{"id", "Gm" + id + "x"},
                                 {"perf", {{"key", "rapid"}, {"name", "Rapid"}}},
                                 {"rated", true},
                                 {"players",
                                  {{{"name", "Player_A"}, {"id", "player_a"}, {"color", "white"}, {"rating", 1600}},
                                   {{"name", "Player_B"}, {"id", "player_b"}, {"color", "black"}, {"rating", 1620}}}},
                                 {"pgn", pgn},
                                 {"clock", "10+0"}}},
                               {"puzzle",
                                {{"id", id},
                                 {"rating", 1900 + i},
                                 {"plays", 1234},
                                 {"solution", {chess::uci::moveToUci(made.solution)}},
                                 {"themes", {"fork", "short"}},
                                 {"initialPly", static_cast<int>(made.moves.size()) - 1}}}});
        }
        return nlohmann::json{{"puzzles", puzzles}, {"glicko", {{"rating", 1905.4}, {"deviation", 62.1}}}}.dump();
    }
    void serve(const std::string& head, net::TcpConnection& c) {
        Seen s;
        s.method        = head.substr(0, head.find(' '));
        s.body          = requestBody(head, c);
        s.path          = requestPath(head);
        s.authorization = httpHeader(head, "Authorization").value_or("");
        int refused     = 0;
        {
            std::lock_guard lock(mutex_);
            seen_.push_back(s);
            refused = refused_;
        }
        if (s.path.rfind("/api/puzzle/dashboard/", 0) == 0) {
            c.sendAll(reply(200, R"({"days": 30, "global": {"nb": 40, "firstWins": 30},
                "themes": {"fork": {"results": {"nb": 12, "firstWins": 9}}}})"));
        } else if (s.path.rfind("/api/puzzle/batch/", 0) == 0 && s.method == "GET") {
            const auto theme = s.path.substr(18, s.path.find('?') - 18);
            c.sendAll(reply(200, batch(theme == "mix" ? 100 : theme == "fork" ? 101 : 300)));
        } else if (s.path.rfind("/api/puzzle/batch/", 0) == 0 && s.method == "POST") {
            if (refused == 401)
                c.sendAll(reply(401, R"({"error": "No such token"})"));
            else if (refused != 0)
                c.sendAll(reply(refused, "{}"));
            else
                c.sendAll(reply(200, R"({"puzzles": [], "glicko": {"rating": 1911.6, "deviation": 61.0}})"));
        } else {
            c.sendAll(reply(404, R"({"error": "Not found"})"));
        }
    }

    std::mutex mutex_;
    std::vector<Seen> seen_;
    int refused_ = 0;
    ScriptedServer server_;  // last: stopped first, its threads using what is above
};

// The user's account, linked with the puzzles' permissions.
lichess::Account puzzleAccount() {
    lichess::Account account;
    account.username = "RS_Sample";
    account.token    = "tok-puzzles";
    account.scopes   = {lichess::SCOPE_PUZZLE_READ, lichess::SCOPE_PUZZLE_WRITE};
    return account;
}

// The Board page, drawn by the series while it holds the Board, as App's hook does (App::drawBoardSession()).
std::function<void()> boardPage(PuzzlesPage& page) {
    return [&page] {
        if (page.onBoard()) page.drawSessionPage();
    };
}

// The palette's labels.
std::vector<std::string> commands(PuzzlesPage& page) {
    std::vector<std::string> labels;
    page.addCommands([&](std::string label, std::string, std::function<void()>) { labels.push_back(std::move(label)); },
                     "Study");
    return labels;
}
bool has(const std::vector<std::string>& labels, const std::string& label) {
    return std::find(labels.begin(), labels.end(), label) != labels.end();
}

// The batches online as the profile keeps them (an empty object while there is none), and one of them.
nlohmann::json keptBatches(const fs::path& profile) {
    std::ifstream in(profile / "puzzles" / "batches.json", std::ios::binary);
    auto j = nlohmann::json::parse(in, nullptr, false);
    return j.is_object() ? j : nlohmann::json::object();
}
nlohmann::json keptBatch(const fs::path& profile, const std::string& angle = "mix") {
    const auto all = keptBatches(profile);
    for (const auto& b : all.value("batches", nlohmann::json::array()))
        if (b["angle"] == angle) return b;
    return nlohmann::json::object();
}

// The online choice (puzzles-online), then Enter on the Training page's Puzzles part: a batch asked for, its series
// started once it comes; its two puzzles answered, right then wrong, which completes the batch.
void solveBatch(FakeApp& app, PuzzlesPage& page, Frames& frames) {
    FocusWords words("puzzles-online");
    page.addFocusWords(words, "puzzles-online");
    REQUIRE(words.applied());
    CHECK(app.training_part == TrainingPart::Puzzles);
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Enter);
    REQUIRE(waitUntil([&] {
        page.poll();
        return page.onBoard();
    }));
    const auto* run = page.series();
    REQUIRE(run);
    CHECK(run->source == PuzzleRun::Source::Online);
    REQUIRE(run->total == 2);
    page.sessionMove(moveAt(app, run->puzzles[run->current].moves[1]));
    CHECK(run->phase == PuzzleRun::Phase::Right);
    frames.draw(app, boardPage(page), ImGuiKey_Enter);
    REQUIRE(run->phase == PuzzleRun::Phase::Asking);
    page.sessionMove(wrongMove(app, run->puzzles[run->current].moves[1]));
    CHECK(run->phase == PuzzleRun::Phase::Wrong);
}

}  // namespace

TEST_CASE("puzzles page: a series of the database on the Board, a right answer and a wrong one kept in the profile") {
    ScratchDir profile("puzzles-page");
    ScratchDir files("puzzles-page-files");
    const auto file = files / "lichess_db_puzzle.csv.zst";
    std::ofstream(file, std::ios::binary) << database(madePuzzles(12, 107));
    FakeApp app(profile);
    PuzzlesPage page(app);

    // Before the database: its download offered, no puzzle to start.
    CHECK_FALSE(page.storeState().ready);
    CHECK(has(commands(page), "Download Lichess's puzzles"));
    CHECK_FALSE(has(commands(page), "Puzzles: random"));
    // A file downloaded before, read into the store; then each theme's puzzles in the palette.
    page.startOffline(file.string());
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return page.storeState().ready;
        },
        60s));
    CHECK(page.storeState().puzzles == 12);
    const auto labels = commands(page);
    CHECK(has(labels, "Puzzles: random"));
    CHECK(has(labels, "Puzzles: Fork"));
    CHECK(has(labels, "Remove Lichess's puzzles…"));

    // A series, as its focus word starts it: the Board taken, the first puzzle set on it, from the solver's side.
    FocusWords words("puzzles-series");
    page.addFocusWords(words, "puzzles-series");
    REQUIRE(words.applied());
    REQUIRE(page.onBoard());
    CHECK(app.taken == 1);
    CHECK(app.board_title == "Puzzles · Random");
    CHECK(app.board_tree);
    const auto* run = page.series();
    REQUIRE(run);
    CHECK(run->source == PuzzleRun::Source::Offline);
    CHECK(run->total == 12);
    const auto first = run->puzzles[run->current];
    CHECK(app.game.start_fen == first.fen);
    REQUIRE(app.game.moves.size() == 1);  // the opponent's move, played
    CHECK(chess::uci::moveToUci(app.game.moves[0].move) == first.moves[0]);
    CHECK(app.ply == 1);
    CHECK(app.flip == (chess::Board(first.fen).sideToMove() == chess::Color::WHITE));
    CHECK(page.hidesAids());
    CHECK(std::string(page.guideTopic()) == guide::topics::Puzzles);
    Frames frames;
    frames.draw(app, boardPage(page));
    CHECK(app.board_moves);  // the question takes the user's moves
    CHECK(app.tabs_drawn == 0);

    // The right move: solved, won against the puzzle's rating, kept in the profile.
    page.sessionMove(moveAt(app, first.moves[1]));
    CHECK(run->phase == PuzzleRun::Phase::Right);
    CHECK(app.ply == 2);
    CHECK_FALSE(page.hidesAids());
    auto& record = page.puzzleRecord();
    REQUIRE(record.results.size() == 1);
    CHECK(record.results[0].id == first.id);
    CHECK(record.results[0].win);
    REQUIRE(record.rating);
    CHECK(record.rating->glicko.rating > 1500);
    frames.draw(app, boardPage(page));
    CHECK(app.tabs_drawn > 0);  // with the answer, the tree and the engine come back
    CHECK_FALSE(app.board_moves);

    // Enter: the next puzzle; a wrong move: missed, its card of the day's review back tomorrow.
    frames.draw(app, boardPage(page), ImGuiKey_Enter);
    REQUIRE(run->phase == PuzzleRun::Phase::Asking);
    const auto second = run->puzzles[run->current];
    CHECK(second.id != first.id);
    CHECK(app.game.start_fen == second.fen);
    const auto wrong = wrongMove(app, second.moves[1]);
    REQUIRE(wrong != chess::Move::NO_MOVE);
    page.sessionMove(wrong);
    CHECK(run->phase == PuzzleRun::Phase::Wrong);
    REQUIRE(record.results.size() == 2);
    CHECK(record.results[1].id == second.id);
    CHECK_FALSE(record.results[1].win);
    CHECK(record.cards.count(second.id) == 1);
    const auto due = page.reviewCount();
    CHECK(due.kind == ReviewKind::Puzzles);
    CHECK(due.due == 0);
    CHECK(due.tomorrow == 1);
    frames.draw(app, boardPage(page));
    CHECK(app.arrows == 1);  // the solution's arrow

    // What the profile keeps, read back: the rating, both results, the missed one's card.
    const auto kept = readPuzzleRecord(profile / "puzzles");
    REQUIRE(kept.rating);
    CHECK(kept.rating->glicko.rating == doctest::Approx(record.rating->glicko.rating));
    CHECK(kept.results == record.results);
    CHECK(kept.cards.count(second.id) == 1);
    CHECK(kept.seen.count(first.id) == 1);

    // Escape: the series ends; Escape again: back to the Training page, the Board given back as it was taken.
    frames.draw(app, boardPage(page), ImGuiKey_Escape);
    CHECK(run->phase == PuzzleRun::Phase::End);
    CHECK(run->stopped);
    app.enter_puzzles = true;  // a choice of theirs clicked before
    frames.draw(app, boardPage(page), ImGuiKey_Escape);
    CHECK_FALSE(page.onBoard());
    REQUIRE(app.given_back.size() == 1);
    CHECK(app.given_back[0].second);  // to the Training page
    CHECK(app.given_back[0].first.aside == app.before.aside);
    CHECK(app.given_back[0].first.flip == app.before.flip);
    CHECK(app.given_back[0].first.tab == app.before.tab);
    CHECK(app.review_stopped == 1);
    CHECK_FALSE(app.enter_puzzles);
    CHECK(app.left.empty());
}

TEST_CASE(
    "puzzles page: the ladder of hints, solved after the idea hard without a rating gain, missed after the piece") {
    ScratchDir profile("puzzles-hints");
    ScratchDir files("puzzles-hints-files");
    const auto file = files / "lichess_db_puzzle.csv.zst";
    std::ofstream(file, std::ios::binary) << database(madePuzzles(6, 209));
    FakeApp app(profile);
    PuzzlesPage page(app);
    page.startOffline(file.string());
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return page.storeState().ready;
        },
        60s));
    FocusWords words("puzzles-series");
    page.addFocusWords(words, "puzzles-series");
    REQUIRE(page.onBoard());
    const auto* run = page.series();
    REQUIRE(run);
    Frames frames;
    frames.draw(app, boardPage(page));
    CHECK(page.hintOffered());

    // The moment, then the idea, Alt+H after Alt+H (#209): its themes say a fork.
    page.puzzleHint();
    CHECK(run->ladder.shown == HINT_MOMENT);
    CHECK_FALSE(run->ladder.moment.empty());
    FocusWords two("puzzles-hint=2");
    page.addFocusWords(two, "puzzles-hint=2");
    REQUIRE(two.applied());
    CHECK(run->ladder.shown == HINT_IDEA);
    CHECK(run->ladder.idea.rfind("A fork", 0) == 0);
    CHECK(run->hinted == HINT_IDEA);
    frames.draw(app, boardPage(page));
    // Solved: kept as solved, with its hints, the rating left as it was.
    const auto first = run->puzzles[run->current];
    page.sessionMove(moveAt(app, first.moves[1]));
    CHECK(run->phase == PuzzleRun::Phase::Right);
    auto& record = page.puzzleRecord();
    REQUIRE(record.results.size() == 1);
    CHECK(record.results[0].win);
    CHECK(record.results[0].hints == HINT_IDEA);
    REQUIRE(record.rating);
    CHECK(record.rating->glicko.rating == doctest::Approx(1500));
    CHECK(record.cards.count(first.id) == 0);

    // The next one: up to the piece, then solved: missed, as the hint was before the ladder; its card for tomorrow.
    frames.draw(app, boardPage(page), ImGuiKey_Enter);
    REQUIRE(run->phase == PuzzleRun::Phase::Asking);
    CHECK(run->hinted == 0);
    for (int i = 0; i < 3; ++i) page.puzzleHint();
    CHECK(run->ladder.shown == HINT_PIECE);
    CHECK(run->ladder.ringShown());
    frames.draw(app, boardPage(page));
    const auto second = run->puzzles[run->current];
    page.sessionMove(moveAt(app, second.moves[1]));
    REQUIRE(record.results.size() == 2);
    CHECK_FALSE(record.results[1].win);
    CHECK(record.results[1].hints == HINT_PIECE);
    CHECK(record.cards.count(second.id) == 1);
    CHECK(record.rating->glicko.rating < 1500);
    // Read back from the profile.
    const auto kept = readPuzzleRecord(profile / "puzzles");
    CHECK(kept.results == record.results);
}

// The puzzle asked in a race played to its end: the solver's moves, the opponent's replies played by the page.
void solveAsked(FakeApp& app, PuzzlesPage& page, Frames& frames) {
    const auto* run = page.series();
    const auto id   = run->puzzles[run->current].id;
    while (page.series() == run && run->phase != PuzzleRun::Phase::End && run->puzzles[run->current].id == id) {
        if (run->phase == PuzzleRun::Phase::Asking) {
            page.sessionMove(moveAt(app, run->puzzles[run->current].moves[1 + run->step]));
        } else {
            REQUIRE(waitUntil([&] {
                frames.draw(app, boardPage(page));
                return run->phase != PuzzleRun::Phase::Reply;
            }));
        }
    }
}

TEST_CASE("puzzles page: a race against the clock, the next puzzle at once, the rating left alone, its record (#128)") {
    ScratchDir profile("puzzles-race");
    ScratchDir files("puzzles-race-files");
    const auto file = files / "lichess_db_puzzle.csv.zst";
    std::ofstream(file, std::ios::binary) << database(madePuzzles(30, 128));
    FakeApp app(profile);
    PuzzlesPage page(app);
    page.startOffline(file.string());
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return page.storeState().ready;
        },
        60s));
    const auto labels = commands(page);
    CHECK(has(labels, "Race: timed, 3 min"));
    CHECK(has(labels, "Race: no mistakes"));

    // Timed, 3 minutes, as its focus word starts it.
    FocusWords words("puzzles-race=timed-180");
    page.addFocusWords(words, "puzzles-race=timed-180");
    REQUIRE(words.applied());
    REQUIRE(page.onBoard());
    CHECK(app.board_title == "Puzzles · Timed, 3 min");
    const auto* run = page.series();
    REQUIRE(run);
    REQUIRE(run->race);
    CHECK(run->race->left == doctest::Approx(180).epsilon(0.01));
    CHECK_FALSE(run->record);
    CHECK(page.hidesAids());
    Frames frames;
    frames.draw(app, boardPage(page));

    // Solved: counted, the next puzzle asked at once.
    const auto first = run->puzzles[run->current];
    solveAsked(app, page, frames);
    CHECK(run->race->right == 1);
    CHECK(run->phase == PuzzleRun::Phase::Asking);
    const auto second = run->puzzles[run->current];
    CHECK(second.id != first.id);

    // Missed: ten seconds less, the next one at once, a card of the day's review; no result, no rating.
    page.sessionMove(wrongMove(app, second.moves[1]));
    CHECK(run->race->mistakes == 1);
    CHECK(run->race->left < 171);
    CHECK(run->phase == PuzzleRun::Phase::Asking);
    CHECK(run->puzzles[run->current].id != second.id);
    CHECK(page.puzzleRecord().cards.count(second.id) == 1);
    CHECK(page.puzzleRecord().results.empty());
    CHECK_FALSE(page.puzzleRecord().rating);
    CHECK(page.hidesAids());

    // Escape once asks, the race goes on; a second time stops it, its result kept.
    frames.draw(app, boardPage(page), ImGuiKey_Escape);
    CHECK(run->stop_asked);
    CHECK(run->phase == PuzzleRun::Phase::Asking);
    frames.draw(app, boardPage(page), ImGuiKey_Escape);
    CHECK(run->phase == PuzzleRun::Phase::End);
    CHECK(run->race->end == RaceState::End::Stopped);
    CHECK_FALSE(page.hidesAids());
    const auto kept = readRaceResults(profile / "puzzles");
    REQUIRE(kept.size() == 1);
    CHECK(kept[0].mode == "timed");
    CHECK(kept[0].seconds == 180);
    CHECK(kept[0].score == 1);
    CHECK(kept[0].puzzles == std::vector<std::string>{first.id, second.id});
    frames.draw(app, boardPage(page));

    // Enter: another, on the board taken once; the first one's score its record.
    frames.draw(app, boardPage(page), ImGuiKey_Enter);
    run = page.series();
    REQUIRE(run);
    REQUIRE(run->race);
    CHECK(run->record == 1);
    CHECK(run->phase == PuzzleRun::Phase::Asking);
    CHECK(app.taken == 1);

    // The time runs out while a puzzle is asked: cut, neither counted nor to review.
    const auto asked                        = run->puzzles[run->current];
    const_cast<PuzzleRun*>(run)->race->left = 0.001;
    REQUIRE(waitUntil([&] {
        page.poll();
        return run->phase == PuzzleRun::Phase::End;
    }));
    CHECK(run->race->end == RaceState::End::Time);
    REQUIRE(run->outcomes.size() == 1);
    CHECK(run->outcomes[0].cut);
    CHECK(page.puzzleRecord().cards.count(asked.id) == 0);
    CHECK(readRaceResults(profile / "puzzles").size() == 2);
    frames.draw(app, boardPage(page));

    // Escape: back to the Training page, the Board given back.
    frames.draw(app, boardPage(page), ImGuiKey_Escape);
    CHECK_FALSE(page.onBoard());
    REQUIRE(app.given_back.size() == 1);
}

TEST_CASE("puzzles page: No mistakes' one skip, its first mistake the end, the choice of the way kept (#128)") {
    ScratchDir profile("puzzles-streak");
    ScratchDir files("puzzles-streak-files");
    const auto file = files / "lichess_db_puzzle.csv.zst";
    std::ofstream(file, std::ios::binary) << database(madePuzzles(20, 129));
    FakeApp app(profile);
    PuzzlesPage page(app);
    page.startOffline(file.string());
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return page.storeState().ready;
        },
        60s));

    // Chosen on the Puzzles part, kept in the profile; Enter starts it there.
    FocusWords words("puzzles-how=no-mistakes");
    page.addFocusWords(words, "puzzles-how=no-mistakes");
    REQUIRE(words.applied());
    Frames frames;
    frames.draw(app, [&] { page.drawPart(); });
    CHECK(readPuzzleChoice(profile / "puzzles").how == "no-mistakes");
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Enter);
    REQUIRE(page.onBoard());
    const auto* run = page.series();
    REQUIRE(run->race);
    CHECK(run->race->rules.kind == RaceKind::NoMistakes);
    CHECK_FALSE(run->race->clock());

    // Space passes one puzzle, once.
    const auto skipped = run->puzzles[run->current];
    frames.draw(app, boardPage(page), ImGuiKey_Space);
    CHECK(run->race->skipped);
    REQUIRE(run->outcomes.size() == 1);
    CHECK(run->outcomes[0].skipped);
    CHECK(run->puzzles[run->current].id != skipped.id);
    const auto next = run->puzzles[run->current];
    frames.draw(app, boardPage(page), ImGuiKey_Space);
    CHECK(run->puzzles[run->current].id == next.id);  // used: Space does nothing

    // The first mistake ends it.
    page.sessionMove(wrongMove(app, next.moves[1]));
    CHECK(run->phase == PuzzleRun::Phase::End);
    CHECK(run->race->end == RaceState::End::Mistakes);
    CHECK(page.puzzleRecord().cards.count(next.id) == 1);
    CHECK(page.puzzleRecord().cards.count(skipped.id) == 0);
    frames.draw(app, boardPage(page));
}

// An environment variable for the time of a test case.
void setEnvironment(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}
struct EnvFor {
    const char* name;
    EnvFor(const char* n, const char* value) : name(n) { setEnvironment(n, value); }
    ~EnvFor() { setEnvironment(name, nullptr); }
};

// The exercise asked played to its end along its solution, the replies played by the page.
void solveExercise(FakeApp& app, PuzzlesPage& page, Frames& frames) {
    const auto* run = page.series();
    const auto at   = run->current;
    while (page.series() == run && run->current == at && run->phase != PuzzleRun::Phase::Right &&
           run->phase != PuzzleRun::Phase::End) {
        if (run->phase == PuzzleRun::Phase::Asking) {
            page.sessionMove(run->play->solution[run->step]);
        } else {
            REQUIRE(waitUntil([&] {
                frames.draw(app, boardPage(page));
                return run->phase != PuzzleRun::Phase::Reply;
            }));
        }
    }
    (void)app;
}

TEST_CASE("puzzles page: a collection solved in its order, its results kept with it, the engine judging (#128)") {
    const EnvFor analysis("FCG_MOCK_ANALYSIS", "1");
    ScratchDir profile("puzzles-collection");
    FakeApp app(profile);
    EngineEntry engine;
    engine.name     = "Mock";
    engine.cmd      = randomMover();
    engine.protocol = "uci";
    app.engine      = &engine;
    PuzzlesPage page(app);

    // A collection as the Collections part keeps it: a move to find (bm), a position without a solution, a game's
    // moves.
    Collection ours;
    ours.id          = "ours";
    ours.name        = "Ours";
    ours.format      = "EPD";
    ours.review      = true;
    ours.exercises   = readExercisesText(
                           "2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - bm Qg6; id \"first\";\n"
                           "4k3/8/8/8/8/8/8/3nK3 w - - 0 1\n",
                           "")
                           .exercises;
    const auto games = readExercisesText("[Event \"Scholar\"]\n\n1. e4 e5 2. Qh5 Nc6 3. Bc4 Nf6 4. Qxf7# *\n", "PGN");
    ours.exercises.push_back(games.exercises.at(0));
    ours.results.resize(ours.exercises.size());
    REQUIRE(ours.exercises.size() == 3);
    page.saveCollection(ours);
    CHECK(readCollections(profile / "puzzles" / "collections").size() == 1);

    // A series of it, from its first exercise: the position itself the question, from its side.
    page.chooseCollection("ours");
    REQUIRE(page.startCollection("ours"));
    const auto* run = page.series();
    REQUIRE(run);
    CHECK(run->source == PuzzleRun::Source::Collection);
    CHECK(run->total == 3);
    CHECK(app.board_title == "Puzzles · Ours");
    CHECK(app.game.moves.empty());  // no opponent's move first
    CHECK(app.ply == 0);
    Frames frames;
    frames.draw(app, boardPage(page));

    // bm: found, kept with the collection, no rating.
    page.sessionMove(moveAt(app, "g3g6"));
    CHECK(run->phase == PuzzleRun::Phase::Right);
    CHECK_FALSE(page.puzzleRecord().rating);
    REQUIRE(page.collection("ours"));
    CHECK(page.collection("ours")->results[0] == ExerciseResult{1, true, app.now()});
    CHECK(page.collection("ours")->next == 1);

    // No solution: the engine judges (the mock's best move, its first legal one, takes the knight). A move that leaves
    // it is not admitted, its card made (the collection asks for it); played again, the capture is.
    frames.draw(app, boardPage(page), ImGuiKey_Enter);
    REQUIRE(run->phase == PuzzleRun::Phase::Asking);
    page.sessionMove(moveAt(app, "e1f1"));
    CHECK(run->phase == PuzzleRun::Phase::Checking);
    REQUIRE(waitUntil([&] {
        page.poll();
        return run->phase != PuzzleRun::Phase::Checking;
    }));
    CHECK(run->phase == PuzzleRun::Phase::Wrong);
    CHECK(run->judged);
    CHECK_FALSE(run->admitted);
    CHECK(page.collection("ours")->results[1].tries == 1);
    CHECK_FALSE(page.collection("ours")->results[1].first_right);
    CHECK(page.collection("ours")->cards.count(1) == 1);
    CHECK(page.reviewCount().tomorrow == 1);  // in the day's review tomorrow, with the missed puzzles
    frames.draw(app, boardPage(page));
    frames.draw(app, boardPage(page), ImGuiKey_Enter);  // Retry
    REQUIRE(run->phase == PuzzleRun::Phase::Asking);
    page.sessionMove(moveAt(app, "e1d1"));
    REQUIRE(waitUntil([&] {
        page.poll();
        return run->phase != PuzzleRun::Phase::Checking;
    }));
    CHECK(run->phase == PuzzleRun::Phase::Right);
    CHECK(run->admitted);
    CHECK(page.collection("ours")->results[1].tries == 1);  // played again: not counted again

    // A game's moves: the opponent's replies played by the page, mate at the end.
    frames.draw(app, boardPage(page), ImGuiKey_Enter);
    REQUIRE(run->phase == PuzzleRun::Phase::Asking);
    solveExercise(app, page, frames);
    CHECK(run->phase == PuzzleRun::Phase::Right);
    CHECK(app.game.moves.size() == 7);
    CHECK(page.collection("ours")->next == 3);

    // What the profile keeps.
    const auto kept = readCollections(profile / "puzzles" / "collections");
    REQUIRE(kept.size() == 1);
    CHECK(kept[0].results[2].first_right);
    CHECK(kept[0].cards.count(1) == 1);
    CHECK(kept[0].next == 3);
    frames.draw(app, boardPage(page), ImGuiKey_Enter);
    CHECK(run->phase == PuzzleRun::Phase::End);
    frames.draw(app, boardPage(page));
}

// The Collections part's program too: the file dialogs answered by the test.
class FakeCollectionsApp final : public FakeApp, public CollectionsContext {
   public:
    using FakeApp::FakeApp;
    void chooseExerciseFile(std::function<void(const std::string&)> chosen) override {
        ++chosen_files;
        if (!file_to_choose.empty()) chosen(file_to_choose);
    }
    void saveExerciseFile(const std::string& suggested, const char* format, std::string text) override {
        saved.push_back({suggested, std::string(format), std::move(text)});
    }
    std::string file_to_choose;
    int chosen_files = 0;
    struct Saved {
        std::string name, format, text;
    };
    std::vector<Saved> saved;
};

TEST_CASE("collections page: a file read, its lines left out said, imported; again, its new positions only (#128)") {
    ScratchDir profile("collections-page");
    ScratchDir files("collections-page-files");
    const auto file = files / "ours.epd";
    std::ofstream(file) << "2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - bm Qg6; id \"one\";\n"
                           "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - bm Ke2; id \"two\";\n"
                           "4k3/8/8/8/8/8/8/3nK3 w - - id \"three\";\n";
    FakeCollectionsApp app(profile);
    PuzzlesPage puzzles(app);
    CollectionsPage page(app, puzzles);
    CHECK(page.part().place == TrainingPart::Collections);
    CHECK(CollectionsPage::exerciseFile(file));
    CHECK_FALSE(CollectionsPage::exerciseFile(files / "games.zst"));

    // Read in the background, as its focus word asks: what it read waits, the line left out said.
    const auto word = "collections-import=" + file.string();
    FocusWords words(word);
    page.addFocusWords(words, word);
    REQUIRE(words.applied());
    CHECK(app.training_part == TrainingPart::Collections);
    REQUIRE(waitUntil([&] {
        page.poll();
        return page.pending() != nullptr;
    }));
    CHECK(page.pending()->exercises.size() == 2);
    REQUIRE(page.pending()->refused.size() == 1);
    CHECK(page.pending()->refused[0].line == 2);
    CHECK(puzzles.collections().empty());  // nothing kept before Import

    // Enter imports it: a collection of the profile, named after its file, its misses not sent to review.
    Frames frames;
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Enter);
    REQUIRE(puzzles.collections().size() == 1);
    const auto id = puzzles.collections()[0].id;
    CHECK(puzzles.collections()[0].name == "ours");
    CHECK(puzzles.collections()[0].origin == "ours.epd");
    CHECK(puzzles.collections()[0].format == "EPD");
    CHECK_FALSE(puzzles.collections()[0].review);
    CHECK(puzzles.collections()[0].exercises.size() == 2);
    CHECK(readCollections(profile / "puzzles" / "collections").size() == 1);
    frames.draw(app, [&] { page.drawPart(); });

    // The line corrected, the file imported again: its new position goes into the same collection.
    std::ofstream(file) << "2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - bm Qg6; id \"one\";\n"
                           "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - bm e4; id \"two\";\n"
                           "4k3/8/8/8/8/8/8/3nK3 w - - id \"three\";\n";
    page.importFile(file);
    REQUIRE(waitUntil([&] {
        page.poll();
        return page.pending() != nullptr;
    }));
    CHECK(page.pending()->refused.empty());
    REQUIRE(page.keepPending());
    REQUIRE(puzzles.collections().size() == 1);
    CHECK(puzzles.collections()[0].exercises.size() == 3);
    CHECK(puzzles.collections()[0].results.size() == 3);

    // Ctrl+K: the part, the import, the collection itself.
    std::vector<std::string> labels;
    page.addCommands([&](std::string label, std::string, std::function<void()>) { labels.push_back(std::move(label)); },
                     "Study");
    CHECK(has(labels, "Collections"));
    CHECK(has(labels, "Import exercises…"));
    CHECK(has(labels, "Collection: ours"));

    // Exported as EPD: what the dialog gets reads back to the same exercises.
    REQUIRE(puzzles.collection(id));
    app.saveExerciseFile(id + ".epd", "EPD", collectionEpd(*puzzles.collection(id)));
    REQUIRE(app.saved.size() == 1);
    CHECK(readExercisesText(app.saved[0].text, "EPD").exercises.size() == 3);

    // Deleted, its file gone; Ctrl+Z gives it back.
    page.deleteCollection(id);
    CHECK(puzzles.collections().empty());
    CHECK(readCollections(profile / "puzzles" / "collections").empty());
    frames.draw(app, [&] { page.drawPart(); });
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Z, true);
    REQUIRE(puzzles.collections().size() == 1);
    CHECK(readCollections(profile / "puzzles" / "collections").size() == 1);
    CHECK_FALSE(page.undoDelete());  // once
}

TEST_CASE("collections page: a collection drawn from a database, its page, the missed ones solved, a game opened") {
    // #212: three exercises drawn from games of our own, two of them missed by the player; their database not here.
    ScratchDir profile("collections-drawn");
    const auto drawn = [](const char* fen, const char* best, const char* played, uint64_t id) {
        Exercise e;
        e.fen        = fen;
        e.name       = "Tester, Sam – Partner, Alex, 2026";
        e.best       = {best};
        e.game       = ExerciseGame{"/nowhere/Club.fcgdb", "Club", id,           18, "Tester, Sam",
                                    "Partner, Alex",       "Club", "2026.11.12", "*"};
        e.kind       = "wins";
        e.best_score = ExerciseScore{300, 0};
        e.next_score = ExerciseScore{20, 0};
        e.played     = played;
        e.solution   = {best};
        e.themes     = {"fork", "check"};
        return e;
    };
    Collection c;
    c.id        = "exercises-club";
    c.name      = "Exercises · Club";
    c.format    = "database";
    c.review    = true;
    c.exercises = {drawn("r1bqk2r/ppp2ppp/2n5/3n4/2BP4/5N2/PP1N1PPP/R2QK2R w KQkq - 0 10", "f3g5", "d1b3", 0),
                   drawn("6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 30", "a1a8", "a1a8", 1),
                   drawn("2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - 0 25", "g3g6", "e5f7", 2)};
    c.results.resize(3);
    REQUIRE(writeCollection(profile / "puzzles" / "collections", c));
    CHECK(missedInGames(c) == std::vector<std::size_t>{0, 2});

    FakeCollectionsApp app(profile);
    PuzzlesPage puzzles(app);
    CollectionsPage page(app, puzzles);
    // Its page, as its focus word opens it, drawn with its table; Esc back to the list, Enter on it again.
    FocusWords words("collections-open=1");
    page.addFocusWords(words, "collections-open=1");
    REQUIRE(words.applied());
    CHECK(page.shownCollection() == "exercises-club");
    CHECK(app.training_part == TrainingPart::Collections);
    Frames frames;
    frames.draw(app, [&] { page.drawPart(); });
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Escape);
    CHECK(page.shownCollection().empty());
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Enter);
    CHECK(page.shownCollection() == "exercises-club");
    CHECK_FALSE(puzzles.series());  // the Enter that opened it solves nothing

    // Only the missed, Solve · Enter: a series of those two, in their order.
    page.setOnlyMissed(true);
    frames.draw(app, [&] { page.drawPart(); });
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Enter);
    const auto* run = puzzles.series();
    REQUIRE(run);
    REQUIRE(run->places.size() == 2);
    CHECK(run->places[0].second == 0);
    CHECK(run->places[1].second == 2);

    // The game of an exercise whose database is not here: its position on the Board.
    page.openExerciseGame(c.exercises[0]);
    REQUIRE(app.opened.size() == 1);
    CHECK(app.opened[0].game.start_fen == c.exercises[0].fen);
    // Exported as PGN, its games not there: each its position and its solution.
    const auto pgn  = page.pgnOf(c);
    const auto read = readExercisesText(pgn, "PGN");
    REQUIRE(read.exercises.size() == 3);
    CHECK(read.exercises[1].lines == std::vector<std::vector<std::string>>{{"a1a8"}});
}

TEST_CASE("puzzles page: a Woodpecker set made, a cycle solved, the next aimed at half its time; no rating (#128)") {
    ScratchDir profile("puzzles-woodpecker");
    ScratchDir files("puzzles-woodpecker-files");
    auto made = madePuzzles(30, 130);
    for (std::size_t i = 0; i < made.size(); ++i) made[i].rating = 1300 + 10 * static_cast<int>(i % 12);
    const auto file = files / "lichess_db_puzzle.csv.zst";
    std::ofstream(file, std::ios::binary) << database(made);
    FakeApp app(profile);
    PuzzlesPage page(app);
    page.startOffline(file.string());
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return page.storeState().ready;
        },
        60s));

    // Woodpecker chosen, no set yet: the new set's form; Enter makes it (every theme, the proposed ratings, at most
    // 100) and starts its first cycle.
    FocusWords words("puzzles-how=woodpecker");
    page.addFocusWords(words, "puzzles-how=woodpecker");
    REQUIRE(words.applied());
    Frames frames;
    frames.draw(app, [&] { page.drawPart(); });
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Enter);
    REQUIRE(page.onBoard());
    REQUIRE(page.woodpeckerSets().size() == 1);
    auto* set       = &page.woodpeckerSets()[0];
    const auto size = set->size();
    CHECK(size == 30);  // every one in 1300 to 1600
    REQUIRE(set->current());
    CHECK(set->current()->target == 0);
    const auto* run = page.series();
    REQUIRE(run);
    CHECK(run->source == PuzzleRun::Source::Woodpecker);
    CHECK(run->total == size);

    // The first answered wrong: its solution shown, Enter goes on; then Escape pauses the cycle.
    page.sessionMove(wrongMove(app, run->puzzles[run->current].moves[1]));
    CHECK(run->phase == PuzzleRun::Phase::Wrong);
    CHECK(run->shown);
    CHECK(page.puzzleRecord().cards.empty());  // no review: the cycles review it
    CHECK_FALSE(page.puzzleRecord().rating);
    frames.draw(app, boardPage(page), ImGuiKey_Enter);
    REQUIRE(run->phase == PuzzleRun::Phase::Asking);
    frames.draw(app, boardPage(page), ImGuiKey_Escape);
    CHECK(run->phase == PuzzleRun::Phase::End);
    set = &page.woodpeckerSets()[0];
    REQUIRE(set->current());
    CHECK(set->current()->done == 1);
    frames.draw(app, boardPage(page));
    frames.draw(app, boardPage(page), ImGuiKey_Escape);  // back to the Training page
    CHECK_FALSE(page.onBoard());

    // Taken up where it stopped (its focus word, as Home's line does): the rest of the cycle, every one right.
    FocusWords again("puzzles-woodpecker");
    page.addFocusWords(again, "puzzles-woodpecker");
    REQUIRE(again.applied());
    run = page.series();
    REQUIRE(run);
    CHECK(run->total == size - 1);
    for (int answered = 0; run->phase != PuzzleRun::Phase::End; ++answered) {
        REQUIRE(answered <= static_cast<int>(size));
        // The puzzle asked, to its end: the solver's moves, the replies played by the page.
        for (int moves = 0; run->phase == PuzzleRun::Phase::Asking || run->phase == PuzzleRun::Phase::Reply; ++moves) {
            REQUIRE(moves < 20);
            if (run->phase == PuzzleRun::Phase::Asking)
                page.sessionMove(moveAt(app, run->puzzles[run->current].moves[1 + run->step]));
            else
                REQUIRE(waitUntil([&] {
                    frames.draw(app, boardPage(page));
                    return run->phase != PuzzleRun::Phase::Reply;
                }));
        }
        REQUIRE(run->phase == PuzzleRun::Phase::Right);
        frames.draw(app, boardPage(page), ImGuiKey_Enter);
    }
    set = &page.woodpeckerSets()[0];
    CHECK_FALSE(set->current());
    REQUIRE(set->cycles.size() == 1);
    CHECK(set->cycles[0].finished > 0);
    CHECK(set->cycles[0].rightCount() == size - 1);
    CHECK(set->cycles[0].sessions == 2);
    CHECK(nextCycleReady(*set) == set->cycles[0].finished + 2 * 24 * 3600);
    frames.draw(app, boardPage(page));

    // Kept in the profile; the next cycle aims at half the first one's time, never under 10 s a puzzle.
    const auto kept = readWoodpeckerSets(profile / "puzzles" / "woodpecker");
    REQUIRE(kept.size() == 1);
    CHECK(kept[0].cycles == set->cycles);
    frames.draw(app, boardPage(page), ImGuiKey_Enter);  // "Thursday, from Home": back to the page
    CHECK_FALSE(page.onBoard());
    REQUIRE(page.startWoodpecker(set->id));
    set = &page.woodpeckerSets()[0];
    REQUIRE(set->current());
    CHECK(set->current()->target == doctest::Approx(10.0 * size));
    CHECK(set->current()->order != set->cycles[0].order);
    CHECK_FALSE(page.puzzleRecord().rating);
}

TEST_CASE("puzzles page: a range of ratings (#121), its puzzles only, none to start when it has none, kept") {
    ScratchDir profile("puzzles-page-range");
    ScratchDir files("puzzles-page-range-files");
    auto puzzles = madePuzzles(12, 121);
    for (std::size_t i = 0; i < 4; ++i) puzzles[i].rating = 2010 + static_cast<int>(i);  // the others about 1500
    const auto file = files / "lichess_db_puzzle.csv.zst";
    std::ofstream(file, std::ios::binary) << database(puzzles);
    FakeApp app(profile);
    PuzzlesPage page(app);
    page.startOffline(file.string());
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return page.storeState().ready;
        },
        60s));

    // Ctrl+K: a range typed gives each theme's series in it.
    CHECK_FALSE(has(commands(page), "Puzzles: Fork · 2000-2100"));
    app.palette_query = "puzzles fork 2000-2100";
    const auto labels = commands(page);
    CHECK(has(labels, "Puzzles: Fork · 2000-2100"));
    CHECK(has(labels, "Puzzles: random · 2000-2100"));
    app.palette_query.clear();

    // A range of no puzzle, chosen as its focus word chooses it: once counted, none, and Enter starts nothing.
    Frames frames;
    const auto choose = [&](const std::string& word) {
        FocusWords words(word);
        page.addFocusWords(words, word);
        REQUIRE(words.applied());
        CHECK(app.training_part == TrainingPart::Puzzles);
        REQUIRE(waitUntil(
            [&] {
                frames.draw(app, [&] { page.drawPart(); });
                return page.rangeLeft().has_value();
            },
            10s));
    };
    choose("puzzles-range=2500-3000");
    CHECK(page.rangeLeft() == 0u);
    app.setEnterStartsPuzzles(true);
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Enter);
    CHECK_FALSE(page.onBoard());

    // A range of four: Enter starts a series of those four, a shorter one, and of them only.
    choose("puzzles-range=2000-2100");
    CHECK(page.rangeLeft() == 4u);
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Enter);
    REQUIRE(page.onBoard());
    CHECK(app.board_title == "Puzzles · Random · 2000–2100");
    const auto* run = page.series();
    REQUIRE(run);
    CHECK(run->total == 4);
    for (const auto& p : run->puzzles) CHECK((p.rating >= 2010 && p.rating <= 2013));

    // The choice kept for the next launch.
    const auto kept = readPuzzleChoice(profile / "puzzles");
    CHECK(kept.difficulty == PuzzleDifficulty::Range);
    CHECK(kept.low == 2000);
    CHECK(kept.high == 2100);
    CHECK(kept.theme.empty());
}

TEST_CASE("puzzles page: a batch of the Lichess account solved, its answers sent back in one request") {
    FakeLichess lichess;
    REQUIRE(lichess.ok());
    ScratchDir profile("puzzles-page-online");
    FakeApp app(profile);
    app.own = puzzleAccount();
    PuzzlesPage page(app);
    Frames frames;
    solveBatch(app, page, frames);

    // The batch asked for with the token, of the theme and the difficulty chosen.
    const auto asked = lichess.seen("GET", "/api/puzzle/batch/");
    REQUIRE(asked.size() == 1);
    CHECK(asked[0].path == "/api/puzzle/batch/mix?nb=50&difficulty=normal");
    CHECK(asked[0].authorization == "Bearer tok-puzzles");
    // Complete: its two answers sent in one request.
    REQUIRE(waitUntil([&] {
        page.poll();
        return keptBatches(profile).value("sent_status", "") == "accepted";
    }));
    const auto sent = lichess.seen("POST", "/api/puzzle/batch/mix");
    REQUIRE(sent.size() == 1);
    CHECK(sent[0].authorization == "Bearer tok-puzzles");
    const auto body = nlohmann::json::parse(sent[0].body);
    REQUIRE(body["solutions"].size() == 2);
    CHECK(body["solutions"][0]["win"] == true);
    CHECK(body["solutions"][1]["win"] == false);
    CHECK(body["solutions"][0]["rated"] == true);
    CHECK_FALSE(body.contains("nb"));  // no other batch with it: the user asks for it (#257)
    CHECK(keptBatches(profile)["sent_count"] == 2);
    CHECK(keptBatches(profile)["glicko"]["rating"] == 1911.6);
    const auto kept = keptBatch(profile);
    REQUIRE(kept["results"].size() == 2);
    CHECK(kept["results"][1]["sent"] == true);
    CHECK(kept["to_send"] == false);
    CHECK(page.onlineError().empty());
    for (int i = 0; i < 5; ++i) page.poll();
    CHECK(lichess.seen("GET", "/api/puzzle/batch/").size() == 1);
    // The answers are the user's too, online ones, without a RookStudio rating.
    const auto& record = page.puzzleRecord();
    REQUIRE(record.results.size() == 2);
    CHECK(record.results[0].online);
    CHECK_FALSE(record.rating);
    // Another game opened on the Board: the series left where it is, the Board as it was before it.
    page.sessionDropped();
    CHECK_FALSE(page.onBoard());
    REQUIRE(app.left.size() == 1);
    CHECK(app.left[0].tab == app.before.tab);
    CHECK(app.review_stopped == 1);
    CHECK(app.given_back.empty());
}

TEST_CASE("puzzles page: a token Lichess refuses, the batch's answers kept and sent again when the user asks") {
    FakeLichess lichess;
    REQUIRE(lichess.ok());
    lichess.refuse(true);
    ScratchDir profile("puzzles-page-refused");
    FakeApp app(profile);
    app.own = puzzleAccount();
    PuzzlesPage page(app);
    Frames frames;
    solveBatch(app, page, frames);

    // Refused: said, the answers kept in the profile, not taken, and not sent again by themselves.
    REQUIRE(waitUntil([&] {
        page.poll();
        return !page.onlineError().empty();
    }));
    for (int i = 0; i < 3; ++i) page.poll();
    auto kept = keptBatch(profile);
    CHECK(kept["results"].size() == 2);
    CHECK(kept["results"][0]["sent"] == false);
    CHECK(keptBatches(profile).value("sent_status", "") == "");
    CHECK(lichess.seen("POST", "/api/puzzle/batch/").size() == 1);
    // Lichess takes the token again; Enter on the Training page's Puzzles part, the batch chosen: its answers go.
    lichess.refuse(false);
    frames.draw(app, [&] { page.drawPart(); }, ImGuiKey_Enter);
    REQUIRE(waitUntil([&] {
        page.poll();
        return keptBatches(profile).value("sent_status", "") == "accepted";
    }));
    CHECK(lichess.seen("POST", "/api/puzzle/batch/").size() == 2);
    kept = keptBatch(profile);
    CHECK(keptBatches(profile)["sent_count"] == 2);
    CHECK(kept["results"][0]["sent"] == true);
}

TEST_CASE("puzzles page: a batch a theme side by side, left and taken up, its answers sent before its end (#257)") {
    FakeLichess lichess;
    REQUIRE(lichess.ok());
    ScratchDir profile("puzzles-page-batches");
    FakeApp app(profile);
    app.own = puzzleAccount();
    std::vector<std::pair<std::string, std::function<void()>>> offered;
    const auto run = [&](PuzzlesPage& page, const std::string& start) {
        offered.clear();
        page.addCommands(
            [&](std::string label, std::string, std::function<void()> f) { offered.emplace_back(label, f); }, "Study");
        const auto it =
            std::find_if(offered.begin(), offered.end(), [&](const auto& o) { return o.first.rfind(start, 0) == 0; });
        REQUIRE_MESSAGE(it != offered.end(), start);
        const auto label = it->first;
        it->second();
        return label;
    };
    const auto onBoard = [&](PuzzlesPage& page) {
        return waitUntil([&] {
            page.poll();
            return page.onBoard();
        });
    };
    const auto gets  = [&] { return lichess.seen("GET", "/api/puzzle/batch/").size(); };
    const auto posts = [&] { return lichess.seen("POST", "/api/puzzle/batch/"); };
    {
        PuzzlesPage page(app);
        Frames frames;
        // A batch at random, its first puzzle solved, then left for a batch of forks.
        CHECK(run(page, "Lichess puzzles: Random") == "Lichess puzzles: Random");
        REQUIRE(onBoard(page));
        page.sessionMove(moveAt(app, page.series()->puzzles[page.series()->current].moves[1]));
        page.sessionDropped();
        CHECK(run(page, "Lichess puzzles: Fork") == "Lichess puzzles: Fork");
        REQUIRE(onBoard(page));
        CHECK(gets() == 2);
        CHECK(lichess.seen("GET", "/api/puzzle/batch/fork").size() == 1);
        // The puzzle the first batch has too is left out.
        CHECK(page.series()->total == 1);
        CHECK(page.series()->angle == "fork");
        page.sessionDropped();
        CHECK(keptBatches(profile)["batches"].size() == 2);
        CHECK(posts().empty());  // nothing goes before its batch's end, or the user's word
        frames.draw(app, [&] { page.drawPart(); });
    }
    // The program closed and opened: both are there, the first one's answer kept, taken up without asking Lichess.
    PuzzlesPage page(app);
    Frames frames;
    CHECK(run(page, "Lichess puzzles: Random") == "Lichess puzzles: Random · 1 puzzle left");
    REQUIRE(page.onBoard());
    CHECK(page.series()->total == 1);
    CHECK(gets() == 2);
    page.sessionDropped();
    // Its one answer sent now: taken, the batch goes on.
    CHECK(run(page, "Send my") == "Send my 1 answer to Lichess");
    REQUIRE(waitUntil([&] {
        page.poll();
        return keptBatches(profile).value("sent_status", "") == "accepted";
    }));
    REQUIRE(posts().size() == 1);
    CHECK(posts()[0].path.rfind("/api/puzzle/batch/mix", 0) == 0);
    CHECK(nlohmann::json::parse(posts()[0].body)["solutions"].size() == 1);
    CHECK(keptBatch(profile)["results"][0]["sent"] == true);
    // Its last puzzle: that answer alone goes, and no other batch is asked for.
    run(page, "Lichess puzzles: Random");
    REQUIRE(page.onBoard());
    page.sessionMove(wrongMove(app, page.series()->puzzles[page.series()->current].moves[1]));
    REQUIRE(waitUntil([&] {
        page.poll();
        return posts().size() == 2 && keptBatch(profile)["results"][1]["sent"] == true;
    }));
    CHECK(nlohmann::json::parse(posts()[1].body)["solutions"].size() == 1);
    CHECK(gets() == 2);
    page.sessionDropped();
    frames.draw(app, [&] { page.drawPart(); });
    // Asked for again: another batch in its place, the forks' untouched.
    CHECK(run(page, "Lichess puzzles: Random") == "Lichess puzzles: Random");
    REQUIRE(onBoard(page));
    CHECK(gets() == 3);
    CHECK(keptBatch(profile)["results"].empty());
    CHECK(keptBatch(profile, "fork")["puzzles"].size() == 1);
}

TEST_CASE("puzzles page: a token refused offers Link Lichess again…, the answers sent once it is linked again (#146)") {
    FakeLichess lichess;
    REQUIRE(lichess.ok());
    lichess.refuse(true);
    ScratchDir profile("puzzles-page-relink");
    FakeApp app(profile);
    app.own = puzzleAccount();
    PuzzlesPage page(app);
    Frames frames;
    solveBatch(app, page, frames);

    // Refused (401): said as the Lichess page's cards say it, an error, with Link Lichess again…, which the program
    // carries out; the answers kept, not sent again by themselves meanwhile.
    REQUIRE(waitUntil([&] {
        page.poll();
        return page.onlineNotice().has_value();
    }));
    auto notice = *page.onlineNotice();
    CHECK(notice.level == Notice::Level::Error);
    CHECK(notice.text == "Lichess refused the token: it was revoked or has expired.");
    REQUIRE(notice.fixes.size() == 1);
    CHECK(notice.fixes[0].kind == Fix::Kind::LinkLichess);
    CHECK(notice.fixes[0].label == "Link Lichess again…");
    CHECK(notice.fixes[0].path.empty());  // the account has the puzzles' permissions
    frames.draw(app, [&] { page.drawPart(); });
    page.repair(notice.fixes[0]);
    REQUIRE(app.repairs.size() == 1);
    CHECK(app.repairs[0].kind == Fix::Kind::LinkLichess);
    for (int i = 0; i < 3; ++i) page.poll();
    CHECK(lichess.seen("POST", "/api/puzzle/batch/").size() == 1);
    CHECK(keptBatch(profile)["results"][1]["sent"] == false);

    // The account linked again, another token: the answers go by themselves, with it, and are taken.
    lichess.refuse(false);
    app.own->token = "tok-puzzles-again";
    REQUIRE(waitUntil([&] {
        page.poll();
        return keptBatches(profile).value("sent_status", "") == "accepted";
    }));
    const auto sent = lichess.seen("POST", "/api/puzzle/batch/");
    REQUIRE(sent.size() == 2);
    CHECK(sent[1].authorization == "Bearer tok-puzzles-again");
    CHECK_FALSE(page.onlineNotice());
    CHECK(app.repairs.size() == 1);
}

TEST_CASE("puzzles page: Lichess in trouble or its pause offer Try again, queued through the pause, sent once (#146)") {
    using namespace std::chrono_literals;
    FakeLichess lichess;
    REQUIRE(lichess.ok());
    HostGate::instance().setPause(50ms);  // the host's minute after a 429, short for the test
    lichess.refuseWith(503);
    ScratchDir profile("puzzles-page-retry");
    FakeApp app(profile);
    app.own = puzzleAccount();
    PuzzlesPage page(app);
    Frames frames;
    solveBatch(app, page, frames);
    const auto host = lichess::apiHost();
    const auto sent = [&] { return lichess.seen("POST", "/api/puzzle/batch/").size(); };

    // Lichess in trouble (503): the page's words, with Try again, the module's own: the answers sent again at once.
    REQUIRE(waitUntil([&] {
        page.poll();
        return page.onlineNotice().has_value();
    }));
    auto notice = *page.onlineNotice();
    CHECK(notice.level == Notice::Level::Warning);
    CHECK(notice.text == "Lichess answered 503");
    REQUIRE(notice.fixes.size() == 1);
    CHECK(notice.fixes[0].kind == Fix::Kind::RetryAfterPause);
    CHECK(notice.fixes[0].label == "Try again");
    REQUIRE(sent() == 1);
    lichess.refuseWith(429);
    page.repair(notice.fixes[0]);
    CHECK(app.repairs.empty());  // the module's own: not the program's
    REQUIRE(waitUntil([&] {
        page.poll();
        const auto n = page.onlineNotice();
        return sent() == 2 && n && n->text == "Lichess asked for a pause after too many requests.";
    }));

    // Its pause (429), counted down on Try again; a click queues it and nothing is sent before its end.
    app.pauses[host] = 42s;
    notice           = *page.onlineNotice();
    CHECK(notice.level == Notice::Level::Warning);
    REQUIRE(notice.fixes.size() == 1);
    CHECK(notice.fixes[0].label == "Try again in 0:42");
    frames.draw(app, [&] { page.drawPart(); });
    page.repair(notice.fixes[0]);
    page.repair(notice.fixes[0]);  // a second click: still once
    notice = *page.onlineNotice();
    REQUIRE(notice.fixes.size() == 1);
    CHECK(notice.fixes[0].label == "Asks again in 0:42");
    CHECK(notice.fixes[0].disabled);
    const auto until = std::chrono::steady_clock::now() + 300ms;
    while (std::chrono::steady_clock::now() < until) page.poll();
    CHECK(sent() == 2);
    // The pause over: sent once, and taken.
    app.pauses[host] = 0ms;
    lichess.refuseWith(0);
    REQUIRE(waitUntil([&] {
        page.poll();
        return keptBatches(profile).value("sent_status", "") == "accepted";
    }));
    for (int i = 0; i < 20; ++i) page.poll();
    CHECK(sent() == 3);
    CHECK_FALSE(page.onlineNotice());
    CHECK(app.repairs.empty());
}

TEST_CASE(
    "puzzles page: Your puzzles from the results kept, its period and its lists, a theme chosen and kept (#155)") {
    ScratchDir profile("puzzles-dashboard");
    FakeApp app(profile);
    const auto folder  = profile / "puzzles";
    const int64_t now  = app.now();  // noon: the training day began at 4 this morning
    const auto puzzles = madePuzzles(1, 155);
    const auto answer  = [&](std::string id, int64_t at, bool win, std::vector<std::string> themes) {
        PuzzleResult r;
        r.id     = std::move(id);
        r.at     = at;
        r.win    = win;
        r.rating = 1500;
        r.themes = std::move(themes);
        r.ms     = 30000;
        r.before = 1500;
        r.after  = 1500 + (win ? 5 : -5);
        r.fen    = puzzles[0].fen;
        r.moves  = puzzles[0].moves;
        r.game   = puzzles[0].game;
        appendPuzzleResult(folder, r);
    };
    for (int i = 0; i < 10; ++i) answer(fmt::format("f{}", i), now - i * 3600, i != 0, {"fork", "short"});  // 9 of 10
    for (int i = 0; i < 8; ++i) answer(fmt::format("p{}", i), now - 2 * 86400 - i, i < 2, {"pin"});         // 2 of 8
    answer("old", now - 60 * 86400, true, {"skewer"});  // in 90 days, not in 30
    PuzzlesPage page(app);
    Frames frames;
    page.poll();
    frames.draw(app, [&] { page.drawPart(); });

    auto& dashboard    = page.dashboard();
    const auto& record = page.puzzleRecord();
    CHECK(dashboard.period() == StatsPeriod::Month);  // the one shown first
    const auto& month = dashboard.stats(record);
    CHECK(month.played == 18);
    CHECK(month.won == 11);
    CHECK(month.performance);
    const auto ranked = rankLines(month.themes, 1500, true);
    REQUIRE(ranked.work.size() == 1);
    CHECK(ranked.work[0].key == "pin");
    REQUIRE(ranked.strong.size() == 1);
    CHECK(ranked.strong[0].key == "fork");  // "short" says no motif
    CHECK(dashboard.weakestTheme(record, 1500) == "pin");
    CHECK(has(commands(page), "Puzzles: your figures"));
    dashboard.setPeriod(StatsPeriod::Quarter);
    CHECK(dashboard.stats(record).played == 19);
    dashboard.setPeriod(StatsPeriod::Today);
    CHECK(dashboard.stats(record).played == 9);  // the one answered at 3 this morning belongs to yesterday

    // A theme of a list chosen: the next series', the block's difficulty and way kept; the card's choices kept too.
    page.dashboardAsked({.choose = "pin"});
    CHECK(app.enter_puzzles);
    dashboard.setByOpening(true);
    frames.draw(app, [&] { page.drawPart(); });
    const auto kept = readPuzzleChoice(folder);
    CHECK(kept.theme == "pin");
    CHECK(kept.period == "today");
    CHECK(kept.by_opening);
    PuzzlesPage again(app);
    again.poll();
    CHECK(again.dashboard().period() == StatsPeriod::Today);
    CHECK(again.dashboard().byOpening());

    // Every part of the card drawn, as its focus word opens it: the table, the history, its last miss shown.
    FocusWords words("puzzles-dashboard=30,table,history,open");
    page.addFocusWords(words, "puzzles-dashboard=30,table,history,open");
    REQUIRE(words.applied());
    CHECK(app.training_part == TrainingPart::Puzzles);
    CHECK(dashboard.period() == StatsPeriod::Month);
    frames.draw(app, [&] { page.drawPart(); });
    CHECK(dashboard.puzzleOf(record, 0));  // f0, missed at noon: its puzzle kept with it
}

TEST_CASE("puzzles page: a puzzle of Your puzzles played again without counting, or opened on the Board (#155)") {
    ScratchDir profile("puzzles-dashboard-replay");
    FakeApp app(profile);
    const auto puzzle = madePuzzles(1, 156)[0];
    PuzzlesPage page(app);
    page.poll();
    // Not while the user plays a live game.
    app.live_game = true;
    page.dashboardAsked({.replay = puzzle});
    CHECK_FALSE(page.onBoard());
    app.live_game = false;
    page.dashboardAsked({.replay = puzzle});
    REQUIRE(page.onBoard());
    const auto* run = page.series();
    REQUIRE(run);
    CHECK(run->practice);
    CHECK(run->replay);
    page.sessionMove(moveAt(app, puzzle.moves[1]));
    CHECK(run->phase == PuzzleRun::Phase::Right);
    Frames frames;
    frames.draw(app, boardPage(page), ImGuiKey_Enter);  // none left: back to the Training page
    CHECK_FALSE(page.onBoard());
    REQUIRE_FALSE(app.given_back.empty());
    CHECK(app.given_back.back().second);
    CHECK(page.puzzleRecord().results.empty());  // nothing counted
    CHECK_FALSE(fs::exists(profile / "puzzles" / "results.jsonl"));

    // Opened on the Board after the opponent's move, the solution after it, the engine on.
    page.dashboardAsked({.analyse = puzzle});
    REQUIRE(app.opened.size() == 1);
    CHECK(app.opened[0].ply == 1);
    CHECK(app.opened[0].game.moves.size() == puzzle.moves.size());
    CHECK(app.analysing);
}

TEST_CASE(
    "puzzles page: the answers from before found once in the database, their openings and positions kept (#155)") {
    ScratchDir profile("puzzles-dashboard-past");
    ScratchDir files("puzzles-dashboard-past-files");
    auto all = madePuzzles(12, 157);
    for (int i = 0; i < 3; ++i)
        all[static_cast<std::size_t>(i)].openings = {"Italian_Game", "Italian_Game_Two_Knights"};
    const auto file = files / "lichess_db_puzzle.csv.zst";
    std::ofstream(file, std::ios::binary) << database(all);
    FakeApp app(profile);
    const int64_t now = app.now();
    // Answers written before results kept their puzzle: an id and its themes, no position; one the database lacks.
    for (std::size_t i = 0; i < 6; ++i) {
        PuzzleResult r;
        r.id     = all[i].id;
        r.at     = now - static_cast<int64_t>(i);
        r.win    = i % 2 == 0;
        r.rating = all[i].rating;
        r.themes = {"fork"};
        appendPuzzleResult(profile / "puzzles", r);
    }
    PuzzleResult gone;
    gone.id     = "zzzzz";
    gone.at     = now;
    gone.rating = 1500;
    gone.themes = {"pin"};
    appendPuzzleResult(profile / "puzzles", gone);
    PuzzlesPage page(app);
    page.startOffline(file.string());
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return page.storeState().ready;
        },
        60s));
    Frames frames;
    auto& dashboard = page.dashboard();
    frames.draw(app, [&] { page.drawPart(); });
    CHECK_FALSE(dashboard.searching());  // by theme, the history folded: nothing needed yet
    dashboard.setByOpening(true);
    frames.draw(app, [&] { page.drawPart(); });
    CHECK(dashboard.searching());
    REQUIRE(waitUntil(
        [&] {
            page.poll();
            return !dashboard.searching();
        },
        60s));
    const auto& past = dashboard.past();
    CHECK(past.size() == 7);
    CHECK(past.at(all[0].id).openings == all[0].openings);
    CHECK(past.at(all[4].id).fen == all[4].fen);
    CHECK(past.at(all[4].id).moves == all[4].moves);
    CHECK(past.at("zzzzz") == PastPuzzle{});  // not in it: not looked for again
    CHECK(readPastPuzzles(profile / "puzzles") == past);
    const auto& record = page.puzzleRecord();
    const auto& s      = dashboard.stats(record);
    REQUIRE_FALSE(s.openings.empty());
    CHECK(s.openings[0].key == "Italian_Game");
    CHECK(s.openings[0].tried == 3);
    CHECK(s.without_opening == 4);
    CHECK(dashboard.puzzleOf(record, 4));
    CHECK_FALSE(dashboard.puzzleOf(record, 6));

    // Another session: nothing left to look for.
    frames.draw(app, [&] { page.drawPart(); });  // the choice saved: by opening
    PuzzlesPage again(app);
    REQUIRE(waitUntil(
        [&] {
            again.poll();
            return again.storeState().ready;
        },
        60s));
    frames.draw(app, [&] { again.drawPart(); });
    CHECK(again.dashboard().byOpening());
    CHECK_FALSE(again.dashboard().searching());
}
