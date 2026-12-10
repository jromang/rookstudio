#include "played_positions.hpp"

#include <algorithm>
#include <fstream>

#include <fmt/include/fmt/format.h>
#include <study/fsrs_json.hpp>

#include "guide.hpp"
#include "i18n.hpp"
#include "storage.hpp"
#include "training.hpp"
#include "ui.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

// About a minute a position played again over GOAL_REVIEW_MOVES moves, for the time the day's review foresees.
constexpr int64_t CARD_MS = 60000;

}  // namespace

std::vector<PositionCard> cardsOfGame(std::span<const GradedMove> moves, bool white, PlayGoal goal, int64_t now,
                                      const study::fsrs::Scheduler& scheduler) {
    std::vector<PositionCard> out;
    for (const auto& m : moves) {
        if (m.grade != MoveGrade::Mistake && m.grade != MoveGrade::Blunder) continue;
        if (std::any_of(out.begin(), out.end(), [&](const PositionCard& c) { return c.fen == m.fen; })) continue;
        PositionCard c;
        c.fen   = m.fen;
        c.white = white;
        c.goal  = goal;
        c.move  = m.move;
        c.best  = m.best_pv.empty() ? std::string() : m.best_pv.front();
        c.loss  = m.lossPawns();
        c.cp    = m.best_cp;
        c.grade = m.grade;
        chess::Board board;
        if (board.setFen(m.fen)) {
            try {
                const auto played = chess::uci::uciToMove(board, m.move);
                c.said            = fmt::format("{} ({:+.2f})", numberedSan(board, played), -c.loss);
                if (!c.best.empty())
                    c.said += ", " + trf("the best {}", numberedSan(board, chess::uci::uciToMove(board, c.best)));
            } catch (const std::exception&) {
            }
        }
        c.at   = now;
        c.card = scheduler.review(study::fsrs::Card{}, study::fsrs::Rating::Again, now);
        out.push_back(std::move(c));
    }
    return out;
}

study::fsrs::Rating playedRating(GoalState state, const GradeCounts& counts, int hints) {
    if (state != GoalState::Reached) return study::fsrs::Rating::Again;
    if (counts.of(MoveGrade::Mistake) + counts.of(MoveGrade::Blunder) > 0 || hints > 0)
        return study::fsrs::Rating::Hard;
    return study::fsrs::Rating::Good;
}

// ---------------------------------------------------------------------------
// The cards

void PositionCards::load() {
    if (cards_) return;
    cards_.emplace();
    std::ifstream in(folder_ / "positions.json", std::ios::binary);
    if (!in) return;
    const auto j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return;
    for (const auto& c : j.value("cards", nlohmann::json::array())) {
        try {
            PositionCard one;
            one.fen   = c.at("fen").get<std::string>();
            one.white = c.value("white", true);
            one.goal  = c.value("goal", PlayGoal::Keep);
            one.move  = c.value("move", std::string());
            one.best  = c.value("best", std::string());
            one.loss  = c.value("loss", 0.0);
            one.cp    = c.value("cp", 0);
            one.grade = c.value("grade", MoveGrade::Mistake);
            one.said  = c.value("said", std::string());
            one.at    = c.value("at", int64_t{0});
            one.card  = c.at("card").get<study::fsrs::Card>();
            if (!one.fen.empty() && one.goal != PlayGoal::None) cards_->push_back(std::move(one));
        } catch (const std::exception&) {
            // A card of another shape is left out; the next save writes the others.
        }
    }
}

bool PositionCards::save() {
    auto cards = nlohmann::json::array();
    for (const auto& c : *cards_)
        cards.push_back({{"fen", c.fen},
                         {"white", c.white},
                         {"goal", c.goal},
                         {"move", c.move},
                         {"best", c.best},
                         {"loss", c.loss},
                         {"cp", c.cp},
                         {"grade", c.grade},
                         {"said", c.said},
                         {"at", c.at},
                         {"card", c.card}});
    std::error_code ec;
    fs::create_directories(folder_, ec);
    return writeJson(folder_ / "positions.json", {{"version", 1}, {"cards", std::move(cards)}});
}

const std::vector<PositionCard>& PositionCards::all() {
    load();
    return *cards_;
}

const PositionCard* PositionCards::find(const std::string& fen) {
    load();
    const auto it = std::find_if(cards_->begin(), cards_->end(), [&](const PositionCard& c) { return c.fen == fen; });
    return it == cards_->end() ? nullptr : &*it;
}

int PositionCards::add(std::span<const PositionCard> cards) {
    load();
    int added = 0;
    for (const auto& c : cards) {
        if (find(c.fen)) continue;
        cards_->push_back(c);
        ++added;
    }
    if (added > 0) (void)save();
    return added;
}

bool PositionCards::grade(const std::string& fen, study::fsrs::Rating rating, int64_t now,
                          const study::fsrs::Scheduler& scheduler) {
    load();
    const auto it = std::find_if(cards_->begin(), cards_->end(), [&](const PositionCard& c) { return c.fen == fen; });
    if (it == cards_->end()) return false;
    it->card = scheduler.review(it->card, rating, now, std::hash<std::string>{}(fen));
    return save();
}

std::vector<const PositionCard*> PositionCards::due(int64_t limit) {
    load();
    std::vector<const PositionCard*> out;
    for (const auto& c : *cards_)
        if (c.card.due <= limit) out.push_back(&c);
    std::stable_sort(out.begin(), out.end(), [](const auto* a, const auto* b) { return a->card.due < b->card.due; });
    return out;
}

std::size_t PositionCards::dueCount(int64_t limit) { return due(limit).size(); }

// ---------------------------------------------------------------------------
// The kind of training

PlayedPositionsPage::PlayedPositionsPage(PlayedPositionsContext& app) : app_(app), cards_(app.profileDir() / "play") {}

int PlayedPositionsPage::gameEnded(std::span<const GradedMove> moves, bool white, PlayGoal goal) {
    return cards_.add(cardsOfGame(moves, white, goal, app_.now(), trainingScheduler()));
}

void PlayedPositionsPage::cardPlayed(const std::string& fen, GoalState state, const GradeCounts& counts, int hints) {
    (void)cards_.grade(fen, playedRating(state, counts, hints), app_.now(), trainingScheduler());
}

void PlayedPositionsPage::drawTodayCards(TodayCards& cards) {
    std::string stat = TR("the Board's position");
    if (const auto* last = app_.lastGoalGame()) {
        const char* result = last->state == GoalState::Reached ? TR("goal reached") : TR("goal not reached");
        stat += " · " +
                (last->accuracy ? trf("the last: {:.0f} %, {}", *last->accuracy, result) : trf("the last: {}", result));
    }
    cards.card("##today_position", ui::Icon::Play, TR("Play a position"),
               TR("A position played against the engine with a goal (win, hold the draw, keep the advantage), each "
                  "move graded."),
               stat, [this] { app_.playBoardPosition(); });
}

ReviewCount PlayedPositionsPage::reviewCount() {
    ReviewCount out;
    out.kind       = ReviewKind::Played;
    const auto day = trainingDay(app_.now());
    out.due        = cards_.dueCount(day.end);
    out.tomorrow   = cards_.dueCount(day.end + study::fsrs::DAY) - out.due;
    out.three_days = cards_.dueCount(day.end + 3 * study::fsrs::DAY) - out.due;
    out.answer_ms  = CARD_MS;
    return out;
}

std::vector<std::size_t> PlayedPositionsPage::reviewSteps() {
    reviewed_.clear();  // a new day's review
    std::vector<std::size_t> out(cards_.dueCount(trainingDay(app_.now()).end));
    for (std::size_t i = 0; i < out.size(); ++i) out[i] = i;
    return out;
}

bool PlayedPositionsPage::startReviewStep(std::size_t) {
    // The longest overdue card not played yet in this review: the cards graded meanwhile change the list.
    for (const auto* c : cards_.due(trainingDay(app_.now()).end)) {
        if (reviewed_.contains(c->fen)) continue;
        reviewed_.insert(c->fen);
        const auto card = *c;
        return app_.playPositionCard(card);
    }
    return false;
}

std::string PlayedPositionsPage::reviewNextLabel(std::size_t) {
    std::size_t n = 0;
    for (const auto* c : cards_.due(trainingDay(app_.now()).end))
        if (!reviewed_.contains(c->fen)) ++n;
    n = std::max<std::size_t>(n, 1);
    return trn("Next: {} moment of a played position", "Next: {} moments of played positions", n, ui::exactCount(n));
}

std::string PlayedPositionsPage::dueWords(std::size_t n) const {
    return trn("moment of a played position", "moments of played positions", n);
}

void PlayedPositionsPage::addFocusWords(FocusWords& words, const std::string&) {
    words.on({"played-review"}, [this] { app_.reviewOnly(ReviewKind::Played); });
}

const char* PlayedPositionsPage::guideTopic() const { return guide::topics::PlayingPosition; }

}  // namespace fcg
