#include "opening_catalogue.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <functional>
#include <unordered_map>
#include <utility>

#include "query.hpp"
#include "scan_board.hpp"

namespace fcg::study {

namespace {

// The letters U+0100 to U+017F stand for, without their accents: "č" a "c", "ł" an "l".
constexpr char EXTENDED_A[129] =
    "aaaaaaccccccccdd"
    "ddeeeeeeeeeegggg"
    "gggghhhhiiiiiiii"
    "iiiijjkkklllllll"
    "lllnnnnnnnnnoooo"
    "oooorrrrrrssssss"
    "ssttttttuuuuuuuu"
    "uuuuwwyyyzzzzzzs";

// A name in its parts: "French Defense: Advance Variation, Paulsen Attack" is "French Defense", "Advance Variation",
// "Paulsen Attack".
std::vector<std::string_view> nameParts(std::string_view name) {
    std::vector<std::string_view> out;
    std::size_t at = 0;
    for (;;) {
        const auto end = name.find_first_of(":,", at);
        out.push_back(name.substr(at, end == std::string_view::npos ? std::string_view::npos : end - at));
        if (end == std::string_view::npos) break;
        at = end + 1;
        while (at < name.size() && name[at] == ' ') ++at;
    }
    return out;
}

// A variation's name under its parent's: what follows the parts they share ("Euwe Variation" for "French Defense:
// Advance Variation, Euwe Variation" under "French Defense: Advance Variation, Paulsen Attack"). A top's, after its
// family's part when it has more ("Colle System" for "Queen's Pawn Game: Colle System"), else the whole name.
std::string shownName(std::string_view name, const std::string* parent) {
    const auto parts = nameParts(name);
    std::size_t same = 0;
    if (parent) {
        const auto theirs = nameParts(*parent);
        while (same < parts.size() && same < theirs.size() && parts[same] == theirs[same]) ++same;
    } else {
        same = 1;
    }
    if (same >= parts.size()) return std::string(name);
    std::string out;
    for (std::size_t i = same; i < parts.size(); ++i) out += (out.empty() ? "" : ", ") + std::string(parts[i]);
    return out;
}

// A move as the search compares it: without its check mark nor its symbols.
std::string_view bare(std::string_view san) {
    while (!san.empty() && (san.back() == '+' || san.back() == '#' || san.back() == '!' || san.back() == '?'))
        san.remove_suffix(1);
    return san;
}

bool file(char c) { return c >= 'a' && c <= 'h'; }
bool rank(char c) { return c >= '1' && c <= '8'; }

// Whether `s` (without its check mark) is written as a move in SAN: "Nf3", "Nbd7", "R1e2", "exd5", "e8=Q", "O-O".
bool looksLikeSan(std::string_view s) {
    if (s == "O-O" || s == "O-O-O") return true;
    if (s.size() < 2) return false;
    if (std::string_view("KQRBN").find(s[0]) != std::string_view::npos) {
        auto rest = s.substr(1);
        if (rest.size() < 2 || !file(rest[rest.size() - 2]) || !rank(rest.back())) return false;
        rest.remove_suffix(2);
        if (!rest.empty() && rest.back() == 'x') rest.remove_suffix(1);
        if (!rest.empty() && file(rest.front())) rest.remove_prefix(1);
        if (!rest.empty() && rank(rest.front())) rest.remove_prefix(1);
        return rest.empty();
    }
    if (!file(s[0])) return false;
    std::size_t at = 1;
    if (s.size() >= 4 && s[1] == 'x' && file(s[2])) at = 3;
    if (at >= s.size() || !rank(s[at])) return false;
    ++at;
    if (at < s.size() && s[at] == '=') ++at;
    if (at < s.size() && std::string_view("QRBN").find(s[at]) != std::string_view::npos) ++at;
    return at == s.size();
}

// Whether `line` plays `moves` in a row from its ply `ply`, or from any when it is negative.
bool plays(const std::vector<std::string>& line, const std::vector<std::string>& moves, int ply) {
    if (moves.size() > line.size()) return false;
    const auto from = [&](std::size_t at) {
        for (std::size_t i = 0; i < moves.size(); ++i)
            if (bare(line[at + i]) != moves[i]) return false;
        return true;
    };
    if (ply >= 0) return static_cast<std::size_t>(ply) + moves.size() <= line.size() && from(ply);
    for (std::size_t at = 0; at + moves.size() <= line.size(); ++at)
        if (from(at)) return true;
    return false;
}

}  // namespace

std::string_view catalogueFamily(std::string_view name) { return name.substr(0, name.find_first_of(":,")); }

std::string foldName(std::string_view text) {
    const auto folded = foldText(text);
    std::string out;
    out.reserve(folded.size());
    for (std::size_t i = 0; i < folded.size(); ++i) {
        const auto c = static_cast<unsigned char>(folded[i]);
        if (c == '\'') continue;
        if ((c == 0xC4 || c == 0xC5) && i + 1 < folded.size()) {
            const auto next = static_cast<unsigned char>(folded[i + 1]);
            if (next >= 0x80 && next <= 0xBF) {
                out += EXTENDED_A[(c - 0xC4) * 64 + (next - 0x80)];
                ++i;
                continue;
            }
        }
        // The typographic apostrophe, U+2019.
        if (c == 0xE2 && i + 2 < folded.size() && static_cast<unsigned char>(folded[i + 1]) == 0x80 &&
            static_cast<unsigned char>(folded[i + 2]) == 0x99) {
            i += 2;
            continue;
        }
        out += static_cast<char>(c);
    }
    return out;
}

OpeningCatalogue::OpeningCatalogue(const OpeningNames& names) : names_(&names) {
    const auto count = names.size();
    keys_.resize(count);
    folded_.resize(count);
    places_.resize(count);
    ScanBoard start;
    start.setFen(chess::constants::STARTPOS, false);
    for (std::size_t i = 0; i < count; ++i) {
        auto board = start;
        for (const auto& san : names[i].moves) {
            const auto move = board.parseSan(san);
            if (!move) break;  // never: the table kept only the lines that replay
            board.play(*move);
        }
        keys_[i]   = board.key();
        folded_[i] = foldName(names[i].name);
    }

    // The families, in the table's order, each with its lines.
    std::vector<std::string_view> family_names;
    std::vector<std::vector<std::size_t>> members;
    std::unordered_map<std::string_view, std::size_t> family_of;
    for (std::size_t i = 0; i < count; ++i) {
        const auto family     = catalogueFamily(names[i].name);
        const auto [it, new_] = family_of.try_emplace(family, family_names.size());
        if (new_) {
            family_names.push_back(family);
            members.emplace_back();
        }
        members[it->second].push_back(i);
    }

    std::vector<std::vector<std::size_t>> entries_of;  // by family, the lines of each of its variations
    for (std::size_t f = 0; f < family_names.size(); ++f) {
        auto lines = members[f];
        std::stable_sort(lines.begin(), lines.end(),
                         [&](std::size_t a, std::size_t b) { return names[a].moves.size() < names[b].moves.size(); });
        struct Node {
            std::size_t entry = 0;
            std::vector<std::size_t> kept;
            int parent = -1;
        };
        std::vector<Node> nodes;
        std::unordered_map<std::string, std::size_t> by_moves;  // a line's moves joined, to its line in the table
        std::unordered_map<std::size_t, int> node_of;           // a line of the table, to its variation
        for (const auto e : lines) {
            const auto& moves = names[e].moves;
            // The moves of each of its starts, joined: the longest one a line of the family plays is its parent's.
            std::vector<std::string> starts(moves.size() + 1);
            for (std::size_t k = 1; k <= moves.size(); ++k) starts[k] = starts[k - 1] + moves[k - 1] + ' ';
            std::optional<std::size_t> before;
            for (std::size_t k = moves.size(); k-- > 1;)
                if (const auto it = by_moves.find(starts[k]); it != by_moves.end()) {
                    before = it->second;
                    break;
                }
            by_moves.try_emplace(starts[moves.size()], e);
            int parent = -1;
            if (before) {
                // The name of a variation it is under, kept: the line belongs to it.
                int up = node_of.at(*before);
                for (; up >= 0; up = nodes[static_cast<std::size_t>(up)].parent)
                    if (names[nodes[static_cast<std::size_t>(up)].entry].name == names[e].name) break;
                if (up >= 0) {
                    nodes[static_cast<std::size_t>(up)].kept.push_back(e);
                    node_of[e] = up;
                    continue;
                }
                parent = node_of.at(*before);
            }
            node_of[e] = static_cast<int>(nodes.size());
            nodes.push_back({e, {}, parent});
        }
        // Each one's variations by their ECO codes, then their lengths, then their names; the tree in that order.
        std::vector<std::vector<int>> under(nodes.size() + 1);  // the tops last
        for (std::size_t i = 0; i < nodes.size(); ++i)
            under[nodes[i].parent < 0 ? nodes.size() : static_cast<std::size_t>(nodes[i].parent)].push_back(
                static_cast<int>(i));
        const auto order = [&](int a, int b) {
            const auto& x = names[nodes[static_cast<std::size_t>(a)].entry];
            const auto& y = names[nodes[static_cast<std::size_t>(b)].entry];
            if (x.eco != y.eco) return x.eco < y.eco;
            if (x.moves.size() != y.moves.size()) return x.moves.size() < y.moves.size();
            return x.name < y.name;
        };
        for (auto& list : under) std::stable_sort(list.begin(), list.end(), order);
        CatalogueFamily family;
        family.name = std::string(family_names[f]);
        std::vector<int> placed(nodes.size(), -1);
        const std::function<void(std::size_t, int, int)> walk = [&](std::size_t list, int parent, int depth) {
            for (const int n : under[list]) {
                const auto& node = nodes[static_cast<std::size_t>(n)];
                CatalogueVariation v;
                v.entry  = node.entry;
                v.kept   = node.kept;
                v.parent = parent;
                v.depth  = depth;
                const auto* above =
                    parent >= 0 ? &names[family.variations[static_cast<std::size_t>(parent)].entry] : nullptr;
                v.shown                             = shownName(names[node.entry].name, above ? &above->name : nullptr);
                v.from                              = above ? above->moves.size() : 0;
                placed[static_cast<std::size_t>(n)] = static_cast<int>(family.variations.size());
                family.variations.push_back(std::move(v));
                walk(static_cast<std::size_t>(n), placed[static_cast<std::size_t>(n)], depth + 1);
            }
        };
        walk(nodes.size(), -1, 0);
        for (const auto e : members[f]) {
            const auto& eco = names[e].eco;
            if (family.first_eco.empty() || eco < family.first_eco) family.first_eco = eco;
            if (eco > family.last_eco) family.last_eco = eco;
            if (!eco.empty() && eco[0] >= 'A' && eco[0] <= 'E')
                family.letters |= static_cast<uint8_t>(1 << (eco[0] - 'A'));
        }
        families_.push_back(std::move(family));
    }
    std::stable_sort(families_.begin(), families_.end(), [](const CatalogueFamily& a, const CatalogueFamily& b) {
        if (a.variations.size() != b.variations.size()) return a.variations.size() > b.variations.size();
        return a.name < b.name;
    });
    for (std::size_t f = 0; f < families_.size(); ++f) {
        for (std::size_t v = 0; v < families_[f].variations.size(); ++v) {
            const auto& variation    = families_[f].variations[v];
            places_[variation.entry] = {f, v};
            for (const auto k : variation.kept) places_[k] = {f, v};
            const auto& eco = names[variation.entry].eco;
            if (!eco.empty() && eco[0] >= 'A' && eco[0] <= 'E') ++by_letter_[static_cast<std::size_t>(eco[0] - 'A')];
            ++variations_;
        }
    }
}

std::size_t OpeningCatalogue::variations(char letter) const noexcept {
    return letter >= 'A' && letter <= 'E' ? by_letter_[static_cast<std::size_t>(letter - 'A')] : 0;
}

std::optional<OpeningCatalogue::Place> OpeningCatalogue::find(std::string_view name) const {
    for (std::size_t f = 0; f < families_.size(); ++f)
        for (std::size_t v = 0; v < families_[f].variations.size(); ++v)
            if ((*names_)[families_[f].variations[v].entry].name == name) return Place{f, v};
    return std::nullopt;
}

CatalogueQuery catalogueQuery(std::string_view text) {
    CatalogueQuery q;
    std::optional<int> numbered;  // the first move's ply, given by its number
    std::optional<int> pending;   // a number written alone, for the move after it
    std::size_t at = 0;
    while (at < text.size()) {
        while (at < text.size() && (text[at] == ' ' || text[at] == '\t' || text[at] == ',')) ++at;
        auto end = text.find_first_of(" \t,", at);
        if (end == std::string_view::npos) end = text.size();
        auto token = text.substr(at, end - at);
        at         = end;
        if (token.empty()) continue;
        // A move's number, alone ("3.", "3...", "3…") or before its move ("3.e5", "3…c5").
        std::size_t digits = 0;
        while (digits < token.size() && token[digits] >= '0' && token[digits] <= '9') ++digits;
        if (digits > 0 && digits < token.size() && (token[digits] == '.' || token.substr(digits).starts_with("…"))) {
            const int number = std::atoi(std::string(token.substr(0, digits)).c_str());
            auto rest        = token.substr(digits);
            bool black       = false;
            if (rest.starts_with("…")) {
                black = true;
                rest.remove_prefix(std::string_view("…").size());
            } else {
                std::size_t dots = 0;
                while (dots < rest.size() && rest[dots] == '.') ++dots;
                black = dots >= 2;
                rest.remove_prefix(dots);
            }
            pending.reset();
            if (number > 0) pending = (number - 1) * 2 + (black ? 1 : 0);
            if (rest.empty()) continue;
            token = rest;
        }
        std::string move(bare(token));
        for (auto& c : move)
            if (c == '0') c = 'O';  // castling written with zeros
        if (looksLikeSan(move)) {
            if (q.moves.empty()) numbered = pending;
            pending.reset();
            q.moves.push_back(std::move(move));
            continue;
        }
        pending.reset();  // a number before a word is no move's
        // An ECO code, or its start: a letter from A to E and one or two figures.
        const auto letter = std::toupper(static_cast<unsigned char>(token[0]));
        if ((token.size() == 2 || token.size() == 3) && letter >= 'A' && letter <= 'E' &&
            std::all_of(token.begin() + 1, token.end(), [](char c) { return c >= '0' && c <= '9'; })) {
            std::string eco(token);
            eco[0] = static_cast<char>(letter);
            q.ecos.push_back(std::move(eco));
            continue;
        }
        if (auto word = foldName(token); !word.empty()) q.words.push_back(std::move(word));
    }
    if (q.moves.empty()) return q;
    if (numbered) {
        q.ply = *numbered;
        return q;
    }
    // A line from the start when its moves are legal from there.
    ScanBoard board;
    board.setFen(chess::constants::STARTPOS, false);
    q.ply = 0;
    for (const auto& m : q.moves) {
        const auto move = board.parseSan(m);
        if (!move) {
            q.ply = -1;
            break;
        }
        board.play(*move);
    }
    return q;
}

bool matches(const OpeningCatalogue& catalogue, const CatalogueVariation& variation, const CatalogueQuery& query) {
    const auto& names = catalogue.names();
    const auto& first = names[variation.entry];
    const auto& name  = catalogue.folded(variation.entry);
    for (const auto& w : query.words)
        if (name.find(w) == std::string::npos) return false;
    if (!query.ecos.empty() && std::none_of(query.ecos.begin(), query.ecos.end(),
                                            [&](const std::string& e) { return first.eco.starts_with(e); }))
        return false;
    if (!query.moves.empty() && !plays(first.moves, query.moves, query.ply) &&
        std::none_of(variation.kept.begin(), variation.kept.end(),
                     [&](std::size_t k) { return plays(names[k].moves, query.moves, query.ply); }))
        return false;
    return true;
}

std::vector<std::vector<uint64_t>> catalogueGames(const OpeningCatalogue& catalogue, const std::vector<TreeBase>& bases,
                                                  const std::atomic<bool>& cancel) {
    const auto count = catalogue.names().size();
    std::vector<std::vector<uint64_t>> out(bases.size(), std::vector<uint64_t>(count, 0));
    for (std::size_t b = 0; b < bases.size(); ++b) {
        const auto& base = bases[b];
        if (!base.tree || !base.snapshot || base.tree->stale(*base.snapshot)) continue;
        for (std::size_t e = 0; e < count; ++e) {
            if (cancel) return {};
            if (const auto answer = base.tree->at(*base.snapshot, catalogue.key(e))) out[b][e] = answer->total.games;
        }
    }
    return out;
}

std::optional<std::size_t> lastNamed(const OpeningNames& names, std::span<const chess::Move> path) {
    chess::Board walk;
    ScanBoard scan;
    std::optional<std::size_t> named;
    for (const auto& m : path) {
        walk.makeMove(m);
        if (!scan.set(walk)) break;
        if (const auto n = names.at(scan.key())) named = n;
    }
    return named;
}

}  // namespace fcg::study
