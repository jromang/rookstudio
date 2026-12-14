#include "theme_data.hpp"

#include <algorithm>
#include <cstring>
#include <iterator>

#include <json.hpp>

#include "store_error.hpp"

namespace fcg::study {

namespace {

constexpr std::string_view FOUND_MAGIC = "RSTHEME1";

template <typename T>
void put(std::string& out, T v) {
    out.append(reinterpret_cast<const char*>(&v), sizeof v);
}

StoreError damaged(std::string_view what) { return StoreError(StoreErrc::Damaged, std::string(what)); }

struct Reader {
    std::string_view bytes;
    std::size_t at = 0;
    template <typename T>
    T get() {
        if (at + sizeof(T) > bytes.size()) throw damaged("damaged themes of the games");
        T v;
        std::memcpy(&v, bytes.data() + at, sizeof v);
        at += sizeof v;
        return v;
    }
};

// Sorted, once each.
void tidy(std::vector<GameId>& ids) {
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
}

}  // namespace

std::string FoundThemes::bytes() const {
    std::string out(FOUND_MAGIC);
    out.reserve(out.size() + 24 + versions.size() * 16 + games.size() * 8);
    put(out, rules);
    put(out, uint32_t{0});  // room for flags
    put(out, static_cast<uint64_t>(versions.size()));
    put(out, static_cast<uint64_t>(games.size()));
    for (const auto& v : versions) {
        put(out, v.id);
        put(out, v.segment);
        put(out, v.local);
    }
    out.append(reinterpret_cast<const char*>(games.data()), games.size() * sizeof(uint64_t));
    return out;
}

FoundThemes FoundThemes::fromBytes(std::string_view bytes) {
    if (bytes.substr(0, FOUND_MAGIC.size()) != FOUND_MAGIC) throw damaged("not a file of themes");
    Reader in{bytes, FOUND_MAGIC.size()};
    FoundThemes t;
    t.rules = in.get<uint32_t>();
    (void)in.get<uint32_t>();
    const auto versions  = in.get<uint64_t>();
    const auto games     = in.get<uint64_t>();
    const auto remaining = bytes.size() - in.at;
    if (versions > remaining / 16 || games > remaining / 8 || versions * 16 + games * 8 != remaining)
        throw damaged("damaged themes of the games");
    t.versions.reserve(versions);
    for (uint64_t i = 0; i < versions; ++i) {
        ThemeVersion v;
        v.id      = in.get<uint64_t>();
        v.segment = in.get<uint32_t>();
        v.local   = in.get<uint32_t>();
        t.versions.push_back(v);
    }
    t.games.resize(games);
    std::memcpy(t.games.data(), bytes.data() + in.at, games * sizeof(uint64_t));
    return t;
}

std::vector<GameId> OwnTheme::all() const {
    std::vector<GameId> out;
    out.reserve(games.size() + found.size());
    std::set_union(games.begin(), games.end(), found.begin(), found.end(), std::back_inserter(out));
    return out;
}

bool OwnTheme::has(GameId id) const {
    return std::binary_search(games.begin(), games.end(), id) || std::binary_search(found.begin(), found.end(), id);
}

const OwnTheme* OwnThemes::find(uint32_t id) const {
    for (const auto& t : themes)
        if (t.id == id) return &t;
    return nullptr;
}

OwnTheme* OwnThemes::find(uint32_t id) {
    for (auto& t : themes)
        if (t.id == id) return &t;
    return nullptr;
}

std::string OwnThemes::path(uint32_t id) const {
    std::string out;
    for (int guard = 0; id != 0 && guard < 64; ++guard) {
        const auto* t = find(id);
        if (!t) break;
        out = out.empty() ? t->name : t->name + " › " + out;
        id  = t->parent;
    }
    return out;
}

int OwnThemes::depth(uint32_t id) const {
    int d = 0;
    for (const auto* t = find(id); t && t->parent != 0 && d < 64; t = find(t->parent)) ++d;
    return d;
}

std::vector<uint32_t> OwnThemes::themesOf(GameId id) const {
    std::vector<uint32_t> out;
    for (const auto& t : themes)
        if (t.has(id)) out.push_back(t.id);
    return out;
}

namespace {

// Whether `id` is `ancestor` or in it, at any depth.
bool within(const OwnThemes& tree, uint32_t id, uint32_t ancestor) {
    for (int guard = 0; id != 0 && guard < 64; ++guard) {
        if (id == ancestor) return true;
        const auto* t = tree.find(id);
        if (!t) return false;
        id = t->parent;
    }
    return false;
}

// The themes in the tree's order: each parent before its children, each level in the order given.
void order(std::vector<OwnTheme>& themes) {
    std::vector<OwnTheme> out;
    out.reserve(themes.size());
    std::vector<char> placed(themes.size(), 0);
    const auto place = [&](auto& self, uint32_t parent, int depth) -> void {
        if (depth > 64) return;
        for (std::size_t i = 0; i < themes.size(); ++i) {
            if (placed[i] || themes[i].parent != parent) continue;
            placed[i] = 1;
            out.push_back(themes[i]);
            self(self, themes[i].id, depth + 1);
        }
    };
    place(place, 0, 0);
    // A theme whose parent is not there (a file made by hand): at the top.
    for (std::size_t i = 0; i < themes.size(); ++i)
        if (!placed[i]) {
            out.push_back(themes[i]);
            out.back().parent = 0;
        }
    themes = std::move(out);
}

}  // namespace

uint32_t OwnThemes::add(std::string name, uint32_t parent) {
    if (parent != 0 && !find(parent)) parent = 0;
    OwnTheme t;
    t.id          = next++;
    t.parent      = parent;
    t.name        = std::move(name);
    const auto id = t.id;
    themes.push_back(std::move(t));
    order(themes);
    return id;
}

bool OwnThemes::remove(uint32_t id) {
    if (!find(id)) return false;
    std::erase_if(themes, [&](const OwnTheme& t) { return within(*this, t.id, id) && t.id != id; });
    std::erase_if(themes, [&](const OwnTheme& t) { return t.id == id; });
    return true;
}

bool OwnThemes::move(uint32_t id, uint32_t parent) {
    auto* t = find(id);
    if (!t || (parent != 0 && (!find(parent) || within(*this, parent, id)))) return false;
    // Last among its new siblings.
    OwnTheme moved = *t;
    moved.parent   = parent;
    std::erase_if(themes, [&](const OwnTheme& o) { return o.id == id; });
    themes.push_back(std::move(moved));
    order(themes);
    return true;
}

std::size_t OwnThemes::file(uint32_t id, const std::vector<GameId>& games) {
    auto* t = find(id);
    if (!t) return 0;
    const auto before = t->games.size();
    t->games.insert(t->games.end(), games.begin(), games.end());
    tidy(t->games);
    return t->games.size() - before;
}

std::string OwnThemes::bytes() const {
    nlohmann::json list = nlohmann::json::array();
    for (const auto& t : themes) {
        nlohmann::json j{{"id", t.id}, {"parent", t.parent}, {"name", t.name}, {"games", t.games}};
        if (!t.rule.empty()) {
            j["rule"]      = t.rule;
            j["rule_name"] = t.rule_name;
            j["found"]     = t.found;
            j["found_of"]  = t.found_of;
        }
        list.push_back(std::move(j));
    }
    return nlohmann::json{{"format", "rookstudio-themes"}, {"version", 1}, {"next", next}, {"themes", list}}.dump(1);
}

OwnThemes OwnThemes::fromBytes(std::string_view bytes) {
    OwnThemes out;
    try {
        const auto j = nlohmann::json::parse(bytes);
        if (j.value("format", std::string()) != "rookstudio-themes") throw damaged("not a file of themes");
        out.next = std::max<uint32_t>(1, j.value("next", uint32_t{1}));
        for (const auto& e : j.at("themes")) {
            OwnTheme t;
            t.id     = e.at("id").get<uint32_t>();
            t.parent = e.value("parent", uint32_t{0});
            t.name   = e.value("name", std::string());
            t.games  = e.value("games", std::vector<GameId>{});
            tidy(t.games);
            t.rule      = e.value("rule", std::string());
            t.rule_name = e.value("rule_name", std::string());
            t.found     = e.value("found", std::vector<GameId>{});
            tidy(t.found);
            t.found_of = e.value("found_of", uint64_t{0});
            if (t.id == 0 || out.find(t.id)) continue;  // a number twice (a file made by hand): the first kept
            out.next = std::max(out.next, t.id + 1);
            out.themes.push_back(std::move(t));
        }
    } catch (const StoreError&) {
        throw;
    } catch (const std::exception& e) {
        throw damaged(std::string("damaged themes: ") + e.what());
    }
    for (auto& t : out.themes)
        if (t.parent == t.id) t.parent = 0;
    order(out.themes);
    return out;
}

}  // namespace fcg::study
