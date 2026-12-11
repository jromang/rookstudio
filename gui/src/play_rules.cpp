#include "play_rules.hpp"

#include <algorithm>
#include <array>

#include <fmt/include/fmt/format.h>

#include "board_variant.hpp"
#include "i18n.hpp"
#include "run.hpp"

namespace fcg {

using study::Variant;

namespace {

// Whether an engine named UCI_Chess960 at its last read.
bool plays960(const EngineEntry& engine) {
    return std::any_of(engine.uci_options.begin(), engine.uci_options.end(),
                       [](const UciOptionInfo& o) { return o.name == "UCI_Chess960"; });
}

// The values its UCI_Variant lists; none without one.
const UciOptionInfo* variantOption(const EngineEntry& engine) {
    for (const auto& o : engine.uci_options)
        if (o.name == "UCI_Variant") return &o;
    return nullptr;
}

constexpr std::array<PawnGame, 5> PAWN_GAMES = {{
    {"eight", N_("Eight pawns against eight"), "4k3/pppppppp/8/8/8/8/PPPPPPPP/4K3 w - - 0 1"},
    {"six-open", N_("Six against six, the centre open"), "4k3/ppp2ppp/8/8/8/8/PPP2PPP/4K3 w - - 0 1"},
    {"three", N_("Three against three on a wing"), "6k1/5ppp/8/8/8/8/5PPP/6K1 w - - 0 1"},
    {"four-three", N_("Four against three on a wing"), "6k1/5ppp/8/8/8/8/4PPPP/6K1 w - - 0 1"},
    {"outside", N_("Four against three, a pawn on the other wing"), "6k1/5ppp/8/8/8/8/P4PPP/6K1 w - - 0 1"},
}};

}  // namespace

std::span<const Variant> playRules() {
    static constexpr std::array<Variant, 9> rules = {Variant::Standard,      Variant::Chess960,    Variant::ThreeCheck,
                                                     Variant::KingOfTheHill, Variant::RacingKings, Variant::Horde,
                                                     Variant::Antichess,     Variant::Atomic,      Variant::Crazyhouse};
    return rules;
}

std::string rulesLabel(Variant rules) { return rules == Variant::Standard ? TR("Chess") : variantLabel(rules); }

std::string rulesTip(Variant rules) {
    switch (rules) {
        case Variant::Standard:
            return TR("Chess, from the start position, a pawn game or the Board's position.");
        case Variant::Chess960:
            return TR(
                "Chess960 (Fischer random): the pieces of the first rank shuffled, the same for both sides; "
                "castling as in chess. One of its 960 starts, by its number or at random.");
        default:
            return trf("{} · Lichess: {}\n{}", variantLabel(rules), std::string(study::variantName(rules)),
                       variantRule(rules));
    }
}

bool enginePlays(const EngineEntry& engine, Variant rules) {
    if (rules == Variant::Standard) return true;
    if (rules == Variant::Chess960) return plays960(engine);
    const auto* option = variantOption(engine);
    const auto name    = study::uciVariantName(rules);
    return option && std::find(option->vars.begin(), option->vars.end(), name) != option->vars.end();
}

std::string enginePlaysText(const EngineEntry& engine, Variant rules) {
    if (enginePlays(engine, rules)) return {};
    if (!variantOption(engine))
        return plays960(engine) ? trf("{} plays chess and Chess960 only", engine.name)
                                : trf("{} plays chess only", engine.name);
    return trf("{} does not play {}: its UCI_Variant setting does not offer it", engine.name, variantInSentence(rules));
}

std::string wayOff(Variant rules, PlayWay way) {
    if (way == PlayWay::Engine || rules == Variant::Standard) return {};
    if (rules == Variant::Chess960)
        return way == PlayWay::Human ? TR("Maia learnt from standard games only: not in Chess960.") : std::string();
    const auto name = variantInSentence(rules);
    switch (way) {
        case PlayWay::Human:
            return trf("Maia learnt from chess games only: not in {}.", name);
        case PlayWay::Practical:
            return trf("The practical chances weigh chess positions: not in {}.", name);
        case PlayWay::Tactics:
            return trf("The tactics left are found in chess positions: not in {}.", name);
        case PlayWay::Engine:
            break;
    }
    return {};
}

std::string openingsOff(Variant rules) {
    if (rules == Variant::Standard) return {};
    if (rules == Variant::Chess960)
        return TR(
            "Chess960: your databases, repertoires and books hold no move of its shuffled starts; the engine "
            "plays from the first move.");
    return trf("{}: your databases, repertoires and books hold chess; the engine plays from the first move.",
               variantLabel(rules));
}

std::string goalOff(Variant rules) {
    if (rules == Variant::Standard) return {};
    if (rules == Variant::Chess960) return TR("No goal in Chess960: its moves are graded from chess's starts only.");
    return trf("No goal in {}: the moves are graded by an analysis of chess.", variantInSentence(rules));
}

std::string handicapOff(Variant rules) {
    if (rules == Variant::Standard) return {};
    if (rules == Variant::Chess960) return TR("No handicap in Chess960.");
    return trf("No handicap in {}: its start is its own.", variantInSentence(rules));
}

std::string hintsOff(Variant rules) {
    if (study::lichessVariant(rules))
        return trf("No hints nor warning in {}: they come from the analysis engine's chess.", variantInSentence(rules));
    return {};
}

std::string remarksOff(Variant rules) {
    if (study::lichessVariant(rules))
        return trf("No remarks in {}: the opponent's sentences are made from chess's facts.", variantInSentence(rules));
    return {};
}

std::string pawnGamesOff(Variant rules) {
    if (rules == Variant::Standard) return {};
    return TR("A pawn game is played under chess's rules: choose Chess.");
}

std::string boardPositionOff(Variant rules, Variant board_variant) {
    const bool board_lichess = study::lichessVariant(board_variant);
    if (study::lichessVariant(rules)) {
        if (board_variant == rules) return {};
        return board_lichess
                   ? trf("The Board holds a {} game, not one of {}.", variantInSentence(board_variant),
                         variantInSentence(rules))
                   : trf("The Board holds a chess game: open a {} game there first.", variantInSentence(rules));
    }
    if (board_lichess)
        return trf("The Board holds a {} game: choose {} in The rules to play it on.", variantInSentence(board_variant),
                   variantLabel(board_variant));
    return {};
}

void applyRules(PlaySettings& s) {
    const auto rules = s.rules;
    if (!wayOff(rules, s.way).empty()) s.way = PlayWay::Engine;
    if (rules == Variant::Standard) return;
    s.openings = Openings::Own;
    s.goal     = PlayGoal::None;
    s.handicap = Handicap::None;
    s.pawn_game.clear();
    if (!hintsOff(rules).empty()) {
        s.hints = false;
        s.warn  = false;
    }
    if (!remarksOff(rules).empty()) s.remarks = false;
}

const EngineEntry* rulesEngine(const PlaySettings& s, const std::vector<EngineEntry>& library) {
    const auto named = [&](const std::string& name) -> const EngineEntry* {
        if (name.empty()) return nullptr;
        for (const auto& e : library)
            if (e.name == name && !e.inactive && enginePlays(e, s.rules)) return &e;
        return nullptr;
    };
    if (study::lichessVariant(s.rules))
        if (const auto* e = named(s.variant_engine)) return e;
    if (const auto* e = named(s.engine)) return e;
    for (const auto& e : library)
        if (!e.inactive && enginePlays(e, s.rules)) return &e;
    return nullptr;
}

PlaySettings playView(const PlaySettings& saved, const std::vector<EngineEntry>& library) {
    auto view = saved;
    if (!wayOff(view.rules, view.way).empty()) view.way = PlayWay::Engine;
    if (view.rules != Variant::Standard)
        if (const auto* e = rulesEngine(view, library)) view.engine = e->name;
    return view;
}

void keepPlayChoice(PlaySettings& saved, const PlaySettings& shown, const PlaySettings& edited) {
    const nlohmann::json before = shown, after = edited;
    nlohmann::json out = saved;
    for (const auto& [key, value] : after.items()) {
        if (before.contains(key) && before.at(key) == value) continue;  // not the user's: as saved
        // An opponent chosen under a variant is the variants' own; chess's stays.
        if (key == "engine" && study::lichessVariant(edited.rules) && study::lichessVariant(shown.rules)) {
            out["variant_engine"] = value;
            continue;
        }
        out[key] = value;
    }
    saved = out.get<PlaySettings>();
}

int chess960Number(int number, int drawn) {
    if (number >= 0 && number < 960) return number;
    return ((drawn % 960) + 960) % 960;
}

std::string chess960Text(int number) {
    if (number >= 0 && number < 960) return trf("Chess960 · position {}", number);
    return TR("Chess960 · a position at random");
}

std::span<const PawnGame> pawnGames() { return PAWN_GAMES; }

const PawnGame* pawnGame(std::string_view id) {
    for (const auto& p : PAWN_GAMES)
        if (id == p.id) return &p;
    return nullptr;
}

std::string rulesStartFen(Variant rules, int chess960_number) {
    if (rules == Variant::Chess960) return chess960Fen(chess960Number(chess960_number, 518));
    if (study::lichessVariant(rules)) return std::string(study::variantStartFen(rules));
    return std::string(chess::constants::STARTPOS);
}

const catalogue::Engine* catalogueEngineFor(const catalogue::Catalogue& catalogue, Variant rules) {
    if (!study::lichessVariant(rules)) return nullptr;
    for (const auto& e : catalogue.engines)
        if (e.plays(study::uciVariantName(rules))) return &e;
    return nullptr;
}

std::string variantOfferText(const catalogue::Engine& engine, Variant rules, uint64_t bytes, bool platform) {
    if (!platform) return trf("{} plays {}. {}", engine.name, variantInSentence(rules), noBuildText(engine));
    const auto size = bytes > 0
                          ? trf("{} MB, {}", i18n::decimalText(static_cast<double>(bytes) / 1e6, 1), engine.licence)
                          : engine.licence;
    return trf("{} plays {}: download it ({})?", engine.name, variantInSentence(rules), size);
}

std::string noBuildText(const catalogue::Engine& engine) {
    return trf(
        "No build of {} is published for this system: one you built, or installed with a package manager, can be "
        "added as an engine of your own (An engine from your disk…).",
        engine.name);
}

}  // namespace fcg
