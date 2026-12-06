#include "file_types.hpp"

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>

#include <json.hpp>

#include <tour/files.hpp>

#ifdef _WIN32
#    include <shlobj.h>
#    include <windows.h>
#elif !defined(__APPLE__)
#    include <spawn.h>
#    include <sys/wait.h>

#    include "logo.hpp"
#    include "screenshot.hpp"

extern char** environ;
#endif

namespace fcg::file_types {

namespace fs = std::filesystem;

namespace {

const char* const TYPES[] = {".pgn", ".fen", ".epd"};

fs::path keptFile(const fs::path& profile) { return profile / "file-types.json"; }

void keep(const fs::path& profile, const std::set<std::string>& types) {
    try {
        tour::replaceFile(keptFile(profile), nlohmann::json{{"types", types}}.dump());
    } catch (const std::exception&) {
    }
}

#ifdef _WIN32

std::wstring wide(const std::string& utf8) {
    if (utf8.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    std::wstring out(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), out.data(), n);
    return out;
}

// A value of a key under HKEY_CURRENT_USER\Software\Classes (the key made when missing); `name` empty: its default.
bool setValue(const std::wstring& key, const std::wstring& name, const std::wstring& value) {
    HKEY k = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, (L"Software\\Classes\\" + key).c_str(), 0, nullptr, 0, KEY_SET_VALUE,
                        nullptr, &k, nullptr) != ERROR_SUCCESS)
        return false;
    const auto bytes = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
    const bool ok    = RegSetValueExW(k, name.empty() ? nullptr : name.c_str(), 0, REG_SZ,
                                      reinterpret_cast<const BYTE*>(value.c_str()), bytes) == ERROR_SUCCESS;
    RegCloseKey(k);
    return ok;
}

std::wstring getDefault(const std::wstring& key) {
    wchar_t buffer[512]{};
    DWORD size = sizeof buffer;
    if (RegGetValueW(HKEY_CURRENT_USER, (L"Software\\Classes\\" + key).c_str(), nullptr, RRF_RT_REG_SZ, nullptr, buffer,
                     &size) != ERROR_SUCCESS)
        return {};
    return buffer;
}

void removeValue(const std::wstring& key, const std::wstring& name) {
    HKEY k = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, (L"Software\\Classes\\" + key).c_str(), 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS)
        return;
    RegDeleteValueW(k, name.empty() ? nullptr : name.c_str());
    RegCloseKey(k);
}

std::string declareWindows(const std::set<std::string>& types, const fs::path& program) {
    const auto exe     = program.wstring();
    const auto command = L"\"" + exe + L"\" \"%1\"";
    std::string error;
    for (const char* type : TYPES) {
        const auto ext    = wide(type);                   // ".pgn"
        const auto progid = L"RookStudio" + ext;          // "RookStudio.pgn"
        const auto upper  = wide(std::string(type + 1));  // "pgn"
        if (types.count(type)) {
            bool ok = setValue(progid, L"", L"RookStudio " + upper);
            ok &= setValue(progid + L"\\DefaultIcon", L"", L"\"" + exe + L"\",0");
            ok &= setValue(progid + L"\\shell\\open\\command", L"", command);
            ok &= setValue(ext + L"\\OpenWithProgids", progid, L"");
            ok &= setValue(L"Applications\\" + program.filename().wstring() + L"\\SupportedTypes", ext, L"");
            // Its default only when no program has the type: another's choice stays.
            const auto now = getDefault(ext);
            if (now.empty() || now == progid) ok &= setValue(ext, L"", progid);
            if (!ok && error.empty()) error = "the registry refused a key of " + std::string(type);
        } else {
            RegDeleteTreeW(HKEY_CURRENT_USER, (L"Software\\Classes\\" + progid).c_str());
            removeValue(ext + L"\\OpenWithProgids", progid);
            removeValue(L"Applications\\" + program.filename().wstring() + L"\\SupportedTypes", ext);
            if (getDefault(ext) == progid) removeValue(ext, L"");
        }
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return error;
}

#elif !defined(__APPLE__)

fs::path dataHome() {
    if (const char* data = std::getenv("XDG_DATA_HOME"); data && *data == '/') return data;
    const char* home = std::getenv("HOME");
    return fs::path(home && *home ? home : "/") / ".local" / "share";
}

// A program of the desktop run, waited for; nothing when it is missing.
void run(const std::vector<std::string>& args) {
    std::vector<char*> argv;
    for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    pid_t pid = 0;
    if (posix_spawnp(&pid, argv[0], nullptr, nullptr, argv.data(), environ) == 0) {
        int status = 0;
        waitpid(pid, &status, 0);
    }
}

// Written only when it changed: a start with the same program changes nothing on the disk.
bool writeIfChanged(const fs::path& file, const std::string& text) {
    {
        std::ifstream in(file, std::ios::binary);
        if (in && std::string(std::istreambuf_iterator<char>(in), {}) == text) return true;
    }
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    try {
        tour::replaceFile(file, text);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

const char* MIME_TYPES = R"(<?xml version="1.0" encoding="UTF-8"?>
<mime-info xmlns="http://www.freedesktop.org/standards/shared-mime-info">
  <mime-type type="application/x-chess-fen">
    <sub-class-of type="text/plain"/>
    <comment>Chess position (FEN)</comment>
    <glob pattern="*.fen"/>
  </mime-type>
  <mime-type type="application/x-chess-epd">
    <sub-class-of type="text/plain"/>
    <comment>Chess positions (EPD)</comment>
    <glob pattern="*.epd"/>
  </mime-type>
</mime-info>
)";

#endif

}  // namespace

bool declares() noexcept {
#if defined(__APPLE__)
    return false;
#else
    return true;
#endif
}

std::set<std::string> chosen(const fs::path& profile) {
    std::set<std::string> out;
    try {
        std::ifstream in(keptFile(profile), std::ios::binary);
        if (!in) return out;
        const auto j = nlohmann::json::parse(in);
        for (const auto& t : j.value("types", std::vector<std::string>{}))
            for (const char* known : TYPES)
                if (t == known) out.insert(t);
    } catch (const std::exception&) {
    }
    return out;
}

std::string desktopFile(const std::set<std::string>& types, const fs::path& program) {
    std::string mime;
    if (types.count(".pgn")) mime += "application/x-chess-pgn;application/vnd.chess-pgn;";
    if (types.count(".fen")) mime += "application/x-chess-fen;";
    if (types.count(".epd")) mime += "application/x-chess-epd;";
    // The Exec key's quoting: a path with spaces in double quotes, its backslashes, quotes, dollars and backticks
    // escaped.
    std::string exec;
    for (const char c : program.string()) {
        if (c == '"' || c == '`' || c == '$' || c == '\\') exec += '\\';
        exec += c;
    }
    return "[Desktop Entry]\n"
           "Type=Application\n"
           "Name=RookStudio\n"
           "GenericName=Chess program\n"
           "Comment=Chess databases, analysis, training and engine tournaments\n"
           "Exec=\"" +
           exec +
           "\" %F\n"
           "Icon=rookstudio\n"
           "Terminal=false\n"
           "Categories=Game;BoardGame;\n" +
           (mime.empty() ? std::string() : "MimeType=" + mime + "\n");
}

std::string declareIn([[maybe_unused]] const fs::path& data, [[maybe_unused]] const std::set<std::string>& types,
                      [[maybe_unused]] const fs::path& program) {
#if defined(_WIN32)
    return declareWindows(types, program);
#elif defined(__APPLE__)
    return {};
#else
    const auto desktop = data / "applications" / "rookstudio.desktop";
    const auto mime    = data / "mime" / "packages" / "rookstudio.xml";
    std::error_code ec;
    if (types.empty()) {
        // Nothing ticked: taken back whole.
        const bool had      = fs::remove(desktop, ec);
        const bool had_mime = fs::remove(mime, ec);
        if (had_mime) run({"update-mime-database", (data / "mime").string()});
        if (had) run({"update-desktop-database", (data / "applications").string()});
        return {};
    }
    if (!writeIfChanged(desktop, desktopFile(types, program))) return "cannot write " + desktop.string();
    // Its icon, beside the system's others.
    const auto icon = data / "icons" / "hicolor" / "256x256" / "apps" / "rookstudio.png";
    if (!fs::exists(icon, ec)) {
        fs::create_directories(icon.parent_path(), ec);
        const auto pixels = logo::icon(256);
        (void)savePng(icon.string(), 256, 256, pixels.data(), 256 * 4, false);
    }
    const bool fen_epd = types.count(".fen") || types.count(".epd");
    if (fen_epd) {
        std::ifstream in(mime, std::ios::binary);
        const bool same = in && std::string(std::istreambuf_iterator<char>(in), {}) == MIME_TYPES;
        in.close();
        if (!same) {
            if (!writeIfChanged(mime, MIME_TYPES)) return "cannot write " + mime.string();
            run({"update-mime-database", (data / "mime").string()});
        }
    } else if (fs::remove(mime, ec)) {
        run({"update-mime-database", (data / "mime").string()});
    }
    run({"update-desktop-database", (data / "applications").string()});
    return {};
#endif
}

std::string choose(const fs::path& profile, const std::set<std::string>& types, const fs::path& program) {
    keep(profile, types);
    if (!declares()) return {};
#if defined(_WIN32) || defined(__APPLE__)
    return declareIn({}, types, program);
#else
    return declareIn(dataHome(), types, program);
#endif
}

void refresh(const fs::path& profile, const fs::path& program) {
    const auto types = chosen(profile);
    if (types.empty() || !declares()) return;
#if defined(_WIN32) || defined(__APPLE__)
    (void)declareIn({}, types, program);
#else
    // The desktop file only when the program moved: its icon and types stay as they were written.
    const auto desktop = dataHome() / "applications" / "rookstudio.desktop";
    std::ifstream in(desktop, std::ios::binary);
    if (in && std::string(std::istreambuf_iterator<char>(in), {}) == desktopFile(types, program)) return;
    in.close();
    (void)declareIn(dataHome(), types, program);
#endif
}

}  // namespace fcg::file_types
