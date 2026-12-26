#!/usr/bin/env python3
"""Freeze the Extended Chaocipher KPA benchmark (L=500, 100 pairs + 100 null pairs)."""
import hashlib
import json
import os
import random
import re
import sys

# Paths are relative to this script (how-we-built-it/code/ in the package).
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from ref_chaocipher import encipher_extended, canonical_pair

BENCH_DIR = os.path.join(HERE, "..", "..", "object", "benchmark_regenerated")
os.makedirs(BENCH_DIR, exist_ok=True)

# Corpus: Project Gutenberg #1342 plain text (pg1342.txt), downloaded separately; not redistributed here.
CORPUS = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "pg1342_pride.txt")
with open(CORPUS, "r", encoding="utf-8", errors="ignore") as f:
    raw = f.read()

# Strip Project Gutenberg header/footer
start_marker = "*** START OF THE PROJECT GUTENBERG EBOOK"
end_marker = "*** END OF THE PROJECT GUTENBERG EBOOK"
s_idx = raw.find(start_marker)
if s_idx != -1:
    s_idx = raw.find("\n", s_idx) + 1
else:
    s_idx = 0
e_idx = raw.find(end_marker)
body = raw[s_idx:e_idx] if e_idx != -1 else raw[s_idx:]

letters = re.sub(r"[^A-Za-z]", "", body).upper()
assert len(letters) >= 100 * 500 + 5000, f"Corpus too short: {len(letters)}"

# Start at offset 5000 (past title/toc) and take 100 non-overlapping 500-letter plaintexts
OFFSET = 5000
L = 500
N = 100
SEED = 20261220
NULL_SEED = 20261221

rng = random.Random(SEED)
alphabet = list("ABCDEFGHIJKLMNOPQRSTUVWXYZ")

public_pairs = []
ground_truth = []

for i in range(N):
    pt = letters[OFFSET + i * L : OFFSET + (i + 1) * L]
    left = alphabet[:]
    right = alphabet[:]
    rng.shuffle(left)
    rng.shuffle(right)
    left_s = "".join(left)
    right_s = "".join(right)
    takeoff = "".join(rng.choice("LR") for _ in range(L))
    ct = encipher_extended(pt, left_s, right_s, takeoff)
    cl, cr = canonical_pair(left_s, right_s)
    public_pairs.append({"id": i, "pt": pt, "ct": ct})
    ground_truth.append({
        "id": i,
        "left_init": left_s,
        "right_init": right_s,
        "canonical_left": cl,
        "canonical_right": cr,
        "takeoff": takeoff,
    })

null_rng = random.Random(NULL_SEED)
null_pairs = []
for i in range(N):
    pt = public_pairs[i]["pt"]
    ct = "".join(null_rng.choice(alphabet) for _ in range(L))
    null_pairs.append({"id": i, "pt": pt, "ct": ct})

meta = {
    "corpus": "Project Gutenberg #1342 (Pride and Prejudice, Jane Austen)",
    "corpus_sha256": hashlib.sha256(open(CORPUS, "rb").read()).hexdigest(),
    "offset": OFFSET,
    "length": L,
    "count": N,
    "seed": SEED,
    "null_seed": NULL_SEED,
    "takeoff_model": "uniformly random non-repeating L-bit sequence in {L, R}^500 (maximum entropy, no periodicity)",
}

with open(f"{BENCH_DIR}/meta.json", "w") as f:
    json.dump(meta, f, indent=2)
with open(f"{BENCH_DIR}/pairs_public.json", "w") as f:
    json.dump(public_pairs, f, indent=2)
with open(f"{BENCH_DIR}/ground_truth.json", "w") as f:
    json.dump(ground_truth, f, indent=2)
with open(f"{BENCH_DIR}/null_pairs.json", "w") as f:
    json.dump(null_pairs, f, indent=2)

for fn in ["meta.json", "pairs_public.json", "ground_truth.json", "null_pairs.json"]:
    h = hashlib.sha256(open(f"{BENCH_DIR}/{fn}", "rb").read()).hexdigest()
    print(f"{h}  {fn}")
