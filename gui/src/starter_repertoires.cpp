#include "starter_repertoires.hpp"

#include <array>
#include <cstddef>
#include <mutex>
#include <optional>

#include <study/pgn_reader.hpp>
#include <study/repertoire.hpp>
#include <study/repertoire_make.hpp>

#include "i18n.hpp"

namespace fcg::assets {
extern const unsigned char starter_white_beginner[];
extern const std::size_t starter_white_beginner_size;
extern const unsigned char starter_white_club[];
extern const std::size_t starter_white_club_size;
extern const unsigned char starter_white_tournament[];
extern const std::size_t starter_white_tournament_size;
extern const unsigned char starter_black_beginner[];
extern const std::size_t starter_black_beginner_size;
extern const unsigned char starter_black_club[];
extern const std::size_t starter_black_club_size;
extern const unsigned char starter_black_tournament[];
extern const std::size_t starter_black_tournament_size;
}  // namespace fcg::assets

namespace fcg {

namespace {

std::string_view text(const unsigned char* bytes, std::size_t size) {
    return {reinterpret_cast<const char*>(bytes), size};
}

}  // namespace

const std::vector<StarterRepertoire>& starterRepertoires() {
    using namespace assets;
    static const std::vector<StarterRepertoire> all{
        {"white-beginner", chess::Color::WHITE, N_("White · beginner"),
         N_("1.e4; the Italian against 1…e5 (3.Bc4); 2.Nc3 against the Sicilian; the exchange against the French and "
            "the Caro-Kann."),
         text(starter_white_beginner, starter_white_beginner_size)},
        {"white-club", chess::Color::WHITE, N_("White · club"),
         N_("1.e4; the Italian (Giuoco Piano); the Alapin against the Sicilian (2.c3); the advance against the French "
            "and the Caro-Kann."),
         text(starter_white_club, starter_white_club_size)},
        {"white-tournament", chess::Color::WHITE, N_("White · tournament"),
         N_("1.e4; the closed Ruy Lopez; the open Sicilian; the Tarrasch against the French; the advance against the "
            "Caro-Kann."),
         text(starter_white_tournament, starter_white_tournament_size)},
        {"black-beginner", chess::Color::BLACK, N_("Black · beginner"),
         N_("1…e5 against 1.e4, the two knights (2…Nc6, 3…Nf6); the Queen's Gambit Declined against 1.d4."),
         text(starter_black_beginner, starter_black_beginner_size)},
        {"black-club", chess::Color::BLACK, N_("Black · club"),
         N_("The Caro-Kann against 1.e4; the Slav against 1.d4; 1…Nf6 and …d5 against the rest."),
         text(starter_black_club, starter_black_club_size)},
        {"black-tournament", chess::Color::BLACK, N_("Black · tournament"),
         N_("The French against 1.e4 (the Winawer, the Rubinstein against the Tarrasch); the Nimzo-Indian and the "
            "Queen's Indian against 1.d4."),
         text(starter_black_tournament, starter_black_tournament_size)},
    };
    return all;
}

const StarterLines& starterLines(std::size_t index) {
    static std::array<std::optional<StarterLines>, 6> read;
    static std::mutex mutex;
    const std::lock_guard lock(mutex);
    auto& one = read.at(index);
    if (!one) {
        const auto& s = starterRepertoires().at(index);
        one.emplace();
        if (const auto pgn = study::readPgnGame(s.pgn); pgn.tree) one->lines = *pgn.tree;
        const study::Repertoire map(one->lines, s.side);
        one->positions = map.size();
        one->last_move = study::lastMove(map);
    }
    return *one;
}

}  // namespace fcg
