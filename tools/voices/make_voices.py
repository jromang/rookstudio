#!/usr/bin/env python3
"""Make the clips of the moves said aloud (#250) from tools/voices/phrasebook.json.

Run by hand, never by the CI; the clips it writes are committed (gui/assets/voices). Needs Python 3.12 with qwen-tts
(Qwen3-TTS, Apache-2.0), torch, numpy and soundfile, and ffmpeg with libopus:

    uv venv --python 3.12 venv && . venv/bin/activate && uv pip install qwen-tts
    python tools/voices/make_voices.py --langs fr,en --voices m,f --work /some/scratch

For each language and voice: a voice designed once from a description (Qwen3-TTS VoiceDesign), its reference kept in
the work folder (reused when there), then every clip spoken by a clone of it (Qwen3-TTS Base), so that all the clips
of a voice share one voice. Each clip is trimmed of its silence, brought to one loudness and faded in and out; the
clips are put end to end, 120 ms apart, into one Ogg Opus file per language and voice (<lang>-<voice>.opus) with its
index (<lang>-<voice>.json: each clip's id and its start and end in milliseconds). The work folder keeps each clip's
WAV: a run stopped goes on where it was, and a clip removed from it is made again. The processor only (CUDA hidden):
on this machine the GPU is often busy.
"""
import argparse
import json
import os
import subprocess
import sys
import time

os.environ["CUDA_VISIBLE_DEVICES"] = ""

GAP_MS = 120          # silence between two clips of a pack
FADE_MS = 8           # fade in and out of each clip
PEAK = 0.7            # each clip's peak after normalising
TRIM_THRESHOLD = 0.02  # silence: below this share of the clip's peak
TRIM_KEEP_MS = 25     # silence kept at each end
OPUS_BITRATE = "24k"

DESCRIPTIONS = {
    "m": "A calm, clear man in his forties, {who}, speaking at a steady, moderate pace, like an arbiter announcing "
         "chess moves.",
    "f": "A calm, clear woman in her thirties, {who}, speaking at a steady, moderate pace, like an arbiter announcing "
         "chess moves.",
}


def clips(lang):
    """Every clip of a language: (id, text), in the order of the pack."""
    zh = lang.get("square") == "{file}{rank}"
    comma, stop = ("，", "。") if zh else (",", ".")
    out = []
    files = "abcdefgh"
    for f in range(8):
        for r in range(8):
            spoken = lang["square"].format(file=lang["files"][f], rank=lang["ranks"][r])
            sq = f"{files[f]}{r + 1}"
            out.append((f"sq.{sq}.mid", spoken + comma))
            out.append((f"sq.{sq}.end", spoken + stop))
    for f in range(8):
        out.append((f"file.{files[f]}", lang["files"][f]))
    for r in range(8):
        out.append((f"rank.{r + 1}", lang["ranks"][r]))
    for p, word in lang["pieces"].items():
        out.append((f"piece.{p}", word))
    out.append(("takes", lang["words"]["takes"]))
    for key in ("castle_short", "castle_long", "en_passant"):
        out.append((f"{key}.mid", lang["words"][key] + comma))
        out.append((f"{key}.end", lang["words"][key] + stop))
    for p, word in lang["promotion"].items():
        out.append((f"promo.{p}.mid", word + comma))
        out.append((f"promo.{p}.end", word + stop))
    out.append(("check", lang["words"]["check"] + stop))
    out.append(("mate", lang["words"]["mate"] + stop))
    for key, sentence in lang["sentences"].items():
        out.append((key, sentence))
    return out


def shape(w, sr, np):
    """A clip trimmed of its silence, brought to PEAK, faded in and out."""
    peak = float(np.max(np.abs(w))) if len(w) else 0.0
    if peak <= 0:
        return w
    idx = np.where(np.abs(w) > TRIM_THRESHOLD * peak)[0]
    keep = int(TRIM_KEEP_MS * sr / 1000)
    w = w[max(0, idx[0] - keep): min(len(w), idx[-1] + keep)]
    w = w * (PEAK / peak)
    fade = min(len(w) // 2, int(FADE_MS * sr / 1000))
    if fade > 0:
        ramp = np.linspace(0.0, 1.0, fade, dtype=w.dtype)
        w[:fade] *= ramp
        w[-fade:] *= ramp[::-1]
    return w.astype(np.float32)


def french_clip(cid, w, sr, folder, np, sf):
    """Keep the pauses inside the indexed spans. Playback skips the gaps between spans (#133)."""
    ms = sr // 1000

    def letter(file):
        sound, rate = sf.read(os.path.join(folder, f"file.{file}.wav"), dtype="float32")
        if rate != sr:
            raise ValueError(f"{file}: expected {sr} Hz")
        if file == "e":
            # The sustained "euh" sounds like hesitation. Keep its onset and a short vowel.
            start = np.flatnonzero(np.abs(sound) > 0.02)[0]
            sound = sound[max(0, start - 25 * ms):start + 185 * ms]
            fade = min(30 * ms, len(sound))
            sound[-fade:] *= np.linspace(1, 0, fade)
        return sound

    if cid == "file.e":
        w = letter("e")
    if cid.startswith(("sq.e5.", "sq.g7.")):
        # Say the letter distinctly before the s of cinq/sept, using the same speaker.
        rank, rate = sf.read(os.path.join(folder, f"rank.{cid[4]}.wav"), dtype="float32")
        if rate != sr:
            raise ValueError(f"{cid}: expected {sr} Hz")
        w = np.concatenate((letter(cid[3]), np.zeros(35 * ms, dtype=w.dtype), rank))

    # Do not double an existing breath. Keep the piece and its disambiguation distinct,
    # and leave more time before the check or mate call.
    head, tail = 0, 0
    if cid.startswith("piece."):
        tail = 65
    elif cid.startswith(("file.", "rank.")):
        head, tail = 65, 65
    elif cid == "takes":
        head, tail = 55, 55
    elif cid.startswith("sq."):
        head, tail = 55, 55 if cid.endswith(".mid") else 0
    elif cid in ("check", "mate"):
        head = 105
    if not (head or tail):
        return w
    active = np.flatnonzero(np.abs(w) > 0.02)
    return np.pad(w, (max(0, head * ms - active[0]), max(0, tail * ms - (len(w) - 1 - active[-1]))))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--langs", default="fr,en,de,es,it,pt,ru,zh")
    ap.add_argument("--voices", default="m,f")
    ap.add_argument("--work", required=True, help="a scratch folder: references and each clip's WAV")
    ap.add_argument("--out", default=os.path.join(os.path.dirname(__file__), "..", "..", "gui", "assets", "voices"))
    ap.add_argument("--threads", type=int, default=8)
    ap.add_argument("--only", default="", help="make only the clips whose id starts with this (a quick listen)")
    ap.add_argument("--pack-only", action="store_true", help="rebuild packs from the cached WAVs without synthesis")
    args = ap.parse_args()
    if args.only and args.pack_only:
        ap.error("--only and --pack-only are mutually exclusive")

    import numpy as np
    import soundfile as sf
    if not args.pack_only:
        import torch
        from qwen_tts import Qwen3TTSModel
        torch.set_num_threads(args.threads)
    book = json.load(open(os.path.join(os.path.dirname(__file__), "phrasebook.json"), encoding="utf-8"))
    os.makedirs(args.work, exist_ok=True)
    os.makedirs(args.out, exist_ok=True)
    langs = [l for l in args.langs.split(",") if l]
    voices = [v for v in args.voices.split(",") if v]
    t0 = time.time()

    # The voices: designed once each, their reference kept.
    missing = [(l, v) for l in langs for v in voices
               if not os.path.exists(os.path.join(args.work, f"{l}-{v}-reference.wav"))]
    if missing and not args.pack_only:
        design = Qwen3TTSModel.from_pretrained("Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign", device_map="cpu",
                                               dtype=torch.float32)
        for l, v in missing:
            lang = book["languages"][l]
            torch.manual_seed(1)
            wavs, sr = design.generate_voice_design(text=lang["reference"], language=lang["language"],
                                                    instruct=DESCRIPTIONS[v].format(who=lang["who"]))
            sf.write(os.path.join(args.work, f"{l}-{v}-reference.wav"), wavs[0], sr)
            print(f"designed {l}-{v} ({time.time() - t0:.0f} s)", flush=True)
        del design

    if not args.pack_only:
        clone = Qwen3TTSModel.from_pretrained("Qwen/Qwen3-TTS-12Hz-1.7B-Base", device_map="cpu", dtype=torch.float32)
    for l in langs:
        lang = book["languages"][l]
        todo = [(cid, text) for cid, text in clips(lang) if cid.startswith(args.only)]
        for v in voices:
            folder = os.path.join(args.work, f"{l}-{v}")
            os.makedirs(folder, exist_ok=True)
            if not args.pack_only:
                prompt = clone.create_voice_clone_prompt(ref_audio=os.path.join(args.work, f"{l}-{v}-reference.wav"),
                                                         ref_text=lang["reference"])
                made = 0
                for cid, text in todo:
                    path = os.path.join(folder, f"{cid}.wav")
                    if os.path.exists(path):
                        continue
                    torch.manual_seed(1)
                    wavs, sr = clone.generate_voice_clone(text=text, language=lang["language"], voice_clone_prompt=prompt)
                    sf.write(path, shape(np.asarray(wavs[0], dtype=np.float32), sr, np), sr)
                    made += 1
                print(f"{l}-{v}: {made} clips made, {len(todo)} in all ({time.time() - t0:.0f} s)", flush=True)
                if args.only:
                    continue
            # The pack: every clip end to end, GAP_MS apart, and its index.
            parts, index, at, rate = [], {}, 0, None
            for cid, _ in todo:
                w, sr = sf.read(os.path.join(folder, f"{cid}.wav"), dtype="float32")
                rate = rate or sr
                if sr != rate:
                    sys.exit(f"{l}-{v}/{cid}: {sr} Hz where the others are {rate}")
                if l == "fr":
                    w = french_clip(cid, w, sr, folder, np, sf)
                gap = np.zeros(int(GAP_MS * sr / 1000), dtype=np.float32)
                index[cid] = [round(at * 1000 / sr), round((at + len(w)) * 1000 / sr)]
                parts += [w, gap]
                at += len(w) + len(gap)
            wav = os.path.join(args.work, f"{l}-{v}.wav")
            sf.write(wav, np.concatenate(parts), rate)
            opus = os.path.join(args.out, f"{l}-{v}.opus")
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", wav, "-ac", "1", "-c:a", "libopus",
                            "-b:a", OPUS_BITRATE, "-application", "voip", "-map_metadata", "-1", opus], check=True)
            meta = {"version": 1, "language": l, "voice": v, "checked": bool(lang.get("checked")),
                    "gap_ms": GAP_MS, "clips": index}
            with open(os.path.join(args.out, f"{l}-{v}.json"), "w", encoding="utf-8") as f:
                json.dump(meta, f, ensure_ascii=False, indent=0, sort_keys=True)
                f.write("\n")
            print(f"{l}-{v}: {opus} ({os.path.getsize(opus) // 1024} KB, {at / rate:.0f} s)", flush=True)
    print(f"done ({time.time() - t0:.0f} s)")


if __name__ == "__main__":
    main()
