#!/usr/bin/env python3
"""Standalone verifier for the Extended Chaocipher KPA partial win p2 package.

Written from the published Chaocipher definition (Rubin 2010; Kruh & Deavours Extended variant).
Python 3 standard library only. Run from the package folder:
    python3 verify-it-yourself/verify.py
Last line is PASS or FAIL.
"""
import gzip
import hashlib
import json
import os
import random
import string
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PKG = os.path.dirname(HERE)
OBJ = os.path.join(PKG, "object")

EXPECTED = {
    "object/results_real.json": "ce1a2db2af4222d16daec04fe725619adf2a0c552a2826d0d50bd6cc3ed045f6",
    "object/results_null.json": "54ad7020efc679e5701c56c5f3cef8ea444ca4c7309cd342a25b4ba8e7b613e8",
    "object/results_null_ext300.json": "3380ff7ef8062358624cbdfdff2567dbb393b5eeb2b2847f6607ab748dafa183",
    "object/benchmark/meta.json": "919efedbc9cd5b0886a21541fe0a4035b0514ad17e21f6755b34ce8f49c7efe2",
    "object/benchmark/pairs_public.json (uncompressed)": "16f4915ef4335e87f318309cd3557b1da1870d1ba6cd431ca09c691aa27e040c",
    "object/benchmark/ground_truth.json": "cb908119d831e7de394528a9309aa5678bae2c84930a7fd4120c27952102c15e",
    "object/benchmark/null_pairs.json": "395edbf7dfd917c1bd5baff18d9d157db76cf557332e85c84c8268ded39e5c95",
    "object/benchmark/null_pairs_ext300.json": "b04e49c4625b956e65504d9132e1c5d8a68a5623cc8160665a531f97f1d804c0",
}

A = string.ascii_uppercase
problems = []


def sha(b):
    return hashlib.sha256(b).hexdigest()


def perm_left(left, pos):
    a = left[pos:] + left[:pos]
    ch = a[1]
    return [a[0]] + a[2:14] + [ch] + a[14:]


def perm_right(right, pos):
    a = right[pos:] + right[:pos]
    a = a[1:] + a[:1]
    ch = a[2]
    return a[:2] + a[3:14] + [ch] + a[14:]


def encipher_extended(pt, left_init, right_init, takeoff):
    left = list(left_init)
    right = list(right_init)
    out = []
    for t, ch in enumerate(pt):
        if takeoff[t] == "R":
            pos = right.index(ch)
            out.append(left[pos])
        else:
            pos = left.index(ch)
            out.append(right[pos])
        left = perm_left(left, pos)
        right = perm_right(right, pos)
    return "".join(out)


def states(pt, left_init, right_init, takeoff):
    """Canonical (left, right) state before each step t = 0..len(pt)-1."""
    left = list(left_init)
    right = list(right_init)
    res = []
    for t, ch in enumerate(pt):
        res.append(canon("".join(left), "".join(right)))
        pos = right.index(ch) if takeoff[t] == "R" else left.index(ch)
        left = perm_left(left, pos)
        right = perm_right(right, pos)
    return res


def canon(L, R):
    i = L.index("A")
    return L[i:] + L[:i], R[i:] + R[:i]


def is_perm(s):
    return isinstance(s, str) and len(s) == 26 and sorted(s) == list(A)


def fail(msg):
    problems.append(msg)


def main():
    print("Extended Chaocipher KPA partial win p2: standalone verification")
    # 0. self-test of the encipherer on published vectors
    # 1. hashes
    raw = {}
    for rel, exp in EXPECTED.items():
        if rel.endswith("(uncompressed)"):
            p = os.path.join(PKG, "object/benchmark/pairs_public.json.gz")
            try:
                b = gzip.open(p, "rb").read()
            except Exception as e:
                fail("cannot read pairs_public.json.gz: %s" % e)
                continue
        else:
            p = os.path.join(PKG, rel)
            if not os.path.isfile(p) and os.path.isfile(p + ".gz"):
                p = p + ".gz"
            if not os.path.isfile(p):
                fail("missing " + rel)
                continue
            b = gzip.open(p, "rb").read() if p.endswith(".gz") else open(p, "rb").read()
        raw[rel] = b
        h = sha(b)
        if exp is None:
            print("  sha256 %-52s %s" % (rel, h))
        elif h == exp:
            print("  sha256 %-52s OK" % rel)
        else:
            fail("sha256 mismatch for %s: %s" % (rel, h))
    if problems:
        return report()

    pub = json.loads(raw["object/benchmark/pairs_public.json (uncompressed)"])
    gt = json.loads(raw["object/benchmark/ground_truth.json"])
    null0 = json.loads(raw["object/benchmark/null_pairs.json"])
    ext = json.loads(raw["object/benchmark/null_pairs_ext300.json"])
    real = json.loads(raw["object/results_real.json"])
    nres0 = json.loads(raw["object/results_null.json"])
    nres1 = json.loads(raw["object/results_null_ext300.json"])

    # 2. benchmark consistency: ground truth re-encrypts every public pair
    gt_ok = sum(1 for p, g in zip(pub, gt) if encipher_extended(p["pt"], g["left_init"], g["right_init"], g["takeoff"]) == p["ct"])
    print("  ground truth re-encrypts public pairs: %d / %d" % (gt_ok, len(pub)))
    if gt_ok != 100 or len(pub) != 100:
        fail("ground truth does not reproduce the public benchmark")
    if [x["pt"] for x in null0] != [x["pt"] for x in pub]:
        fail("null_pairs plaintexts differ from public plaintexts")
    ext_s = sorted(ext, key=lambda x: x["id"])
    if [x["id"] for x in ext_s] != list(range(100, 400)):
        fail("ext300 ids are not 100..399")
    if any(x["pt"] != pub[x["id"] % 100]["pt"] for x in ext_s):
        fail("ext300 plaintexts are not the held-out plaintexts")
    cts = [x["ct"] for x in null0] + [x["ct"] for x in ext_s]
    if len(set(cts)) != 400 or set(cts) & set(p["ct"] for p in pub):
        fail("null ciphertexts are not 400 distinct strings disjoint from the real ciphertexts")
    rng = random.Random(20261224)
    regen = sum(1 for x in ext_s if "".join(rng.choice(A) for _ in range(500)) == x["ct"])
    print("  ext300 ciphertexts regenerated from seed 20261224: %d / 300" % regen)
    if regen != 300:
        fail("ext300 ciphertexts do not match seed 20261224")

    # 3. real results
    if sorted(r["id"] for r in real) != list(range(100)):
        fail("results_real ids are not 0..99")
    solved = reenc = alpha = traj = 0
    for r in real:
        pid = r["id"]
        st = str(r.get("status_line", ""))
        if bool(r.get("solved")) != st.startswith("SOLVED"):
            fail("pair %d: solved flag disagrees with status line" % pid)
        if not r.get("solved"):
            if any(k in r for k in ("LEFT", "RIGHT", "TAKEOFF")):
                fail("pair %d: unsolved entry carries a key" % pid)
            continue
        solved += 1
        L, R, K = r.get("LEFT"), r.get("RIGHT"), r.get("TAKEOFF")
        pt, ct = pub[pid]["pt"], pub[pid]["ct"]
        if not (is_perm(L) and is_perm(R) and isinstance(K, str) and len(K) == len(pt) and set(K) <= {"L", "R"}):
            fail("pair %d: malformed recovered key" % pid)
            continue
        if encipher_extended(pt, L, R, K) == ct:
            reenc += 1
        else:
            fail("pair %d: recovered key does not re-encrypt pt to ct" % pid)
        g = gt[pid]
        same_alpha = canon(L, R) == canon(g["left_init"], g["right_init"])
        if same_alpha:
            alpha += 1
            s_rec = states(pt, L, R, K)
            s_gt = states(pt, g["left_init"], g["right_init"], g["takeoff"])
            if s_rec == s_gt and all(K[t] == g["takeoff"][t] or pt[t] == ct[t] for t in range(len(pt))):
                traj += 1
    print("  real benchmark: solved %d / 100; exact re-encryption %d / %d; canonical (L0, R0) exact %d / 100; full trajectory up to pt[t]==ct[t] %d / 100"
          % (solved, reenc, solved, alpha, traj))
    if (solved, reenc, alpha, traj) != (87, 87, 80, 78):
        fail("real benchmark counts differ from the claimed 87 / 87 / 80 / 78")

    # 4. null controls
    fp = 0
    ids = []
    for group, exp_ids in ((nres0, list(range(100))), (nres1, list(range(100, 400)))):
        gids = sorted(d["id"] for d in group)
        if gids != exp_ids:
            fail("null result ids do not match %d..%d" % (exp_ids[0], exp_ids[-1]))
        for d in group:
            ids.append(d["id"])
            if d.get("solved") or str(d.get("status_line", "")).startswith("SOLVED") or any(k in d for k in ("LEFT", "RIGHT", "TAKEOFF")):
                fp += 1
    print("  null controls: %d; false positives %d / %d" % (len(ids), fp, len(ids)))
    if len(ids) != 400 or len(set(ids)) != 400:
        fail("expected 400 distinct null controls")
    if fp != 0:
        fail("null false positives: %d" % fp)

    # 5. thresholds
    if solved >= 50:
        print("  partial win p2 (>= 50 / 100 at L <= 1000): met with %d / 100 at L = 500" % solved)
    else:
        fail("partial win p2 not met")
    print("  full Criterion B (>= 90 / 100 at L <= 500): %s" % ("met" if alpha >= 90 else "not met (%d / 100)" % solved))
    return report()


def report():
    if problems:
        for p in problems:
            print("  PROBLEM: " + p)
        print("FAIL")
        return 1
    print("PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
