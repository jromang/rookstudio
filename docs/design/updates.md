# RookStudio's updates of itself

What `gui/src/self_update.*` does and why (#233, mockup M35). The guide's *Version and new versions* says how it is used.

## What is trusted

The program asks GitHub's API for the latest release and downloads its files over TLS. That alone would trust whoever
can change a release's files. So the release workflow signs the list of the archives' SHA-256:

- `SHA256SUMS.txt`, a line per archive, whose name has the version: `rookstudio-v0.7.1-linux-x86_64.tar.gz`;
- `SHA256SUMS.txt.sig`, its Ed25519 signature, 64 bytes, made by `openssl pkeyutl -sign -rawin`.

The program downloads both first and checks the signature with the public keys in `publicKeys()` (Monocypher, already
there for the SSH client). Then the archive, whose SHA-256 must be the one listed under its name. The name being signed,
an older version's list cannot pass for a newer one. A version not newer than the one that runs is never offered.

The private key is the secret `UPDATE_KEY` of the repository's `release` environment, which GitHub gives to runs of tags
`v*` alone; the maintainer keeps a copy. This protects from a file changed in a release. It does not protect from someone
who holds the maintainer's GitHub account: they could tag a version and have it signed.

### Changing the key

1. `openssl genpkey -algorithm ed25519 -out new-key.pem`; its public half:
   `openssl pkey -in new-key.pem -pubout -outform DER | tail -c 32 | xxd -p -c 64`.
2. Add the public half to `publicKeys()`, beside the old one, and publish a version signed with the **old** key.
3. Once that version is out, replace the secret with the new key. The versions before it can no longer update
   themselves: they say that the file is not signed, and offer the download page.
4. Remove the old public half in a later version. After a leak, do 2 to 4 at once and say so in the release notes.

The release job checks that the program it publishes knows the key it signs with.

## What is replaced

Not the folder: in the portable mode it holds the user's profile, engines and books, and someone may have unpacked the
archive on their desktop. `FILES.txt`, in every archive, lists its files with their SHA-256 (`tools/file_list.py`):

- a file whose SHA-256 is the same in both versions stays in place. From a preview to the next one that is nearly all of
  them on Linux; on Windows too since the linker no longer writes the date in the libraries (`--no-insert-timestamp`);
- a new file cannot replace a user's file of the same name.
  Each file to exchange is checked against its SHA-256 again at installation, the program last.
- those the new version no longer lists are moved away: ggml loads every `ggml-cpu-*` library it finds, an old one too.

On macOS the application is one unit, exchanged whole with its seal; the list in its `Contents/Resources` tells which
version it is.

A program without `FILES.txt`, built from its sources or packaged by a distribution, does not update itself.

## How

Everything is in `.rookstudio-update`, in the program's folder, so that a rename is enough:

| | |
|---|---|
| `download/` | the list, its signature and the archive, kept after a cut to go on from there |
| `new/` | the version unpacked and checked, file by file against its `FILES.txt` |
| `previous/` | the files replaced, for *Go back to…*, until the next update |
| `state.json` | the version ready, the one kept, whether an install is under way, why the last one failed |

Each instance of RookStudio locks the update folder while preparing or discarding a download.

The install runs in the program itself, at the very end of `main()`, or before its window opens when a version was ready
and the program had been stopped without closing. A program that runs can be renamed on every system, not overwritten on
Windows. Each exchange leaves the program in place at every moment: a hard link then a rename on Linux, `ReplaceFile`
on Windows, `renamex_np(RENAME_SWAP)` for macOS's application; two renames where the disk has no such thing (exFAT).

`state.json` says that an install is under way before the first exchange. A start that reads it finishes the exchanges
(what is no longer in `new/` is already in place), or puts everything back when that fails. The program is linked with
three of ggml's libraries: a cut between them and the program, a few milliseconds, only when a version changes them, is
the one case where the program may not start; `previous/` then has the files to put back by hand.

An install waits until no other process of this program runs, window or tournament left playing: each holds a shared lock
on the program's file (a named mutex on Windows, `InUse`).

## Trying it

`FCG_UPDATE_API` names another address in GitHub's place, whose files are then taken from under that same address; the
signature is still checked with the program's keys. The tests (`gui/tests/self_update_tests.cpp`) use keys of their own,
cut the install before each of its steps, and replace a program that runs.
