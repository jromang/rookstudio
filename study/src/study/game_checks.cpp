#include "game_checks.hpp"

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <map>
#include <tuple>
#include <unordered_map>

#include "scan_board.hpp"

namespace fcg::study {

namespace {

int daysIn(uint32_t month, uint32_t year) {
    static constexpr int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2) return (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 29 : 28;
    return month >= 1 && month <= 12 ? days[month - 1] : 31;
}

std::string resultText(char r) { return r == '1' ? "1-0" : r == '0' ? "0-1" : r == '=' ? "1/2-1/2" : "*"; }

// White's lead in material on `board`, in pawns (pawn 1, knight and bishop 3, rook 5, queen 9).
int materialLead(const ScanBoard& board) {
    static constexpr int worth[] = {1, 3, 3, 5, 9, 0};
    int lead                     = 0;
    for (int kind = 0; kind < 6; ++kind)
        lead += worth[kind] *
                (std::popcount(board.pieces(WHITE_SIDE, kind)) - std::popcount(board.pieces(BLACK_SIDE, kind)));
    return lead;
}

}  // namespace

std::vector<GameFinding> checkGames(const Snapshot& snapshot, JobProgress& progress, const std::atomic<bool>& cancel) {
    std::vector<GameFinding> out;
    progress.total = snapshot.games();
    progress.done  = 0;
    // A player in a round of an event (its event, site and year): the games; a player's month: the ratings.
    std::map<std::tuple<uint32_t, uint32_t, uint32_t, std::string, uint32_t>, std::vector<GameId>> rounds;
    struct Rated {
        GameId id;
        int elo;
        bool white;
    };
    std::unordered_map<uint64_t, std::vector<Rated>> months;
    for (GameId id = 0; id < snapshot.games(); ++id) {
        if ((id & 0x3FF) == 0) {
            progress.done = id;
            if (cancel) break;
        }
        if (snapshot.deleted(id)) continue;
        const auto n   = snapshot.numbers(id);
        const auto ids = snapshot.rowIds(id);

        // The result against the final position.
        if (!(n.flags & GAME_DAMAGED) && n.plies > 0) {
            const auto moves = snapshot.gameMoves(id);
            ScanBoard board;
            if (startOf(snapshot, id, moves.flags, board)) {
                Cursor cursor(moves.codes, moves.plies);
                for (int code; (code = cursor.next(board)) != Cursor::END;) board.play(board.decode(code));
                const bool check = board.inCheck(), any = board.hasLegalMove();
                GameFinding f;
                f.id       = id;
                f.kind     = FindingKind::Result;
                f.recorded = n.result;
                f.tag      = "Result";
                if (!any && check) {
                    const char expected = board.sideToMove() == WHITE_SIDE ? '0' : '1';
                    if (n.result != expected) {
                        f.sure  = true;
                        f.why   = GameFinding::Why::Mate;
                        f.value = resultText(expected);
                        out.push_back(f);
                    }
                } else if (!any) {
                    if (n.result == '1' || n.result == '0') {
                        f.sure  = true;
                        f.why   = GameFinding::Why::Stalemate;
                        f.value = resultText('=');
                        out.push_back(f);
                    }
                } else if (n.result == '1' || n.result == '0' || n.result == '=') {
                    const int lead     = materialLead(board);
                    const bool against = (n.result == '1' && lead <= -5) || (n.result == '0' && lead >= 5) ||
                                         (n.result == '=' && std::abs(lead) >= 6);
                    if (against) {
                        f.why      = GameFinding::Why::Material;
                        f.material = lead;
                        f.value    = resultText(lead > 0 ? '1' : '0');
                        out.push_back(f);
                    }
                }
            }
        }

        // A day the month does not have.
        const uint32_t year = n.date >> 9, month = (n.date >> 5) & 15, day = n.date & 31;
        if (year && month && day && static_cast<int>(day) > daysIn(month, year)) {
            GameFinding f;
            f.id    = id;
            f.kind  = FindingKind::Date;
            f.date  = n.date;
            f.tag   = "Date";
            f.value = dateText(year << 9 | month << 5 | static_cast<uint32_t>(daysIn(month, year)));
            out.push_back(f);
        }

        // The rounds of an event, a player's months.
        const auto round = std::string(snapshot.row(id).round);
        if (!round.empty() && round != "?" && round != "-") {
            rounds[{ids.event, ids.site, year, round, ids.white}].push_back(id);
            rounds[{ids.event, ids.site, year, round, ids.black}].push_back(id);
        }
        if (year && month) {
            const uint64_t ym = uint64_t{year} * 12 + month;
            if (n.white_elo) months[(uint64_t{ids.white} << 20) | ym].push_back({id, n.white_elo, true});
            if (n.black_elo) months[(uint64_t{ids.black} << 20) | ym].push_back({id, n.black_elo, false});
        }
    }
    progress.done = progress.total.load();
    for (const auto& [key, games] : rounds) {
        if (games.size() < 2) continue;
        for (const auto id : games) {
            GameFinding f;
            f.id    = id;
            f.kind  = FindingKind::Round;
            f.name  = std::string(snapshot.shownName(std::get<4>(key)));
            f.round = std::get<3>(key);
            out.push_back(f);
        }
    }
    for (auto& [key, rated] : months) {
        if (rated.size() < 4) continue;
        std::vector<int> elos;
        for (const auto& r : rated) elos.push_back(r.elo);
        std::nth_element(elos.begin(), elos.begin() + static_cast<std::ptrdiff_t>(elos.size() / 2), elos.end());
        const int median = elos[elos.size() / 2];
        for (const auto& r : rated) {
            if (std::abs(r.elo - median) <= 300) continue;
            GameFinding f;
            f.id     = r.id;
            f.kind   = FindingKind::Rating;
            f.name   = std::string(snapshot.shownName(static_cast<uint32_t>(key >> 20)));
            f.elo    = r.elo;
            f.median = median;
            f.games  = static_cast<int>(rated.size()) - 1;
            f.tag    = r.white ? "WhiteElo" : "BlackElo";
            f.value  = std::to_string(median);
            out.push_back(f);
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const GameFinding& a, const GameFinding& b) {
        return a.kind != b.kind ? a.kind < b.kind : a.id < b.id;
    });
    return out;
}

}  // namespace fcg::study
