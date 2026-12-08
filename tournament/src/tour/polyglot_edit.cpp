#include "polyglot_edit.hpp"

#include <algorithm>
#include <limits>
#include <map>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

#include <fmt/include/fmt/format.h>

#include "files.hpp"
#include "polyglot.hpp"

namespace fcg::tour {

namespace fs = std::filesystem;

namespace {

uint64_t bigEndian(const unsigned char* p, int n) {
    uint64_t v = 0;
    for (int i = 0; i < n; ++i) v = (v << 8) | p[i];
    return v;
}

bool byKey(const PolyglotEntry& a, const PolyglotEntry& b) { return a.key < b.key; }

// A move of a position: its key and the move as the format writes it.
struct MoveKey {
    uint64_t key                          = 0;
    uint16_t move                         = 0;
    bool operator==(const MoveKey&) const = default;
};
struct MoveKeyHash {
    std::size_t operator()(const MoveKey& k) const noexcept {
        return std::hash<uint64_t>{}(k.key ^ (uint64_t{k.move} * 0x9e3779b97f4a7c15ULL));
    }
};
using MoveSet = std::unordered_set<MoveKey, MoveKeyHash>;

// Where a key goes in a table of `size` slots (a power of two).
std::size_t slotOf(uint64_t key, std::size_t size) {
    return static_cast<std::size_t>(key * 0x9e3779b97f4a7c15ULL >> 20) & (size - 1);
}

}  // namespace

std::vector<PolyglotEntry> readPolyglotEntries(const fs::path& file) {
    const File in(openFile(file, "rb"));
    if (!in) throw std::runtime_error(fmt::format("cannot read the Polyglot book {}", file.string()));
    std::error_code ec;
    const auto size = fs::file_size(file, ec);
    if (ec || size < 16 || size % 16 != 0)
        throw std::runtime_error(fmt::format("{} is no Polyglot book", file.string()));

    std::vector<PolyglotEntry> entries;
    entries.reserve(size / 16);
    std::vector<unsigned char> chunk(16 * 4096);
    for (;;) {
        const auto n = std::fread(chunk.data(), 1, chunk.size(), in.get());
        for (std::size_t i = 0; i + 16 <= n; i += 16) {
            const auto* raw = chunk.data() + i;
            entries.push_back({bigEndian(raw, 8), static_cast<uint16_t>(bigEndian(raw + 8, 2)),
                               static_cast<uint16_t>(bigEndian(raw + 10, 2)),
                               static_cast<uint32_t>(bigEndian(raw + 12, 4))});
        }
        if (n < chunk.size()) break;
    }
    if (std::ferror(in.get())) throw std::runtime_error(fmt::format("cannot read the Polyglot book {}", file.string()));
    std::stable_sort(entries.begin(), entries.end(), byKey);
    return entries;
}

EditedBook::EditedBook(std::vector<PolyglotEntry> entries) : entries_(std::move(entries)) {
    std::stable_sort(entries_.begin(), entries_.end(), byKey);
}

std::span<const PolyglotEntry> EditedBook::at(uint64_t key) const {
    // The keys are hashes, spread evenly: guessed where they would lie, a few steps narrow the search (a binary search
    // in a book of millions misses the cache at each of its twenty steps), then the range around them. The entries of
    // `key`, if any, stay between lo and hi throughout.
    std::size_t lo = 0, hi = entries_.size();
    for (int step = 0; step < 24 && hi - lo > 8; ++step) {
        const uint64_t first = entries_[lo].key, last = entries_[hi - 1].key;
        if (key < first || key > last) return {};
        if (first == last) break;
        const double share = static_cast<double>(key - first) / static_cast<double>(last - first);
        const auto guess =
            lo + std::min(hi - 1 - lo, static_cast<std::size_t>(share * static_cast<double>(hi - 1 - lo)));
        const auto at = entries_[guess].key;
        if (at < key) {
            lo = guess + 1;
        } else if (at > key) {
            hi = guess;
        } else {
            break;
        }
    }
    const auto begin      = entries_.begin() + static_cast<std::ptrdiff_t>(lo);
    const auto end        = entries_.begin() + static_cast<std::ptrdiff_t>(hi);
    const auto [from, to] = std::equal_range(begin, end, PolyglotEntry{key}, byKey);
    return {from, to};
}

const PolyglotEntry* EditedBook::find(uint64_t key, uint16_t move) const {
    for (const auto& e : at(key)) {
        if (e.move == move) return &e;
    }
    return nullptr;
}

std::size_t EditedBook::positions() const {
    std::size_t n = 0;
    for (std::size_t i = 0; i < entries_.size(); ++i) n += i == 0 || entries_[i].key != entries_[i - 1].key;
    return n;
}

void EditedBook::apply(const std::vector<EntryEdit>& edits) { change(edits, false); }
void EditedBook::undo(const std::vector<EntryEdit>& edits) { change(edits, true); }

void EditedBook::change(const std::vector<EntryEdit>& edits, bool back) {
    const auto target = [back](const EntryEdit& e) { return back ? e.before : e.after; };
    // A few entries one by one; more in one pass over the book, which a prune of thousands needs.
    if (edits.size() <= 32) {
        const auto one = [&](const EntryEdit& e) {
            const auto weight   = target(e);
            const auto [lo, hi] = std::equal_range(entries_.begin(), entries_.end(), PolyglotEntry{e.key}, byKey);
            bool found          = false;
            for (auto it = lo; it != hi; ++it) {
                if (it->move != e.move) continue;
                found = true;
                if (weight) it->weight = *weight;
            }
            if (!weight) {
                entries_.erase(std::remove_if(lo, hi, [&](const PolyglotEntry& x) { return x.move == e.move; }), hi);
            } else if (!found) {
                entries_.insert(hi, PolyglotEntry{e.key, e.move, *weight, e.learn});
            }
        };
        if (back) {
            for (auto it = edits.rbegin(); it != edits.rend(); ++it) one(*it);
        } else {
            for (const auto& e : edits) one(e);
        }
        return;
    }

    struct Final {
        std::optional<uint16_t> weight;
        uint32_t learn = 0;
        bool placed    = false;
    };
    std::unordered_map<MoveKey, Final, MoveKeyHash> finals;
    finals.reserve(edits.size());
    const auto note = [&](const EntryEdit& e) {
        auto& f  = finals[{e.key, e.move}];
        f.weight = target(e);
        f.learn  = e.learn;
    };
    if (back) {
        for (auto it = edits.rbegin(); it != edits.rend(); ++it) note(*it);
    } else {
        for (const auto& e : edits) note(e);
    }
    std::vector<PolyglotEntry> out;
    out.reserve(entries_.size() + finals.size());
    for (auto e : entries_) {
        const auto it = finals.find({e.key, e.move});
        if (it == finals.end()) {
            out.push_back(e);
        } else if (it->second.weight) {
            e.weight = *it->second.weight;
            out.push_back(e);
            it->second.placed = true;
        }
    }
    const auto kept = static_cast<std::ptrdiff_t>(out.size());
    for (const auto& [k, f] : finals) {
        if (f.weight && !f.placed) out.push_back({k.key, k.move, *f.weight, f.learn});
    }
    // The moves added after those of their position (a merge that keeps the order of equal keys), in the order of
    // their keys.
    const auto added = out.begin() + kept;
    std::sort(added, out.end(), [](const PolyglotEntry& a, const PolyglotEntry& b) {
        return a.key != b.key ? a.key < b.key : a.move < b.move;
    });
    std::inplace_merge(out.begin(), added, out.end(), byKey);
    entries_ = std::move(out);
}

std::vector<EntryEdit> weightEdit(const EditedBook& book, uint64_t key, uint16_t move, uint16_t weight) {
    if (const auto* e = book.find(key, move)) {
        if (e->weight == weight) return {};
        return {{key, move, e->weight, weight, e->learn}};
    }
    return {{key, move, std::nullopt, weight, 0}};
}

uint16_t mainWeight(std::span<const PolyglotEntry> moves, uint16_t move) {
    uint32_t own = 0, other = 0;
    for (const auto& e : moves) {
        if (e.move == move)
            own = std::max<uint32_t>(own, e.weight);
        else
            other = std::max<uint32_t>(other, e.weight);
    }
    const uint32_t wanted = other == 0 ? std::max<uint32_t>(own, 1) : std::max(own, 2 * other);
    return static_cast<uint16_t>(std::min<uint32_t>(wanted, 65535));
}

bool PositionSet::insert(uint64_t key) {
    if (key == 0) {
        const bool added = !zero_;
        zero_            = true;
        size_ += added;
        return added;
    }
    if ((size_ + 1) * 2 > slots_.size()) grow();
    for (auto i = slotOf(key, slots_.size());; i = (i + 1) & (slots_.size() - 1)) {
        if (slots_[i] == key) return false;
        if (slots_[i] == 0) {
            slots_[i] = key;
            ++size_;
            return true;
        }
    }
}

bool PositionSet::count(uint64_t key) const {
    if (key == 0) return zero_;
    if (slots_.empty()) return false;
    for (auto i = slotOf(key, slots_.size());; i = (i + 1) & (slots_.size() - 1)) {
        if (slots_[i] == key) return true;
        if (slots_[i] == 0) return false;
    }
}

void PositionSet::grow() {
    std::vector<uint64_t> old(std::max<std::size_t>(1024, slots_.size() * 2), 0);
    old.swap(slots_);
    for (const auto key : old) {
        if (key == 0) continue;
        auto i = slotOf(key, slots_.size());
        while (slots_[i] != 0) i = (i + 1) & (slots_.size() - 1);
        slots_[i] = key;
    }
}

PositionSet walkBook(const EditedBook& book, const chess::Board& start, const BookSkip& skip, const BookVisit& visit,
                     const std::atomic<bool>* cancel) {
    // Depth first on one board, each move played and taken back, the moves of the positions on the way in one list:
    // a board copied, or a list made, at each position would cost more than the walk itself in a book of millions.
    struct Frame {
        uint64_t key = 0;
        std::span<const PolyglotEntry> entries;
        std::size_t moves = 0;  // where its moves begin in `moves`
        std::size_t next  = 0;
        chess::Move via   = chess::Move::NO_MOVE;  // the move that led here
    };
    PositionSet seen;
    std::vector<Frame> stack;
    std::vector<chess::Move> moves;
    std::vector<chess::Move> here;
    chess::Board board = start;
    chess::Movelist legal;
    std::vector<uint16_t> codes;
    // The position on the board: a frame of its own when it has moves.
    const auto enter = [&](chess::Move via) {
        const auto key     = board.hash();
        const auto entries = book.at(key);
        if (entries.empty()) return false;
        legal.clear();
        chess::movegen::legalmoves(legal, board);
        codes.clear();
        for (const auto& m : legal) codes.push_back(polyglotMove(m));
        const auto first = moves.size();
        for (const auto& e : entries) {
            const auto at = std::find(codes.begin(), codes.end(), e.move);
            moves.push_back(at == codes.end() ? chess::Move::NO_MOVE : legal[static_cast<int>(at - codes.begin())]);
        }
        if (visit) {
            here.assign(moves.begin() + static_cast<std::ptrdiff_t>(first), moves.end());
            visit(board, entries, here);
        }
        stack.push_back({key, entries, first, 0, via});
        return true;
    };
    seen.insert(board.hash());
    enter(chess::Move::NO_MOVE);
    while (!stack.empty()) {
        if (cancel && cancel->load(std::memory_order_relaxed)) break;
        auto& top = stack.back();
        if (top.next >= top.entries.size()) {
            const auto via = top.via;
            moves.resize(top.moves);
            stack.pop_back();
            if (via != chess::Move::NO_MOVE) board.unmakeMove(via);
            continue;
        }
        const auto i    = top.next++;
        const auto move = moves[top.moves + i];
        if (move == chess::Move::NO_MOVE || (skip && skip(top.key, top.entries[i].move))) continue;
        playForBook(board, move);
        if (!seen.insert(board.hash()) || !enter(move)) board.unmakeMove(move);
    }
    return seen;
}

std::vector<EntryEdit> removeBranch(const EditedBook& book, const chess::Board& at, chess::Move move,
                                    const std::atomic<bool>* cancel) {
    const auto key  = at.hash();
    const auto code = polyglotMove(move);
    auto child      = at;
    playForBook(child, move);
    const auto through = walkBook(book, child, {}, {}, cancel);
    const auto without =
        walkBook(book, chess::Board(), [&](uint64_t k, uint16_t m) { return k == key && m == code; }, {}, cancel);
    std::vector<EntryEdit> out;
    for (const auto& e : book.entries()) {
        const bool gone = (e.key == key && e.move == code) || (through.count(e.key) && !without.count(e.key));
        if (gone) out.push_back({e.key, e.move, e.weight, std::nullopt, e.learn});
    }
    return out;
}

std::vector<EntryEdit> pruneBook(const EditedBook& book, const BookPrune& pruned, const std::atomic<bool>* cancel) {
    MoveSet cut;
    const auto all = walkBook(
        book, chess::Board(), {},
        [&](const chess::Board& board, std::span<const PolyglotEntry> entries, const std::vector<chess::Move>& moves) {
            for (std::size_t i = 0; i < entries.size(); ++i) {
                if (moves[i] != chess::Move::NO_MOVE && pruned(board, entries[i], moves[i]))
                    cut.insert({entries[i].key, entries[i].move});
            }
        },
        cancel);
    if (cut.empty()) return {};
    const auto without =
        walkBook(book, chess::Board(), [&](uint64_t k, uint16_t m) { return cut.count({k, m}) > 0; }, {}, cancel);
    std::vector<EntryEdit> out;
    for (const auto& e : book.entries()) {
        const bool gone = cut.count({e.key, e.move}) || (all.count(e.key) && !without.count(e.key));
        if (gone) out.push_back({e.key, e.move, e.weight, std::nullopt, e.learn});
    }
    return out;
}

std::vector<EntryEdit> mergeBook(const EditedBook& book, const std::vector<PolyglotEntry>& other) {
    // The other book's moves, each once, its weights added.
    std::map<std::pair<uint64_t, uint16_t>, PolyglotEntry> theirs;
    for (const auto& e : other) {
        auto [it, added] = theirs.try_emplace({e.key, e.move}, e);
        if (!added) it->second.weight = static_cast<uint16_t>(std::min<uint32_t>(it->second.weight + e.weight, 65535));
    }
    std::vector<EntryEdit> out;
    for (const auto& [k, e] : theirs) {
        if (const auto* mine = book.find(e.key, e.move)) {
            const auto sum = static_cast<uint16_t>(std::min<uint32_t>(uint32_t{mine->weight} + e.weight, 65535));
            if (sum != mine->weight) out.push_back({e.key, e.move, mine->weight, sum, mine->learn});
        } else {
            out.push_back({e.key, e.move, std::nullopt, e.weight, e.learn});
        }
    }
    return out;
}

std::vector<EntryEdit> addLine(const EditedBook& book, const std::vector<chess::Move>& line, chess::Board start) {
    std::vector<EntryEdit> out;
    MoveSet added;
    for (const auto& move : line) {
        const auto key  = start.hash();
        const auto code = polyglotMove(move);
        if (!book.find(key, code) && added.insert({key, code}).second) {
            uint16_t least = 0;
            for (const auto& e : book.at(key)) {
                if (e.weight > 0 && (least == 0 || e.weight < least)) least = e.weight;
            }
            out.push_back({key, code, std::nullopt, least > 0 ? least : uint16_t{1}, 0});
        }
        playForBook(start, move);
    }
    return out;
}

EditCount countEdits(const std::vector<EntryEdit>& edits) {
    EditCount n;
    for (const auto& e : edits) {
        if (e.before && !e.after)
            ++n.removed;
        else if (!e.before && e.after)
            ++n.added;
        else if (e.before && e.after && *e.before != *e.after)
            ++n.changed;
    }
    return n;
}

fs::path previousBook(const fs::path& file) { return fs::path(file).concat(".1"); }

void writeEditedBook(const fs::path& file, std::vector<PolyglotEntry> entries) {
    // The new book whole beside the old one first (synced, as writePolyglotBook() does); then the old one aside, and
    // the new one in its place.
    const auto fresh = fs::path(file).concat(".new");
    writePolyglotBook(fresh, std::move(entries));
    std::error_code ec;
    const auto previous = previousBook(file);
    const bool had      = fs::exists(file, ec);
    if (had) {
        fs::rename(file, previous, ec);
        if (ec) {
            const auto reason = ec.message();
            fs::remove(fresh, ec);
            throw std::runtime_error(fmt::format("cannot keep {} as {}: {}", file.filename().string(),
                                                 previous.filename().string(), reason));
        }
    }
    fs::rename(fresh, file, ec);
    if (ec) {
        const auto reason = ec.message();
        if (had) fs::rename(previous, file, ec);
        fs::remove(fresh, ec);
        throw std::runtime_error(fmt::format("cannot write {}: {}", file.string(), reason));
    }
    syncFolder(file.parent_path());
}

void restorePreviousBook(const fs::path& file) {
    const auto previous = previousBook(file);
    std::error_code ec;
    if (!fs::is_regular_file(previous, ec))
        throw std::runtime_error(fmt::format("there is no version before of {}", file.filename().string()));
    const auto aside = fs::path(file).concat(".swap");
    fs::rename(file, aside, ec);
    if (ec) throw std::runtime_error(fmt::format("cannot move {}: {}", file.string(), ec.message()));
    fs::rename(previous, file, ec);
    if (ec) {
        const auto reason = ec.message();
        fs::rename(aside, file, ec);
        throw std::runtime_error(fmt::format("cannot put {} back: {}", previous.string(), reason));
    }
    fs::rename(aside, previous, ec);
    syncFolder(file.parent_path());
}

}  // namespace fcg::tour
