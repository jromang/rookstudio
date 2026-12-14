#include "places.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <numeric>
#include <stdexcept>

#include "query.hpp"  // foldText

namespace fcg::assets {
extern const unsigned char world_countries[];
extern const std::size_t world_countries_size;
}  // namespace fcg::assets

namespace fcg::study {

namespace {

// FIDE's federations: the code, the map's country (Natural Earth's ADM0_A3), the name. Its member federations' codes,
// those of the United Kingdom's nations and dependencies it lists apart (England, Scotland, Wales, Guernsey, Jersey,
// the Isle of Man), the Netherlands Antilles' (dissolved) and FIDE's own; sorted by code.
constexpr Federation FEDERATIONS[] = {
    {"AFG", "AFG", "Afghanistan"},
    {"AHO", "", "Netherlands Antilles"},  // dissolved in 2010: no country of today
    {"ALB", "ALB", "Albania"},
    {"ALG", "DZA", "Algeria"},
    {"AND", "AND", "Andorra"},
    {"ANG", "AGO", "Angola"},
    {"ANT", "ATG", "Antigua and Barbuda"},
    {"ARG", "ARG", "Argentina"},
    {"ARM", "ARM", "Armenia"},
    {"ARU", "ABW", "Aruba"},
    {"AUS", "AUS", "Australia"},
    {"AUT", "AUT", "Austria"},
    {"AZE", "AZE", "Azerbaijan"},
    {"BAH", "BHS", "Bahamas"},
    {"BAN", "BGD", "Bangladesh"},
    {"BAR", "BRB", "Barbados"},
    {"BDI", "BDI", "Burundi"},
    {"BEL", "BEL", "Belgium"},
    {"BEN", "BEN", "Benin"},
    {"BER", "BMU", "Bermuda"},
    {"BHU", "BTN", "Bhutan"},
    {"BIH", "BIH", "Bosnia and Herzegovina"},
    {"BIZ", "BLZ", "Belize"},
    {"BLR", "BLR", "Belarus"},
    {"BOL", "BOL", "Bolivia"},
    {"BOT", "BWA", "Botswana"},
    {"BRA", "BRA", "Brazil"},
    {"BRN", "BHR", "Bahrain"},
    {"BRU", "BRN", "Brunei"},
    {"BUL", "BGR", "Bulgaria"},
    {"BUR", "BFA", "Burkina Faso"},
    {"CAF", "CAF", "Central African Republic"},
    {"CAM", "KHM", "Cambodia"},
    {"CAN", "CAN", "Canada"},
    {"CAY", "CYM", "Cayman Islands"},
    {"CGO", "COG", "Congo"},
    {"CHA", "TCD", "Chad"},
    {"CHI", "CHL", "Chile"},
    {"CHN", "CHN", "China"},
    {"CIV", "CIV", "Côte d'Ivoire"},
    {"CMR", "CMR", "Cameroon"},
    {"COD", "COD", "DR Congo"},
    {"COL", "COL", "Colombia"},
    {"COM", "COM", "Comoros"},
    {"CPV", "CPV", "Cape Verde"},
    {"CRC", "CRI", "Costa Rica"},
    {"CRO", "HRV", "Croatia"},
    {"CUB", "CUB", "Cuba"},
    {"CUW", "CUW", "Curaçao"},
    {"CYP", "CYP", "Cyprus"},
    {"CZE", "CZE", "Czechia"},
    {"DEN", "DNK", "Denmark"},
    {"DJI", "DJI", "Djibouti"},
    {"DMA", "DMA", "Dominica"},
    {"DOM", "DOM", "Dominican Republic"},
    {"ECU", "ECU", "Ecuador"},
    {"EGY", "EGY", "Egypt"},
    {"ENG", "GBR", "England"},
    {"ERI", "ERI", "Eritrea"},
    {"ESA", "SLV", "El Salvador"},
    {"ESP", "ESP", "Spain"},
    {"EST", "EST", "Estonia"},
    {"ETH", "ETH", "Ethiopia"},
    {"FAI", "FRO", "Faroe Islands"},
    {"FID", "", "FIDE"},  // a player without a federation: no country
    {"FIJ", "FJI", "Fiji"},
    {"FIN", "FIN", "Finland"},
    {"FRA", "FRA", "France"},
    {"GAB", "GAB", "Gabon"},
    {"GAM", "GMB", "Gambia"},
    {"GBS", "GNB", "Guinea-Bissau"},
    {"GCI", "GGY", "Guernsey"},
    {"GEO", "GEO", "Georgia"},
    {"GEQ", "GNQ", "Equatorial Guinea"},
    {"GER", "DEU", "Germany"},
    {"GHA", "GHA", "Ghana"},
    {"GRE", "GRC", "Greece"},
    {"GRN", "GRD", "Grenada"},
    {"GUA", "GTM", "Guatemala"},
    {"GUI", "GIN", "Guinea"},
    {"GUM", "GUM", "Guam"},
    {"GUY", "GUY", "Guyana"},
    {"HAI", "HTI", "Haiti"},
    {"HKG", "HKG", "Hong Kong"},
    {"HON", "HND", "Honduras"},
    {"HUN", "HUN", "Hungary"},
    {"INA", "IDN", "Indonesia"},
    {"IND", "IND", "India"},
    {"IOM", "IMN", "Isle of Man"},
    {"IRI", "IRN", "Iran"},
    {"IRL", "IRL", "Ireland"},
    {"IRQ", "IRQ", "Iraq"},
    {"ISL", "ISL", "Iceland"},
    {"ISR", "ISR", "Israel"},
    {"ISV", "VIR", "US Virgin Islands"},
    {"ITA", "ITA", "Italy"},
    {"IVB", "VGB", "British Virgin Islands"},
    {"JAM", "JAM", "Jamaica"},
    {"JCI", "JEY", "Jersey"},
    {"JOR", "JOR", "Jordan"},
    {"JPN", "JPN", "Japan"},
    {"KAZ", "KAZ", "Kazakhstan"},
    {"KEN", "KEN", "Kenya"},
    {"KGZ", "KGZ", "Kyrgyzstan"},
    {"KOR", "KOR", "South Korea"},
    {"KOS", "KOS", "Kosovo"},
    {"KSA", "SAU", "Saudi Arabia"},
    {"KUW", "KWT", "Kuwait"},
    {"LAO", "LAO", "Laos"},
    {"LAT", "LVA", "Latvia"},
    {"LBA", "LBY", "Libya"},
    {"LBN", "LBN", "Lebanon"},
    {"LBR", "LBR", "Liberia"},
    {"LCA", "LCA", "Saint Lucia"},
    {"LES", "LSO", "Lesotho"},
    {"LIE", "LIE", "Liechtenstein"},
    {"LTU", "LTU", "Lithuania"},
    {"LUX", "LUX", "Luxembourg"},
    {"MAC", "MAC", "Macau"},
    {"MAD", "MDG", "Madagascar"},
    {"MAR", "MAR", "Morocco"},
    {"MAS", "MYS", "Malaysia"},
    {"MAW", "MWI", "Malawi"},
    {"MDA", "MDA", "Moldova"},
    {"MDV", "MDV", "Maldives"},
    {"MEX", "MEX", "Mexico"},
    {"MGL", "MNG", "Mongolia"},
    {"MKD", "MKD", "North Macedonia"},
    {"MLI", "MLI", "Mali"},
    {"MLT", "MLT", "Malta"},
    {"MNC", "MCO", "Monaco"},
    {"MNE", "MNE", "Montenegro"},
    {"MOZ", "MOZ", "Mozambique"},
    {"MRI", "MUS", "Mauritius"},
    {"MTN", "MRT", "Mauritania"},
    {"MYA", "MMR", "Myanmar"},
    {"NAM", "NAM", "Namibia"},
    {"NCA", "NIC", "Nicaragua"},
    {"NED", "NLD", "Netherlands"},
    {"NEP", "NPL", "Nepal"},
    {"NGR", "NGA", "Nigeria"},
    {"NIG", "NER", "Niger"},
    {"NOR", "NOR", "Norway"},
    {"NRU", "NRU", "Nauru"},
    {"NZL", "NZL", "New Zealand"},
    {"OMA", "OMN", "Oman"},
    {"PAK", "PAK", "Pakistan"},
    {"PAN", "PAN", "Panama"},
    {"PAR", "PRY", "Paraguay"},
    {"PER", "PER", "Peru"},
    {"PHI", "PHL", "Philippines"},
    {"PLE", "PSX", "Palestine"},
    {"PLW", "PLW", "Palau"},
    {"PNG", "PNG", "Papua New Guinea"},
    {"POL", "POL", "Poland"},
    {"POR", "PRT", "Portugal"},
    {"PRK", "PRK", "North Korea"},
    {"PUR", "PRI", "Puerto Rico"},
    {"QAT", "QAT", "Qatar"},
    {"ROU", "ROU", "Romania"},
    {"RSA", "ZAF", "South Africa"},
    {"RUS", "RUS", "Russia"},
    {"RWA", "RWA", "Rwanda"},
    {"SCO", "GBR", "Scotland"},
    {"SEN", "SEN", "Senegal"},
    {"SEY", "SYC", "Seychelles"},
    {"SGP", "SGP", "Singapore"},
    {"SKN", "KNA", "Saint Kitts and Nevis"},
    {"SLE", "SLE", "Sierra Leone"},
    {"SLO", "SVN", "Slovenia"},
    {"SMR", "SMR", "San Marino"},
    {"SOL", "SLB", "Solomon Islands"},
    {"SOM", "SOM", "Somalia"},
    {"SRB", "SRB", "Serbia"},
    {"SRI", "LKA", "Sri Lanka"},
    {"SSD", "SDS", "South Sudan"},
    {"STP", "STP", "São Tomé and Príncipe"},
    {"SUD", "SDN", "Sudan"},
    {"SUI", "CHE", "Switzerland"},
    {"SUR", "SUR", "Suriname"},
    {"SVK", "SVK", "Slovakia"},
    {"SWE", "SWE", "Sweden"},
    {"SWZ", "SWZ", "Eswatini"},
    {"SYR", "SYR", "Syria"},
    {"TAN", "TZA", "Tanzania"},
    {"TGA", "TON", "Tonga"},
    {"THA", "THA", "Thailand"},
    {"TJK", "TJK", "Tajikistan"},
    {"TKM", "TKM", "Turkmenistan"},
    {"TLS", "TLS", "Timor-Leste"},
    {"TOG", "TGO", "Togo"},
    {"TPE", "TWN", "Chinese Taipei"},
    {"TTO", "TTO", "Trinidad and Tobago"},
    {"TUN", "TUN", "Tunisia"},
    {"TUR", "TUR", "Türkiye"},
    {"UAE", "ARE", "United Arab Emirates"},
    {"UGA", "UGA", "Uganda"},
    {"UKR", "UKR", "Ukraine"},
    {"URU", "URY", "Uruguay"},
    {"USA", "USA", "United States"},
    {"UZB", "UZB", "Uzbekistan"},
    {"VEN", "VEN", "Venezuela"},
    {"VIE", "VNM", "Vietnam"},
    {"VIN", "VCT", "Saint Vincent and the Grenadines"},
    {"WLS", "GBR", "Wales"},
    {"YEM", "YEM", "Yemen"},
    {"ZAM", "ZMB", "Zambia"},
    {"ZIM", "ZWE", "Zimbabwe"},
};

// The codes a site may end with that are no federation's of today: West and East Germany are Germany; the others
// (the USSR, Czechoslovakia, Yugoslavia, Serbia and Montenegro) were several countries of today, so give none.
constexpr std::pair<std::string_view, std::string_view> FORMER[] = {
    {"FRG", "DEU"}, {"GDR", "DEU"}, {"URS", ""}, {"TCH", ""}, {"YUG", ""}, {"SCG", ""}, {"INT", ""},
};

// The countries too small for the map at 1:110m: a point each, at their capital (longitude, latitude).
struct SmallCountry {
    std::string_view code;
    float longitude, latitude;
};
constexpr SmallCountry SMALL[] = {
    {"AND", 1.52f, 42.51f},   {"ATG", -61.80f, 17.07f}, {"ABW", -69.97f, 12.52f},   {"BRB", -59.55f, 13.17f},
    {"BMU", -64.75f, 32.31f}, {"BHR", 50.56f, 26.07f},  {"VGB", -64.62f, 18.42f},   {"CYM", -81.25f, 19.31f},
    {"CPV", -23.51f, 14.93f}, {"COM", 43.33f, -11.70f}, {"CUW", -68.99f, 12.17f},   {"DMA", -61.37f, 15.41f},
    {"FRO", -6.91f, 61.89f},  {"GRD", -61.68f, 12.12f}, {"GUM", 144.79f, 13.44f},   {"GGY", -2.58f, 49.45f},
    {"HKG", 114.17f, 22.32f}, {"IMN", -4.55f, 54.24f},  {"JEY", -2.13f, 49.21f},    {"LIE", 9.55f, 47.14f},
    {"MAC", 113.55f, 22.19f}, {"MDV", 73.51f, 4.18f},   {"MLT", 14.51f, 35.90f},    {"MUS", 57.55f, -20.35f},
    {"MCO", 7.42f, 43.74f},   {"NRU", 166.93f, -0.52f}, {"PLW", 134.58f, 7.51f},    {"KNA", -62.72f, 17.30f},
    {"LCA", -60.98f, 13.91f}, {"VCT", -61.20f, 13.25f}, {"SMR", 12.46f, 43.94f},    {"STP", 6.61f, 0.19f},
    {"SYC", 55.45f, -4.62f},  {"SGP", 103.82f, 1.35f},  {"TON", -175.20f, -21.18f}, {"VIR", -64.93f, 18.34f},
};

// Countries' names as sites write them besides the federations' names (folded: lower case, no accents).
constexpr std::pair<std::string_view, std::string_view> ALIASES[] = {
    {"usa", "USA"},
    {"u.s.a.", "USA"},
    {"u.s.a", "USA"},
    {"united states of america", "USA"},
    {"england", "GBR"},
    {"scotland", "GBR"},
    {"wales", "GBR"},
    {"northern ireland", "GBR"},
    {"great britain", "GBR"},
    {"united kingdom", "GBR"},
    {"uk", "GBR"},
    {"holland", "NLD"},
    {"the netherlands", "NLD"},
    {"nederland", "NLD"},
    {"russian federation", "RUS"},
    {"czech republic", "CZE"},
    {"turkey", "TUR"},
    {"turkiye", "TUR"},
    {"korea", "KOR"},
    {"republic of korea", "KOR"},
    {"ivory coast", "CIV"},
    {"cote d'ivoire", "CIV"},
    {"bosnia", "BIH"},
    {"macedonia", "MKD"},
    {"uae", "ARE"},
    {"viet nam", "VNM"},
    {"swaziland", "SWZ"},
    {"burma", "MMR"},
    {"taiwan", "TWN"},
    {"macao", "MAC"},
    {"democratic republic of the congo", "COD"},
    {"the gambia", "GMB"},
    {"the bahamas", "BHS"},
    {"deutschland", "DEU"},
    {"allemagne", "DEU"},
    {"espana", "ESP"},
    {"espagne", "ESP"},
    {"italia", "ITA"},
    {"italie", "ITA"},
    {"schweiz", "CHE"},
    {"suisse", "CHE"},
    {"svizzera", "CHE"},
    {"osterreich", "AUT"},
    {"autriche", "AUT"},
    {"belgique", "BEL"},
    {"belgie", "BEL"},
    {"belgien", "BEL"},
    {"polska", "POL"},
    {"pologne", "POL"},
    {"danmark", "DNK"},
    {"norge", "NOR"},
    {"sverige", "SWE"},
    {"suomi", "FIN"},
    {"magyarorszag", "HUN"},
    {"hrvatska", "HRV"},
    {"slovensko", "SVK"},
    {"slovenija", "SVN"},
    {"srbija", "SRB"},
    {"cesko", "CZE"},
    {"eire", "IRL"},
    {"brasil", "BRA"},
    {"mexico", "MEX"},
    {"angleterre", "GBR"},
    {"ecosse", "GBR"},
    {"pays-bas", "NLD"},
    {"grece", "GRC"},
    {"hellas", "GRC"},
    {"russie", "RUS"},
    {"chine", "CHN"},
    {"inde", "IND"},
    {"etats-unis", "USA"},
};

std::string_view trimmed(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == ',' || s.front() == '(' ||
                          s.front() == '-' || s.front() == '/'))
        s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == ',' || s.back() == ')' ||
                          s.back() == '.' || s.back() == '-' || s.back() == '/' || s.back() == '\r'))
        s.remove_suffix(1);
    return s;
}

bool upperCode(std::string_view s) {
    return s.size() == 3 && std::all_of(s.begin(), s.end(), [](char c) { return c >= 'A' && c <= 'Z'; });
}

// The countries named in English (the federations' names, the map's) and as their sites write them, folded.
const std::unordered_map<std::string, std::string>& namesByText() {
    static const auto table = [] {
        std::unordered_map<std::string, std::string> out;
        for (const auto& [text, code] : ALIASES) out.emplace(std::string(text), std::string(code));
        for (const auto& f : FEDERATIONS)
            if (!f.country.empty()) out.emplace(foldText(f.name), std::string(f.country));
        for (const auto& c : worldMap().countries()) out.emplace(foldText(c.name), c.code);
        return out;
    }();
    return table;
}

// The code of a country of the map that a site may end with (its ISO code), when it is no federation's.
std::string mapCode(std::string_view code) {
    if (fideFederation(code)) return {};
    const auto& map = worldMap();
    if (const auto i = map.find(code)) return map.countries()[*i].code;
    return {};
}

std::string codeCountry(std::string_view code) {
    if (const auto* f = fideFederation(code)) return std::string(f->country);
    for (const auto& [former, country] : FORMER)
        if (former == code) return std::string(country);
    return mapCode(code);
}

bool knownCode(std::string_view code) {
    if (fideFederation(code)) return true;
    for (const auto& [former, country] : FORMER)
        if (former == code) return true;
    return !mapCode(code).empty();
}

std::string nameCountry(std::string_view text) {
    const auto& names = namesByText();
    const auto it     = names.find(foldText(trimmed(text)));
    return it == names.end() ? std::string() : it->second;
}

float cross(const std::array<float, 2>& a, const std::array<float, 2>& b, const std::array<float, 2>& c) {
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
}

bool strictlyInside(const std::array<float, 2>& p, const std::array<float, 2>& a, const std::array<float, 2>& b,
                    const std::array<float, 2>& c) {
    return cross(a, b, p) > 0 && cross(b, c, p) > 0 && cross(c, a, p) > 0;
}

bool ringHolds(const std::vector<std::array<float, 2>>& ring, float x, float y) {
    bool in = false;
    for (std::size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
        const auto& a = ring[i];
        const auto& b = ring[j];
        if ((a[1] > y) != (b[1] > y) && x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0]) in = !in;
    }
    return in;
}

}  // namespace

std::span<const Federation> fideFederations() { return FEDERATIONS; }

const Federation* fideFederation(std::string_view code) {
    const auto it = std::lower_bound(std::begin(FEDERATIONS), std::end(FEDERATIONS), code,
                                     [](const Federation& f, std::string_view c) { return f.fide < c; });
    return it != std::end(FEDERATIONS) && it->fide == code ? &*it : nullptr;
}

std::string countryName(std::string_view code) {
    if (code.empty()) return {};
    // The name of the one federation of that country; the map's when several share it (England, Scotland and Wales:
    // the United Kingdom).
    int federations        = 0;
    const Federation* only = nullptr;
    for (const auto& f : FEDERATIONS)
        if (f.country == code) {
            ++federations;
            only = &f;
        }
    if (federations == 1) return std::string(only->name);
    if (const auto i = worldMap().find(code)) return worldMap().countries()[*i].name;
    return std::string(code);
}

std::string siteCountry(std::string_view site) {
    site = trimmed(site);
    if (site.empty() || site == "?" || site.find("://") != std::string_view::npos) return {};
    const auto folded = foldText(site);
    if (folded.find("lichess.org") != std::string::npos || folded.find("chess.com") != std::string::npos ||
        folded.find("playchess") != std::string::npos || folded == "internet" || folded == "online")
        return {};
    // A code at its end: "Cappelle-la-Grande FRA", "London (ENG)", "Saint Louis, MO USA".
    const auto last_break = site.find_last_of(" ,(/");
    const auto last       = trimmed(last_break == std::string_view::npos ? site : site.substr(last_break + 1));
    if (upperCode(last) && knownCode(last)) return codeCountry(last);
    // A country's name: the whole site, or its part after the last comma or in its last brackets.
    if (auto country = nameCountry(site); !country.empty()) return country;
    if (const auto comma = site.rfind(','); comma != std::string_view::npos)
        if (auto country = nameCountry(site.substr(comma + 1)); !country.empty()) return country;
    if (const auto bracket = site.rfind('('); bracket != std::string_view::npos)
        if (auto country = nameCountry(site.substr(bracket + 1)); !country.empty()) return country;
    // Its last word, or last two ("Wijk aan Zee Netherlands", "Saint Louis United States" are rarer).
    if (last_break != std::string_view::npos) {
        if (auto country = nameCountry(last); !country.empty() && last.size() > 3) return country;
        const auto before = site.substr(0, last_break);
        const auto second = before.find_last_of(" ,(/");
        if (second != std::string_view::npos)
            if (auto country = nameCountry(site.substr(second + 1)); !country.empty()) return country;
    }
    return {};
}

std::array<float, 2> naturalEarth(float longitude, float latitude) {
    constexpr double DEGREE = 3.14159265358979323846 / 180;
    const double lambda = longitude * DEGREE, phi = latitude * DEGREE;
    const double phi2 = phi * phi, phi4 = phi2 * phi2;
    const double x =
        lambda * (0.8707 - 0.131979 * phi2 + phi4 * (-0.013791 + phi4 * (0.003971 * phi2 - 0.001529 * phi4)));
    const double y = phi * (1.007226 + phi2 * (0.015085 + phi4 * (-0.044475 + 0.028874 * phi2 - 0.005916 * phi4)));
    return {static_cast<float>(x), static_cast<float>(y)};
}

std::vector<uint32_t> triangulate(const std::vector<std::array<float, 2>>& polygon) {
    const auto n = polygon.size();
    if (n < 3) return {};
    double area = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const auto& a = polygon[i];
        const auto& b = polygon[(i + 1) % n];
        area += static_cast<double>(a[0]) * b[1] - static_cast<double>(b[0]) * a[1];
    }
    std::vector<uint32_t> v(n);
    std::iota(v.begin(), v.end(), 0u);
    if (area < 0) std::reverse(v.begin(), v.end());  // counter-clockwise
    std::vector<uint32_t> out;
    out.reserve((n - 2) * 3);
    std::size_t i = 0, tried = 0;
    while (v.size() > 3) {
        const auto m = v.size();
        if (i >= m) i = 0;
        const auto a = v[(i + m - 1) % m], b = v[i], c = v[(i + 1) % m];
        const auto turn = cross(polygon[a], polygon[b], polygon[c]);
        bool ear        = turn > 0;
        if (ear) {
            for (const auto p : v) {
                if (p == a || p == b || p == c || polygon[p] == polygon[a] || polygon[p] == polygon[b] ||
                    polygon[p] == polygon[c])
                    continue;
                if (strictlyInside(polygon[p], polygon[a], polygon[b], polygon[c])) {
                    ear = false;
                    break;
                }
            }
        }
        // A point on a line with its neighbours (or folded back on itself) is no ear but goes, without a triangle;
        // after a whole turn without an ear (rounding, a ring that touches itself), the vertex goes anyway.
        if (ear || turn == 0 || tried > m) {
            if (ear || tried > m) {
                out.push_back(a);
                out.push_back(b);
                out.push_back(c);
            }
            v.erase(v.begin() + static_cast<std::ptrdiff_t>(i));
            tried = 0;
            if (i > 0) --i;
        } else {
            ++i;
            ++tried;
        }
    }
    out.push_back(v[0]);
    out.push_back(v[1]);
    out.push_back(v[2]);
    return out;
}

WorldMap WorldMap::parse(std::string_view text) {
    WorldMap map;
    std::size_t at = 0;
    while (at < text.size()) {
        auto end = text.find('\n', at);
        if (end == std::string_view::npos) end = text.size();
        auto line = text.substr(at, end - at);
        at        = end + 1;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.empty() || line.front() == '#') continue;
        if (line.front() != ' ') {
            const auto space = line.find(' ');
            if (space != 3) throw std::runtime_error("the map's country line is not a code and a name");
            Country c;
            c.code = std::string(line.substr(0, 3));
            c.name = std::string(line.substr(4));
            c.box  = {1e9f, 1e9f, -1e9f, -1e9f};
            map.countries_.push_back(std::move(c));
            continue;
        }
        if (map.countries_.empty()) throw std::runtime_error("the map's ring belongs to no country");
        auto& c = map.countries_.back();
        std::vector<std::array<float, 2>> ring;
        const char* p            = line.data();
        const char* const end_of = line.data() + line.size();
        while (p < end_of) {
            while (p < end_of && *p == ' ') ++p;
            if (p >= end_of) break;
            int lon = 0, lat = 0;
            auto r = std::from_chars(p, end_of, lon);
            if (r.ec != std::errc() || r.ptr >= end_of || *r.ptr != ',')
                throw std::runtime_error("the map's point does not read");
            r = std::from_chars(r.ptr + 1, end_of, lat);
            if (r.ec != std::errc()) throw std::runtime_error("the map's point does not read");
            p            = r.ptr;
            const auto q = naturalEarth(static_cast<float>(lon) / 100.0f, static_cast<float>(lat) / 100.0f);
            ring.push_back(q);
            c.box = {std::min(c.box[0], q[0]), std::min(c.box[1], q[1]), std::max(c.box[2], q[0]),
                     std::max(c.box[3], q[1])};
        }
        if (ring.size() < 3) continue;
        map.points_ += ring.size();
        c.triangles.push_back(triangulate(ring));
        c.rings.push_back(std::move(ring));
    }
    if (map.countries_.empty()) throw std::runtime_error("the map has no country");
    std::erase_if(map.countries_, [](const Country& c) { return c.rings.empty(); });
    // The small countries, as points, when the map has no rings of theirs.
    for (const auto& s : SMALL) {
        if (std::any_of(map.countries_.begin(), map.countries_.end(),
                        [&](const Country& c) { return c.code == s.code; }))
            continue;
        Country c;
        c.code  = std::string(s.code);
        c.point = true;
        for (const auto& f : FEDERATIONS)
            if (f.country == s.code) c.name = std::string(f.name);
        if (c.name.empty()) c.name = c.code;
        const auto q = naturalEarth(s.longitude, s.latitude);
        c.box        = {q[0], q[1], q[0], q[1]};
        map.countries_.push_back(std::move(c));
    }
    for (std::size_t i = 0; i < map.countries_.size(); ++i) map.by_code_.emplace(map.countries_[i].code, i);
    return map;
}

std::optional<std::size_t> WorldMap::find(std::string_view code) const {
    const auto it = by_code_.find(std::string(code));
    return it == by_code_.end() ? std::nullopt : std::optional<std::size_t>(it->second);
}

std::optional<std::size_t> WorldMap::at(float x, float y, float radius) const {
    // The points first: a small country inside a large one's ring at this scale (Monaco in France's).
    std::optional<std::size_t> nearest;
    float best = radius * radius;
    for (std::size_t i = 0; i < countries_.size(); ++i) {
        const auto& c = countries_[i];
        if (!c.point) continue;
        const float dx = c.box[0] - x, dy = c.box[1] - y, d = dx * dx + dy * dy;
        if (d <= best) {
            best    = d;
            nearest = i;
        }
    }
    if (nearest) return nearest;
    // The smallest country first: an enclave before the country around it.
    for (std::size_t k = countries_.size(); k-- > 0;) {
        const auto& c = countries_[k];
        if (c.point || x < c.box[0] || x > c.box[2] || y < c.box[1] || y > c.box[3]) continue;
        for (const auto& ring : c.rings)
            if (ringHolds(ring, x, y)) return k;
    }
    return std::nullopt;
}

std::optional<std::size_t> WorldMap::atPlace(float longitude, float latitude) const {
    const auto q = naturalEarth(longitude, latitude);
    return at(q[0], q[1], 0.01f);
}

std::string_view worldMapText() {
    return {reinterpret_cast<const char*>(assets::world_countries), assets::world_countries_size};
}

const WorldMap& worldMap() {
    static const WorldMap map = WorldMap::parse(worldMapText());
    return map;
}

const std::string& PlaceReader::country(GameId id) {
    static const std::string none;
    if (id >= snapshot_->games()) return none;
    const auto ids = snapshot_->rowIds(id);
    auto site      = sites_.find(ids.site);
    if (site == sites_.end()) site = sites_.emplace(ids.site, siteCountry(snapshot_->name(ids.site))).first;
    if (!site->second.empty()) return site->second;
    // Its event's country (the EventCountry tag), read from the first of its games whose site says none.
    auto event = events_.find(ids.event);
    if (event == events_.end()) {
        const auto tag    = snapshot_->tag(id, "EventCountry");
        std::string found = upperCode(trimmed(tag)) ? codeCountry(trimmed(tag)) : std::string();
        if (found.empty() && !tag.empty()) found = nameCountry(tag);
        event = events_.emplace(ids.event, std::move(found)).first;
    }
    return event->second;
}

std::vector<GameId> Places::gamesOf(std::size_t country) const {
    std::vector<GameId> out;
    for (std::size_t id = 0; id < of.size(); ++id)
        if (of[id] == country) out.push_back(id);
    return out;
}

Places placesOf(const Snapshot& snapshot, JobProgress& progress, const std::atomic<bool>& cancel) {
    Places out;
    const auto n   = snapshot.games();
    progress.total = n;
    progress.done  = 0;
    out.of.assign(n, NO_PLACE);
    PlaceReader reader(snapshot);
    std::unordered_map<std::string, std::size_t> index;
    std::vector<uint64_t> games;
    std::vector<std::string> codes;
    for (GameId id = 0; id < n; ++id) {
        if ((id & 4095) == 0) {
            if (cancel.load(std::memory_order_relaxed)) {
                out.cancelled = true;
                return out;
            }
            progress.done = id;
        }
        if (snapshot.deleted(id)) continue;
        ++out.total;
        const auto& code = reader.country(id);
        if (code.empty()) {
            ++out.without;
            continue;
        }
        auto it = index.find(code);
        if (it == index.end()) {
            if (codes.size() >= NO_PLACE) {  // more countries than a byte holds: never with the map's
                ++out.without;
                continue;
            }
            it = index.emplace(code, codes.size()).first;
            codes.push_back(code);
            games.push_back(0);
        }
        ++games[it->second];
        out.of[id] = static_cast<uint8_t>(it->second);
    }
    // The most games first; the games' indexes follow.
    std::vector<std::size_t> order(codes.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return games[a] > games[b]; });
    std::vector<uint8_t> moved(codes.size());
    for (std::size_t k = 0; k < order.size(); ++k) {
        moved[order[k]] = static_cast<uint8_t>(k);
        out.countries.push_back(codes[order[k]]);
        out.games.push_back(games[order[k]]);
    }
    for (auto& c : out.of)
        if (c != NO_PLACE) c = moved[c];
    progress.done = n;
    return out;
}

}  // namespace fcg::study
