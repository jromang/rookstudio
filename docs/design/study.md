# The study layer: games, PGN and databases

`study/` is the library under the Chess space: the game model, the PGN reader and writer, and the databases. It has no
user interface (`fcg_study`, tested by `fcg-study-tests`, measured by `fcg-study-bench`).

## PGN

- `pgn_lexer` cuts PGN text into tokens without copying it.
- `pgn_reader` builds a `GameTree`: the moves, the variations, the comments before and after a move, the symbols (NAGs
  and `!` `?` glyphs), the graphics (`[%cal]`, `[%csl]`), the clocks and evaluations, and the commands it does not know,
  kept as they were. Text not in UTF-8 is read as Windows-1252.
- `pgn_writer` writes a tree back. Reading what it wrote gives the same tree, and writing what it read changes nothing
  more: a random mutation campaign of 600 000 texts and a fuzzer (`fuzz/pgn_reader.cpp`) hold it to that.

## The board and the move codes

`ScanBoard` is a board made for reading games fast: SAN parsed against it, moves played on it, and each move given a
code. The legal moves of a position are numbered in an order that only depends on the position, piece by piece; a
move's code is its rank in that order, one byte when the position has 256 legal moves or fewer (every real game), two
otherwise. Decoding a code needs no move generation: the code's piece and target are found by counting the pieces'
moves. A million random games (355 M plies, Chess960 and set-up positions among them) decode to the moves chess.hpp
plays, and the Polyglot key of each position (`zobrist.hpp`) is the one of the Polyglot books. Decoding checks no
legality: a damaged code within a position's count names a move no legal play makes (a castling without its rook, a
pawn of an edge file taking off the board), and `play()` keeps the board whole for it, a man taken from an empty square
being none and a man put on another taking it (#102); a test plays random codes from random positions and checks that
the squares, the bitboards and the count of codes still agree.

## The variants (#215)

`variant.hpp` holds the rules of Lichess's seven variants (three-check, king of the hill, racing kings, horde,
antichess, atomic, crazyhouse), with standard chess and Chess960 through the same `VariantBoard`: bitboards on
chess.hpp's attack tables, copy-make, a move legal when the position after it keeps the variant's rules. Its moves are
`chess::Move`s, a drop and antichess's promotion to a king encoded where chess.hpp makes no move, so that a game's tree
holds them unchanged. It gives the legal moves, the end and why, the draws, SAN, UCI and FEN as Lichess writes them;
the PGN reader reads a variant's game by its rules when asked (`readPgnGame(text, true)`), the writer writes its
Variant and FEN tags as Lichess does.

Checked on 2026-12-11 (AMD Ryzen 9 9950X, one thread):

- Perft: every position of python-chess's published perft files up to a million nodes a depth (the variants', 960
  Chess960 positions, 6 838 random and 19 tricky ones: 38 756 figures, 2.5 G nodes) gives the published figure.
  40 to 106 M leaves a second counted in bulk (each leaf a move made on a copy and checked), 0.9 to 6.5 M positions
  generated a second.
- Lichess's games (CC0): the first 3 MB of each variant's database of November 2026, 115 414 games and 4.6 M plies:
  none damaged, every SAN as Lichess wrote it, every end the rules see at the last move the result Lichess gave
  (76 143 games), none before it but 35 threefold repetitions left unclaimed (Lichess claims one for its players
  unless they turned that off); each game written and read back the same. Read at 9 500 (crazyhouse) to 37 000
  (antichess) games a second.
- The chess path of the PGN reader is as fast as before: 121 332 games of Lichess's January 2013 in 1.52 to 1.61 s,
  before the change 1.54 to 1.64 s (eight runs, alternated).
- In a database (part 2, see A variant's game): the same 115 414 games imported, each read back by its rules equal to
  its PGN, the database's check finding none damaged, in 23.7 s for the seven files (the test
  `variant store: Lichess's games imported`, `FCG_LICHESS_VARIANT_PGN`). The import of chess games is as fast as
  before: the reference database's 11.74 M games on 8 threads in 23.6 and 24.4 s, before the change 23.8 and 24.4 s
  (`fcg-study-bench import`, alternated, the same 2 443.9 MB written; measured on 2026-12-11 beside other work, about 17
  of the 32 threads busy, hence slower than the 15.4 s of the table below).

## Import

`importGames` reads a PGN file, plain or compressed (`.zst`, including Lichess's files made of frames after skippable
frames, `.gz`, `.zip` of `.pgn` entries, zip64 included), cut into pieces at the start of a game, read by several
workers, and given back in the file's order. The memory it holds stays bounded whatever the file's size. A game's text
is kept when it has comments, symbols or variations, or could not be read whole (damaged), its lines ended by `\n`
whatever the file's. A zip archive's directory lies within the archive: a size or a place read in a damaged one is
refused, never a buffer to make (#102). So is the size of a 2CBV's member past what its deflated data can unpack to
(deflate makes 1,032 bytes of a byte at most): a table of names is unpacked whole, up to 1 GiB, and room was made for
its size before its data was found to fall short (#119).

`importInto` adds a file's games to a database, committed every 262 144 games: a crash or a cancel keeps what was
committed, and the same file imported again adds only what is missing.

## Databases

A database is a folder:

```
Name.fcgdb/
  manifest.json   {"format":"rookstudio-database","version":1,"generation":N,"segments":[{name,games,names,source}],
                   "edits":"edits-NNNNNN.bin","players":"players-NNNNNN.bin"}
  tournament.lock held while a program writes to it (flock: released when the program ends, however it ends)
  seg-NNNNNN/     a segment, written whole and never changed:
    cols.bin      the header columns
    moves.bin     the move codes, one byte a ply
    annex.bin     what only some games have
    names.bin     the names this segment adds
    sig.bin       the games' signatures, for the searches (not in the first format's segments)
```

### Columns

`cols.bin` holds, after a 32-byte header, one column after another, each 8-byte aligned:

| Column | Bytes a game |
|---|---|
| White, Black, Event, Site, Round, Annotator, TimeControl | 4 each: a name's id |
| Date (year << 9, month << 5, day; 0 for a part not known) | 4 |
| Plies | 4 |
| White's rating, Black's rating, ECO (1 + A00..E99), flags | 2 each |
| Result | 1 |
| Key (for the duplicates) | 8 |
| Offsets in moves.bin and annex.bin | 8 each |

69 bytes a game. Names are kept once for the whole database: each segment's `names.bin` holds the names it adds, the
ids counting on from the segments before it.

### Annex

A game's annex record is a byte of the parts it has, then each part: its start position (FEN), its other tags, its
text, its clocks (zigzag differences from the clock two plies before, varints), its evaluations.

### A variant's game (#215)

A game of one of Lichess's variants keeps its variant in bits 6 to 9 of its flags (`GAME_VARIANT_MASK`, the
`Variant`'s value: 2 three-check to 8 crazyhouse; 0 for chess, Chess960 keeping `GAME_CHESS960`). Its moves are its
`chess::Move`s (variant.hpp: a drop, antichess's promotion to a king), two bytes a ply, the high one first: a
crazyhouse position may have more than 256 moves, and a drop or an explosion is none of `ScanBoard`'s codes. They are
kept, with its start position (empty for the variant's own) and its text, in an annex part of their own,
`ANNEX_VARIANT`, the last; its codes in moves.bin are none, it has no signature, and its flags have `GAME_FEN` while its
annex has no FEN part. So every reader of the chess codes leaves it out by itself (`startOf()` refuses it, its
`gameMoves()` has no ply), and those that read a game's text skip it by its flags (the searches, the tree, the
filter tree, the dossier, the opening report, the repertoires, the novelties, the game checks). `game()` reads it
whole, `importedPgn()` writes it by its rules with its Variant tag, `check()` replays it on a `VariantBoard`, the
duplicates compare its own codes; the list's filter takes a variant (`Filter::variant`).

A program that knows no variant (RookStudio 0.7.0-preview.14 and before) reads such a record as a game whose start
position was lost: damaged, without moves, its Variant tag shown with its other tags; its check says it read
differently from how it was written. It never decodes its bytes as chess's codes nor reads its text as chess (a horde
game's start has no white king, an atomic game read as chess goes wrong after its first capture). Its "Keep what can
be read" would write such games again empty: the variant's moves lost, never wrong.

### Commits

An append writes its segments, syncs them, then writes the new manifest beside the old one, syncs it and renames it
over the old one: the rename is the only commit. A database opened after a crash is the one of its last manifest;
what a commit cut short left (a segment the manifest does not name, a `.tmp` file) is removed. The tests stop a commit
at each of its steps (`setCommitFaultHook`) and check that the database reopens with all of the commit or none of it,
and goes on.

A reader holds a `Snapshot`: the segments it maps stay valid while later commits add others. The changes take the
writers' lock one after the other, for their whole length; the snapshot is published under a lock held for a moment
(the segment numbers and a compaction's leftovers too), so that `snapshot()`, which the window calls each frame, never
waits for a commit's writes and syncs (#99).

### Games replaced and deleted

A game keeps its number. `replace` writes its new version in a segment of versions (named in the manifest with
`"versions": true`: its games are no games of their own), and the manifest names an edits file (`edits-NNNNNN.bin`:
each game replaced with its version's place, and the games deleted), written and synced before the manifest that
names it, the rename of the manifest still the only commit. `setDeleted` marks games deleted, or no longer: the list
shows them only when asked (`Filter::with_deleted`), the searches and the tree leave them out. The old versions stay
in their segments until the database is compacted (see The compaction). A crash at any step of a replacement leaves the game
as it was, or as it is to be, as the tests check.

### Duplicates

A game's key is a hash of its event, site, round, players, date, start position, moves and result. An append leaves out
a game whose key the database has, or a game before it in the same append, unless asked to keep them. Two rounds of a
tournament with the same moves are two games.

### Sources

Each segment an import writes keeps the file it came from (`"source"` in its manifest entry): `Snapshot::source()` gives
a game's, also once it is replaced. The maintenance names a game's source with it ("TWIC 1672", "Lichess broadcasts
2026-10", "club.pgn"; else from its tags: "Lichess broadcast"), tells where duplicates come from, and imports a damaged
game's file again (`importInto`'s `forget`: the keys of the damaged games do not count as games the database has).

### The table of names

A player written several ways ("Lindqvist, Erik", "Lindqvist,E", "Erik Lindqvist") is one player of the database's
table of names (`players.hpp`): its name as everything shows it (FIDE's list's, or a spelling chosen), its FIDE id, its
card from FIDE's list when it was matched with it (federation, title, birth year, ratings, the list's month), and the
name ids it gathers; a name id is in one player at most. The games are not changed. The table is a file named in the
manifest (`players-NNNNNN.bin`: "RSPLAYR1", the pairs of games told apart by hand, then each player), written and
synced before the manifest that names it, the rename of the manifest still the only commit; the edits generation does
not change, so the opening tree stays valid. A snapshot holds its table (`Snapshot::players()`, never null):

- `Snapshot::shownName(id)` is the name of a name id's player, else the name as written: the game list, the opening
  tree's reference games and the sources' reports show it;
- the filters and sorts fold a name with its player's name (a word of either finds the game) and rank the spellings of
  one player together (`query.cpp`'s name index, kept for a names count and a table);
- a player's dossier (#90) finds its games by the name ids of its player (`PlayerTable::players()[p].spellings`, the
  White and Black columns of `Snapshot::rowIds()`), its identity in the player's FIDE fields; a tournament's crosstable
  (#92) counts each player of an event once, by `PlayerTable::playerOf()` of the names of its games, its rating from the
  table when the games give none.

Measured: a table of about 270 000 players (the reference database's players matched with FIDE's list) takes 15.7 MB,
made in 254 ms, written in 15 ms, read in 64 ms.

An import's new spellings join a player of the table by themselves (`joinNewSpellings`, in the import's background
job) when their games give the player's FIDE id, or write its surname and given name in full; an initial alone waits
for the user.

### Duplicates from other sources

The same game can come from two sources with its headers written otherwise (a Lichess broadcast, then TWIC): their keys
differ, so the import keeps both. `findDuplicates` puts each game in a bucket of its players (the name the table of
names gives, else its surname and first initial: `nameParts()`) and its year, sorts each bucket by start and moves, and
compares each game with the games that follow it while their moves begin with its own: one game when the moves are the
same, or those of one the start of the other's and that one unfinished ('*', a broadcast cut short), the rounds
compatible ("9" and "9.2", or one not known), no part of the dates known in both that differs, and ten moves at least
(twenty when a day is not known); two games with an address of their own (Lichess's) differ, and the pairs told apart
by hand (the table's) are left out. A group is the same moves, one shorter, or results that differ.

On the reference database (11.7 M games, 6 threads), 1.6 s: one group, a game of two rounds' numbers ("1", "1.1"). The
rules came from it: games with no moves (results only) and short prefixes matched games of other events, hundreds of
them, before the ten moves and the unfinished prefix. On the month of Lichess games, 0.03 s and no group (games of
their own addresses).

`mergeGames` makes a group's game, the fullest of each field (`fullestChoice`, or the user's choice field by field): a
name in full over an initial, the longer event, a place over an address for the site (the address kept as GameURL), the
round that says more, the date that knows more, both ratings, the ECO code, the FIDE ids, the longer moves (an annotated
game's for the same moves, its text's tags and result written again), the most clocks and evaluations, a result over
none; the other tags of every game, and a MergedFrom tag that says which game each field came from.
`Database::merge` commits the groups in one manifest: each kept game (the oldest) replaced by its merged version in a
segment of versions, the others deleted; it gives the games' states before (`GameState`: version and deleted), which
`Database::restore` puts back in one commit (Ctrl+Z).

### The check

`Database::check` reads every segment again from the disk (a new mapping) and replays every game the database reads (its
last version, not deleted): its names within the database's, its offsets within its files, its annex whole, its moves
decoded to their end, its signature made again and compared, and its key (a hash of its headers and moves) made again
from the game read and compared with the key stored. The key is what tells a byte changed in the moves or the headers. A
segment that cannot be read again counts all its games. On the reference database (11.7 M games of the first format,
without signatures), 11.4 s on 6 threads, no game damaged: the key read back is the key written; on the month of Lichess
games, 0.1 s.

### A record that does not read

A segment's header and its files' sizes are checked when it opens (#97), its games' bytes are not (#102): a record
whose offsets are out of order or past its files has no moves or no annex (`Snapshot::moves()`, `gameMoves()`), an
annex record cut short or made up gives what could be read before the damage (a count read there is never a size to
make past the bytes left), and the game reads as damaged (`Snapshot::game()`, which never throws; without its moves when
its start position is lost). A game's plies are never more than its codes' bytes (`gameMoves()`), a name id past the
names reads as no name (`rowIds()`), an edits file's counts are compared with its size without overflowing, and a
manifest that gives a segment more games than a commit writes, or games without any name, is refused. The searches,
the opening tree, a dossier and an opening report set a game's start with `startOf()`, which reads its FEN alone
(`Snapshot::startFen()`) and tells a damaged one without an exception: their threads catch none. The check tells these
games as damaged, as before, and so does the list (#119): a record that does not read whole has `GAME_DAMAGED` in its
row's flags (`Snapshot::row()`, its plies then no more than its codes' bytes) and the filter of damaged games finds it
(`Snapshot::damaged()`), both reading its annex as `game()` does without making anything of it; `numbers()` keeps the
flags as they were written, the filters and sorts that read every game reading no annex. A table of names read with
name ids past the names (a damaged file) leaves them out. A test changes a segment's offsets and annex bytes, sixty
times at random and once each kind on purpose, then lists, reads and writes every game, searches, builds and asks the
tree, makes a dossier and an opening report, and checks. libFuzzer targets do the same with what a database is made of
(`fuzz/segment.cpp`, `edits.cpp`, `players.cpp`: changes applied to sound files made from games of our own, then every
game read, the list, a search, a dossier and the check, the list saying a game damaged as it reads) and with what the
store imports (`import.cpp`: PGN, plain or compressed; `chessbase.cpp`: a CBV or 2CBV archive; `chessbase_files.cpp`: a
CBH database in its own files; `chessbase_enciphered.cpp`: a .cbz or a .2cbz with its password, #119).

### The compaction

Games deleted and versions replaced keep their room in the files. `Database::compact` writes again the segments that
hold a replaced game or a deleted one not emptied yet, each game in its place: its last version's record copied (a
deleted game's headers alone, an empty game); the segments of versions become segments of their names only (0 games),
since the name ids after them count them. The numbers, the names, the keys and the deleted games do not change, nor
the edits generation: the opening tree stays valid. The new segments are written from the snapshot of when it starts,
without the writers' lock; the commit takes it, rereads the manifest (segments added meanwhile kept) and stops when a
game was replaced or deleted meanwhile. The old files are kept until the database is closed (`undoCompaction()` puts
the manifest before back while nothing was committed after); one segment at a time, each step commits and removes its
old files at once, needing the room of one segment. The tests stop it at each of its steps: the database reopens with
the games as they were, compacted or not.

### Views

A view is the list of a snapshot's game ids that pass a filter, in the order of a column: the game list pages through
it with no query per page. A filter folds each name once (letter case and Latin accents left out) into a bit for each
word it looks for, then checks each game in a few operations on its columns, on all cores. A sort reads one column,
names by their rank in alphabetical order, and sorts it four bytes at a time (stable; descending without reversing
the games of one key).

## FIDE's rating list

FIDE's combined list (players_list_foa.txt in players_list.zip): a header naming its columns, then a line of fixed
columns a player. `prepareFideList` finds each column by its name in the header (a list whose columns differ is refused:
`FideFormatError`), reads the lines (a value of the other titles longer than its column pushes the columns after it: 3
lines of the list of November 2026), and writes RookStudio's file: a header, the federations, 24 bytes a player sorted
by FIDE id (id, the place of its name, birth year, three ratings, federation, title, woman, inactive, and since #92 the
K of each rating, a crosstable's rating change reading them; a file of the first version, 20 bytes a player, is read,
its K not known), the names, and two indexes of the players by surname and by its skeleton (`nameSkeleton`: Kowalenko
and Kovalenko alike), searched by halves. `analyseNames` (`names.hpp`) groups a database's spellings (the table's
players, the FIDE ids their games give, then surname and given name, an initial joining the one name that starts with
it) and matches each group with the list: a single player of that surname whose given name fits (its transliterations
when the games' ratings are within 150 of the player's; an initial alone needs a rating within 200), never a player born
after the games or less than five years before them, nor a name of one word on either side; several are left to confirm,
the nearest to the games' ratings first.

Measured on the list of November 2026 (downloaded once, on this machine only): 1 960 520 players, 800 241 rated
(standard 573 475, rapid 486 148, blitz 321 078); read in 3.1 s, 476 MB at most, into 89.3 MB; a lookup by surname 10
to 50 µs. The reference database's spellings (about 480 000) matched in 19 s (about 270 000 players at once, 33 000 to
confirm); the month of Lichess games' 4 879 accounts are names of one word, all kept as they are.

## Signatures

`sig.bin` holds 24 bytes a game: for each pawn's home square, the first ply after which its pawn is gone (255: still
there, or gone after ply 254), the material at the end (4 bits a count), and whether a pawn was promoted. A pawn never
comes back to its home square, and a side's pawns and men all told only go down (each kind too, without promotions):
the pawns a position has on and off their squares bound the plies at which a game can reach it, and its material
whether the game ever has as much. The importer makes the signatures as it reads the moves (4 % more time, 282 MB for
11.7 M games); a game added without one gets it from its codes. A database made before them has none, and its games
are searched by replaying them whole.

## Searches

`Search` looks through a snapshot's games on every core, a thread taking 4 096 games at a time, its hits in the order
of the games as they come; a cancel stops it between two games. The first three queries:

- a position exactly (men, side to move, castling rights, en passant): the signature's plies, then a replay up to them;
- material: counts within bounds, for a number of plies in a row (an exchange under way is not a material);
- a pattern: men on squares, empty squares, and a side's pawns exactly those given.

The tests compare each with a replay of every ply of every game, signatures unused.

### Patterns of the language, routes and structures (#89)

The search panel's advanced searches are queries of the same `Search`, each game replayed when its signature cannot
leave it out:

- a pattern of the language (`patterns.hpp`, `RelationQuery`): its first position's conditions, then a line of steps;
- a man's route (`ManoeuvreQuery`): a man of a kind going from its first square to the next, then on to each in turn,
  the same man or any of its kind, other moves of its side between or not, within so many moves, from anywhere or once
  a game reaches a position (the position search first);
- a pawn structure (`StructureQuery`): the pawns of both sides or of one, exactly or one or two pawns away, the colours
  reversed too, held so many plies in a row.

**The language** is our own with CQL's words, read from a text and written back to it (`readPattern`, `writePattern`):
men in FEN letters with squares (`Nf3`, `[qr]`, `p[a-h7]`, `_f6`), `attacks`, `defends`, `pin from … through … to`,
`en prise`, `passed`, `check`, `mate`, `stalemate`, `wtm`, `btm`, `not`, `or`, `only P`, `piece $n in N` for a name
(two names, two men), `line -->` for steps a ply after another (`move from … to … capture … promote …` and what holds
after it, or a position; `.{m,n}` for plies of anything before a step). A text that does not read gives its first
error with its line, the word it stops at and the word of the language it looks like (Damerau–Levenshtein, one letter
off for a short word, two for a longer); a word of CQL that the language does not read is told as such. A pattern read
is put in the order it is written in (`canonicalize`), so that reading what was written gives the same pattern: the
search panel's builder edits a `Pattern` and writes its text, the text read gives the builder its rows.
`contradiction()` finds two conditions of the first position that cannot both hold (a man on a square and the square
empty, both sides to move, mate and not check), told before any search.

`PatternMatcher` evaluates on the `ScanBoard` of each ply: the conditions without names first, the cheapest first (the
side to move, men on squares, then attacks, pins, en prise; mate and stalemate only at a game's last position, where
`ScanBoard::hasLegalMove()` tells them), then every binding of the names to their men. A line keeps the first
positions that fit with their bindings and the game's moves, then follows each in order, the names' men followed
through the moves (taken: gone). The men a pattern needs on their squares give the signature window of the men's
patterns (`patternWindow`). A route follows the men that set off along it; it gathers where the man went next and the
routes that part from it after its first move, each once a game. A structure is a distance a side (the larger of the
pawns missing and the pawns added: a pawn on another square is one), summed for both sides, the reversed colours the
board turned and the sides swapped; the signature bounds it at each ply from below (a pawn of the structure on its
starting square gone, a starting square it leaves empty still held, the end's pawns), so that only the plies it can
hold are replayed. Its statistics: the games held exactly, the ECO codes, the variants one pawn away with their
results.

A search gathers these numbers part by part (`SearchStats`), gives its hits as they come, in order (`hitsFrom`: the
list shows the first games found while the search goes on), and a search cancelled is resumed from the parts it
searched whole (`Search(…, resume)`). The tests compare every search, the statistics too, with a brute force written
apart, square by square on chess.hpp's boards and legal moves, signatures unused, over random games and games of our
own that hold each pattern; and a search cancelled then resumed with a whole one. The reader's tests read every word
and every error, and 20 000 texts mutated at random: none breaks it, and each one that reads is written and read back
the same.

## Files and tournaments as databases

`LinkedDatabase` keeps a PGN file, or a tournament of the Engines space, as a database in the program's cache
(`<cache>/<key>.fcgdb`, beside a note of what was read, `<key>.json`), for the list, the searches and the tree to work
on them. A refresh reads what was appended since: a plain PGN file's new bytes, its whole games only (one still being
written waits for its end), or a tournament's newly counted games, in the order they finished, each with the text it
counts with (a result set by hand). What was read is read again from the start when it changed: the first or the
last bytes read of a file differ, a compressed file changed at all, a tournament's game was voided or its result set,
or the database holds another count of games than the note (a commit the note did not follow).

Read again from the start, the database is emptied in one commit (`Database::clear()`: no segment, edits nor table of
names, the generation going on) rather than removed and made again (#100): the refresh runs on a thread of its own
while the window copies the database's pointer, takes its snapshots and reads the files they map. `database()` is
always the same `Database`; a snapshot taken before keeps reading its games, whose segments' files go once no snapshot
holds them (at a later commit, or when the database is closed; a reader still mapping them at closing leaves them to
the next opening, which removes the segments its manifest does not name). The generation going on, what the window
keeps by database and generation (its views, the tree, the facts shown) is made again for the new games.

## Opening tree

`buildTree` makes a database's opening tree and `Tree` reads it: for a position, the games that reach it in their first
60 plies (a build option), the moves they play from it and how those games ended. A game counts once in a position,
where it reaches it first, with the move it plays from there.

### What is kept

Sorted by their moves, games make a trie: the games that open with the same moves follow one another, so the games
that reach a position by one move order are a run of that order. A position two games or more reach is kept with its
runs: one for each move order several games share, one for each game that reaches it by an order of its own (a
transposition, also when only such games reach it). A position a single game reaches is not kept: the runs of the
position before tell which game played the move that leads there. A position of 256 games or more keeps its moves'
numbers (games, results, ratings, latest date); the others count their games when asked, 255 at most.

```
Name.fcgdb/
  tree.json       {"format":"rookstudio-tree","version":1,"folder":"tree-NNNNNN","games":N,"plies":60,...}
  tree-NNNNNN/    order.bin    the games' ids in the order of their moves (4 bytes a game)
                  keys.bin     the kept positions' Polyglot keys, sorted (8 bytes a position)
                  index.bin    where every 32nd position's record starts
                  records.bin  a position's games, its runs (first game, length, depth), its moves' numbers if popular
```

### The build

1. The games sorted by their move codes (one byte a ply, so the order of a trie), and how many codes each shares with
   the game before it.
2. Every game replayed along that order from the board of the game before, where the two part: the positions games
   share by the same moves, and their runs.
3. The positions a game reaches by moves of its own: whether another game reaches them too is only known once all are
   counted, so they are gathered and sorted by key, in passes over parts of the keys that fit in the memory given
   (2 GB by default), each pass replaying the games.
4. The records written in key order into `tree-NNNNNN.tmp`, synced, renamed, then named in `tree.json`, whose
   replacement is the commit. The tree before is removed (on Windows, by a later build if it is still mapped).

The tests compare every answer with a recount that replays each game (transpositions, repetitions, duplicates, games
of their own start), and builds in one pass and in many, on one thread and on several, give the same files.

### Novelties

`novelty` walks a line from the start: a kept position is reached by two games or more; past the last one, the runs
of the position before give the single game that played the line's move, followed while the line is its moves. The
first position no game is seen to reach is the novelty. A position a single game reaches by other moves than the
line's is not seen: the position search (#15) confirms a novelty before a comment states it. Among random lines that
cross many move orders, a fifth of the novelties came earlier than a recount for that reason.

### Left out, measured

- A Bloom filter over positions a single game reaches, for an instant novelty mark: the reference database has 395 M
  of them within 60 plies, 0.5 GB at 1 % of false answers, as much as the tree itself.
- Delta generations for the games added after a build: a whole build of the 11.7 M games takes 16 s (29 s on 8
  threads), a smaller database seconds. Until a new build is done, the tree answers for the games it covers
  (`Tree::games()`).

## Repertoire

A repertoire is a game and its variations (a PGN the Board page edits like any game), the lines of one colour.
`Repertoire` finds its positions by their Polyglot keys, so that two move orders that reach one position give it the
moves of both, and keeps where its lines first reach each one: a move marked in the opening tree is added there
(`addMove`), whatever order the board came by.

`coverage` follows its moves from the start and, at each position where the opponent moves, weighs the moves the
databases' games played there (their trees summed, `treeMoves`): those it answers, and those played often enough (10
games and 2 % of the position's, by default) that it does not, its gaps. The end of a line after the opponent's move
is a gap when the games go on from there; after one of its own moves, it is where its owner stopped preparing, unless a
depth is asked for. Its own choices count alike, the opponent's moves as often as the games played them: how often a
game along the repertoire comes to each gap, by which the gaps are listed.

Measured on the reference database's tree: a White repertoire of 84 positions, covering 57.9 % of the games along it,
42 gaps, in 137 ms the first time (the tree's pages read from the disk) and 0.4 ms after.

## A player's dossier (#90)

`makeDossier` (`dossier.hpp`) gathers a player's games from several databases at once, made again each time it is
opened: nothing of it is kept. `findSubject` finds their name ids in a snapshot through its table of names: the
spellings of the player with their FIDE id, of the players and the names written as their name (case and accents
aside); a player of that name with another FIDE id is a namesake, whose games count only when they give the subject's
FIDE id. Every game of each snapshot is then read for its two name ids (a byte a name id says whether it is theirs, on
the machine's threads, 16 384 games at a time), and each of theirs is replayed once, up to its 60th ply: a game that
gives another FIDE id for their side is a namesake's, one played before they were five is too; its opening is the last
named position of its first 40 plies (Lichess's chess-openings, keyed by Polyglot keys: `OpeningNames`), its pawns at
the 40th ply are its structure, and each position of its first 60 plies where it first comes, with the move it played
there, goes into the dossier's own tree, a vector sorted by key for each colour: the Tree tab's source of their games
alone, and the moves the repertoires' coverage reads (`Dossier::moves`), with no database tree needed. What they say
(`dossierFigures`): lines by ECO code, each named by the code's shortest line; results against stronger and weaker
opponents (both Elo known); the mean of their Elo in each year, their classical games when the year has some; the
structures their caller names (the GUI passes the assistant's formations), whose and with which colour. A Lichess
account's database is a source of its own (`online`), each figure of one part or of both.

The window's side (`gui/src/dossier.hpp`) finds who the player is (the tables' FIDE identity, else FIDE's rating list:
one player of that name is theirs, several are a question, the nearest to their games' ratings first), writes a choice
kept in the tables (`withPlayer`: a namesake chosen, a Lichess account linked, the table's second version keeping the
account), reads the reviews the profile keeps for their games (each game's review key made from its codes, without its
PGN) and measures the user's repertoires against them, as #52 did.

Measured on 2026-11-23 on the reference database (11.7 M games, 561 343 names), at the lowest priority beside other work
that kept about 28 of the 32 threads busy (`fcg-study-bench dossier`), for the players with the most games, by rank:

| Player | Games | Their spellings | Their games, 32 threads | 4 threads | 1 thread | Figures |
|---|---|---|---|---|---|---|
| rank 1 | 11 552 | 14 ms | 116 ms | 45 ms | 84 ms | 0.3 ms |
| rank 10 | 6 482 | 12 ms | 86 ms | 60 ms | 160 ms | 1.4 ms |
| rank 100 | 4 014 | 13 ms | 36 ms | 44 ms | 114 ms | 1.1 ms |
| rank 1 000 | 1 740 | 13 ms | 20 ms | 31 ms | 104 ms | 0.6 ms |

The scan of every game's players takes most of it (about 80 ms on one thread for 11.7 M games), the replay of theirs
the rest; the threads help little on a busy machine. The tree of their games holds up to 374 205 positions (the player
of rank 10, 6 482 games); the bench's process held 76 MB after its twelve dossiers. The mockup expected a few seconds:
a tenth of a second, the reviews and the repertoires' gaps added in the program (a few milliseconds more each).

## A tournament's crosstable (#92)

`listTournaments` (`crosstable.hpp`) lists a database's tournaments: the event names written (a bit a name, on the
machine's threads) read once into keys (folded, their years and punctuation left out: "Autumn Open 2026" and "Autumn
Open" are one event), each game counted into the group of its event and year (the group of the last game asked first:
a tournament's games come one after another), an event's games without a date joined to its only year and a group of
December to one of January following it within a month joined to it, then each group's game numbers gathered in one
array and the groups read on the machine's threads. A group's sites are told apart when their players are (a site joins
another through a player of both: two events of one name in two places), its games that came twice counted once (the
same players' surnames and initials with the same colours, rounds and dates that can be one, and their rounds told or
their lengths the same; a pair's games by the hundred, online or an engines' match, compared with their sixteen
neighbours only), its players read through the table of names. A group is a tournament with three players or more and
its rounds told (or each having met each): online games are none. `tournamentShape` guesses its system from how often
its pairs met: nine pairs in ten or more, a round robin of the cycles most pairs met; half of them in as many rounds as a
round robin needs, one with games missing (not sure); fewer rounds than a round robin needs, a Swiss; games of one pair
within one round, a knockout; games that give teams, a team event. What a Swiss expects: in each round, half its players
between their first round and their last.

`makeCrosstable` computes a crosstable from players and games of its own (a database's from `tournamentInput`, a
broadcast's from the window's games followed): each player's games and rounds (a Swiss's rounds without a game read as a
bye when one player alone of an odd field misses it, as a game missing when two who never met miss it, as an absence
not known otherwise; two names of one player found first, so that the second's first round is no bye), the points, the
tie-breaks of C.07 (2026) with its rules for unplayed rounds (article 16: the scores adjusted for the opponents, the
dummy of the player's own score capped, a voluntary unplayed round cut first), the direct encounter applied to each tie
and again to the smaller ties it leaves (6.2; in a Swiss, one alone at the top whatever the missing games give, 6.3),
the performance (C.07 10.2 with FIDE's table of B.02 8.1.1) and the rating change (B.02 8.3: the table of 8.1.2, the 400
points' rule below 2650 since October 2025, K from FIDE's list, now kept in its file, when the player is matched with it,
else its rules). A result not in the data is counted "?" in what reads it.

Measured on 2026-11-23 on the reference database (11.7 M games, 561 343 names), at the lowest priority beside other work
that kept about 20 of the 32 threads busy (`fcg-study-bench crosstables`): its 89 934 tournaments listed in 0.63 s on 32
threads, 1.2 s on 4, 2.9 s on one; 662 424 games in none (online games, games without an event). They are 22 015 round
robins, 2 175 double ones and 94 of more cycles, 64 131 Swiss tournaments, 1 519 knockouts; 1 998 have a system not
sure, 48 474 games missing (opens whose top boards alone were kept, mostly), 569 games come twice. Its largest Swiss, 968
players over 11 rounds, 3 933 of 3 948 games: found in 76 ms (every game's event read), read in 3.2 ms, computed in 3.9
ms; its largest round robin, a double one of 22 players, 462 games: 78 ms, 0.2 ms and 0.3 ms. The bench's process held
100 MB after the first list (the list of 89 934 tournaments some 25 MB of it). The first measure listed them in 1.7 s on
32 threads and 13 s on one: the tournaments' last years were looked for among all the groups, for each, and each thread
kept its names' keys of its own; both done once now. The mockup expected a few milliseconds ("it is a sort"): so they
are for a database of a few thousand games, a large one's list is made in the background with its progress (R18).

## Team events and knockouts (#164)

Both are read from the games' headers by `tournamentInput` (`readEventHeaders`): the teams of WhiteTeam and BlackTeam
(their spellings folded together), the board of Board, else the round's ("5.2"), the round's numbers after the first
("3.1.3"), the first period of TimeControl, the word "armageddon" in the event or the round, and for a knockout the
sides' clocks after their first moves (the game read whole, only when its system is a knockout).

`makeTeamTable`: a match is the games of two teams in a round (a round not known: their date), its first team the one
with White on its first board; a match is decided when every result is known or the lead is larger than the games
missing. A board told over the round ("3.5" to "3.8" for a second match of four) is counted from the match's first when
its lowest is past the match's number of games; a game without a board takes the first board left. The standings follow
the match points (2, 1, 0), then the board points, then the teams' Sonneborn-Berger (the sum of each opponent's match
points times the board points scored against it, the Olympiad's rule without its cut), the point decided by the user
(M32, point 9); a tie left shares its places. Each board's players carry FIDE's performance over their games there
against rated opponents. A game without two teams is left out and said.

`makeKnockout`: a match is the games of two players in a round, ordered by the round's other numbers, their date and
their place. Its parts: an armageddon (the word, or White's first clock half a minute and a tenth above Black's), each
time control met, else the main games and a sub-round's (a round with more numbers than the match's first games); an
armageddon last. The player through: the first part whose score is not level, else Black of an armageddon drawn, else
the one of the two who plays a later round (the score not saying, or saying the other while only one plays on). A
player whose first match comes after the first round has a bye in the rounds before; so has a player against a bye's
name. The bracket's order: the last round as its games came, each round before it after the matches it leads to.

Checked by hand on 2026-12-14 on a knockout of the reference database (some two hundred players over eight rounds,
"r.g" rounds without time controls): its seeds' byes in the first round, the bracket ordered round after round as the
players met, each match's games in one part; the crosstable opened at once. The reading of a knockout whose games repeat
one Round ("1" for a whole match) between the same colours is the duplicates' rule's: such games read as one game come
twice, as before.

## An opening report (#91)

`makeOpeningReport` (`opening_report.hpp`) makes a position's report from the databases' opening trees and their games,
section by section, each told to the caller once made. The moves: each tree's answer at the position, added move by move
(a position fewer than two games of a database reach, or one past its tree's plies, searched for in its games, as the
reference games do). The main lines: the most played moves, each followed by the most played move after it while that
keeps a fifth of the line's first move's games and ten games, up to the trees' plies. Then the position's games, read in
one pass through the trees' runs (`Tree::visitAt`, without their moves read nor all of them held): each one's rating and
date for the key games (the strongest by the players' mean rating, the most recent of 2500 and more), its players for
the user's games (Settings › Your names), and an even sample of at most 20 000 replayed on the machine's threads: its pawns
twenty plies after a position of move 10 (move 20; ten moves on for a later one) named by the caller (the assistant's
formations), each side's pawn pushes and its pieces' routes (a man followed from its square as the Manoeuvre search
follows it, castling and a capture ending a route) in the thirty plies after it. A side's plans: a push, or two in a row
when most of its games play both, a route of one move, or of two when most of its games go on, played in a tenth of the
games or more; three for each side, a man or a square in one plan only; a pawn plan named by the caller (the assistant's
facts: the minority attack, a lever's break, the pawn storm, space) when more than half of an even sample of 64 of its
games get that name for their pushes. Nothing of this from fewer than 50 games. The novelties: along the main lines, the
moves played two to 20 000 times whose games (those that reach the position after them, by any move order, through the
trees) begin in the last five years of the position's games; a novelty near the trees' horizon (twelve plies or less
from it) is searched for in every game, a game four plies late having reached it before; and the user's latest games
through the position followed until a move no other game of the trees plays after it, confirmed by a search of the
position as the Tree tab confirms a novelty. The first game of the novelty repeated most is a key game.

Measured on 2026-11-24 on the reference database (11.7 M games, its tree of 15.0 M positions over 60 plies), at the
lowest priority beside other work that kept about 27 of the 32 threads busy (`fcg-study-bench opening-report`):

| Position | Games | 32 threads | 4 threads | 1 thread |
|---|---|---|---|---|
| After 1.e4 | 5 873 528 | 0.83 s | 0.80 s | 0.86 s |
| A Ruy Lopez, closed (9…Be7) | 107 404 | 44 ms | 53 ms | 81 ms |
| A Najdorf (5…a6) | 291 273 | 98 ms | 108 ms | 117 ms |
| The exchange QGD after 10…Nf8 (the mockup's) | 10 404 | 14 ms | 19 ms | 37 ms |

Each line: the moves and the main lines in under 1 ms once the tree is read from the disk (117 ms the first time), the
structures and plans (20 000 games replayed, 10 404 for the mockup's position) in 11 to 87 ms, the reading of the
5 873 528 games of 1.e4 taking the rest of its 0.8 s, the novelties in 2 to 45 ms. A rare position, followed down a
Najdorf's main line until fewer than 50 games reach it, has its moves and games without structures nor plans (see the
bench's log). A position search of the database, what confirms the user's game that left the databases, takes 1.7 s on
32 threads, 9.2 s on 4 and 35 s on one: the first measure confirmed every novelty so and took 1.7 s, 9.2 s and 35 s for
each position whatever its size; the trees hold every game that reaches a position within their 60 plies, so a novelty's
first year is now taken from them, the search kept for the user's game and the positions near the horizon. The mockup
expected a few seconds.

The summary written by the assistant's model on this machine's processor (an AMD Ryzen 9 9950X busy with other work,
the lowest priority, the model `commentary-v11-Q4_K_M.gguf` on the CPU, a database of 60 000 games of a Lichess month
with invented names, the Italian after 3…Bc5): the model loaded in 1.0 s, a summary of four passages in 40 s, six
requests of 6.7 s each (two passages written twice, one refused twice and the templates' standing); written again
(*Rewrite*), 40 s. The checker refused numbers in words ("three", "sixty-four") and a figure told of another plan; it
first refused a true sentence whose figure came before the plan it was of ("in 78% the knight goes from g8 to f6"): the
figure is now read with its clause. The templates' version takes under a millisecond.

## Beside the tournaments

A thread that calls `enterBackground()` runs at the lowest priority (a niceness of 19 on Linux, the lowest thread
priority on Windows, the utility class on macOS), and so does every thread the library starts from it: the import's
readers and workers, the opening tree's, the searches', the lists'. The window starts the study's long work from such a
thread, so that the engines of a running tournament, processes of their own, keep the machine first.

## The themes of the games (#162)

`classifyGame` (`themes.hpp`) finds eighteen themes in a game from its moves alone, replayed once on the databases' board
(`scan_board.hpp`): each position's men counted, its pawns read for the formations (the commentary's Carlsbad, Maroczy,
hedgehog and isolani, written again on bitboards: `commentary/` is above `study/`), the pieces around each king attacked
(the attack sets of chess.hpp), the castlings played; then the material at each position read back for the sacrifices
and gambits. Each rule holds for some plies in a row inside a window of plies (`theme_rule`), and is said in one
sentence by the window (`gui/src/theme_labels.cpp`), the numbers the same. Kept beside the database as its table of
names is: `themes-NNNNNN.bin` (8 bytes a game: White's themes, Black's, and a bit "looked at"; the versions of the games
replaced when they were looked at) and the user's tree, `own-themes-NNNNNN.json`, both named in the manifest and
committed with it (`Database::setFoundThemes`, `setOwnThemes`), left out by `clear()`. A game is looked at again when its
version changed (a replace, an undo, a compaction), when it was not yet (an import), and every game when `THEME_RULES`
changed. `ThemeFinder` runs on threads of its own at the lowest priority, its work readable as it goes, and commits once
at its end (or when cancelled, what it found).

Measured on 2026-12-14 on the Lichess month of January 2013 (CC0, 121 332 games), beside other work that kept the
machine's load near 22 of its 32 threads (`fcg-study-bench themes`): 165 000 games a second on one thread (0.73 s),
562 000 on 4 (140 000 a thread); a database of 5 million games takes about half a minute of one core. The share of each
theme there (amateur games, mostly blitz): the attack on the king 3.2 %, opposite castling 11.7 %, a winning sacrifice
6.1 %, a gambit 5.0 %, the isolated d-pawn 1.8 %, Carlsbad 2.0 %, Maroczy 0.33 %, the hedgehog 8 games, the minority
attack 0.31 %, the bishop pair 17.3 %, opposite-coloured bishops 9.9 %, a fianchetto 29.5 %, an open centre 12.8 %, a
closed one 4.0 %, a middlegame without queens 9.3 %, rook, minor-piece and pawn endgames 7.9, 4.5 and 4.3 %. The side
that had the attack on the king scored 75 %, the bishop pair 58 %, a gambit 43 % (White 52.8 %). The first rules found
the blunders of these games as well: a sacrifice was any capture or check its side stayed two pawns behind after and won
the game (17.6 %), a gambit any pawn or two behind in the first ten moves (17.2 %), the isolated d-pawn any d-pawn without
a c- or e-pawn (9.5 %), a middlegame without queens any one with the pieces left (17.8 %); a sacrifice now needs a check
within two of its side's moves and the game won within twenty, a gambit a pawn pushed and taken at once, the isolani
the commentary's (d4 against no d-pawn), the queenless middlegame the material even.

## A database's texts (#163)

An introduction, articles and surveys kept with the games (`db_texts.hpp`): a Markdown file each in the database's
folder, `texts/<id>.md`, its pictures beside it, and `texts/texts.json` for their order, titles and which one is the
introduction. They are not named in the manifest: a text is written whole (a temporary file renamed over it, never in
place) and its index after it, so that a version's hard links (`linkFolder`) keep the texts as they were, a backup
(`zipFolder`) and a copy of the folder carry them, and `load()`'s tidying, which removes only the store's own leftovers
(`seg-`, `edits-`, `players-`, `themes-`, `own-themes-`, top-level `.tmp`), never sees them. `readTexts()` is lenient: a
file the index does not name (copied by hand, or a save cut short before its index) is listed after the others, an
entry whose file is gone left out. The Markdown has three tokens of the program's own: `[diagram FEN]` on a line of its
own, the comments' game link `[%rs game "label" "database" number "White" "Black" "date" "round" ply]`, found again by
its number then by its headers (a game deleted or whose headers changed reads "game removed"), and
`[%rs position "label" "FEN"]`. In PGN, the introduction is the comment of a first game without moves (`introductionPgn`,
its lines as they are, a `}` written `)`); since the reader joins a comment's lines, `pgnIntroduction()` reads the
file's first game with the lexer, its comment as written, and offers it when it is long (160 characters, or a heading or
a diagram in it).

## Benchmark

`fcg-study-bench` measures the store on real files. It is built with `-DFCG_STUDY_BENCH=ON` and never runs in the CI:
the files are large, and some are not ours to share.

```sh
cmake -B build -DFCG_STUDY_BENCH=ON && cmake --build build --target fcg-study-bench
build/fcg-study-bench import <games> <database> [--threads N]   # a database that does not exist is made
build/fcg-study-bench query <database>                         # open, first rows, sorts, filters
build/fcg-study-bench decode <database>                        # every game replayed from its codes
build/fcg-study-bench crash <games> <database> [--kills N]     # imports killed (SIGKILL) at random moments
build/fcg-study-bench tree <database> [--plies N] [--memory MB] # the opening tree built, then asked
build/fcg-study-bench search <database>                        # positions, material, patterns, a cancel
build/fcg-study-bench advanced <database>                      # patterns of the language, lines, routes, structures
build/fcg-study-bench evals <lichess_db_eval.jsonl.zst> <folder> [--min-men N]  # Lichess's evaluations kept offline
build/fcg-study-bench evals-lookup <folder>                    # their lookups again, cold then warm
build/fcg-study-bench maintenance <database>                   # its check, duplicates and players' names, timed
build/fcg-study-bench compact <database>                       # compacted in place: work on a copy
build/fcg-study-bench fide <players_list.zip> <list.bin>       # FIDE's list read into RookStudio's file
build/fcg-study-bench fide-names <database> <list.bin>         # the database's players matched with the list
build/fcg-study-bench merge <database> [N]                     # N games of 80 moves or more merged into another
build/fcg-study-bench themes <database> [--threads N]          # the themes of every game found, the share of each
build/fcg-study-bench maia <network.pb.gz> <games.pgn> BAND [N] # a Maia network's moves against the moves played
```

### Results

Measured on 2026-11-17 on an AMD Ryzen 9 9950X (16 cores, 32 threads), an NVMe disk, Linux. The reference database is
a PGN export of a commercial database of 11 741 260 games (8.1 GB), kept on that machine only; the month of Lichess
games is January 2013 (CC0, `lichess_db_standard_rated_2013-01.pgn.zst`, 121 332 games).

| Measure | Threshold | Result |
|---|---|---|
| Decoding, one core | ≥ 25 M plies/s | 36.6 M plies/s (920 M plies of 11.7 M games in 25 s); 617 M plies/s on 32 threads |
| Import of 12 M games, 8 cores | ≤ 6 min | 15.4 s with the file in the page cache, 20.8 s read from the disk (534 MB/s) |
| First rows (open, view of all, 50 rows) | ≤ 150 ms | 17 ms |
| Sort of 11.7 M games | ≤ 1 s | 75 to 255 ms (the first sort by a name ranks the names) |
| Filters | — | 5 to 14 ms |
| Imports killed (SIGKILL) at 1 000 random moments | the database always reopens | always reopened, every game replayed, nothing left over; then an import not killed has every game |
| Opening tree, warm | ≤ 5 ms | 1 µs median, 0.07 ms at most (20 000 positions of random games within 30 plies, and the most played line to 40 plies) |
| Opening tree, built | — | 15.7 s on 32 threads, 28.5 s on 8 (8 passes); 1.7 GB of its own at most; 537 MB on disk |
| Position search | ≤ 1 s | 13 to 26 ms median by depth, 0.2 s at most; on 8 threads 27 to 61 ms, 0.6 s at most (240 positions of random games); without the signatures 1.3 s (3.3 s on 8) |
| Material and pattern search | ≤ 4 s | material 0.3 to 0.7 s, patterns 0.25 to 1.34 s (every game replayed whole); on 8 threads 0.6 to 3.5 s |
| A search cancelled | ≤ 50 ms | 0.2 ms |
| A tournament beside an import | no loss on time | with the import's place among the tasks (#13) |
| Pattern of the language, sequence, route, structure (#89) | — | see below: 0.5 to 5.3 s on 32 threads, 1.7 to 13.4 s on 8 |

- On disk, the 11.7 M games take 2.16 GB (184 bytes a game); the commercial program's own files take 12.15 GB.
- Memory, opened: the list of all games holds 124 MB of the process's own memory, at most 359 MB after a sort; the
  pages of the mapped files count besides, and the system takes them back when it needs them. To do with the game
  list (#13): a list of all games needs no ids, and four-byte ids would halve a sorted one.
- Memory, importing: at most 1.5 GB on 8 threads, 1.95 GB on 32 (14.4 s); commits of 131 072 games instead of
  262 144 save 240 MB and double the segments.
- The Lichess month: 0.4 s, 38.5 MB on disk, 5 470 names.
- The opening tree keeps 15.01 M positions of the 11.7 M games (60 plies): 5.1 M that games share by the same moves
  (1.55 M of them by several orders), 9.9 M that only games' own moves share. Followed to 40 plies it keeps 14.77 M,
  to 80 plies 15.05 M; what grows is the work of the build (258 M, 446 M, 578 M positions of single games' moves).
- The advanced searches (#89), measured on 2026-11-23 on the reference database (11.7 M games, its signatures) at the
  lowest priority, beside other work that kept about 22 of the 32 threads busy (`fcg-study-bench advanced`): each
  search to its end, every game that its signature does not leave out replayed.

  | Search | Games | 32 threads | 8 threads |
  |---|---|---|---|
  | Knight fork (a name, two attacks, Black to move) | 582 105 | 2.8 s | 7.0 s |
  | Pin on the king | 4 537 020 | 2.3 s | 6.2 s |
  | Back-rank mate | 102 063 | 1.8 s | 4.9 s |
  | Queen's double attack (two names, a defence denied) | 771 422 | 4.9 s | 13.2 s |
  | Sacrifice on h7 (seven men on squares, then three moves) | 2 048 | 1.6 s | 4.1 s |
  | Protected passed pawn | 2 204 424 | 3.3 s | 9.0 s |
  | A line: a bishop takes and is taken (every ply a first position) | 7 168 631 | 5.3 s | 13.4 s |
  | A line: a check, then mate within 3 plies | 495 410 | 2.5 s | 7.1 s |
  | Route Nb1-d2-f1-g3, in 15 moves | 164 003 | 1.8 s | 5.0 s |
  | Route Ra1-a3-h3 | 5 523 | 1.8 s | 5.0 s |
  | Carlsbad structure, exactly, 6 plies | 58 253 | 0.55 s | 1.7 s |
  | Carlsbad structure, one pawn away | 213 043 | 0.80 s | 2.2 s |
  | Carlsbad structure, two pawns away | 1 012 437 | 1.0 s | 3.0 s |
  | Carlsbad structure, one pawn away, reversed too | 381 691 | 1.1 s | 3.0 s |

  The mockup expected 4.1 s for a fork, 6.8 s for a sequence, 3.2 s for a route and 2.1 s for a structure on 1.28 M
  games: here 2.8, 1.6, 1.8 and 0.55 s on 11.7 M games and 32 busy threads, about a ninth of that on 1.28 M games. The
  same games are found without the signatures (the database of the first format): the fork as fast (its men can be
  anywhere), the sacrifice on h7 in 2.3 s instead of 1.6, the Carlsbad structure exactly in 2.0 s instead of 0.55
  (3.6 times). A search cancelled after 300 ms stopped in 0.6 ms, 1.3 M games kept; the rest, resumed, in 2.2 s.
  In the program, on a test database of 10.4 M games (the month of Lichess games, its players renamed with invented
  names, imported many times over), the knight fork took 2.6 s while an import into the same database went on.
- A player's dossier (#90), measured on 2026-11-23 on the reference database at the lowest priority beside other
  work (`fcg-study-bench dossier`): a player with 11 552 games in 116 ms on 32 threads (84 ms on one), one with 6 482
  games in 86 ms (160 ms), one with 1 740 in 20 ms (104 ms); their spellings found among the 561 343 names in 14 ms,
  the figures in 1.4 ms at most (see [A player's dossier](#a-players-dossier-90)).
- Games merged into one (#189), measured on 2026-12-08 on the Lichess month of January 2013 (CC0), at the lowest
  priority beside other work (`fcg-study-bench merge`): its first 100 games of 80 moves or more (17 760 plies, 88
  moves on average) merged into the one before them in 4 to 8 ms whole (19 variations, 81 sub-variations, 17 517 moves
  added), 0.6 ms cut ten plies after each departure (1 000 moves); reading the 101 games from the database took 36 to
  41 ms. The program reads and merges more than 50 games in the background all the same, both ways at once for the
  sheet's box.
- Lichess's evaluations kept offline (#58), measured on 2026-11-20 on Lichess's file of 1 November 2026 (22.5 GB,
  417 862 375 positions): read and made into the index from the disk in 7 min 37 s, with other work beside; the index
  3.83 GB (9.16 bytes a position), 1.57 GB for the openings only; a lookup 118 µs cold, 0.39 µs warm (median). The
  file's own figures, the format and the rest: `docs/design/offline-evals.md`.

- The Maia networks read by RookStudio (#129, `study/maia.hpp`), measured on 2026-12-11 on the Lichess month of January
  2013 (CC0): the positions of games whose both players stand within 100 points of the band, from the 11th ply on (the
  first ten left out, as the networks' authors measured them), one ply in four of each game; how often the network's
  move is the move played. A wrong input plane or move order shows as a much lower figure; the castling moves played
  told how the policy encodes castling (the king to its rook's square: 0 matches of 22 with the king's two squares).

  | Network | Games | Positions | Its move played | Plies 1 to 10 |
  |---|---|---|---|---|
  | 1100 | 285 | 3 163 (all there are) | 44.3 % | 40.1 % |
  | 1200 | 402 | 5 000 | 47.8 % | 43.2 % |
  | 1300 | 413 | 5 000 | 50.2 % | 46.8 % |
  | 1400 | 413 | 5 000 | 51.0 % | 46.5 % |
  | 1500 | 383 | 5 000 | 52.3 % | 46.0 % |
  | 1600 | 348 | 5 000 | 50.3 % | 49.0 % |
  | 1700 | 322 | 5 000 | 51.1 % | 44.4 % |
  | 1800 | 317 | 5 000 | 52.4 % | 51.7 % |
  | 1900 | 306 | 5 000 | 51.4 % | 52.1 % |

  Each band's network predicts its own band's games best: on the 1100 games, 44.1 % for 1100, 43.3 % for 1500, 41.2 %
  for 1900; on the 1900 games, 47.5 %, 50.3 %, 51.3 % (3 000 positions each). An evaluation, the position with its
  history, takes 2.0 ms on one core (median 1.9 ms, 90 % within 2.6 ms), the program's flags (x86-64-v2, -O3).

- Maia-3 against Maia 1 at the same rating (#252, before "Maia-3 at 1500 counts for 1500" is trusted), measured on
  2026-12-13: the 5M (`maia3-5m.pt`) at 1100, 1500 and 1900, told its opponent is of the same rating, against Maia 1's
  network of that band, both read and computed by RookStudio's own code (`study/maia3.hpp`, `study/maia.hpp`), each
  playing its most probable move with its game's history, no search and no thinking time; 50 named openings of the
  catalogue (`commentary/data/openings.tsv`, 4 to 12 plies, drawn with a fixed seed), each played twice with the
  colours reversed; a game ends by the rules (mate, stalemate, too little material, threefold repetition, fifty
  moves). Maia-3's score, with its margin at 95 % from the pairs of games:

  | Rating | Maia-3 won, drawn, lost | Score | Elo difference |
  |---|---|---|---|
  | 1100 | 52, 29, 19 | 66.5 % ± 7.1 | +119 (+66 to +178) |
  | 1500 | 49, 30, 21 | 64.0 % ± 7.7 | +100 (+44 to +161) |
  | 1900 | 66, 23, 11 | 77.5 % ± 6.9 | +215 (+152 to +293) |

  Maia-3 plays clearly stronger than Maia 1 at the same rating: 100 to 200 points on this anchor. The rating against
  engines still counts it for the rating chosen (the rule unchanged; the decision is the user's). By hand, with a
  driver of #252's own linking `fcg_study` (not in the repository): about 0.8 s a game on one core.

- Maia-3 drawing its moves (#252, decided on 2026-12-13): wherever it plays, Maia-3 now draws its move among the legal
  moves with their shares (temperature 1, `MAIA_TEMPERATURE`, as its authors' engine plays by default) instead of
  always playing its most probable one. Measured again on 2026-12-13 in the conditions above (50 named openings each
  played twice, the rules end a game, the game's history given, no thinking time), each game drawn from a seed of its
  own, with the 5M and the 23M (`maia3-23m.pt`), by the same kind of driver; about 40 % of its moves are then not its
  most probable. Maia-3's score, with its margin at 95 % from the pairs of games.

  Against Maia 1 at the same rating, Maia 1 playing its most probable move (the anchor "Maia 1500 counts for 1500"
  had), Maia-3 told its opponent is of its rating; beside it, the 5M's most probable move above:

  | Rating | Model | Maia-3 won, drawn, lost | Score | Elo difference | Its most probable move |
  |---|---|---|---|---|---|
  | 1100 | 5M | 19, 14, 67 | 26.0 % ± 7.7 | −182 (−259 to −118) | +119 |
  | 1500 | 5M | 16, 14, 70 | 23.0 % ± 8.7 | −210 (−311 to −133) | +100 |
  | 1900 | 5M | 29, 18, 53 | 38.0 % ± 9.5 | −85 (−160 to −17) | +215 |
  | 1100 | 23M | 30, 18, 52 | 39.0 % ± 8.6 | −78 (−144 to −16) | |
  | 1500 | 23M | 36, 15, 49 | 43.5 % ± 9.2 | −45 (−113 to +19) | |
  | 1900 | 23M | 41, 15, 44 | 48.5 % ± 8.6 | −10 (−71 to +49) | |

  Against itself 400 points higher, both drawing, each told the other's rating (the Elo scale would give the lower one
  9 %, −400):

  | Maia-3 | Model | The lower one won, drawn, lost | Score | Elo difference |
  |---|---|---|---|---|
  | 1100 against 1500 | 5M | 19, 5, 76 | 21.5 % ± 7.4 | −225 (−314 to −156) |
  | 1500 against 1900 | 5M | 17, 11, 72 | 22.5 % ± 8.1 | −215 (−309 to −142) |
  | 1100 against 1500 | 23M | 27, 6, 67 | 30.0 % ± 7.3 | −147 (−213 to −90) |
  | 1500 against 1900 | 23M | 21, 2, 77 | 22.0 % ± 8.4 | −220 (−321 to −144) |

  Against an engine set by its Elo, the scale on which the rating against engines counts them: Gaia 4.5.1 (the
  catalogue's first engine; `UCI_LimitStrength` and `UCI_Elo`, from 580 to 2640), one thread, its own book left on as
  the Play page leaves it, at 15 + 10 (the Play page's default for a counted game), Maia-3 told its opponent is of its
  rating; Gaia's levels took little of their clock, a game about a second. At the same rating first, then against Gaia
  set nearer its strength; then, for reference, Maia-3's most probable move and Maia 1's against Gaia at the same
  rating:

  | Maia-3 | Gaia's UCI_Elo | Model | Maia-3 won, drawn, lost | Score | Elo difference |
  |---|---|---|---|---|---|
  | 1100 | 1100 | 5M | 60, 12, 28 | 66.0 % ± 8.8 | +115 (+50 to +189) |
  | 1500 | 1500 | 5M | 16, 8, 76 | 20.0 % ± 7.4 | −241 (−337 to −169) |
  | 1900 | 1900 | 5M | 2, 1, 97 | 2.5 % ± 4.0 | −636 (−∞ to −463) |
  | 1100 | 1100 | 23M | 72, 5, 23 | 74.5 % ± 8.5 | +186 (+116 to +275) |
  | 1500 | 1500 | 23M | 11, 8, 81 | 15.0 % ± 7.3 | −301 (−431 to −217) |
  | 1900 | 1900 | 23M | 2, 1, 97 | 2.5 % ± 2.9 | −636 (−∞ to −498) |
  | 1100 | 1300 | 5M | 47, 9, 44 | 51.5 % ± 9.3 | +10 (−55 to +76) |
  | 1500 | 1300 | 5M | 50, 14, 36 | 57.0 % ± 8.7 | +49 (−12 to +113) |
  | 1500 | 1420 | 5M | 28, 17, 55 | 36.5 % ± 8.3 | −96 (−162 to −36) |
  | 1900 | 1300 | 5M | 78, 10, 12 | 83.0 % ± 6.6 | +275 (+204 to +375) |
  | 1900 | 1420 | 5M | 54, 8, 38 | 58.0 % ± 9.6 | +56 (−11 to +128) |
  | 1900 | 1500 | 5M | 31, 6, 63 | 34.0 % ± 8.7 | −115 (−188 to −51) |
  | 1100 | 1300 | 23M | 47, 11, 42 | 52.5 % ± 8.9 | +17 (−45 to +81) |
  | 1500 | 1300 | 23M | 70, 10, 20 | 75.0 % ± 7.7 | +191 (+126 to +271) |
  | 1500 | 1420 | 23M | 37, 4, 59 | 39.0 % ± 9.0 | −78 (−147 to −14) |
  | 1900 | 1300 | 23M | 78, 8, 14 | 82.0 % ± 8.0 | +263 (+181 to +383) |
  | 1900 | 1420 | 23M | 61, 10, 29 | 66.0 % ± 8.1 | +115 (+55 to +183) |
  | 1900 | 1500 | 23M | 49, 10, 41 | 54.0 % ± 8.7 | +28 (−33 to +90) |
  | 1100, its most probable move | 1100 | 5M | 87, 5, 8 | 89.5 % ± 5.6 | +372 (+287 to +516) |
  | 1500, its most probable move | 1500 | 5M | 52, 10, 38 | 57.0 % ± 9.4 | +49 (−17 to +118) |
  | 1900, its most probable move | 1900 | 5M | 6, 8, 86 | 10.0 % ± 5.0 | −382 (−513 to −301) |
  | 1100, its most probable move | 1100 | 23M | 92, 3, 5 | 93.5 % ± 4.4 | +463 (+365 to +666) |
  | 1500, its most probable move | 1500 | 23M | 47, 17, 36 | 55.5 % ± 9.6 | +38 (−29 to +109) |
  | 1900, its most probable move | 1900 | 23M | 15, 6, 79 | 18.0 % ± 6.3 | −263 (−351 to −198) |
  | Maia 1 1100 | 1100 | | 70, 22, 8 | 81.0 % ± 5.9 | +252 (+192 to +328) |
  | Maia 1 1500 | 1500 | | 25, 23, 52 | 36.5 % ± 7.6 | −96 (−156 to −41) |
  | Maia 1 1900 | 1900 | | 1, 9, 90 | 5.5 % ± 3.5 | −494 (−677 to −402) |

  Drawing its move costs Maia-3 about 300 points against Maia 1 (the 5M from +100 to +215 down to −85 to −210); the
  23M loses less (−10 to −80). Its rating input spreads its strength about half as much as the Elo scale says (−150
  to −225 for 400 points). On the engines' scale it is compressed further: over all its games against Gaia, each Gaia
  counted at the Elo it was set to, the 5M at 1100, 1500 and 1900 performs at about 1270, 1320 and 1460 (± 40 to 50),
  the 23M at about 1300, 1355 and 1520; Maia 1 at the same ratings at about 1350, 1400 and 1405. The cross-check
  through Maia 1 (the first table) gives 100 to 135 points less for the 5M, and for the 23M the same at 1100 and 1500,
  120 less at 1900. The draw brings, at every rating, the occasional move of a low share, which a searching engine
  punishes: against Gaia, "Maia-3 at R counts for R" holds near 1300 to 1350, rates it too low below and too high
  above, by about 450 points at 1900 with the 5M (380 with the 23M). Gaia's levels themselves are steeper than their
  labels against these players (Maia-3 at 1900 performs at 1575, 1476, 1385 and about 1260 against Gaia at 1300, 1420,
  1500 and 1900). The rule is unchanged; the decision is the user's. About 0.8 s of processor a game with the 5M, 2.8 s
  with the 23M, Gaia's included.

- The tactics an engine leaves to find (#216, `gui/src/tactics_left.hpp`), measured on 2026-12-11 on the first 30 games
  of the Lichess month of January 2013 (CC0) with Gaia 4.5.1 on one thread, by the game loop's own searches
  (`tacticsSearch()`), each side in turn as the engine, from move 10 to 40, every candidate checked whatever its kind:
  1 196 positions, 505 contested (within 2 pawns at 100 000 nodes); 43 (8.5 %) where a move within a pawn of the best
  at a depth-1 look over every legal move leaves a single winning reply (the best +2, the next +0.5 at most, at
  100 000 nodes with two lines; neither a recapture on the square just taken nor a forced escape from check): easy 6,
  medium 16, hard 24 of those positions, 0.72 a side and a game. A contested position's whole procedure (its
  evaluation, the first look, 10.2 candidates checked on average) took 655 ms on average and 2.37 s at most; a game
  stops at the first chance of the kind chosen and gives the checks half of the time the move would take at most. The
  mockup's measure (MultiPV 12 at the first look, no exclusions) found 36 positions of 514, 10 easy, 10 medium, 16
  hard. The mockup's example, 11.O-O leaving 11…c4 (hard, +4.43, the next +0.14), is found in 118 ms. By hand:
  `FCG_TACTICS_ENGINE=<engine> FCG_TACTICS_PGN=<games.pgn> FCG_TACTICS_GAMES=30 build/fastchess-gui-tests
  -tc="tactics left: how often*"`.

### What the benchmark changed

- Lichess's `.zst` files begin with a skippable frame, so they were read as text: 20 067 damaged "games" instead of
  121 332. A skippable frame now marks a zstd file.
- Duplicates within one append were looked for in quadratic time, and the known keys sorted again at each commit:
  now sorted once, then merged.
- A name was looked for in every segment, and filters read whole rows, names included: now a binary search, and
  filters read the numbers only.
- Decoding counted the side's codes again at each ply: the counts are now kept as the pieces move (8.7 to 36.6 M plies
  a second).
- Lichess's sites, each game's own address, added a name for each game (126 802 names for 121 332 games): kept in the
  annex now.
- A program killed in a commit left its new manifest, not renamed yet, and a database killed while it was being made
  could be neither opened nor made again: both are now cleared.
- The import's memory grew with the machine's cores: now bounded to 24 pieces in flight, those being read included.
- Lichess's evaluations, keyed first by Polyglot's hash: the file holds 19 positions made to share the keys of the start
  position and of 1. e4, and one of them (a mate searched deeper) took the start position's place. A position's key is
  now SipHash-2-4 under a secret drawn for each preparation.
- The evaluations' index, mapped without advice: 20 000 random lookups read most of its 3.8 GB (the system read 128 KB
  around each page). It is now read with `POSIX_MADV_RANDOM`.
- chess.hpp keeps an en passant square after a move that its FEN reader rightly drops (a capture that would leave the
  king in check): a position's key for the evaluations leaves that square out.
- The 64 481 positions of more than 32 men (boards set up by hand) were not read: a position now holds up to 64.
