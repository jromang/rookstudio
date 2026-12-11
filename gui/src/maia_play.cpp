#include "maia_play.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>

#include <fmt/include/fmt/format.h>

namespace fcg {

namespace fs = std::filesystem;

int nearestBand(int rating) {
    int best = MAIA_BANDS.front();
    for (const int b : MAIA_BANDS)
        if (std::abs(b - rating) < std::abs(best - rating)) best = b;
    return best;
}

std::optional<int> ratingAgainstEngines() { return std::nullopt; }  // #217 gives it

int proposedBand(std::optional<int> against_engines, std::optional<int> lichess_rapid) {
    if (against_engines && *against_engines > 0) return nearestBand(*against_engines);
    if (lichess_rapid && *lichess_rapid > 0) return nearestBand(*lichess_rapid);
    return MAIA_DEFAULT_BAND;
}

int playBand(int band, std::optional<int> against_engines, std::optional<int> lichess_rapid) {
    if (std::find(MAIA_BANDS.begin(), MAIA_BANDS.end(), band) != MAIA_BANDS.end()) return band;
    return proposedBand(against_engines, lichess_rapid);
}

fs::path maiaFolder(const fs::path& profile) { return profile / "networks" / "maia"; }

fs::path maiaFile(const fs::path& profile, int band) {
    return maiaFolder(profile) / fmt::format("maia-{}.pb.gz", band);
}

bool maiaPresent(const fs::path& profile, int band) {
    std::error_code ec;
    return fs::is_regular_file(maiaFile(profile, band), ec);
}

std::vector<int> maiaBands(const fs::path& profile) {
    std::vector<int> out;
    std::error_code ec;
    for (const int b : MAIA_BANDS)
        if (fs::is_regular_file(maiaFile(profile, b), ec)) out.push_back(b);
    return out;
}

uint64_t maiaBytes(const fs::path& profile) {
    uint64_t total = 0;
    std::error_code ec;
    for (const int b : maiaBands(profile)) {
        const auto size = fs::file_size(maiaFile(profile, b), ec);
        if (!ec) total += size;
    }
    return total;
}

bool removeMaiaNetworks(const fs::path& profile, std::string& error) {
    std::error_code ec;
    fs::remove_all(maiaFolder(profile), ec);
    if (ec) {
        error = fmt::format("{}: {}", maiaFolder(profile).string(), ec.message());
        return false;
    }
    return true;
}

const catalogue::NetworkSet* maiaSet(const catalogue::Catalogue& catalogue) {
    if (const auto* set = catalogue.network("maia")) return set;
    return catalogue::builtInCatalogue().network("maia");
}

NetworksDownload downloadMaia(const fs::path& profile, const catalogue::NetworkSet& set, std::span<const int> bands,
                              NetworksProgress* progress, const std::atomic<bool>* cancel,
                              const std::function<std::string(const catalogue::NetworkFile&)>& url_of) {
    NetworksDownload out;
    std::vector<const catalogue::NetworkFile*> wanted;
    std::error_code ec;
    for (const int b : bands) {
        const auto* file = set.band(b);
        if (!file) {
            out.error = fmt::format("the catalogue has no network for {}", b);
            return out;
        }
        if (fs::is_regular_file(maiaFile(profile, b), ec)) {
            out.bands.push_back(b);
            continue;
        }
        wanted.push_back(file);
    }
    if (progress) {
        uint64_t total = 0;
        for (const auto* f : wanted) total += f->size;
        progress->total = total;
        progress->done  = 0;
    }
    for (const auto* f : wanted) {
        if (progress) {
            progress->band       = f->band;
            progress->file.bytes = 0;
            progress->file.size  = f->size;
        }
        const auto url = url_of ? url_of(*f) : set.url(*f);
        const auto got =
            httpDownload(url, maiaFile(profile, f->band), progress ? &progress->file : nullptr, cancel, f->sha256);
        if (!got.ok) {
            out.cancelled = got.failure.kind == NetFailure::Kind::Cancelled || (cancel && *cancel);
            out.error     = got.error;
            out.net       = got.failure;
            return out;
        }
        out.bands.push_back(f->band);
        if (progress) {
            progress->done += f->size;
            progress->file.bytes = 0;
        }
    }
    std::sort(out.bands.begin(), out.bands.end());
    out.ok = true;
    return out;
}

std::shared_ptr<const study::MaiaNet> maiaNetwork(const fs::path& profile, int band, std::string* error) {
    // Read once for the session, by file: a network removed and downloaded again is read again (its time).
    static std::mutex mutex;
    static std::map<std::string, std::pair<fs::file_time_type, std::shared_ptr<const study::MaiaNet>>> kept;
    const auto file = maiaFile(profile, band);
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) {
        if (error) *error = fmt::format("The Maia {} network is not in the profile ({}).", band, file.string());
        return nullptr;
    }
    const auto time = fs::last_write_time(file, ec);
    std::lock_guard lock(mutex);
    if (const auto it = kept.find(file.string()); it != kept.end() && it->second.first == time)
        return it->second.second;
    std::string why;
    auto net = study::MaiaNet::load(file, why);
    if (!net) {
        if (error) *error = fmt::format("{}: {}", file.string(), why);
        return nullptr;
    }
    auto shared         = std::make_shared<const study::MaiaNet>(std::move(*net));
    kept[file.string()] = {time, shared};
    return shared;
}

bool maiaAcceptsDraw(float win, float draw, float loss, int plies) {
    if (win + draw / 2 < MAIA_DRAW_WORSE) return true;
    return plies >= 40 && win - loss <= MAIA_DRAW_EVEN;
}

std::optional<BoardMatchSetup::InProcessMove> maiaMove(const study::MaiaNet& net, const chess::Board& start,
                                                       std::span<const chess::Move> moves) {
    const auto eval = net.evaluate(start, moves);
    if (eval.moves.empty()) return std::nullopt;
    BoardMatchSetup::InProcessMove out;
    out.uci             = chess::uci::moveToUci(eval.best(), start.chess960());
    const auto permille = [](float p) { return static_cast<int64_t>(std::lround(p * 1000.0f)); };
    out.wdl             = std::array<int64_t, 3>{permille(eval.win), permille(eval.draw), permille(eval.loss)};
    out.takes_draw      = maiaAcceptsDraw(eval.win, eval.draw, eval.loss, static_cast<int>(moves.size()));
    return out;
}

}  // namespace fcg
