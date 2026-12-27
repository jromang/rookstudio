// The Play page (#83, mockup M12, board 4): a game against an engine of the library, its strength, its openings and a
// handicap chosen here; the game played on the Board page, its aids hidden until its end ("Show them" marks it), its
// takebacks and hints counted; its end, saved with its settings in its tags, its review, a rematch; a game RookStudio
// closed during, back at the next launch.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <memory>
#include <random>
#include <regex>

#include <SDL3/SDL.h>
#include <fmt/include/fmt/format.h>
#include <imgui.h>

#include <study/ctg.hpp>
#include <study/import.hpp>
#include <study/repertoire.hpp>
#include <study/scan_board.hpp>
#include <tour/pgn_file.hpp>
#include <tour/polyglot.hpp>
#include <tour/util.hpp>

#include "app.hpp"
#include "board_text.hpp"
#include "engine_play.hpp"
#include "game_analysis.hpp"
#include "guide.hpp"
#include "i18n.hpp"
#include "key_bindings.hpp"
#include "keyboard.hpp"
#include "maia_play.hpp"
#include "mistakes_page.hpp"
#include "play_rules.hpp"
#include "played_positions.hpp"
#include "run.hpp"
#include "tactics_left.hpp"
#include "training.hpp"
#include "training_page.hpp"
#include "ui.hpp"
#include "visit_cards.hpp"
#include "widgets.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

float px(float v) { return v * ImGui::GetFontSize() / 16.0f; }

constexpr double RESIGN_SECONDS = 4.0;  // "Resign…" waits so long for Enter or a second click

// The moves the databases' games give the engine at a position, asked on the game's thread: none when a tree does not
// read (#139: its records damaged), the engine then playing from there; why, in the log.
std::vector<OpeningChoice> treeChoices(const study::MovesAt& moves, const chess::Board& board) {
    std::vector<OpeningChoice> out;
    study::ScanBoard scan;
    if (!scan.setFen(board.getFen(), board.chess960())) return out;
    std::optional<study::TreeAnswer> answer;
    try {
        answer = moves(scan);
    } catch (const std::exception& e) {
        (void)loggedStoreError(
            trf("The engine's openings could not be read: {}; it plays from here.", storeErrorText(e)), e);
        return out;
    }
    if (!answer) return out;
    for (const auto& m : answer->moves) {
        if (m.code == study::TreeMove::END) continue;
        if (const auto move = study::moveOfCode(board, scan, m.code)) out.push_back({*move, m.stats.games, false});
    }
    return out;
}

// A tooltip for the item just drawn, also when it is disabled, its lines wrapped.
void tip(const std::string& text) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

using ui::beginTinted;
using ui::chip;
using ui::endTinted;
using ui::mix;
using ui::primaryButton;
using ui::wrapped;

// "· Against an engine · On Lichess": the part shown underlined; true when another is clicked.
bool partLink(const char* label, bool shown) {
    const auto at   = ImGui::GetCursorScreenPos();
    const auto size = ImGui::CalcTextSize(label);
    const bool clicked =
        ImGui::InvisibleButton(fmt::format("##part_{}", label).c_str(), ImVec2(size.x, ImGui::GetFrameHeight()));
    const bool hovered = ImGui::IsItemHovered();
    if (hovered && !shown) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    auto* dl      = ImGui::GetWindowDrawList();
    const float y = at.y + (ImGui::GetFrameHeight() - size.y) * 0.5f;
    dl->AddText(ImVec2(at.x, y), ImGui::GetColorU32(shown || hovered ? ImGuiCol_Text : ImGuiCol_TextDisabled), label);
    if (shown)
        dl->AddLine(ImVec2(at.x, y + size.y + px(2)), ImVec2(at.x + size.x, y + size.y + px(2)), ui::ACCENT, px(2));
    return clicked && !shown;
}

// A card's heading, as a fieldset's legend.
void heading(const char* text) {
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}

// The PGN tag of a game, set or replaced.
void setTag(ReplayGame& game, const std::string& key, const std::string& value) {
    std::erase_if(game.headers, [&](const auto& h) { return h.first == key; });
    game.headers.emplace_back(key, value);
}

const char* colourName(bool white) { return white ? TR("White") : TR("Black"); }

constexpr std::string_view PLAYER_PREFIX = "Lichess · ";

}  // namespace

// ---------------------------------------------------------------------------
// The choice, the games played

PlaySettings& App::playSettings() {
    if (!play_settings_) play_settings_ = readPlaySettings(storage_.root());
    return *play_settings_;
}

void App::savePlaySettings() {
    if (play_settings_) (void)writePlaySettings(storage_.root(), *play_settings_);
}

const std::vector<PlayedGame>& App::playedGames() {
    if (!played_games_) played_games_ = readPlayedGames(playFolder());
    return *played_games_;
}

std::string App::playLock() const {
    if (liveGameOn())
        return TR(
            "One of your games is being played live on Lichess: no game against an engine meanwhile (fair "
            "play).");
    if (boardSession()) return TR("Once the exercise on the Board is over.");  // a training session (#76, #80–#82)
    if (engine_game_ && !engine_game_->over) return TR("A game against an engine is being played on the Board.");
    if (board_.match && board_.match_state.running) return TR("Once the game played on the board is over.");
    return {};
}

App::PlayStart App::playStart(const PlaySettings& s, std::string* why, int chess960) {
    PlayStart out;
    const auto rules = s.rules;
    const auto fail  = [&](std::string text) {
        if (why) *why = std::move(text);
        return PlayStart{};
    };
    // One of Lichess's variants (#215): its own start, or the Board's game of that variant where it stands.
    if (study::lichessVariant(rules)) {
        out.variant = rules;
        if (!s.from_board) {
            out.fen = std::string(study::variantStartFen(rules));
            return out;
        }
        if (auto off = boardPositionOff(rules, board_.variant); !off.empty()) return fail(std::move(off));
        const auto board = boardPosition(board_.game, board_.variant, board_.ply);
        if (board.end().over()) return fail(TR("The Board's position ends its game: nothing is left to play there."));
        out.fen = board.fen();
        return out;
    }
    if (s.from_board) {
        if (auto off = boardPositionOff(rules, board_.variant); !off.empty()) return fail(std::move(off));
        out.chess960 = rules == study::Variant::Chess960 || board_.chess960;
        out.fen      = boardFen();
        return out;
    }
    // A pawn game of "From" (point 11): chess's rules.
    if (rules == study::Variant::Standard && !s.pawn_game.empty())
        if (const auto* pawns = pawnGame(s.pawn_game)) {
            out.fen = pawns->fen;
            return out;
        }
    out.chess960 = rules == study::Variant::Chess960;
    out.fen      = rulesStartFen(rules, chess960 >= 0 ? chess960 : s.chess960_number);
    return out;
}

std::string App::playStartFen(const PlaySettings& s, chess::Color engine_side, std::string* why, int chess960_number) {
    const auto start = playStart(s, why, chess960_number);
    if (start.fen.empty()) return {};
    // A variant's start (#215): its own, nothing given.
    if (start.variant != study::Variant::Standard) return start.fen;
    const bool chess960 = start.chess960;
    std::string fen     = start.fen;
    if (s.handicap != Handicap::None) {
        const auto given = handicapFen(fen, s.handicap, engine_side, chess960);
        if (!given) {
            if (why)
                *why = chess960 ? std::string(TR("No handicap in Chess960."))
                                : trf("The engine cannot give {} in this position.", handicapName(s.handicap));
            return {};
        }
        fen = *given;
    }
    if (const auto problem = positionProblem(fen, chess960); !problem.empty()) {
        if (why) *why = problem;
        return {};
    }
    return fen;
}

OpeningBook::Source App::openingSource(const PlaySettings& s, chess::Color engine_side, std::string& text,
                                       std::string& tag, std::string& note, uint64_t& least, bool build) {
    text     = TR("its own");
    tag      = "engine";
    least    = 1;
    auto& sh = shelf();
    switch (s.openings) {
        case Openings::Own:
            return {};
        case Openings::Databases: {
            std::vector<study::TreeBase> bases;
            std::string name;
            for (std::size_t i = 0; i < sh.entries().size(); ++i) {
                const auto& e = sh.entries()[i];
                if (e.source || (!s.database.empty() && e.folder.string() != s.database)) continue;
                if (const auto src = sh.treeSource(i); src && src->tree) {
                    bases.push_back({src->snapshot, src->tree});
                    name = e.name;
                }
            }
            if (bases.empty()) {
                note = TR("No database with its opening tree: the engine plays from the first move.");
                return {};
            }
            text = s.database.empty() ? std::string(TR("the moves of your databases")) : trf("the moves of “{}”", name);
            tag  = s.database.empty() ? std::string("databases") : "database " + name;
            least = OPENING_LEAST;
            if (!build) return {};
            return [moves = study::treeMoves(std::move(bases))](const chess::Board& board) {
                return treeChoices(moves, board);
            };
        }
        case Openings::Player: {
            for (std::size_t i = 0; i < sh.entries().size(); ++i) {
                const auto& e = sh.entries()[i];
                if (e.source || e.folder.string() != s.player) continue;
                const auto src = sh.treeSource(i);
                if (!src || !src->tree) break;
                const auto player = e.name.rfind(PLAYER_PREFIX, 0) == 0 ? e.name.substr(PLAYER_PREFIX.size()) : e.name;
                text              = trf("the games of {}", player);
                tag               = "player " + player;
                least             = OPENING_LEAST;
                if (!build) return {};
                auto moves = study::playerMoves({src->snapshot, src->tree}, player, engine_side == chess::Color::WHITE);
                return [moves](const chess::Board& board) { return treeChoices(moves, board); };
            }
            note = TR("The player's games are no longer there: the engine plays from the first move.");
            return {};
        }
        case Openings::Repertoire: {
            auto& reps = repertoires();
            for (std::size_t i = 0; i < reps.entries().size(); ++i) {
                const auto& r = reps.entries()[i];
                if (r.name != s.repertoire) continue;
                if (r.side == engine_side) {
                    note = trf("“{}” prepares the engine's colour: it plays from the first move.", r.name);
                    return {};
                }
                text = trf("your repertoire “{}”", r.name);
                tag  = "repertoire " + r.name;
                if (!build) return {};
                auto map = std::make_shared<const study::Repertoire>(reps.map(i));
                return [map](const chess::Board& board) {
                    std::vector<OpeningChoice> out;
                    study::ScanBoard scan;
                    if (!scan.setFen(board.getFen(), board.chess960())) return out;
                    const auto* at = map->at(scan.key());
                    if (!at || at->own) return out;
                    for (std::size_t k = 0; k < at->moves.size(); ++k)
                        if (const auto move = study::moveOfCode(board, scan, at->moves[k].code))
                            out.push_back({*move, 1, k == 0});
                    return out;
                };
            }
            note = TR("The repertoire is no longer there: the engine plays from the first move.");
            return {};
        }
        case Openings::Book: {
            const auto it =
                std::find_if(books_.begin(), books_.end(), [&](const BookEntry& b) { return b.path == s.book; });
            if (it == books_.end()) {
                note = TR("The book is no longer in your library: the engine plays from the first move.");
                return {};
            }
            text = trf("the book “{}”", it->name);
            tag  = "book " + it->name;
            if (!build) return {};
            try {
                if (study::isCtg(it->path)) {
                    auto ctg = std::make_shared<const study::CtgBook>(it->path);
                    return [ctg](const chess::Board& board) {
                        std::vector<OpeningChoice> out;
                        if (const auto answer = ctg->at(board))
                            for (const auto& m : answer->moves)
                                if (!m.avoid)
                                    out.push_back(
                                        {m.move, m.games ? std::max<uint64_t>(1, m.games->games) : 1, m.main});
                        return out;
                    };
                }
                auto book = std::make_shared<tour::PolyglotBook>(fs::path(it->path));
                // A book that learns plays what it learnt (#181).
                if (it->learns) book->setLearnt(tour::learntWeights(tour::learningRecordFile(it->path)));
                return [book](const chess::Board& board) {
                    std::vector<OpeningChoice> out;
                    for (const auto& c : book->moves(board)) out.push_back({c.move, c.weight, false});
                    return out;
                };
            } catch (const std::exception& e) {
                text = TR("its own");
                tag  = "engine";
                note = trf("“{}” cannot be read ({}): the engine plays from the first move.", it->name, e.what());
                return {};
            }
        }
    }
    return {};
}

// ---------------------------------------------------------------------------
// The game

bool App::engineGameRunning() const { return engine_game_ && !engine_game_->over; }

bool App::engineGameHidesAids() const { return engine_game_ && !engine_game_->over && !engine_game_->aids; }

BoardMatchSetup App::engineGameSetup(const KeptGame& kept, const EngineEntry& engine, const std::string& me,
                                     std::string* openings_text, std::string* openings_tag) {
    BoardMatchSetup setup;
    const bool white   = kept.white;
    setup.first        = white ? me : engine.name;
    setup.second       = white ? engine.name : me;
    setup.first_clock  = kept.clocks[0];
    setup.second_clock = kept.clocks[1];
    setup.fen          = kept.start_fen;
    setup.chess960     = kept.chess960;
    setup.variant      = kept.variant;  // one of Lichess's, played by its rules (#215)
    setup.human        = white ? 0 : 1;
    setup.depth[white ? 1 : 0] = kept.strength.depth;
    setup.nodes =
        white ? std::array<uint64_t, 2>{0, kept.strength.nodes} : std::array<uint64_t, 2>{kept.strength.nodes, 0};
    // A tournament's game (#219): its name.
    setup.event = kept.tournament.empty() ? std::string("RookStudio game against an engine") : kept.tournament_name;
    if (!kept.tournament.empty()) setup.round = std::to_string(kept.tournament_round);
    setup.ponder = kept.settings.ponder;  // thinking on the user's time (#218)
    // The human-like opponent (#129): Maia-3's move at its rating (#252), told the user's (point 5), computed here, no
    // engine started; it does not ponder, and thinks as a player would (humanThinkMs()). Its moves are drawn as players
    // of its rating play them, from a seed of the game's own: a game resumed from current.json gets a new one.
    if (kept.strength.maia > 0) {
        setup.ponder = false;
        if (auto net = maia3Network(storage_.root())) {
            const int rating   = kept.strength.maia;
            const int opponent = maiaOpponentRating(ratingAgainstEngines(), lichessRapidRating(), rating);
            setup.in_process   = maiaPlayer(std::move(net), rating, opponent, maiaSeed());
        }
    }
    // An engine playing for practical chances (#129): at full strength, its time weighing the user's replies, not
    // pondering.
    if (kept.strength.practical) {
        setup.ponder = false;
        chancesSetup(setup);
    }
    // An engine leaving tactics (#216): its checks by the analysis engine, the time it would think anyway; no
    // pondering.
    if (kept.settings.way == PlayWay::Tactics && kept.strength.maia <= 0 && !kept.strength.practical) {
        setup.ponder = false;
        tacticsSetup(setup, kept, engine);
    }
    // The engine's openings, asked from the game's thread.
    std::string text, tag, note;
    uint64_t least = 1;
    if (auto source =
            openingSource(kept.settings, white ? chess::Color::BLACK : chess::Color::WHITE, text, tag, note, least)) {
        std::random_device seed;
        auto book  = std::make_shared<OpeningBook>(std::move(source), kept.settings.vary, least, seed());
        setup.book = [book](const chess::Board& board) { return book->move(board); };
    }
    if (openings_text) *openings_text = note.empty() ? text : text + " · " + note;
    if (openings_tag) *openings_tag = tag;
    setup.tags = {{"Strength", strengthTag(kept.strength)}, {"Openings", tag}};
    if (kept.settings.handicap != Handicap::None) {
        // The man given, as the start before it said it.
        const auto engine_side   = white ? chess::Color::BLACK : chess::Color::WHITE;
        const std::string before = kept.settings.from_board ? std::string() : std::string(chess::constants::STARTPOS);
        auto given = before.empty() ? std::string() : handicapTag(before, kept.settings.handicap, engine_side);
        if (given.empty()) given = handicapName(kept.settings.handicap);
        setup.tags.emplace_back("Handicap", given);
    }
    return setup;
}

void App::takeBoardFor(const BoardMatchSetup& setup, bool remember) {
    auto& b = board_;
    // The game shown gives way to the one played: among the recent games, with its list and its changes.
    if (remember) rememberBoardGame();
    if (online_game_) online_game_->shown = false;  // a game on Lichess goes on meanwhile (#84)
    board_origin_.reset();
    b.undo.clear();
    b.redo.clear();
    b.start_notes = {};
    b.comment_edit.reset();
    b.changes       = {};
    b.match_version = 0;
    b.match_state   = {};
    b.watching      = true;
    b.play_anyway   = false;
    b.flipped_game  = -1;
    b.chess960      = setup.chess960;
    b.variant       = boardVariant(setup.chess960, setup.variant);  // a variant's game drawn by its rules (#215)
    b.title         = fmt::format("{} – {} · {}", setup.first, setup.second, clockText(setup.first_clock));
    b.message.clear();
}

bool App::startEngineGame(std::optional<chess::Color> colour, const PositionStart* start, const TourStart* tour) {
    play_error_.clear();
    if (const auto lock = playLock(); !lock.empty()) {
        play_error_ = lock;
        return false;
    }
    auto& chosen = playSettings();
    if (!tour) syncPlayLevel(chosen);  // "At your level" (#217): the Elo of the rating as it stands now
    // The rules (#215): what they turn off is off for this game, the choice kept for chess's next one. A position
    // played again with its goal (#208) is chess. A tournament's game (#219): the tournament's settings.
    PlaySettings s = tour ? tour->settings : chosen;
    if (start) {
        s.rules = study::Variant::Standard;
        s.pawn_game.clear();
    }
    applyRules(s);
    // The human-like opponent (#129): Maia-3 at its rating (#252), its name the game's.
    const bool human         = s.way == PlayWay::Human;
    const int band           = human ? (tour ? maiaRating(s.band) : humanRating()) : 0;
    const EngineEntry* found = human                                 ? nullptr
                               : s.rules == study::Variant::Standard ? engineNamed(s.engine)
                                                                     : playRulesEngine(s);
    std::shared_ptr<const study::Maia3Net> maia;
    if (human) {
        std::string why;
        maia = maia3Network(storage_.root(), &why);
        if (!maia) {
            play_error_ = maia3Present() ? why
                                         : std::string(TR("Maia-3 is not in your profile yet: download it on the Play "
                                                          "page first (Like a human, Enter)."));
            return false;
        }
    } else if (!found || found->inactive) {
        play_error_ = s.rules == study::Variant::Standard
                          ? std::string(TR("Choose the engine you play against."))
                          : trf("No engine of your library plays {}: Fairy-Stockfish does (the engine picker), or "
                                "any engine whose UCI_Variant setting offers it.",
                                variantInSentence(s.rules));
        return false;
    }
    std::mt19937 rng(std::random_device{}());
    bool white = colour ? *colour == chess::Color::WHITE : s.colour == 2 ? rng() % 2 == 0 : s.colour == 0;
    if (start) white = start->white;
    if (tour) white = tour->white;
    const auto engine_side = white ? chess::Color::BLACK : chess::Color::WHITE;
    std::string why;
    // Chess960 at random (#215): its position drawn now.
    const int chess960 =
        s.rules == study::Variant::Chess960 ? chess960Number(s.chess960_number, static_cast<int>(rng())) : -1;
    const auto rules_start = start ? PlayStart{} : playStart(s, nullptr, chess960);
    auto fen               = start ? start->fen : playStartFen(s, engine_side, &why, chess960);
    if (start && !(why = positionProblem(fen, false)).empty()) fen.clear();
    if (fen.empty()) {
        play_error_ = why;
        return false;
    }
    EngineEntry engine;
    if (found) {
        engine = *found;
    } else {
        engine.name = maiaName(band);  // the opponent's name in the game and its tags (#252: "Maia-3 1500")
    }
    KeptGame kept;
    kept.settings = s;
    if (start) {
        // A position played again (#208): from there, its goal, nothing given.
        kept.settings.from_board = false;
        kept.settings.handicap   = Handicap::None;
        kept.settings.goal       = start->goal;
        kept.settings.goal_moves = start->moves;
    }
    if (tour) {
        // A tournament's game (#219): which, so that its end is recorded there.
        kept.tournament       = tour->id;
        kept.tournament_name  = tour->name;
        kept.tournament_game  = static_cast<int>(tour->game);
        kept.tournament_round = tour->round;
    }
    kept.engine    = engine.name;
    kept.strength  = human                         ? Strength{0, 0, band, false, maia->size()}
                     : s.way == PlayWay::Practical ? Strength{0, 0, 0, true}  // full strength (#129)
                                                   : strengthFor(s, engine);
    kept.white     = white;
    kept.chess960  = !start && rules_start.chess960;
    kept.variant   = start ? study::Variant::Standard : rules_start.variant;  // (#215)
    kept.start_fen = fen;
    // The goal (#208): its moves graded by the analysis engine, never in Chess960.
    if (kept.settings.goal != PlayGoal::None && !kept.chess960 && analysisEngine()) {
        auto& goal          = kept.goal;
        goal.goal           = kept.settings.goal;
        goal.moves          = start ? start->moves : goalHasSpan(goal.goal) ? kept.settings.goal_moves : 0;
        kept.settings.hints = true;  // the ladder of hints, HINTS a game (point 11 of the mockup's decisions)
        if (start) {
            goal.start_cp = start->start_cp;
            kept.card     = start->card;
        } else if (const auto cp = goalStartCp(fen)) {
            const bool to_move = (chess::Board(fen).sideToMove() == chess::Color::WHITE) == white;
            goal.start_cp      = to_move ? *cp : -*cp;
        }
    } else {
        kept.settings.goal = PlayGoal::None;
    }
    // A position played with a goal is graded against the engine's best: no tactic left there (#216).
    if (kept.settings.goal != PlayGoal::None && kept.settings.way == PlayWay::Tactics)
        kept.settings.way = PlayWay::Engine;
    goal_probe_.search.reset();  // the sheet's search: the game's engine and the grading's take over
    // White's and Black's time controls (#218): at a fixed time a move, the user's as the Play page says.
    kept.clocks = playClocks(s, white);
    play_other_ = -1;
    // Counted for the user's rating (#217, point 15) when "Count this game" is ticked and the rule allows it: its aids
    // locked for the game, its board hidden during a pause.
    (void)countGame(kept, s.count);
    // The opponent's remarks (#220): their sentences chosen by the game's own seed.
    kept.remarks      = {};
    kept.remarks.seed = std::random_device{}();
    applyStrength(engine, kept.strength);
    const auto names = userNames();
    const auto me    = names.empty() ? humanName() : names.front().name;
    std::string openings_text;
    auto setup = engineGameSetup(kept, engine, me, &openings_text, &kept.openings_tag);
    EngineEntry you;
    you.name = me;
    // The analysis would compete with the engine; it is an aid hidden until the end besides.
    if (board_.analysing) setBoardAnalysis(false);
    board_.threat_on = false;
    if (!board_.match) board_.match = std::make_unique<BoardMatch>();
    std::string error;
    if (!board_.match->start(white ? you : engine, white ? engine : you, setup, {}, error)) {
        play_error_ = error;
        return false;
    }
    takeBoardFor(setup);
    board_.title     = fmt::format("{} – {}", setup.first, setup.second);  // the clocks are in the strips
    board_.play_open = false;
    board_side_tab_  = 0;  // the notation: the other tabs wait for the end
    engine_game_     = std::make_unique<EngineGame>();
    auto& g          = *engine_game_;
    g.kept           = std::move(kept);
    g.openings_text  = openings_text;
    g.me             = me;
    toStudyBoard();
    board_back_.reset();
    return true;
}

void App::resumeEngineGame() {
    if (!engine_game_ || !engine_game_->waiting) return;
    auto& g = *engine_game_;
    play_error_.clear();
    if (liveGameOn() || boardSession() || (board_.match && board_.match_state.running)) {
        boardToast(TR("The game waits: something else is being played on the Board."));
        return;
    }
    const bool human         = g.kept.strength.maia > 0;  // the human-like opponent (#129)
    const EngineEntry* found = human ? nullptr : engineNamed(g.kept.engine);
    if (human) {
        // Maia-3 (#252), a game begun against Maia 1 too: it goes on at the same rating, its model said from now on.
        const auto net = maia3Network(storage_.root());
        if (!net) {
            play_error_ = TR("Maia-3 is no longer in your profile: the Play page downloads it again (Like a human).");
            return;
        }
        g.kept.strength.maia_model = net->size();
    }
    if (!human && !found) {
        play_error_ = trf("{} is no longer in your library.", g.kept.engine);
        return;
    }
    const auto game = keptReplay(g.kept);
    if (!game) {
        play_error_ = TR("The game kept cannot be read again.");
        return;
    }
    EngineEntry engine;
    if (found) {
        engine = *found;
        applyStrength(engine, g.kept.strength);
    } else {
        engine.name = g.kept.engine;
    }
    const auto names = userNames();
    std::string me   = g.kept.white ? game->header("White") : game->header("Black");
    if (me.empty()) me = names.empty() ? humanName() : names.front().name;
    auto setup                 = engineGameSetup(g.kept, engine, me);
    setup.resume               = *game;
    setup.resume_clock_ms      = g.kept.clock_ms;
    setup.resume_clocks_before = g.kept.clocks_before;
    setup.resume_takebacks     = g.kept.takebacks;
    setup.resume_last_book     = g.kept.last_book;
    setup.resume_book_out      = g.kept.book_out;
    setup.resume_pauses        = g.kept.pauses;
    setup.resume_tactics       = g.kept.tactics;  // those it left before (#216)
    EngineEntry you;
    you.name = me;
    if (board_.analysing) setBoardAnalysis(false);
    board_.threat_on = false;
    if (!board_.match) board_.match = std::make_unique<BoardMatch>();
    std::string error;
    if (!board_.match->start(g.kept.white ? you : engine, g.kept.white ? engine : you, setup, {}, error)) {
        play_error_ = error;
        return;
    }
    takeBoardFor(setup, false);
    board_.title = fmt::format("{} – {}", setup.first, setup.second);
    g.waiting    = false;
    toStudyBoard();
}

void App::pollEngineGame() {
    // A card of the day's review played (#208): the game that ended gives way to it.
    if (position_next_) {
        const auto start = std::move(*position_next_);
        position_next_.reset();
        if (engine_game_ && engine_game_->over) closeEngineGame();
        if (!startEngineGame(std::nullopt, &start)) {
            boardToast(play_error_);
            training_->stopReview();
        }
    }
    // The disk's tables, held by a tournament of this process: not probed by an engine playing for practical chances.
    chances_tables_off_->store(diskTablesLocked());
    if (!engine_game_) return;
    auto& g = *engine_game_;
    auto& b = board_;
    if (g.hint) g.hint->poll();
    if (g.waiting || g.over) return;
    if (!b.match) {  // gone with the board's games: nothing to finish
        g.over   = true;
        g.reason = TR("stopped");
        removeKeptGame(playFolder());
        return;
    }
    const auto& st = b.match_state;
    const int ply  = static_cast<int>(st.current.moves.size());
    // The ladder, the move weighed and the warning belong to the position they were made for (#209).
    if (g.hint_ply >= 0 && g.hint_ply != ply) {
        g.ladder        = {};
        g.ladder_wanted = false;
        g.hint_ply      = -1;
    }
    if (g.held && g.held->ply != ply) g.held.reset();
    if (g.pending && g.pending_ply != ply) {
        g.pending.reset();
        g.check = false;
    }
    pollEngineGameGoal();  // a position played with a goal (#208): the moves graded, the goal, the stop
    if (g.over || !b.match) return;
    pollEngineGameRemarks();  // the opponent's remarks (#220), before the search goes on to the next position
    engineGameSearch();
    engineGameScript();  // the user's moves a --focus word plays
    if (g.pending) engineGameJudgeMove();
    // The ladder opened: made once the search has looked a second, its first step shown.
    if (g.ladder_wanted && g.hint && g.search_ply == ply && !g.check && !g.hint->lines().empty() &&
        g.hint->position() == analysisPosition(st.current, b.chess960, ply) &&
        (g.hint->finished() || g.hint->searchSeconds() >= 1.0)) {
        const auto board = boardAt(st.current, b.chess960, ply);
        std::optional<chess::Move> last;
        bool took = false;
        if (ply > 0) {
            last = st.current.moves[static_cast<std::size_t>(ply - 1)].move;
            took = boardAt(st.current, b.chess960, ply - 1).isCapture(*last);
        }
        g.ladder        = analysedLadder(board, last, took, g.hint->lines(), g.before_cp);
        g.ladder_wanted = false;
        g.ladder.climb();
    }
    // Each move kept for the next launch.
    if (st.running && st.version != g.kept_at) {
        g.kept_at = st.version;
        keepEngineGame(false);
    }
    if (!st.running && st.version > 0) {
        if (!st.finished.empty()) {
            finishEngineGame();
        } else if (!st.error.empty()) {
            g.over   = true;
            g.reason = st.error;
            removeKeptGame(playFolder());
        }
    }
}

std::optional<std::pair<std::size_t, study::GameId>> App::appendPlayGame(const std::string& pgn, std::string& error) {
    auto& s         = playSettings();
    auto& sh        = shelf();
    const auto name = std::string(TR("My games against engines"));
    std::optional<std::size_t> index;
    for (std::size_t i = 0; i < sh.entries().size(); ++i)
        if (!sh.entries()[i].source && !s.games_folder.empty() && sh.entries()[i].folder.string() == s.games_folder)
            index = i;
    if (!index)
        for (std::size_t i = 0; i < sh.entries().size(); ++i)
            if (!sh.entries()[i].source && lower(sh.entries()[i].name) == lower(name)) index = i;
    std::shared_ptr<study::Database> db;
    try {
        if (!index) index = sh.create(name);
        if (s.games_folder != sh.entries()[*index].folder.string()) {
            s.games_folder = sh.entries()[*index].folder.string();
            savePlaySettings();
        }
        db = sh.open(*index);
        if (!db)
            error = sh.facts(*index).error.said;
        else if (db->readOnly())
            error = TR("another program writes to it");
    } catch (const std::exception& e) {
        error = e.what();
    }
    study::ImportedGame imported;
    if (error.empty() && !study::readImportedGame(pgn, imported)) error = TR("the game cannot be written as PGN");
    study::GameId id = 0;
    if (error.empty()) {
        try {
            id = db->snapshot()->games();
            std::vector<study::ImportedGame> one;
            one.push_back(std::move(imported));
            (void)db->append(std::move(one), true);
        } catch (const std::exception& e) {
            error = e.what();
        }
    }
    if (!error.empty()) return std::nullopt;
    sh.rebuildTree(*index);
    return std::make_pair(*index, id);
}

void App::saveEngineGame(const GameTree& tree) {
    auto& g         = *engine_game_;
    auto& sh        = shelf();
    const auto name = std::string(TR("My games against engines"));
    // A variant's game with its Variant tag, its moves by its rules (#215).
    const bool variant = study::lichessVariant(g.kept.variant);
    const auto pgnOf   = [&] { return variant ? gamePgn(tree, g.kept.variant) : gamePgn(tree, g.kept.chess960); };
    std::string error;
    const auto saved = appendPlayGame(pgnOf(), error);
    if (!saved) {
        // Kept in the profile instead, as the Board page's games are.
        const auto file = playFolder() / "games.pgn";
        try {
            std::error_code ec;
            fs::create_directories(playFolder(), ec);
            tour::appendShared(file, pgnOf());
            g.save_error = trf("Not saved in “{}” ({}): kept in {}.", name, error, file.string());
        } catch (const std::exception& e) {
            g.save_error = trf("Not saved in “{}” ({}), nor in {} ({}).", name, error, file.string(), e.what());
        }
        return;
    }
    const auto& entry = sh.entries()[saved->first];
    g.saved_in        = entry.name;
    g.record.database = entry.name;
    BoardOrigin origin;
    origin.folder = entry.folder;
    origin.name   = entry.name;
    origin.id     = saved->second;
    g.origin      = origin;
}

void App::endEngineGame(ReplayGame game, int takebacks) {
    auto& g = *engine_game_;
    auto& b = board_;
    g.over  = true;
    if (g.hint) g.hint->stop();
    g.ladder = {};
    g.pending.reset();
    g.held.reset();
    removeKeptGame(playFolder());
    // A position played with a goal (#208): decided by the game's end when the moves did not decide it, its game
    // stopped for it ending with it.
    auto& goal = g.kept.goal;
    if (goal.on()) {
        engineGameChanges(game);
        PlayedGame r;
        r.white             = g.kept.white;
        r.result            = game.result;
        const bool resigned = game.final_comment == trf("{} resigns", g.kept.engine);
        if (!goal.decided()) goalAtEnd(goal, userScore(r), resigned);
        if (g.goal_stop) {
            game.final_comment = goalVerdictText(goal);
            setTag(game, "Termination", game.final_comment);
        }
        setTag(game, "Goal", goalTag(goal.goal, goal.moves));
        setTag(game, "GoalResult", goalResultTag(goal.state));
    }
    g.result       = game.result;
    g.reason       = game.final_comment;
    const auto you = g.kept.white ? chess::Color::WHITE : chess::Color::BLACK;
    const bool moved =
        std::any_of(game.moves.begin(), game.moves.end(), [&](const ReplayMove& m) { return m.mover == you; });
    // What happened during it, in its tags with its settings.
    if (g.kept.settings.takebacks) setTag(game, "Takebacks", std::to_string(takebacks));
    if (g.kept.settings.hints) setTag(game, "Hints", std::to_string(g.hints_used));
    if (g.kept.settings.warn) setTag(game, "Warnings", std::to_string(g.warnings));
    if (g.aids) setTag(game, "Aids", "shown");
    // The moves played despite a warning (#209), said after each.
    for (const int ply : g.despite) {
        if (ply < 0 || ply >= static_cast<int>(game.moves.size())) continue;
        auto& after = game.moves[static_cast<std::size_t>(ply)].notes.after;
        after += (after.empty() ? "" : " ") + std::string(TR("Played despite the warning."));
    }
    const int plies = static_cast<int>(game.moves.size());
    auto& r         = g.record;
    r.at            = static_cast<int64_t>(std::time(nullptr));
    r.engine        = g.kept.engine;
    r.strength      = strengthTag(g.kept.strength);
    r.model         = g.kept.strength.maia_model;  // Maia-3's (#252)
    r.openings      = g.kept.openings_tag;
    r.white         = g.kept.white;
    r.result        = game.result;
    r.termination   = game.final_comment;
    r.plies         = plies;
    r.takebacks     = takebacks;
    r.hints         = g.hints_used;
    r.warnings      = g.warnings;
    r.aids          = g.aids;
    r.handicap      = game.header("Handicap");
    r.key           = reviewKey(game);
    // A variant's game (#215): its end's position by its rules, its variant in the record.
    if (study::lichessVariant(g.kept.variant)) {
        r.final_fen = boardPosition(game, g.kept.variant, plies).fen();
        r.variant   = std::string(study::variantName(g.kept.variant));
    } else {
        r.final_fen = boardAt(game, g.kept.chess960, plies).getFen();
    }
    // Counted for the user's rating (#217, point 16): rated when it ended as the rule says (a result by the rules, a
    // resignation, a draw agreed, the clock), against what the opponent counts for, kept with the game (an engine's
    // UCI_Elo; Maia-3's strength measured against engines by the table of today, #253, so that a later one does not
    // rewrite it); its WhiteElo and BlackElo, the user's rating then and that strength.
    const int opponent = countedStrength(g.kept.strength);
    if (g.kept.counted && moved && opponent > 0 && countedEnd(game, g.kept.chess960, g.me, g.kept.engine))
        r.rated = rateCountedGame(engineRatingNow(), lichessRapidRating(), opponent, userScore(r).value_or(0),
                                  g.kept.clocks[g.kept.white ? 0 : 1]);
    // A tournament's game (#219): its Event, Round, WhiteElo and BlackElo (the user's rating before it); counted, the
    // opponent's as on the Play page (Maia-3's measured strength, not its rating).
    if (!g.kept.tournament.empty())
        tagTournamentGame(game, r.rated.on ? std::optional<int>(shownRating(r.rated.before)) : ratingAgainstEngines());
    if (r.rated.on) setRatedTags(game, g.kept.white, r.rated.before, opponent);
    if (goal.on()) {
        // Its accuracy, counts and summary; its mistakes made cards of the day's review, the card it played again
        // graded.
        const auto counts = gradeCounts(g.kept.graded);
        g.accuracy        = gradedAccuracy(game, g.kept.chess960, g.kept.graded);
        r.goal.goal       = goal.goal;
        r.goal.moves      = goal.moves;
        r.goal.state      = goal.state;
        r.goal.accuracy   = g.accuracy;
        r.goal.grades     = counts.by_grade;
        r.goal.review     = !g.kept.card.empty();
        std::vector<SummaryItem> items;
        for (const auto& [ply, changes] : g.changes) {
            if (changes.empty() || ply >= plies) continue;
            SummaryItem item;
            item.move =
                numberedSan(boardAt(game, g.kept.chess960, ply), game.moves[static_cast<std::size_t>(ply)].move);
            item.change = changes.front();
            for (const auto& m : g.kept.graded)
                if (m.ply == ply && (m.grade == MoveGrade::Mistake || m.grade == MoveGrade::Blunder))
                    item.cost = m.lossPawns();
            items.push_back(std::move(item));
        }
        g.summary = fcg::summaryText(summaryItems(std::move(items)));
        if (played_) {
            g.cards_made = played_->gameEnded(g.kept.graded, g.kept.white, goal.goal);
            if (!g.kept.card.empty()) played_->cardPlayed(g.kept.card, goal.state, counts, g.hints_used);
        }
    }
    // Against an engine leaving tactics (#216): which were found; the game saved with them (its tags, a comment
    // after each, the missed ones' winning lines as variations); the missed ones made cards of the day's review.
    GameTree tree{game, {}};
    if (g.kept.settings.way == PlayWay::Tactics) {
        g.tactics = tacticOutcomes(game, g.kept.chess960, g.kept.tactics);
        tree      = tacticsTree(game, g.kept.chess960, g.tactics);
        game      = tree.main;
        r.tactics = {true, g.kept.settings.tactics_kind, g.kept.settings.tactics_often,
                     static_cast<int>(g.tactics.size()), tacticsFound(g.tactics)};
        if (mistakes_) {
            const auto* checker = analysisEngine();
            const auto engine   = checker ? checker->name : g.kept.engine;
            int made            = 0;
            for (const auto& o : g.tactics)
                if (auto e = tacticExercise(game, g.kept.chess960, o, engine))
                    if (addGuessCard(mistakes_->mistakeRecord(), std::move(*e), epochNow(), trainingScheduler()))
                        ++made;
            if (made > 0) mistakes_->saveMistakeRecord();
            g.tactic_cards = made;
        }
    }
    if (moved) saveEngineGame(tree);
    g.final_game       = game;
    g.final_variations = tree.variations;
    // The board shows the game as it ended, with what the engine thought of its moves; Ctrl+S puts it back in its
    // database.
    const bool shown = b.watching && b.match;
    if (shown) {
        b.game        = game;
        b.tree        = tree;
        b.line        = -1;
        b.ply         = plies;
        board_origin_ = g.origin;
        if (g.origin) b.changes.saved(trf("“{}”", g.origin->name));
    }
    if (moved) {
        if (r.rated.on && g.origin) r.rated.game = static_cast<int64_t>(g.origin->id);  // its row opens it (#217)
        appendPlayedGame(playFolder(), r);
        if (played_games_) played_games_->push_back(r);
        if (r.rated.on) syncPlayLevel(playSettings());  // "At your level" follows the rating (#217)
    }
    if (!g.kept.tournament.empty()) recordTournamentGame(game);  // its result in the tournament (#219)
}

void App::finishEngineGame() {
    const auto& st = board_.match_state;
    // A book of the library that learns, the engine's openings: the moves it played learn from the result (#181).
    if (const auto& g = *engine_game_;
        g.kept.settings.openings == Openings::Book && tour::isPolyglot(g.kept.settings.book)) {
        for (const auto& b : books_) {
            if (b.path != g.kept.settings.book || !b.learns) continue;
            const auto game = bookGameOf(st.finished.back(), !g.kept.white, st.last_book, g.kept.chess960);
            if (!game) break;
            try {
                (void)tour::learnFromGame(tour::learningRecordFile(b.path), b.path, *game);
            } catch (const std::exception& e) {
                Console::instance().add(trf("What “{}” learnt from the game is not kept: {}", b.name, e.what()), true);
            }
            break;
        }
    }
    engine_game_->kept.tactics = st.tactics;  // the tactics left (#216)
    endEngineGame(st.finished.back(), st.takebacks);
}

void App::stopKeptEngineGame() {
    if (!engine_game_ || !engine_game_->waiting) return;
    auto& g   = *engine_game_;
    auto game = keptReplay(g.kept);
    g.waiting = false;
    if (!game) {
        removeKeptGame(playFolder());
        engine_game_.reset();
        return;
    }
    game->result        = "*";
    game->final_comment = TR("stopped");
    if (g.kept.pauses > 0) setTag(*game, "Pauses", std::to_string(g.kept.pauses));  // (#218)
    setTag(*game, "Termination", game->final_comment);
    g.me = g.kept.white ? game->header("White") : game->header("Black");
    endEngineGame(*game, g.kept.takebacks);
    // The board shows the kept game already: it is the database's now.
    board_origin_ = g.origin;
    if (g.origin) board_.changes.saved(trf("“{}”", g.origin->name));
}

void App::showEngineGameOnBoard() {
    if (!engine_game_ || !engine_game_->over) return;
    auto& g = *engine_game_;
    openOnBoard(g.final_game, static_cast<int>(g.final_game.moves.size()), g.kept.chess960,
                fmt::format("{} – {}", g.final_game.header("White"), g.final_game.header("Black")), false,
                g.kept.variant);
    board_.tree.variations = g.final_variations;  // the tactics missed (#216)
    board_back_.reset();
    board_origin_ = g.origin;
    if (g.origin) board_.changes.saved(trf("“{}”", g.origin->name));
    board_.flip = !g.kept.white;
    toStudyBoard();
}

void App::keepEngineGame(bool closing) {
    if (!engine_game_ || engine_game_->over || engine_game_->waiting || !board_.match) return;
    auto& g        = *engine_game_;
    const auto& st = board_.match_state;
    if (!st.running || st.current.moves.empty()) return;
    KeptGame k      = g.kept;
    k.openings_text = g.openings_text;
    k.headers       = st.current.headers;
    k.moves.clear();
    k.times.clear();
    // A variant's moves in its UCI, drops "N@d4", from its own board (#215).
    std::optional<study::VariantBoard> vboard;
    if (study::lichessVariant(k.variant)) vboard = study::VariantBoard::fromFen(k.start_fen, k.variant);
    for (const auto& m : st.current.moves) {
        if (vboard) {
            k.moves.push_back(study::variantUci(*vboard, m.move));
            vboard->play(m.move);
        } else {
            k.moves.push_back(chess::uci::moveToUci(m.move, k.chess960));
        }
        k.times.push_back(m.time_ms);
    }
    k.clocks_before = st.clocks_before;
    k.clocks_before.resize(k.moves.size(), st.clock_ms);
    k.clock_ms = st.clock_ms;
    // Closing while a side thinks: its clock as it is then.
    if (closing && st.thinking) {
        const int side = *st.thinking == chess::Color::WHITE ? 0 : 1;
        k.clock_ms[static_cast<std::size_t>(side)] =
            std::max<int64_t>(1, st.clockNow(side, std::chrono::steady_clock::now()));
    }
    k.takebacks  = st.takebacks;
    k.hints_used = g.hints_used;
    k.warnings   = g.warnings;
    k.despite    = g.despite;
    k.aids       = g.aids;
    k.last_book  = st.last_book;
    k.book_out   = st.book_out;
    // The pause (#218): a game closed during one comes back paused, its clocks as the pause stopped them.
    k.paused  = st.paused;
    k.pauses  = st.pauses;
    k.tactics = st.tactics;  // the tactics left so far (#216)
    (void)writeKeptGame(playFolder(), k);
}

void App::loadKeptEngineGame() {
    auto kept = readKeptGame(playFolder());
    if (!kept) return;
    const auto game = keptReplay(*kept);
    if (!game || game->moves.empty()) {
        removeKeptGame(playFolder());
        return;
    }
    // The board's game kept from the session before is that game, when RookStudio closed during it: not twice.
    forget_board_game_ = reviewKey(board_.tree.main) == reviewKey(*game);
    openOnBoard(*game, static_cast<int>(game->moves.size()), kept->chess960,
                fmt::format("{} – {}", game->header("White"), game->header("Black")), false, kept->variant);
    forget_board_game_ = false;
    board_back_.reset();
    board_.flip     = !kept->white;
    // Counted when it began, by a rule that has changed since: no longer counted, its aids the Play page's. A game
    // begun counted against Maia 1 before #252 stays counted: Maia-3 plays it on, counted at its measured strength
    // (#253).
    (void)recountKeptGame(*kept, playSettings());
    engine_game_    = std::make_unique<EngineGame>();
    auto& g         = *engine_game_;
    g.kept          = *kept;
    g.waiting       = true;
    g.hints_used    = kept->hints_used;
    g.warnings      = kept->warnings;
    g.despite       = kept->despite;
    g.aids          = kept->aids;
    g.openings_text = kept->openings_text;
    g.me            = kept->white ? game->header("White") : game->header("Black");
    // A position played with a goal (#208): its moves counted already, its takebacks seen.
    g.accounted = static_cast<int>(kept->moves.size()) - 1;
    g.takebacks = kept->takebacks;
    toStudyBoard();
}

void App::closeEngineGame() {
    if (!engine_game_) return;
    if (engine_game_->hint) engine_game_->hint->stop();
    if (engine_game_->waiting) removeKeptGame(playFolder());
    engine_game_.reset();
    // The game stays on the board as any game; its match is done.
    if (board_.match && !board_.match_state.running) board_.match.reset();
}

void App::backToEngineGame() {
    auto& b = board_;
    if (!engine_game_ || !b.match) return;
    const auto& g = *engine_game_;
    rememberBoardGame();
    board_origin_.reset();
    b.undo.clear();
    b.redo.clear();
    b.start_notes = {};
    b.comment_edit.reset();
    b.changes  = {};
    b.watching = true;
    b.game     = b.match_state.current;
    b.tree     = GameTree{b.game, {}};
    b.line     = -1;
    b.ply      = static_cast<int>(b.game.moves.size());
    b.chess960 = g.kept.chess960;
    b.variant  = boardVariant(g.kept.chess960, g.kept.variant);  // (#215)
    b.flip     = !g.kept.white;
    b.title    = fmt::format("{} – {}", b.game.header("White"), b.game.header("Black"));
    b.selected.reset();
    toStudyBoard();
    board_back_.reset();
}

void App::showEngineGameAids() {
    if (!engineGameRunning()) return;
    if (const auto locked = aidLocked(engine_game_->kept, PlayAid::ShowAids); !locked.empty()) {
        boardToast(locked);  // a counted game (#217)
        return;
    }
    engine_game_->aids = true;
    boardToast(TR("The aids are back: the game is marked “with aids”"));
}

void App::engineGameTakeBack() {
    if (!engineGameRunning() || engine_game_->waiting || !board_.match) return;
    auto& g = *engine_game_;
    if (const auto locked = aidLocked(g.kept, PlayAid::Takeback); !locked.empty()) {
        boardToast(locked);  // a counted game (#217)
        return;
    }
    if (board_.match_state.paused) {
        boardToast(TR("The game is paused: P resumes it"));
        return;
    }
    if (!g.kept.settings.takebacks) {
        boardToast(TR("No takeback in this game: the Play page allows them for the next one"));
        return;
    }
    const auto you   = g.kept.white ? chess::Color::WHITE : chess::Color::BLACK;
    const auto& game = board_.match_state.current;
    if (std::none_of(game.moves.begin(), game.moves.end(), [&](const ReplayMove& m) { return m.mover == you; })) {
        boardToast(TR("No move of yours to take back yet"));
        return;
    }
    board_.match->takeBack();
    g.ladder        = {};
    g.ladder_wanted = false;
    g.hint_ply      = -1;
    g.grade_pending.reset();  // the grades of the moves taken back go once the game shows them gone (#208)
    g.pending.reset();
    g.held.reset();
    g.check = false;
    board_.selected.reset();
    board_.move_typed.reset();
    if (board_.line >= 0 || board_.ply != static_cast<int>(game.moves.size())) backToEngineGame();
}

void App::engineGameHint() {
    if (!engineGameRunning() || engine_game_->waiting) return;
    auto& g = *engine_game_;
    auto& b = board_;
    if (const auto locked = aidLocked(g.kept, PlayAid::Hint); !locked.empty()) {
        boardToast(locked);  // a counted game (#217)
        return;
    }
    if (const auto off = hintsOff(g.kept.variant); !off.empty()) {  // a variant's game (#215)
        boardToast(off);
        return;
    }
    if (!g.kept.settings.hints) {
        boardToast(TR("No hints in this game: the Play page allows them for the next one"));
        return;
    }
    if (b.match_state.paused) {
        boardToast(TR("The game is paused: P resumes it"));
        return;
    }
    if (!b.humanTurn() || g.pending || g.held) {
        boardToast(TR("A hint comes at your move"));
        return;
    }
    const int ply = static_cast<int>(b.match_state.current.moves.size());
    if (g.hint_ply == ply) {  // the ladder of this position: its next step, no hint more counted
        if (!g.ladder_wanted) g.ladder.climb();
        return;
    }
    if (g.hints_used >= HINTS) {
        boardToast(TR("No hint left in this game"));
        return;
    }
    if (!analysisEngine()) {
        boardToast(TR("A hint needs an engine for the analysis: add one on the Engines page"));
        return;
    }
    // A position where the ladder opens counts as one hint (#209); its first step once the search looked a second.
    ++g.hints_used;
    g.hint_ply      = ply;
    g.ladder        = {};
    g.ladder_wanted = true;
    engineGameSearch();
}

// ---------------------------------------------------------------------------
// The search at the user's move, and the warning before a losing move (#209)

namespace {

constexpr int WEIGH_LINES    = 256;    // every legal move: the engine gives as many as it has
constexpr int64_t WEIGH_MS   = 30000;  // the search while the user thinks, at most
constexpr int WEIGH_DEPTH    = 8;      // the depth that judges a move at once
constexpr double WEIGH_WAIT  = 1.5;    // seconds a move played early waits for that depth
constexpr int64_t CHECK_MS   = 500;    // a move the lines lack, searched alone
constexpr double CHECK_BOUND = 3.0;    // seconds after which a move not judged yet is played

}  // namespace

void App::engineGameSearch() {
    auto& g         = *engine_game_;
    auto& b         = board_;
    const auto& st  = b.match_state;
    const int ply   = static_cast<int>(st.current.moves.size());
    // Every move weighed: for the warning (#209), and for the grades of a position played with a goal (#208).
    const bool graded = g.kept.goal.on() && !g.kept.goal.decided();
    // Never in a counted game (#217): its settings say so already.
    const bool warn   = g.kept.settings.warn && aidLocked(g.kept, PlayAid::Warning).empty();
    const bool all    = (warn || graded) && !liveGameOn();
    // The opponent's remarks (#220): two lines while the user thinks, for the praise of their move.
    const bool praise = engineGameRemarksOn();
    const bool mine   = st.running && b.humanTurn();
    if (!mine || (!all && !g.ladder_wanted && !praise)) {
        // The engine's turn: the search stops, not to compete with it.
        if (g.search_ply >= 0 && g.hint && !g.pending) {
            g.hint->halt();
            g.search_ply = -1;
        }
        return;
    }
    if (g.check || (g.search_ply == ply && g.search_all == all)) return;  // under way, or done
    const auto* engine = analysisEngine();
    if (!engine) return;
    if (!g.hint) g.hint = std::make_unique<Analyser>();
    AnalysisSettings settings;
    settings.engine  = engine->name;
    settings.threads = 1;
    settings.multipv = all ? WEIGH_LINES : 2;
    if (!g.hint->active() || g.hint->engine() != engine->name)
        g.hint->start(*engine, settings);
    else if (g.hint->settings().multipv != settings.multipv)
        g.hint->update(settings);
    SearchLimit limit;
    limit.movetime_ms = all ? WEIGH_MS : praise ? REMARK_SEARCH_MS : 1000;
    g.hint->analyse(analysisPosition(st.current, b.chess960, ply), limit, false);
    g.search_ply = ply;
    g.search_all = all;
}

bool App::engineGameWeighs(chess::Move move) {
    if (!engine_game_ || engine_game_->over || engine_game_->waiting || !board_.match) return false;
    auto& g           = *engine_game_;
    const bool graded = g.kept.goal.on() && !g.kept.goal.decided();  // a position played with a goal (#208)
    const bool warn   = g.kept.settings.warn && aidLocked(g.kept, PlayAid::Warning).empty();  // (#217)
    if ((!warn && !graded) || liveGameOn()) return false;
    if (g.held || g.pending) return true;  // the band answers first; one move weighed at a time
    const int ply = static_cast<int>(board_.match_state.current.moves.size());
    if (!g.hint || g.search_ply != ply || !g.search_all) return false;  // nothing weighs it: it goes to the game
    g.pending     = move;
    g.pending_ply = ply;
    g.pending_at  = ImGui::GetTime();
    g.check       = false;
    board_.selected.reset();
    engineGameJudgeMove();
    return true;
}

void App::engineGameJudgeMove() {
    auto& g = *engine_game_;
    auto& b = board_;
    if (!g.pending || !g.hint) return;
    const auto move     = *g.pending;
    const auto uci      = chess::uci::moveToUci(move, b.chess960);
    const auto board    = boardAt(b.match_state.current, b.chess960, g.pending_ply);
    const double waited = ImGui::GetTime() - g.pending_at;
    // The lines of the position the move is played in, none while the search has not begun there.
    static const std::vector<AnalysisLine> none;
    const bool here   = g.hint->position() == analysisPosition(b.match_state.current, b.chess960, g.pending_ply);
    const auto& lines = here && (g.check || g.hint->whole()) ? g.hint->lines() : none;
    const bool done   = here && g.hint->finished();
    const auto decide = [&](const AnalysisLine& best_line, const AnalysisLine& played_line) {
        const int best_cp = warningCp(*best_line.score), played_cp = warningCp(*played_line.score);
        const auto& pv = played_line.pv;
        // A position played with a goal (#208): the move graded now, the grade given once it is played.
        if (g.kept.goal.on()) {
            g.grade_pending = gradeMove(board, move, best_line, played_line);
            if (g.grade_pending) g.grade_pending->ply = g.pending_ply;
        }
        if (!g.kept.settings.warn || !warnsBeforeMove(best_cp, played_cp)) return engineGamePlayMove(move, played_cp);
        const std::vector<std::string> refutation(pv.size() > 1 ? pv.begin() + 1 : pv.end(), pv.end());
        g.held = EngineGame::Held{move, g.pending_ply, warningText(board, move, refutation, best_cp, played_cp)};
        ++g.warnings;
        g.pending.reset();
        if (g.check) {  // the search kept to the move: the whole one again, for the next move
            g.check      = false;
            g.search_ply = -1;
        }
        keepEngineGame(false);
    };
    if (g.check) {
        // The move searched alone, against the best found before.
        if (done && g.hint->limit().searchmoves == std::vector<std::string>{uci} && !lines.empty() &&
            lines.front().score && !lines.front().pv.empty() && lines.front().pv.front() == uci)
            return decide(g.check_best_line, lines.front());
        if (waited < CHECK_BOUND) return;
        return engineGamePlayMove(move, std::nullopt);  // not judged in time: played
    }
    const AnalysisLine* best =
        !lines.empty() && lines.front().score && !lines.front().pv.empty() ? &lines.front() : nullptr;
    const AnalysisLine* mine = nullptr;
    for (const auto& l : lines)
        if (!l.pv.empty() && l.pv.front() == uci && l.score) mine = &l;
    if (best && mine && (std::min(best->depth, mine->depth) >= WEIGH_DEPTH || done || waited >= WEIGH_WAIT))
        return decide(*best, *mine);
    if (waited < WEIGH_WAIT && !done) return;  // a move played early: its depth awaited
    if (!best) return engineGamePlayMove(move, std::nullopt);
    // The lines lack the move (an engine giving fewer than every move): the move searched alone.
    g.check           = true;
    g.check_best      = warningCp(*best->score);
    g.check_best_pv   = best->pv;
    g.check_best_line = *best;
    g.pending_at    = ImGui::GetTime() - WEIGH_WAIT;
    SearchLimit limit;
    limit.movetime_ms = CHECK_MS;
    limit.searchmoves = {uci};
    g.hint->analyse(analysisPosition(b.match_state.current, b.chess960, g.pending_ply), limit, false);
}

void App::engineGamePlayMove(chess::Move move, std::optional<int> score) {
    auto& g = *engine_game_;
    auto& b = board_;
    g.pending.reset();
    g.held.reset();
    g.check     = false;
    g.before_cp = score;
    if (g.hint) g.hint->halt();
    g.search_ply = -1;
    if (b.match && b.humanTurn()) {
        const int ply = static_cast<int>(b.match_state.current.moves.size());
        b.match->play(chess::uci::moveToUci(move, b.chess960));
        // A position played with a goal (#208): the move's grade, when the search gave one for it.
        std::optional<GradedMove> graded;
        if (g.grade_pending && g.grade_pending->move == chess::uci::moveToUci(move, false)) graded = g.grade_pending;
        g.grade_pending.reset();
        if (g.kept.goal.on()) engineGameGraded(ply, move, std::move(graded));
    }
    b.selected.reset();
}

void App::engineGameThinkAgain() {
    if (!engine_game_ || !engine_game_->held) return;
    engine_game_->held.reset();  // the move was never played: the piece is back, the warning counted
    engine_game_->grade_pending.reset();
    board_.selected.reset();
    boardToast(trf("Your move again; the warning is counted ({} in this game)", engine_game_->warnings));
}

void App::engineGamePlayAnyway() {
    if (!engine_game_ || !engine_game_->held) return;
    auto& g          = *engine_game_;
    const auto moved = g.held->move;
    g.despite.push_back(g.held->ply);
    engineGamePlayMove(moved, std::nullopt);
}

float App::engineWarningHeight() const {
    if (!engine_game_ || !engine_game_->held || engine_game_->over || !board_.watching || board_.line >= 0) return 0.0f;
    return std::ceil(ImGui::GetTextLineHeightWithSpacing() * 2.2f + ImGui::GetFrameHeightWithSpacing() + px(22));
}

void App::drawEngineWarning(float size) {
    const float h = engineWarningHeight();
    if (h <= 0.0f) return;
    auto& g = *engine_game_;
    const ui::TopicRegion topic(guide::topics::EngineGame);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, mix(ImGui::GetColorU32(ImGuiCol_WindowBg), ui::WARN, 0.16f));
    ImGui::PushStyleColor(ImGuiCol_Border, mix(ImGui::GetColorU32(ImGuiCol_WindowBg), ui::WARN, 0.7f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, px(8));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(12), px(8)));
    ImGui::BeginChild("##engine_warning", ImVec2(size, h - ImGui::GetStyle().ItemSpacing.y),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(g.held->text.c_str());
    ImGui::PopFont();
    ImGui::TextDisabled("%s", TR("Not played yet: the engine has not seen it."));
    if (primaryButton(TR("Think again · Esc"))) engineGameThinkAgain();
    ImGui::SameLine();
    if (ImGui::Button(TR("Play it anyway · Enter"))) engineGamePlayAnyway();
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

// ---------------------------------------------------------------------------
// The pause, Move now, the periods (#218)

bool App::engineGamePaused() const {
    if (!engine_game_ || engine_game_->over) return false;
    if (engine_game_->waiting) return engine_game_->kept.paused;
    return board_.match && board_.match_state.running && board_.match_state.paused;
}

void App::engineGamePause() {
    if (!engine_game_ || engine_game_->over) return;
    auto& g = *engine_game_;
    if (g.waiting) {  // a game kept: it goes on, as Resume does
        resumeEngineGame();
        return;
    }
    if (!board_.match || !board_.match_state.running) return;
    board_.match->pause(!board_.match->pauseAsked());
    board_.selected.reset();
    board_.move_typed.reset();
}

bool App::engineGameSearching() const {
    if (!engine_game_ || engine_game_->over || engine_game_->waiting || !board_.match) return false;
    const auto& st = board_.match_state;
    return st.running && !st.paused && st.thinking && st.you && *st.thinking != *st.you;
}

void App::engineGameMoveNow() {
    if (!engineGameSearching()) {
        if (engineGameRunning()) boardToast(TR("Move now: while the engine searches its move"));
        return;
    }
    board_.match->moveNow();
}

namespace {

// "3 min 12 s", "45 s", "1 h 05 min": how long the pause has lasted.
std::string pauseText(int64_t seconds) {
    if (seconds < 60) return trf("{} s", seconds);
    if (seconds < 3600) return trf("{} min {:02} s", seconds / 60, seconds % 60);
    return trf("{} h {:02} min", seconds / 3600, (seconds % 3600) / 60);
}

}  // namespace

float App::enginePauseHeight() const {
    if (!engineGamePaused() || board_.line >= 0) return 0.0f;
    if (!engine_game_->waiting && !board_.watching) return 0.0f;
    return std::ceil(ImGui::GetTextLineHeightWithSpacing() * 2.2f + px(22));
}

void App::drawEnginePause(float size) {
    const float h = enginePauseHeight();
    if (h <= 0.0f) return;
    const auto& g = *engine_game_;
    const ui::TopicRegion topic(guide::topics::EngineGame);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, mix(ImGui::GetColorU32(ImGuiCol_WindowBg), ui::MUTED, 0.16f));
    ImGui::PushStyleColor(ImGuiCol_Border, mix(ImGui::GetColorU32(ImGuiCol_WindowBg), ui::MUTED, 0.7f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, px(8));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(12), px(8)));
    ImGui::BeginChild("##engine_pause", ImVec2(size, h - ImGui::GetStyle().ItemSpacing.y),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
    ImGui::TextUnformatted(TR("Paused"));
    ImGui::PopFont();
    ImGui::SameLine(0, px(6));
    if (g.waiting) {
        ImGui::TextUnformatted(TR("· both clocks stopped · P or Resume goes on"));
    } else {
        const auto since = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() -
                                                                            board_.match_state.paused_at)
                               .count();
        ImGui::TextUnformatted(
            trf("· both clocks stopped for {} · P or Resume goes on", pauseText(std::max<int64_t>(0, since))).c_str());
    }
    ImGui::TextDisabled("%s",
                        pauseHidesBoard(g.kept, true)
                            ? TR("A counted game: the board is hidden during the pause, as a game adjourned "
                                 "under seal.")
                            : TR("The engine does not think meanwhile: its search starts again when you resume."));
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

std::string App::enginePeriodText() const {
    if (!engine_game_ || engine_game_->over) return {};
    const auto& g  = *engine_game_;
    const auto& b  = board_;
    const bool you = g.kept.white;
    // The user's clock; without one (a fixed time a move), nothing.
    const auto& clock = g.kept.clocks[you ? 0 : 1];
    if (plainClock(clock) || clock.none || clock.move_s > 0) return {};
    const auto& game  = !g.waiting && b.match ? b.match_state.current : b.game;
    const auto colour = you ? chess::Color::WHITE : chess::Color::BLACK;
    const int made    = static_cast<int>(
        std::count_if(game.moves.begin(), game.moves.end(), [&](const ReplayMove& m) { return m.mover == colour; }));
    // The number of their next move.
    const auto at = boardAt(game, g.kept.chess960, static_cast<int>(game.moves.size()));
    int move      = static_cast<int>(at.fullMoveNumber());
    if (at.sideToMove() != colour && colour == chess::Color::WHITE) ++move;
    return periodLine(clock, made, move);
}

float App::enginePeriodHeight() const {
    if (!engine_game_ || engine_game_->over || board_.line >= 0) return 0.0f;
    return enginePeriodText().empty() ? 0.0f : ImGui::GetTextLineHeightWithSpacing();
}

void App::drawEnginePeriod(float size) {
    if (enginePeriodHeight() <= 0.0f) return;
    const auto text = enginePeriodText();
    const ui::TopicRegion topic(guide::topics::TimeControls);
    ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
    ImGui::PushClipRect(ImGui::GetCursorScreenPos(),
                        ImVec2(ImGui::GetCursorScreenPos().x + size, ImGui::GetCursorScreenPos().y + 1000.0f), true);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopClipRect();
    ImGui::PopStyleColor();
    tip(text);
}

void App::engineGameResign() {
    if (!engineGameRunning() || engine_game_->waiting || !board_.match) return;
    auto& g          = *engine_game_;
    const double now = ImGui::GetTime();
    if (now - g.resign_at <= RESIGN_SECONDS) {
        board_.match->resign();
        g.resign_at = -100;
        return;
    }
    g.resign_at = now;
}

bool App::engineGameKeys() {
    if (!engine_game_) return false;
    auto& g        = *engine_game_;
    const auto& io = ImGui::GetIO();
    if (io.WantTextInput) return false;
    const bool enter = !io.KeyCtrl && !io.KeyAlt && !io.KeyShift && keyboard::enterPressed();
    if (g.over) {
        // A position played with a goal (#208): Enter plays it again from its start (the day's review: goes on).
        if (g.kept.goal.on()) {
            if (enter && reviewKey(board_.tree.main) == g.record.key &&
                !(training_->reviewRunning() && !g.kept.card.empty())) {
                playPositionAgain();
                return true;
            }
            return false;
        }
        // Against an engine leaving tactics (#216): ↓ ↑ through those it left, Enter opens the one chosen.
        if (tacticsEndKeys(enter)) return true;
        // A tournament's game (#219): Enter plays the next one when the round allows it, else shows the tournament.
        if (!g.kept.tournament.empty()) {
            if (enter && reviewKey(board_.tree.main) == g.record.key) {
                const auto id = g.kept.tournament;
                const auto* t = playTournament(id);
                if (t && nextUserGame(*t) && playLock().empty()) {
                    tour_play_next_ = id;  // at the next frame, this game's end no longer drawn
                } else {
                    showPlayTournament(id);
                }
                return true;
            }
            return false;
        }
        // Enter reviews it, once; then the Board's keys as for any game.
        if (enter && !g.reviewed && !board_.reviewing() && reviewKey(board_.tree.main) == g.record.key &&
            !study::lichessVariant(g.kept.variant)) {  // the review knows chess only (#215)
            g.reviewed = true;
            startGameReview();
            return true;
        }
        return false;
    }
    // P, alone: the pause and its end (#218); no move typed begins with it, in any language the move field reads.
    const bool p_key = keyboard::plain() && !io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_P, false);
    if (g.waiting) {
        if (enter || (p_key && g.kept.paused)) resumeEngineGame();
        boardMoveKeys();
        return true;
    }
    if (p_key && !g.held && !g.pending) {
        engineGamePause();
        return true;
    }
    if (keys::pressed("move_now")) engineGameMoveNow();  // Alt+M (#218)
    if (board_.match_state.paused) return true;          // paused: nothing else, the moves neither
    // A losing move held (#209): Escape thinks again, Enter plays it; nothing else meanwhile.
    if (g.held) {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            engineGameThinkAgain();
        else if (enter)
            engineGamePlayAnyway();
        return true;
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z)) engineGameTakeBack();
    if (ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_H)) engineGameHint();
    // Escape gives the goal up (#208), unless it lets go of a piece picked up or a move being typed first.
    if (g.kept.goal.on() && !board_.selected && !board_.move_typed && keyboard::plain() &&
        ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        giveUpGoal();
    if (enter && ImGui::GetTime() - g.resign_at <= RESIGN_SECONDS) engineGameResign();
    boardMoveKeys();
    return true;
}

std::string App::engineGameTitle() const {
    const auto& g = *engine_game_;
    PlayedGame r;
    r.white          = g.kept.white;
    r.result         = g.result;
    const auto score = userScore(r);
    // The move its last move was, counted from its start: a game from a position at move 3 ends at move 3 or later.
    const int move = g.record.plies > 0 ? fullMoveAt(g.kept.start_fen, g.record.plies - 1) : 0;
    if (!score) return move > 0 ? trf("Stopped at move {}: no result", move) : std::string(TR("Stopped: no result"));
    std::string head;
    if (*score > 0)
        head = g.reason == trf("{} loses on time", g.kept.engine) ? std::string(TR("You won on time"))
               : g.reason.empty()                                 ? std::string(TR("You won"))
                                                                  : trf("You won: {}", g.reason);
    else if (*score < 0)
        head = !g.me.empty() && g.reason == trf("{} resigns", g.me)         ? std::string(TR("You resigned"))
               : !g.me.empty() && g.reason == trf("{} loses on time", g.me) ? std::string(TR("You lost on time"))
               : g.reason.empty()                                           ? std::string(TR("You lost"))
                                                                            : trf("You lost: {}", g.reason);
    else
        head = g.reason == TR("draw by agreement") ? std::string(TR("Draw by agreement"))
               : g.reason.empty()                  ? std::string(TR("Draw"))
                                                   : trf("Draw: {}", g.reason);
    return trf("{} at move {}", head, move);
}

// ---------------------------------------------------------------------------
// The game on the Board page

void App::drawEngineGameCard() {
    auto& g = *engine_game_;
    if (g.over) return drawEngineGameEnd();
    const ui::TopicRegion topic(guide::topics::EngineGame);
    auto& b        = board_;
    const auto& st = b.match_state;
    const ui::Tinted tinted("##engine_game", ui::ACCENT);
    const ui::TextWrap wrap;
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.1f);
    wrapped(study::lichessVariant(g.kept.variant) ? trf("Against {} · {} · {}", g.kept.engine,
                                                        strengthText(g.kept.strength), variantLabel(g.kept.variant))
            : g.kept.chess960 && g.kept.settings.rules == study::Variant::Chess960
                ? trf("Against {} · {} · Chess960", g.kept.engine, strengthText(g.kept.strength))
                : trf("Against {} · {}", g.kept.engine, strengthText(g.kept.strength)));
    ImGui::PopFont();
    // A tournament's game (#219): its name and round.
    if (!g.kept.tournament.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        wrapped(trf("{} · round {}", g.kept.tournament_name, g.kept.tournament_round));
        ImGui::PopStyleColor();
    }
    // Leaving the user tactics (#216): only that it does, never when.
    if (g.kept.settings.way == PlayWay::Tactics) {
        const ui::TopicRegion tactics(guide::topics::TacticsLeft);
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        wrapped(g.kept.settings.tactics_often
                    ? trf("leaving you tactics: {}, whenever it can", tacticKindName(g.kept.settings.tactics_kind))
                    : trf("leaving you tactics: {}, one a game at most", tacticKindName(g.kept.settings.tactics_kind)));
        ImGui::PopStyleColor();
        if (!st.tactics_error.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
            wrapped(st.tactics_error);
            ImGui::PopStyleColor();
        }
    }
    // Counted for the user's rating (#217): its aids locked, said once here.
    if (g.kept.counted) {
        const ui::TopicRegion rating(guide::topics::RatingAgainstEngines);
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        wrapped(
            TR("Counted for your rating against engines: no takeback, no hint, no warning, no remarks; the aids "
               "come back with the result."));
        ImGui::PopStyleColor();
    }
    {
        const auto& c   = g.kept.clocks;
        const auto mine = c[g.kept.white ? 0 : 1], theirs = c[g.kept.white ? 1 : 0];
        std::string sub = playClockText(mine) == playClockText(theirs)
                              ? playClockText(mine)
                              : trf("you {}, the engine {}", playClockText(mine), playClockText(theirs));
        sub += " · " + trf("its openings: {}", g.openings_text);
        if (g.kept.settings.handicap != Handicap::None)
            sub += " · " + trf("it gives {}", handicapName(g.kept.settings.handicap));
        // Its remarks (#220): an aid, the reason the game does not count when it could.
        if (g.kept.settings.remarks && !g.kept.counted)
            sub += " · " + std::string(whyNotCounted(countFacts(g.kept)) == NotCounted::None
                                           ? TR("not counted: its remarks are an aid")
                                           : TR("its remarks during the game"));
        wrapped(sub, true);
    }
    if (g.waiting) {
        const int move = fullMoveAt(g.kept.start_fen, static_cast<int>(g.kept.moves.size()));  // its next move's
        wrapped(g.kept.paused
                    ? trf("Paused when RookStudio closed, at move {}: both clocks wait until you resume (P or Enter).",
                          move)
                    : trf("Kept when RookStudio closed, at move {}: the clocks wait until you resume.", move));
        if (primaryButton((std::string(TR("Resume")) + " · " + TR("Enter")).c_str())) resumeEngineGame();
        ImGui::SameLine();
        if (ImGui::Button(TR("Stop it##kept_game"))) stopKeptEngineGame();
        tip(g.kept.counted ? TR("The game ends without a result, saved as it is, not counted for your rating.")
                           : TR("The game ends without a result, saved as it is."));
        if (!play_error_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
            wrapped(play_error_);
            ImGui::PopStyleColor();
        }
        return;
    }
    if (!b.watching) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        wrapped(TR("Your game goes on meanwhile, your clock running when it is your move."));
        ImGui::PopStyleColor();
        if (primaryButton(TR("Back to the game##engine_game"))) backToEngineGame();
        return;
    }
    // A position played with a goal (#208): the goal, the moves graded so far and what they changed.
    if (g.kept.goal.on()) drawGradedMoves();
    // Whose move, the pause (#218), the draw offered.
    if (st.paused)
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                           TR("Paused: both clocks stopped. P resumes the game."));
    else if (b.humanTurn())
        ImGui::TextColored(
            ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
            st.pondering ? trf("Your move · {} thinks on your time", g.kept.engine).c_str() : TR("Your move"));
    else if (st.thinking)
        ImGui::TextDisabled("%s", trf("{} thinks…", g.kept.engine).c_str());
    if (st.draw_offered) {
        ImGui::TextDisabled("%s", trf("Draw offered: {} answers with its next move.", g.kept.engine).c_str());
    } else if (st.draw_declined >= 0 && st.draw_declined + 2 >= static_cast<int>(st.current.moves.size())) {
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           trf("{} declines the draw.", g.kept.engine).c_str());
    }
    if (!st.error.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
        wrapped(st.error);
        ImGui::PopStyleColor();
    }
    // What can be done.
    const auto you   = g.kept.white ? chess::Color::WHITE : chess::Color::BLACK;
    const bool moved = std::any_of(st.current.moves.begin(), st.current.moves.end(),
                                   [&](const ReplayMove& m) { return m.mover == you; });
    // Move now while the engine searches, and the pause (#218): first, as the mockup has them.
    bool first_button = true;
    const auto next   = [&](const char* label) {
        if (!first_button) ui::sameLineOrWrap(label);
        first_button = false;
    };
    if (engineGameSearching()) {
        const auto label = trf("Move now · {}", keys::name("move_now"));
        next(label.c_str());
        if (primaryButton(fmt::format("{}###engine_move_now", label).c_str())) engineGameMoveNow();
        tip(TR("It stops its search and plays the best move it found at once; the time it took stays taken."));
    }
    {
        const char* label = st.paused ? TR("Resume · P") : TR("Pause · P");
        next(label);
        ImGui::BeginDisabled(!st.running);
        if (ImGui::Button(fmt::format("{}###engine_pause", label).c_str())) engineGamePause();
        ImGui::EndDisabled();
        tip(
            TR("Both clocks stop; when the engine searches, its search stops and starts again when you resume, its "
               "clock as it stood. The game counts its pauses (its Pauses tag)."));
    }
    next(TR("Offer a draw"));
    ImGui::BeginDisabled(st.draw_offered || !st.running || st.paused);
    if (ImGui::Button(TR("Offer a draw"))) b.match->offerDraw();
    ImGui::EndDisabled();
    tip(g.kept.strength.maia > 0
            ? TR("It answers with its next move, from what its network expects of the game (win, draw, loss): it takes "
                 "the draw when it expects less than about a third of the point, or no better than even once 20 moves "
                 "are played.")
            : TR("The engine answers with its next move: it takes the draw when it stands worse, or no better once 20 "
                 "moves are played."));
    const bool armed   = ImGui::GetTime() - g.resign_at <= RESIGN_SECONDS;
    const char* resign = armed ? TR("Resign? Enter, or click again") : TR("Resign…");
    ui::sameLineOrWrap(resign);
    if (armed) ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
    if (ImGui::Button(fmt::format("{}###engine_resign", resign).c_str())) engineGameResign();
    if (armed) ImGui::PopStyleColor();
    if (g.kept.settings.takebacks) {
        const auto label = st.takebacks > 0 ? trf("Take back · Ctrl+Z ({} so far)", st.takebacks)
                                            : std::string(TR("Take back · Ctrl+Z"));
        ui::sameLineOrWrap(label.c_str());
        ImGui::BeginDisabled(!moved || st.paused);
        if (ImGui::Button(fmt::format("{}###engine_takeback", label).c_str())) engineGameTakeBack();
        ImGui::EndDisabled();
        tip(TR("Your last move, and the engine's answer: counted, and written in the game."));
    }
    const int ply   = static_cast<int>(st.current.moves.size());
    const bool open = g.kept.settings.hints && g.hint_ply == ply;  // the ladder of this position (#209)
    if (g.kept.settings.hints) {
        const int left = HINTS - g.hints_used;
        if (open) {
            const auto label = g.ladder_wanted ? std::string(TR("A hint · Alt+H")) : g.ladder.buttonLabel();
            ui::sameLineOrWrap(label.c_str());
            if (ui::hintButton(g.ladder, !g.ladder_wanted && !g.held && !g.pending, {}, "##engine_hint"))
                engineGameHint();
        } else {
            const auto label = trf("Hint · Alt+H ({} left)", left);
            ui::sameLineOrWrap(label.c_str());
            ImGui::BeginDisabled(left <= 0 || !b.humanTurn() || g.held || g.pending);
            if (ImGui::Button(fmt::format("{}###engine_hint", label).c_str())) engineGameHint();
            ImGui::EndDisabled();
            tip(
                TR("The ladder of hints: the moment, the idea, the piece, then the move as an arrow, Alt+H again for "
                   "each. A position where it opens counts as one hint, written in the game."));
        }
    }
    if (g.kept.goal.on()) {
        // A position played with a goal (#208): giving it up ends the game, graded as far as it went.
        const char* give_up = TR("Give up the goal · Esc");
        ui::sameLineOrWrap(give_up);
        if (ImGui::Button(give_up)) giveUpGoal();
        tip(
            TR("The goal not reached, the game ends here, saved as it is: its moves stay graded, its mistakes come "
               "back in the day's review."));
    } else {
        ui::sameLineOrWrap(TR("Stop##engine_game"));
        if (ImGui::Button(TR("Stop##engine_game"))) b.match->stop();
        const char* stop_tip =
            g.kept.counted  // (#217)
                ? TR("The game ends without a result, saved as it is, not counted for your rating. Closing RookStudio "
                     "instead keeps it for the next launch, still counted.")
                : TR("The game ends without a result, saved as it is. Closing RookStudio instead keeps it for the next "
                     "launch.");
        if (!g.kept.tournament.empty())  // (#219)
            stop_tip =
                TR("The game ends without a result, saved as it is; the tournament's game waits to be played "
                   "again from its start. Closing RookStudio instead keeps it for the next launch.");
        tip(stop_tip);
    }
    drawVoiceGameLine(appearance::SoundPlace::Engine);  // its moves said aloud (#250)
    if (open && g.ladder_wanted) {
        ImGui::TextDisabled("%s", TR("A hint: the analysis engine looks…"));
    } else if (open) {
        const ui::TopicRegion hints(guide::topics::Hints);
        ui::hintSteps(g.ladder, hintCostText(HintKind::EngineGame, g.ladder.shown));
    }
    // The warning before a losing move (#209): the move weighed, the warnings so far.
    if (g.pending)
        ImGui::TextDisabled("%s", TR("Your move is weighed before the engine sees it…"));
    else if (g.held)
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::WARN), "%s",
                           TR("Your move is held: the band over the board says why."));
    if (g.kept.settings.warn)
        wrapped(g.warnings == 0 ? std::string(TR("Warned before a losing move: none so far."))
                                : trn("Warned before a losing move: {} so far, counted in the game.",
                                      "Warned before a losing move: {} times so far, counted in the game.",
                                      static_cast<uint64_t>(g.warnings), g.warnings),
                true);
    drawEngineGameRemarks();  // the opponent's last three remarks (#220)
    wrapped(TR("Type your move (Nf3, Enter) or play it on the board. The engine shows nothing of its search during the "
               "game; “Resign…” asks for Enter a second time."),
            true);
    if (!g.aids && g.kept.counted) {
        // A counted game (#217): no "Show them".
        wrapped(TR("The analysis, the tree, the tables and the assistant are hidden until the end: a counted game "
                   "does not show them before."),
                true);
    } else if (!g.aids) {
        wrapped(TR("The analysis, the tree, the tables and the assistant are hidden until the end, as you chose."),
                true);
        if (ImGui::SmallButton(TR("Show them##engine_aids"))) showEngineGameAids();
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("the game will be marked “with aids”"));
    } else {
        ImGui::TextDisabled("%s", TR("The aids are shown: the game is marked “with aids”."));
    }
}

void App::drawEngineGameEnd() {
    const ui::TopicRegion topic(engine_game_->kept.goal.on() ? guide::topics::PlayingPosition
                                                             : guide::topics::AfterGame);
    auto& g          = *engine_game_;
    auto& b          = board_;
    auto& s          = playSettings();
    bool close       = false;
    bool rematch     = false;
    const bool shown = reviewKey(b.tree.main) == g.record.key;
    if (!shown) {
        // Another game on the board: the end in a line, until it is shown again or closed.
        beginTinted("##engine_game_end", ui::ACCENT);
        ImGui::PushTextWrapPos();
        wrapped(trf("Your game against {}: {}.", g.kept.engine,
                    g.kept.goal.on() ? goalVerdictText(g.kept.goal) : engineGameTitle()));
        ImGui::PopTextWrapPos();
        if (ImGui::SmallButton(TR("Show it on the board"))) showEngineGameOnBoard();
        ImGui::SameLine();
        if (ImGui::SmallButton(TR("Close##engine_game_line"))) close = true;
        endTinted();
        if (close) closeEngineGame();
        return;
    }
    bool again = false;
    if (g.kept.goal.on()) {
        // A position played with a goal (#208): its end of its own, the level's games below.
        drawGoalEnd(close, again);
    } else {
        beginTinted("##engine_game_end", ui::ACCENT);
        ImGui::PushTextWrapPos();
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.25f);
        wrapped(engineGameTitle());
        ImGui::PopFont();
        drawRatedEnd();  // a counted game (#217): "1540 (+14)" under the result
        {
            std::string extras;
            const auto add = [&](const std::string& part) { extras += (extras.empty() ? "" : ", ") + part; };
            if (g.kept.settings.takebacks)
                add(g.record.takebacks == 0
                        ? std::string(TR("no takeback"))
                        : trn("{} takeback", "{} takebacks", g.record.takebacks, g.record.takebacks));
            if (g.kept.settings.hints)
                add(g.hints_used == 0 ? std::string(TR("no hint"))
                                      : trn("{} hint", "{} hints", g.hints_used, g.hints_used));
            if (g.kept.settings.warn)
                add(g.warnings == 0 ? std::string(TR("no warning"))
                                    : trn("{} warning", "{} warnings", g.warnings, g.warnings));
            add(g.aids ? TR("with aids") : TR("without aids"));
            const auto& c = g.kept.clocks;
            const auto clock =
                playClockText(c[g.kept.white ? 0 : 1].none ? c[g.kept.white ? 1 : 0] : c[g.kept.white ? 0 : 1]);
            // The human-like opponent's name says its rating (#129).
            wrapped(
                g.kept.strength.maia > 0
                    ? trf("Against {}, you with {} · {} · {}.", g.kept.engine, colourName(g.kept.white), clock, extras)
                    : trf("Against {} at {}, you with {} · {} · {}.", g.kept.engine, strengthText(g.kept.strength),
                          colourName(g.kept.white), clock, extras));
        }
        if (!g.saved_in.empty()) {
            wrapped(
                trf("Saved in “{}”, its settings in its tags: strength, openings, handicap, takebacks.", g.saved_in),
                true);
        } else if (!g.save_error.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
            wrapped(g.save_error);
            ImGui::PopStyleColor();
        }
        // A variant's game (#215): the review knows chess only, greyed with why.
        const bool variant = study::lichessVariant(g.kept.variant);
        ImGui::BeginDisabled(g.reviewed || b.reviewing() || g.final_game.moves.empty() || variant);
        if (primaryButton(TR("Review it"))) {
            g.reviewed = true;
            startGameReview();
        }
        ImGui::EndDisabled();
        if (variant) tip(variantOffText(g.kept.variant, VariantOff::Analysis));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", variant
                                      ? trf("{} · the review knows chess only", variantLabel(g.kept.variant)).c_str()
                                  : b.reviewing() ? TR("the review runs: its marks come into the notation")
                                  : g.reviewed    ? TR("reviewed: its marks are in the notation")
                                  : !g.kept.tournament.empty()
                                      ? TR("the review, then your mistakes as exercises")  // Enter: the next game
                                      : TR("Enter · the review, then your mistakes as exercises"));
        if (!g.kept.tournament.empty()) {
            // A tournament's game (#219): the tournament's line, its next game, instead of a rematch.
            drawTournamentEndLine();
            ImGui::SameLine();
        } else {
            if (ImGui::Button(TR("Rematch, colours reversed"))) rematch = true;
            ImGui::SameLine();
            if (ImGui::Button(TR("Change the settings"))) page_ = Page::Play;
            ImGui::SameLine();
        }
        if (ImGui::Button(TR("Close##engine_game_end"))) close = true;
        tip(TR("The game stays on the board as any game."));
        if (!play_error_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
            wrapped(play_error_);
            ImGui::PopStyleColor();
        }
        // A variant's mistakes become no exercise (#215): the line is chess's.
        if (userNames().empty() && !g.me.empty() && !variant)
            wrapped(trf("Your mistakes become exercises once RookStudio knows your names: “{}” plays this game "
                        "(Settings › Your names).",
                        g.me),
                    true);
        ImGui::PopTextWrapPos();
        endTinted();
        // Against an engine leaving tactics (#216): those it left, found or missed.
        if (g.kept.settings.way == PlayWay::Tactics) drawTacticsEnd();
    }

    // The user's games against that engine at that level.
    ImGui::Dummy(ImVec2(0, px(4)));
    ui::beginCard("##engine_game_tally");
    ImGui::PushTextWrapPos();
    const auto strength = strengthTag(g.kept.strength);
    const bool variant  = study::lichessVariant(g.kept.variant);  // a variant's games tallied apart (#215)
    const auto tally    = playTally(playedGames(), g.kept.engine, strength,
                                    variant ? std::string(study::variantName(g.kept.variant)) : std::string());
    heading((g.kept.strength.maia > 0 ? trf("Your games against {}", g.kept.engine)
             : variant ? trf("Your {} games against {} at {}", variantInSentence(g.kept.variant), g.kept.engine,
                             strengthText(g.kept.strength))
                       : trf("Your games against {} at {}", g.kept.engine, strengthText(g.kept.strength)))
                .c_str());
    if (tally.games == 0) {
        wrapped(TR("None with a result yet at this level."), true);
    } else {
        auto line = trn("{} game: {} won, {} drawn, {} lost.", "{} games: {} won, {} drawn, {} lost.", tally.games,
                        tally.games, tally.won, tally.drawn, tally.lost);
        if (tally.last_lost && !variant) {
            const auto& l = *tally.last_lost;
            line += " " + trf("The last lost, {}: {}.", ui::dayText(static_cast<std::time_t>(l.at)),
                              endingOf(l.final_fen, l.plies));
            const auto& ex = mistakes_->mistakeRecord().exercises;
            if (std::any_of(ex.begin(), ex.end(), [&](const auto& e) { return e.second.game_key == l.key; }))
                line += " " + std::string(TR("(It is in your exercises.)"));
        }
        wrapped(line);
    }
    if (tally.with_aids > 0)
        wrapped(trn("{} game with aids, not counted.", "{} games with aids, not counted.", tally.with_aids,
                    tally.with_aids),
                true);
    if (tally.with_warnings > 0)
        wrapped(trn("{} game with warnings before a losing move, counted apart.",
                    "{} games with warnings before a losing move, counted apart.", tally.with_warnings,
                    tally.with_warnings),
                true);
    if (tally.with_goal > 0)
        wrapped(trn("{} position played with a goal, counted apart: {} reached.",
                    "{} positions played with a goal, counted apart: {} reached.", tally.with_goal, tally.with_goal,
                    tally.goals_reached),
                true);
    if (tally.with_tactics > 0)
        wrapped(trn("{} game leaving you tactics, counted apart: {} found of {}.",
                    "{} games leaving you tactics, counted apart: {} found of {}.", tally.with_tactics,
                    tally.with_tactics, tally.tactics_found, tally.tactics_left),
                true);
    if (g.record.rated.on) {
        // A counted game (#217): the rating moved; "At your level" makes the next one follow it.
        const ui::TopicRegion rating(guide::topics::RatingAgainstEngines);
        const auto& now = engineRatingNow();
        wrapped(
            trn("Your rating against engines: {} ± {} after {} counted game.",
                "Your rating against engines: {} ± {} after {} counted games.", static_cast<uint64_t>(now.games.size()),
                shownRating(now.glicko.rating), shownRating(now.glicko.deviation), now.games.size()),
            true);
        if (ImGui::TextLink(TR("The history ›##end_history"))) {
            page_             = Page::Play;
            play_part_        = 0;
            play_history_     = true;
            play_history_row_ = -1;
        }
        const bool human = g.kept.strength.maia > 0;
        const bool on    = human ? s.way == PlayWay::Human && s.band == 0
                                 : s.way == PlayWay::Engine && s.at_level && !s.full && s.engine == g.kept.engine;
        const auto level = playLevel().rating;
        if (!g.kept.tournament.empty()) {
            // A tournament's game (#219): its opponents are the tournament's.
        } else if (on) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
            wrapped(human ? trf("The next game at your level: {}.", maiaName(humanRating()))
                          : trf("The next game at your level: {} at {}.", g.kept.engine, level));
            ImGui::PopStyleColor();
        } else if (human || engineNamed(g.kept.engine)) {
            if (chip(trf("At your level · {}", level).c_str(), false, "end_at_level")) {
                if (human) {
                    s.way  = PlayWay::Human;
                    s.band = 0;
                } else {
                    s.way      = PlayWay::Engine;
                    s.engine   = g.kept.engine;
                    s.full     = false;
                    s.method   = StrengthMode::Elo;
                    s.at_level = true;
                    s.elo      = level;
                }
                savePlaySettings();
            }
            tip(TR("Sets the next game's opponent to your rating, which it then follows after each counted game."));
        }
    } else if (g.kept.tournament.empty()) {
        wrapped(g.kept.strength.practical
                    ? TR("It plays at full strength: no level to choose. The Play page changes its way of playing.")
                : !g.kept.strength.full() && !g.kept.strength.maia && !g.kept.strength.nodes && !g.kept.strength.elo
                    ? TR("Choose the next level on the Play page.")
                    : TR("The next level is chosen here; nothing goes up by itself."),
                true);
    }
    if (g.record.rated.on || !g.kept.tournament.empty()) {
        // Counted (#217): the levels around this one's give way to the rating. A tournament's game (#219): its
        // opponents are the tournament's.
    } else if (g.kept.strength.practical) {
        // At full strength (#129): nothing to choose.
    } else if (const int at = g.kept.strength.maia; at > 0) {
        // The human-like opponent (#129): the ratings around this one's (#252).
        bool first = true;
        for (const int d : {-100, 0, 100}) {
            const int band = at + d;
            if (band < MAIA_RATING_LOW || band > MAIA_RATING_HIGH) continue;
            if (!first) ImGui::SameLine(0, px(4));
            first            = false;
            const auto label = maiaName(band);
            if (chip(label.c_str(), s.way == PlayWay::Human && humanRating() == band, label.c_str())) {
                s.way  = PlayWay::Human;
                s.band = band;
                savePlaySettings();
            }
        }
    } else if (const auto* engine = engineNamed(g.kept.engine)) {
        // The level of the next game: around this one's.
        std::vector<Strength> levels;
        if (const auto range = eloRange(*engine); range && (g.kept.strength.elo || g.kept.strength.full())) {
            const int at = g.kept.strength.elo > 0 ? g.kept.strength.elo : range->max;
            for (const int d : {-100, 0, 100}) {
                const int elo = std::clamp(at + d, range->min, range->max);
                if (levels.empty() || levels.back().elo != elo) levels.push_back({elo, 0});
            }
        } else if (supportsNodes(*engine) && (g.kept.strength.nodes || g.kept.strength.full())) {
            const auto steps = nodeSteps();
            const auto at    = std::find(steps.begin(), steps.end(), static_cast<int>(g.kept.strength.nodes));
            const auto i     = at == steps.end() ? steps.size() - 1 : static_cast<std::size_t>(at - steps.begin());
            for (std::size_t k = i > 0 ? i - 1 : 0; k <= std::min(i + 1, steps.size() - 1); ++k)
                levels.push_back({0, static_cast<uint64_t>(steps[k])});
        }
        const auto next = strengthFor(s, *engine);
        // An engine at that level (#129), leaving tactics again after a game that did (#216).
        const auto way = g.kept.settings.way == PlayWay::Tactics ? PlayWay::Tactics : PlayWay::Engine;
        bool first     = true;
        for (const auto& level : levels) {
            const auto label = strengthText(level);
            if (!first) ImGui::SameLine(0, px(4));
            first = false;
            if (chip(label.c_str(), s.way == way && s.engine == engine->name && next == level,
                     strengthTag(level).c_str())) {
                s.way      = way;
                s.engine   = engine->name;
                s.full     = false;
                s.at_level = false;  // a level chosen by hand (#217)
                s.method   = level.elo ? StrengthMode::Elo : StrengthMode::Nodes;
                if (level.elo > 0) s.elo = level.elo;
                if (level.nodes > 0) s.nodes = static_cast<int>(level.nodes);
                savePlaySettings();
            }
        }
    }
    ImGui::PopTextWrapPos();
    ui::endCard();

    if (rematch) {
        const bool white = g.kept.white;
        closeEngineGame();
        startEngineGame(white ? chess::Color::BLACK : chess::Color::WHITE);
    } else if (again) {
        playPositionAgain();
    } else if (close) {
        closeEngineGame();
    }
}

void App::drawEngineGameBanner() {
    const ui::TopicRegion topic(guide::topics::EngineGame);
    beginTinted("##engine_game_hidden", ui::ACCENT);
    ui::inlineIcon(ui::Icon::Lock, ui::ACCENT);
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ui::ACCENT), "%s",
                       TR("Hidden until the end of your game, as you chose"));
    ImGui::TextDisabled("%s", trf("{} plays you: the analysis, the tree, the reference games, the tables and the "
                                  "assistant come back with the result.",
                                  engine_game_->kept.engine)
                                  .c_str());
    if (engine_game_->kept.counted) {
        // A counted game (#217): no "Show them".
        ImGui::TextDisabled("%s", TR("A counted game: nothing shows them before its end."));
    } else {
        if (ImGui::SmallButton(TR("Show them##engine_banner"))) showEngineGameAids();
        ImGui::SameLine();
        ImGui::TextDisabled("%s", TR("the game will be marked “with aids”"));
    }
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();
    endTinted();
}

std::string App::engineGameHiddenText() const {
    if (engine_game_) {
        if (const auto locked = aidLocked(engine_game_->kept, PlayAid::ShowAids); !locked.empty()) return locked;
    }
    return TR("Hidden until the end of your game: Show them first, and the game is marked “with aids”");
}

// ---------------------------------------------------------------------------
// The Play page

void App::drawPlay() {
    ui::pageTitle(TR("Play"), guide::topics::PlayPage);
    // Its parts (M12, boards 4 and 5): against an engine, on Lichess (#84); the one shown last kept.
    if (play_part_ < 0) play_part_ = std::clamp(playSettings().part, 0, 2);
    const auto part = [&](const char* label, int which) {
        ImGui::SameLine(0, which == 0 ? px(14) : px(8));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("·");
        ImGui::SameLine(0, px(8));
        if (partLink(label, play_part_ == which)) {
            play_part_          = which;
            playSettings().part = which;
            savePlaySettings();
        }
    };
    part(TR("Against an engine"), 0);
    part(TR("A tournament"), 2);  // a tournament of the user's own (#219)
    part(TR("On Lichess"), 1);
    ImGui::BeginChild("##play_page", ImVec2(0, 0), ImGuiChildFlags_None);
    if (play_part_ == 1)
        drawPlayLichess();
    else if (play_part_ == 2)
        drawPlayTournament();
    else
        drawPlayEngine();
    ImGui::EndChild();
}

void App::drawPlayEngine() {
    const ui::TopicRegion topic(guide::topics::PlayEngine);
    // The rules (#215): the page shows the way of playing and the opponent in effect under them, and keeps what the
    // user changes; their choices for chess stay as saved (playView(), keepPlayChoice()).
    auto& saved              = playSettings();
    PlaySettings s           = playView(saved, engines_);
    const PlaySettings shown = s;
    bool changed             = false;
    struct Keep {
        App& app;
        PlaySettings& saved;
        const PlaySettings& shown;
        const PlaySettings& edited;
        ~Keep() {
            const nlohmann::json before = saved;
            keepPlayChoice(saved, shown, edited);
            if (nlohmann::json(saved) != before) app.savePlaySettings();
        }
    } keep{*this, saved, shown, s};
    // A game being played, or kept: back to it.
    if (engine_game_ && !engine_game_->over) {
        beginTinted("##play_going", ui::ACCENT);
        ImGui::PushTextWrapPos();
        wrapped(engine_game_->waiting
                    ? trf("Your game against {} was kept when RookStudio closed: it waits on the Board.",
                          engine_game_->kept.engine)
                    : trf("Your game against {} is being played on the Board.", engine_game_->kept.engine));
        if (primaryButton(TR("Back to it"))) {
            if (!engine_game_->waiting && !board_.watching)
                backToEngineGame();
            else
                toStudyBoard();
        }
        ImGui::PopTextWrapPos();
        endTinted();
        ImGui::Dummy(ImVec2(0, px(6)));
    }
    // The history of the user's rating against engines (#217), opened in place of the columns.
    if (play_history_) {
        drawPlayHistory();
        return;
    }
    // The engine chosen, else the analysis's, else the first one.
    const EngineEntry* engine = engineNamed(s.engine);
    if (!engine || engine->inactive) {
        engine = analysisEngine();
        if (engine && engine->inactive) engine = nullptr;
        for (const auto& e : engines_)
            if (!engine && !e.inactive) engine = &e;
        if (engine) {
            s.engine = engine->name;
            changed  = true;
        }
    }
    // Without an engine, the way of playing all the same (#129): like a human needs none, the others one.
    const bool human = s.way == PlayWay::Human;
    if (!engine && !human) {
        drawPlayOpponent(s, changed);
        ImGui::Dummy(ImVec2(0, px(4)));
        if (engines_.empty()) {
            drawFirstEngineCard(TR("A game against an engine needs one in your library."));
        } else {
            ImGui::PushTextWrapPos();
            wrapped(TR("Every engine of your library is set aside: bring one back on the Engines page."), true);
            ImGui::PopTextWrapPos();
        }
        return;  // what changed is kept by `keep`
    }
    const auto lock  = playLock();
    const bool enter = lock.empty() && keyboard::plain() && keyboard::enterPressed();
    if (ImGui::BeginTable("##play_columns", 2, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("##choice", ImGuiTableColumnFlags_WidthStretch, 1.15f);
        ImGui::TableSetupColumn("##you", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        drawPlayOpponent(s, changed);
        ImGui::Dummy(ImVec2(0, px(4)));
        if (const auto* chosen = engineNamed(s.engine)) engine = chosen;
        if (human) {
            // Its rating and its thinking time (#252), and Maia-3 offered while the profile has none.
            drawPlayHumanRating(s, changed);
            ImGui::Dummy(ImVec2(0, px(4)));
            drawPlayHumanTime(s);
            if (!maia3Present() || maia_.job.valid() || !maia_.result.empty()) {
                ImGui::Dummy(ImVec2(0, px(4)));
                drawMaiaOffer(lock.empty() && !maia3Present());  // Enter downloads it, then plays
            }
        } else if (s.way == PlayWay::Practical)
            drawPlayChances(*engine, lock.empty());  // at full strength (#129)
        else
            drawPlayStrength(s, *engine, changed);
        ImGui::Dummy(ImVec2(0, px(4)));
        drawPlayOpenings(s, changed);
        ImGui::TableNextColumn();
        drawPlayYou(s, changed);
        ImGui::Dummy(ImVec2(0, px(4)));
        drawPlayGoal(s, changed);  // a position played with a goal (#208)
        ImGui::Dummy(ImVec2(0, px(4)));
        // A game that counts for the user's rating (#217): its aids locked, greyed here.
        const bool counting = s.count && playCountWhy(s, engine) == NotCounted::None;
        drawPlayHandicap(s, changed, counting);
        ImGui::Dummy(ImVec2(0, px(4)));
        beginTinted("##play_aids", ui::ACCENT);
        ImGui::PushTextWrapPos();
        ImGui::TextUnformatted(TR("The aids during the game: hidden until the end"));
        wrapped(study::lichessVariant(s.rules)
                    ? trf("The analysis comes back with the result, by an engine that knows {}; the tree, the tables "
                          "and the assistant know chess only. “Show them” gives the analysis back during the game; the "
                          "game is then marked “with aids”.",
                          variantInSentence(s.rules))
                : counting ? std::string(TR("The analysis, the tree, the tables and the assistant come back with the "
                                            "result. A counted game does not give them back before: “Show them” is "
                                            "locked."))
                           : std::string(TR("The analysis, the tree, the tables and the assistant come back with the "
                                            "result. “Show them” gives them back during the game; the game is then "
                                            "marked “with aids”.")),
                true);
        ImGui::PopTextWrapPos();
        endTinted();
        ImGui::Dummy(ImVec2(0, px(4)));
        // The user's rating against engines and "Count this game" (#217), above Play.
        drawPlayRatingCard(s, engine, changed);
        ImGui::Dummy(ImVec2(0, px(4)));
        // Play: the start the choice makes, the engine's threads in the core budget.
        ImGui::PushTextWrapPos();
        std::string why;
        bool ready = !playStartFen(s, s.colour == 1 ? chess::Color::WHITE : chess::Color::BLACK, &why).empty();
        if (ready && s.colour == 2) ready = !playStartFen(s, chess::Color::WHITE, &why).empty();
        // The human-like opponent (#129): Maia-3 first (#252); one thread, no pondering. Nor does an engine playing
        // for practical chances ponder.
        const int band     = human ? humanRating() : 0;
        const bool ponders = s.ponder && s.way == PlayWay::Engine;
        if (ready && human && !maia3Present()) {
            ready = false;
            why   = TR("Maia-3 is downloaded first: Enter, or the button of its card.");
        }
        // The rules (#215): an engine that plays them; none, the offer of the opponent's card (Enter downloads).
        const bool rules_offered = s.rules != study::Variant::Standard && !human && !playRulesEngine(s);
        if (ready && rules_offered) {
            ready = false;
            why   = s.rules == study::Variant::Chess960
                        ? std::string(TR("No engine of your library plays Chess960 (UCI_Chess960)."))
                        : trf("No engine of your library plays {} yet: the opponent's card offers one.",
                              variantInSentence(s.rules));
        }
        const int need  = human ? 1 : engine->threads();
        const int busy  = tournamentThreads() + boardThreads() + botThreads();  // the Lichess bot's game too (#85)
        const bool full = busy + need > topology_.logical;
        // The practical chances' network offered (#129): Enter downloads it, the button plays.
        const bool offered =
            (s.way == PlayWay::Practical && !maia3Present()) || (rules_offered && study::lichessVariant(s.rules));
        if (primaryButton(TR("Play"), ready && lock.empty()) || (enter && !offered && ready && !engineGameRunning()))
            startEngineGame();
        ImGui::SameLine(0, px(10));
        // Thinking on the user's time (#218), its threads are busy then too: the game holds them throughout.
        ImGui::TextDisabled(
            "%s",
            human ? trf("Enter · counts in the core budget: Maia-3, one thread of {}", topology_.logical).c_str()
            : offered  // Enter is the network's then (#129)
                ? trf("counts in the core budget: {} of {} threads", need, topology_.logical).c_str()
                : ponders
                      ? trf("Enter · counts in the core budget: {} of {} threads, busy on your "
                            "time too (ponder)",
                            need, topology_.logical)
                            .c_str()
                      : trf("Enter · counts in the core budget: {} of {} threads", need, topology_.logical).c_str());
        if (full && lock.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
            wrapped(
                trf("The machine is full: the tournaments' games and the analysis use {} of its {} threads, and "
                    "this game needs {}. It would slow them down, and the engine too.",
                    busy, topology_.logical, need));
            ImGui::PopStyleColor();
        }
        for (const std::string* text : std::initializer_list<const std::string*>{&lock, &why, &play_error_}) {
            if (text->empty()) continue;
            ImGui::PushStyleColor(ImGuiCol_Text, text == &play_error_ ? ui::BAD : ui::WARN);
            wrapped(*text);
            ImGui::PopStyleColor();
        }
        // The user's games against that engine at that level.
        const auto strength = human                         ? Strength{0, 0, band}
                              : s.way == PlayWay::Practical ? Strength{0, 0, 0, true}
                                                            : strengthFor(s, *engine);
        const auto opponent = human ? maiaName(band) : engine->name;
        const auto tally =
            playTally(playedGames(), opponent, strengthTag(strength),
                      study::lichessVariant(s.rules) ? std::string(study::variantName(s.rules)) : std::string());
        if (tally.games > 0 && human)
            wrapped(trn("Your {} game against {}: {} won, {} drawn, {} lost.",
                        "Your {} games against {}: {} won, {} drawn, {} lost.", tally.games, tally.games, opponent,
                        tally.won, tally.drawn, tally.lost),
                    true);
        else if (tally.games > 0)
            wrapped(trn("Your {} game against {} at {}: {} won, {} drawn, {} lost.",
                        "Your {} games against {} at {}: {} won, {} drawn, {} lost.", tally.games, tally.games,
                        opponent, strengthText(strength), tally.won, tally.drawn, tally.lost),
                    true);
        wrapped(human ? TR("Nothing leaves the machine: the network runs on it.")
                      : TR("Nothing leaves the machine: the engine runs on it."),
                true);
        ImGui::PopTextWrapPos();
        ImGui::EndTable();
    }
    (void)changed;  // kept by `keep`, the user's changes only
}

void App::drawPlayOpponent(PlaySettings& s, bool& changed) {
    ui::beginCard("##play_opponent");
    heading(TR("The opponent"));
    std::vector<const EngineEntry*> active;
    for (const auto& e : engines_)
        if (!e.inactive) active.push_back(&e);
    const auto how = [](const EngineEntry& e) {
        if (const auto r = eloRange(e)) return trf("an Elo from {} to {}", r->min, r->max);
        if (const auto option = strengthOption(e)) return option->name;
        return std::string(supportsNodes(e) ? TR("a strength in nodes a move") : TR("Engine settings"));
    };
    // The rules (#215, point 7): the engines that play them; the others greyed with why (the opponent in effect is the
    // view's, playView()).
    if (active.size() <= 6) {
        for (const auto* e : active) {
            ImGui::PushID(e->name.c_str());
            const bool on      = e->name == s.engine;
            const auto refused = enginePlaysText(*e, s.rules);
            ImGui::BeginDisabled(!refused.empty());
            ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase);
            const bool clicked = ImGui::RadioButton(e->name.c_str(), on && refused.empty());
            ImGui::PopFont();
            ImGui::EndDisabled();
            if (!refused.empty()) tip(refused);
            ImGui::SameLine();
            ImGui::TextDisabled("· %s", refused.empty() ? how(*e).c_str() : refused.c_str());
            if (clicked && !on && refused.empty()) {
                s.engine = e->name;
                changed  = true;
            }
            ImGui::PopID();
        }
    } else {
        ImGui::SetNextItemWidth(px(240));
        if (ImGui::BeginCombo("##play_engine", s.engine.c_str(), ImGuiComboFlags_HeightLargest)) {
            std::vector<std::string> names, more;
            for (const auto* e : active) {
                if (!enginePlays(*e, s.rules)) continue;  // the rules' engines only (#215)
                names.push_back(e->name);
                more.push_back(engineSearchText(*e));
            }
            if (const int i = ui::searchComboItems(names, s.engine, &more); i >= 0) {
                s.engine = names[static_cast<std::size_t>(i)];
                changed  = true;
            }
            ImGui::EndCombo();
        }
        if (const auto* e = engineNamed(s.engine)) {
            ImGui::SameLine();
            ImGui::TextDisabled("· %s", how(*e).c_str());
        }
    }
    if (active.empty()) {
        // No engine (#129): like a human needs none.
        ImGui::PushTextWrapPos();
        wrapped(engines_.empty() ? TR("No engine in your library: “Like a human” needs none.")
                                 : TR("Every engine of your library is set aside: “Like a human” needs none."),
                true);
        ImGui::PopTextWrapPos();
    }
    // A variant no engine of the library plays (#215): Fairy-Stockfish offered in place, Enter downloading it.
    if (study::lichessVariant(s.rules) && !playRulesEngine(s))
        (void)drawVariantEngineOffer(s.rules, playLock().empty() && keyboard::plain() && keyboard::enterPressed(),
                                     true);
    drawPlayWay(s, changed);  // its way of playing (#129)
    ui::endCard();
}

void App::drawPlayStrength(PlaySettings& s, const EngineEntry& engine, bool& changed) {
    if (s.way == PlayWay::Human) return drawPlayHumanRating(s, changed);  // Maia-3's rating (#129, #252)
    ui::beginCard("##play_strength");
    heading(TR("Its strength"));
    using M           = StrengthMode;
    const auto range = eloRange(engine);
    const auto option = strengthOption(engine);
    if (s.at_level && !range) {
        s.at_level = false;
        s.method   = M::Auto;
        changed    = true;
    }
    const auto method = strengthMode(s, engine);
    const auto level  = option ? fmt::format("{} · {}", TR("Level"), option->name) : std::string();
    const auto name   = [&](M m) -> const char* {
        switch (m) {
            case M::Elo:
                return TR("Elo");
            case M::Level:
                return level.c_str();
            case M::Depth:
                return TR("Depth");
            case M::Nodes:
                return TR("Nodes per move");
            case M::Time:
                return TR("Time per move");
            case M::Library:
                return TR("Engine settings");
            case M::Auto:
                return TR("Automatic");
        }
        return "";
    };
    ImGui::BeginDisabled(s.full);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##strength_method", name(method))) {
        for (auto m : {M::Elo, M::Level, M::Depth, M::Nodes, M::Time, M::Library}) {
            if ((m == M::Elo && !range) || (m == M::Level && !option) || (m == M::Depth && !supportsDepth(engine)) ||
                (m == M::Nodes && !supportsNodes(engine)))
                continue;
            if (ImGui::Selectable(name(m), m == method)) {
                s.method   = m;
                s.at_level = false;
                changed    = true;
            }
        }
        ImGui::EndCombo();
    }
    const auto selected = strengthMode(s, engine);
    if (selected == M::Elo) {
        syncPlayLevel(s);
        int elo = std::clamp(s.elo, range->min, range->max);
        ImGui::SetNextItemWidth(std::max(px(120), ImGui::GetContentRegionAvail().x - px(70)));
        if (ImGui::SliderInt("##play_elo", &elo, range->min, range->max, "")) {
            s.elo      = std::clamp((elo + 5) / 10 * 10, range->min, range->max);
            s.at_level = false;  // the slider leaves "At your level" (#217)
            changed    = true;
        }
        ImGui::SameLine();
        ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.05f);
        ImGui::Text("%d", std::clamp(s.elo, range->min, range->max));
        ImGui::PopFont();
    } else if (selected == M::Level) {
        int value = s.full ? option->value : strengthFor(s, engine).level;
        ImGui::SetNextItemWidth(-FLT_MIN);
        const bool percent = option->min == 0 && option->max == 100;
        if (ImGui::SliderInt("##play_level", &value, option->min, option->max, percent ? "%d %%" : "%d",
                             ImGuiSliderFlags_AlwaysClamp)) {
            s.level_engine = engine.name;
            s.level_option = option->name;
            s.level        = value;
            changed        = true;
        }
        ImGui::TextDisabled("%s  ·  %d – %d", option->name.c_str(), option->min, option->max);
    } else if (selected == M::Depth) {
        ImGui::SetNextItemWidth(-FLT_MIN);
        changed |= ImGui::SliderInt("##play_depth", &s.depth, 1, 128, "%d", ImGuiSliderFlags_AlwaysClamp);
    } else if (selected == M::Time) {
        ImGui::SetNextItemWidth(-FLT_MIN);
        changed |= ImGui::SliderInt("##play_time", &s.move_ms, 100, 60000, "%d ms",
                                    ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
    } else if (selected == M::Nodes) {
        const auto steps = nodeSteps();
        int index        = 0;
        for (std::size_t i = 0; i < steps.size(); ++i)
            if (steps[i] <= s.nodes) index = static_cast<int>(i);
        ImGui::SetNextItemWidth(std::max(px(120), ImGui::GetContentRegionAvail().x - px(170)));
        if (ImGui::SliderInt("##play_nodes", &index, 0, static_cast<int>(steps.size()) - 1, "",
                             ImGuiSliderFlags_NoInput)) {
            s.nodes = steps[static_cast<std::size_t>(index)];
            changed = true;
        }
        ImGui::SameLine();
        const auto n = static_cast<uint64_t>(steps[static_cast<std::size_t>(index)]);
        ImGui::TextUnformatted(trn("{} node a move", "{} nodes a move", n, ui::exactCount(n)).c_str());
    }
    ImGui::EndDisabled();
    if (selected == M::Elo) drawPlayLevelChip(s, engine, changed);
    ImGui::PushTextWrapPos();
    if (!s.full && selected == M::Library)
        wrapped(TR("Use the values saved on the engine card, including its own strength settings."), true);
    if (!s.full && selected == M::Depth)
        wrapped(TR("Maximum search depth in half-moves. The clock still applies."), true);
    if (!s.full && !supportsNodes(engine))
        wrapped(engine.protocol == "xboard"
                    ? TR("No node limit reported. Read the engine again to check for WinBoard nps support.")
                    : TR("The external WinBoard adapter does not report support for node or depth limits."),
                true);
    ImGui::PopTextWrapPos();
    if (ImGui::Checkbox(TR("Full strength"), &s.full)) {
        if (s.full) s.at_level = false;  // (#217)
        changed = true;
    }
    if (!engine.strength_option.empty() ||
        std::any_of(engine.uci_options.begin(), engine.uci_options.end(),
                    [&](const auto& o) { return levelOption(engine, o).has_value(); })) {
        ui::sameLineOrWrap(ImGui::CalcTextSize(TR("Strength option…")).x, px(12));
        if (ImGui::TextLink(TR("Strength option…"))) {
            const auto it =
                std::find_if(engines_.begin(), engines_.end(), [&](const auto& e) { return e.name == engine.name; });
            if (it != engines_.end()) {
                selected_engine_ = static_cast<int>(it - engines_.begin());
                engine_marked_.clear();
                page_ = Page::Engines;
            }
        }
    }
    ui::endCard();
}

void App::drawPlayOpenings(PlaySettings& s, bool& changed) {
    ui::beginCard("##play_openings");
    heading(TR("Its style: its openings"));
    // The rules (#215): chess's openings greyed for a variant and Chess960, with why.
    const auto rules_off = openingsOff(s.rules);
    if (!rules_off.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::PushTextWrapPos();
        wrapped(rules_off);
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
    }
    ImGui::BeginDisabled(!rules_off.empty());
    auto& sh = shelf();
    struct Base {
        std::string name, folder;
        uint64_t games = 0;
    };
    std::vector<Base> bases, players;
    for (std::size_t i = 0; i < sh.entries().size(); ++i) {
        const auto& e = sh.entries()[i];
        if (e.source) continue;
        const auto facts = sh.facts(i);
        if (!facts.tree) continue;
        bases.push_back({e.name, e.folder.string(), facts.games});
        if (e.name.rfind(PLAYER_PREFIX, 0) == 0) players.push_back(bases.back());
    }
    auto& reps = repertoires();
    std::vector<const BookEntry*> books;
    for (const auto& b : books_) {
        auto ext = fs::path(b.path).extension().string();
        for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (ext == ".bin" || study::isCtg(b.path)) books.push_back(&b);
    }
    const float indent = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x;
    const auto radio   = [&](const char* label, Openings which, bool enabled) {
        ImGui::BeginDisabled(!enabled);
        const bool clicked = ImGui::RadioButton(label, s.openings == which);
        ImGui::EndDisabled();
        if (clicked && s.openings != which) {
            s.openings = which;
            changed    = true;
        }
    };
    const auto note = [&](const std::string& text) {
        ImGui::Indent(indent);
        ImGui::PushTextWrapPos();
        wrapped(text, true);
        ImGui::PopTextWrapPos();
        ImGui::Unindent(indent);
    };
    // A combo of names after the radio: the one chosen, by its value.
    const auto combo = [&](const char* id, const std::vector<std::pair<std::string, std::string>>& items,
                           std::string& value, Openings which) {
        if (items.empty()) return;
        std::string preview = items.front().first;
        for (const auto& [label, v] : items)
            if (v == value) preview = label;
        ImGui::SameLine();
        ImGui::SetNextItemWidth(std::min(px(260), std::max(px(120), ImGui::GetContentRegionAvail().x)));
        if (ImGui::BeginCombo(id, preview.c_str())) {
            for (const auto& [label, v] : items) {
                if (ImGui::Selectable(label.c_str(), v == value)) {
                    value      = v;
                    s.openings = which;
                    changed    = true;
                }
            }
            ImGui::EndCombo();
        }
    };

    radio(TR("Its own"), Openings::Own, true);
    note(s.way == PlayWay::Human ? TR("No book: Maia-3 from the first move, the openings of players of its rating.")
                                 : TR("No book: the engine from the first move."));

    radio(TR("Your databases"), Openings::Databases, !bases.empty());
    if (bases.empty()) {
        note(TR("None has its opening tree yet: import games on the Databases page."));
    } else {
        std::vector<std::pair<std::string, std::string>> items{{TR("all of them"), ""}};
        for (const auto& b : bases)
            items.push_back({fmt::format("{} · {}", b.name, ui::exactCount(b.games)), b.folder});
        combo("##play_database", items, s.database, Openings::Databases);
        note(TR("The moves played most there, then the engine."));
    }

    radio(TR("Your repertoire"), Openings::Repertoire, !reps.entries().empty());
    if (reps.entries().empty()) {
        note(TR("None yet: make one on the Openings page."));
    } else {
        if (std::none_of(reps.entries().begin(), reps.entries().end(),
                         [&](const RepertoireFile& r) { return r.name == s.repertoire; })) {
            s.repertoire = reps.entries().front().name;
            changed      = true;
        }
        std::vector<std::pair<std::string, std::string>> items;
        for (const auto& r : reps.entries())
            items.push_back({fmt::format("{} · {}", r.name, colourName(r.side == chess::Color::WHITE)), r.name});
        const auto before = s.repertoire;
        combo("##play_repertoire", items, s.repertoire, Openings::Repertoire);
        // Your colour follows the repertoire's.
        if (s.repertoire != before || (changed && s.openings == Openings::Repertoire)) {
            for (const auto& r : reps.entries())
                if (r.name == s.repertoire && s.openings == Openings::Repertoire)
                    s.colour = r.side == chess::Color::WHITE ? 0 : 1;
        }
        note(TR("It plays what you prepared against, then the engine; you play the repertoire's colour."));
    }

    radio(TR("A player's games"), Openings::Player, !players.empty());
    if (players.empty()) {
        note(TR("Prepare a game against a player first, on the Lichess page: their games come into a database."));
    } else {
        if (std::none_of(players.begin(), players.end(), [&](const Base& b) { return b.folder == s.player; })) {
            // The player being prepared against, else the first.
            s.player = players.front().folder;
            if (prep_)
                for (const auto& b : players)
                    if (b.name == std::string(PLAYER_PREFIX) + prep_->opponent) s.player = b.folder;
            changed = true;
        }
        std::vector<std::pair<std::string, std::string>> items;
        for (const auto& b : players)
            items.push_back({trn("{} · {} game", "{} · {} games", b.games, b.name.substr(PLAYER_PREFIX.size()),
                                 ui::exactCount(b.games)),
                             b.folder});
        combo("##play_player", items, s.player, Openings::Player);
        note(TR("The moves they played with the engine's colour, then the engine."));
    }

    radio(TR("A book of the library"), Openings::Book, !books.empty());
    if (books.empty()) {
        note(TR("None in your library: add a Polyglot or CTG book on the Books page."));
    } else {
        if (std::none_of(books.begin(), books.end(), [&](const BookEntry* b) { return b->path == s.book; })) {
            s.book  = books.front()->path;
            changed = true;
        }
        std::vector<std::pair<std::string, std::string>> items;
        for (const auto* b : books) items.push_back({b->name, b->path});
        combo("##play_book", items, s.book, Openings::Book);
        note(TR("Polyglot or CTG: its moves, then the engine."));
    }
    if (ImGui::Checkbox(trf("Vary: at random among the moves played at least {} times", OPENING_LEAST).c_str(),
                        &s.vary))
        changed = true;
    tip(
        trf("Unticked: the move played most, a book's main move first, every time. A book or a repertoire offers each "
            "of its moves; your databases and a player's games those played at least {} times.",
            OPENING_LEAST));
    ImGui::TextDisabled("%s", TR("The engine's own settings stay on its card."));
    ImGui::EndDisabled();
    if (s.handicap != Handicap::None && s.openings != Openings::Own && rules_off.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::WARN);
        ImGui::PushTextWrapPos();
        wrapped(
            TR("With a man given, the openings meet positions they do not have: the engine plays from the first "
               "move."));
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
    }
    ui::endCard();
}

void App::drawPlayYou(PlaySettings& s, bool& changed) {
    ui::beginCard("##play_you");
    heading(TR("You"));
    for (int c = 0; c < 3; ++c) {
        const char* label = c == 0 ? TR("White") : c == 1 ? TR("Black") : TR("At random");
        if (c > 0) ImGui::SameLine(0, px(4));
        if (chip(label, s.colour == c, fmt::format("play_colour{}", c).c_str()) && s.colour != c) {
            s.colour = c;
            changed  = true;
        }
    }
    // The time control (#218, mockup M28, point 18): chips, the one set with "Other…" first; the same for both, or
    // one each.
    std::optional<ui::TopicRegion> clock_topic(std::in_place, guide::topics::TimeControls);
    const float label_w =
        std::max({ImGui::CalcTextSize(TR("Time control")).x, ImGui::CalcTextSize(TR("Your time control")).x,
                  ImGui::CalcTextSize(TR("The engine's")).x});
    const auto row = [&](const char* label, GameClock& clock, int which) {
        const float x = ImGui::GetCursorPosX();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine();
        ImGui::SetCursorPosX(x + label_w + px(10));
        drawPlayClock(s, clock, which, changed);
    };
    const bool fixed = timedStrength(s);
    row(!fixed && s.same_clock ? TR("Time control") : TR("Your time control"), s.clock, 0);
    if (fixed) {
        ImGui::TextDisabled("%s  %s", TR("The engine's"), timeControlText(playClocks(s, true)[1]).c_str());
    } else {
        if (!s.same_clock) row(TR("The engine's"), s.engine_clock, 1);
        if (ImGui::Checkbox(TR("The same for both##play"), &s.same_clock)) {
            changed = true;
            if (play_other_ == 1) play_other_ = -1;
        }
        tip(TR("Untick it to give the engine a clock of its own: unequal time, a handicap too."));
    }
    // A fixed time a move, the same for both (point 20): the user without a clock, or that time too.
    if (s.same_clock && s.clock.move_s > 0) {
        if (ImGui::Checkbox(
                trf("You too: {} s a move (else without a clock)", fmt::format("{:g}", s.clock.move_s)).c_str(),
                &s.fixed_too))
            changed = true;
        tip(TR(
            "The engine takes that time at each move, no more, no less (UCI movetime). Ticked, each of your moves has "
            "it too, and a move past it loses on time; unticked, you play without a clock."));
    }
    clock_topic.reset();
    // Pondering (point 22): off by default; not for the human-like opponent, which does not search, nor for an engine
    // playing for practical chances, whose time goes to the user's replies (#129).
    if (s.way == PlayWay::Engine) {
        if (ImGui::Checkbox(TR("It thinks on your time (ponder)"), &s.ponder)) changed = true;
        tip(
            TR("Stronger at the same time control: after its move it searches on the reply it expects, its threads "
               "busy while you think. What it expects and what it finds are never shown. An engine without a Ponder "
               "setting does not ponder, nor one that does not say which reply it expects (some do not at a limited "
               "strength)."));
    }
    // Where it starts: the start position (the rules' own), the Board's, or a pawn game (#215, point 11).
    const float from_w = std::max(ImGui::CalcTextSize(TR("From")).x, ImGui::CalcTextSize(TR("The rules")).x) + px(10);
    {
        const float x = ImGui::GetCursorPosX();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("From"));
        ImGui::SameLine();
        ImGui::SetCursorPosX(x + from_w);
    }
    const bool pawns = s.rules == study::Variant::Standard && !s.from_board && pawnGame(s.pawn_game);
    if (chip(TR("the start position"), !s.from_board && !pawns, "play_start") && (s.from_board || pawns)) {
        s.from_board = false;
        s.pawn_game.clear();
        changed = true;
    }
    tip(study::lichessVariant(s.rules)        ? trf("The start position of {}.", variantInSentence(s.rules))
        : s.rules == study::Variant::Chess960 ? TR("One of Chess960's starts, chosen below.")
                                              : TR("The usual start position."));
    ImGui::SameLine(0, px(4));
    // The Board's position: a variant's game there for its variant only (#215), greyed with why otherwise.
    const auto board_off = boardPositionOff(s.rules, board_.variant);
    if (!board_off.empty() && s.from_board) {
        s.from_board = false;
        changed      = true;
    }
    ImGui::BeginDisabled(!board_off.empty());
    if (chip(TR("the Board's position"), s.from_board, "play_board") && !s.from_board) {
        s.from_board = true;
        s.pawn_game.clear();
        changed = true;
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", !board_off.empty() ? board_off.c_str() : boardFen().c_str());
    // The pawn games (point 11): kings and pawns, chess's rules, against any engine.
    const auto pawns_off  = pawnGamesOff(s.rules);
    const char* pawn_word = TR("a pawn game");
    ui::sameLineOrWrap(ImGui::CalcTextSize(pawn_word).x + px(24), px(4));
    ImGui::BeginDisabled(!pawns_off.empty());
    if (chip(pawn_word, pawns, "play_pawns") && !pawns) {
        s.from_board = false;
        s.pawn_game  = pawnGames().front().id;
        changed      = true;
    }
    ImGui::EndDisabled();
    tip(!pawns_off.empty() ? pawns_off
                           : std::string(TR("Kings and pawns from their usual squares, for the technique of pawn "
                                            "endgames: chess's rules, against any engine.")));
    if (pawns) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + from_w);
        ImGui::BeginGroup();
        bool first = true;
        for (const auto& p : pawnGames()) {
            const char* name = TR(p.name);
            if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(name).x + px(24), px(4));
            first = false;
            if (chip(name, s.pawn_game == p.id, fmt::format("play_pawns_{}", p.id).c_str()) && s.pawn_game != p.id) {
                s.pawn_game = p.id;
                changed     = true;
            }
            tip(p.fen);
        }
        ImGui::EndGroup();
    }
    drawPlayRules(s, changed);  // the rules (#215)
    ui::endCard();
}

void App::drawPlayRules(PlaySettings& s, bool& changed) {
    const ui::TopicRegion topic(guide::topics::Variants);
    const float label_w = std::max(ImGui::CalcTextSize(TR("From")).x, ImGui::CalcTextSize(TR("The rules")).x) + px(10);
    {
        const float x = ImGui::GetCursorPosX();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("The rules"));  // as "From" above it
        ImGui::SameLine();
        ImGui::SetCursorPosX(x + label_w);
    }
    ImGui::BeginGroup();
    bool first = true;
    for (const auto rules : playRules()) {
        const auto label = rulesLabel(rules);
        if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(label.c_str()).x + px(24), px(4));
        first = false;
        if (chip(label.c_str(), s.rules == rules, fmt::format("play_rules{}", static_cast<int>(rules)).c_str()) &&
            s.rules != rules) {
            s.rules = rules;
            if (rules != study::Variant::Standard) s.pawn_game.clear();
            if (s.from_board && !boardPositionOff(rules, board_.variant).empty()) s.from_board = false;
            changed = true;
        }
        tip(rulesTip(rules));
    }
    ImGui::EndGroup();
    // Chess960 (point 8): its start by its number, or one at random at each game.
    if (s.rules == study::Variant::Chess960 && !s.from_board) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label_w);
        const bool random = s.chess960_number < 0;
        if (chip(TR("at random"), random, "play_960_random") && !random) {
            s.chess960_number = -1;
            changed           = true;
        }
        tip(TR("A start drawn among the 960 at each game, the same for both sides."));
        ImGui::SameLine(0, px(4));
        if (chip(TR("by its number"), !random, "play_960_number") && random) {
            s.chess960_number = 518;
            changed           = true;
        }
        tip(TR("Scharnagl's numbering, from 0 to 959: 518 is the usual start."));
        if (!random) {
            ImGui::SameLine(0, px(6));
            ImGui::SetNextItemWidth(px(64));
            int number = s.chess960_number;
            if (ui::inputInt("##play_960", &number)) {
                s.chess960_number = std::clamp(number, 0, 959);
                changed           = true;
            }
            tip(chess960Fen(s.chess960_number));
        }
        ImGui::SameLine(0, px(10));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", chess960Text(s.chess960_number).c_str());
    }
    ImGui::PushTextWrapPos();
    wrapped(TR("The variants are played against an engine that knows them: Fairy-Stockfish, offered on the "
               "opponent's card and in the engine picker, or any engine whose UCI_Variant setting offers them."),
            true);
    ImGui::PopTextWrapPos();
}

const EngineEntry* App::playRulesEngine(const PlaySettings& s) { return rulesEngine(s, engines_); }

const EngineEntry* App::catalogueEngineInLibrary(const std::string& id) const {
    for (const auto& e : engines_)
        if (e.catalogue == id && e.machine.empty()) return &e;
    return nullptr;
}

void App::choosePlayRules(study::Variant rules) {
    auto& s = playSettings();
    s.rules = rules;
    if (rules != study::Variant::Standard) s.pawn_game.clear();
    if (s.from_board && !boardPositionOff(rules, board_.variant).empty()) s.from_board = false;
    s.part        = 0;
    play_part_    = 0;
    play_history_ = false;
    savePlaySettings();
    page_ = Page::Play;
}

bool App::drawVariantEngineOffer(study::Variant rules, bool enter, bool for_play) {
    readPickerCatalogue(false);
    const auto* entry = catalogueEngineFor(picker_.catalogue, rules);
    beginTinted(for_play ? "##play_variant_offer" : "##analysis_variant_offer", ui::ACCENT);
    ImGui::PushTextWrapPos();
    if (!entry) {
        wrapped(trf("No engine of your library plays {}: add one whose UCI_Variant setting offers it.",
                    variantInSentence(rules)));
        ImGui::PopTextWrapPos();
        endTinted();
        return true;
    }
    // The catalogue's file for this machine: its size from the catalogue's digests, before anything is asked.
    const auto platforms = catalogue::enginePlatforms(cpu());
    uint64_t bytes       = 0;
    bool platform        = false;
    for (const auto& p : platforms) {
        const auto it = entry->files.find(p);
        if (it == entry->files.end()) continue;
        platform = true;
        for (const auto& f : it->second) {
            if (bytes > 0 || !catalogue::meetsNeed(cpu(), f.needs)) continue;
            const std::regex name(catalogue::regexOf(f.asset));
            for (const auto& d : entry->digests)
                if (std::regex_match(d.asset, name)) bytes = d.size;
        }
    }
    auto* pe = pickerEngine(entry->id);
    if (!pe) {
        syncPickerEngines();
        pe = pickerEngine(entry->id);
    }
    const auto* had = catalogueEngineInLibrary(entry->id);
    if (pe && !pe->pick.choices.empty()) bytes = pe->pick.choices.front().asset.size;
    if (had && !pe->install.valid()) {
        // Installed, its options being read (uci): it plays the variant once they are.
        wrapped(trf("{} is in your library: its settings are being read…", had->name), true);
    } else {
        wrapped(variantOfferText(*entry, rules, bytes, platform));
    }
    if (pe && (pe->install.valid() || pe->install_when_known)) {
        if (ImGui::Button(TR("Cancel##variant_offer"))) {
            pe->install_when_known = false;
            pe->for_play           = false;
            if (pe->cancel) *pe->cancel = true;
        }
        ImGui::SameLine();
        const auto size  = pe->progress && pe->install.valid() ? pe->progress->size.load() : 0;
        const auto got   = pe->progress && pe->install.valid() ? pe->progress->bytes.load() : 0;
        const float frac = size ? static_cast<float>(got) / static_cast<float>(size) : 0.0f;
        const ImVec2 at  = ImGui::GetCursorScreenPos();
        const float w = px(160), h = px(6), y = at.y + (ImGui::GetFrameHeight() - h) / 2;
        auto* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(ImVec2(at.x, y), ImVec2(at.x + w, y + h), ImGui::GetColorU32(ImGuiCol_FrameBg), h / 2);
        if (frac > 0)
            dl->AddRectFilled(ImVec2(at.x, y), ImVec2(at.x + w * std::min(1.0f, frac), y + h), ui::ACCENT, h / 2);
        ImGui::Dummy(ImVec2(w, ImGui::GetFrameHeight()));
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", !pe->install.valid() ? TR("Looking at its latest release…")
                                  : size && got >= size
                                      ? TR("checked, then started…")
                                      : trf("downloaded at {} %, then checked", static_cast<int>(frac * 100)).c_str());
    } else if (!had && platform && pe) {
        if (primaryButton(TR("Download it##variant_offer")) || enter) {
            pe->for_play = for_play;
            installPicked(*pe);
        }
        ImGui::SameLine(0, px(8));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", TR("Enter · from its author's GitHub release, its SHA-256 checked, then tried with "
                                     "“uci”"));
    } else if (!platform) {
        if (ImGui::SmallButton(TR("An engine from your disk…##variant_offer"))) {
#ifdef _WIN32
            dialogs_.openFile(Dialogs::Purpose::AddEngine, {{TR("Programs"), "exe"}, {TR("All files"), "*"}});
#else
            dialogs_.openFile(Dialogs::Purpose::AddEngine);
#endif
        }
    }
    if (pe && !pe->result.empty() && pe->result_error) {
        ImGui::PushStyleColor(ImGuiCol_Text, ui::BAD);
        wrapped(pe->result);
        ImGui::PopStyleColor();
        ui::pathTooltip(pe->result_file);
    }
    ImGui::PopTextWrapPos();
    endTinted();
    return true;
}

namespace {

// Two time controls the same as the game writes them: their fields left aside by a fixed time a move do not count.
bool sameControl(const GameClock& a, const GameClock& b) {
    return pgnTimeControl(a) == pgnTimeControl(b) && pgnTimeDelay(a) == pgnTimeDelay(b);
}

}  // namespace

void App::drawPlayClock(PlaySettings& s, GameClock& clock, int which, bool& changed) {
    const auto& presets = clockPresets();
    const bool editing  = play_other_ == which;
    std::vector<GameClock> chips;
    // The one set with "Other…", first, unless it is one of the presets.
    for (const auto& o : s.other)
        if (std::none_of(presets.begin(), presets.end(), [&](const GameClock& p) { return sameControl(p, o); }))
            chips.push_back(o);
    chips.insert(chips.end(), presets.begin(), presets.end());
    ImGui::BeginGroup();
    bool first = true;
    for (std::size_t i = 0; i < chips.size(); ++i) {
        const auto label = timeControlText(chips[i]);
        if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(label.c_str()).x + px(24), px(4));
        first = false;
        if (chip(label.c_str(), !editing && sameControl(clock, chips[i]),
                 fmt::format("play_tc{}_{}", which, i).c_str())) {
            clock       = chips[i];
            play_other_ = -1;
            changed     = true;
        }
        if (chips[i].move_s > 0)
            tip(TR(
                "The engine takes that time at each move (UCI movetime); you play without a clock, or with that time "
                "too."));
        else if (!plainClock(chips[i]))
            tip(
                TR("Periods: what is left of one carries over to the next. The engine is told the moves left until "
                   "the next control (movestogo)."));
    }
    const char* other = TR("Other…");
    ui::sameLineOrWrap(ImGui::CalcTextSize(other).x + px(24), px(4));
    if (chip(other, editing, fmt::format("play_tc_other{}", which).c_str())) {
        if (editing) {
            play_other_ = -1;
        } else {
            // From the time control chosen: what is set becomes the chip shown first.
            if (s.other.empty() || !sameControl(s.other.front(), clock)) s.other = {clock};
            clock       = s.other.front();
            play_other_ = which;
            changed     = true;
        }
    }
    tip(
        TR("Up to three periods (N moves in M minutes, then…), a delay instead of the increment, or a fixed time a "
           "move."));
    ImGui::EndGroup();
    if (editing) drawPlayClockOther(s, clock, changed);
}

void App::drawPlayClockOther(PlaySettings& s, GameClock& clock, bool& changed) {
    if (s.other.empty()) s.other = {clock};
    auto& o = s.other.front();
    const ui::TopicRegion topic(guide::topics::TimeControls);
    beginTinted("##play_clock_other", ui::ACCENT);
    ImGui::PushTextWrapPos();
    bool edited      = false;
    const bool fixed = o.move_s > 0;
    // The periods: the first is the clock's own fields, the others after it; three at most.
    std::vector<ClockPeriod> periods{{o.moves, o.base_s, o.inc_s}};
    periods.insert(periods.end(), o.more.begin(), o.more.end());
    int remove = -1;
    ImGui::BeginDisabled(fixed);
    for (std::size_t i = 0; i < periods.size(); ++i) {
        auto& p = periods[i];
        ImGui::PushID(static_cast<int>(i));
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(trf("Period {}", i + 1).c_str());
        ImGui::SameLine(px(80));
        ImGui::SetNextItemWidth(px(52));
        if (ui::inputInt("##moves", &p.moves)) {
            p.moves = std::clamp(p.moves, 0, 200);
            edited  = true;
        }
        tip(TR("Moves in the period; 0: the rest of the game."));
        ImGui::SameLine(0, px(4));
        ImGui::TextUnformatted(p.moves > 0 ? TR("moves in") : TR("(the rest) in"));
        ImGui::SameLine(0, px(4));
        double minutes = p.base_s / 60.0;
        ImGui::SetNextItemWidth(px(56));
        if (ui::inputDouble("##minutes", &minutes, "%g")) {
            p.base_s = std::clamp(minutes, i == 0 ? 0.25 : 0.0, 600.0) * 60.0;
            edited   = true;
        }
        ImGui::SameLine(0, px(4));
        ImGui::TextUnformatted(TR("min, +"));
        ImGui::SameLine(0, px(4));
        ImGui::SetNextItemWidth(px(48));
        if (ui::inputDouble("##seconds", &p.inc_s, "%g")) {
            p.inc_s = std::clamp(p.inc_s, 0.0, 600.0);
            edited  = true;
        }
        ImGui::SameLine(0, px(4));
        ImGui::TextUnformatted(o.delay ? TR("s of delay") : TR("s a move"));
        if (i > 0) {
            ImGui::SameLine(0, px(8));
            if (ImGui::SmallButton(TR("Remove##period"))) remove = static_cast<int>(i);
        }
        ImGui::PopID();
    }
    if (remove > 0) {
        periods.erase(periods.begin() + remove);
        edited = true;
    }
    if (periods.size() < 3 && ImGui::SmallButton(TR("+ A period"))) {
        // The one before it then counts its moves: 40 when it lasted to the end.
        if (periods.back().moves <= 0) periods.back().moves = 40;
        periods.push_back({0, 1800, periods.back().inc_s});
        edited = true;
    }
    ImGui::SameLine(0, px(8));
    ImGui::TextDisabled("%s", TR("three at most; what is left of a period carries over to the next"));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("After each move"));
    ImGui::SameLine(0, px(8));
    if (chip(TR("an increment"), !o.delay, "play_tc_inc") && o.delay) {
        o.delay = false;
        edited  = true;
    }
    ImGui::SameLine(0, px(4));
    if (chip(TR("a delay"), o.delay, "play_tc_delay") && !o.delay) {
        o.delay = true;
        edited  = true;
    }
    ImGui::EndDisabled();
    wrapped(TR("A delay: the clock waits that many seconds at each move before it counts down; the time not used is "
               "not gained."),
            true);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(TR("Or"));
    ImGui::SameLine(0, px(8));
    const auto fixed_label = trf("a fixed time a move · {} s", fmt::format("{:g}", fixed ? o.move_s : 10.0));
    if (chip(fixed_label.c_str(), fixed, "play_tc_fixed")) {
        o.move_s = fixed ? 0.0 : 10.0;
        edited   = true;
    }
    if (fixed) {
        ImGui::SameLine(0, px(6));
        ImGui::SetNextItemWidth(px(52));
        if (ui::inputDouble("##move_s", &o.move_s, "%g")) {
            o.move_s = std::clamp(o.move_s, 0.1, 3600.0);
            edited   = true;
        }
    }
    wrapped(TR("A fixed time: the engine takes it at each move, no more, no less; you play without a clock, or with "
               "that time too."),
            true);
    if (edited) {
        o.moves  = periods[0].moves;
        o.base_s = periods[0].base_s;
        o.inc_s  = periods[0].inc_s;
        o.more.assign(periods.begin() + 1, periods.end());
        clock   = o;
        changed = true;
    }
    ImGui::PopTextWrapPos();
    endTinted();
}

void App::drawPlayHandicap(PlaySettings& s, bool& changed, bool counting) {
    ui::beginCard("##play_handicap");
    heading(TR("The handicap"));
    ImGui::TextDisabled("%s", TR("What the engine gives at the start:"));
    const auto engine_side = s.colour == 1 ? chess::Color::WHITE : chess::Color::BLACK;
    bool first             = true;
    // The rules (#215): no handicap in a variant nor in Chess960, greyed with why.
    const auto rules_off = handicapOff(s.rules);
    for (const auto h : {Handicap::None, Handicap::Pawn, Handicap::Knight, Handicap::Rook, Handicap::Queen}) {
        auto trial     = s;
        trial.handicap = h;
        const bool can =
            h == Handicap::None || (rules_off.empty() && !playStartFen(trial, engine_side, nullptr).empty() &&
                                    (s.colour != 2 || !playStartFen(trial, chess::Color::WHITE, nullptr).empty()));
        const char* label = handicapName(h);
        if (!first) ui::sameLineOrWrap(ImGui::CalcTextSize(label).x + px(24), px(4));
        first = false;
        ImGui::BeginDisabled(!can);
        if (chip(label, s.handicap == h, fmt::format("play_handicap{}", static_cast<int>(h)).c_str()) &&
            s.handicap != h) {
            s.handicap = h;
            changed    = true;
        }
        ImGui::EndDisabled();
        if (!can)
            tip(!rules_off.empty() ? rules_off
                                   : std::string(TR("Not from this position: the engine has no such man where it "
                                                    "starts, or it is Chess960.")));
    }
    // A counted game (#217): none of these, greyed and unticked while "Count this game" is; theirs come back after.
    // A variant (#215): no hint nor warning, greyed with why (the analysis engine judges chess).
    const auto hints_off = hintsOff(s.rules);
    bool takebacks = s.takebacks && !counting, hints = s.hints && !counting && hints_off.empty(),
         warn          = s.warn && !counting && hints_off.empty();
    const char* locked = TR("Locked while “Count this game” is ticked: no takeback, no hint, no warning, no remarks.");
    ImGui::BeginDisabled(counting);
    if (ImGui::Checkbox(TR("Taking a move back: allowed, counted (Ctrl+Z)"), &takebacks) && !counting) {
        s.takebacks = takebacks;
        changed     = true;
    }
    if (counting) tip(locked);
    ImGui::BeginDisabled(!hints_off.empty());
    if (ImGui::Checkbox(trf("Hints: {} a game (Alt+H)", HINTS).c_str(), &hints) && !counting && hints_off.empty()) {
        s.hints = hints;
        changed = true;
    }
    ImGui::EndDisabled();
    tip(!hints_off.empty() ? hints_off
        : counting         ? std::string(locked)
                           : std::string(TR("The ladder of hints, from the analysis engine's search: the moment, the "
                                            "idea, the piece, then the move as an arrow, Alt+H again for each. A "
                                            "position where it opens counts as one hint, written in the game.")));
    ImGui::EndDisabled();
    {
        // The warning before a losing move (#209): never while a game of the user's is played on Lichess (fair play).
        const bool fair = liveGameOn() != nullptr;
        // Beside the hints when the card has room, as the mockup has the aids (#220 adds a line under them).
        const char* warn_label = TR("Warn me before a losing move");
        ui::sameLineOrWrap(
            ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(warn_label).x, px(24));
        ImGui::BeginDisabled(fair || counting || !hints_off.empty());
        if (ImGui::Checkbox(warn_label, &warn) && !counting && hints_off.empty()) {
            s.warn  = warn;
            changed = true;
        }
        ImGui::EndDisabled();
        tip(fair                 ? TR("Not while one of your games is played on Lichess: fair play.")
            : !hints_off.empty() ? hints_off.c_str()
            : counting ? locked
                       : TR("While you think, the analysis engine weighs your moves. A move that loses 2 pawns or "
                            "more against the best, or turns a win into a draw or a draw into a loss, is held before "
                            "the engine sees it: think again (Esc) or play it anyway (Enter). Counted in the game's "
                            "tags, such games are counted apart. Never on Lichess."));
    }
    drawPlayRemarks(s, changed, counting);  // the opponent's remarks (#220)
    if (counting) {
        const ui::TopicRegion rating(guide::topics::RatingAgainstEngines);
        ImGui::PushStyleColor(ImGuiCol_Text, ui::ACCENT);
        ImGui::PushTextWrapPos();
        wrapped(locked);
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
    }
    ImGui::PushTextWrapPos();
    wrapped(TR("Unequal time is a handicap too. Everything is written in the game: its start, the takebacks, the "
               "hints, the warnings."),
            true);
    ImGui::PopTextWrapPos();
    ui::endCard();
}

// ---------------------------------------------------------------------------
// The page offered once

bool App::playOffered() const {
    for (const auto& v : views_)
        if (v.holds(views::PageId::Play)) return true;
    const auto offered = storage_.pagesOffered();
    return std::find(offered.begin(), offered.end(), "play") != offered.end();
}

void App::answerPlayOffer(bool add) {
    if (add && !views_.empty()) {
        auto& pages = views_[static_cast<std::size_t>(view_)].pages;
        // After Training when the view holds it, else after the Openings, else before Lichess, else before Settings.
        auto at = std::find(pages.begin(), pages.end(), views::PageId::Training);
        if (at == pages.end()) at = std::find(pages.begin(), pages.end(), views::PageId::Openings);
        if (at != pages.end()) {
            ++at;
        } else {
            at = std::find(pages.begin(), pages.end(), views::PageId::Lichess);
            if (at == pages.end()) at = std::find(pages.begin(), pages.end(), views::PageId::Settings);
        }
        pages.insert(at, views::PageId::Play);
        views::tidy(views_[static_cast<std::size_t>(view_)]);
        saveViews();
    }
    auto offered = storage_.pagesOffered();
    if (std::find(offered.begin(), offered.end(), "play") == offered.end()) offered.emplace_back("play");
    if (!options_.scripted) storage_.setPagesOffered(offered);
    play_offer_ = 1;
}

void App::drawPlayOffer() {
    if (play_offer_ < 0) play_offer_ = playOffered() ? 1 : 0;
    if (play_offer_ != 0 || views_.empty() || view().holds(views::PageId::Play)) return;
    if (training_->offerPending() && !view().holds(views::PageId::Training)) return;  // one offer at a time
    beginTinted("##play_offer", ui::ACCENT);
    ImGui::PushTextWrapPos();
    ui::inlineIcon(ui::Icon::Play, ImGui::GetColorU32(ImGuiCol_Text));
    ImGui::SameLine();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.05f);
    ImGui::TextUnformatted(TR("New: the Play page"));
    ImGui::PopFont();
    wrapped(TR("A game against an engine of your library at the strength you choose, with the openings of your "
               "databases, your repertoire, a player or a book, and a handicap if you like. Your view does not change "
               "unless you say so."),
            true);
    if (primaryButton(trf("Add it to {}", view().name).c_str())) answerPlayOffer(true);
    ImGui::SameLine();
    if (ImGui::Button(TR("Not now##play_offer"))) answerPlayOffer(false);
    ImGui::SameLine(0, px(10));
    ImGui::TextDisabled("%s", TR("Ctrl+K “Play against an engine” leads there meanwhile."));
    ImGui::PopTextWrapPos();
    endTinted();
    ImGui::Dummy(ImVec2(0, px(6)));
}

void App::answerAnalysisOffer(bool add) {
    if (add && !views_.empty()) {
        if (static_cast<int>(views_.size()) < views::MAX_VIEWS) {
            views_.push_back(views::analysisView());
            view_ = static_cast<int>(views_.size()) - 1;
        } else {
            auto& pages = views_[static_cast<std::size_t>(view_)].pages;
            auto at     = std::find(pages.begin(), pages.end(), views::PageId::Openings);
            if (at != pages.end())
                ++at;
            else
                at = std::find(pages.begin(), pages.end(), views::PageId::Settings);
            pages.insert(at, views::PageId::Analysis);
            views::tidy(views_[static_cast<std::size_t>(view_)]);
        }
        saveViews();
    }
    auto offered = storage_.pagesOffered();
    if (std::find(offered.begin(), offered.end(), "analysis") == offered.end()) offered.emplace_back("analysis");
    if (!options_.scripted) storage_.setPagesOffered(offered);
    analysis_offer_ = 1;
}

void App::drawAnalysisOffer() {
    if (analysis_offer_ < 0) {
        bool held = false;
        for (const auto& v : views_) held = held || v.holds(views::PageId::Analysis);
        const auto offered = storage_.pagesOffered();
        analysis_offer_    = held || std::find(offered.begin(), offered.end(), "analysis") != offered.end() ? 1 : 0;
    }
    if (analysis_offer_ != 0 || views_.empty()) return;
    // One offer at a time.
    if ((training_->offerPending() && !view().holds(views::PageId::Training)) ||
        (play_offer_ == 0 && !view().holds(views::PageId::Play)))
        return;
    const bool room = static_cast<int>(views_.size()) < views::MAX_VIEWS;
    beginTinted("##analysis_offer", ui::ACCENT);
    ImGui::PushTextWrapPos();
    ui::inlineIcon(ui::Icon::Tree, ImGui::GetColorU32(ImGuiCol_Text));
    ImGui::SameLine();
    ImGui::PushFont(ui::titleFont(), ImGui::GetStyle().FontSizeBase * 1.05f);
    ImGui::TextUnformatted(TR("New: analysis projects"));
    ImGui::PopFont();
    wrapped(
        TR("Leave a position to your engines for hours or days: its analysis tree grows by itself, you steer it, and "
           "everything they find is kept. Your views do not change unless you say so."),
        true);
    const auto add =
        room ? trf("Add the view “{}” (Ctrl+{})", TR("Analysis"), views_.size() + 1) : trf("Add it to {}", view().name);
    if (primaryButton(add.c_str())) answerAnalysisOffer(true);
    ImGui::SameLine();
    if (ImGui::Button(TR("Not now##analysis_offer"))) answerAnalysisOffer(false);
    ImGui::SameLine(0, px(10));
    ImGui::TextDisabled("%s", TR("Ctrl+K “Analysis projects” leads there meanwhile."));
    ImGui::PopTextWrapPos();
    endTinted();
    ImGui::Dummy(ImVec2(0, px(6)));
}

}  // namespace fcg
