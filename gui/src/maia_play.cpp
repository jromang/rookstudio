#include "maia_play.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>
#include <random>

#include <fmt/include/fmt/format.h>

#include "trash.hpp"

namespace fcg {

namespace fs = std::filesystem;

int maiaRating(int rating) {
    const int held = std::clamp(rating, MAIA_RATING_LOW, MAIA_RATING_HIGH);
    return (held + MAIA_RATING_STEP / 2) / MAIA_RATING_STEP * MAIA_RATING_STEP;
}

int proposedMaiaRating(std::optional<int> against_engines, std::optional<int> lichess_rapid) {
    if (against_engines && *against_engines > 0) return maiaRating(*against_engines);
    if (lichess_rapid && *lichess_rapid > 0) return maiaRating(*lichess_rapid);
    return MAIA_DEFAULT_RATING;
}

int playMaiaRating(int chosen, std::optional<int> against_engines, std::optional<int> lichess_rapid) {
    if (chosen > 0) return maiaRating(chosen);
    return proposedMaiaRating(against_engines, lichess_rapid);
}

int maiaOpponentRating(std::optional<int> against_engines, std::optional<int> lichess_rapid, int own) {
    if (against_engines && *against_engines > 0) return *against_engines;
    if (lichess_rapid && *lichess_rapid > 0) return *lichess_rapid;
    return own;
}

const catalogue::NetworkSet* maia3Set(const catalogue::Catalogue& catalogue) {
    if (const auto* set = catalogue.network("maia3"); set && !set->files.empty()) return set;
    const auto* set = catalogue::builtInCatalogue().network("maia3");
    return set && !set->files.empty() ? set : nullptr;
}

const catalogue::NetworkFile* maia3Default(const catalogue::NetworkSet& set) {
    return set.files.empty() ? nullptr : &set.files.front();
}

fs::path maia3Folder(const fs::path& profile) { return profile / "networks" / "maia3"; }

fs::path maia3File(const fs::path& profile, const catalogue::NetworkFile& file) {
    return maia3Folder(profile) / file.asset;
}

std::vector<const catalogue::NetworkFile*> maia3Models(const fs::path& profile, const catalogue::NetworkSet& set) {
    std::vector<const catalogue::NetworkFile*> out;
    std::error_code ec;
    for (const auto& f : set.files)
        if (fs::is_regular_file(maia3File(profile, f), ec)) out.push_back(&f);
    return out;
}

std::optional<fs::path> maia3Used(const fs::path& profile) {
    // A file is renamed to its name only once whole and checked: what a download left is a ".part".
    std::optional<fs::path> best;
    uint64_t best_size = 0;
    std::error_code ec;
    for (fs::directory_iterator it(maia3Folder(profile), ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || it->path().extension() != ".pt") continue;
        const auto size = it->file_size(ec);
        if (ec) continue;
        if (!best || size > best_size || (size == best_size && it->path() < *best)) {
            best      = it->path();
            best_size = size;
        }
    }
    return best;
}

NetworksDownload downloadMaia3(const fs::path& profile, const catalogue::NetworkSet& set,
                               const catalogue::NetworkFile& file, DownloadProgress* progress,
                               const std::atomic<bool>* cancel,
                               const std::function<std::string(const catalogue::NetworkFile&)>& url_of) {
    NetworksDownload out;
    out.model = file.model;
    std::error_code ec;
    const auto target = maia3File(profile, file);
    if (fs::is_regular_file(target, ec)) {
        out.ok = true;
        return out;
    }
    if (progress) {
        progress->bytes = 0;
        progress->size  = file.size;
    }
    const auto url = url_of ? url_of(file) : set.url(file);
    const auto got = httpDownload(url, target, progress, cancel, file.sha256);
    if (!got.ok) {
        out.cancelled = got.failure.kind == NetFailure::Kind::Cancelled || (cancel && *cancel);
        out.error     = got.error;
        out.net       = got.failure;
        return out;
    }
    out.ok = true;
    return out;
}

std::shared_ptr<const study::Maia3Net> maia3Network(const fs::path& profile, std::string* error) {
    // Read once for the session, by file: a network removed and downloaded again is read again (its time).
    static std::mutex mutex;
    static std::map<std::string, std::pair<fs::file_time_type, std::shared_ptr<const study::Maia3Net>>> kept;
    const auto file = maia3Used(profile);
    if (!file) {
        if (error)
            *error =
                fmt::format("Maia-3 is not in the profile yet ({} has no network).", maia3Folder(profile).string());
        return nullptr;
    }
    std::error_code ec;
    const auto time = fs::last_write_time(*file, ec);
    std::lock_guard lock(mutex);
    if (const auto it = kept.find(file->string()); it != kept.end() && it->second.first == time)
        return it->second.second;
    std::string why;
    auto net = study::Maia3Net::load(*file, why);
    if (!net) {
        if (error) *error = fmt::format("{}: {}", file->string(), why);
        return nullptr;
    }
    auto shared          = std::make_shared<const study::Maia3Net>(std::move(*net));
    kept[file->string()] = {time, shared};
    return shared;
}

fs::path maia1Folder(const fs::path& profile) { return profile / "networks" / "maia"; }

std::vector<OldNetwork> maia1Networks(const fs::path& profile) {
    std::vector<OldNetwork> out;
    std::error_code ec;
    for (fs::directory_iterator it(maia1Folder(profile), ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        const auto size = it->file_size(ec);
        out.push_back({it->path(), ec ? 0 : size});
    }
    std::sort(out.begin(), out.end(), [](const OldNetwork& a, const OldNetwork& b) { return a.file < b.file; });
    return out;
}

bool removeMaia1Networks(const fs::path& profile, std::string& error, const TrashFile& trash) {
    const auto folder = maia1Folder(profile);
    std::error_code ec;
    if (!fs::exists(folder, ec)) return true;
    std::string why;
    const bool moved = trash ? trash(folder, why) : trash::moveToTrash(folder, why);
    if (!moved) {
        error = fmt::format("{}: {}", folder.string(), why);
        return false;
    }
    return true;
}

bool maiaAcceptsDraw(float win, float draw, float loss, int plies) {
    if (win + draw / 2 < MAIA_DRAW_WORSE) return true;
    return plies >= 40 && win - loss <= MAIA_DRAW_EVEN;
}

uint64_t maiaSeed() {
    std::random_device device;
    return (static_cast<uint64_t>(device()) << 32) ^ static_cast<uint64_t>(device());
}

std::optional<BoardMatchSetup::InProcessMove> maiaMove(const study::Maia3Net& net, const chess::Board& start,
                                                       std::span<const chess::Move> moves, int rating, int opponent,
                                                       double uniform) {
    const auto eval = net.evaluate(start, moves, rating, opponent);
    if (eval.moves.empty()) return std::nullopt;
    BoardMatchSetup::InProcessMove out;
    out.uci             = chess::uci::moveToUci(eval.drawn(MAIA_TEMPERATURE, uniform), start.chess960());
    out.share           = eval.moves.front().share;  // how sure it is: its most probable move's, whichever is drawn
    const auto permille = [](float p) { return static_cast<int64_t>(std::lround(p * 1000.0f)); };
    out.wdl             = std::array<int64_t, 3>{permille(eval.win), permille(eval.draw), permille(eval.loss)};
    out.takes_draw      = maiaAcceptsDraw(eval.win, eval.draw, eval.loss, static_cast<int>(moves.size()));
    return out;
}

MaiaPlayer maiaPlayer(std::shared_ptr<const study::Maia3Net> net, int rating, int opponent, uint64_t seed) {
    // One generator for the game, shared by the copies the game makes of the player: one draw a move.
    auto generator = std::make_shared<std::mt19937_64>(seed);
    return [net = std::move(net), rating, opponent, generator](const chess::Board& start,
                                                               std::span<const chess::Move> moves) {
        return maiaMove(*net, start, moves, rating, opponent, study::maiaUniform(*generator));
    };
}

}  // namespace fcg
