#pragma once

// The texts of the Board page: what a pasted text holds (a FEN, a PGN, a bare list of moves), a game read from a PGN,
// what is wrong with a position, and a game written back as PGN.

#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include <study/game_clean.hpp>
#include <study/variant.hpp>

#include "i18n.hpp"
#include "pgn_store.hpp"

namespace fcg {

// What a text holds, as the Board page reads it.
struct BoardText {
    enum class Kind { Nothing, Position, Games };
    Kind kind = Kind::Nothing;
    std::string fen;  // Position: the position, as the board writes it
    bool chess960 = false;
    // A position that can only be a variant's (#215, variantOfFen()): crazyhouse's with its reserve, three-check's with
    // its checks, read by its rules.
    study::Variant variant = study::Variant::Standard;
    std::string pgn;    // Games: one or more games, as PGN (a bare list of moves made one)
    std::string error;  // Nothing: why
};

// A FEN (or the four fields of an EPD line), a PGN of one or more games, a list of moves in SAN with or without
// numbers ("1. e4 e5 2. Nf3"), or in UCI ("e2e4 e7e5"), from the initial position. With `variants`, a FEN that can
// only be a variant's (#215) is that variant's position.
[[nodiscard]] BoardText readBoardText(std::string_view text, bool variants = false);

// What is wrong with a position for a game to be played from it: a FEN the board cannot read, not one king of each
// colour, a pawn on the first or last rank, the side not to move in check; empty when nothing is.
[[nodiscard]] std::string positionProblem(const std::string& fen, bool chess960);

// A move's SAN in French piece letters (R D T F C), as the assistant's French sentences write them: "Rxe8" is then
// "Txe8", "Kd3" "Rd3", "e8=Q+" "e8=D+". Files, castling and signs stay as they are.
[[nodiscard]] std::string frenchSan(std::string san);

// Whether a position needs Chess960 castling: castling rights in file letters (Shredder-FEN), or rights whose king
// or rook is not on its usual square.
[[nodiscard]] bool needsChess960(const std::string& fen);

// One game of a PGN (the first, when it holds more): its moves up to the first that cannot be read. nullopt, with the
// reason in `error`, when it has no start position to play from.
[[nodiscard]] std::optional<ReplayGame> readPgnGame(const std::string& pgn, std::string& error);

// Whether a game is played from Chess960 positions (its Variant tag).
[[nodiscard]] bool gameIsChess960(const ReplayGame& game);

// The game as PGN: its tags (the Seven Tag Roster first, SetUp and FEN when it starts from another position), its
// moves in SAN, each with the engine's score, depth and time as a comment in fastchess' style when it has them.
[[nodiscard]] std::string gamePgn(const ReplayGame& game, bool chess960);
// A SAN as the interface writes it: in the piece letters of its language (piece_letters.hpp, #66: "Cf3" and "e8=D" in
// French, "Sf3" in German, "Кf3" in Russian); a line of them, its numbers kept.
[[nodiscard]] std::string localSan(std::string san);
// The language whose piece letters the notation is written in (#192): the one chosen in the settings, else the
// interface's.
[[nodiscard]] i18n::Language notationLanguage();
[[nodiscard]] std::string localLine(const std::string& line);
// The same with its variations, each in brackets after the move it replaces.
[[nodiscard]] std::string gamePgn(const GameTree& tree, bool chess960);
// A game's PGN with the parts `parts` taken out (a bit each, by CleanPart: #184), over the whole game, its long
// variations cut after `cut_plies` (#183); the PGN as it was when it does not read, or when there was nothing to take
// out (`taken` false then).
[[nodiscard]] std::string cleanedPgn(const std::string& pgn, unsigned parts, bool chess960, bool* taken = nullptr,
                                     int cut_plies = CUT_PLIES);
// The same, `annotate` adding what it returns after each move of the game (its ply: the position after it).
[[nodiscard]] std::string gamePgn(const GameTree& tree, bool chess960, const std::function<std::string(int)>& annotate);
// A game of any rules (#215): Chess960's or a variant's Variant tag, its moves by its rules (study::PgnWriteOptions).
[[nodiscard]] std::string gamePgn(const GameTree& tree, study::Variant variant,
                                  const std::function<std::string(int)>& annotate = nullptr);
// The variations of a PGN game whose main line is `main` (as readPgnGame() read it): those it can play, each from
// the position it starts in. Comments, numbers, annotations and results are skipped.
[[nodiscard]] std::vector<Variation> readVariations(const std::string& pgn, const ReplayGame& main, bool chess960);

// What a game found by "Games like this one" (#169, view_alike.cpp) shares with the Board's, by the likeness `kind`
// (0 the endgame, 1 the attack, 2 the players in this opening, 3 the structure after the opening, 4 the evaluation
// curve), found at `ply`; for the players' likeness, `player` the Board's player it has (none: the opening alone).
[[nodiscard]] std::string alikeSharedText(int kind, uint32_t ply, std::string_view player = {});

// A direct mate's key as the problem panel writes it (#203, view_problems.cpp), numbered with its "!" ("1.Ra6!"); a
// try with the defences that refute it, one or two ("1.Ra2? 1…a6! (and 1…a5!)"). The symbols follow the moves, as the
// notation writes them.
[[nodiscard]] std::string problemKeyText(const chess::Board& board, chess::Move key);
[[nodiscard]] std::string problemTryText(const chess::Board& board, chess::Move move,
                                         const std::vector<chess::Move>& refutations);

}  // namespace fcg
