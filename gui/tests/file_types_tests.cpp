// The files opened from the file manager (#227): the types ticked kept in the profile; on Linux, the desktop file
// written with the types' MIME and the program's path quoted, the types FEN and EPD declared, all taken back when
// nothing is ticked.

#include <doctest/doctest.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "file_types.hpp"
#include "test_support.hpp"

namespace fs = std::filesystem;
using namespace fcg;

namespace {

std::string read(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

}  // namespace

TEST_CASE("file types: the desktop file names the types ticked and the program, its path quoted") {
    const auto text = file_types::desktopFile({".pgn", ".epd"}, "/opt/Rook \"Studio\"/rookstudio");
    CHECK(text.find("Exec=\"/opt/Rook \\\"Studio\\\"/rookstudio\" %F") != std::string::npos);
    CHECK(text.find("MimeType=application/x-chess-pgn;application/vnd.chess-pgn;application/x-chess-epd;") !=
          std::string::npos);
    CHECK(text.find("x-chess-fen") == std::string::npos);
    CHECK(file_types::desktopFile({}, "/x").find("MimeType") == std::string::npos);
}

#if !defined(_WIN32) && !defined(__APPLE__)
TEST_CASE("file types: declared in the user's data on Linux, taken back when nothing is ticked") {
    const test::ScratchDir dir("file-types");
    const auto data    = dir.path() / "share";
    const auto profile = dir.path() / "profile";
    fs::create_directories(profile);
    CHECK(file_types::chosen(profile).empty());
    CHECK(file_types::declareIn(data, {".pgn", ".fen"}, "/opt/rookstudio/rookstudio").empty());
    const auto desktop = data / "applications" / "rookstudio.desktop";
    REQUIRE(fs::is_regular_file(desktop));
    CHECK(read(desktop).find("application/x-chess-fen;") != std::string::npos);
    CHECK(fs::is_regular_file(data / "mime" / "packages" / "rookstudio.xml"));
    CHECK(fs::is_regular_file(data / "icons" / "hicolor" / "256x256" / "apps" / "rookstudio.png"));
    // .pgn alone: the FEN and EPD types no longer declared.
    CHECK(file_types::declareIn(data, {".pgn"}, "/opt/rookstudio/rookstudio").empty());
    CHECK_FALSE(fs::exists(data / "mime" / "packages" / "rookstudio.xml"));
    CHECK(read(desktop).find("x-chess-fen") == std::string::npos);
    CHECK(file_types::declareIn(data, {}, "/opt/rookstudio/rookstudio").empty());
    CHECK_FALSE(fs::exists(desktop));
}
#endif

TEST_CASE("file types: the types ticked kept in the profile, the unknown ones left out") {
    const test::ScratchDir dir("file-types-kept");
    {
        std::ofstream(dir.path() / "file-types.json") << R"({"types": [".pgn", ".exe", ".epd"]})";
    }
    const auto kept = file_types::chosen(dir.path());
    CHECK(kept == std::set<std::string>{".epd", ".pgn"});
}
