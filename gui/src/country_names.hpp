#pragma once

// The names of countries and FIDE's federations in the interface's language (#225). The study layer names them in
// English (study/places.hpp): its table is data, also what Site tags are read against. Each of its names is marked
// for translation in country_names.cpp, and a test keeps the two lists together.

#include <span>
#include <string>
#include <string_view>

namespace fcg {

// A country of the map by its code ("DEU"): its name translated ("Allemagne"); the code itself when it has none.
[[nodiscard]] std::string countryLabel(std::string_view code);
// A FIDE federation by its code ("GER"): its name translated; the code itself when FIDE lists none of that code.
[[nodiscard]] std::string federationLabel(std::string_view fide_code);
// Every English name marked for translation: for the tests.
[[nodiscard]] std::span<const char* const> countryNames();

}  // namespace fcg
