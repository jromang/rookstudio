#!/usr/bin/env python3
"""Golden values of the Maia-3 networks for RookStudio's tests (#252): study/tests/data/maia3-golden.json.

RookStudio computes Maia-3 with its own code (study/src/study/maia3.cpp). This script runs the authors' package
(github.com/CSSLab/maia3, AGPL-3.0; installed apart, in a virtual environment with torch for the processor, and never
part of RookStudio) on fixed positions, and keeps what the networks give there: the facts the tests compare RookStudio's
numbers with.

- For every position (a start, the moves played from it, the side to move's rating and its opponent's) and each of
  the 5M and the 23M: the most probable moves with their shares (a softmax over the legal moves), the outcome (loss,
  draw, win from the side to move's view), the number of legal moves.
- The tokens' values the package makes of each position (its history included), as the indexes of the ones:
  token * 96 + value.
- A few of the moves' indexes among the 4352 logits.

    python3 -m venv venv && venv/bin/pip install torch --index-url https://download.pytorch.org/whl/cpu
    venv/bin/pip install ./maia3        # a clone of CSSLab/maia3 (the values below: commit 1e13597)
    CUDA_VISIBLE_DEVICES= venv/bin/python tools/maia3/golden.py WEIGHTS > study/tests/data/maia3-golden.json

WEIGHTS is the folder of maia3-5m.pt and maia3-23m.pt as published (UofTCSSLab on Hugging Face). On the processor
only, 4 threads.
"""

import hashlib
import json
import os
import sys
from collections import deque

import chess
import torch

from maia3.dataset import get_historical_tokens, get_legal_moves_mask, tokenize_board
from maia3.uci import load_model, parse_args
from maia3.utils import get_all_possible_moves, mirror_move

TOP = 8  # the moves kept a position

# name, start ("startpos" or a FEN), moves played from it, the side to move's rating, its opponent's.
POSITIONS = [
    ("the start", "startpos", "", 1500, 1500),
    ("after 1.e4", "startpos", "e2e4", 1100, 1100),
    ("Italian game", "startpos", "e2e4 e7e5 g1f3 b8c6 f1c4", 1900, 1500),
    ("Spanish game, castling ahead", "startpos", "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6", 1500, 1500),
    ("Sicilian, six moves", "startpos", "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4", 1500, 1500),
    ("Sicilian, seven moves", "startpos", "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4", 1900, 1900),
    ("Sicilian Najdorf", "startpos", "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6", 2600, 2600),
    ("Queen's gambit", "startpos", "d2d4 d7d5 c2c4", 600, 600),
    ("French, en passant", "startpos", "e2e4 e7e6 e4e5 d7d5", 1500, 1500),
    ("en passant for Black", "startpos", "g1f3 d7d5 g2g3 d5d4 c2c4", 1100, 1900),
    ("Scandinavian, the queen attacked", "startpos", "e2e4 d7d5 e4d5 d8d5 b1c3", 1100, 1100),
    ("a mate threatened on f7", "startpos", "e2e4 e7e5 f1c4 b8c6 d1h5", 600, 600),
    ("a mate in one", "startpos", "f2f3 e7e5 g2g4", 1500, 1500),
    ("King's Indian, sixteen moves",
     "startpos", "d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7", 2600, 1900),
    ("Caro-Kann", "startpos", "e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 c8f5 e4g3 f5g6", 1900, 1900),
    ("knights out and back", "startpos", "g1f3 g8f6 f3g1 f6g8 g1f3 g8f6", 1100, 1100),
    ("a middlegame alone", "r1bq1rk1/pp2bppp/2n1pn2/3p4/2PP4/2N1PN2/PP1B1PPP/R2QKB1R w KQ - 0 8", "", 1500, 1500),
    ("the same, three moves on",
     "r1bq1rk1/pp2bppp/2n1pn2/3p4/2PP4/2N1PN2/PP1B1PPP/R2QKB1R w KQ - 0 8", "f1d3 d5c4 d3c4", 1900, 1900),
    ("a middlegame, Black to move", "r2q1rk1/pp1nbppp/2p1pn2/3p4/2PP4/1PN1PN2/P2BBPPP/R2Q1RK1 b - - 0 10", "", 2600,
     1500),
    ("a queen to take", "rnb1kbnr/pppp1ppp/8/4p3/4P2q/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3", "", 600, 600),
    ("a queen to take, Black", "rnbqkbnr/ppp1pppp/8/3p4/4P1Q1/8/PPPP1PPP/RNB1KBNR b KQkq - 1 2", "", 1100, 1500),
    ("in check", "rnbqkbnr/ppp2ppp/8/1B1pp3/4P3/8/PPPP1PPP/RNBQK1NR b KQkq - 1 3", "", 1500, 1500),
    ("a single legal move", "7k/8/8/8/8/8/6q1/7K w - - 0 1", "", 1500, 1500),
    ("castling either way, Black", "r3k2r/ppp2ppp/2nqbn2/2bpp3/2BPP3/2NQBN2/PPP2PPP/R3K2R b KQkq - 0 1", "", 1900,
     1900),
    ("after castling either way", "r3k2r/ppp2ppp/2nqbn2/2bpp3/2BPP3/2NQBN2/PPP2PPP/R3K2R w KQkq - 0 1", "e1g1 e8c8",
     2600, 2600),
    ("king and pawn", "8/8/8/4k3/8/8/4P3/4K3 w - - 0 1", "", 1100, 1100),
    ("king and pawn, Black", "8/8/8/4k3/8/8/4P3/4K3 b - - 0 1", "", 600, 2600),
    ("a rook ending", "8/5pk1/6p1/8/8/6P1/r4PK1/1R6 b - - 0 40", "", 1900, 1900),
    ("queen against king", "8/8/8/8/3k4/8/8/1Q2K3 w - - 0 1", "", 1500, 1500),
    ("bishops of opposite colours", "8/5k2/3b2p1/p7/P1B5/6P1/5K2/8 w - - 0 50", "", 2600, 2600),
    ("a rook ending with a pawn on the seventh", "1K1k4/1P6/8/8/8/8/r7/2R5 w - - 0 1", "", 1900, 1900),
    ("a promotion", "4k3/1P6/8/8/8/8/8/4K3 w - - 0 1", "", 1500, 1500),
    ("a promotion, Black", "4k3/8/8/8/8/8/1p6/4K3 b - - 0 1", "", 1500, 1500),
    ("promotions and captures", "1r2k3/P1P5/8/8/8/8/1p1p4/R3K2R w KQ - 0 1", "", 600, 2600),
    ("promotions and captures, Black", "1r2k3/P1P5/8/8/8/8/1p1p4/R3K2R b KQ - 0 1", "", 2600, 600),
    ("a promotion next to the king", "8/4P3/5k2/8/8/8/8/K7 w - - 0 1", "", 1500, 1500),
    ("two promotions", "8/1P6/8/8/8/7K/6p1/k7 w - - 0 1", "b7b8q g2g1q", 1100, 1100),
    ("ratings out of range", "startpos", "e2e4 e7e5", -200, 6000),
]


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def main():
    weights = sys.argv[1]
    torch.set_num_threads(4)
    all_moves = get_all_possible_moves()
    index = {m: i for i, m in enumerate(all_moves)}
    out = {
        "about": "Maia-3's outputs on fixed positions, made by tools/maia3/golden.py with the authors' package "
                 "(CSSLab/maia3 1e13597, torch " + torch.__version__ + ", processor, float32)",
        "indexes": {str(i): all_moves[i] for i in (0, 1, 7, 8, 63, 64, 2080, 4095, 4096, 4097, 4099, 4100, 4128,
                                                   4351)},
        "models": {},
        "positions": [],
    }
    models = {}
    for name in ("5m", "23m"):
        path = os.path.join(weights, f"maia3-{name}.pt")
        cfg = parse_args(["--model", f"maia3-{name}", "--checkpoint-path", path, "--device", "cpu", "--no-use-amp",
                          "--temperature", "0"])
        models[name] = (cfg, load_model(cfg))
        out["models"][name] = {"file": f"maia3-{name}.pt", "sha256": sha256(path)}

    for title, start, moves, self_rating, opponent_rating in POSITIONS:
        board = chess.Board() if start == "startpos" else chess.Board(start)
        cfg = models["5m"][0]
        history = deque([tokenize_board(board)], maxlen=cfg.history)
        for uci in moves.split():
            board.push_uci(uci)
            history.append(tokenize_board(board))
        entry = {"name": title, "start": start, "moves": moves.split(), "self": self_rating,
                 "opponent": opponent_rating}
        tokens = None
        for name, (cfg, model) in models.items():
            tokens = get_historical_tokens(history, cfg, 0.0, 0.0, 0.0, 0.0)
            mask = get_legal_moves_mask(board, index)
            with torch.inference_mode():
                logits, value, _ = model(tokens.unsqueeze(0), torch.tensor([self_rating]),
                                         torch.tensor([opponent_rating]))
            logits = logits[0].float().masked_fill(~mask, float("-inf"))
            shares = torch.softmax(logits, -1)
            order = torch.argsort(shares, descending=True)[:min(TOP, int(mask.sum()))].tolist()
            top = []
            for i in order:
                uci = all_moves[i] if board.turn == chess.WHITE else mirror_move(all_moves[i])
                top.append([uci, round(float(shares[i]), 7)])
            outcome = torch.softmax(value[0].float(), -1).tolist()
            entry[name] = {"top": top, "outcome": [round(v, 7) for v in outcome], "legal": int(mask.sum())}
        ones = torch.nonzero(tokens[:, :96].reshape(-1)).flatten().tolist()
        entry["tokens"] = " ".join(str(i) for i in ones)
        out["positions"].append(entry)
    json.dump(out, sys.stdout, indent=1)
    sys.stdout.write("\n")


if __name__ == "__main__":
    main()
