# The motifs added to the commentary's

The facts of `commentary/` came from the Rust prototype (#35). #206 added those below; the prototype stays the
reference of the others (`commentary/tests/golden_tests.cpp`, which switches these off). They are declared in
`tools/port/gen_facts.py` (`OURS`), found in `line.cpp`, `structure.cpp` and `tactics.cpp`, and each has its words in
both phrasebooks, in the prompt and in the checker.

| Motif | Told when |
|---|---|
| Interference | the line puts a piece between a bishop, rook or queen and what it guards, and takes that, or mates there; not when the piece that shut the line then takes itself, which is a fork |
| X-ray | a piece goes to a square, an enemy piece takes there, and a bishop, rook or queen behind it on the same line takes last |
| Desperado | a piece that has no way out, or is one of two that cannot both be saved, takes something worth less than itself and is taken for good; not with check nor to mate, which is a sacrifice |
| Pawn shield torn open | a piece given for one of two pawns or more in front of the king, taken by the king or by another of those pawns, the next move checking; taken by a piece, it is a deflection |
| Classic bishop sacrifice | the same with the bishop on h7 or h2 against the castled king, the knight or the queen checking next |
| Ladder mate, mate by double check | the mate's name, within three moves |
| Rooks doubled | one behind the other on a file without a pawn of theirs, as a feature the line creates |
| A piece brought to the centre | a knight or a bishop on d4, e4, d5 or e5, safe, that no pawn drives away at once; never the reason a tactic is met with |

## Measured

On one Lichess puzzle in three of the file of November 2026 (2,064,510), each solution's facts against Lichess's
themes, on 25 December 2026:

| | Found | Of them, Lichess says so too | Of Lichess's, found |
|---|---|---|---|
| X-ray | 7,072 | 99.1 % | 94.9 % |
| Mate by double check (theme `doubleCheck`, mates or not) | 2,000 | 99.5 % | |
| Interference | 982 | 70.8 % | 24 % of the 2,846 where the solver's own move shuts the line |

Lichess's `interference` also says that the opponent's last move shut its own piece's line, which is most of it, and
does not say the lines shut to mate: those found alone were read, six of six were interferences. Lichess has no theme
for the others; samples of each were read, and the first two versions of the desperado (plain trades) and of the shield
(rooks drawn away from the back rank) narrowed after it.

On the 9,311 moves of the prototype's training cases (Lichess games of January 2013), 37 comments of the templates
change and 132 prompts of the language model do. Trained without these motifs, the model (commentary v11) had 92.5 % of its
comments on such moves taken by the checker, 93.9 % on the same moves before, 8 of which had nothing to explain then.
