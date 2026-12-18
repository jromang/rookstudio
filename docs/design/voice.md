# The moves said aloud

The voice says the moves, the end of a game and the user's clock, so that a game can be followed without looking at
the screen (#250, the first part of #133; mockup M29, its fourteen points decided as proposed on 12 December). The
code: `gui/src/voice.*` (what is said: the clips of a move, an end, the clock; who is said where; a pack's index; the
phrasebook's words; without ImGui and without sound), `gui/src/voice_pack.*` (the packs built in, one decoded at a
time, the sentences said), `gui/src/sound.*` (the voice's own audio stream), `gui/src/view_voice.cpp` (the settings'
row and card, where it speaks, Alt+S, Ctrl+K, the game's card). The clips: `tools/voices/` and `gui/assets/voices/`.

## The clips

Made once by `tools/voices/make_voices.py` from `tools/voices/phrasebook.json`, with Qwen3-TTS (Apache-2.0): per
language, a man's voice (the default) and a woman's, each designed from a description then cloned, so that all the
clips of a voice share one voice. The ids, the same in every language (`voice::allClipIds()`, 180 of them):

| Ids | What they say |
|---|---|
| `sq.<square>.mid`, `sq.<square>.end` | the 64 squares, inside a sentence and at its end ("ee five," / "ee five.") |
| `file.<a-h>`, `rank.<1-8>` | a file's letter, a rank's figure: a capture by a pawn, a piece told apart |
| `piece.<K,Q,R,B,N>` | the pieces |
| `takes` | the capture |
| `castle_short.mid/.end`, `castle_long.mid/.end` | "Castles kingside", "Castles queenside" |
| `en_passant.mid/.end` | "en passant" |
| `promo.<Q,R,B,N>.mid/.end` | the piece a pawn becomes |
| `check`, `mate` | "check", "checkmate", always last |
| `white_wins` `black_wins` `draw` `white_resigns` `black_resigns` `white_time` `black_time` `stalemate` `repetition` `fifty` `material` `agreed` | the end |
| `minute`, `seconds` | "One minute left", "Ten seconds" |

The phrasebook's words carry each language's grammar ("euh" for e in French, "{file}{rank}" without a space in
Chinese); a test checks that every id the program can say is in every language of the phrasebook, and in every pack
built in.

## A move, in clips

`voice::moveClips(before, move)`, in every language the same order:

- a piece: `piece.N`, its file and/or rank when the SAN needs them to tell it from another (the file when it does,
  else the rank, else both), `takes` for a capture, its square;
- a pawn: its square alone; a capture `file.d takes sq.e5`; en passant then `en_passant`; a promotion, its square
  then `promo.Q` ("e8, queen");
- castling: `castle_short` or `castle_long`, the rook's side of the king telling which, in Chess960 as in chess
  (chess.hpp writes castling as the king taking its rook);
- then `check` or `mate`.

The last clip with two forms takes its `.end` form when nothing follows it, every other its `.mid` form. A game of one
of Lichess's variants is not said (a drop has no clips): its moves keep their sounds.

## A pack

`<lang>-<voice>.opus`: every clip end to end, 120 ms apart, one Ogg Opus stream (24 kbit/s, mono); `<lang>-<voice>
.json`: `{"version":1,"language":"fr","voice":"m","checked":true,"gap_ms":120,"clips":{"sq.e5.mid":[start_ms,end_ms],
...}}`. Every pack in `gui/assets/voices` when the build is configured is embedded (`cmake/embed_binary.cmake`, the
list in `generated/voice_files.cpp`), with the phrasebook for the words the interface shows; a pack not made yet is
left out, and its language says it has no voice. `"checked": false` (no native speaker has listened to it yet) shows
"not yet checked by ear" beside the voice.

For the French packs (#133), the packer pads the edges of the move clips, counting the quiet samples already
there. The pause between a rook and its file or rank is about 130 ms, and the pause before check about 160 ms.
The 120 ms between clips in the stream is outside the indexed spans and never played. The isolated e is shortened
and faded. For e5 and g7, each voice uses its own separate letter and number recordings, with a short pause between
them. The two forms of those squares share the same recording and differ in their trailing pause.

To rebuild from a complete set of the original WAVs, run
`python tools/voices/make_voices.py --work DIR --langs fr --pack-only` with NumPy, SoundFile and FFmpeg.
The source WAVs remain unchanged. The voice tests measure the pauses after decoding both embedded streams.

A pack is decoded at its first use (a sentence to say, the sounds' Try, a game followed where the voice is ticked),
in the background, by the program's FFmpeg (the native Opus decoder and the Ogg demuxer of #186, read from memory),
into 16-bit mono samples at 24 kHz (Opus at 24 kbit/s keeps nothing above 12 kHz): the language of the interface and
the voice chosen, one pack at a time, the others staying compressed. Nothing is decoded at the program's start.
Without FFmpeg (`FCG_VIDEO` off), without the pack, or with a damaged one, the voice is unavailable, the sounds'
card and the game's card say why, and the moves keep their sounds.

## Decisions

- **A sentence is heard whole.** A new sentence while one is heard waits for its end, the newest only: with both
  sides said, the user's move then the engine's quick reply are both heard; the voice is never more than one sentence
  behind the board. The voice has its own audio stream on the sounds' device, so a knock played meanwhile does not
  cut it. Alt+S and Try cut what is heard: they are asked for. Each sentence put is flushed (`SDL_FlushAudioStream`):
  the device plays at its own rate (44.1 or 48 kHz), and SDL's resampler keeps the last samples of an unflushed
  stream for what comes next; unflushed, the stream never emptied, and every sentence after the first waited for good,
  shown as said but never heard (#133, preview 16; `voice_tests.cpp` checks it through SDL's disk audio driver).
- **The words shown are written, the words said are spelled.** The player's line above the board and the electronic
  board's card show the sentence as a player reads it, its squares as the board writes them ("Cavalier prend e5,
  échec"); the phrasebook's spellings ("euh cinq", "ee five") are for the voice, and the sounds' card shows them where
  it explains how a square is said (#133).
- **A run of moves says nothing.** On the Board (the study's moves, a broadcast's game followed), a move forward less
  than 0.35 s after the one before is part of a run (an arrow held, the wheel): nothing is said, and the sentence
  under way is cut. Moves that arrive (an engine's, a broadcast's) are never a run: the rule is the Board's
  navigation only.
- **The clock.** The user's clock, in a game against an engine (with a clock, not at a fixed time a move) or live on
  Lichess: "One minute left" as it passes under 60 s, in a game that began with more than a minute (a one-minute
  game would say it at its first second); "Ten seconds" under 10 s. Each once, said again when an increment brought
  the clock back over twice its mark (2 minutes, 20 seconds). A game shown with its clock already under a mark says
  nothing of it. The two ticks of the low clock are not played while the voice says the clock.
- **The end.** In a game against an engine or on Lichess, the end is said when the game is over, its reason from the
  game (a resignation, a time, an agreement) or from its last position (mate, stalemate, the fifty moves, the
  material, the repetition): "Black resigns. White wins.", "Draw by repetition.". Elsewhere (the study Board, Live,
  training), a move that ends the game by its position says the end after it.
- **Who.** Against an engine, on Lichess and in training, the opponent's moves (both sides' when chosen); the user's
  side in training is the side at the bottom of the board, as every session turns it. Where nobody plays (Live, the
  big screen, the study Board, a Lichess game watched), every move.
- **A broadcast's game followed on the Board is Live's**, for its sounds and its voice: every move as it comes.
- **Fair play.** On Lichess, only the moves, the user's clock and the end, as on the board; never an evaluation.

## Measured

On 12 December 2026, on the development machine (32 threads, busy with other work meanwhile), the program built in
Release:

| | |
|---|---|
| A pack | `fr-m`: 180 clips, 142 s of sound, 432 KB of Ogg Opus (24 kbit/s); its index 5.7 KB |
| Its sound | 96.4 % of its energy under 4 kHz, 0.8 % between 8 and 12 kHz, 0.001 % above: decoded at 24 kHz, nothing is lost |
| Decoding it | 120 to 155 ms on one core, in the background (three runs of the test "the French packs decoded") |
| Its memory | 6.5 MB (16-bit samples); one pack at a time |
| A sentence | "Cavalier prend euh cinq, échec": 4 clips, 2.46 s |
| The start | unchanged: the same memory after 3 s (166 MB) with the voice ticked at every place and at none, the window in about 75 ms either way; nothing is decoded until the first sentence or the first game followed where the voice is ticked |
| The program | 0.6 MB larger with one pack (its 432 KB and the code); about 7 MB with the sixteen |
