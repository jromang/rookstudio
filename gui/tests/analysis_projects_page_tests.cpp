// The analysis projects' page (#200) against a program of the test's own: a project made from a position on its
// sheet, its tree grown by the mock engine, what the Board reads of the analyses kept, the focus word.

#include <doctest/doctest.hpp>

#include <cstdlib>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include <imgui.h>
#include <chess.hpp>

#include "analysis_projects_page.hpp"
#include "app_context.hpp"
#include "board_view.hpp"
#include "databases.hpp"
#include "focus_words.hpp"
#include "jobs.hpp"
#include "mock_engines.hpp"
#include "repertoires.hpp"
#include "test_support.hpp"

using namespace fcg;
namespace fs = std::filesystem;

namespace {

void setEnv(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}

struct ScopedEnv {
    const char* name;
    ScopedEnv(const char* n, const char* value) : name(n) { setEnv(n, value); }
    ~ScopedEnv() { setEnv(name, nullptr); }
};

class FakeApp final : public AnalysisProjectsContext {
   public:
    explicit FakeApp(const fs::path& profile) : profile_(profile), shelf_(jobs_, profile), repertoires_(profile) {
        EngineEntry e;
        e.name     = "mover";
        e.cmd      = fcg::test::randomMover();
        e.protocol = "uci";
        engines_.push_back(e);
    }

    // context::Program
    int frame() const override { return frame_; }
    double seconds() const override { return frame_ / 60.0; }
    bool shortcutPressed(int) const override { return false; }
    bool scripted() const override { return false; }
    fs::path profileDir() const override { return profile_; }
    DatabaseShelf& shelf() override { return shelf_; }
    void toast(const std::string&) override {}
    JobGroup& jobs() override { return jobs_; }
    // context::Pieces
    const PieceAtlas& pieces() const override { return atlas_; }
    // context::Engines
    const std::vector<EngineEntry>& engines() const override { return engines_; }
    const std::vector<BookEntry>& books() const override { return books_; }
    std::string tournamentTables() const override { return {}; }
    bool tournamentPlaysHere() const override { return false; }
    int freeCores() const override { return free_cores; }
    const EngineEntry* engineShown() const override { return nullptr; }
    void showEngineCard(std::optional<int>, bool) override {}
    // context::Openings
    RepertoireShelf& repertoires() override { return repertoires_; }
    bool measuredOn(const fs::path&) const override { return false; }
    void showOpeningsPage() override {}
    // context::BoardGame
    context::ShownGame shownGame() const override { return {game_, ply_, false, title_, std::nullopt, false, false}; }
    int treeDatabase() const override { return -1; }
    // context::BoardLines
    void lineOnBoard(const std::string& fen, const std::vector<chess::Move>& moves,
                     const std::vector<chess::Move>& line, const std::string&) override {
        lines.push_back({fen, moves, line});
    }
    void toAnalysisPage() override { ++shown; }
    // context::OfflineScores, context::ProjectsHost
    std::function<std::optional<double>(const chess::Board&)> offlineScores() const override { return {}; }
    std::string diskTablesPaths() override { return {}; }
    int diskTablesPieces() override { return 0; }
    bool diskTablesLocked() const override { return false; }
    std::vector<std::string> gamesInProgress() const override { return in_progress; }
    // context::ExerciseFiles, context::FairPlay, context::Palette
    void chooseExerciseFile(std::function<void(const std::string&)>) override {}
    void saveExerciseFile(const std::string& name, const char*, std::string text) override {
        saved.emplace_back(name, std::move(text));
    }
    bool liveGameOn() const override { return false; }
    std::string paletteQuery() const override { return {}; }

    struct Line {
        std::string fen;
        std::vector<chess::Move> moves, line;
    };
    std::vector<Line> lines;
    std::vector<std::pair<std::string, std::string>> saved;
    std::vector<std::string> in_progress;
    int shown      = 0;
    int free_cores = 0;  // none until a test gives some
    int frame_     = 0;
    ReplayGame game_;
    int ply_ = 0;
    std::string title_;

   private:
    fs::path profile_;
    JobGroup jobs_;
    DatabaseShelf shelf_;
    RepertoireShelf repertoires_;
    PieceAtlas atlas_;
    std::vector<EngineEntry> engines_;
    std::vector<BookEntry> books_;
};

class Frames {
   public:
    Frames() : context_(ImGui::CreateContext()) {
        auto& io = ImGui::GetIO();
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.IniFilename           = nullptr;
        io.DisplaySize           = ImVec2(1600, 1000);
        io.DeltaTime             = 1.0f / 60.0f;
        io.ConfigMacOSXBehaviors = false;
    }
    ~Frames() { ImGui::DestroyContext(context_); }
    Frames(const Frames&)            = delete;
    Frames& operator=(const Frames&) = delete;

    void draw(FakeApp& app, const std::function<void()>& page, ImGuiKey key = ImGuiKey_None) {
        if (key != ImGuiKey_None) ImGui::GetIO().AddKeyEvent(key, true);
        frame(app, page);
        if (key != ImGuiKey_None) {
            ImGui::GetIO().AddKeyEvent(key, false);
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

chess::Board after(std::initializer_list<const char*> moves) {
    chess::Board b;
    for (const auto* m : moves) b.makeMove(chess::uci::uciToMove(b, m));
    return b;
}

}  // namespace

TEST_CASE("analysis projects' page: a project from a position, grown by its engine, kept for the Board") {
    ScopedEnv env("FCG_MOCK_ANALYSIS", "1");
    fcg::test::ScratchDir profile("projects-page");
    FakeApp app(profile.path());
    Frames frames;
    AnalysisProjectsPage page(app);
    const auto draw = [&](ImGuiKey key = ImGuiKey_None) {
        page.poll();
        frames.draw(app, [&] { page.draw(); }, key);
    };
    draw();  // the empty page, its button to start from the Board's position
    CHECK(page.projects().projects().empty());

    const auto e4 = chess::uci::uciToMove(chess::Board(), "e2e4");
    page.newProjectFrom("", {e4});
    CHECK(app.shown == 1);
    draw();
    draw(ImGuiKey_Enter);  // Start
    const auto made = page.projects().projects();
    REQUIRE(made.size() == 1);
    CHECK(made[0].running);
    REQUIRE(made[0].roots.size() == 1);
    CHECK(made[0].roots[0].moves == std::vector<std::string>{"e2e4"});
    CHECK(made[0].engines.size() == 1);
    CHECK(page.running());
    // A second a position, for the test (the mock engine goes no deeper than 8 plies); its engines started again.
    auto quick       = made[0];
    quick.seconds    = 1;
    quick.depth      = 0;
    quick.next_depth = false;
    page.projects().update(quick);  // its tasks waiting, made before, dropped
    app.free_cores = 2;

    // The project grows in the background; the Board reads its position as analysed.
    const auto root = after({"e2e4"});
    REQUIRE(fcg::test::waitUntil([&] {
        draw();
        return page.kept(root).has_value();
    }));
    const auto kept = page.kept(root);
    CHECK(kept->engine == "mover");
    CHECK_FALSE(kept->line.empty());
    CHECK(page.knows(root));

    // F4 writes the best line on the Board, from the root's moves.
    REQUIRE(fcg::test::waitUntil([&] {
        draw(ImGuiKey_F4);
        return !app.lines.empty();
    }));
    CHECK(app.lines.front().moves == std::vector<chess::Move>{e4});
    CHECK_FALSE(app.lines.front().line.empty());

    // The Board's own analysis kept once it is deep enough.
    const auto board = after({"d2d4", "d7d5"});
    AnalysisLine line;
    line.depth = 24;
    line.score = fastchess::Score{fastchess::ScoreType::CP, 31};
    line.pv    = {"c2c4"};
    page.keep(board, "mover", line);
    const auto board_kept = page.kept(board);
    REQUIRE(board_kept);
    CHECK(board_kept->depth == 24);
    CHECK(board_kept->cp == 31);
    line.depth = 12;  // too shallow: not kept over it
    page.keep(after({"c2c4"}), "mover", line);
    CHECK_FALSE(page.kept(after({"c2c4"})));

    page.projects().setRunning(made[0].id, false);
    CHECK_FALSE(page.running());
}

TEST_CASE("analysis projects' page: the focus word shows the page, its sheet open with \"new\"") {
    fcg::test::ScratchDir profile("projects-page");
    FakeApp app(profile.path());
    AnalysisProjectsPage page(app);
    {
        FocusWords words("analysis-projects");
        page.addFocusWords(words, "analysis-projects");
        CHECK(words.applied());
    }
    CHECK(app.shown == 1);
    FocusWords other("training");
    page.addFocusWords(other, "training");
    CHECK_FALSE(other.applied());
}
