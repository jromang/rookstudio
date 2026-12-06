// The answers kept in the profile (#230): read back after they are kept, a newer one replacing an older, the kinds
// apart; two writers at once losing nothing; a database that is not one giving no answer and saying why.

#include <doctest/doctest.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include <study/answer_store.hpp>

#include "test_support.hpp"

using namespace fcg::study;
using fcg::test::ScratchDir;

TEST_CASE("answer store: an answer kept reads back, a newer one replaces it, each kind apart") {
    ScratchDir dir("answers");
    const auto file   = dir.path() / "cache" / "answers.db";
    std::string error = "unset";
    CHECK_FALSE(keptAnswer(file, "cloud", "8/8/8/8/8/8/8/K1k5 w - -", &error));  // no database yet
    CHECK(error.empty());
    CHECK_FALSE(std::filesystem::exists(file));  // a read makes nothing
    CHECK(keptAnswers(file, "cloud") == 0);

    REQUIRE(keepAnswer(file, "cloud", "pos", 100, R"({"depth":30})", &error));
    REQUIRE(keepAnswer(file, "tablebase", "pos", 101, R"({"category":"draw"})"));
    auto cloud = keptAnswer(file, "cloud", "pos");
    REQUIRE(cloud);
    CHECK(cloud->at == 100);
    CHECK(cloud->body == R"({"depth":30})");
    CHECK(keptAnswer(file, "tablebase", "pos")->body == R"({"category":"draw"})");
    CHECK_FALSE(keptAnswer(file, "explorer", "pos"));

    REQUIRE(keepAnswer(file, "cloud", "pos", 200, R"({"depth":40})"));
    cloud = keptAnswer(file, "cloud", "pos");
    REQUIRE(cloud);
    CHECK(cloud->at == 200);
    CHECK(cloud->body == R"({"depth":40})");
    CHECK(keptAnswers(file, "cloud") == 1);
    CHECK(keptAnswers(file, "tablebase") == 1);
}

TEST_CASE("answer store: two writers at once, as a job and the window or two programs, lose no answer") {
    ScratchDir dir("answers");
    const auto file    = dir.path() / "answers.db";
    constexpr int EACH = 150;
    std::vector<std::thread> writers;
    for (int w = 0; w < 2; ++w)
        writers.emplace_back([&, w] {
            for (int i = 0; i < EACH; ++i) {
                const auto key = std::to_string(w) + "-" + std::to_string(i);
                CHECK(keepAnswer(file, "tablebase", key, i, "{\"n\":" + std::to_string(i) + "}"));
            }
        });
    for (auto& t : writers) t.join();
    CHECK(keptAnswers(file, "tablebase") == 2 * EACH);
    const auto last = keptAnswer(file, "tablebase", "1-" + std::to_string(EACH - 1));
    REQUIRE(last);
    CHECK(last->body == "{\"n\":" + std::to_string(EACH - 1) + "}");
}

TEST_CASE("answer store: a file that is not a database gives no answer and says why, and is not overwritten") {
    ScratchDir dir("answers");
    const auto file = dir.path() / "answers.db";
    {
        std::ofstream out(file, std::ios::binary);
        out << "these bytes are not a database, they are long enough to be read as a header by SQLite, surely";
    }
    std::string error;
    CHECK_FALSE(keptAnswer(file, "cloud", "pos", &error));
    CHECK_FALSE(error.empty());
    CHECK_FALSE(keepAnswer(file, "cloud", "pos", 1, "{}", &error));
    CHECK_FALSE(error.empty());
    CHECK(keptAnswers(file, "cloud") == 0);
    std::ifstream in(file, std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(bytes.rfind("these bytes", 0) == 0);
}
