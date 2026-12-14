// FIDE cards for the players of the databases (#57): asked by id or by name, matched, kept in the profile.
#include <doctest/doctest.hpp>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include "answering_server.hpp"
#include "console.hpp"
#include "fide_cards.hpp"
#include "https.hpp"
#include "picture_decode.hpp"
#include "scripted_server.hpp"

using namespace fcg;
using namespace fcg::lichess;
using fcg::test::requestPath;
using fcg::test::ScriptedServer;
using namespace fcg::test;
using namespace std::chrono_literals;
namespace fs = std::filesystem;

TEST_CASE("FIDE cards: a player by id, a search by name, the match, and what leaves the machine") {
    std::mutex mutex;
    std::vector<std::string> asked;
    ScriptedServer server(0, [&](const std::string& head, net::TcpConnection& c) {
        const auto path = requestPath(head);
        {
            std::lock_guard lock(mutex);
            asked.push_back(path + "|" + httpHeader(head, "Authorization").value_or(""));
        }
        const auto ok = [&](const std::string& body) {
            c.sendAll(
                fmt::format("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: {}\r\n"
                            "Connection: close\r\n\r\n{}",
                            body.size(), body));
        };
        if (path == "/api/fide/player/1503014") {
            ok(R"({"id":1503014,"name":"Carlsen, Magnus","title":"GM","federation":"NOR","year":1990,)"
               R"("inactive":0,"standard":2830,"rapid":2830,"blitz":2885,"gender":"M"})");
        } else if (path == "/api/fide/player?q=Player%2C%20Sample") {
            ok(R"([{"id":11,"name":"Player, Sample","federation":"FRA","year":1980,"standard":2100},)"
               R"({"id":12,"name":"Player, Samuel","federation":"BEL","standard":1900}])");
        } else if (path == "/api/fide/player?q=Twin") {
            ok(R"([{"id":21,"name":"Twin","federation":"ESP"},{"id":22,"name":"Twin","federation":"POR"}])");
        } else {
            c.sendAll("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        }
    });
    const auto port = server.port();
    REQUIRE(server.ok());
    const auto before = servers().api;
    servers().api     = fmt::format("http://127.0.0.1:{}", port);

    const auto card = fidePlayer(1503014);
    REQUIRE(card.value);
    CHECK(card.value->name == "Carlsen, Magnus");
    CHECK(card.value->title == "GM");
    CHECK(card.value->federation == "NOR");
    CHECK(card.value->year == 1990);
    CHECK(card.value->standard == 2830);
    CHECK(card.value->blitz == 2885);
    CHECK(card.value->asked > 0);
    const auto missing = fidePlayer(999);
    CHECK(missing.net == NetError::NotFound);
    CHECK(describe(missing) == "Lichess has no such FIDE player");

    const auto found = fideSearch("Player, Sample");
    REQUIRE(found.value);
    REQUIRE(found.value->size() == 2);
    // The one of that name, whatever its spaces and case; none when two have it, or none does.
    const auto match = fideMatch(*found.value, "player,sample");
    REQUIRE(match);
    CHECK(match->id == 11);
    CHECK_FALSE(fideMatch(*fideSearch("Twin").value, "Twin"));
    CHECK_FALSE(fideMatch(*found.value, "Somebody, Else"));
    servers().api = before;

    std::lock_guard lock(mutex);
    for (const auto& a : asked) CHECK(a.substr(a.find('|')) == "|");  // never a token
    CHECK(fideUrl(*card.value) == "https://lichess.org/fide/1503014/Carlsen_Magnus");
}

TEST_CASE("FIDE cards: kept in the profile, by id and by the names confirmed") {
    const auto file = fs::temp_directory_path() / "fide-cards" / "fide.json";
    fs::remove_all(file.parent_path());
    {
        FideCards cards(file);
        CHECK(cards.byName("Carlsen, Magnus") == nullptr);
        FideCard c;
        c.id       = 1503014;
        c.name     = "Carlsen, Magnus";
        c.title    = "GM";
        c.standard = 2830;
        c.asked    = 1795000000;
        cards.keep(c, "Carlsen,M");  // the database's way of writing it
        FideCard other;
        other.id   = 42;
        other.name = "Somebody";
        cards.keep(other);  // by its id only
        cards.save();
    }
    FideCards again(file);
    const auto* c = again.byName("carlsen m");
    REQUIRE(c != nullptr);
    CHECK(c->id == 1503014);
    CHECK(c->title == "GM");
    CHECK(c->standard == 2830);
    CHECK(c->asked == 1795000000);
    CHECK(again.byName("Carlsen, Magnus") == nullptr);  // only the names confirmed
    REQUIRE(again.byId(42) != nullptr);
    CHECK(again.byId(42)->name == "Somebody");
    CHECK(fideNameKey("Carlsen, Magnus") == "carlsenmagnus");
}

TEST_CASE("FIDE cards: each failure of Lichess's answers told by its kind") {
    AnsweringServer server;
    REQUIRE(server.ok());
    HostGate::instance().setPause(50ms);
    struct Case {
        int status;
        const char* body;
        NetError net;
    };
    for (const auto& [status, body, net] :
         {Case{401, "{}", NetError::Unauthorized}, Case{403, "{}", NetError::Forbidden},
          Case{404, R"({"error":"Not found"})", NetError::NotFound}, Case{429, "{}", NetError::RateLimited},
          Case{502, "<html>Bad gateway</html>", NetError::Server},
          Case{200, "<html>not JSON</html>", NetError::BadAnswer}, Case{200, R"({"cards":[]})", NetError::BadAnswer}}) {
        CAPTURE(status);
        server.answer(status, body);
        CHECK(fidePlayer(1503014).net == (status == 200 && body[0] == '{' ? NetError::None : net));
        CHECK(fideSearch("Carlsen").net == net);
    }
    pointNowhere();
    CHECK(fidePlayer(1503014).net == NetError::Offline);
    CHECK(fideSearch("Carlsen").net == NetError::Offline);
    pointAtPausedHost("lichess-fide.invalid");
    std::atomic<bool> cancel{true};
    CHECK(fidePlayer(1503014, &cancel).net == NetError::Cancelled);
    CHECK(fideSearch("Carlsen", &cancel).net == NetError::Cancelled);
}

TEST_CASE("FIDE cards: a card of the wrong type set aside, the others kept, said; a cache cut short too (#136)") {
    const test::ScratchDir profile("fide-cards-types");
    const auto file = profile / "lichess-cache" / "fide.json";
    {
        FideCards cards(file);
        FideCard c;
        c.id       = 1503014;
        c.name     = "Carlsen, Magnus";
        c.standard = 2830;
        c.asked    = 1795000000;
        cards.keep(c, "Carlsen,M");
        FideCard other;
        other.id    = 42;
        other.name  = "Somebody";
        other.asked = 1795000000;
        cards.keep(other);
        cards.save();
    }
    // When it was asked as a text (an older or newer version, a hand edit): it used to stop the program as soon as a
    // page read the cards.
    auto j = nlohmann::json::parse(test::readFile(file));
    for (auto& card : j["cards"])
        if (card["id"] == 42) card["asked"] = "yesterday";
    const auto written = j.dump();
    std::ofstream(file, std::ios::binary) << written;
    const auto before = Console::instance().added();
    std::optional<FideCards> back;
    REQUIRE_NOTHROW(back.emplace(file));
    REQUIRE(back->byName("Carlsen,M"));
    CHECK(back->byName("Carlsen,M")->standard == 2830);
    CHECK(back->byId(42) == nullptr);  // asked of Lichess again when it is wanted
    auto said = Console::instance().since(before);
    REQUIRE(said.size() == 1);
    CHECK(said[0].find("1 entry could not be read and was set aside") != std::string::npos);
    CHECK(test::readFile(fs::path(file).concat(".unreadable")) == written);
    // A cache cut short: kept aside, said.
    std::ofstream(file, std::ios::binary) << "{\"cards\": [{\"id\": 15030";
    const auto cut = Console::instance().added();
    CHECK(FideCards(file).byId(1503014) == nullptr);
    said = Console::instance().since(cut);
    REQUIRE(said.size() == 1);
    CHECK(said[0].find("could not be read: kept as") != std::string::npos);
    CHECK(fs::exists(fs::path(file).concat(".unreadable2")));
}

namespace {

// A picture of our own: 8 by 6 pixels, red on the left, blue on the right, as Lichess serves its photos (WebP, VP8).
const std::string OURS_WEBP(
    "\x52\x49\x46\x46\x5a\x00\x00\x00\x57\x45\x42\x50\x56\x50\x38\x20\x4e\x00\x00\x00\x30\x03\x00\x9d"
    "\x01\x2a\x08\x00\x06\x00\x00\x80\x08\x25\xa8\x02\x74\xba\x01\xf8\x01\x46\x03\xf0\x02\xbb\xff\x70"
    "\x00\x13\x76\x1c\x8f\xc0\x00\xfe\xfe\xa1\x0f\xed\xa4\x76\xff\xef\x27\x21\x86\x16\x6f\xf6\x27\xff"
    "\x6d\x8f\x35\xda\x6b\xff\xf6\x27\xff\xfe\x42\xd8\x97\xd8\x83\xe6\xf9\x0b\x62\x5f\x62\x1e\xf8\x00"
    "\x00\x00",
    98);

}  // namespace

TEST_CASE("FIDE cards: the photo and the rating history asked of a scripted Lichess, kept in the profile") {
    std::mutex mutex;
    std::vector<std::string> asked;
    uint16_t port = 0;
    ScriptedServer server(0, [&](const std::string& head, net::TcpConnection& c) {
        (void)requestBody(head, c);  // the whole request read before the answer
        const auto path = requestPath(head);
        {
            std::lock_guard lock(mutex);
            asked.push_back(path + "|" + httpHeader(head, "Authorization").value_or(""));
        }
        const auto answer = [&](const std::string& type, const std::string& body) {
            c.sendAll(
                fmt::format("HTTP/1.1 200 OK\r\nContent-Type: {}\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
                            type, body.size()) +
                body);
        };
        if (path == "/api/fide/player/90100001") {
            answer(
                "application/json",
                fmt::format(R"({{"id":90100001,"name":"Ours, Player","federation":"FRA","year":1990,"standard":2400,)"
                            R"("photo":{{"small":"http://127.0.0.1:{0}/display?path=ours.webp&w=100",)"
                            R"("medium":"http://127.0.0.1:{0}/display?path=ours.webp&w=500","credit":"Our own"}}}})",
                            port));
        } else if (path == "/api/fide/player/90100002") {
            answer("application/json", R"({"id":90100002,"name":"Without, Photo","federation":"BEL","standard":2100})");
        } else if (path == "/api/fide/player/90100001/ratings") {
            answer("application/json", R"({"standard":[2026012380,2026042380,2026062392,2026072400],)"
                                       R"("rapid":[2026072350],"blitz":[]})");
        } else if (path == "/api/fide/player/90100003/ratings") {
            answer("application/json", R"({"cards":[]})");  // not what Lichess answers
        } else if (path.rfind("/display?path=ours.webp", 0) == 0) {
            answer("image/webp", OURS_WEBP);
        } else {
            c.sendAll("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        }
    });
    port = server.port();
    REQUIRE(server.ok());
    const auto before = servers().api;
    servers().api     = fmt::format("http://127.0.0.1:{}", port);

    // The card names its photo and its credit; one without has none.
    const auto card = fidePlayer(90100001);
    REQUIRE(card.value);
    CHECK(card.value->photo_credit == "Our own");
    REQUIRE_FALSE(card.value->photo_small.empty());
    CHECK(fidePlayer(90100002).value->photo_small.empty());

    // The photo: one request, its bytes; kept beside the cards, found again.
    const auto photo = fidePhoto(card.value->photo_small);
    REQUIRE(photo.value);
    CHECK(*photo.value == OURS_WEBP);
    const auto folder = fs::temp_directory_path() / "fide-photos";
    fs::remove_all(folder);
    const auto file = fidePhotoFile(folder, 90100001, *photo.value);
    CHECK(file.filename() == "90100001.webp");
    fs::create_directories(folder);
    {
        std::ofstream out(file, std::ios::binary);
        out << *photo.value;
    }
    REQUIRE(keptFidePhoto(folder, 90100001));
    CHECK(*keptFidePhoto(folder, 90100001) == file);
    CHECK_FALSE(keptFidePhoto(folder, 90100002));
    // Only Lichess's image hosts (and this machine's test server): another address refused without a request.
    CHECK(fidePhotoUrlAllowed("https://image.lichess.org/display?fmt=webp&path=x.webp"));
    CHECK(fidePhotoUrlAllowed("https://image.lichess1.org/display?path=x.webp"));
    CHECK_FALSE(fidePhotoUrlAllowed("https://image.lichess.org.example.com/x.webp"));
    CHECK_FALSE(fidePhotoUrlAllowed("https://example.com/x.webp"));
    const auto elsewhere = fidePhoto("https://example.com/x.webp");
    CHECK(elsewhere.net == NetError::BadAnswer);
    CHECK_FALSE(elsewhere.value);

    // The history: Lichess's points, a run filled, its months read.
    const auto history = fideRatings(90100001);
    REQUIRE(history.value);
    CHECK(history.value->id == 90100001);
    CHECK(history.value->asked > 0);
    const auto standard = history.value->merged(0);
    CHECK(standard.at(202602) == 2380);  // a run's month
    CHECK(standard.count(202605) == 0);  // a month Lichess has not: a gap
    CHECK(standard.at(202607) == 2400);
    CHECK(history.value->merged(1).at(202607) == 2350);
    CHECK(history.value->merged(2).empty());
    CHECK(fideRatings(90100003).net == NetError::BadAnswer);
    CHECK(fideRatings(90100009).net == NetError::NotFound);
    servers().api = before;

    std::lock_guard lock(mutex);
    std::size_t photos = 0;
    for (const auto& a : asked) {
        CHECK(a.substr(a.find('|')) == "|");  // never a token
        photos += a.rfind("/display", 0) == 0;
    }
    CHECK(photos == 1);  // one request for the photo, none for the refused address
}

TEST_CASE("FIDE cards: the photo's address and credit kept with the card") {
    const auto file = fs::temp_directory_path() / "fide-cards-photo" / "fide.json";
    fs::remove_all(file.parent_path());
    {
        FideCards cards(file);
        FideCard c;
        c.id           = 90100001;
        c.name         = "Ours, Player";
        c.photo_small  = "https://image.lichess.org/display?path=ours.webp&w=100";
        c.photo_credit = "Our own";
        cards.keep(c, "Ours,P");
        cards.save();
    }
    const FideCards again(file);
    REQUIRE(again.byId(90100001) != nullptr);
    CHECK(again.byId(90100001)->photo_small == "https://image.lichess.org/display?path=ours.webp&w=100");
    CHECK(again.byId(90100001)->photo_credit == "Our own");
    CHECK(again.namesOf(90100001) == std::vector<std::string>{fideNameKey("Ours,P")});
    CHECK(again.namesOf(42).empty());
}

TEST_CASE("pictures: a WebP of our own decoded, as PNG and JPEG are") {
    CHECK(picture::isWebp(OURS_WEBP));
    CHECK_FALSE(picture::isWebp("RIFF0000WAVE"));
    CHECK_FALSE(picture::decode("not a picture"));
    CHECK_FALSE(picture::decode(""));
    const auto rgba = picture::decode(OURS_WEBP);
    if (!picture::webpAvailable()) {
        CHECK_FALSE(rgba);  // a build without FFmpeg: said on the card
        return;
    }
    REQUIRE(rgba);
    CHECK(rgba->width == 8);
    CHECK(rgba->height == 6);
    REQUIRE(rgba->pixels.size() == 8 * 6 * 4);
    // Red on the left, blue on the right (lossy: near).
    const auto at = [&](int x, int y, int c) { return static_cast<int>(rgba->pixels[(y * 8 + x) * 4 + c]); };
    CHECK(at(0, 0, 0) > 150);
    CHECK(at(0, 0, 2) < 100);
    CHECK(at(7, 5, 2) > 150);
    CHECK(at(7, 5, 0) < 100);
    CHECK(at(3, 3, 3) == 255);
    // Cut short: never a crash, whatever the decoder makes of it.
    (void)picture::decode(OURS_WEBP.substr(0, 40));
    (void)picture::decode(OURS_WEBP.substr(0, 12));
}
