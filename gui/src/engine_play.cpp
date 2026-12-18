#include "engine_play.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <tuple>

#include <fmt/include/fmt/format.h>

#include "console.hpp"
#include "engines.hpp"
#include "i18n.hpp"
#include "profile_entries.hpp"
#include "storage.hpp"
#include "ui.hpp"

namespace fcg {

namespace fs = std::filesystem;

namespace {

constexpr std::array<int, 13> NODE_STEPS = {1, 3, 10, 30, 100, 300, 1000, 3000, 10000, 30000, 100000, 300000, 1000000};

// A FEN's placement as 64 squares (a1 = 0 … h8 = 63, '.' for none), and its other fields; none when it cannot be read.
struct FenParts {
    std::array<char, 64> squares{};
    std::string side, castling, ep, half, full;
};

std::optional<FenParts> splitFen(const std::string& fen) {
    std::istringstream in(fen);
    std::string placement;
    FenParts p;
    in >> placement >> p.side >> p.castling >> p.ep >> p.half >> p.full;
    if (placement.empty() || p.side.empty()) return std::nullopt;
    if (p.castling.empty()) p.castling = "-";
    if (p.ep.empty()) p.ep = "-";
    if (p.half.empty()) p.half = "0";
    if (p.full.empty()) p.full = "1";
    p.squares.fill('.');
    int rank = 7, file = 0;
    for (const char c : placement) {
        if (c == '/') {
            if (--rank < 0) return std::nullopt;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
        } else {
            if (file > 7 || std::string_view("PNBRQKpnbrqk").find(c) == std::string_view::npos) return std::nullopt;
            p.squares[static_cast<std::size_t>(rank * 8 + file)] = c;
            ++file;
        }
        if (file > 8) return std::nullopt;
    }
    return p;
}

std::string joinFen(const FenParts& p) {
    std::string placement;
    for (int rank = 7; rank >= 0; --rank) {
        int empty = 0;
        for (int file = 0; file < 8; ++file) {
            const char c = p.squares[static_cast<std::size_t>(rank * 8 + file)];
            if (c == '.') {
                ++empty;
                continue;
            }
            if (empty) placement += static_cast<char>('0' + empty);
            empty = 0;
            placement += c;
        }
        if (empty) placement += static_cast<char>('0' + empty);
        if (rank) placement += '/';
    }
    return fmt::format("{} {} {} {} {} {}", placement, p.side, p.castling, p.ep, p.half, p.full);
}

int squareOf(const char* name) { return (name[1] - '1') * 8 + (name[0] - 'a'); }

std::string squareName(int square) {
    return {static_cast<char>('a' + square % 8), static_cast<char>('1' + square / 8)};
}

// The square of the man the handicap takes, -1 when it is not there.
int handicapSquare(const FenParts& p, Handicap handicap, chess::Color side) {
    const bool white = side == chess::Color::WHITE;
    char man         = 0;
    int square       = -1;
    switch (handicap) {
        case Handicap::None:
            return -1;
        case Handicap::Pawn:
            man    = white ? 'P' : 'p';
            square = squareOf(white ? "f2" : "f7");
            break;
        case Handicap::Knight:
            man    = white ? 'N' : 'n';
            square = squareOf(white ? "b1" : "b8");
            break;
        case Handicap::Rook:
            man    = white ? 'R' : 'r';
            square = squareOf(white ? "a1" : "a8");
            break;
        case Handicap::Queen: {
            man    = white ? 'Q' : 'q';
            square = squareOf(white ? "d1" : "d8");
            if (p.squares[static_cast<std::size_t>(square)] == man) return square;
            // Else the only queen it has.
            int found = -1, count = 0;
            for (int i = 0; i < 64; ++i) {
                if (p.squares[static_cast<std::size_t>(i)] == man) {
                    found = i;
                    ++count;
                }
            }
            return count == 1 ? found : -1;
        }
    }
    return p.squares[static_cast<std::size_t>(square)] == man ? square : -1;
}

}  // namespace

PlaySettings readPlaySettings(const fs::path& profile) {
    // Setting by setting (#143): one of another type keeps its default, said, the file as it was kept beside it, which
    // the next save writes without it; a file cut short is kept aside and said.
    return readProfileEntries<PlaySettings>(profile / "play.json");
}

bool writePlaySettings(const fs::path& profile, const PlaySettings& settings) {
    std::error_code ec;
    fs::create_directories(profile, ec);
    return writeJson(profile / "play.json", nlohmann::json(settings));
}

std::optional<EloRange> eloRange(const EngineEntry& engine) {
    for (const auto& o : engine.uci_options) {
        if (o.name != "UCI_Elo" || o.type != "spin") continue;
        try {
            const EloRange r{std::stoi(o.min), std::stoi(o.max)};
            if (r.min > 0 && r.max > r.min) return r;
        } catch (const std::exception&) {
        }
    }
    return std::nullopt;
}

std::span<const int> nodeSteps() { return NODE_STEPS; }

std::span<const PlayWayInfo> playWays() {
    static const std::array<PlayWayInfo, 4> ways = {{
        {PlayWay::Engine, N_("An engine"),
         N_("The best move at its strength. Weakened, an engine plays strongly, then blunders all at once; "
            "“Like a human” plays rather the moves of a player of that level.")},
        {PlayWay::Human, N_("Like a human"),
         N_("Maia-3 plays the move a player of that rating would play on Lichess, mistakes included: a network that "
            "learnt from their games, its moves in a few milliseconds, without searching.")},
        {PlayWay::Practical, N_("For practical chances"),
         N_("At full strength. When several moves are as good (dozens at 0.00 in an endgame), it plays the one that "
            "leaves you the most losing replies; while it is not worse, no repetition, no dead draw, no material given "
            "back. The same choice serves the endgames of the training.")},
        {PlayWay::Tactics, N_("Leaving you tactics"),
         N_("It plays at its strength and, now and then, a move that looks sound but leaves you a tactic: a single "
            "move wins. Nothing says so during the game; afterwards, those you missed go into the day's review.")},
    }};
    return ways;
}

const PlayWayInfo& playWayInfo(PlayWay way) {
    for (const auto& w : playWays())
        if (w.way == way) return w;
    return playWays().front();
}

std::optional<LevelOption> levelOption(const EngineEntry& engine, const UciOptionInfo& o) {
    if (o.type != "spin" || o.name.empty() || o.name == "UCI_Elo" || o.name == "UCI_LimitStrength" ||
        o.name == "Hash" || o.name == "Threads" || o.name == "MultiPV" || o.name == "Move Overhead")
        return std::nullopt;
    const auto parse = [](const std::string& text, int& value) {
        const auto end      = text.data() + text.size();
        const auto [at, ec] = std::from_chars(text.data(), end, value);
        return ec == std::errc{} && at == end;
    };
    LevelOption result{o.name, 0, 0, 0};
    // SliderInt requires both bounds to fit in half the signed range.
    if (!parse(o.min, result.min) || !parse(o.max, result.max) || result.min >= result.max ||
        result.min < INT32_MIN / 2 || result.max > INT32_MAX / 2)
        return std::nullopt;
    const auto* saved = engine.option(o.name);
    if (!parse(saved ? *saved : o.default_value, result.value)) result.value = result.min;
    result.value = std::clamp(result.value, result.min, result.max);
    return result;
}

std::optional<LevelOption> strengthOption(const EngineEntry& engine) {
    for (const auto& o : engine.uci_options) {
        if (!engine.strength_option.empty()) {
            if (o.name == engine.strength_option) return levelOption(engine, o);
            continue;
        }
        std::string name = o.name;
        for (auto& c : name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (name == "skill level" || name == "strength" || name == "strength (sop)" || name == "sop")
            if (auto level = levelOption(engine, o)) return level;
    }
    return std::nullopt;
}

bool supportsNodes(const EngineEntry& e) { return e.protocol == "xboard" ? e.wb_nps : !isWinboard(e); }

bool supportsDepth(const EngineEntry& e) { return e.protocol == "xboard" || !isWinboard(e); }

StrengthMode strengthMode(const PlaySettings& s, const EngineEntry& e) {
    using M = StrengthMode;
    if (s.at_level && eloRange(e)) return M::Elo;
    if (s.at_level && s.method == M::Time) return M::Library;
    switch (s.method) {
        case M::Time:
        case M::Library:
            return s.method;
        case M::Nodes:
            if (supportsNodes(e)) return M::Nodes;
            break;
        case M::Depth:
            if (supportsDepth(e)) return M::Depth;
            break;
        case M::Level:
            if (strengthOption(e)) return M::Level;
            break;
        case M::Elo:
        case M::Auto:
            break;
    }
    if (eloRange(e)) return M::Elo;
    if (strengthOption(e)) return M::Level;
    return supportsNodes(e) ? M::Nodes : M::Library;
}

bool timedStrength(const PlaySettings& s) {
    return !s.full && !s.at_level && s.method == StrengthMode::Time &&
           (s.way == PlayWay::Engine || s.way == PlayWay::Tactics);
}

Strength strengthFor(const PlaySettings& s, const EngineEntry& engine) {
    Strength strength;
    if (s.full) return strength;
    switch (strengthMode(s, engine)) {
        case StrengthMode::Elo: {
            const auto range = *eloRange(engine);
            strength.elo     = std::clamp(s.elo, range.min, range.max);
            break;
        }
        case StrengthMode::Level: {
            const auto option = *strengthOption(engine);
            strength.option   = option.name;
            strength.level    = s.level_engine == engine.name && s.level_option == option.name
                                    ? std::clamp(s.level, option.min, option.max)
                                    : option.value;
            break;
        }
        case StrengthMode::Depth:
            strength.depth = std::clamp(s.depth, 1, 128);
            break;
        case StrengthMode::Nodes:
            strength.nodes = static_cast<uint64_t>(std::clamp(s.nodes, NODE_STEPS.front(), NODE_STEPS.back()));
            break;
        case StrengthMode::Time:
            strength.move_ms = std::clamp(s.move_ms, 100, 60000);
            break;
        case StrengthMode::Library:
            strength.library = true;
            break;
        case StrengthMode::Auto:
            break;  // resolved above
    }
    return strength;
}

void applyStrength(EngineEntry& engine, const Strength& strength) {
    if (strength.library) return;
    if (!strength.option.empty()) {
        for (const auto& o : engine.uci_options) {
            if (o.name != strength.option) continue;
            if (const auto level = levelOption(engine, o))
                engine.setOption(o.name, std::to_string(std::clamp(strength.level, level->min, level->max)));
            break;
        }
    }
    const bool limit = std::any_of(engine.uci_options.begin(), engine.uci_options.end(),
                                   [](const UciOptionInfo& o) { return o.name == "UCI_LimitStrength"; });
    if (strength.elo > 0) {
        engine.setOption("UCI_LimitStrength", "true");
        engine.setOption("UCI_Elo", std::to_string(strength.elo));
    } else if (limit) {
        // Its full strength, or the nodes a move: whatever its card says of its strength left aside for the game.
        engine.setOption("UCI_LimitStrength", "false");
    }
}

std::string strengthText(const Strength& strength) {
    if (strength.maia > 0) return trf("like a player of {}", strength.maia);
    if (strength.practical) return TR("full strength, for practical chances");
    if (strength.library) return TR("Engine settings");
    if (strength.depth) return trf("Depth {}", strength.depth);
    if (strength.move_ms) return timeControlText(fixedClock(strength.move_ms / 1000.0));
    if (!strength.option.empty()) return fmt::format("{} {}", strength.option, strength.level);
    if (strength.elo > 0) return trf("Elo {}", strength.elo);
    if (strength.nodes > 0)
        return trn("{} node a move", "{} nodes a move", strength.nodes, ui::exactCount(strength.nodes));
    return TR("full strength");
}

std::string strengthTag(const Strength& strength) {
    if (strength.maia > 0)
        return strength.maia_model.empty() ? fmt::format("Maia-3 {}", strength.maia)
                                           : fmt::format("Maia-3 {} {}", strength.maia_model, strength.maia);
    if (strength.practical) return "full, practical chances";
    if (strength.library) return "library";
    if (strength.depth) return fmt::format("depth {}", strength.depth);
    if (strength.move_ms) return fmt::format("movetime {}", strength.move_ms);
    if (!strength.option.empty()) return fmt::format("option {} {}", strength.option, strength.level);
    if (strength.elo > 0) return fmt::format("UCI_Elo {}", strength.elo);
    if (strength.nodes > 0) return fmt::format("nodes {}", strength.nodes);
    return "full";
}

std::string maiaName(int rating) { return fmt::format("Maia-3 {}", rating); }

std::string levelKey(std::string_view tag) {
    // "Maia-3 5M 1500": "Maia-3 1500".
    if (tag.rfind("Maia-3 ", 0) == 0) {
        const auto last = tag.rfind(' ');
        if (last > 6) return fmt::format("Maia-3{}", tag.substr(last));
    }
    return std::string(tag);
}

std::optional<std::string> handicapFen(const std::string& fen, Handicap handicap, chess::Color side, bool chess960) {
    if (handicap == Handicap::None || chess960) return std::nullopt;
    auto p = splitFen(fen);
    if (!p) return std::nullopt;
    const int square = handicapSquare(*p, handicap, side);
    if (square < 0) return std::nullopt;
    p->squares[static_cast<std::size_t>(square)] = '.';
    if (handicap == Handicap::Rook) {
        // The a-rook gone, castling on the queen's side with it.
        std::erase(p->castling, side == chess::Color::WHITE ? 'Q' : 'q');
        if (p->castling.empty()) p->castling = "-";
    }
    if (handicap == Handicap::Pawn) p->ep = "-";  // the pawn that could take, or be taken, may be the one gone
    return joinFen(*p);
}

const char* handicapName(Handicap handicap) {
    switch (handicap) {
        case Handicap::None:
            return TR("nothing");
        case Handicap::Pawn:
            return TR("a pawn (f)");
        case Handicap::Knight:
            return TR("a knight (b)");
        case Handicap::Rook:
            return TR("a rook (a)");
        case Handicap::Queen:
            return TR("the queen");
    }
    return "";
}

std::string handicapTag(const std::string& fen, Handicap handicap, chess::Color side) {
    const auto p = splitFen(fen);
    if (!p || handicap == Handicap::None) return {};
    const int square = handicapSquare(*p, handicap, side);
    if (square < 0) return {};
    const char* man = handicap == Handicap::Pawn     ? "pawn"
                      : handicap == Handicap::Knight ? "knight"
                      : handicap == Handicap::Rook   ? "rook"
                                                     : "queen";
    return fmt::format("{} {}", man, squareName(square));
}

std::optional<chess::Move> pickOpening(std::vector<OpeningChoice> choices, bool vary, uint64_t least,
                                       std::mt19937& rng) {
    std::erase_if(choices, [&](const OpeningChoice& c) {
        return c.move == chess::Move::NO_MOVE || c.weight < std::max<uint64_t>(least, 1);
    });
    if (choices.empty()) return std::nullopt;
    if (!vary) {
        return std::max_element(choices.begin(), choices.end(),
                                [](const OpeningChoice& a, const OpeningChoice& b) {
                                    return std::tie(a.main, a.weight) < std::tie(b.main, b.weight);
                                })
            ->move;
    }
    uint64_t total = 0;
    for (const auto& c : choices) total += c.weight;
    std::uniform_int_distribution<uint64_t> pick(0, total - 1);
    uint64_t at = pick(rng);
    for (const auto& c : choices) {
        if (at < c.weight) return c.move;
        at -= c.weight;
    }
    return choices.back().move;
}

std::optional<std::string> OpeningBook::move(const chess::Board& board) {
    if (!source_) return std::nullopt;
    auto choices = source_(board);
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    std::erase_if(choices,
                  [&](const OpeningChoice& c) { return std::find(legal.begin(), legal.end(), c.move) == legal.end(); });
    const auto move = pickOpening(std::move(choices), vary_, least_, rng_);
    if (!move) return std::nullopt;
    return chess::uci::moveToUci(*move, board.chess960());
}

std::optional<tour::BookGame> bookGameOf(const ReplayGame& game, bool engine_white, int last_book, bool chess960) {
    const int white = game.result == "1-0" ? 1 : game.result == "0-1" ? -1 : game.result == "1/2-1/2" ? 0 : 2;
    if (white == 2 || last_book < 0) return std::nullopt;
    tour::BookGame out;
    out.fen           = game.start_fen.empty() ? std::string(chess::constants::STARTPOS) : game.start_fen;
    out.score         = engine_white ? white : -white;
    out.chess960      = chess960;
    const auto engine = engine_white ? chess::Color::WHITE : chess::Color::BLACK;
    bool any          = false;
    for (std::size_t ply = 0; ply < game.moves.size(); ++ply) {
        const auto& m = game.moves[ply];
        out.moves.push_back(chess::uci::moveToUci(m.move, chess960));
        const bool book = m.mover == engine && static_cast<int>(ply) <= last_book;
        out.by_book.push_back(book);
        any = any || book;
    }
    if (!any) return std::nullopt;
    return out;
}

void appendPlayedGame(const fs::path& folder, const PlayedGame& game) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    nlohmann::json line = game;
    if (game.warnings > 0) line["warnings"] = game.warnings;  // the lines without stay as they were
    if (!game.model.empty()) line["model"] = game.model;      // against Maia-3 only (#252)
    writeGoalRecord(line, game.goal);                         // a game with a goal only (#208)
    if (game.tactics.on)                                      // against an engine leaving tactics only (#216)
        line["tactics"] = {{"kind", game.tactics.kind},
                           {"often", game.tactics.often},
                           {"left", game.tactics.left},
                           {"found", game.tactics.found}};
    if (!game.variant.empty()) line["variant"] = game.variant;  // one of Lichess's variants only (#215)
    if (game.rated.on) {  // counted for the rating against engines only (#217)
        const auto hundredths = [](double v) { return std::round(v * 100.0) / 100.0; };
        nlohmann::json rated  = {{"opponent", game.rated.opponent},
                                 {"before", hundredths(game.rated.before)},
                                 {"after", hundredths(game.rated.after)},
                                 {"rd", hundredths(game.rated.deviation)},
                                 {"clock", game.rated.clock}};
        if (game.rated.game >= 0) rated["game"] = game.rated.game;
        line["rated"] = std::move(rated);
    }
    (void)appendJsonLine(folder / "games.jsonl", line);
}

std::vector<PlayedGame> readPlayedGames(const fs::path& folder) {
    std::vector<PlayedGame> out;
    // A line of another type, or cut short by a crash, is left out and said (#143); the file, only added to, keeps it.
    const auto file   = folder / "games.jsonl";
    std::size_t wrong = 0;
    const auto cut    = forEachJsonLine(file, [&](const nlohmann::json& j) {
        try {
            auto g     = j.get<PlayedGame>();
            g.warnings = j.value("warnings", 0);
            g.variant  = j.value("variant", std::string());  // (#215)
            g.model    = j.value("model", std::string());    // (#252)
            g.goal     = readGoalRecord(j);
            if (const auto it = j.find("tactics"); it != j.end() && it->is_object()) {
                g.tactics.on    = true;
                g.tactics.kind  = it->value("kind", TacticKind::Medium);
                g.tactics.often = it->value("often", false);
                g.tactics.left  = it->value("left", 0);
                g.tactics.found = it->value("found", 0);
            }
            // Counted for the rating against engines (#217): a declared strength, else not counted.
            if (const auto it = j.find("rated"); it != j.end() && it->is_object() && it->value("opponent", 0) > 0) {
                g.rated.on        = true;
                g.rated.opponent  = it->value("opponent", 0);
                g.rated.before    = it->value("before", 0.0);
                g.rated.after     = it->value("after", 0.0);
                g.rated.deviation = it->value("rd", 0.0);
                g.rated.clock     = it->value("clock", GameClock{});
                g.rated.game      = it->value("game", int64_t{-1});
            }
            out.push_back(std::move(g));
        } catch (const std::exception&) {
            ++wrong;
        }
    });
    if (const auto unread = wrong + cut; unread > 0)
        Console::instance().add(trn("{}: {} line could not be read and was left out",
                                    "{}: {} lines could not be read and were left out", unread, file.string(), unread),
                                true);
    return out;
}

std::optional<int> userScore(const PlayedGame& game) {
    if (game.result == "1/2-1/2") return 0;
    if (game.result == "1-0") return game.white ? 1 : -1;
    if (game.result == "0-1") return game.white ? -1 : 1;
    return std::nullopt;
}

PlayTally playTally(const std::vector<PlayedGame>& games, const std::string& engine, const std::string& strength,
                    const std::string& variant) {
    PlayTally t;
    for (const auto& g : games) {
        if (g.engine != engine || levelKey(g.strength) != levelKey(strength) || g.variant != variant) continue;
        const auto score = userScore(g);
        if (!score && g.goal.goal == PlayGoal::None) continue;
        if (g.goal.goal != PlayGoal::None) {  // a position played with a goal (#208): apart, whatever its result
            ++t.with_goal;
            if (g.goal.state == GoalState::Reached) ++t.goals_reached;
            continue;
        }
        if (g.tactics.on) {  // it erred on purpose (#216): apart, as the games with a goal
            ++t.with_tactics;
            t.tactics_left += g.tactics.left;
            t.tactics_found += g.tactics.found;
            continue;
        }
        if (g.aids) {
            ++t.with_aids;
            continue;
        }
        if (g.warnings > 0) {  // a losing move held (#209): apart, as games with aids
            ++t.with_warnings;
            continue;
        }
        ++t.games;
        if (*score > 0) ++t.won;
        if (*score == 0) ++t.drawn;
        if (*score < 0) {
            ++t.lost;
            t.last_lost = g;  // the file is in the order the games ended
        }
    }
    return t;
}

std::string endingOf(const std::string& fen, int plies) {
    const auto p = splitFen(fen);
    if (!p) return {};
    int queens = 0, rooks = 0, minors = 0, material = 0;
    for (const char c : p->squares) {
        switch (std::tolower(static_cast<unsigned char>(c))) {
            case 'q':
                ++queens;
                material += 9;
                break;
            case 'r':
                ++rooks;
                material += 5;
                break;
            case 'b':
            case 'n':
                ++minors;
                material += 3;
                break;
            default:
                break;
        }
    }
    if (plies <= 20 && material >= 54) return TR("the opening");
    if (material > 26) return TR("the middlegame");
    if (queens + rooks + minors == 0) return TR("a pawn endgame");
    if (queens == 0 && minors == 0) return TR("a rook endgame");
    if (rooks == 0 && minors == 0) return TR("a queen endgame");
    if (queens == 0 && rooks == 0) return TR("an endgame of minor pieces");
    return TR("an endgame");
}

int fullMoveAt(std::string_view start_fen, int plies) {
    int number = 1;
    bool black = false;
    int field  = 0;
    for (std::size_t at = 0; at < start_fen.size();) {
        const auto end  = std::min(start_fen.find(' ', at), start_fen.size());
        const auto word = start_fen.substr(at, end - at);
        if (!word.empty()) {
            if (field == 1) black = word == "b";
            if (field >= 4 && std::all_of(word.begin(), word.end(), [](char c) { return c >= '0' && c <= '9'; }))
                number = std::max(1, std::atoi(std::string(word).c_str()));
            ++field;
        }
        at = end + 1;
    }
    const int start = (number - 1) * 2 + (black ? 1 : 0);
    return (start + std::max(0, plies)) / 2 + 1;
}

// ---------------------------------------------------------------------------
// The time control (#218)

namespace {

// A duration of a time control: "90 min", "30 s", "1:30 min"; in hours with `hours` ("1 h 30", "2 h").
std::string durationText(double seconds, bool hours = false) {
    const auto s = static_cast<int64_t>(std::llround(seconds));
    if (hours && s >= 3600 && s % 60 == 0) {
        const auto h = s / 3600, m = (s % 3600) / 60;
        return m == 0 ? trf("{} h", h) : trf("{} h {:02}", h, m);
    }
    if (s < 60) return trf("{} s", fmt::format("{:g}", seconds));
    if (s % 60 == 0) return trf("{} min", s / 60);
    return trf("{}:{:02} min", s / 60, s % 60);
}

std::string secondsText(double seconds) { return fmt::format("{:g}", seconds); }

// A period: "40 moves in 90 min", "30 min"; its increment after it, " + 30 s" (" + 30 s a move" with `each`).
std::string periodText(const ClockPeriod& p, bool delay, bool hours, bool each) {
    auto text = p.moves > 0 ? trn("{} move in {}", "{} moves in {}", static_cast<uint64_t>(p.moves), p.moves,
                                  durationText(p.base_s, hours))
                            : durationText(p.base_s, hours);
    if (!delay && p.inc_s > 0)
        text =
            each ? trf("{} + {} s a move", text, secondsText(p.inc_s)) : trf("{} + {} s", text, secondsText(p.inc_s));
    return text;
}

}  // namespace

const std::vector<GameClock>& clockPresets() {
    static const std::vector<GameClock> presets = [] {
        GameClock classical{5400, 0};
        classical.moves = 40;
        classical.more  = {{0, 1800, 30}};
        return std::vector<GameClock>{{180, 2}, {300, 3}, {900, 10}, {5400, 30}, classical, fixedClock(10)};
    }();
    return presets;
}

std::string timeControlText(const GameClock& c) {
    if (c.none) return TR("no clock");
    if (c.move_s > 0) return trf("{} s a move", secondsText(c.move_s));
    const auto periods = clockPeriods(c);
    if (periods.size() == 1 && periods[0].moves == 0 && !c.delay) {
        // "15 + 10", as players say it.
        const auto whole = static_cast<int64_t>(c.base_s);
        if (c.base_s >= 60 && whole % 60 == 0 && whole == c.base_s)
            return fmt::format("{} + {}", whole / 60, secondsText(c.inc_s));
        return fmt::format("{}:{:02} + {}", whole / 60, whole % 60, secondsText(c.inc_s));
    }
    std::string text;
    for (const auto& p : periods) text += (text.empty() ? "" : TR(", then ")) + periodText(p, c.delay, false, false);
    if (c.delay) {
        const auto delay = pgnTimeDelay(c);
        text += " · " + (delay.find(':') == std::string::npos ? trf("delay {} s", delay) : trf("delays {} s", delay));
    }
    return text;
}

std::string playClockText(const GameClock& c) { return plainClock(c) ? clockText(c) : timeControlText(c); }

std::array<GameClock, 2> playClocks(const PlaySettings& s, bool white) {
    auto mine         = s.clock;
    const auto theirs = timedStrength(s) ? fixedClock(std::clamp(s.move_ms, 100, 60000) / 1000.0)
                        : s.same_clock   ? s.clock
                                         : s.engine_clock;
    if (s.same_clock && s.clock.move_s > 0 && !s.fixed_too) mine = noClock();
    return white ? std::array<GameClock, 2>{mine, theirs} : std::array<GameClock, 2>{theirs, mine};
}

std::string periodLine(const GameClock& c, int made, int move) {
    if (plainClock(c) || c.none || c.move_s > 0) return {};
    const auto periods = clockPeriods(c);
    const auto at      = clockPeriodAt(c, made);
    const auto& p      = periods[static_cast<std::size_t>(at.index)];
    std::string line;
    if (periods.size() > 1 || p.moves > 0)
        line = trf("Period {}: {}", at.index + 1, periodText(p, c.delay, true, false));
    else
        line = periodText(p, c.delay, true, false);
    if (at.to_go > 0) {
        line += " · " + trn("move {}, {} move to go", "move {}, {} moves to go", static_cast<uint64_t>(at.to_go), move,
                            at.to_go);
        // After it: the next period, or the same again.
        const auto next = static_cast<std::size_t>(at.index) + 1;
        line += " · " + (next < periods.size() ? trf("then {}", periodText(periods[next], c.delay, true, true))
                                               : std::string(TR("then the same again")));
    }
    if (c.delay) {
        const auto d = clockDelayMs(c, made) / 1000.0;
        line += " · " + trf("delay {} s: the clock waits that long each move before it counts", secondsText(d));
    }
    return line;
}

bool pauseHidesBoard(const KeptGame& game, bool paused) { return paused && game.counted; }

// ---------------------------------------------------------------------------
// The game being played, kept

bool writeKeptGame(const fs::path& folder, const KeptGame& g) {
    const bool variant = study::lichessVariant(g.variant);
    std::error_code ec;
    fs::create_directories(folder, ec);
    auto headers = nlohmann::json::array();
    for (const auto& [k, v] : g.headers) headers.push_back({k, v});
    auto clocks_before = nlohmann::json::array();
    for (const auto& c : g.clocks_before) clocks_before.push_back({c[0], c[1]});
    nlohmann::json j = {{"version", 1},
                        {"settings", g.settings},
                        {"engine", g.engine},
                        {"elo", g.strength.elo},
                        {"nodes", g.strength.nodes},
                        {"openings", g.openings_tag},
                        {"openings_text", g.openings_text},
                        {"white", g.white},
                        {"chess960", g.chess960},
                        {"start_fen", variant ? std::string() : g.start_fen},
                        {"headers", std::move(headers)},
                        {"moves", variant ? std::vector<std::string>{} : g.moves},
                        {"times", g.times},
                        {"clocks_before", std::move(clocks_before)},
                        {"clock_ms", {g.clock_ms[0], g.clock_ms[1]}},
                        {"clocks", {g.clocks[0], g.clocks[1]}},
                        {"takebacks", g.takebacks},
                        {"hints_used", g.hints_used},
                        {"warnings", g.warnings},
                        {"despite", g.despite},
                        {"aids", g.aids},
                        {"last_book", g.last_book},
                        {"book_out", g.book_out}};
    // A variant's game (#215): its variant, start and moves apart, which a program before it does not read.
    if (variant) {
        j["variant"]           = std::string(study::variantName(g.variant));
        j["variant_start_fen"] = g.start_fen;
        j["variant_moves"]     = g.moves;
    }
    // The pause (#218), and a counted game (#217): only when there is one, the file as before otherwise.
    if (g.paused) j["paused"] = true;
    if (g.pauses > 0) j["pauses"] = g.pauses;
    if (g.counted) j["counted"] = true;
    if (g.strength.depth) j["depth"] = g.strength.depth;
    if (g.strength.move_ms) j["move_ms"] = g.strength.move_ms;
    if (g.strength.library) j["library"] = true;
    if (!g.strength.option.empty()) {
        j["strength_option"] = g.strength.option;
        j["level"]           = g.strength.level;
    }
    if (g.strength.maia > 0) j["maia"] = g.strength.maia;  // a human-like opponent (#129)
    if (!g.strength.maia_model.empty()) j["maia_model"] = g.strength.maia_model;  // Maia-3's model (#252)
    if (g.strength.practical) j["practical"] = true;       // an engine playing for practical chances (#129)
    if (!g.tactics.empty()) j["tactics"] = g.tactics;      // the tactics an engine left so far (#216)
    if (g.settings.remarks || !g.remarks.said.empty()) j["remarks"] = g.remarks;  // its remarks (#220)
    if (!g.tournament.empty()) {
        // A game of a tournament of the user's own (#219).
        j["tournament"] = {{"id", g.tournament},
                           {"name", g.tournament_name},
                           {"game", g.tournament_game},
                           {"round", g.tournament_round}};
    }
    if (g.goal.on()) {
        // A position played with a goal (#208): the goal followed so far, the moves graded.
        nlohmann::json goal = {{"goal", g.goal.goal},
                               {"moves", g.goal.moves},
                               {"played", g.goal.played},
                               {"below", g.goal.below},
                               {"state", goalResultTag(g.goal.state)}};
        if (g.goal.start_cp) goal["start_cp"] = *g.goal.start_cp;
        if (g.goal.last_cp) goal["last_cp"] = *g.goal.last_cp;
        j["goal"]   = std::move(goal);
        j["graded"] = g.graded;
        if (!g.card.empty()) j["card"] = g.card;
    }
    return writeJson(folder / "current.json", j);
}

std::optional<KeptGame> readKeptGame(const fs::path& folder) {
    std::ifstream in(folder / "current.json", std::ios::binary);
    if (!in) return std::nullopt;
    const auto j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return std::nullopt;
    try {
        KeptGame g;
        g.settings       = j.at("settings").get<PlaySettings>();
        g.engine         = j.at("engine").get<std::string>();
        g.strength.elo   = j.value("elo", 0);
        g.strength.depth      = std::clamp(j.value("depth", 0), 0, 128);
        g.strength.move_ms    = std::clamp(j.value("move_ms", 0), 0, 60000);
        g.strength.library    = j.value("library", false);
        g.strength.option     = j.value("strength_option", std::string());
        g.strength.level      = j.value("level", 0);
        g.strength.nodes = j.value("nodes", uint64_t{0});
        g.strength.maia  = j.value("maia", 0);
        g.strength.maia_model = j.value("maia_model", std::string());
        g.strength.practical = j.value("practical", false);
        g.openings_tag   = j.value("openings", std::string());
        g.openings_text  = j.value("openings_text", std::string());
        g.white          = j.value("white", true);
        g.chess960       = j.value("chess960", false);
        g.start_fen      = j.at("start_fen").get<std::string>();
        for (const auto& h : j.at("headers"))
            g.headers.emplace_back(h.at(0).get<std::string>(), h.at(1).get<std::string>());
        g.moves = j.at("moves").get<std::vector<std::string>>();
        // A variant's game (#215), its start and moves where a program before it does not look.
        if (const auto v = study::variantOfTag(j.value("variant", std::string())); v && study::lichessVariant(*v)) {
            g.variant   = *v;
            g.start_fen = j.value("variant_start_fen", std::string());
            g.moves     = j.value("variant_moves", std::vector<std::string>{});
        }
        g.times = j.value("times", std::vector<int64_t>{});
        for (const auto& c : j.value("clocks_before", nlohmann::json::array()))
            g.clocks_before.push_back({c.at(0).get<int64_t>(), c.at(1).get<int64_t>()});
        const auto& clock = j.at("clock_ms");
        g.clock_ms        = {clock.at(0).get<int64_t>(), clock.at(1).get<int64_t>()};
        const auto& tc    = j.at("clocks");
        g.clocks          = {tc.at(0).get<GameClock>(), tc.at(1).get<GameClock>()};
        g.takebacks       = j.value("takebacks", 0);
        g.hints_used      = j.value("hints_used", 0);
        g.warnings        = j.value("warnings", 0);
        g.despite         = j.value("despite", std::vector<int>{});
        g.aids            = j.value("aids", false);
        g.last_book       = j.value("last_book", -1);
        g.book_out        = j.value("book_out", false);
        g.paused          = j.value("paused", false);
        g.pauses          = j.value("pauses", 0);
        g.counted         = j.value("counted", false);
        g.tactics         = j.value("tactics", std::vector<TacticLeft>{});
        if (const auto it = j.find("remarks"); it != j.end() && it->is_object()) g.remarks = it->get<RemarkState>();
        if (const auto it = j.find("tournament"); it != j.end() && it->is_object()) {
            g.tournament       = it->value("id", std::string());
            g.tournament_name  = it->value("name", std::string());
            g.tournament_game  = it->value("game", -1);
            g.tournament_round = it->value("round", 0);
        }
        if (const auto it = j.find("goal"); it != j.end() && it->is_object()) {
            g.goal.goal   = it->value("goal", PlayGoal::None);
            g.goal.moves  = it->value("moves", GOAL_MOVES);
            g.goal.played = it->value("played", 0);
            g.goal.below  = it->value("below", 0);
            g.goal.state  = goalStateOfTag(it->value("state", std::string()));
            if (it->contains("start_cp")) g.goal.start_cp = it->at("start_cp").get<int>();
            if (it->contains("last_cp")) g.goal.last_cp = it->at("last_cp").get<int>();
            g.graded = j.value("graded", std::vector<GradedMove>{});
            g.card   = j.value("card", std::string());
        }
        g.times.resize(g.moves.size(), -1);
        if (g.clocks_before.size() != g.moves.size()) g.clocks_before.assign(g.moves.size(), g.clock_ms);
        if (g.engine.empty() || g.start_fen.empty()) return std::nullopt;
        return g;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

void removeKeptGame(const fs::path& folder) {
    std::error_code ec;
    fs::remove(folder / "current.json", ec);
}

std::optional<ReplayGame> keptReplay(const KeptGame& kept) {
    ReplayGame game;
    game.headers   = kept.headers;
    game.start_fen = kept.start_fen;
    // A variant's game (#215): its moves read and played by its rules, never on chess.hpp's board.
    if (study::lichessVariant(kept.variant)) {
        auto board = study::VariantBoard::fromFen(kept.start_fen, kept.variant);
        if (!board) return std::nullopt;
        for (std::size_t i = 0; i < kept.moves.size(); ++i) {
            const auto move = study::parseVariantUci(*board, kept.moves[i]);
            if (!move) return std::nullopt;
            ReplayMove m;
            m.move    = *move;
            m.mover   = board->sideToMoveColor();
            m.san     = study::variantSan(*board, *move);
            m.time_ms = kept.times[i];
            board->play(*move);
            game.moves.push_back(std::move(m));
        }
        return game;
    }
    chess::Board board;
    board.set960(kept.chess960);
    if (!board.setFen(kept.start_fen)) return std::nullopt;
    for (std::size_t i = 0; i < kept.moves.size(); ++i) {
        const auto move = chess::uci::uciToMove(board, kept.moves[i]);
        chess::Movelist legal;
        chess::movegen::legalmoves(legal, board);
        if (move == chess::Move::NO_MOVE || std::find(legal.begin(), legal.end(), move) == legal.end())
            return std::nullopt;
        ReplayMove m;
        m.move    = move;
        m.mover   = board.sideToMove();
        m.san     = chess::uci::moveToSan(board, move);
        m.time_ms = kept.times[i];
        board.makeMove<true>(move);
        game.moves.push_back(std::move(m));
    }
    return game;
}

}  // namespace fcg
