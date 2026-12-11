// fastchess' mock engine (app/tests/mock/engine/random_mover.cpp), with its score before the pv: after "pv" every
// word is a move, so fastchess found no score and warned at every move of every test game.
//
// With FCG_MOCK_STDERR=TEXT it writes "TEXT <move>" on its error output at each move (followed by
// FCG_MOCK_STDERR_PAD dots, when set), and with FCG_MOCK_STDERR_FLOOD=N, N lines of 1000 characters there before its
// uciok: from 70 on, more than a pipe holds. With FCG_MOCK_STDERR_CRASH=N, at its first "go" it writes a line on its
// output, then at once N lines of 1000 characters on its error output ("crash report I/N"), and ends. With
// FCG_MOCK_CRASH_AFTER=N it ends at its Nth "go", after "info string crashing" and without a move: an engine that
// crashes in the middle of a game.
//
// With FCG_MOCK_SLOW_UCIOK=MS it waits MS milliseconds before its uciok, and with FCG_MOCK_SLOW_READY=MS before
// each readyok: an engine slow to load its network or its hash table. With FCG_MOCK_MOVE_MS=MS it thinks MS
// milliseconds over each move, after its info line: games that last, for screenshots of the live view.
//
// With FCG_MOCK_AFTER_BESTMOVE=TEXT it writes its info line, its bestmove, "info string TEXT" and a readyok (as for
// an isready received during its search) in one write: what a reader that stops at the bestmove would lose.
//
// With FCG_MOCK_SEARCH=1 it writes two info lines as a search would, with a seldepth, nodes, nps, a time and a PV of
// two moves, the first line on another move: every chart of the Games tab has something to draw.
//
// With FCG_MOCK_ANALYSIS=1 it also has the options Threads, MultiPV and UCI_ShowWDL, and searches as an analysis
// engine does: "go infinite" writes info lines for depths 1 to 8, one per MultiPV line (the first legal moves in
// order, the best first; with "searchmoves", the first of those moves), with a WDL when asked, and gives its move only
// at "stop"; "go movetime", "go depth" and "go nodes" do the same, then give it at once. Its score is the material of
// the side to move, minus its opponent's, and half of the best piece it can take; with FCG_MOCK_HASH=1, plus the
// searches made since the last ucinewgame, as a hash table that remembers them changes what a search finds. Each
// line is 15 centipawns behind the one before it, FCG_MOCK_STEP centipawns when set: an engine whose lines are close
// (#129, the practical chances).
//
// With FCG_MOCK_CHESS960=1 it also has UCI_Chess960 and UCI_AnalyseMode, and reads castling as the king taking its rook
// once UCI_Chess960 is set: an engine Lichess's external engine API takes (#96). With FCG_MOCK_MOVETIME=1, "go
// movetime" of the analysis takes its time before the bestmove, which a "stop" gives at once: a search that can be cut.
// With FCG_MOCK_QUIT_AFTER=N it ends after the Nth move of its analysis: an engine that dies between two searches.
//
// The game against an engine's clocks (#218): with FCG_MOCK_LOG=FILE it appends each line it receives to FILE. With
// FCG_MOCK_CUT=1 a game's "go" searches FCG_MOCK_MOVE_MS milliseconds (0 when unset) on a thread of its own, which a
// "stop" cuts, its move then given at once: Move now and the pause. With FCG_MOCK_PONDER=1 it has the option Ponder,
// gives "bestmove M ponder R" (R the first legal reply), and a "go ponder" searches until "ponderhit", after which it
// gives its move as a search does, or "stop", which gives it at once.
//
// The tactics an engine leaves (#216): with FCG_MOCK_LINES=FILE, an analysis's search of a position FILE names gives
// the lines FILE gives it instead of its own. Each line of FILE is a position's first four FEN fields, then "|" and its
// lines, best first, each "MOVE CP" (UCI, centipawns for the side to move), separated by "|":
// "rnb2rk1/pp2b1pp/1q2p3/2ppPp2/3P4/2NB1NQ1/PPP2PPP/R4RK1 b - -|c5c4 400|b8d7 10".
//
// The opponent's remarks (#220): with FCG_MOCK_GAME_CP=A,B,C… a game's moves give the scores A, B, C… (centipawns,
// its own side's), one a "go", the last one from then on; 0 without it.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

#include <chess.hpp>

using namespace chess;

std::mt19937 gen;

bool analysis_mode() { return std::getenv("FCG_MOCK_ANALYSIS") != nullptr; }
int multipv     = 1;
int warm        = 0;  // searches since the last ucinewgame (FCG_MOCK_HASH)
bool show_wdl   = false;
bool searching  = false;  // an infinite search, waiting for "stop"
Move infinite_best;
bool chess960 = false;  // UCI_Chess960 set (FCG_MOCK_CHESS960)
std::mutex out_mutex;   // the output, shared with a timed search's thread (FCG_MOCK_MOVETIME)
std::atomic<int> search_id{0};
int searches_done = 0;  // FCG_MOCK_QUIT_AFTER
int goes          = 0;  // FCG_MOCK_CRASH_AFTER
bool pondering    = false;  // a "go ponder" waiting for its ponderhit (FCG_MOCK_PONDER)
std::string best_text;      // a game's bestmove line, given at its end or at "stop" (FCG_MOCK_CUT, FCG_MOCK_PONDER)

// The lines FCG_MOCK_LINES gives a position (its first four FEN fields), none when it names none.
std::vector<std::pair<std::string, int>> scripted_lines(const Board& board) {
    std::vector<std::pair<std::string, int>> out;
    const char* file = std::getenv("FCG_MOCK_LINES");
    if (!file) return out;
    std::string fen = board.getFen(), key;
    int fields      = 0;
    for (const char c : fen) {
        if (c == ' ' && ++fields == 4) break;
        key += c;
    }
    std::ifstream in(file);
    for (std::string line; std::getline(in, line);) {
        const auto bar = line.find('|');
        if (bar == std::string::npos || line.substr(0, bar) != key) continue;
        std::string rest = line.substr(bar + 1);
        while (!rest.empty()) {
            const auto next  = rest.find('|');
            const auto entry = rest.substr(0, next);
            const auto space = entry.find(' ');
            if (space != std::string::npos)
                out.emplace_back(entry.substr(0, space), std::atoi(entry.c_str() + space + 1));
            rest = next == std::string::npos ? std::string() : rest.substr(next + 1);
        }
        break;
    }
    return out;
}

// The score of a game's next move: FCG_MOCK_GAME_CP's next one, its last once they are said; 0 without it.
int game_moves = 0;
int game_cp() {
    const char* list = std::getenv("FCG_MOCK_GAME_CP");
    if (!list || !*list) return 0;
    std::vector<int> cps;
    for (const char* p = list; *p;) {
        char* end = nullptr;
        cps.push_back(static_cast<int>(std::strtol(p, &end, 10)));
        if (end == p) break;
        p = *end == ',' ? end + 1 : end;
    }
    if (cps.empty()) return 0;
    const int at = std::min(game_moves++, static_cast<int>(cps.size()) - 1);
    return cps[static_cast<std::size_t>(at)];
}

// A game's bestmove line: "bestmove M", and with FCG_MOCK_PONDER " ponder R", R the first legal reply.
std::string bestmove_text(const Board& board, Move move) {
    std::string text = "bestmove " + uci::moveToUci(move, chess960);
    if (!std::getenv("FCG_MOCK_PONDER")) return text;
    Board after = board;
    after.makeMove(move);
    auto replies = Movelist();
    movegen::legalmoves(replies, after);
    if (!replies.empty()) text += " ponder " + uci::moveToUci(replies[0], chess960);
    return text;
}

// The search of a game's move on a thread of its own: its move after `ms`, unless a "stop" gave it first.
void timed_move(int ms) {
    const int id = ++search_id;
    std::thread([id, ms] {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        std::lock_guard lock(out_mutex);
        if (!searching || pondering || search_id != id) return;
        searching = false;
        std::cout << best_text << std::endl;
    }).detach();
}

// An analysis's move given: the end of the program after so many, with FCG_MOCK_QUIT_AFTER.
void searched() {
    const char* quit = std::getenv("FCG_MOCK_QUIT_AFTER");
    if (!quit || ++searches_done < std::atoi(quit)) return;
    std::cout << std::flush;
    std::_Exit(0);
}

void initialize_rng(int argc, char *argv[]) {
    if (argc > 1) {
        std::cout << "Using provided seed: " << argv[1] << std::endl;
        unsigned int seed = std::stoi(argv[1]);
        gen.seed(seed);
    } else {
        std::random_device rd;
        auto seed = rd();
        gen.seed(seed);
        std::cout << "Using random seed: " << seed << std::endl;
    }
}

int random_number(int min, int max) {
    std::uniform_int_distribution<> dis(min, max);
    return dis(gen);
}

Move random_move(const Board &board) {
    auto moves = Movelist();
    movegen::legalmoves(moves, board);

    return moves[random_number(0, moves.size() - 1)];
}

void uci_line(Board &board, const std::string &line) {
    if (const char* log = std::getenv("FCG_MOCK_LOG")) {
        std::ofstream out(log, std::ios::app);
        out << line << '\n';
    }
    auto tokens = utils::splitString(line, ' ');

    if (tokens.empty())
        return;
    else if (tokens[0] == "position") {
        // parse position
        if (tokens[1] == "startpos") {
            board = Board();
            board.set960(chess960);
            if (tokens.size() > 2 && tokens[2] == "moves") {
                for (int i = 3; i < tokens.size(); i++) {
                    board.makeMove(uci::uciToMove(board, std::string(tokens[i])));
                }
            }
        } else if (tokens[1] == "fen") {
            std::string fen = "";
            // parse until "moves"
            int i = 2;
            for (; i < tokens.size(); i++) {
                if (tokens[i] == "moves") {
                    i++;
                    break;
                }
                fen += std::string(tokens[i]) + " ";
            }

            board.set960(chess960);
            board.setFen(fen);

            for (; i < tokens.size(); i++) {
                board.makeMove(uci::uciToMove(board, std::string(tokens[i])));
            }
        }
    } else if (tokens[0] == "uci") {
        if (const char *flood = std::getenv("FCG_MOCK_STDERR_FLOOD")) {
            for (int i = 0, n = std::atoi(flood); i < n; ++i) std::cerr << "flood " << std::string(1000, '.') << '\n';
            std::cerr << std::flush;
        }
        std::cout << "id name random_move" << std::endl;
        std::cout << "id author fastchess" << std::endl;
        std::cout << "option name Hash type spin default 16 min 1 max 33554432" << std::endl;
        if (std::getenv("FCG_MOCK_PONDER")) std::cout << "option name Ponder type check default false" << std::endl;
        if (analysis_mode()) {
            std::cout << "option name Threads type spin default 1 min 1 max 1024" << std::endl;
            std::cout << "option name MultiPV type spin default 1 min 1 max 256" << std::endl;
            std::cout << "option name UCI_ShowWDL type check default false" << std::endl;
            if (std::getenv("FCG_MOCK_CHESS960")) {
                std::cout << "option name UCI_Chess960 type check default false" << std::endl;
                std::cout << "option name UCI_AnalyseMode type check default false" << std::endl;
            }
        }
        if (const char *slow = std::getenv("FCG_MOCK_SLOW_UCIOK"))
            std::this_thread::sleep_for(std::chrono::milliseconds(std::atoi(slow)));
        std::cout << "uciok" << std::endl;
    } else if (tokens[0] == "isready") {
        if (const char *slow = std::getenv("FCG_MOCK_SLOW_READY"))
            std::this_thread::sleep_for(std::chrono::milliseconds(std::atoi(slow)));
        std::cout << "readyok" << std::endl;
    } else if (tokens[0] == "ucinewgame") {
        board = Board();
        warm  = 0;
    } else if (tokens[0] == "setoption" && tokens.size() >= 5 && tokens[1] == "name") {
        if (tokens[2] == "MultiPV") multipv = std::max(1, std::atoi(std::string(tokens[4]).c_str()));
        if (tokens[2] == "UCI_ShowWDL") show_wdl = tokens[4] == "true";
        if (tokens[2] == "UCI_Chess960") chess960 = tokens[4] == "true";
    } else if (tokens[0] == "stop") {
        std::lock_guard lock(out_mutex);
        if (searching) {
            searching = false;
            pondering = false;
            if (!best_text.empty())
                std::cout << best_text << std::endl;
            else
                std::cout << "bestmove " << uci::moveToUci(infinite_best, chess960) << std::endl;
        }
    } else if (tokens[0] == "ponderhit") {
        std::lock_guard lock(out_mutex);
        if (searching && pondering) {
            pondering         = false;
            const char* think = std::getenv("FCG_MOCK_MOVE_MS");
            timed_move(think ? std::atoi(think) : 0);
        }
    } else if (tokens[0] == "go" && analysis_mode() && tokens.size() > 1 &&
               (tokens[1] == "infinite" || tokens[1] == "movetime" || tokens[1] == "depth" || tokens[1] == "nodes")) {
        best_text.clear();
        auto moves = Movelist();
        movegen::legalmoves(moves, board);
        // "searchmoves m1 m2…": those alone, in the order of the legal moves.
        if (const auto at = std::find(tokens.begin(), tokens.end(), "searchmoves"); at != tokens.end()) {
            auto only = Movelist();
            for (const auto &m : moves) {
                const auto text = uci::moveToUci(m, chess960);
                if (std::find(at + 1, tokens.end(), text) != tokens.end()) only.add(m);
            }
            moves = only;
        }
        if (moves.empty()) {
            std::cout << "info depth 0 score " << (board.inCheck() ? "mate 0" : "cp 0") << std::endl;
            std::cout << "bestmove (none)" << std::endl;
            return;
        }
        // A position FCG_MOCK_LINES names: its lines, as given (#216).
        if (const auto given =
                tokens[1] == "infinite" ? std::vector<std::pair<std::string, int>>{} : scripted_lines(board);
            !given.empty()) {
            const int n = std::min<int>(multipv, given.size());
            for (int depth = 1; depth <= 8; ++depth)
                for (int i = 0; i < n; ++i)
                    std::cout << "info depth " << depth << " seldepth " << depth + 2 << " multipv " << i + 1
                              << " score cp " << given[i].second << " nodes " << 1000 * depth << " nps 500000 time "
                              << 2 * depth << " pv " << given[i].first << "\n";
            std::cout << "bestmove " << given[0].first << std::endl;
            infinite_best = uci::uciToMove(board, given[0].first);
            searched();
            return;
        }
        const int lines = std::min<int>(multipv, moves.size());
        // The material of the side to move, minus its opponent's, in centipawns: a game's captures swing it.
        int material = 0;
        for (const auto [type, value] : {std::pair{PieceType::PAWN, 100}, std::pair{PieceType::KNIGHT, 300},
                                         std::pair{PieceType::BISHOP, 300}, std::pair{PieceType::ROOK, 500},
                                         std::pair{PieceType::QUEEN, 900}}) {
            material += value * (board.pieces(type, board.sideToMove()).count() -
                                 board.pieces(type, ~board.sideToMove()).count());
        }
        // And half of the best piece it can take: a piece left hanging shows.
        int best_take = 0;
        for (const auto &m : moves) {
            const auto victim = board.at(m.to());
            if (victim == Piece::NONE || victim.color() == board.sideToMove()) continue;
            static const int values[] = {100, 300, 300, 500, 900, 0};
            best_take = std::max(best_take, values[static_cast<int>(victim.type())]);
        }
        material += best_take / 2;
        if (std::getenv("FCG_MOCK_HASH")) material += warm++;
        const char* step_text = std::getenv("FCG_MOCK_STEP");
        const int step        = step_text ? std::atoi(step_text) : 15;
        for (int depth = 1; depth <= 8; ++depth) {
            for (int i = 0; i < lines; ++i) {
                Board after = board;
                after.makeMove(moves[i]);
                auto replies = Movelist();
                movegen::legalmoves(replies, after);
                std::cout << "info depth " << depth << " seldepth " << depth + 2 << " multipv " << i + 1 << " score cp "
                          << material + 40 - step * i + depth;
                if (show_wdl) std::cout << " wdl " << 300 - 20 * i << " 600 " << 100 + 20 * i;
                std::cout << " nodes " << 1000 * depth << " nps 500000 time " << 2 * depth << " pv "
                          << uci::moveToUci(moves[i], chess960);
                if (!replies.empty()) std::cout << " " << uci::moveToUci(replies[0], chess960);
                std::cout << "\n";
            }
        }
        std::cout << std::flush;
        infinite_best = moves[0];
        if (tokens[1] == "infinite") {
            searching = true;
            return;
        }
        if (tokens[1] == "movetime" && tokens.size() > 2 && std::getenv("FCG_MOCK_MOVETIME")) {
            // Its time taken, then its move, unless a "stop" came first.
            std::lock_guard lock(out_mutex);
            searching    = true;
            const int id = ++search_id;
            const int ms = std::atoi(std::string(tokens[2]).c_str());
            std::thread([id, ms] {
                std::this_thread::sleep_for(std::chrono::milliseconds(ms));
                std::lock_guard lock(out_mutex);
                if (!searching || search_id != id) return;
                searching = false;
                std::cout << "bestmove " << uci::moveToUci(infinite_best, chess960) << std::endl;
            }).detach();
            return;
        }
        std::cout << "bestmove " << uci::moveToUci(infinite_best, chess960) << std::endl;
        searched();
    } else if (tokens[0] == "go") {
        if (const char* crash = std::getenv("FCG_MOCK_CRASH_AFTER"); crash && ++goes >= std::atoi(crash)) {
            std::cout << "info string crashing" << std::endl;
            std::_Exit(3);
        }
        if (const char *crash = std::getenv("FCG_MOCK_STDERR_CRASH")) {
            std::cout << "info string crashing" << std::endl;
            std::string report;
            for (int i = 0, n = std::atoi(crash); i < n; ++i)
                report += "crash report " + std::to_string(i + 1) + "/" + std::to_string(n) + " " +
                          std::string(1000, '.') + '\n';
            std::cerr << report << std::flush;
            std::_Exit(3);
        }
        const auto move = random_move(board);
        // A search that a "stop" cuts, and pondering (#218).
        const bool ponder = std::find(tokens.begin(), tokens.end(), "ponder") != tokens.end();
        if (ponder || std::getenv("FCG_MOCK_CUT")) {
            std::lock_guard lock(out_mutex);
            std::cout << "info depth 1 score cp " << game_cp() << " pv " << uci::moveToUci(move, chess960) << std::endl;
            infinite_best = move;
            best_text     = bestmove_text(board, move);
            searching     = true;
            pondering     = ponder;
            if (ponder) {
                ++search_id;
                return;
            }
            const char* think = std::getenv("FCG_MOCK_MOVE_MS");
            timed_move(think ? std::atoi(think) : 0);
            return;
        }
        if (const char *text = std::getenv("FCG_MOCK_STDERR")) {
            const char *pad = std::getenv("FCG_MOCK_STDERR_PAD");
            std::cerr << text << " " << uci::moveToUci(move) << " " << std::string(pad ? std::atoi(pad) : 0, '.')
                      << std::endl;
        }
        if (const char *after = std::getenv("FCG_MOCK_AFTER_BESTMOVE")) {
            std::cout << "info depth 1 score cp 0 pv " << uci::moveToUci(move) << "\nbestmove " << uci::moveToUci(move)
                      << "\ninfo string " << after << "\nreadyok\n"
                      << std::flush;
            return;
        }
        if (std::getenv("FCG_MOCK_SEARCH")) {
            const int depth   = random_number(6, 16);
            const int ms      = random_number(5, 40);
            const long nodes  = 3000L * depth * random_number(8, 12);
            const auto before = random_move(board);
            Board after       = board;
            after.makeMove(move);
            // A reply only while the game goes on: fastchess warns about a PV that continues after its end.
            auto replies = Movelist();
            if (after.isGameOver().second == GameResult::NONE) movegen::legalmoves(replies, after);
            const std::string reply =
                replies.empty() ? "" : " " + uci::moveToUci(replies[random_number(0, replies.size() - 1)]);
            std::cout << "info depth " << depth - 1 << " seldepth " << depth + 2 << " score cp 10 nodes " << nodes / 3
                      << " nps " << nodes / 3 * 1000 / (ms / 2 + 1) << " time " << ms / 2 << " pv "
                      << uci::moveToUci(before) << "\n"
                      << "info depth " << depth << " seldepth " << depth + random_number(2, 8) << " score cp 10 nodes "
                      << nodes << " nps " << nodes * 1000 / ms << " time " << ms << " pv " << uci::moveToUci(move)
                      << reply << std::endl;
        } else {
            std::cout << "info depth 1 score cp " << game_cp() << " pv " << uci::moveToUci(move) << std::endl;
        }
        if (const char *think = std::getenv("FCG_MOCK_MOVE_MS"))
            std::this_thread::sleep_for(std::chrono::milliseconds(std::atoi(think)));
        if (std::getenv("FCG_MOCK_PONDER"))
            std::cout << bestmove_text(board, move) << std::endl;
        else
            std::cout << "bestmove " << uci::moveToUci(move) << std::endl;
    }
}

void uci_loop() {
    std::string input;
    std::cin >> std::ws;

    Board board = Board();

    while (true) {
        if (!std::getline(std::cin, input) && std::cin.eof()) {
            input = "quit";
        }

        if (input == "quit") {
            return;
        } else {
            uci_line(board, input);
        }
    }
}

int main(int argc, char *argv[]) {
    initialize_rng(argc, argv);
    uci_loop();
}
