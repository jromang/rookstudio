// A game annotated with the earlier games of its line (#188, mockup M24, board "References", point 12), the program's
// side: the first comment and the sheet's button in words; the settings kept with the Board's; the many-games edit
// over a small database of our own games (invented players), the game itself never its own reference; Lichess's
// masters asked position by position, against a server on this machine that answers as Lichess's explorer does.

#include <doctest/doctest.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>

#include <chess.hpp>
#include <commentary/annotate.hpp>
#include <study/edit_games.hpp>
#include <study/import.hpp>
#include <study/pgn_reader.hpp>
#include <study/store.hpp>
#include <study/tree.hpp>

#include "board_page.hpp"
#include "earlier_games.hpp"
#include "https.hpp"
#include "lichess_api.hpp"
#include "scripted_server.hpp"

using namespace fcg;
using namespace fcg::test;
namespace fs = std::filesystem;
using namespace std::chrono_literals;

namespace {

// A database of games written as their players, ratings, date and moves, and its tree.
struct Base {
    Base(const std::string& name, const std::vector<std::vector<std::string>>& games) {
        const auto dir = fs::temp_directory_path() / name;
        fs::remove_all(dir);
        db = study::Database::create(dir);
        std::vector<study::ImportedGame> imported;
        int round = 0;
        for (const auto& g : games) {
            const auto text = fmt::format(
                "[Event \"Club\"]\n[Round \"{}\"]\n[Date \"{}\"]\n[White \"{}\"]\n[Black \"{}\"]\n"
                "[Result \"1-0\"]\n[WhiteElo \"{}\"]\n[BlackElo \"{}\"]\n\n{} 1-0\n",
                ++round, g[2], g[0], g[1], g[3], g[3], g[4]);
            study::ImportedGame imp;
            REQUIRE(study::readImportedGame(text, imp));
            imported.push_back(std::move(imp));
        }
        db->append(std::move(imported), true);
        study::TreeProgress progress;
        std::atomic<bool> cancel{false};
        REQUIRE(study::buildTree(*db, *db->snapshot(), {}, progress, cancel).error.empty());
        tree = study::Tree::open(db->folder());
        REQUIRE(tree);
    }
    std::shared_ptr<study::Database> db;
    std::shared_ptr<const study::Tree> tree;
};

constexpr const char* LINE = "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d3 d6 6. O-O a6";

const std::vector<std::vector<std::string>> GAMES = {
    {"Sorel, Anna", "Vidal, Marc", "2020.03.01", "2700",
     "1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4 exd4 6. cxd4 Bb4+"},
    {"Brun, Paul", "Okafor, Ada", "2023.06.01", "2200", std::string(LINE) + " 7. a4 Ba7"},
    {"Laine, Eva", "Rossi, Luca", "2022.06.01", "2200", std::string(LINE) + " 7. a4 O-O"},
    {"Kim, Jae", "Navarro, Luis", "2021.06.01", "2200", std::string(LINE) + " 7. Re1 Ba7"},
    {"Ibarra, Rosa", "Kovacs, Ivan", "2020.06.01", "2200", std::string(LINE) + " 7. Bb3 O-O"},
    {"Lindqvist, Ola", "Moreau, Jean", "2019.06.01", "2200", std::string(LINE) + " 7. h3 h6"},
};

ReplayGame gameOf(const std::string& moves, const std::string& date = "2024.05.10") {
    auto read = study::readPgnGame("[White \"Ours, White\"]\n[Black \"Ours, Black\"]\n[Date \"" + date +
                                   "\"]\n[WhiteElo \"2000\"]\n[BlackElo \"2000\"]\n\n" + moves + " 1-0\n");
    REQUIRE(read.tree);
    return read.tree->main;
}

void answer(net::TcpConnection& c, int status, const std::string& body, const char* type = "application/json") {
    c.sendAll(fmt::format("HTTP/1.1 {} X\r\nContent-Type: {}\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
                          status, type, body.size()));
    c.sendAll(body);
}

// Lichess's explorer on this machine: each request's path and head kept, its answer the test's.
struct Explorer {
    explicit Explorer(std::function<void(const std::string& path, net::TcpConnection&)> serve)
        : server(0, [this, serve](const std::string& head, net::TcpConnection& c) {
              const auto path = requestPath(head);
              {
                  std::lock_guard lock(mutex);
                  paths.push_back(path);
                  heads.push_back(head);
              }
              serve(path, c);
          }) {
        REQUIRE(server.ok());
        const auto base    = fmt::format("http://127.0.0.1:{}", server.port());
        lichess::servers() = lichess::Servers{base, base + "/tb", base + "/explorer"};
        HostGate::instance().setPause(50ms);
    }
    ~Explorer() {
        lichess::servers() = lichess::Servers{};
        HostGate::instance().setPause(60s);
    }
    std::mutex mutex;
    std::vector<std::string> paths, heads;
    ScriptedServer server;
};

std::string fenAfter(const std::vector<std::string>& sans) {
    chess::Board board;
    for (const auto& s : sans) board.makeMove(chess::uci::parseSan(board, s));
    return board.getFen();
}

}  // namespace

TEST_CASE("earlier games: the first comment and the sheet's button in words") {
    const auto game = gameOf(std::string(LINE) + " 7. a4 h6");
    commentary::EarlierFindings f;
    CHECK(earlierHead(f, game, false, "My databases").empty());  // nothing reached its first position
    f.reached    = true;
    f.book_plies = 12;
    f.book_games = 1860;
    f.novelty    = 12;
    CHECK(earlierHead(f, game, false, "My databases") ==
          "Earlier games of My databases: 1,860 games up to 6…a6; the game leaves theory at 7.a4.");
    f.novelty = 13;
    CHECK(earlierHead(f, game, false, "My databases") ==
          "Earlier games of My databases: 1,860 games up to 6…a6; the game leaves theory at 7.a4, its novelty is "
          "7…h6.");
    f.novelty.reset();
    f.to_end = true;
    f.at_end = 2;
    CHECK(earlierHead(f, game, false, "“Club”") ==
          "Earlier games of “Club”: the game follows them to its end (2 games).");
    f.to_end     = false;
    f.book_plies = 0;
    f.novelty    = 0;
    CHECK(earlierHead(f, game, false, "“Club”") == "Earlier games of “Club”: none played 1.e4.");
    // The first move played by fewer earlier games than theory takes, the novelty later.
    f.novelty      = 2;
    f.theory_games = 5;
    CHECK(earlierHead(f, game, false, "“Club”") ==
          "Earlier games of “Club”: fewer than 5 games played 1.e4; its novelty is 2.Nf3.");
    f.theory_games = 1;
    CHECK(earlierHead(f, game, false, "“Club”") == "Earlier games of “Club”: none played 1.e4; its novelty is 2.Nf3.");

    commentary::EarlierWritten w;
    w.references = 4;
    w.novelty    = true;
    CHECK(earlierButton(w, 0) == "Write 4 references and N");
    w.comments = 3;
    CHECK(earlierButton(w, 1) == "Write 3 comments and N");
    w            = {};
    w.references = 1;
    CHECK(earlierButton(w, 0) == "Write 1 reference");
    w      = {};
    w.head = true;
    CHECK(earlierButton(w, 0) == "Write the first comment");
    CHECK(earlierButton(commentary::EarlierWritten{}, 0) == "Nothing to write");
}

TEST_CASE("earlier games: the settings kept with the Board's, older files read") {
    BoardSettings s;
    s.earlier.mode         = 1;
    s.earlier.mine         = false;
    s.earlier.chosen       = "/somewhere/Club.fcgdb";
    s.earlier.book_games   = 3;
    s.earlier.plies        = 8;
    const nlohmann::json j = s;
    const auto back        = j.get<BoardSettings>();
    CHECK(back.earlier == s.earlier);
    // A file of before: the settings as they came.
    auto old = j;
    old.erase("earlier");
    CHECK(old.get<BoardSettings>().earlier == EarlierSettings{});
    // The walk's options from them and the game's headers.
    const auto o = earlierOptions(s.earlier, gameOf(LINE));
    CHECK(o.mode == commentary::EarlierMode::Followed);
    CHECK(o.book_games == 3);
    CHECK(o.plies == 8);
    CHECK(o.rating == 2000);
    CHECK(o.date == study::packDate("2024.05.10"));
}

TEST_CASE("earlier games: the games of a database annotated in the background, each never its own reference") {
    // The database annotated is one of the sources: a game of 2024 that follows the club line to 7.a4, then plays
    // 7...h6, and the club games themselves.
    auto games = GAMES;
    games.push_back({"Ours, White", "Ours, Black", "2024.05.10", "2000", std::string(LINE) + " 7. a4 h6 8. Re1"});
    const Base base("earlier-batch", games);
    EarlierBatch batch;
    batch.bases     = {{"Club", base.db->snapshot(), base.tree}};
    batch.self      = 0;
    batch.sources   = "My databases";
    const auto snap = base.db->snapshot();
    std::vector<study::GameId> ids;
    for (study::GameId id = 0; id < snap->games(); ++id) ids.push_back(id);
    study::JobProgress progress;
    std::atomic<bool> cancel{false};
    const auto report = study::editGames(
        *base.db, *snap, ids,
        [&](study::GameId id, study::ImportedGame& g) { return annotateWithEarlier(batch, id, g); }, progress, cancel);
    // Each game the others reached before it gets its first comment; the first game, the oldest, has no earlier one.
    CHECK(report.changed >= 1);
    CHECK(report.before.size() == report.changed);
    const auto now  = base.db->snapshot();
    const auto ours = study::readPgnGame(study::importedPgn(now->game(6)));
    REQUIRE(ours.tree);
    const auto& tree = *ours.tree;
    // In a database this small every position before the novelty is too common for a reference (a tenth of its
    // games); at the novelty, the last game known there; N at 7...h6; the first comment.
    REQUIRE(tree.variations.size() == 1);
    CHECK(tree.variations[0].from == 13);
    CHECK(tree.variations[0].moves.front().san == "Ba7");
    CHECK(tree.variations[0].moves.back().notes.after == "Brun – Okafor, 2023, 1-0: the last game known here");
    const auto& nags = tree.main.moves[13].notes.nags;
    CHECK(std::find(nags.begin(), nags.end(), commentary::NAG_NOVELTY) != nags.end());
    CHECK(tree.main.pre_comment ==
          "Earlier games of My databases: 5 games up to 6…a6; the game leaves theory at 7.a4, its novelty is 7…h6.");
    // The oldest game: none before it.
    const auto first = study::readPgnGame(study::importedPgn(now->game(5)));
    REQUIRE(first.tree);
    CHECK(first.tree->main.pre_comment.empty());
    CHECK(first.tree->variations.empty());
}

TEST_CASE("earlier games: Lichess's masters asked position by position, one request each, and a game's moves") {
    const auto start = fenAfter({});
    const auto e4    = fenAfter({"e4"});
    const auto e5    = fenAfter({"e4", "e5"});
    const auto nf3   = fenAfter({"e4", "e5", "Nf3"});
    const auto nc6   = fenAfter({"e4", "e5", "Nf3", "Nc6"});
    const auto has   = [](const std::string& path, const std::string& fen) {
        return path.find("fen=" + lichess::urlEncode(fen) + "&") != std::string::npos;
    };
    Explorer explorer([&](const std::string& path, net::TcpConnection& c) {
        if (path == "/explorer/masters/pgn/m1") {
            answer(c, 200,
                   "[White \"Kowalski, Jan\"]\n[Black \"Lefebvre, Paul\"]\n\n1. e4 e5 2. Nf3 Nf6 3. Nxe5 d6 4. Nf3 "
                   "Nxe4 1-0\n",
                   "application/x-chess-pgn");
            return;
        }
        const auto move = [](const char* uci, int games) {
            return fmt::format(R"({{"uci":"{}","san":"x","white":{},"draws":0,"black":0,"averageRating":2600}})", uci,
                               games);
        };
        std::string body;
        if (has(path, start))
            body = R"({"white":10,"draws":0,"black":0,"moves":[)" + move("e2e4", 10) + R"(],"topGames":[]})";
        else if (has(path, e4))
            body = R"({"white":10,"draws":0,"black":0,"moves":[)" + move("e7e5", 10) + R"(],"topGames":[]})";
        else if (has(path, e5))
            body = R"({"white":10,"draws":0,"black":0,"moves":[)" + move("g1f3", 10) + R"(],"topGames":[]})";
        else if (has(path, nf3))
            body =
                R"({"white":10,"draws":0,"black":0,"moves":[)" + move("g8f6", 9) + "," + move("b8c6", 1) +
                R"(],"topGames":[{"uci":"g8f6","id":"m1","winner":"white","white":{"name":"Kowalski, Jan","rating":2750},"black":{"name":"Lefebvre, Paul","rating":2750},"year":2010,"month":"2010-05"},{"uci":"g8f6","id":"m9","winner":"white","white":{"name":"Late, Ann","rating":2800},"black":{"name":"Later, Bo","rating":2800},"year":2024,"month":"2024-08"}]})";
        else if (has(path, nc6))
            body = R"({"white":1,"draws":0,"black":0,"moves":[)" + move("f1c4", 1) + R"(],"topGames":[]})";
        else
            body = R"({"white":0,"draws":0,"black":0,"moves":[],"topGames":[]})";
        answer(c, 200, body);
    });
    auto asking      = std::make_shared<MastersAsking>();
    asking->token    = "lip_test";
    asking->year     = 2024;
    const auto outer = mastersSource(asking);
    const auto game  = gameOf("1. e4 e5 2. Nf3 Nc6 3. Bb5 a6");
    auto o           = earlierOptions(EarlierSettings{}, game);
    o.outer          = &outer;
    o.common_share   = 0;
    const std::vector<commentary::ReferenceBase> none;
    const auto f = commentary::findEarlierGames(game, false, none, o);
    // Five positions asked, then the strongest game's moves: one request each.
    CHECK(f.asked == 6);
    {
        std::lock_guard lock(explorer.mutex);
        REQUIRE(explorer.paths.size() == 6);
        CHECK(explorer.paths[0].starts_with("/explorer/masters?fen="));
        CHECK(explorer.paths[0].find("&until=2023") != std::string::npos);  // the years before the game's
        CHECK(explorer.paths[0].find("&topGames=15") != std::string::npos);
        CHECK(explorer.paths[4] == "/explorer/masters/pgn/m1");  // asked as the reference is taken
        for (const auto& head : explorer.heads) CHECK(head.find("Authorization: Bearer lip_test") != std::string::npos);
    }
    // 2...Nf6 of the strongest earlier master's game (the later one left out), its moves from there; 3.Bb5 new.
    REQUIRE(f.notes.size() == 1);
    CHECK(f.notes[0].ply == 3);
    CHECK_FALSE(f.notes[0].game.base);
    CHECK(f.notes[0].game.sans == std::vector<std::string>{"Nf6", "Nxe5", "d6", "Nf3", "Nxe4"});
    CHECK(commentary::earlierLabel(f.notes[0].game) == "Kowalski – Lefebvre, 2010, 1-0");
    REQUIRE(f.novelty);
    CHECK(*f.novelty == 4);
    CHECK_FALSE(f.outer_failed);
}

TEST_CASE("earlier games: Lichess refusing the token ends its part, said why") {
    Explorer explorer(
        [](const std::string&, net::TcpConnection& c) { answer(c, 401, R"({"error":"No such token"})"); });
    auto asking      = std::make_shared<MastersAsking>();
    asking->token    = "lip_old";
    const auto outer = mastersSource(asking);
    const auto game  = gameOf("1. e4 e5");
    auto o           = earlierOptions(EarlierSettings{}, game);
    o.outer          = &outer;
    const std::vector<commentary::ReferenceBase> none;
    const auto f = commentary::findEarlierGames(game, false, none, o);
    CHECK(f.outer_failed);
    CHECK(f.outer_until == 0);
    CHECK(f.asked == 1);
    CHECK_FALSE(f.reached);
    std::lock_guard lock(asking->mutex);
    CHECK(asking->failure.status == 401);
    CHECK(asking->failure.failed());
}
