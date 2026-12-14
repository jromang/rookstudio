#include "move_quality.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <unordered_set>

#include <fmt/include/fmt/format.h>
#include <json.hpp>

#include <chess.hpp>
#include <study/imported_game.hpp>
#include <study/variant.hpp>

#include "board_text.hpp"
#include "game_graph.hpp"
#include "review_stats.hpp"
#include "storage.hpp"

namespace fcg {

namespace fs = std::filesystem;

void QualityCell::add(std::optional<double> accuracy, int count) {
    if (!accuracy || count <= 0) return;
    sum += *accuracy * count;
    moves += count;
    ++games;
}

void QualityCell::add(const QualityCell& other) {
    sum += other.sum;
    moves += other.moves;
    games += other.games;
}

std::optional<double> QualityCell::accuracy() const {
    if (moves <= 0) return std::nullopt;
    return sum / moves;
}

QualitySide qualitySide(const ReplayGame& game, bool white, const GameReview& review, QualitySource source,
                        const GameDifficulty* difficulty) {
    QualitySide out;
    out.source        = source;
    const auto judged = reviewMoves(game, false, review);
    const auto phases = gamePhases(game, false);
    const int side    = white ? 0 : 1;
    std::vector<std::optional<commentary::Difficulty>> sharp;
    if (difficulty && difficulty->complete(game.moves.size())) {
        sharp           = difficulties(*difficulty);
        out.sharp_known = true;
    }
    std::vector<double> acc, wts;
    std::array<std::vector<double>, 3> phase_acc, phase_wts, standing_acc, standing_wts;
    std::array<std::vector<double>, 2> sharp_acc, sharp_wts;
    double worst = -1;
    for (const auto& f : moveFigures(game, false, review, judged, phases)) {
        if (f.side != side) continue;
        ++out.moves;
        acc.push_back(f.accuracy);
        wts.push_back(f.weight);
        out.loss += f.loss;
        if (f.best) {
            ++out.agree_of;
            if (*f.best) ++out.agree;
        }
        if (f.judgement != Judgement::None) ++out.judgements[static_cast<std::size_t>(f.judgement) - 1];
        const auto p = static_cast<std::size_t>(f.phase);
        phase_acc[p].push_back(f.accuracy);
        phase_wts[p].push_back(f.weight);
        // The evaluation before the move, the mover's: winning, equal, losing (the positions between in neither).
        const int standing = f.before >= quality_rule::WINNING           ? 0
                             : std::abs(f.before) <= quality_rule::EQUAL ? 1
                             : f.before <= -quality_rule::WINNING        ? 2
                                                                         : -1;
        if (standing >= 0) {
            standing_acc[static_cast<std::size_t>(standing)].push_back(f.accuracy);
            standing_wts[static_cast<std::size_t>(standing)].push_back(f.weight);
        }
        // Sharp (sharp or very sharp, #202) or calm (calm or technical), where the game's short pass measured it.
        if (static_cast<std::size_t>(f.ply) < sharp.size() && sharp[static_cast<std::size_t>(f.ply)]) {
            const bool is_sharp = sharp[static_cast<std::size_t>(f.ply)]->level >= commentary::Sharpness::Sharp;
            sharp_acc[is_sharp ? 0 : 1].push_back(f.accuracy);
            sharp_wts[is_sharp ? 0 : 1].push_back(f.weight);
        }
        // From a winning position: the move that gave back the most.
        if (f.before >= quality_rule::WINNING && f.loss > worst) {
            worst    = f.loss;
            out.slip = f.ply;
        }
    }
    out.accuracy = combinedAccuracy(acc, wts);
    for (std::size_t p = 0; p < 3; ++p) {
        out.phase[p].add(combinedAccuracy(phase_acc[p], phase_wts[p]), static_cast<int>(phase_acc[p].size()));
        out.standing[p].add(combinedAccuracy(standing_acc[p], standing_wts[p]),
                            static_cast<int>(standing_acc[p].size()));
    }
    for (std::size_t s = 0; s < 2; ++s)
        out.sharpness[s].add(combinedAccuracy(sharp_acc[s], sharp_wts[s]), static_cast<int>(sharp_acc[s].size()));
    return out;
}

QualityFigures poolQuality(const std::vector<QualityEntry>& entries) {
    QualityFigures out;
    double accuracy = 0, loss = 0;
    int accuracies = 0, agree = 0;
    for (const auto& e : entries) {
        const auto& s = e.side;
        if (s.source == QualitySource::None) continue;
        ++out.games;
        ++(s.source == QualitySource::Review ? out.from_reviews : out.from_evals);
        out.moves += s.moves;
        loss += s.loss;
        agree += s.agree;
        out.agreement_moves += s.agree_of;
        for (std::size_t j = 0; j < 3; ++j) out.judgements[j] += s.judgements[j];
        if (s.accuracy) {
            accuracy += *s.accuracy;
            ++accuracies;
        }
        for (std::size_t p = 0; p < 3; ++p) {
            out.phase[p].add(s.phase[p]);
            out.standing[p].add(s.standing[p]);
        }
        if (s.sharp_known) {
            ++out.sharp_games;
            for (std::size_t k = 0; k < 2; ++k) out.sharpness[k].add(s.sharpness[k]);
        }
        // Against weaker or stronger players: 100 points or more apart, both ratings known.
        if (e.own > 0 && e.opponent > 0) {
            if (e.opponent <= e.own - quality_rule::STRONGER) out.weaker.add(s.accuracy, s.moves);
            if (e.opponent >= e.own + quality_rule::STRONGER) out.stronger.add(s.accuracy, s.moves);
        }
        // A winning position they did not win.
        if (s.slip >= 0) {
            ++out.winning;
            if (e.points && *e.points < 1.0) {
                ++(*e.points > 0 ? out.drawn : out.lost);
                out.points_lost += 1.0 - *e.points;
                out.slipped.emplace_back(e.game, s.slip);
            }
        }
    }
    if (accuracies > 0) out.accuracy = accuracy / accuracies;
    if (out.moves > 0) {
        out.average_loss = loss / out.moves;
        out.blunders     = 100.0 * out.judgements[2] / out.moves;
    }
    if (out.agreement_moves > 0) out.agreement = static_cast<double>(agree) / out.agreement_moves;
    return out;
}

// ---------------------------------------------------------------------------------------------------------------------
// "Plays like": the sums kept

fs::path playsLikeNetworkFile(const fs::path& profile) { return profile / "networks" / "maia3" / PLAYS_LIKE_FILE; }

std::string playsLikeNetworkId(const fs::path& profile) {
    std::error_code ec;
    const auto file = playsLikeNetworkFile(profile);
    if (!fs::is_regular_file(file, ec)) return {};
    const auto bytes = fs::file_size(file, ec);
    if (ec) return {};
    return fmt::format("{} {}", PLAYS_LIKE_FILE, bytes);
}

namespace {

fs::path playsLikeFile(const fs::path& analyses, const std::string& key) {
    return analyses / (key + ".plays-like.json");
}

nlohmann::json gridJson() {
    auto out = nlohmann::json::array();
    for (const int r : study::plays_like::GRID) out.push_back(r);
    return out;
}

}  // namespace

std::optional<study::PlaysLikeSums> keptPlaysLike(const fs::path& analyses, const std::string& key,
                                                  const std::string& network, bool white, int opponent) {
    const auto j = readJson<nlohmann::json>(playsLikeFile(analyses, key));
    if (!j || !j->is_object()) return std::nullopt;
    try {
        if (j->value("key", "") != key || j->value("network", "") != network ||
            j->value("grid", nlohmann::json()) != gridJson())
            return std::nullopt;
        for (const auto& s : j->at("sides")) {
            if (s.value("white", false) != white || s.value("opponent", -1) != opponent) continue;
            const auto& sums = s.at("sums");
            if (!sums.is_array() || sums.size() != study::plays_like::GRID.size()) return std::nullopt;
            study::PlaysLikeSums out;
            out.moves = s.value("moves", 0);
            for (std::size_t r = 0; r < out.sums.size(); ++r) out.sums[r] = sums[r].get<double>();
            return out;
        }
    } catch (...) {
    }
    return std::nullopt;
}

bool keepPlaysLike(const fs::path& analyses, const std::string& key, const std::string& network, bool white,
                   int opponent, const study::PlaysLikeSums& sums) {
    nlohmann::json j;
    // The sides kept by the same network on the same grid stay; another's are read again.
    if (auto was = readJson<nlohmann::json>(playsLikeFile(analyses, key));
        was && was->is_object() && was->value("key", "") == key && was->value("network", "") == network &&
        was->value("grid", nlohmann::json()) == gridJson() && was->contains("sides") && was->at("sides").is_array())
        j = std::move(*was);
    else
        j = {{"key", key}, {"network", network}, {"grid", gridJson()}, {"sides", nlohmann::json::array()}};
    auto& sides = j["sides"];
    for (auto it = sides.begin(); it != sides.end();)
        if (it->value("white", false) == white && it->value("opponent", -1) == opponent)
            it = sides.erase(it);
        else
            ++it;
    nlohmann::json side = {{"white", white}, {"opponent", opponent}, {"moves", sums.moves}};
    side["sums"]        = nlohmann::json::array();
    for (const double v : sums.sums) side["sums"].push_back(v);
    sides.push_back(std::move(side));
    std::error_code ec;
    fs::create_directories(analyses, ec);
    return writeJson(playsLikeFile(analyses, key), j);
}

// ---------------------------------------------------------------------------------------------------------------------
// A place's games read

std::optional<study::PlaysLike> PlaysLikeTally::estimate(study::PlaysLikeClass speed) const {
    return study::playsLike(speed, sums, games);
}

namespace {

// The share of its moves a game's evaluations score.
double scoredShare(const ReplayGame& game) {
    if (game.moves.empty()) return 0;
    std::size_t scored = 0;
    for (const auto& m : game.moves) scored += m.score.has_value();
    return static_cast<double>(scored) / static_cast<double>(game.moves.size());
}

int ratingOf(const ReplayGame& game, const char* tag) {
    const auto text = game.header(tag);
    if (text.empty() || !std::isdigit(static_cast<unsigned char>(text.front()))) return 0;
    return std::atoi(text.c_str());
}

std::optional<std::pair<GameReview, QualitySource>> ownEvaluations(const ReplayGame& game, bool* partial) {
    if (!evaluationsAnnotated(game)) return std::nullopt;
    if (scoredShare(game) >= quality_rule::EVALS_SHARE)
        if (auto review = commentsReview(game)) return std::make_pair(std::move(*review), QualitySource::Evals);
    if (partial) *partial = true;
    return std::nullopt;
}

}  // namespace

std::optional<std::pair<GameReview, QualitySource>> qualityReview(const fs::path& analyses, const ReplayGame& game,
                                                                  bool* partial) {
    if (auto review = loadReview(analyses, game); review && review->complete(game.moves.size()))
        return std::make_pair(std::move(*review), QualitySource::Review);
    return ownEvaluations(game, partial);
}

QualityTable collectQuality(const QualityAsk& ask, study::JobProgress& progress, const std::atomic<bool>& cancel) {
    QualityTable out;
    out.players.resize(ask.subjects);
    std::vector<std::vector<QualityEntry>> entries(ask.subjects);
    progress.total = ask.games.size();
    progress.done  = 0;
    // The files of the store, listed once: a game without one is not opened.
    std::unordered_set<std::string> reviews, sums;
    {
        std::error_code ec;
        for (fs::directory_iterator it(ask.analyses, ec), end; !ec && it != end; it.increment(ec)) {
            const auto name = it->path().filename().string();
            if (name.size() == 16 + 5 && name.ends_with(".json")) reviews.insert(name.substr(0, 16));
            if (name.size() == 16 + 16 && name.ends_with(".plays-like.json")) sums.insert(name.substr(0, 16));
        }
    }
    const auto difficulty_dir = ask.analyses.parent_path() / "difficulty";
    std::unordered_set<std::string> seen;  // a game in two databases counted once
    for (uint32_t k = 0; k < ask.games.size(); ++k) {
        if (cancel.load(std::memory_order_relaxed)) {
            out.cancelled = true;
            break;
        }
        ++progress.done;
        const auto& ref = ask.games[k];
        const auto* snap =
            ref.source < ask.sources.size() && ask.sources[ref.source] ? ask.sources[ref.source].get() : nullptr;
        if (!snap || ref.id >= snap->games()) {
            ++out.left_out;
            continue;
        }
        const auto stored = snap->game(ref.id);
        // Chess's finished games: neither a variant's (#215) nor Chess960's, nor one being played (R17).
        if (study::lichessVariant(stored.variant) || stored.chess960 || stored.plies == 0 || stored.result == '*') {
            ++out.left_out;
            continue;
        }
        std::string error;
        const auto game = readPgnGame(study::importedPgn(stored), error);
        if (!game || game->moves.empty()) {
            ++out.left_out;
            continue;
        }
        const auto key = reviewKey(*game);
        if (!seen.insert(fmt::format("{} {} {} {}", key, game->header("White"), game->header("Black"),
                                     game->header("Date")))
                 .second)
            continue;
        ++out.games;
        const auto plies = static_cast<uint32_t>(game->moves.size());
        // Its analysis: a review kept, else its own evaluations.
        bool partial = false;
        std::optional<std::pair<GameReview, QualitySource>> analysis;
        if (reviews.contains(key))
            if (auto review = loadReview(ask.analyses, *game); review && review->complete(plies))
                analysis = std::make_pair(std::move(*review), QualitySource::Review);
        if (!analysis) analysis = ownEvaluations(*game, &partial);
        std::optional<GameDifficulty> difficulty;
        if (analysis && analysis->second == QualitySource::Review) difficulty = loadDifficulty(difficulty_dir, *game);
        QualityTodo todo;
        todo.game  = k;
        todo.key   = key;
        todo.plies = plies;
        if (!analysis) {
            todo.review = true;
            out.plies_to_review += plies;
            if (partial) ++out.partial_evals;
        } else {
            ++(analysis->second == QualitySource::Review ? out.reviewed : out.from_evals);
        }
        const std::array<int, 2> ratings{ratingOf(*game, "WhiteElo"), ratingOf(*game, "BlackElo")};
        const std::array<std::optional<double>, 2> points =
            stored.result == '1'   ? std::array<std::optional<double>, 2>{1.0, 0.0}
            : stored.result == '0' ? std::array<std::optional<double>, 2>{0.0, 1.0}
                                   : std::array<std::optional<double>, 2>{0.5, 0.5};
        const auto speed  = study::playsLikeClass(game->header("TimeControl"), game->header("Event"));
        const bool usable = (game->start_fen.empty() || game->start_fen == chess::constants::STARTPOS) &&
                            plies >= static_cast<uint32_t>(study::plays_like::MIN_PLIES);
        for (std::size_t side = 0; side < 2; ++side) {
            const auto subject = ref.subject[side];
            if (subject == NO_SUBJECT || subject >= ask.subjects) continue;
            auto& p = out.players[subject];
            ++p.games;
            if (analysis)
                entries[subject].push_back({qualitySide(*game, side == 0, analysis->first, analysis->second,
                                                        difficulty ? &*difficulty : nullptr),
                                            k, points[side], ratings[side], ratings[1 - side]});
            if (!usable) {
                ++p.not_read;
                continue;
            }
            if (speed == study::PlaysLikeClass::None) {
                ++p.too_fast;
                continue;
            }
            auto& tally   = p.plays_like[speed == study::PlaysLikeClass::Blitz ? 0 : 1];
            const int opp = ratings[1 - side];
            if (opp <= 0) {
                ++tally.unrated;
                continue;
            }
            if (!ask.network.empty() && sums.contains(key))
                if (const auto kept = keptPlaysLike(ask.analyses, key, ask.network, side == 0, opp)) {
                    ++tally.games;
                    for (std::size_t r = 0; r < tally.sums.size(); ++r) tally.sums[r] += kept->sums[r];
                    continue;
                }
            ++tally.waiting;
            if (ask.network.empty()) continue;  // the 5M first
            todo.maia[side]     = true;
            todo.opponent[side] = opp;
            ++out.sides_to_read;
            out.plies_to_read += plies / 2;
        }
        if (todo.review || todo.maia[0] || todo.maia[1]) out.todo.push_back(todo);
    }
    for (std::size_t s = 0; s < ask.subjects; ++s) out.players[s].figures = poolQuality(entries[s]);
    return out;
}

}  // namespace fcg
