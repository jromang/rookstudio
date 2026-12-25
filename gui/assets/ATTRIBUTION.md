# Assets

## 3D chess pieces (`board3d/pieces.bin`)

The Staunton pieces of clarkerubber's Staunton-Pieces (https://github.com/clarkerubber/Staunton-Pieces,
`Source/Staunton/*/*.STL`), simplified and packed by `tools/board3d/bake.cpp`. MIT license:

    The MIT License (MIT)

    Copyright (c) 2014 clarkerubber

    Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
    documentation files (the "Software"), to deal in the Software without restriction, including without limitation
    the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
    permit persons to whom the Software is furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all copies or substantial portions of
    the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
    WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
    COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
    OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## The 3D board's tone mapping (`gui/src/board3d/shaders/display.frag`)

AgX, Troy Sobotka's display transform (https://github.com/sobotka/AgX), as Benjamin Wrensch fitted it in his
"Minimal AgX implementation" (https://iolite-engine.com/blog_posts/minimal_agx_implementation), its look changed. MIT
license:

    MIT License

    Copyright (c) 2024 Missing Deadlines (Benjamin Wrensch)

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in
    all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

    All values used to derive this implementation are sourced from Troy's initial AgX implementation/OCIO config
    file available here: https://github.com/sobotka/AgX

## The LZMA SDK (`fcg_lzma`, from 7-Zip's sources)

The reading of .7z archives uses the LZMA SDK's 7z reader and LZMA/LZMA2 decoders by Igor Pavlov, from 7-Zip 24.09
(https://github.com/ip7z/7zip), placed in the public domain.

## SQLite (`fcg_sqlite`)

The analyses kept on the machine (analysis projects) are stored with SQLite 3.54.1 (https://www.sqlite.org), whose
authors have placed it in the public domain.

## The reader of ChessBase databases (`study/src/study/chessbase*.cpp`)

Its reading of CBH databases, of CBV and CBZ archives and of the framing of 2CBH's records is ported from cbvault 0.1.6
(https://github.com/itshak/cbvault: the crates cbvault, cbvault-format and cbvault-chess), whose readers of the CBH
format are themselves ported from cbformat of oschess-cb-bridge. MIT license:

    MIT License

    Copyright (c) 2026 cbvault Contributors
    Copyright (c) 2026 the oschess-cb-bridge contributors

    Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
    documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
    rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
    permit persons to whom the Software is furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all copies or substantial portions of
    the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
    WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
    COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
    OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## The reader of Scid databases (`study/src/study/scid.cpp`)

Written for RookStudio from the description of Scid's formats 4 and 5 in Scid's sources
(https://github.com/benini/scid: `codec_scid4.cpp`, `codec_scid5.h`, `bytebuf.h`, `game.cpp`, `position.cpp`), read
to understand the format; none of their code is copied.

## The reader of Maia's networks (`study/src/study/maia.cpp`)

Written for RookStudio from the description of Leela Chess Zero's weight format in its sources
(https://github.com/LeelaChessZero: `proto/net.proto` of lczero-common; `src/neural/encoder.cc`, `network_legacy.cc`,
`backends/blas/se_unit.cc` and `tables/policy_map.h` of lc0), read to understand the format, its input planes and its
policy's order; none of their code is copied. The networks themselves (Maia 1, CSSLab, GPL-3.0,
https://github.com/CSSLab/maia-chess) are not part of RookStudio: an earlier version downloaded them from their authors'
release; since Maia-3 took their place, the program no longer reads them.

## Maia-3's networks and their reader (`study/src/study/maia3.cpp`)

The human-like opponent plays with Maia-3 (CSSLab, University of Toronto, 2026; "Chessformer", arXiv 2605.19091), whose
code and weights are under the GNU Affero General Public License v3.0 (AGPL-3.0, https://github.com/CSSLab/maia3).
The weights are not part of RookStudio: the user downloads a model (`maia3-5m.pt`, `maia3-23m.pt`) from its authors'
pages on Hugging Face (https://huggingface.co/UofTCSSLab), at the revision RookStudio's catalogue names, and RookStudio
computes it with its own code, written for RookStudio from the paper's description of the model and the shapes of the
published tensors; none of the authors' code is copied or translated.

The human-like opponent's thinking time follows the rule of `think_time()` in femtochess's `maia3` crate (its budget
from the clock, the move's difficulty from the network's confidence, a spread from move to move), rewritten in C++ for
RookStudio under the MIT licence with the agreement of its author, given on 2026-12-13.

## Chess pieces (`pieces/<set>/*.svg`)

Five sets, embedded in the program and chosen in **Settings** > Appearance. Each is the version the lichess project
optimized for the web (https://github.com/lichess-org/lila, `public/piece/<set>/`, whose `COPYING.md` lists their
authors and licenses), unchanged.

| Set | Author | License |
|---|---|---|
| Cburnett (the default) | Colin M.L. Burnett | BSD 3-clause, below |
| Chessnut | Alexis Luengas (https://github.com/LexLuengas/chessnut-pieces) | Apache 2.0: [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt) |
| Celtic | Maurizio Monge (https://github.com/maurimo/chess-art) | MIT, below |
| Fantasy | Maurizio Monge (https://github.com/maurimo/chess-art) | MIT, below |
| Merida | Armando Hernandez Marroquin | GPL 2 or later: [licenses/GPL-2.0.txt](licenses/GPL-2.0.txt), below |

### Cburnett (`pieces/cburnett/`)

"Cburnett" set by Colin M.L. Burnett, from Wikimedia Commons
(https://commons.wikimedia.org/wiki/Category:SVG_chess_pieces), as optimized by the lichess project
(https://github.com/lichess-org/lila, `public/piece/cburnett/`).

The author offers the choice of GFDL 1.2+, CC BY-SA 3.0, BSD 3-clause or GPL 2+. They are used here under
the **BSD 3-clause license**:

    Copyright (c) 2006, Colin M.L. Burnett
    All rights reserved.

    Redistribution and use in source and binary forms, with or without modification, are permitted provided
    that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this list of conditions and
       the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and
       the following disclaimer in the documentation and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or
       promote products derived from this software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED
    WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
    PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
    ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED
    TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
    HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
    NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
    POSSIBILITY OF SUCH DAMAGE.

### Chessnut (`pieces/chessnut/`)

"Chessnut" set by Alexis Luengas (https://github.com/LexLuengas/chessnut-pieces), as optimized by the lichess
project (`public/piece/chessnut/`), under the **Apache License 2.0**:
[licenses/Apache-2.0.txt](licenses/Apache-2.0.txt).

    Copyright Alexis Luengas

    Licensed under the Apache License, Version 2.0 (the "License"); you may not use this file except in compliance
    with the License. You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software distributed under the License is distributed
    on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the License for
    the specific language governing permissions and limitations under the License.

### Celtic and Fantasy (`pieces/celtic/`, `pieces/fantasy/`)

"Celtic" and "Fantasy" sets by Maurizio Monge (https://github.com/maurimo/chess-art), as optimized by the lichess
project (`public/piece/celtic/`, `public/piece/fantasy/`), under the **MIT license**:

    Copyright (c) Maurizio Monge

    Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
    documentation files (the "Software"), to deal in the Software without restriction, including without limitation
    the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
    to permit persons to whom the Software is furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all copies or substantial portions of
    the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
    THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF
    CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
    IN THE SOFTWARE.

### Merida (`pieces/merida/`)

"Merida" set by Armando Hernandez Marroquin, as optimized by the lichess project (`public/piece/merida/`, from its
commit 5b44d719), under the **GNU General Public License, version 2 or any later version** (lichess's `COPYING.md`):
[licenses/GPL-2.0.txt](licenses/GPL-2.0.txt). The pictures are unchanged, and are their own source.

    Copyright (C) Armando Hernandez Marroquin

    This set is free software; you can redistribute it and/or modify it under the terms of the GNU General Public
    License as published by the Free Software Foundation; either version 2 of the License, or (at your option) any
    later version.

    It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty
    of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

## Sounds

The move sounds are made by the program as it runs (`gui/src/sound.cpp`): no sound file is shipped.

## Voices (`voices/<lang>-<voice>.opus`)

The voices of the moves said aloud, a man's and a woman's in each language of the interface, were made once by the
RookStudio project with Qwen3-TTS (https://github.com/QwenLM/Qwen3-TTS, Apache-2.0) by `tools/voices/make_voices.py`
from `tools/voices/phrasebook.json`: each voice designed from a description by Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign,
then every clip spoken by a clone of it made with Qwen/Qwen3-TTS-12Hz-1.7B-Base. The models are not shipped and
nothing runs them in the program; the clips they made, the words of the phrasebook and the packs are under the
program's license.

## The map of the places played (`study/data/countries-110m.txt`)

The countries of the map that a player's dossier and a database's Tournaments draw (#225) are Natural Earth's
"Admin 0 - Countries" at 1:110m, version 5.1.1 (https://www.naturalearthdata.com/, downloaded as
https://naciscdn.org/naturalearth/110m/cultural/ne_110m_admin_0_countries.zip, SHA-256
0f243aeac8ac6cf26f0417285b0bd33ac47f1b5bdb719fd3e0df37d03ea37110), which is in the public domain
(https://www.naturalearthdata.com/about/terms-of-use/). `tools/make_world_map.py` keeps their codes, names and outer
rings, in hundredths of a degree, Antarctica left out. The points of the countries too small for that scale, the
table of FIDE's federations and the names of countries that sites write are written for RookStudio, under the
program's license.

## Starter repertoires (`repertoires/*.pgn`)

Written for RookStudio from the lines of Lichess's chess-openings (https://github.com/lichess-org/chess-openings,
CC0-1.0), whose names they carry as comments, with the moves a repertoire needs after them; under the program's
license.

## Courses (`courses/*.pgn`)

`endgame-lessons.pgn`, the 18 endgame lessons, is written for RookStudio (its positions checked against the
tablebases), under the program's license. The three books are in the public domain: their authors died more than
70 years ago and they were published before 1931; all three were written in English, without a translator. Their
moves were converted from descriptive notation to SAN and played on a board; the notes are the authors', their
move references rewritten in SAN; the variations they propose became PGN variations; !, ?, !!, ??, !? and ?! became
$1 to $6; the scans' and transcribers' texts are not reproduced.

- `morphy-lowenthal.pgn`: J. Löwenthal, *Morphy's Games of Chess* (London, Henry G. Bohn, 1860; notes by Löwenthal,
  some by Morphy). Transcribed from the George Bell and Sons issue, London, 1898, the 1860 text reissued
  (https://archive.org/details/morphysgamesofch00morpiala), cross-checked with the New York edition of 1860
  (D. Appleton and Co., https://archive.org/details/bub_gb_yCUCAAAAYAAJ). 57 of its 205 games, those whose moves
  and notes could be made complete and proofread on the page images; misreadings of the scan corrected, a few
  notes and variations moved to the move they discuss, the event names written by us. The games at odds start
  from the book's position (SetUp and FEN headers). Löwenthal died in 1876, Morphy in 1884.
- `capablanca-chess-fundamentals.pgn`: José Raúl Capablanca, *Chess Fundamentals* (New York, Harcourt, Brace and
  Company, 1921). From Project Gutenberg's eBook #33870 (https://www.gutenberg.org/ebooks/33870), checked against
  the 1921 first printing scanned by Cornell University Library
  (https://archive.org/details/cu31924014756724): the 14 illustrative games and the five complete games of Part I,
  with all their notes (Sir George Thomas's in brackets in Example 55); one move and one misprint of the book
  corrected, footnotes put inline. Capablanca died in 1942.
- `lasker-common-sense.pgn`: Emanuel Lasker, *Common Sense in Chess* (London, Bellairs & Co., 1896). Transcribed
  from the 1896 first edition's page images (Biblioteka Uniwersytecka w Toruniu,
  https://archive.org/details/kpbc.umk.pl.Magazyn_392_POWER_004_07_264926), the notes' wording taken from the
  J. S. Ogilvie reprint of 1910 (https://archive.org/details/commonsenseinche00laskrich) put back into the 1896
  spelling: its complete games, short games and opening analyses (the analyses one game each, Lasker's "let us
  return to move N" as variations); misprints of both editions corrected where the position proves them, some
  headers (places, years, a player) added by us. Lasker died in 1941.

## Fonts (fetched at build time and embedded)

- **Inter** 4.1 by Rasmus Andersson (https://rsms.me/inter/), the text and titles (Regular, SemiBold, and Italic
  for the guide),
  under the SIL Open Font License 1.1: [licenses/Inter-OFL-1.1.txt](licenses/Inter-OFL-1.1.txt).
- **Source Serif 4** 4.005 by Frank Grießhammer, Adobe (https://github.com/adobe-fonts/source-serif), the text of the
  PDFs that ask for serifs (Regular, Semibold and Italic), under the SIL Open Font License 1.1:
  [licenses/SourceSerif-OFL-1.1.txt](licenses/SourceSerif-OFL-1.1.txt).
- **Lucide** 1.59 icon font (https://lucide.dev), the icons, under the ISC license:
  [licenses/Lucide-ISC.txt](licenses/Lucide-ISC.txt).

A system font (DejaVu Sans or Segoe UI Symbol) is merged in when present, for the few signs Inter lacks.

The PDFs RookStudio makes (Export, Print…) embed the glyphs of Inter or Source Serif they use, as their license allows, and those of the
system's Chinese font (the one the window shows Chinese with) when a page has Chinese characters; the diagrams, GIFs and
pages of HTML draw the piece set in use and carry its notice.

## Libraries fetched at build time

| Library | License |
|---|---|
| SDL 3.4.18 | zlib |
| Dear ImGui 1.92.9 (docking) | MIT |
| ImPlot 1.0 | MIT |
| nanosvg | zlib |
| stb_image (PNG and JPEG reading, for the engines' logos), stb_image_write (PNG writing, and the deflate of the PDFs' streams), stb_truetype (the outlines and widths of the fonts of the diagrams, GIFs and PDFs RookStudio makes) | MIT / public domain |
| libssh2 (master, e75fa9a), modified for the tunnel's memory (see cmake/patch_libssh2.cmake in the sources), with a cryptography backend for Mbed TLS 4 written for fastchess-gui | BSD-3-Clause, below |
| Monocypher 4.0.2 by Loup Vaillant, Michael Savage and Fabio Scotoni (Ed25519 signatures of the SSH client and of the new versions) | CC0-1.0 (public domain), or BSD-2-Clause |
| Mbed TLS 4.1.2 (TLS for lichess, cryptography for the tunnel) | Apache-2.0: [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt) |
| SQLite 3.54.1 (the analyses kept on the machine) | Public domain |
| QR Code generator 1.8.0 by Project Nayuki | MIT, below |
| md4c 0.5.2 by Martin Mitáš (the guide's Markdown) | MIT, below |
| hunspell 1.7.6 by Németh László and its contributors, after MySpell by Kevin Hendricks (the spelling of the comments) | Tri-licensed MPL 1.1 / GPL 2 / LGPL 2.1: used under the LGPL 2.1 or later, [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt), below |
| FFmpeg 9.1 by the FFmpeg developers, reduced to decoding (the videos attached to games, the FIDE players' photos) and to writing a lesson's voice in Ogg Opus and a game's video in MP4 | LGPL 2.1 or later, [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt), below |
| dav1d 1.5.5 by VideoLAN and the dav1d authors (AV1 videos) | BSD-2-Clause, below |
| OpenH264 2.7.0 by Cisco Systems, its encoder (a game exported as a video) | BSD-2-Clause, below |
| libopus 1.6.1 by Xiph.Org and the Opus authors (the voice of a lesson recorded on the board) | BSD-3-Clause, below |
| tinygettext | zlib, below |
| zstd 1.5.7 (the databases' compressed games; decompression only) | BSD-3-Clause, below |
| zlib 1.3.2 (gzip and zip files read when importing games) | zlib, below |
| llama.cpp 0.6.0 with ggml 0.26.0 (the assistant's language model, run in a process of its own) | MIT, below |

libssh2's license:

    Copyright (C) 2004-2007 Sara Golemon <sarag@libssh2.org>
    Copyright (C) 2005,2006 Mikhail Gusarov <dottedmag@dottedmag.net>
    Copyright (C) 2006-2007 The Written Word, Inc.
    Copyright (C) 2007 Eli Fant <elifantu@mail.ru>
    Copyright (C) 2009-2023 Daniel Stenberg
    Copyright (C) 2008, 2009 Simon Josefsson
    Copyright (C) 2000 Markus Friedl
    Copyright (C) 2015 Microsoft Corp.
    All rights reserved.

    Redistribution and use in source and binary forms, with or without modification, are permitted provided that
    the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this list of conditions and the
       following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
       following disclaimer in the documentation and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote
       products derived from this software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED
    WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
    PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY
    DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
    PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
    CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
    OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
    DAMAGE.

QR Code generator's license:

    Copyright © 2022 Project Nayuki. (MIT License)
    https://www.nayuki.io/page/qr-code-generator-library

    Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
    documentation files (the "Software"), to deal in the Software without restriction, including without limitation
    the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
    to permit persons to whom the Software is furnished to do so, subject to the following conditions:

    * The above copyright notice and this permission notice shall be included in all copies or substantial portions
      of the Software.

    * The Software is provided "as is", without warranty of any kind, express or implied, including but not limited
      to the warranties of merchantability, fitness for a particular purpose and noninfringement. In no event shall
      the authors or copyright holders be liable for any claim, damages or other liability, whether in an action of
      contract, tort or otherwise, arising from, out of or in connection with the Software or the use or other
      dealings in the Software.

md4c's license:

    Copyright © 2016-2024 Martin Mitáš

    Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
    documentation files (the “Software”), to deal in the Software without restriction, including without limitation
    the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
    to permit persons to whom the Software is furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all copies or substantial portions
    of the Software.

    THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED
    TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
    THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF
    CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
    DEALINGS IN THE SOFTWARE.

hunspell's notice: Copyright (C) 2002-2022 Németh László, after MySpell, Copyright (C) 2002 Kevin Hendricks. Its
library is compiled into RookStudio unchanged, from its 1.7.6 release (https://github.com/hunspell/hunspell); RookStudio
uses it under the GNU Lesser General Public License version 2.1 or later. RookStudio's own sources, which build it, are
public: the program can be rebuilt with another version of the library.

The spelling dictionaries are not part of RookStudio: each is downloaded only when you ask for it, from the
wooorm/dictionaries collection at a fixed commit, into your profile, and keeps its own license, shown before the
download: English (SCOWL, MIT and BSD), French (Grammalecte, MPL-2.0), German (igerman98, GPL-2.0 or GPL-3.0), Spanish
(RLA-ES, GPL-3.0, LGPL-3.0 or MPL-1.1), Italian (GPL-3.0), Portuguese of Brazil (VERO, LGPL-3.0 or MPL-2.0), Russian
(BSD-3-Clause).

FFmpeg's notice: FFmpeg is a trademark of Fabrice Bellard, originator of the FFmpeg project; its libraries are
copyright their authors (see its sources' CREDITS). RookStudio compiles in, unchanged, the libraries of FFmpeg 9.1
(libavformat, libavcodec, libavfilter, libswscale, libswresample, libavutil) configured for decoding only: the MP4/MOV,
MKV/WebM, Ogg, MP3 and WAV demuxers, the H.264, HEVC, VP8, VP9, WebP, AAC, MP3, Opus, Vorbis, FLAC and PCM decoders,
four audio filters (atempo, aresample, aformat and the buffers) and the file protocol, and to write a lesson's voice,
its libopus and AAC encoders, its Ogg and MP4 muxers, without its GPL or non-free parts. It uses
them under the GNU Lesser General Public License version 2.1 or later. Their exact source is FFmpeg's release
https://ffmpeg.org/releases/ffmpeg-9.1.tar.xz (SHA-256 1a4d394ae63d190a526cd052eb4415c156b5c5e2df37efab41a7de0b8fde2433),
and the options it is built with are in cmake/ffmpeg.cmake of RookStudio's sources, which are public: the program can be
rebuilt with another version of the libraries.

dav1d's license (BSD-2-Clause), its release https://code.videolan.org/videolan/dav1d/-/archive/1.5.5/dav1d-1.5.5.tar.gz
compiled in unchanged:

    Copyright © 2018-2025, VideoLAN and dav1d authors
    All rights reserved.

    Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
    following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
       disclaimer.

    2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
       following disclaimer in the documentation and/or other materials provided with the distribution.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
    INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
    DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
    SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
    SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
    WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
    OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

OpenH264's license (BSD-2-Clause), its encoder compiled in unchanged from its release
https://github.com/cisco/openh264/archive/refs/tags/v2.7.0.tar.gz:

    Copyright (c) 2013, Cisco Systems
    All rights reserved.

    Redistribution and use in source and binary forms, with or without modification,
    are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice, this
      list of conditions and the following disclaimer.

    * Redistributions in binary form must reproduce the above copyright notice, this
      list of conditions and the following disclaimer in the documentation and/or
      other materials provided with the distribution.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
    ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
    WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
    DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
    ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
    (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
    LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
    ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
    (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
    SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

libopus's license (BSD-3-Clause), its release https://downloads.xiph.org/releases/opus/opus-1.6.1.tar.gz compiled in
unchanged:

    Copyright 2001-2023 Xiph.Org, Skype Limited, Octasic,
                        Jean-Marc Valin, Timothy B. Terriberry,
                        CSIRO, Gregory Maxwell, Mark Borgerding,
                        Erik de Castro Lopo, Mozilla, Amazon

    Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
    following conditions are met:

    - Redistributions of source code must retain the above copyright notice, this list of conditions and the following
      disclaimer.

    - Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
      following disclaimer in the documentation and/or other materials provided with the distribution.

    - Neither the name of Internet Society, IETF or IETF Trust, nor the names of specific contributors, may be used to
      endorse or promote products derived from this software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS ``AS IS'' AND ANY EXPRESS OR IMPLIED
    WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
    PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
    INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
    GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
    LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
    OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

    Opus is subject to the royalty-free patent licenses which are specified at:
    Xiph.Org Foundation: https://datatracker.ietf.org/ipr/1524/
    Microsoft Corporation: https://datatracker.ietf.org/ipr/1914/
    Broadcom Corporation: https://datatracker.ietf.org/ipr/1526/

tinygettext's license (zlib):

    Copyright (c) 2004-2016 Bastiaan Zapf, Christoph Sommer, Georg Kilzer, Ingo Ruhnke, Mathnerd314, Matt McCutchen,
    Matthias Braun, Nathan Phillip Brink, Poren Chiang, Ravu al Hemio, Ryan Flegel, Tim Goya, Tobias Markus,
    Wolfgang Becker

    This software is provided 'as-is', without any express or implied warranty. In no event will the authors be held
    liable for any damages arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose, including commercial applications, and to
    alter it and redistribute it freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not claim that you wrote the original
       software. If you use this software in a product, an acknowledgement in the product documentation would be
       appreciated but is not required.
    2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original
       software.
    3. This notice may not be removed or altered from any source distribution.

zstd's license:

    BSD License

    For Zstandard software

    Copyright (c) Meta Platforms, Inc. and affiliates. All rights reserved.

    Redistribution and use in source and binary forms, with or without modification,
    are permitted provided that the following conditions are met:

     * Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.

     * Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.

     * Neither the name Facebook, nor Meta, nor the names of its contributors may
       be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
    ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
    WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
    DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
    ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
    (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
    LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
    ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
    (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
    SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

zlib's license:

    Copyright notice:

     (C) 1995-2026 Jean-loup Gailly and Mark Adler

      This software is provided 'as-is', without any express or implied
      warranty.  In no event will the authors be held liable for any damages
      arising from the use of this software.

      Permission is granted to anyone to use this software for any purpose,
      including commercial applications, and to alter it and redistribute it
      freely, subject to the following restrictions:

      1. The origin of this software must not be misrepresented; you must not
         claim that you wrote the original software. If you use this software
         in a product, an acknowledgment in the product documentation would be
         appreciated but is not required.
      2. Altered source versions must be plainly marked as such, and must not be
         misrepresented as being the original software.
      3. This notice may not be removed or altered from any source distribution.

      Jean-loup Gailly        Mark Adler
      jloup@gzip.org          madler@alumni.caltech.edu

llama.cpp's and ggml's license:

    MIT License

    Copyright (c) 2023-2026 The ggml authors

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.
