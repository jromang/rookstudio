#pragma once

// A Polyglot book edited by hand (#181): its entries in memory, the changes made to them, each a list of entries
// changed that is applied or taken back whole, and the book written again with the version before kept beside it
// (NAME.bin.1). A move that weighs nothing (0, "never") stays in the book: PolyglotBook leaves it out of play.

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <vector>

#include <chess.hpp>

#include "pgn_book.hpp"

namespace fcg::tour {

// Every entry of a Polyglot book, its learn field included, sorted by key, the moves of a position in the file's
// order. Throws std::runtime_error with a readable message when the file cannot be read or is no Polyglot book.
[[nodiscard]] std::vector<PolyglotEntry> readPolyglotEntries(const std::filesystem::path& file);

// One entry changed: from `before` to `after`, nullopt when it is not in the book.
struct EntryEdit {
    uint64_t key  = 0;
    uint16_t move = 0;
    std::optional<uint16_t> before;
    std::optional<uint16_t> after;
    uint32_t learn = 0;  // the entry's learn field, kept as it was read
};

// The entries of a book being edited, sorted by key; the moves of a position in the book's order, a move added after
// the others.
class EditedBook {
   public:
    EditedBook() = default;
    explicit EditedBook(std::vector<PolyglotEntry> entries);

    [[nodiscard]] const std::vector<PolyglotEntry>& entries() const noexcept { return entries_; }
    [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
    // The moves of a position, those that weigh nothing too.
    [[nodiscard]] std::span<const PolyglotEntry> at(uint64_t key) const;
    [[nodiscard]] const PolyglotEntry* find(uint64_t key, uint16_t move) const;
    // How many positions have a move.
    [[nodiscard]] std::size_t positions() const;

    // Applies `edits` in their order; takes them back, in the reverse order.
    void apply(const std::vector<EntryEdit>& edits);
    void undo(const std::vector<EntryEdit>& edits);

   private:
    void change(const std::vector<EntryEdit>& edits, bool back);
    std::vector<PolyglotEntry> entries_;
};

// The change of one move's weight (0..65535), the move added when the position does not have it; none when it has
// that weight already.
[[nodiscard]] std::vector<EntryEdit> weightEdit(const EditedBook& book, uint64_t key, uint16_t move, uint16_t weight);

// The weight "main" gives a move of a position: twice the heaviest of the others, at least its own, at most 65535 (1
// when it is alone).
[[nodiscard]] uint16_t mainWeight(std::span<const PolyglotEntry> moves, uint16_t move);

// The positions a walk reached, by their keys: an open hash set of the keys themselves (Zobrist keys are spread
// evenly), which a walk through millions of positions fills several times faster than a set of nodes.
class PositionSet {
   public:
    // Whether `key` was not in it yet.
    bool insert(uint64_t key);
    [[nodiscard]] bool count(uint64_t key) const;
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

   private:
    void grow();
    std::vector<uint64_t> slots_;  // 0: empty (the key 0 is told apart by zero_)
    std::size_t size_ = 0;
    bool zero_        = false;
};

// What a walk through the book calls for each position it reaches: the position, its entries, and their moves (NO_MOVE
// for an entry that is no legal move there).
using BookVisit =
    std::function<void(const chess::Board&, std::span<const PolyglotEntry>, const std::vector<chess::Move>&)>;
// A move not to follow: the key of its position, and the move as the format writes it.
using BookSkip = std::function<bool(uint64_t, uint16_t)>;

// The positions reached from `start` through the moves of the book, those that weigh nothing too, each position once
// (their keys); the moves `skip` says not followed. Stops early, with what it reached, when `cancel` is set.
PositionSet walkBook(const EditedBook& book, const chess::Board& start, const BookSkip& skip = {},
                     const BookVisit& visit = {}, const std::atomic<bool>* cancel = nullptr);

// The change that removes `move` from the position `at` and every position only reached through it: those that a
// walk from the start position no longer reaches without it (a position another line of the book reaches stays).
[[nodiscard]] std::vector<EntryEdit> removeBranch(const EditedBook& book, const chess::Board& at, chess::Move move,
                                                  const std::atomic<bool>* cancel = nullptr);

// The change that removes the moves `pruned` says, of the positions reached from the start position, and every
// position only reached through them.
using BookPrune = std::function<bool(const chess::Board&, const PolyglotEntry&, chess::Move)>;
[[nodiscard]] std::vector<EntryEdit> pruneBook(const EditedBook& book, const BookPrune& pruned,
                                               const std::atomic<bool>* cancel = nullptr);

// The change that merges `other` into the book: a move both have weighs the sum, at most 65535; another move is added
// with its own weight.
[[nodiscard]] std::vector<EntryEdit> mergeBook(const EditedBook& book, const std::vector<PolyglotEntry>& other);

// The change that adds each move of `line` (played from `start`) the book does not have, for both sides: weighing the
// least of the other moves of its position that weigh something, or 1 when there are none.
[[nodiscard]] std::vector<EntryEdit> addLine(const EditedBook& book, const std::vector<chess::Move>& line,
                                             chess::Board start = chess::Board());

// How many entries a change adds, removes and reweighs.
struct EditCount {
    std::size_t added = 0, removed = 0, changed = 0;
};
[[nodiscard]] EditCount countEdits(const std::vector<EntryEdit>& edits);

// The version before of a book written again: NAME.bin.1.
[[nodiscard]] std::filesystem::path previousBook(const std::filesystem::path& file);

// Writes `entries` as the book `file` (sorted by key, then by weight, the heaviest first), the book there before kept
// as previousBook(). Throws std::runtime_error with the reason: the book there is then as it was.
void writeEditedBook(const std::filesystem::path& file, std::vector<PolyglotEntry> entries);

// The version before back in place of the book, which becomes the version before: written again, it comes back.
// Throws std::runtime_error when there is none or it cannot be swapped.
void restorePreviousBook(const std::filesystem::path& file);

}  // namespace fcg::tour
