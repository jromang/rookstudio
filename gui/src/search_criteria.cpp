// The search panel's criteria made into a list's filter and the searches, from the fields alone (search_fields.hpp):
// what the panel searches, and what a kept search finds when a theme of the user's follows it (#162).

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include <fmt/include/fmt/format.h>
#include <study/themes.hpp>

#include "search_fields.hpp"

namespace fcg {

void addHeaderCriteria(study::Filter& f, const SearchFields& p, const std::vector<uint32_t>& own_ids) {
    const auto add = [](std::string& to, const char* words) {
        if (*words) to += (to.empty() ? "" : " ") + std::string(words);
    };
    if (p.side == 1)
        add(f.white, p.player.data());
    else if (p.side == 2)
        add(f.black, p.player.data());
    else
        add(f.player, p.player.data());
    if (p.side == 1)
        add(f.black, p.opponent.data());
    else if (p.side == 2)
        add(f.white, p.opponent.data());
    else
        add(f.words, p.opponent.data());
    add(f.words, p.event.data());
    const int from = std::atoi(p.year_from.data()), to = std::atoi(p.year_to.data());
    if (from > 0) f.date_from = study::packDate(fmt::format("{:04d}.01.01", from));
    if (to > 0) f.date_to = study::packDate(fmt::format("{:04d}.12.31", to));
    const auto eco = [](const char* code, char fill) {
        std::string c(code);
        if (c.empty()) return uint16_t{0};
        c[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(c[0])));
        while (c.size() < 3) c += fill;
        return study::packEco(c);
    };
    if (p.eco_from[0]) f.eco_from = eco(p.eco_from.data(), '0');
    if (p.eco_to[0] || p.eco_from[0]) f.eco_to = eco(p.eco_to[0] ? p.eco_to.data() : p.eco_from.data(), '9');
    if (const int elo = std::atoi(p.elo_min.data()); elo > 0) f.elo_min = static_cast<uint16_t>(std::min(elo, 4000));
    if (p.result) f.result = p.result;
    f.damaged = p.damaged;
    if (p.variant >= 0 && p.variant < study::VARIANT_COUNT) f.variant = static_cast<study::Variant>(p.variant);  // #215
    // The headers beyond (#167): the annotator, the round, the length in moves, the average rating, an upset.
    const auto& o = p.more;
    f.annotator   = o.annotator.data();
    f.round       = o.round.data();
    if (const int n = std::atoi(o.moves_min.data()); n > 0) f.plies_min = static_cast<uint32_t>(2 * n - 1);
    if (const int n = std::atoi(o.moves_max.data()); n > 0) f.plies_max = static_cast<uint32_t>(2 * n);
    if (const int n = std::atoi(o.elo_average.data()); n > 0) f.elo_average = static_cast<uint16_t>(std::min(n, 4000));
    if (o.upset) f.upset = static_cast<uint16_t>(std::clamp(std::atoi(o.upset_gap.data()), 1, 2000));
    // A theme (#162): found by the program, with how the side that had it did; or one of the user's, by its id (one the
    // database does not have finds nothing: an id no theme has).
    if (o.theme.rfind("own:", 0) == 0) {
        const auto id = static_cast<uint32_t>(std::strtoul(o.theme.c_str() + 4, nullptr, 10));
        f.own_theme   = std::binary_search(own_ids.begin(), own_ids.end(), id) ? id : ~uint32_t{0};
    } else if (const auto t = study::themeOfKey(o.theme)) {
        f.theme         = static_cast<int>(*t);
        f.theme_outcome = static_cast<uint8_t>(std::clamp(o.theme_outcome, 0, 2));
    }
}

std::optional<std::pair<int, int>> readRange(std::string text) {
    for (std::size_t at; (at = text.find("–")) != std::string::npos;) text.replace(at, std::strlen("–"), "-");
    std::erase(text, ' ');
    if (text.empty()) return std::pair{-1, -1};
    const auto dash   = text.find('-');
    const auto number = [](const std::string& t) -> std::optional<int> {
        if (t.empty() || t.size() > 2 || !std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; }))
            return std::nullopt;
        return std::stoi(t);
    };
    const auto low  = number(text.substr(0, dash));
    const auto high = dash == std::string::npos ? low : number(text.substr(dash + 1));
    if (!low || !high || *low > *high) return std::nullopt;
    return std::pair{*low, *high};
}

std::optional<study::MaterialQuery> materialQueryOf(const SearchFields& fields) {
    study::MaterialQuery q;
    bool any = false;
    for (std::size_t i = 0; i < 10; ++i) {
        const auto range = readRange(fields.material[i].data());
        if (!range || range->first < 0) continue;
        q.low[i]  = static_cast<uint8_t>(range->first);
        q.high[i] = static_cast<uint8_t>(std::min<int>(range->second, q.high[i]));
        any       = true;
    }
    q.plies = static_cast<uint32_t>(std::max(1, fields.material_plies));
    return any ? std::optional(q) : std::nullopt;
}

std::optional<study::PatternQuery> patternQueryOf(const SearchFields& fields) {
    study::PatternQuery q;
    bool any = false;
    for (int sq = 0; sq < 64; ++sq) {
        const int v = fields.pattern[static_cast<std::size_t>(sq)];
        if (v < 0) continue;
        any = true;
        if (v == kEmptySquare)
            q.empty |= uint64_t{1} << sq;
        else
            q.men[static_cast<std::size_t>(v / 6)][static_cast<std::size_t>(v % 6)] |= uint64_t{1} << sq;
    }
    q.only_these_pawns = fields.only_pawns;
    any                = any || q.only_these_pawns[0] || q.only_these_pawns[1];
    return any ? std::optional(q) : std::nullopt;
}

std::optional<study::TextQuery> textQueryOf(const SearchFields& fields) {
    const auto& o = fields.more;
    study::TextQuery q;
    std::string word;
    for (const char c : study::foldText(o.words.data()) + " ") {
        if (c == ' ' || c == ',' || c == ';') {
            if (!word.empty()) q.words.push_back(std::move(word));
            word.clear();
        } else {
            word += c;
        }
    }
    q.any        = o.any;
    q.whole      = o.whole;
    q.comments   = o.comments;
    q.variations = o.variations;
    q.nag        = o.symbol ? static_cast<uint8_t>(std::clamp(o.nag, 1, 255)) : uint8_t{0};
    if (q.words.empty() && !q.comments && !q.variations && !q.nag) return std::nullopt;
    return q;
}

std::optional<study::SearchQuery> endQueryOf(const SearchFields& fields) {
    const int end = fields.more.end;
    if (end <= 0) return std::nullopt;
    if (end == 5) {  // bishops of opposite colours at the end: a character
        study::CharacterQuery q;
        q.bishops = study::CharacterQuery::Bishops::Opposite;
        q.when    = study::CharacterQuery::When::End;
        return q;
    }
    // For each side: pawns, knights, bishops, rooks, queens.
    study::MaterialQuery q;
    q.at_end = true;
    for (int side = 0; side < 2; ++side) {
        const auto at = [&](int kind) { return static_cast<std::size_t>(side * 5 + kind); };
        q.low[at(0)] = 0, q.high[at(0)] = 8;
        switch (end) {
            case 1:  // rooks, without queens or minor pieces
                q.high[at(1)] = q.high[at(2)] = q.high[at(4)] = 0;
                q.low[at(3)] = 1, q.high[at(3)] = 2;
                break;
            case 2:  // queens alone
                q.high[at(1)] = q.high[at(2)] = q.high[at(3)] = 0;
                q.low[at(4)] = 1, q.high[at(4)] = 2;
                break;
            case 3:  // minor pieces alone
                q.high[at(3)] = q.high[at(4)] = 0;
                q.high[at(1)] = q.high[at(2)] = 2;
                q.minors                      = true;
                break;
            default:  // pawns alone
                q.high[at(1)] = q.high[at(2)] = q.high[at(3)] = q.high[at(4)] = 0;
                break;
        }
    }
    return q;
}

study::CharacterQuery characterQueryOf(const SearchFields& fields) {
    const auto& c = fields.character;
    study::CharacterQuery q;
    q.wings          = static_cast<study::CharacterQuery::Wings>(std::clamp(c.wings, 0, 3));
    q.centre         = static_cast<study::CharacterQuery::Centre>(std::clamp(c.centre, 0, 3));
    q.side           = c.side == 1 ? study::BLACK_SIDE : study::WHITE_SIDE;
    q.doubled        = c.doubled;
    q.isolated       = c.isolated;
    q.iqp            = c.iqp;
    q.passed         = c.passed;
    q.queen_majority = c.queen_majority;
    q.king_majority  = c.king_majority;
    q.bishops        = static_cast<study::CharacterQuery::Bishops>(std::clamp(c.bishops, 0, 4));
    q.when           = static_cast<study::CharacterQuery::When>(std::clamp(c.when, 0, 3));
    const int n      = std::max(1, std::atoi(c.moment.data()));
    // At move N: the position before White's Nth move; N moves in a row: 2N plies.
    q.ply = q.when == study::CharacterQuery::When::AtPly ? static_cast<uint32_t>(2 * (n - 1))
                                                         : static_cast<uint32_t>(2 * n);
    return q;
}

std::optional<study::StructureQuery> structureQueryOf(const SearchFields& fields) {
    const auto& s = fields.structure;
    if (!s.taken) return std::nullopt;
    study::StructureQuery q;
    q.pawns      = s.pawns;
    q.distance   = std::clamp(s.distance, 0, 2);
    q.both_sides = s.both_sides;
    q.side       = s.side;
    q.reversed   = s.reversed;
    q.plies      = static_cast<uint32_t>(std::max(1, s.plies));
    return q;
}

std::vector<study::GameId> keptSearchGames(const std::shared_ptr<const study::Snapshot>& snapshot,
                                           const SearchFields& fields, const std::atomic<bool>& cancel) {
    // Its headers: a filter of the list (the user's themes of this snapshot).
    study::Filter filter;
    std::vector<uint32_t> own;
    for (const auto& t : snapshot->ownThemes()->themes) own.push_back(t.id);
    std::sort(own.begin(), own.end());
    addHeaderCriteria(filter, fields, own);
    auto ids = study::makeView(snapshot, filter, study::SortBy::Number, false, 0, &cancel).ids;
    if (cancel) return {};
    // Its searches.
    std::vector<study::SearchQuery> queries;
    if (fields.position && !fields.position_fen.empty()) {
        study::ScanBoard board;
        if (board.setFen(fields.position_fen, false)) queries.push_back(study::PositionQuery{board, {}});
    }
    if (const auto q = materialQueryOf(fields)) queries.push_back(*q);
    const auto full     = fullPattern(fields);
    const auto& l       = fields.language;
    const bool language = !(l.variables.empty() && l.conditions.empty() && l.line.empty());
    if (language && !study::contradiction(full))
        queries.push_back(study::RelationQuery{std::make_shared<const study::PatternMatcher>(full)});
    else if (const auto q = patternQueryOf(fields))
        queries.push_back(*q);
    if (fields.route.squares.size() >= 2) {
        const auto& r = fields.route;
        study::ManoeuvreQuery q;
        q.side           = r.side;
        q.kind           = r.kind;
        q.route          = r.squares;
        q.others_between = r.others_between;
        q.same_man       = r.same_man;
        q.within         = static_cast<uint32_t>(std::max(1, r.within));
        study::ScanBoard board;
        if (r.from_board && !r.board_fen.empty() && board.setFen(r.board_fen, false)) q.from = board;
        queries.push_back(q);
    }
    if (fields.structure.set)
        if (const auto q = structureQueryOf(fields)) queries.push_back(*q);
    if (const auto q = textQueryOf(fields)) queries.push_back(*q);
    if (const auto q = endQueryOf(fields)) queries.push_back(*q);
    if (fields.character.set) queries.push_back(characterQueryOf(fields));
    for (const auto& query : queries) {
        if (cancel || ids.empty()) break;
        std::vector<study::GameId> found;
        for (const auto& hit : study::searchAll(snapshot, query)) found.push_back(hit.id);
        std::vector<study::GameId> both;
        std::set_intersection(ids.begin(), ids.end(), found.begin(), found.end(), std::back_inserter(both));
        ids = std::move(both);
    }
    if (cancel) return {};
    return ids;
}

}  // namespace fcg
