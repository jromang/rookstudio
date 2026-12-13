#include "rail.hpp"

#include <algorithm>

#include "i18n.hpp"

namespace fcg::rail {

namespace {

bool holds(const std::vector<views::PageId>& pages, views::PageId page) {
    return std::find(pages.begin(), pages.end(), page) != pages.end();
}

}  // namespace

Dot dot(const Activity& a, const std::vector<views::PageId>& pages) {
    const bool board       = holds(pages, views::PageId::Board);
    const bool tournaments = holds(pages, views::PageId::Tournaments);
    if ((board && a.analysing) || (tournaments && a.games_playing > 0)) return Dot::Running;
    if (board && a.analyser_waiting) return Dot::Waiting;
    return Dot::None;
}

std::vector<std::string> dotLines(const Activity& a, const std::vector<views::PageId>& pages) {
    std::vector<std::string> out;
    if (holds(pages, views::PageId::Board)) {
        if (a.analysing)
            out.emplace_back(TR("The analysis is running."));
        else if (a.analyser_waiting)
            out.emplace_back(TR("The analysis engine waits."));
    }
    if (holds(pages, views::PageId::Tournaments) && a.games_playing > 0) {
        const auto n = static_cast<uint64_t>(a.games_playing);
        out.push_back(trn("{} game being played", "{} games being played", n, a.games_playing));
    }
    return out;
}

}  // namespace fcg::rail
