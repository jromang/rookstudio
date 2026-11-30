# Makes the Scid test databases from our own games, with Scid itself (https://github.com/benini/scid, commit
# 4a0d935680980ef135db089d7292bac18f76b1ca, built with Tcl only):
#
#   scid make_scid.tcl <empty folder> study/tests/data/games.pgn study/tests/data/scid/scidtest.pgn
#
# For each format (4 and 5): the database, its games imported from the files in turn (format 4 leaves out the
# Chess960 games), the first game of the last file flagged W and T, its last game marked deleted, and Scid's PGN export
# of every game (the deleted one included) beside it.
#
# The archives of the same databases, with readme.txt (a line of text) beside them:
# - scidtest4.zip (zip -X -9 -r): the database in a folder "Scid test", and a Mac's copy of a resource fork,
#   "__MACOSX/Scid test/._scidtest4.si4" (33 bytes of text);
# - scidtest5.7z: LZMA2, solid (7z a -m0=lzma2 -mx=9 -ms=on), readme.txt first;
# - scidtest4.7z: LZMA, each file in a folder of its own (7z a -m0=lzma -mx=9 -ms=off), readme.txt first.
set dir [lindex $argv 0]
set pgns [lrange $argv 1 end]
foreach {codec name} {SCID4 scidtest4 SCID5 scidtest5.si5} {
    set db [sc_base create $codec [file join $dir $name]]
    foreach p $pgns {
        set got [sc_base import $db $p]
        puts "$codec import $p: $got"
        set last [lindex $got 0]
    }
    set n [sc_base numGames $db]
    puts "$codec games: $n"
    sc_base gameflag $db $n set D
    sc_base gameflag $db [expr {$n - $last + 1}] set T
    sc_base gameflag $db [expr {$n - $last + 1}] set W
    sc_base switch $db
    sc_base export filter PGN [file join $dir [file rootname $name]-export.pgn] -comments 1 -variations 1 -symbols 1
    sc_base close $db
}
exit
