#include "voice.hpp"

#include <algorithm>

#include <fmt/include/fmt/format.h>

namespace fcg::voice {

namespace {

template <typename T>
T value(const nlohmann::json& j, const char* key, T fallback) {
    const auto it = j.find(key);
    if (it == j.end()) return fallback;
    try {
        return it->get<T>();
    } catch (const nlohmann::json::exception&) {
        return fallback;
    }
}

char fileLetter(chess::Square sq) { return static_cast<char>('a' + static_cast<int>(sq.file())); }
char rankDigit(chess::Square sq) { return static_cast<char>('1' + static_cast<int>(sq.rank())); }

std::string squareId(chess::Square sq) { return fmt::format("sq.{}{}", fileLetter(sq), rankDigit(sq)); }

char pieceLetter(chess::PieceType type) { return "PNBRQK?"[std::min(static_cast<int>(type), 6)]; }

// A clip with two forms, said inside a sentence or at its end: a square, castling, en passant, a promotion.
bool twoForms(std::string_view stem) {
    return stem.starts_with("sq.") || stem.starts_with("castle_") || stem == "en_passant" || stem.starts_with("promo.");
}

}  // namespace

bool saysMove(bool both, std::optional<chess::Color> user, chess::Color mover) {
    return !user || both || mover != *user;
}

std::vector<std::string> moveClips(const chess::Board& before, chess::Move move) {
    std::vector<std::string> stems;
    const auto type = move.typeOf();
    if (type == chess::Move::CASTLING) {
        // The king takes its own rook in chess.hpp, in Chess960 as in chess: the rook's side says which.
        stems.push_back(move.to().file() > move.from().file() ? "castle_short" : "castle_long");
    } else {
        const auto piece   = before.at<chess::PieceType>(move.from());
        const bool capture = before.isCapture(move);
        if (piece == chess::PieceType::PAWN) {
            if (capture) {
                stems.push_back(fmt::format("file.{}", fileLetter(move.from())));
                stems.push_back("takes");
            }
            stems.push_back(squareId(move.to()));
            if (type == chess::Move::ENPASSANT) stems.push_back("en_passant");
            if (type == chess::Move::PROMOTION)
                stems.push_back(fmt::format("promo.{}", pieceLetter(move.promotionType())));
        } else {
            stems.push_back(fmt::format("piece.{}", pieceLetter(piece)));
            // The SAN's disambiguation: the file when it tells the pieces apart, else the rank, else both.
            if (piece != chess::PieceType::KING) {
                chess::Movelist moves;
                chess::movegen::legalmoves(moves, before);
                bool other = false, same_file = false, same_rank = false;
                for (const auto& m : moves) {
                    if (m == move || m.to() != move.to() || m.typeOf() == chess::Move::CASTLING ||
                        before.at<chess::PieceType>(m.from()) != piece)
                        continue;
                    other = true;
                    same_file |= m.from().file() == move.from().file();
                    same_rank |= m.from().rank() == move.from().rank();
                }
                if (other && (!same_file || same_rank))
                    stems.push_back(fmt::format("file.{}", fileLetter(move.from())));
                if (other && same_file) stems.push_back(fmt::format("rank.{}", rankDigit(move.from())));
            }
            if (capture) stems.push_back("takes");
            stems.push_back(squareId(move.to()));
        }
    }
    // Check or mate.
    auto after = before;
    after.makeMove(move);
    if (after.inCheck()) {
        chess::Movelist replies;
        chess::movegen::legalmoves(replies, after);
        stems.push_back(replies.empty() ? "mate" : "check");
    }
    // The last clip ends the sentence; every other clip with two forms is said inside it.
    std::vector<std::string> ids;
    ids.reserve(stems.size());
    for (std::size_t i = 0; i < stems.size(); ++i) {
        if (!twoForms(stems[i]))
            ids.push_back(stems[i]);
        else
            ids.push_back(stems[i] + (i + 1 == stems.size() ? ".end" : ".mid"));
    }
    return ids;
}

std::vector<std::string> endClips(std::string_view result, Reason reason) {
    const bool white = result == "1-0", black = result == "0-1", draw = result == "1/2-1/2";
    if (draw) {
        switch (reason) {
            case Reason::Stalemate:
                return {"stalemate"};
            case Reason::Repetition:
                return {"repetition"};
            case Reason::FiftyMoves:
                return {"fifty"};
            case Reason::Material:
                return {"material"};
            case Reason::Agreement:
                return {"agreed"};
            default:
                return {"draw"};
        }
    }
    if (!white && !black) return {};
    const std::string wins = white ? "white_wins" : "black_wins";
    if (reason == Reason::Resignation) return {white ? "black_resigns" : "white_resigns", wins};
    if (reason == Reason::Time) return {white ? "black_time" : "white_time", wins};
    return {wins};
}

Reason positionReason(const chess::Board& board) {
    const auto [why, outcome] = board.isGameOver();
    if (outcome == chess::GameResult::NONE) return Reason::Other;
    switch (why) {
        case chess::GameResultReason::CHECKMATE:
            return Reason::Checkmate;
        case chess::GameResultReason::STALEMATE:
            return Reason::Stalemate;
        case chess::GameResultReason::INSUFFICIENT_MATERIAL:
            return Reason::Material;
        case chess::GameResultReason::FIFTY_MOVE_RULE:
            return Reason::FiftyMoves;
        case chess::GameResultReason::THREEFOLD_REPETITION:
            return Reason::Repetition;
        default:
            return Reason::Other;
    }
}

const char* clockCall(ClockCalls& calls, int64_t ms, int64_t base_ms) {
    if (ms < 0) return nullptr;
    // Back over twice a mark (an increment): said again when the clock comes down to it.
    if (ms >= 2 * MINUTE_MS) calls.minute = false;
    if (ms >= 2 * SECONDS_MS) calls.seconds = false;
    if (ms < SECONDS_MS && !calls.seconds) {
        calls.seconds = true;
        calls.minute  = true;  // the minute is past: not said after the seconds
        return base_ms > SECONDS_MS ? "seconds" : nullptr;
    }
    if (ms < MINUTE_MS && !calls.minute) {
        calls.minute = true;
        return base_ms > MINUTE_MS ? "minute" : nullptr;
    }
    return nullptr;
}

std::vector<std::string> allClipIds() {
    std::vector<std::string> ids;
    for (char f = 'a'; f <= 'h'; ++f)
        for (char r = '1'; r <= '8'; ++r) {
            ids.push_back(fmt::format("sq.{}{}.mid", f, r));
            ids.push_back(fmt::format("sq.{}{}.end", f, r));
        }
    for (char f = 'a'; f <= 'h'; ++f) ids.push_back(fmt::format("file.{}", f));
    for (char r = '1'; r <= '8'; ++r) ids.push_back(fmt::format("rank.{}", r));
    for (const char p : {'K', 'Q', 'R', 'B', 'N'}) ids.push_back(fmt::format("piece.{}", p));
    ids.push_back("takes");
    for (const char* stem : {"castle_short", "castle_long", "en_passant"}) {
        ids.push_back(fmt::format("{}.mid", stem));
        ids.push_back(fmt::format("{}.end", stem));
    }
    for (const char p : {'Q', 'R', 'B', 'N'}) {
        ids.push_back(fmt::format("promo.{}.mid", p));
        ids.push_back(fmt::format("promo.{}.end", p));
    }
    for (const char* id :
         {"check", "mate", "white_wins", "black_wins", "draw", "white_resigns", "black_resigns", "white_time",
          "black_time", "stalemate", "repetition", "fifty", "material", "agreed", "minute", "seconds"})
        ids.push_back(id);
    return ids;
}

std::optional<Index> readIndex(std::string_view json, std::string& error) {
    nlohmann::json j;
    try {
        j = nlohmann::json::parse(json);
    } catch (const nlohmann::json::exception& e) {
        error = fmt::format("its index is not JSON ({})", e.what());
        return std::nullopt;
    }
    if (!j.is_object() || value(j, "version", 0) != 1) {
        error = "its index is not of version 1";
        return std::nullopt;
    }
    Index index;
    index.language   = value(j, "language", std::string());
    index.voice      = value(j, "voice", std::string());
    index.checked    = value(j, "checked", false);
    index.gap_ms     = value(j, "gap_ms", 0);
    const auto clips = j.find("clips");
    if (clips == j.end() || !clips->is_object() || clips->empty()) {
        error = "its index lists no clip";
        return std::nullopt;
    }
    for (const auto& [id, span] : clips->items()) {
        if (!span.is_array() || span.size() != 2 || !span[0].is_number_integer() || !span[1].is_number_integer() ||
            span[0].get<int64_t>() < 0 || span[1].get<int64_t>() <= span[0].get<int64_t>() ||
            span[1].get<int64_t>() > 24 * 3600 * 1000) {
            error = fmt::format("its index gives the clip {} no start and end", id);
            return std::nullopt;
        }
        index.clips.emplace(id, std::pair{span[0].get<int>(), span[1].get<int>()});
    }
    return index;
}

std::vector<std::pair<std::string, std::string>> phrasebookClips(const nlohmann::json& lang) {
    std::vector<std::pair<std::string, std::string>> out;
    if (!lang.is_object()) return out;
    try {
        const auto square       = lang.at("square").get<std::string>();
        const bool zh           = square == "{file}{rank}";
        const std::string comma = zh ? "，" : ",", stop = zh ? "。" : ".";
        const auto& files = lang.at("files");
        const auto& ranks = lang.at("ranks");
        const auto spoken = [&](int f, int r) {
            std::string s  = square;
            const auto put = [&](std::string_view key, const std::string& word) {
                if (const auto at = s.find(key); at != std::string::npos) s.replace(at, key.size(), word);
            };
            put("{file}", files.at(f).get<std::string>());
            put("{rank}", ranks.at(r).get<std::string>());
            return s;
        };
        for (int f = 0; f < 8; ++f)
            for (int r = 0; r < 8; ++r) {
                const auto sq = fmt::format("{}{}", static_cast<char>('a' + f), r + 1);
                out.emplace_back(fmt::format("sq.{}.mid", sq), spoken(f, r) + comma);
                out.emplace_back(fmt::format("sq.{}.end", sq), spoken(f, r) + stop);
            }
        for (int f = 0; f < 8; ++f)
            out.emplace_back(fmt::format("file.{}", static_cast<char>('a' + f)), files.at(f).get<std::string>());
        for (int r = 0; r < 8; ++r) out.emplace_back(fmt::format("rank.{}", r + 1), ranks.at(r).get<std::string>());
        for (const auto& [p, word] : lang.at("pieces").items())
            out.emplace_back(fmt::format("piece.{}", p), word.get<std::string>());
        const auto& words = lang.at("words");
        out.emplace_back("takes", words.at("takes").get<std::string>());
        for (const char* key : {"castle_short", "castle_long", "en_passant"}) {
            out.emplace_back(fmt::format("{}.mid", key), words.at(key).get<std::string>() + comma);
            out.emplace_back(fmt::format("{}.end", key), words.at(key).get<std::string>() + stop);
        }
        for (const auto& [p, word] : lang.at("promotion").items()) {
            out.emplace_back(fmt::format("promo.{}.mid", p), word.get<std::string>() + comma);
            out.emplace_back(fmt::format("promo.{}.end", p), word.get<std::string>() + stop);
        }
        out.emplace_back("check", words.at("check").get<std::string>() + stop);
        out.emplace_back("mate", words.at("mate").get<std::string>() + stop);
        for (const auto& [key, sentence] : lang.at("sentences").items())
            out.emplace_back(key, sentence.get<std::string>());
    } catch (const nlohmann::json::exception&) {
        out.clear();
    }
    return out;
}

std::string sentenceText(const std::vector<std::string>& ids,
                         const std::map<std::string, std::string, std::less<>>& words, std::string_view language) {
    std::string text;
    for (const auto& id : ids) {
        const auto it = words.find(id);
        if (it == words.end() || it->second.empty()) return {};
        // Chinese writes its words without spaces between them.
        if (!text.empty() && language != "zh") text += ' ';
        text += it->second;
    }
    for (const std::string_view stop : {".", "。"})
        if (text.ends_with(stop)) text.resize(text.size() - stop.size());
    return text;
}

std::string writtenText(const std::vector<std::string>& ids,
                        const std::map<std::string, std::string, std::less<>>& words, std::string_view language) {
    std::map<std::string, std::string, std::less<>> written;
    for (const auto& id : ids) {
        const auto it = words.find(id);
        if (it == words.end() || it->second.empty()) return {};
        const std::string_view said = it->second, name = id;
        // The comma or the stop the clip's words end with, kept: where the sentence pauses.
        std::string_view mark;
        for (const std::string_view m : {",", ".", "，", "。"})
            if (said.ends_with(m)) mark = m;
        std::string word = it->second;
        if (name.starts_with("sq.") && name.size() >= 5)
            word = std::string(name.substr(3, 2)) + std::string(mark);  // "sq.e5.mid": "e5,"
        else if ((name.starts_with("file.") || name.starts_with("rank.")) && name.size() == 6)
            word = std::string(name.substr(5)) + std::string(mark);  // "file.d": "d"
        written.emplace(id, std::move(word));
    }
    return sentenceText(ids, written, language);
}

std::string packLanguage(std::string_view code) {
    const auto cut = code.find_first_of("_-");
    return std::string(code.substr(0, cut));
}

}  // namespace fcg::voice
