#include "board_page.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <functional>
#include <sstream>

#include <matchmaking/syzygy.hpp>
#include <tour/pgn_file.hpp>

#include <study/comment_links.hpp>

#include "assistant_notes.hpp"
#include "i18n.hpp"
#include "tablebases.hpp"

namespace fcg {

std::vector<SideEngine> analysisEngines(const BoardSettings& settings) {
    std::vector<SideEngine> out;
    const auto& a = settings.analysis;
    if (!a.engine.empty()) out.push_back({a.engine, std::max(0, settings.first_threads), a.hash, a.multipv});
    for (const auto& e : settings.side_engines) {
        if (out.size() >= MAX_SIDE_ENGINES) break;
        if (e.engine.empty() ||
            std::any_of(out.begin(), out.end(), [&](const SideEngine& o) { return o.engine == e.engine; }))
            continue;
        out.push_back(e);
        out.back().threads = std::max(0, e.threads);
    }
    return out;
}

void setAnalysisEngines(BoardSettings& settings, std::vector<SideEngine> engines) {
    if (engines.size() > MAX_SIDE_ENGINES) engines.resize(MAX_SIDE_ENGINES);
    auto& a = settings.analysis;
    if (engines.empty()) {
        a.engine.clear();
        settings.first_threads = 0;
        settings.side_engines.clear();
        return;
    }
    a.engine               = engines.front().engine;
    a.hash                 = engines.front().hash;
    a.multipv              = engines.front().multipv;
    settings.first_threads = engines.front().threads;
    settings.side_engines.assign(engines.begin() + 1, engines.end());
}

AnalysisPosition analysisPosition(const ReplayGame& game, bool chess960, int ply) {
    AnalysisPosition position;
    position.chess960 = chess960;
    chess::Board board;
    board.set960(chess960);
    // A variant's game (#215) is analysed by none of chess's engines: given here by mistake, its start and its drops
    // never reach chess.hpp's board (boardAt()'s guards).
    if (!game.start_fen.empty() && !chessStart(game.start_fen)) {
        position.fen = board.getFen();
        return position;
    }
    board.setFen(game.start_fen.empty() ? std::string(chess::constants::STARTPOS) : game.start_fen);
    position.fen = board.getFen();
    const int n  = std::clamp(ply, 0, static_cast<int>(game.moves.size()));
    for (int i = 0; i < n; ++i) {
        const auto& move = game.moves[static_cast<std::size_t>(i)].move;
        if (study::isDrop(move) || study::isKingPromotion(move)) break;
        position.moves.push_back(chess::uci::moveToUci(move, chess960));
        board.makeMove<true>(move);
    }
    return position;
}

fastchess::Score whiteScore(const fastchess::Score& score, chess::Color side_to_move) {
    auto white = score;
    if (side_to_move == chess::Color::BLACK) white.value = -white.value;
    return white;
}

chess::Square shownTarget(const chess::Move& move) {
    if (move.typeOf() != chess::Move::CASTLING) return move.to();
    const bool king_side = move.to().index() > move.from().index();
    return chess::Square(chess::File(king_side ? 6 : 2), move.from().rank());
}

std::vector<chess::Move> movesFrom(const chess::Board& board, chess::Square from) {
    chess::Movelist legal;
    chess::movegen::legalmoves(legal, board);
    std::vector<chess::Move> out;
    for (const auto& m : legal) {
        if (m.from() == from) out.push_back(m);
    }
    return out;
}

std::optional<std::string> pgnSourceGame(const PgnSource& source, std::size_t game) {
    if (!source.index || game >= source.index->games.size()) return std::nullopt;
    const auto& span = source.index->games[game].span;
    if (source.text) {
        if (span.offset > source.text->size()) return std::nullopt;
        return source.text->substr(static_cast<std::size_t>(span.offset), span.length);
    }
    return tour::readSpan(source.file, span);
}

namespace {

chess::Piece editorAt(const PositionEditor& e, int file, int rank) {
    return e.squares[static_cast<std::size_t>(rank * 8 + file)];
}

}  // namespace

bool editorCanCastle(const PositionEditor& e, int right) {
    const bool white  = right < 2;
    const bool king   = right % 2 == 0;
    const int rank    = white ? 0 : 7;
    const auto colour = white ? chess::Color::WHITE : chess::Color::BLACK;
    int king_file     = -1;
    for (int f = 0; f < 8; ++f) {
        if (editorAt(e, f, rank) == chess::Piece(chess::PieceType::KING, colour)) king_file = f;
    }
    const auto rook = chess::Piece(chess::PieceType::ROOK, colour);
    if (!e.chess960) return king_file == 4 && editorAt(e, king ? 7 : 0, rank) == rook;
    if (king_file < 1 || king_file > 6) return false;
    for (int f = king ? king_file + 1 : 0; f < (king ? 8 : king_file); ++f) {
        if (editorAt(e, f, rank) == rook) return true;
    }
    return false;
}

std::string editorFen(const PositionEditor& e) {
    std::string fen;
    for (int rank = 7; rank >= 0; --rank) {
        int empty = 0;
        for (int file = 0; file < 8; ++file) {
            const auto piece = editorAt(e, file, rank);
            if (piece == chess::Piece::NONE) {
                ++empty;
                continue;
            }
            if (empty) fen += static_cast<char>('0' + empty);
            empty = 0;
            fen += static_cast<std::string>(piece);
        }
        if (empty) fen += static_cast<char>('0' + empty);
        if (rank > 0) fen += '/';
    }
    fen += e.stm == chess::Color::WHITE ? " w " : " b ";
    std::string castling;
    static constexpr char letters[] = {'K', 'Q', 'k', 'q'};
    for (int i = 0; i < 4; ++i) {
        if (e.castle[i] && editorCanCastle(e, i)) castling += letters[i];
    }
    fen += castling.empty() ? "-" : castling;
    // En passant: a pawn of the side not to move just went two squares, past an empty square.
    std::string ep = "-";
    if (e.ep_file >= 0 && e.ep_file < 8) {
        const bool white  = e.stm == chess::Color::WHITE;
        const int pawn_rk = white ? 4 : 3, behind = white ? 5 : 2, start = white ? 6 : 1;
        const auto pawn = chess::Piece(chess::PieceType::PAWN, white ? chess::Color::BLACK : chess::Color::WHITE);
        if (editorAt(e, e.ep_file, pawn_rk) == pawn && editorAt(e, e.ep_file, behind) == chess::Piece::NONE &&
            editorAt(e, e.ep_file, start) == chess::Piece::NONE) {
            ep = std::string(1, static_cast<char>('a' + e.ep_file)) + static_cast<char>('1' + behind);
        }
    }
    fen += " " + ep + " 0 " + std::to_string(std::max(1, e.fullmove));
    return fen;
}

bool editorLoad(PositionEditor& e, const std::string& fen) {
    // The placement alone may lack a king while it is edited: read by hand, the rest through the board.
    std::array<chess::Piece, 64> squares{};
    squares.fill(chess::Piece::NONE);
    const auto space = fen.find(' ');
    const auto place = fen.substr(0, space);
    int rank = 7, file = 0;
    for (const char c : place) {
        if (c == '/') {
            if (file != 8) return false;
            --rank;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
        } else {
            const auto piece = chess::Piece(std::string_view(&c, 1));
            if (piece == chess::Piece::NONE || rank < 0 || file > 7) return false;
            squares[static_cast<std::size_t>(rank * 8 + file)] = piece;
            ++file;
        }
        if (file > 8) return false;
    }
    if (rank != 0 || file != 8) return false;
    e.squares = squares;
    // The other fields, when there are.
    std::istringstream rest(space == std::string::npos ? std::string() : fen.substr(space + 1));
    std::string stm, castling, ep, half, full;
    rest >> stm >> castling >> ep >> half >> full;
    e.stm = stm == "b" ? chess::Color::BLACK : chess::Color::WHITE;
    for (int i = 0; i < 4; ++i) e.castle[i] = castling.find("KQkq"[i]) != std::string::npos;
    // Shredder-FEN file letters: a right on that side of the king.
    for (const char c : castling) {
        if (std::string_view("KQkq-").find(c) != std::string_view::npos) continue;
        const bool white = c >= 'A' && c <= 'H';
        const int f      = std::tolower(static_cast<unsigned char>(c)) - 'a';
        int king_file    = 4;
        for (int k = 0; k < 8; ++k) {
            if (editorAt(e, k, white ? 0 : 7) ==
                chess::Piece(chess::PieceType::KING, white ? chess::Color::WHITE : chess::Color::BLACK))
                king_file = k;
        }
        e.castle[(white ? 0 : 2) + (f > king_file ? 0 : 1)] = true;
    }
    e.ep_file  = ep.size() == 2 && ep[0] >= 'a' && ep[0] <= 'h' ? ep[0] - 'a' : -1;
    e.fullmove = 1;
    try {
        if (!full.empty()) e.fullmove = std::clamp(std::stoi(full), 1, 9999);
    } catch (...) {
    }
    e.fen_text = editorFen(e);
    return true;
}

std::vector<std::optional<int64_t>> moveClocks(const ReplayGame& game) {
    std::vector<std::optional<int64_t>> out(game.moves.size());
    // The time control: "300+2", "10+0.1", "600".
    std::optional<double> base;
    double increment = 0;
    {
        const auto tc   = game.header("TimeControl");
        const auto plus = tc.find('+');
        try {
            if (!tc.empty() && tc.find_first_of("/:") == std::string::npos && tc != "-" && tc != "?") {
                base = std::stod(tc.substr(0, plus));
                if (plus != std::string::npos) increment = std::stod(tc.substr(plus + 1));
            }
        } catch (...) {
            base.reset();
        }
    }
    std::array<std::optional<double>, 2> left;
    if (base) left = {*base * 1000.0, *base * 1000.0};
    for (std::size_t i = 0; i < game.moves.size(); ++i) {
        const auto& m  = game.moves[i];
        const int side = m.mover == chess::Color::WHITE ? 0 : 1;
        auto& clock    = left[static_cast<std::size_t>(side)];
        // The time a move took: its engine's, else the [%emt] read or typed after it (#166).
        const int64_t spent = m.time_ms >= 0 ? m.time_ms : m.notes.emt_ms.value_or(-1);
        if (m.clock_ms) {
            clock = static_cast<double>(*m.clock_ms);
        } else if (clock && !m.book) {
            if (spent < 0) {
                clock.reset();  // a move without its time: the clock is lost from here
            } else {
                clock = std::max(0.0, *clock - static_cast<double>(spent)) + increment * 1000.0;
            }
        }
        if (clock) out[i] = static_cast<int64_t>(std::lround(*clock));
    }
    return out;
}

const char* tablebaseScore(int result, chess::Color stm) {
    if (result == 0) return "½-½";
    const bool white_wins = (result > 0) == (stm == chess::Color::WHITE);
    return white_wins ? "1-0" : "0-1";
}

std::vector<int8_t> tablebaseResults(const ReplayGame& game, bool chess960, const std::string& paths) {
    std::vector<int8_t> out(game.moves.size() + 1, -2);
    if (paths.empty()) return out;
    const auto lock   = lockSyzygy();
    const int largest = loadSyzygy(paths);
    if (largest <= 0) return out;
    auto board = boardAt(game, chess960, 0);
    for (std::size_t p = 0; p <= game.moves.size(); ++p) {
        if (board.occ().count() <= largest) {
            // The tables are exact right after a capture or a pawn move: each position as if it were one, which only
            // errs where the 50-move rule is near.
            auto zeroed = board;
            if (board.halfMoveClock() != 0) {
                std::istringstream fields(board.getFen());
                std::string placement, side, castling, ep;
                fields >> placement >> side >> castling >> ep;
                zeroed.setFen(placement + " " + side + " " + castling + " " + ep + " 0 1");
            }
            const auto r = fastchess::canProbeSyzgyWdl(zeroed) ? fastchess::probeSyzygyWdl(zeroed, false)
                                                               : chess::GameResult::NONE;
            out[p]       = r == chess::GameResult::WIN    ? 1
                           : r == chess::GameResult::DRAW ? 0
                           : r == chess::GameResult::LOSE ? -1
                                                          : -2;
        }
        if (p < game.moves.size()) board.makeMove<true>(game.moves[p].move);
    }
    return out;
}

BoardPage::Snapshot boardSnapshot(const BoardPage& b) { return {b.tree, b.start_notes, b.line, b.ply}; }

void boardChanged(BoardPage& b, BoardPage::Snapshot before) {
    b.undo.push_back(std::move(before));
    if (b.undo.size() > 200) b.undo.erase(b.undo.begin());
    b.redo.clear();
    b.changes.change();
    if (b.sent) b.since_sent.change();  // the chapter on Lichess no longer has it (#79)
}

bool boardUndo(BoardPage& b, bool redo) {
    auto& from = redo ? b.redo : b.undo;
    if (from.empty()) return false;
    (redo ? b.undo : b.redo).push_back(boardSnapshot(b));
    auto s = std::move(from.back());
    from.pop_back();
    b.changes.undone(redo);
    if (b.sent) b.since_sent.undone(redo);
    b.tree        = std::move(s.tree);
    b.start_notes = std::move(s.start_notes);
    b.comment_edit.reset();
    b.line = s.line >= -1 && s.line < static_cast<int>(b.tree.variations.size()) ? s.line : -1;
    b.game = lineOf(b.tree, b.line);
    b.ply  = std::clamp(s.ply, 0, static_cast<int>(b.game.moves.size()));
    b.selected.reset();
    b.preview.reset();
    return true;
}

namespace {

std::string trimmed(const std::string& text) {
    const auto first = text.find_first_not_of(" \t");
    return first == std::string::npos ? "" : text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

void putText(std::array<char, 2048>& buffer, const std::string& text) {
    buffer.fill(0);
    std::copy_n(text.begin(), std::min(text.size(), buffer.size() - 1), buffer.begin());
}

}  // namespace

bool editComment(GameTree& tree, const BoardPage::CommentEdit& edit, std::string text) {
    text             = trimmed(text);
    MoveNotes* notes = notesAt(tree, edit.line, edit.ply);
    if (!notes) return false;
    // The tabs, the one shown holding the field's text (#190); none given, one untagged text as before.
    auto tabs = edit.tabs;
    if (tabs.empty()) tabs.push_back({{}, text});
    const auto shown = static_cast<std::size_t>(std::clamp(edit.tab, 0, static_cast<int>(tabs.size()) - 1));
    tabs[shown].text = text;
    for (auto& t : tabs) t.text = trimmed(t.text);
    if (edit.assistant) {
        // Corrected by the user, the assistant's comment becomes theirs: after the move's other comment, which stays as
        // it was (#60), in the language it was written in (#190).
        const auto& t   = tabs[shown];
        const auto& was = t.lang.empty() ? notes->assistant : [&]() -> const std::string& {
            for (const auto& l : notes->assistant_langs)
                if (l.lang == t.lang) return l.text;
            return t.text;
        }();
        if (was == t.text) return false;
        correctAssistant(*notes, t.text, t.lang, edit.ui_lang);
        return true;
    }
    // A quoted game's command typed with its words (#185): kept with the move's commands, the words in the comment; a
    // quoted game whose words the comment no longer has, in none of its languages, goes.
    std::vector<std::string> links;
    for (auto& t : tabs) t.text = study::takeGameLinks(t.text, links);
    // A picture inserted (#186): its command kept with the move's, the picture shown under the comment.
    std::vector<std::string> pictures;
    for (auto& t : tabs) t.text = study::takePictures(t.text, pictures);
    const auto place = edit.before ? study::CommentPlace::Before : study::CommentPlace::After;
    const auto other = edit.before ? study::CommentPlace::After : study::CommentPlace::Before;
    // An emptied tab removes its language; the one left when one was emptied, if it is the interface's, is untagged.
    std::vector<BoardPage::CommentEdit::Tab> kept;
    for (const auto& t : tabs)
        if (!t.text.empty()) kept.push_back(t);
    if (kept.size() == 1 && kept.size() < tabs.size() && study::sameLanguage(kept[0].lang, edit.ui_lang))
        kept[0].lang.clear();
    std::string untagged;
    LangTexts langs;
    for (const auto& t : kept) {
        if (t.lang.empty())
            untagged += (untagged.empty() ? "" : " ") + t.text;
        else
            study::addLangText(langs, t.lang, t.text);
    }
    const auto words        = study::allText(untagged, langs) + " " +
                              study::allText(study::untaggedOf(*notes, other), study::langsOf(*notes, other));
    const auto before_links = notes->commands;
    std::erase_if(notes->commands, [&](const std::string& c) {
        const auto link = study::readGameLink(c);
        return link && words.find(link->label) == std::string::npos;
    });
    for (auto& l : links)
        if (std::find(notes->commands.begin(), notes->commands.end(), l) == notes->commands.end())
            notes->commands.push_back(std::move(l));
    for (auto& p : pictures)
        if (std::find(notes->commands.begin(), notes->commands.end(), p) == notes->commands.end())
            notes->commands.push_back(std::move(p));
    auto& slot       = study::untaggedOf(*notes, place);
    auto& slot_langs = study::langsOf(*notes, place);
    if (slot == untagged && slot_langs == langs && notes->commands == before_links) return false;
    slot       = std::move(untagged);
    slot_langs = std::move(langs);
    return true;
}

BoardPage::CommentEdit commentEditor(const MoveNotes& notes, bool before, bool assistant, std::string_view ui_lang,
                                     std::string_view chosen) {
    BoardPage::CommentEdit e;
    e.before             = before;
    e.assistant          = assistant && !before;
    e.ui_lang            = std::string(ui_lang);
    const auto place     = e.before      ? study::CommentPlace::Before
                           : e.assistant ? study::CommentPlace::Assistant
                                         : study::CommentPlace::After;
    const auto& untagged = study::untaggedOf(notes, place);
    const auto& langs    = study::langsOf(notes, place);
    const int shown      = study::shownLanguage(langs, ui_lang, chosen);
    if (e.assistant) {
        // The assistant's: the text shown, corrected as one.
        if (!untagged.empty() || shown < 0)
            e.tabs.push_back({{}, untagged});
        else
            e.tabs.push_back(
                {langs[static_cast<std::size_t>(shown)].lang, langs[static_cast<std::size_t>(shown)].text});
    } else {
        if (!untagged.empty() || langs.empty()) e.tabs.push_back({{}, untagged});
        for (const auto& l : langs) e.tabs.push_back({l.lang, l.text});
        e.tabbed = !(e.tabs.size() == 1 && e.tabs[0].lang.empty());
        if (shown >= 0) e.tab = shown + (untagged.empty() ? 0 : 1);
    }
    putText(e.text, e.tabs[static_cast<std::size_t>(e.tab)].text);
    return e;
}

std::string tabLanguage(const BoardPage::CommentEdit& edit, int tab) {
    if (tab < 0 || tab >= static_cast<int>(edit.tabs.size())) return {};
    const auto& lang = edit.tabs[static_cast<std::size_t>(tab)].lang;
    return lang.empty() ? edit.ui_lang : lang;
}

std::size_t commentKey(const std::string& untagged, const LangTexts& langs) {
    std::string all = untagged;
    for (const auto& l : langs) all += "\x1f" + l.lang + "\x1f" + l.text;
    return std::hash<std::string>{}(all);
}

void commentTab(BoardPage::CommentEdit& edit, int tab) {
    if (tab < 0 || tab >= static_cast<int>(edit.tabs.size())) return;
    if (edit.tab >= 0 && edit.tab < static_cast<int>(edit.tabs.size()))
        edit.tabs[static_cast<std::size_t>(edit.tab)].text = edit.text.data();
    edit.tab = tab;
    putText(edit.text, edit.tabs[static_cast<std::size_t>(tab)].text);
    edit.reload = edit.focus = edit.end = true;
}

bool commentLanguage(BoardPage::CommentEdit& edit, std::string_view code) {
    auto lang = study::languageCode(code);
    if (!lang || edit.assistant) return false;
    for (auto& c : *lang) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (edit.tabs.empty()) edit.tabs.push_back({{}, edit.text.data()});
    edit.tabbed = true;
    // Its tab when it has one, the untagged text counting as the interface's language.
    for (int i = 0; i < static_cast<int>(edit.tabs.size()); ++i)
        if (study::sameLanguage(tabLanguage(edit, i), *lang)) {
            commentTab(edit, i);
            return true;
        }
    edit.tabs[static_cast<std::size_t>(edit.tab)].text = edit.text.data();
    // Another language joins the untagged text: it is given the interface's; when that language has a text already,
    // the two are joined, the untagged one first.
    if (!edit.ui_lang.empty()) {
        const auto plain =
            std::find_if(edit.tabs.begin(), edit.tabs.end(), [](const auto& t) { return t.lang.empty(); });
        const auto same = std::find_if(edit.tabs.begin(), edit.tabs.end(), [&](const auto& t) {
            return !t.lang.empty() && study::sameLanguage(t.lang, edit.ui_lang);
        });
        if (plain != edit.tabs.end() && same == edit.tabs.end()) {
            plain->lang = edit.ui_lang;
        } else if (plain != edit.tabs.end()) {
            same->text =
                plain->text.empty() || same->text.empty() ? plain->text + same->text : plain->text + " " + same->text;
            edit.tabs.erase(plain);
        }
    }
    edit.tabs.push_back({*lang, {}});
    edit.tab = -1;  // what the field holds is kept already
    commentTab(edit, static_cast<int>(edit.tabs.size()) - 1);
    return true;
}

bool noMarkTab(const BoardPage::CommentEdit& edit, int tab) {
    if (tab < 0 || tab >= static_cast<int>(edit.tabs.size()) || !edit.tabs[static_cast<std::size_t>(tab)].lang.empty())
        return false;
    return std::any_of(edit.tabs.begin(), edit.tabs.end(),
                       [&](const auto& t) { return !t.lang.empty() && study::sameLanguage(t.lang, edit.ui_lang); });
}

std::vector<std::string> tabNames(const BoardPage::CommentEdit& edit) {
    std::vector<std::string> names;
    for (int i = 0; i < static_cast<int>(edit.tabs.size()); ++i)
        names.push_back(noMarkTab(edit, i) ? std::string(TR("No mark")) : i18n::ownName(tabLanguage(edit, i)));
    // Two of one name (a code read in another case, a region): each with its code.
    auto out = names;
    for (std::size_t i = 0; i < names.size(); ++i) {
        bool twice = false;
        for (std::size_t j = 0; j < names.size(); ++j) twice = twice || (j != i && names[j] == names[i]);
        if (twice && !edit.tabs[i].lang.empty()) out[i] += " (" + edit.tabs[i].lang + ")";
    }
    return out;
}

bool commentNextTab(BoardPage::CommentEdit& edit) {
    if (edit.assistant) return false;
    if (edit.tab + 1 < static_cast<int>(edit.tabs.size())) {
        commentTab(edit, edit.tab + 1);
        return true;
    }
    for (int i = 0; i < static_cast<int>(edit.tabs.size()); ++i)
        if (study::sameLanguage(tabLanguage(edit, i), "en")) return false;
    return commentLanguage(edit, "en");
}

void editorMirror(PositionEditor& e) {
    auto squares = e.squares;
    for (int i = 0; i < 64; ++i)
        squares[static_cast<std::size_t>((i / 8) * 8 + 7 - i % 8)] = e.squares[static_cast<std::size_t>(i)];
    e.squares = squares;
    std::swap(e.castle[0], e.castle[1]);
    std::swap(e.castle[2], e.castle[3]);
    if (e.ep_file >= 0) e.ep_file = 7 - e.ep_file;
}

void editorFlip(PositionEditor& e) {
    auto squares = e.squares;
    for (int i = 0; i < 64; ++i) {
        const auto piece = e.squares[static_cast<std::size_t>(i)];
        squares[static_cast<std::size_t>((7 - i / 8) * 8 + i % 8)] =
            piece == chess::Piece::NONE ? piece : chess::Piece(piece.type(), ~piece.color());
    }
    e.squares = squares;
    e.stm     = ~e.stm;
    std::swap(e.castle[0], e.castle[2]);
    std::swap(e.castle[1], e.castle[3]);
}

void editorSwapColours(PositionEditor& e) {
    for (auto& piece : e.squares)
        if (piece != chess::Piece::NONE) piece = chess::Piece(piece.type(), ~piece.color());
    e.stm = ~e.stm;
    std::swap(e.castle[0], e.castle[2]);
    std::swap(e.castle[1], e.castle[3]);
    e.ep_file = -1;
}

}  // namespace fcg
