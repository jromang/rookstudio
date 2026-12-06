# The profile's storage

What the profile keeps in files and what it keeps in SQLite databases, and why (#230). SQLite 3.54.1 (public domain,
the amalgamation's library only: `fcg_sqlite`) came in with the analysis projects (#200).

## The rules

- A file replaced whole goes through `tour::replaceFile`: written beside it, synced, renamed over it, its folder synced.
  After a crash it is the old file or the new one, never a mix.
- A log appended line by line (`appendJsonLine`, JSON lines) is synced at each line: an answer said saved survives a
  power loss, and a line cut short by a crash is skipped when read and ended before the next one (#136).
- A log that a checkpoint counts (the preparation of Lichess's evaluations, the explorer evaluations' rows) is synced
  before the checkpoint is saved: after a power loss the log holds at least what the checkpoint claims.
- A file renamed into place (a Polyglot book written) is synced before the rename, and its folder after.
- A SQLite database is one file per feature, not one for the profile: a cache can be deleted without touching the
  user's work, a damaged one never takes another with it, and each keeps its own lock and sync. The user's work is
  written with `synchronous=FULL`; a cache with `NORMAL`, where a power loss may lose the last answers but never damages
  the database.
- A store moved into a database reads the old files the first time it needs them and keeps them where they are: the
  move never deletes anything.

## The databases

| File | What | Code |
|---|---|---|
| `kept-analyses/analyses.db` | the analysis projects' graph of positions: searches by engine, moves, marks, the explorer's answers (#200) | `study/src/study/analysis_store.*` |
| `lichess-cache/answers.db` | Lichess's answers kept so that a position is asked once: the tables' and their main line for good, the cloud's a month, the explorer's for the opening report (#230) | `study/src/study/answer_store.*`, `gui/src/view_board_online.cpp`, `gui/src/opening_report.cpp` |

The answers' database is opened and closed at each call: the answers are asked one position at a time, from the window
and from jobs, and nothing stays open between them. Two programs on one profile, or a job and the window, wait for each
other (a busy timeout of 5 seconds) and lose nothing. A database that cannot be read gives no answer, and Lichess is
asked again. Before it, each answer was a file of its own (`lichess-cache/<kind>/<hash>.json`): three syncs per answer,
thousands of small files, never pruned.

## What stays in files, and why

| Store | Why it stays |
|---|---|
| `settings.json`, `lichess.json`, `chesscom.json`, `play.json`, `training.json` and the other settings | small, rarely written, readable and editable by hand |
| Repertoires and theory studies (PGN) | the user's own files, opened by other programs |
| The study databases, the opening tree, Lichess's evaluations kept offline | formats made for millions of games and positions, read memory-mapped; a general database would be slower and larger |
| Tournament folders | shared with fastchess-gui and its tools |
| `analyses/<key>.json`, one per game reviewed | a document read whole when its game is opened; the scans that read them all (mistakes, dossier) run in jobs |
| The cards: each repertoire's `.training.json`, `puzzles/review.json`, `mistakes/exercises.json`, `endgames/record.json`, Woodpecker sets, collections | rewritten whole at each answer, which takes milliseconds at their size; readable, and checked byte for byte by `card_files_tests.cpp` |
| The JSON-lines logs: `puzzles/results.jsonl`, `races.jsonl`, `play/games.jsonl`, `guess/games.jsonl`, `mistakes/answers.jsonl`, the repertoires' `.reviews.jsonl` | appended, now synced; a line cut short is skipped |
| `lichess-cache/studies/*.pgn`, `account.json`, `fide.json`, `lichess-cache/evaluations/` | whole documents, or bulk files with their own checkpoints |

What would move one of them: `puzzles/results.jsonl` is read whole when the Home page first counts the day's review;
with a year of fifty puzzles a day (about 18 000 lines, 6 MB) that reading is to be measured, and moved to a database
(or read in a job) if it is felt. The cards would move if a set grew past what a whole rewrite at each answer allows.
