# RookStudio

[![Build](https://github.com/jromang/rookstudio/actions/workflows/gui.yml/badge.svg?branch=main)](https://github.com/jromang/rookstudio/actions/workflows/gui.yml)
[![CodeQL](https://github.com/jromang/rookstudio/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/jromang/rookstudio/actions/workflows/codeql.yml)
[![Downloads](https://img.shields.io/github/downloads/jromang/rookstudio/total)](https://github.com/jromang/rookstudio/releases)
![Platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS-blue)

A chess program for your own games and for testing engines, in one window: databases of millions of games, the
notation written in place, the opening tree and your repertoires, Lichess, training and games against an engine, an
assistant that comments your games on your machine; and beside them, engine tournaments and SPRT tests played by
[fastchess](https://github.com/Disservin/fastchess), built into the program. No account is needed, everything works
offline, and what goes to the Internet is said where you choose it.

![The study Board: Morphy's game at the Paris Opera, 1858, its comments, symbols and variations written in place,
two arrows drawn with the right button](docs/screenshots/study-board.png)

RookStudio is [fastchess-gui](https://github.com/jromang/fastchess-gui) grown into a complete chess program. Its pages
come in views, switched at the top of the rail on the left (Ctrl+1 to Ctrl+3). The first start offers three:

- Tests: engine testing, tournaments and SPRT, as fastchess-gui had them;
- Study: databases, the Board and its notation, the opening tree and repertoires, Lichess, training and play, the
  assistant and the reports;
- Everything: every page.

A view can hold the pages you choose, with its own name, icon and colour, and Ctrl+K finds any page, command, game,
database or section of the guide in all of them. At the first start, a fastchess-gui profile found on the machine is
copied if you wish (its engines, books, tournaments and settings); fastchess-gui stays as it is. The interface is in
English, French, German, Spanish, Italian, Brazilian Portuguese, Russian and simplified Chinese, in a light or a dark
theme, and the [user guide](docs/guide.md) is built in (see [Help](#help)).

RookStudio is in preview: its [releases](https://github.com/jromang/rookstudio/releases) are numbered
`0.7.0-preview.N` until it replaces fastchess-gui. Problems and ideas are welcome in the
[issues](https://github.com/jromang/rookstudio/issues).

Contents: [Study](#study) · [Tests](#tests) · [Help](#help) · [Downloads](#downloads) ·
[The assistant's model](#the-assistants-model) · [Privacy](#privacy) · [Building from source](#building-from-source) ·
[Roadmap](#roadmap) · [Licence and credits](#licence-and-credits)

## Study

![The Home page of the Everything view: the game to resume, what to start, two SPRT matches running, the recent games,
the databases](docs/screenshots/home.png)

The Home page puts first what runs and what you were doing: the game to resume where you left it (Enter), what to
start, the tournaments running, the recent games (Ctrl+Tab), your databases with the state of their opening tree,
your Lichess account and your chess.com ratings, your games in progress on both, and what the day's training has due.

### Databases and search

- Databases of millions of games, each a folder of its own, imported in the background at a low priority (a
  tournament playing beside the import loses no time): PGN files, or `.zst`, `.gz`, `.zip` and `.7z` archives of
  them. A damaged game is kept up to the move that cannot be read, and shown at its line in the file. Millions of
  games scroll and sort at once, and the quick filter takes free words (`carlsen 2024 B90`).
- ChessBase databases (CBH and 2CBH, and their CBV, CBZ, 2CBV and 2CBZ archives) copied into a RookStudio database,
  with their variations, comments, symbols, arrows and squares, clocks and evaluations; their files are only read.
- Scid databases (formats 4 and 5, also in a `.zip` or a `.7z`) copied the same way, with their variations,
  comments, symbols, every tag and Scid's flags; their files are only read.
- Games from their sources, only when you ask: The Week in Chess's issues, each Monday if you wish, a month of
  Lichess's games filtered while it downloads, a month of Lichess's broadcasts, a chess.com player's games by
  time control, then their new ones in one click, Lumbra's Gigabase from its `.7z`.
- The search panel (Ctrl+F) finds games by their headers, a position, a material balance, a pattern of men (built on a
  small board with conditions, or written in the words of CQL), a piece's manoeuvre or a pawn structure; long searches
  run in the background, the first games found listed at once. A search is kept by its name, for any database.
- The search also reads the words of the comments, the annotator, the round, upsets and the final material, and a
  game's character: its pawns, its centre, its bishops, at a move, at the end or at any moment. The sacrifices and
  combinations of a list are found, confirmed by the engine and ranked; Alt+L finds the games like the one on the Board
  (the same endgame, the same attack, the same structure, a like evaluation curve); the Tree tab shows the tree of the
  list's games by year and by rating band.
- Many games chosen at once (Ctrl+click, Shift+click, Ctrl+A), copied, moved, deleted or marked (best game, novelty,
  tactics, endgame…); the headers of many games edited with a preview; a database's players, tournaments, annotators,
  sources and teams beside its games; a report on a database or on the list's filter, printed as a PDF.
- Maintenance: the games that came twice from two sources, compared field by field and merged; a player's spellings
  brought together, with FIDE's rating list downloaded on a click; what the games say against themselves (a result
  the final position contradicts, a date that cannot be); a database checked and compacted. Ctrl+Z undoes each. A
  database is renamed, backed up in one `.zip`, and kept as a version before an import or a compaction.
- The themes of a database's games, found by RookStudio from the moves alone (an attack on the king, a winning
  sacrifice, the isolated d-pawn, a minority attack, opposite-coloured bishops, a rook endgame… eighteen in all), with
  their scores, and a tree of themes of your own (Ctrl+T files the chosen games); the ECO and the opening filled in
  from the positions.
- Texts kept with a database: an introduction shown above its list, and articles with diagrams and links to its games,
  written in place beside their preview, printed and exported with the games.
- The tournaments of the profile and the PGN file on the Board are read as databases, without a copy.

![The search panel on 121,228 online games of invented players: the sacrifice on h7, found in 29 games, each listed at
the position found](docs/screenshots/search.png)

### The Board and its notation

- The notation is written in place, without a dialog: Enter writes a comment after the move and Shift+Enter one before
  it, `!` and `?` put the symbols, a move other than the game's starts a variation, Alt+↑ moves it up, Delete deletes
  the moves from the one shown, and Ctrl+Z undoes each change. A move can be typed by its letters, those of the
  interface's language or the English ones.
- The right button draws arrows and squares in four colours, on the flat board and on the 3D one; they are saved in
  the PGN as other programs write them.
- An annotator's tools: every standard symbol in three groups; variations coloured by depth and folded (Alt+V); long
  variations cut in one gesture, or the comments, arrows, evaluations or clocks taken out; diagrams in the notation; a
  comment in several languages, each a pill; links to another game or to a web page; the spelling checked in the
  comment's language; ↓ and ↑ through the variations, Ctrl+G to a move by its number, Ctrl+F to a move or a word.
- A score sheet typed as it is written: a move that cannot be played waits with the moves after it, and the likeliest
  repairs are offered; clock times are typed after the moves; an event's games are entered one after the other.
- Games merged into one, each a variation where it leaves the line, or two games compared side by side; a game
  annotated with the earlier games of its line, its departures as short variations and its novelty marked.
- A video attached to the game and synced to its moves; a lesson recorded on the board, your voice with the moves and
  the arrows, played back in step; pictures in the comments. The game's HTML page replays them in a browser.
- Four layouts, the notation and the analysis at once; the evaluation bar beside the board, or hidden; eight overlays of
  what attacks and defends (Alt+O); a free board and Chess960 starts by number; a game replayed by itself, or a list of
  games as a display; every key your own (Settings › Keys), and every setting back to its default.
- The headers unfold in place (Alt+H); Ctrl+S saves the game where it came from, its database or its PGN file; Ctrl+Tab
  goes back to the recent games, Ctrl+← and Ctrl+→ to the previous and the next game of the list.
- Six tabs beside the board (Alt+1 to Alt+6): the notation; the analysis, up to four engines side by side, each with
  its colour and its arrow; the opening tree; the strongest games of the position; the assistant's questions; and what
  the endgame tables say once seven pieces or fewer are left.
- The practical move: among the moves the engine finds good, the one that scores best against a player of a level you
  choose, in the games of that level.
- A tournament's game shows its engines' evaluations and depths beside the moves, and the rest of what they said under
  the mouse.
- A DGT board follows the Board, on USB or Bluetooth: its moves go into the game, the squares to set right are shown
  when the two boards differ, the position editor follows its pieces, and a game against an engine or on Lichess is
  played on it, with the opponent's move and the clocks on a DGT 3000.
- The opponent's moves said aloud, in the interface's language, by a man's or a woman's voice shipped with the program:
  "Knight takes e5, check", the end of the game and the clock too if you wish; Alt+S says the last move again.

| The annotator's tools: variations coloured by depth, one folded, a diagram, a comment in two languages | A score sheet typed as written: a move kept, the repairs ranked by how far the sheet then plays |
|---|---|
| ![Morphy's game at the Paris Opera, 1858: variations in blue and green, one folded as "7 moves, 1 variation inside", a small diagram after 12...Rd8, and a comment with English and French pills](docs/screenshots/notation.png) | ![The Immortal Game typed with 16.Nd3 kept as written, the moves after it waiting in orange, and 16.Nc3 ranked first because the whole sheet then plays to 23.Be7#](docs/screenshots/score-sheet.png) |

![The Evergreen game after 16...Qh5: the notation above the analysis, Gaia 4.5.1 at +6.38, and the Control overlay showing
White's squares in blue and Black's in orange](docs/screenshots/overlays.png)

![A DGT board whose pieces differ from the screen's: the squares to set right ringed on the Board, green for a piece to put
down, red for one to take away, and the banner listing them](docs/screenshots/eboard.png)

### The opening tree and repertoires

- The Tree tab gives the moves played from the position in your databases added together, your Polyglot and CTG books
  and, with a linked account, Lichess's explorer (the masters, all its players, one player): their games, White's wins,
  draws and Black's wins, the score, the average rating, the performance and the last year played. When the game leaves
  your databases, it says at which move, and whether that move is a novelty.
- Repertoires are PGN files of your own, a star in the Tree tab adding a move to the active one. The Openings page
  measures a repertoire's coverage on your databases and lists its gaps, the most often met first, and trains it with
  spaced repetition (FSRS): each answer graded by itself, the positions you know coming back further apart.
- Theory studies, annotated PGN files and Lichess studies, show their notes in the Tree tab at each position they
  comment, reached by transposition too.
- A catalogue of the 3,865 named openings, browsed by family, each with its games in your databases; the opening
  report gives an opening's character as figures of its games (decisive games, pawn breaks, where the pieces stand).
- A repertoire proposed from your databases (solid, sharp, main lines or side lines), read from your own games or
  started from one of six; its tree, its important moves trained more often, and a line trained from the position
  shown. Alt+R puts a game into it up to where it leaves theory; the new games that went through your lines are
  listed with where they left them, and a followed position is told when a broadcast game reaches it.
- Polyglot books edited by hand, and a book that learns from the games it plays.

| The Tree tab: your databases added together, your repertoire's note under the moves | A repertoire: its positions to train today, its coverage on your databases, its gaps |
|---|---|
| ![The Tree tab after 1.e4 e5 2.Nf3 Nc6 3.Bc4: the moves of three databases with their games, scores, average ratings and performance](docs/screenshots/tree.png) | ![The Openings page: a White repertoire, its training and its gaps](docs/screenshots/openings.png) |

![The openings catalogue: the French Defense's 180 named variations as a tree, the Milner-Barry Gambit chosen on its board,
its games counted in Lichess games of January 2013](docs/screenshots/catalogue.png)

### Lichess

Everything here is optional, and each request is said where you choose it.

- An account linked in the browser, without giving RookStudio a password; its token stays in your profile, readable by
  you alone, and is revoked when you unlink it. A player's games, yours or another's, imported and synced into a
  database; your studies read, imported, followed and filled from the Board; a Lichess link pasted opens its game,
  study, broadcast or tournament.
- The official broadcasts, Lichess TV, the players you follow, Lichess's arenas and Swiss tournaments, followed live in
  a mosaic, each game analysed by your engine on your machine; a broadcast's standings and crosstable.
- Your games on Lichess played from the Board (rapid, classical, correspondence), challenges, arenas and Swiss
  tournaments. As Lichess's fair play asks, wherever you play: during a live game of yours, the engine, the tree, the
  tables, the cloud and the assistant are locked; a correspondence game locks the engine, the cloud, the tables and the
  assistant on its own positions.
- Lichess's cloud evaluations and its 7-piece tables, each asked for at its first use; its evaluations of 418 million
  positions kept on your disk, to answer offline.
- One of your engines as a Lichess bot, or offered to lichess.org's analysis board, computing on your machine.

![The Lichess page: the account, a player's games, the studies, Lichess's arenas and Swiss tournaments, Lichess TV
(here against a test server on the machine: the names are samples)](docs/screenshots/lichess.png)

### chess.com

Without an account linked: your name there is enough, and nothing is asked before you ask it.

- Your rating in each time control on the Home page, its curve read from your games, your best one and your record; your
  games counted as yours in your exercises, your repertoire and the reports.
- An opponent's last twelve months of games, for their dossier.
- Your games by correspondence in progress, by the time left, opened on the Board at their position; the move is played
  on chess.com. As its fair play rules ask, the engine, the cloud, the tables and the assistant are locked on their
  positions.

### Training and play

- The Training page gathers what comes back today, each kind with its spaced repetition: the positions of your
  repertoires, the mistakes of your own games turned into exercises from their review, the puzzles and the endgames
  you missed.
- Lichess's puzzles: its whole database kept on your disk and solved without a network, by theme, opening and rating,
  with a rating of your own; or batches of your Lichess account, one a theme, whose results go back to it. Races against the clock
  or against mistakes, with their records; Woodpecker sets solved in cycles, each aimed at half the time of the last.
- Your own collections of exercises: EPD suites (bm, am), PGN files of positions with their solution, lists of FEN
  judged by the engine; solved in a series, in a race or in Woodpecker cycles.
- Guessing the moves of a game, scored by the engine, or a live game's next move; eighteen endgames to win or to hold
  against the tablebases, from the elementary mates to Lucena, Philidor and Vancura (the tables of your disk, those of
  3 to 5 pieces downloaded on a click, or Lichess's online), each with its lesson; mates by pattern; board vision:
  coordinates, blindfold games, a line read in your head.
- Hints in steps (the moment, the idea, the piece, the move) in every exercise, and a warning before a losing move if
  you want one. Courses from annotated games, three public-domain books among them; calculation, your candidates and
  lines checked by the engine; a position played with a goal, each move graded; exercises drawn by the engine from your
  databases' games; achievements.
- The Play page: a game against an engine of your library at the strength you choose, with its openings (your
  databases, your repertoire, a player's games, a book) and a handicap, takebacks and hints counted, the analysis and
  the assistant hidden until the end. A game left when RookStudio closes waits for you; at its end, its review, a
  rematch, and your results against that engine at that level.
- Classical time controls (several periods, a delay, a fixed time a move), the pause and Move now; a human-like
  opponent at any rating from 600 to 2600 (Maia-3, computed by RookStudio itself, its games counted at the strength
  measured against engines), an engine that plays for practical
  chances or leaves you tactics to find, and one that talks during the game; a rating of your own from the games you
  count; Chess960 and Lichess's seven variants against an engine that plays them (Fairy-Stockfish offered when none
  does); a tournament of your own among engines, theirs played in the background while you play yours.

| The Training page: the day's review and the exercises by kind | A puzzle of Lichess's database, solved offline |
|---|---|
| ![The Training page: puzzles, mistakes, guessing the moves, endgames, mates, board vision](docs/screenshots/training.png) | ![A fork puzzle on the Board, the opponent's last move in pale green](docs/screenshots/puzzle.png) |

| The Play page: Gaia at 1500, its openings, the handicap, the clock | Endgames against the tablebases |
|---|---|
| ![The Play page](docs/screenshots/play.png) | ![The Training page's eighteen endgames](docs/screenshots/endgames.png) |

### The assistant and the review

- The review of a game (Alt+G) reads its analysis as a coach would: White's chances along the game, the key moments
  with the better move, the only moves, where the game left your databases' theory, the key moments in words, the story
  of the game and what to work on. The same game always gets the same review: each position is searched for a number of
  nodes, from a fresh start, so that the result depends on the engine and the position alone.
- The assistant comments a move (Alt+C) or every key moment, tells the story of the game, explains every move, takes
  you through the key moments asking what you would have played, answers "Why not?" (Alt+Q), and answers questions about
  the position: the best move, the threat, the opening, the reference games, what the tables say. It speaks only of what
  your engine, your databases and the tables establish: each of its sentences is checked against them, and one the
  checker refuses gives way to a template's. It writes in English or in French.
- Its comments show apart from yours, in blue grey, and are marked as its own in the PGN; a comment already there,
  yours, Lichess's or an annotator's, is never replaced.
- It runs on your machine, with a model downloaded once, when you ask (see [The assistant's
  model](#the-assistants-model)); without it, templates write the comments from the same facts, and everything else
  works.
- After a game's analysis, how hard it was to play for each side. Annotate the game marks the good moves (!, !!, !?),
  shows the tempting moves avoided refuted, and says the threats; you choose what it writes.

![The review of Morphy's game: the key moments in words, then the story of the game, written by the assistant's model
and checked against the review's facts](docs/screenshots/study-review.png)

### Analysis

- Each engine of the Analysis tab can stay on a position while you go through the game, leave the best move out to
  see the next, weigh every legal move at once with what each does, and copy its lines.
- Analysis projects let your engines think for hours, an evening or a night: they grow a tree of candidate moves and
  replies from a position, dig into the lines that matter and keep what they find, while you browse the tree and steer
  it. A queue of games is reviewed overnight and written into their database when you ask; novelties are looked for
  along a line or a repertoire's branch.
- A position judged by fast games an engine plays against itself; mates in N, helpmates and selfmates solved
  exhaustively, with every key, defence, dual and try.

| An analysis project: its tree of moves grows while the engines work | Solve as a problem: every key, defence and try of a mate in two |
|---|---|
| ![The Analysis projects page: a project, its tree of moves and its best line, grown by Gaia from the starting position](docs/screenshots/analysis-projects.png) | ![Paul Morphy's mate in two solved by RookStudio's own search: the key 1.Ra6!, a zugzwang, every defence with its mate, no cooks, the tries with their refutations, and the solution written into the notation](docs/screenshots/problem.png) |

### Reports and publishing

- The opening report of a position: its moves with their figures and evaluations, the main lines, the pawn structures
  and the plans of the next fifteen moves in your games, the key games, the novelties, and a summary by the assistant
  held to those figures.
- A player's dossier: their openings with White and with Black, their rating over the years, their pawn structures, your
  games against them, and the lines your repertoires leave unanswered against them; with their games on Lichess and
  chess.com beside, to prepare a game. Their style, as statistics against the average of the same games (what stands out
  beyond chance), their moves' accuracy and where their errors fall, an estimate of the rating they play like, and the
  places they played on a map that comes with the program.
- The crosstable of a tournament of a database, or of a broadcast followed: round robin, Swiss, team events (match
  points, then board points) and knockouts (tie-breaks and armageddon), FIDE's tie-breaks, the performance and the
  rating change, the players' accuracy from one analysis in the background, and what is wrong with the data (a game
  missing, a player under two names, games come twice), each with its fix.
- FIDE's rating list browsed in place (a federation, women, juniors, seniors, the biggest rises), a player's FIDE
  rating month by month and their photo, asked of Lichess only when you click.
- Export: a page of HTML in one file, which replays the game offline, on a phone too; a diagram in PNG or SVG
  (Ctrl+Shift+C copies it), several at once too; an animated GIF, or a video with the board flat or in 3D; a PDF made by
  RookStudio, its text selectable, with a page layout of yours; a Word document; a PGN with the players' names as the
  database's table of names writes them. Repertoires, dossiers, reports and crosstables print too.
- Worksheets of exercises, their solutions on a page of their own or as QR codes; a tournament's score sheets; a QR code
  that opens a position or a game on lichess.org's board.

| The opening report of the Italian Game after 3.Bc4 | The crosstable of a Swiss tournament, its tie-breaks and what is wrong with its data |
|---|---|
| ![The opening report: the moves with their games, scores, ratings, performance and evaluations, then the main lines](docs/screenshots/report.png) | ![The crosstable of a Swiss tournament of invented players](docs/screenshots/crosstable.png) |

![The Export sheet: Morphy's game as a PDF in two columns, with diagrams at its key moments](docs/screenshots/export.png)

## Tests

The Tests view is fastchess-gui as its users know it. Two jobs: measuring whether a new version of an engine is
stronger than the last one (pick two engines, start an SPRT, follow Elo and LLR as results come in), and running engine
tournaments (round robin, gauntlet, Swiss, knockout, team match) that resume exactly after any interruption, can be
changed while they run and can be broadcast live. The tournament engine is fastchess itself, built into the program
(no command line to parse, no log to scrape): the games, the statistics and the SPRT are exactly those of the fastchess
command line tool, which this repository still builds unchanged.

![A match between two versions of Gaia, three games at a time: the mosaic, and the game followed with each engine's
search, its moves and its graph](docs/screenshots/live.png)

- Tournaments: round robin (Berger tables, any number of cycles), gauntlet, Swiss (paired as results come, no rematch,
  byes), knockout (seeded bracket, tiebreak pairs) and team match, with per engine Hash, Threads, nodes and time odds.
  Standings with ratings and confidence intervals, Sonneborn-Berger or Buchholz, a crosstable, export as text or HTML.
- Matches: a fixed number of games, unlimited, or an SPRT (normalized, logistic or BayesElo model, with gainer and
  non-regression presets, an Elo bias and a minimum of games before a decision). Time control (base + increment, moves
  per period), time per move, fixed nodes or fixed depth; the concurrency detected at startup.
- Several tournaments at once, each in a process of its own, sharing the cores by weight within a budget, never more
  memory than the budget nor more GPU engines than GPUs; they play on when the window closes, which shows them again
  when it opens. On remote machines too: a tournament on a test box or a second PC reached with SSH, followed as if it
  played here, or a GPU engine of another machine played from this one.
- Exact resume: every tournament is a folder with an append-only journal; after a crash, a closed window or a power cut
  it continues with no game lost or played twice. An engine that cannot start has its games set aside while the others
  go on, and is tried again every 5 minutes.
- A control room: the Tournaments page shows what runs first (the cores in use, the progress, the leader or the LLR),
  what needs action with its fix, the queue, the last results with *Relaunch with…* and *Clone*, and the health of the
  last 24 hours.
- Changes while running: add, withdraw or replace an engine, change the number of cycles, play games again, void them
  or set their result by hand, with the impact shown first and an undo.
- Checks before the start, each naming the engine, the resource and the fix, one click away: a program not found, an
  engine that takes too many threads, an option value an engine refuses, the memory of the hash tables, missing or
  damaged Syzygy files.

| The Tournaments page: two tournaments at once, sharing the cores | The SPRT's overview: Elo and LLR as the games come |
|---|---|
| ![The Tournaments page with two tournaments running](docs/screenshots/several.png) | ![The overview of an SPRT between Gaia 4.4.4 and Gaia 4.4.3](docs/screenshots/charts.png) |

- Live view: every game in progress as a mosaic, or one in focus, with the board, the clocks, each engine's running
  search (depth, score, nodes, speed, win/draw/loss shares, PV in SAN), the annotated moves and the game graph; a big
  screen mode for a television or a stream. The processor time of every engine, with a warning when it uses more cores
  than its threads or thinks on its opponent's time.
- Broadcast: live PGN, HTML standings and JSON files, a TLCS server for TLCV and other viewers, a built-in web page (on
  the internet through a tunnel, without opening a port), and a Lichess broadcast of its own.

| The big screen, for a television or a stream | The broadcast's web page |
|---|---|
| ![The big screen](docs/screenshots/big-screen.png) | ![The broadcast's web page](docs/screenshots/broadcast-web.png) |

- Workflow: named profiles for each part of the setup (time control, openings, adjudication, format, engine settings)
  with presets for the usual rating list and fishtest conditions, templates, the engine library beside the
  participants, a queue, *Clone* and *Relaunch with…*, and a headless mode (`rookstudio --run`) for servers.
- Ratings over every tournament played (and imported PGN files), by time control, group or period, anchored on a
  reference Elo; an engine's card, head to head records, the progress of an engine's versions, an export for Ordo and
  BayesElo.
- Engines: UCI options read from the engine and edited in a table, a health check and fastchess' UCI compliance steps,
  groups, a reference Elo, the engine lists of other programs imported, a console. WinBoard engines too, through a
  translation to UCI built in. A rebuilt program is noticed, with what its new build changed. *Popular engines…*
  downloads the strongest engines whose authors publish builds on GitHub, in the build the processor runs, checked
  against their hash, and follows their new versions.
  *Quick test* plays ten games at 10+0.1 or 40 moves in 20 seconds, repeated. *Copy report* combines the results
  with the engine checks.
- Games: every finished game, filterable, with a replay board and the game graph, written to two PGN files (cutechess
  style, and `[%eval]` / `[%clk]` / `[%emt]`); a finished tournament's endgames checked against the tablebases (the wins
  let slip, the lost positions held, the draws adjudicated in a won position).

| A new tournament: a profile for each section, the engine library beside the participants | The engine library, with the UCI options the engine tells |
|---|---|
| ![A new tournament: an SPRT between two versions of Gaia](docs/screenshots/new-tournament.png) | ![The engine library](docs/screenshots/engines.png) |

- The Board page of the Tests view: any position analysed by an engine of the library (several lines, the threat), any
  PGN file opened and replayed with its evaluations, a game graph (the analysis, each engine's evaluations, the book,
  the phases, the tablebase zone, the time of each move), a continuous analysis that sharpens at each pass, by one
  engine or several, and a review of each side's accuracy and key moments. A game between two engines, or between you
  and an engine, from any position; a tournament from it, or from each of its candidate moves.
- Opening books: EPD, PGN and Polyglot, checked for illegal, duplicate, mirrored and finished positions, browsed on a
  board, cleaned; a PGN book's variations played as lines of their own, candidate moves each as often as the others;
  CTG books read, and copied as Polyglot for the engines; Chess324 books, Polyglot books built from PGN files, books of
  Lichess's named openings or of its evaluated positions; results by opening after a tournament.
- Test suites (STS, WAC, ERET…): several engines on the positions of an EPD file, as a grid with the time to solution,
  saved to compare versions.

| The Board page: a game of the match analysed, its graph and this move | Its review: each side's accuracy, by phase too |
|---|---|
| ![The Board page of the Tests view](docs/screenshots/board.png) | ![The review of a game of the match](docs/screenshots/review.png) |

| An opening book checked, and browsed on a board | A test suite: two engines on classic combinations |
|---|---|
| ![An opening book of Lichess's named openings](docs/screenshots/books.png) | ![A test suite of eighteen combinations of the old masters](docs/screenshots/suites.png) |

- Appearance: board colours, five piece sets or your own SVG pieces, move sounds, the engines' logos; the Board page's
  board can be drawn in 3D, path-traced on the graphics card and lit as in a photographer's studio.

| Settings › Appearance: the brown board and the Celtic pieces | The Board page in 3D: Botvinnik–Capablanca, AVRO 1938, before 30.Ba3 |
|---|---|
| ![Settings › Appearance](docs/screenshots/appearance.png) | ![The 3D board](docs/screenshots/board-3d.png) |

### Using it

1. Engines: *Add…* a UCI or WinBoard executable, *Import…* the engine list of another program, or *Popular engines…*.
   Options are read automatically.
2. Tournaments › New tournament: a profile for the format (a two-engine match, round robin, gauntlet, Swiss, knockout,
   team match), the time control, the openings, the adjudication and the engine settings; then the engines,
   double-clicked in the library beside the participants. In a match, engine A is the one being tested and engine B the
   baseline.
3. Start, or *Add to the queue*.

Everything is kept in the profile folder: `~/.local/share/rookstudio/` on Linux, `%APPDATA%\rookstudio\` on Windows,
`~/Library/Application Support/rookstudio/` on macOS. For a portable installation (a USB stick, a folder copied between
machines), put an empty file named `portable` beside the program: everything then goes into a `data` folder beside it.

### Relationship with fastchess

This is a fork of fastchess. The command line tool, its Makefile and its tests are untouched in behaviour. The program
only adds hooks that do nothing until an observer is installed (the command line tool never installs one):

- `app/src/core/observer.hpp`: the `GameObserver` interface (game start, thinking, the lines read from and sent to the
  engines, moves, game end, statistics) and the pair aware `PauseGate`;
- a worker index per thread in the thread pool, plus a fix for `ThreadPool::resize`, which created 2N entries for N
  threads;
- a ChessBase comment style in `PgnBuilder`;
- `Logger::setPrintSink`, which feeds the console window;
- `UciEngine::pid()` and `setInputCallback()`, for the processor time and the engine logs;
- on Windows, `CREATE_NO_WINDOW` when the parent has no console, so engines do not open console windows;
- `BaseTournament::saveJson()` does nothing without a configuration file name, so a tournament run by the program
  leaves no `config.json` next to its own files.

The tournaments themselves (schedules, pairings, journal, resume, standings, ratings) are a separate library,
`tournament/`, whose runner derives from fastchess' `BaseTournament` (see
[docs/design/tournament.md](docs/design/tournament.md)). The databases, the PGN reader and writer and the searches are
`study/` ([docs/design/study.md](docs/design/study.md)), the assistant's facts, templates and checker `commentary/`,
and its language model's runtime `assistant/`. How the code is organised, translated and tested is in
[docs/design/development.md](docs/design/development.md). The original fastchess README is kept as
[README.fastchess.md](README.fastchess.md).

## Help

The [user guide](docs/guide.md) covers every page, setting and file, with a quick start, the keyboard shortcuts,
troubleshooting and a glossary. It is built into the program, in every language of the interface, and follows the
version that runs: F1 opens it beside the page, at the section of what is under the mouse, with its contents, a search
and links between sections. Tooltips tell what a control does, and a problem the program reports names the engine, the
file or the resource, with its fix in place. *Report a problem…* opens a new issue in the browser, filled with the
version, the system and the end of the log, to read and complete before sending it; a picture of the window, on which
you draw or hide a part, can go with it.

| The guide beside the page, F1 at the section of what is under the mouse | In every language of the interface |
|---|---|
| ![The guide panel beside the study Board, at its section on the notation](docs/screenshots/help.png) | ![The same page and the same section in French](docs/screenshots/help-fr.png) |

## Downloads

The programs are on the [releases page](https://github.com/jromang/rookstudio/releases), each version
with its notes: `rookstudio-<version>-linux-x86_64.tar.gz`, `rookstudio-<version>-windows-x86_64.zip` and
`rookstudio-<version>-macos-universal.zip`, with `SHA256SUMS.txt`, signed, to check them. Unpack the archive and keep its files
together: the assistant's runtime (llama.cpp) is in libraries beside the program.
RookStudio then finds, downloads and installs its next versions itself, if you ask it to.

- Windows and Linux: an x86-64 processor of 2009 or later (x86-64-v2: SSE4.2 and POPCNT; an Intel Sandy Bridge does).
- Windows: 64-bit Windows 10 version 1903 (May 2019) or newer. No installer, nothing else to install: run
  `rookstudio.exe`. The program is not signed, so SmartScreen may ask first (*More info*, *Run anyway*).
- Linux: x86-64, glibc 2.38 or newer (Ubuntu 24.04, Debian 13, Fedora 39, RHEL 10 or later), X11 or Wayland. OpenGL 3.2
  draws the window; without it (a virtual machine, a remote desktop), SDL's own renderer does, the processor alone if
  need be.
- macOS: macOS 13.3 (Ventura) or newer, Apple silicon and Intel (one universal application). It is not signed by an
  Apple developer account, so macOS refuses it the first time: Control-click (right-click) it, Open, then Open again; on
  macOS 15 and later, try to open it once, then System Settings, Privacy & Security, Open Anyway. Or run
  `xattr -dr com.apple.quarantine` on the unzipped folder.

The analysis needs an engine: with an empty library, the Analysis tab offers to download Gaia in a click, and the
Engines page lists the other popular engines.

## The assistant's model

The assistant's comments, stories, summaries and answers are written by a language model of its own, RookStudio
commentary v11 (`commentary-v11-Q4_K_M.gguf`, published on Hugging Face as
[jromanghf/rookstudio-commentary](https://huggingface.co/jromanghf/rookstudio-commentary), under the Apache-2.0
licence). It is optional, and downloaded only when you ask, from the first card of the Questions tab, of *Comment this
move* or of the review: about 2.7 GB on the disk and 3 GB of memory while it serves, checked when it arrives, a
download cut short resumed where it stopped.

It runs on your machine, in a process of its own: on the graphics card through Vulkan when there is one (a comment in
about a quarter of a second), else on the processor (about 3 seconds). It is loaded at the first question or comment
and unloaded after a quarter of an hour without serving, or with *Unload*; while a tournament uses the GPU, it answers
on the processor. Your games, your questions and its answers stay on the machine. Without it, everything else works,
and templates write the comments from the same facts.

## Privacy

Nothing leaves the machine without your action, and what does is said where you choose it.

- No account is needed. A Lichess account serves only what Lichess keeps to its members (your games there, your
  studies, its opening explorer, its puzzles online); it is linked in the browser, without a password, and its token
  stays in your profile, readable by you alone, revoked when you unlink it. Linked, RookStudio asks Lichess for your
  games in progress, to lock the aids while you play. Each other Lichess service (the cloud evaluations, the 7-piece
  tables, the explorer, the broadcasts) says what it sends when you first use it, and every request carries a
  User-Agent naming the program, never your personal data.
- chess.com is asked with a player's name only. Once you have shown your ratings on the Home page, they and your games in
  progress are asked for when that page opens, and every ten minutes while a game by correspondence lasts.
- Downloads happen when you ask for them: the assistant's model, Lichess's puzzles and evaluations, The Week in Chess, a
  chess.com player's games, FIDE's rating list, the endgame tables, an engine of *Popular engines…* (from its author's
  GitHub release, checked against its hash). None of these ships with RookStudio. *Popular engines…* reads its
  catalogue and the engines' latest releases on GitHub while its list is open; an engine added from it has its new
  versions looked for once a day, when the Engines page opens.
- RookStudio looks for its new versions only if you say so, once a day at most, and installs one only when it is signed
  with the project's key ([how](docs/design/updates.md)). *Report a problem…* opens a filled issue in your browser, to
  read before sending it: the program sends nothing itself.
- The analysis, the assistant, the reviews, the reports and the exports run on your machine.

## Building from source

A C++20 compiler (gcc, clang or Apple clang), CMake 3.24 or newer and Ninja; Python 3 for the test runner. SDL3, Dear
ImGui (docking branch), ImPlot, nanosvg, stb, md4c, Mbed TLS, libssh2, QR Code generator, tinygettext, zstd, zlib, the
LZMA SDK, llama.cpp and the Inter and Lucide fonts are downloaded by CMake at pinned versions.

```bash
# Linux
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/rookstudio

# macOS (Apple clang), a universal application
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build
open build/RookStudio.app

# Windows, cross-compiled from Linux with mingw-w64
cmake -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake
cmake --build build-win

# Windows, natively in MSYS2's UCRT64 shell: its gcc, cmake, ninja and make packages (and nasm, meson, pkgconf),
# for instance pacman -S mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,nasm,meson,pkgconf} make
# (meson's package brings MSYS2's Python with it, about 28 MB)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The videos beside a game, a game exported as a video, a lesson's recorded voice and the moves said aloud need FFmpeg
(reduced to what they use), dav1d, libopus and OpenH264, built from their release sources when `FCG_VIDEO` is on (the
default): that takes GNU make, and
nasm, meson and pkg-config for the x86 assembly, AV1 and the lessons' voice. Configure says which is missing and what it
leaves out without it; without GNU make it builds without them all, as `-DFCG_VIDEO=OFF` does, and the program then
says what is unavailable (`-DFCG_VIDEO_REQUIRED=ON`, the CI's, makes a missing make an error instead).

The assistant's runtime is built by default (`-DFCG_ASSISTANT=OFF` leaves it out), as shared libraries beside the
program, with llama.cpp's processor backend; `-DFCG_ASSISTANT_VULKAN=ON` adds its Vulkan backend (the Vulkan headers
and loader, glslc and SPIRV-Headers). The build also produces `fastchess`, the upstream command line tool from the same
sources, and the test programs:

```bash
cmake --build build --target check             # every test case of every program, each in a process of its own
./build/fcg-tournament-tests                   # the tournament library: schedules, journal, resume, pairings, ratings
./build/fcg-study-tests                        # databases, PGN, searches, the opening tree
./build/fcg-commentary-tests                   # the assistant's facts, templates and checker
./build/fcg-eboard-tests                       # electronic boards: the DGT protocol, following a board, matching its position
./build/fastchess-gui-tests                    # the program, including real tournaments with a mock engine
make -C app tests && ./app/fastchess-tests     # upstream fastchess tests, run from the repository root
```

The build goes through ccache when it is installed.

## Roadmap

RookStudio comes in previews, each a step of the plan:

- Preview 1: the views, databases and their searches, the notation written in place, the opening tree and repertoires,
  Lichess (the account, a player's games, the cloud evaluations and the tables, the broadcasts), the assistant.
- Preview 2: ChessBase databases and CTG books, games from their sources, the training of a repertoire, theory studies,
  four engines side by side, Lichess studies, Lichess's evaluations offline, the story of a game told by the model.
- Preview 3: the Training page (puzzles, your mistakes, guessing the moves, endgames against the tables, mates, board
  vision), the Play page (against an engine, and your games on Lichess), an engine as a Lichess bot, Lichess TV.
- Preview 4: the maintenance of a database, the advanced searches, players' dossiers, opening reports, crosstables,
  publishing (HTML, PNG and SVG, GIF, PDF), every move explained and the guided visit, practical moves, the Endgames
  tab, Lichess's arenas and Swiss tournaments, your engine on lichess.org's analysis board; and the repository made
  public.
- Preview 5: what the first testers reported, the Chess space's errors said with the action that repairs them, and a
  sturdier program (damaged databases and profile files, crashed engines).
- Preview 6: the Linux build running again on processors without AVX2.
- Preview 7: offline puzzles chosen by a range of ratings, Lichess's five levels of difficulty, and fastchess's latest
  fixes to the engines' processes.
- Preview 8: Scid databases, a tournament from the Board's position or from each of its candidate moves, and what
  fastchess-gui 0.6.11 to 0.6.13 brought (the engines kept on chosen cores, a PGN book's variations played as openings,
  a game alone on every hardware thread, a light window without a graphics card).
- Preview 9: races of puzzles, your own collections of exercises, Woodpecker sets, and what fastchess-gui 0.6.14 and
  0.6.15 brought (machines with an Ed25519 host key, a tournament deleted to the system's trash).
- Preview 10: analysis projects, a tree of candidate moves grown by your engines for hours; a card of your puzzle
  results; the polite form in every language; the website, rookstudio.eu, and its forum.
- Preview 11: managing databases: many games chosen, marked, copied or moved, headers edited over many games, the
  players and tournaments of a database, its report, its backups and versions; files opened from the file manager.
- Preview 12: the annotator's tools (score sheets, comments in several languages, folded variations, games merged and
  compared, earlier games, videos and recorded lessons), the Board's layouts, overlays and keys, the search by
  character and the games like this one, the analysis's new gestures and the problems, the openings' catalogue,
  repertoires proposed from your games and the book editor.
- Preview 13: DGT boards and their clock on the Board, and what fastchess-gui 0.6.17 brought: the screen saver and the
  display's sleep working again, the machine kept awake while a tournament plays. RookStudio keeps it awake while the
  night's analyses run too, and keeps the display on during a video, a lesson or a live game.
- Preview 14: the Board mended when a DGT board is plugged in but not yet opened, the Merida pieces among the sets built
  in, and an evaluation bar you can hide.
- Preview 15: training (hints in steps, courses from annotated games, calculation, positions played with a goal,
  exercises drawn from your databases, achievements) and play (classical time controls, a human-like opponent,
  practical chances and tactics left to find, a rating against engines, an opponent that talks, chess variants, a
  tournament of your own).
- Preview 16: Maia-3, a human-like opponent at any rating from 600 to 2600, in place of Maia 1; the opponent's moves
  said aloud, in eight languages, a man's or a woman's voice; the rail folded away by a click on its logo; downloads
  from Hugging Face mended; the likelihood of superiority rounded once; a native Windows build in MSYS2.
- Preview 17: reports and players (the themes of the games, texts kept with a database, team events and knockouts, a
  player's style and the quality of their moves, "Plays like", FIDE's list browsed, a player's FIDE history and photo,
  the places played on a map); Maia-3's games counted for your rating; every move said aloud again.
- Preview 18: legal moves no longer called illegal (a promotion an older engine writes in uppercase, a late answer after
  a takeback), an opponent's strength set by what each engine offers, and long engine libraries easier to browse.
- Preview 19: a game that goes on when an engine does not stop in time after a takeback, a board resized under the
  mouse, a shown line gone through with the arrows, and a tournament's stop that starts no other game.
- Preview 20: export (worksheets of exercises, the page layout, Word, QR codes, score sheets, a game as a video), a
  problem reported with a picture of the window, and Lichess's monthly files imported with their dates.
- Preview 21: RookStudio finds, downloads and installs its new versions itself, for those who ask it to; and a batch of
  Lichess's puzzles for each theme.
- Preview 22: chess.com (your ratings, your games in progress under its fair play rules, an opponent's games for their
  dossier, new games in one click), and more tactical ideas recognised in the comments and the exercises.
- Preview 23 adds a longer UCI check, a second time control for quick tests and a report you can share. It also
  includes Fastchess fixes and extra checks when installing updates.

Next, the Chess space's other batches of features, a preview every few batches: the assistant, then events,
more electronic boards, voice input and the commentary read aloud. Alongside, what testers report; the
assistant's comments in the six other languages of the interface, which needs phrasebooks for each and a new training of
its model; more of Lichess (the token's permissions, bookmarks synced both ways, notes on players). Then 1.0, when
RookStudio replaces fastchess-gui: a last fastchess-gui release pointing here, and its repository archived.

## Licence and credits

RookStudio is under the MIT licence, like fastchess (see [LICENSE](LICENSE)).

- [fastchess](https://github.com/Disservin/fastchess), by Disservin and its contributors (MIT), plays the tournaments,
  with the libraries it brings: chess-library, JSON for Modern C++, fmt, Pyrrhic.
- The libraries fetched at build time: SDL 3 (zlib), Dear ImGui and ImPlot (MIT), nanosvg (zlib), stb (MIT or public
  domain), md4c (MIT), Mbed TLS (Apache-2.0), libssh2 (BSD-3-Clause), QR Code generator (MIT), tinygettext (zlib), zstd
  (BSD-3-Clause), zlib (zlib), the LZMA SDK (public domain), llama.cpp and ggml (MIT).
- The reading of ChessBase databases is ported from cbvault (MIT); the CTG and Scid readers are written for RookStudio.
- The pieces: Cburnett by Colin M.L. Burnett (BSD 3-clause), Chessnut by Alexis Luengas (Apache 2.0), Celtic and
  Fantasy by Maurizio Monge (MIT), Merida by Armando Hernandez Marroquin (GPL 2 or later), as the Lichess project
  optimized them; the 3D board's pieces are clarkerubber's Staunton-Pieces (MIT), its tone mapping Benjamin Wrensch's
  AgX (MIT). The fonts: Inter (SIL Open Font License 1.1) and Lucide (ISC).
- The data: Lichess's named openings (chess-openings, CC0) are built in. Lichess's puzzles, evaluations and games (CC0)
  and its broadcasts (CC BY-SA 4.0), The Week in Chess (free for personal use), Lumbra's Gigabase (CC BY-NC 4.0) and
  FIDE's rating list are never shipped: they come only when you ask for them. The tie-breaks, performances and rating
  changes follow FIDE's regulations.
- The assistant's model, RookStudio commentary v11, is under the Apache-2.0 licence.

[gui/assets/ATTRIBUTION.md](gui/assets/ATTRIBUTION.md) gives every notice, and `sbom/` the components with their
versions. The screenshots show old masters' games (in the public domain), games of invented players and Gaia's own
games.
