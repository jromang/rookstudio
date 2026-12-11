// A UCI engine of the variants for the tests (#215): Lichess's seven variants and chess, played by RookStudio's own
// rules (study/variant.hpp), so that the game loop, the Play page and the Board's analysis are tested without a
// variant engine downloaded.
//
// It announces UCI_Variant as Fairy-Stockfish names its values (chess, 3check, kingofthehill, racingkings, horde,
// antichess, atomic, crazyhouse), FCG_MOCK_VARIANTS=a,b,… announcing those instead; UCI_Chess960, MultiPV, Threads,
// Hash, UCI_LimitStrength and UCI_Elo (500 to 2850, Fairy-Stockfish's range). It reads "position startpos" as the
// variant's start, "position fen" in Lichess's form or the standard's (three-check's checks left after the en passant
// square), the moves in UCI with drops ("P@d6", "N@d4"). Its move: one that wins at once when there is one (the third
// check, a king in the centre or exploded, a mate, a drop that mates...), else one of the legal moves drawn by the
// position's key, the same each time; its info lines give MultiPV lines in that order, each with a score (the side to
// move's material, mate 1 for a winning move) and a PV of two moves. "go infinite" waits for "stop"; any other go
// answers at once, after FCG_MOCK_MOVE_MS milliseconds when set (a game that lasts, for captures and for a flag fall).
// A move it cannot play, or a FEN it cannot read, is said in an info string.

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <study/variant.hpp>

using fcg::study::Variant;
using fcg::study::VariantBoard;

namespace {

Variant variant = Variant::Standard;
bool chess960   = false;
int multipv     = 1;
VariantBoard board;
bool searching = false;  // "go infinite", waiting for "stop"
std::string best_text;

const char* const NAMES[] = {"chess", "3check",    "kingofthehill", "racingkings",
                             "horde", "antichess", "atomic",        "crazyhouse"};

std::optional<Variant> variantNamed(const std::string& name) {
    if (name == "chess") return Variant::Standard;
    for (int v = 2; v < fcg::study::VARIANT_COUNT; ++v)
        if (fcg::study::uciVariantName(static_cast<Variant>(v)) == name) return static_cast<Variant>(v);
    return std::nullopt;
}

Variant playing() { return variant == Variant::Standard && chess960 ? Variant::Chess960 : variant; }

// The side to move's material less the other's, in centipawns.
int material(const VariantBoard& b) {
    static constexpr int VALUES[6] = {100, 300, 300, 500, 900, 0};
    int total                      = 0;
    for (int kind = 0; kind < 6; ++kind) {
        total += VALUES[kind] * (__builtin_popcountll(b.pieces(b.sideToMove(), kind)) -
                                 __builtin_popcountll(b.pieces(1 - b.sideToMove(), kind)));
        if (kind < 5)
            total += VALUES[kind] * (b.inReserve(b.sideToMove(), kind) - b.inReserve(1 - b.sideToMove(), kind));
    }
    return total;
}

// Whether `move` ends the game at once with the mover's win.
bool wins(const VariantBoard& b, chess::Move move) {
    const auto after = b.after(move);
    const auto end   = after.end();
    if (!end.decisive()) return false;
    const bool white_wins = end.outcome == fcg::study::Outcome::WhiteWins;
    return white_wins == (b.sideToMove() == fcg::study::WHITE_SIDE);
}

// The legal moves, those that win first, the others in an order drawn by the position's key.
std::vector<chess::Move> ordered(const VariantBoard& b) {
    std::vector<chess::Move> winning, others;
    for (const auto m : b.legalMoves()) (wins(b, m) ? winning : others).push_back(m);
    std::mt19937_64 rng(b.key());
    std::shuffle(others.begin(), others.end(), rng);
    winning.insert(winning.end(), others.begin(), others.end());
    return winning;
}

void reportLines(const std::vector<chess::Move>& moves) {
    const int lines = std::min<int>(multipv, static_cast<int>(moves.size()));
    for (int i = 0; i < lines; ++i) {
        const auto m     = moves[static_cast<std::size_t>(i)];
        std::string pv   = fcg::study::variantUci(board, m);
        const auto after = board.after(m);
        const auto reply = after.legalMoves();
        if (!reply.empty()) pv += " " + fcg::study::variantUci(after, reply.front());
        const auto score =
            wins(board, m) ? std::string("mate 1") : "cp " + std::to_string(material(after) * -1 - 15 * i);
        std::cout << "info depth 1 seldepth 1 multipv " << i + 1 << " score " << score << " nodes " << 100 + i
                  << " nps 1000 time 1 pv " << pv << std::endl;
    }
}

void position(std::istringstream& in) {
    std::string word;
    in >> word;
    VariantBoard next(playing());
    if (word == "fen") {
        std::string fen, part;
        while (in >> part && part != "moves") fen += (fen.empty() ? "" : " ") + part;
        if (auto read = VariantBoard::fromFen(fen, playing())) {
            next = *read;
        } else {
            std::cout << "info string cannot read the FEN " << fen << std::endl;
        }
        word = part;
    } else {
        in >> word;  // "moves", or nothing
    }
    if (word == "moves") {
        for (std::string uci; in >> uci;) {
            const auto m = fcg::study::parseVariantUci(next, uci);
            if (!m) {
                std::cout << "info string illegal move " << uci << std::endl;
                break;
            }
            next.play(*m);
        }
    }
    board = next;
}

void go(std::istringstream& in) {
    std::string word;
    bool infinite = false;
    while (in >> word)
        if (word == "infinite") infinite = true;
    const auto moves = ordered(board);
    if (moves.empty()) {
        std::cout << "bestmove (none)" << std::endl;
        return;
    }
    reportLines(moves);
    best_text = "bestmove " + fcg::study::variantUci(board, moves.front());
    if (infinite) {
        searching = true;
        return;
    }
    if (const char* ms = std::getenv("FCG_MOCK_MOVE_MS"))
        std::this_thread::sleep_for(std::chrono::milliseconds(std::atoi(ms)));
    std::cout << best_text << std::endl;
}

}  // namespace

int main() {
    std::ios::sync_with_stdio(false);
    for (std::string line; std::getline(std::cin, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream in(line);
        std::string command;
        in >> command;
        if (command == "uci") {
            std::cout << "id name Variant mover\nid author RookStudio's tests\n";
            std::string vars;
            if (const char* only = std::getenv("FCG_MOCK_VARIANTS")) {
                std::istringstream list(only);
                for (std::string v; std::getline(list, v, ',');) vars += " var " + v;
            } else {
                for (const char* v : NAMES) vars += std::string(" var ") + v;
            }
            std::cout << "option name UCI_Variant type combo default chess" << vars << "\n"
                      << "option name UCI_Chess960 type check default false\n"
                      << "option name MultiPV type spin default 1 min 1 max 500\n"
                      << "option name Threads type spin default 1 min 1 max 512\n"
                      << "option name Hash type spin default 16 min 1 max 1024\n"
                      << "option name UCI_LimitStrength type check default false\n"
                      << "option name UCI_Elo type spin default 1350 min 500 max 2850\n"
                      << "uciok" << std::endl;
        } else if (command == "setoption") {
            std::string word, name, value;
            in >> word;  // "name"
            while (in >> word && word != "value") name += (name.empty() ? "" : " ") + word;
            std::getline(in, value);
            while (!value.empty() && value.front() == ' ') value.erase(value.begin());
            if (name == "UCI_Variant") {
                if (const auto v = variantNamed(value)) variant = *v;
                board = VariantBoard(playing());
            } else if (name == "UCI_Chess960") {
                chess960 = value == "true";
            } else if (name == "MultiPV") {
                multipv = std::max(1, std::atoi(value.c_str()));
            }
        } else if (command == "isready") {
            std::cout << "readyok" << std::endl;
        } else if (command == "ucinewgame") {
            board = VariantBoard(playing());
        } else if (command == "position") {
            position(in);
        } else if (command == "go") {
            go(in);
        } else if (command == "stop") {
            if (searching) {
                searching = false;
                std::cout << best_text << std::endl;
            }
        } else if (command == "quit") {
            break;
        }
    }
    return 0;
}
