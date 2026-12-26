# REPRODUCE skeptic report — chaocipher-single-message-and-extended-kpa (partial win p2)

context: subagent

Scope: only files under claim/ were inspected. The checker below was written from the published
definition BEFORE claim/ref_chaocipher.py or claim/ext_kpa_v9.c were read.

## 1. Independent encipherer (written before reading the author's code)

Definition used (Rubin 2010, "Chaocipher Revealed: The Algorithm"; Chaocipher Clearing House,
"stationary zenith" method; Lasry 2018 thesis, ch. 8.2.2–8.2.3 for the Extended variant):

- zenith = index 0, nadir = index 13.
- Left alphabet: "Shift the entire left alphabet cyclically so that the letter just used on this
  alphabet is positioned at the zenith"; "Extract the letter ... at position 2 (i.e. the letter to the
  right of the zenith)"; shift positions 3..nadir one left; "Insert the just-extracted letter into the
  nadir". In 0-based terms: rotate idx to zenith, extract index 1, insert at nadir 13.
- Right alphabet: bring the letter just used on the right alphabet to the zenith, "shift the entire
  alphabet one more position to the left"; "Extract the letter ... at position 3"; shift positions
  4..nadir one left; insert at the nadir. In 0-based terms: rotate idx+1 to zenith, extract index 2,
  insert at nadir 13.
- Extended (Kruh & Deavours): the takeoff bit picks the alphabet in which the plaintext letter is
  located. Mode R: find pt in R, ct = L[idx]. Mode L: find pt in L, ct = R[idx].
  "the left alphabet is always permuted in the usual way ... regardless of its being used to locate a
  plaintext or ciphertext letter" and "the permutations of the right and left alphabets are always the
  same, regardless of their use." So LEFT always gets the left permutation and RIGHT always gets the
  right permutation, both keyed on the common index idx.

Published examples reproduced by my implementation:
- Rubin tutorial WELLDONEISBETTERTHANWELLSAID -> OAHQHCNYNXTSZJRRHJBYHQKSOUJY; state after step 1
  L=ONYQHXUCZVAMDBSLKPEFJRIGTW, R=XUCPTLNBQDEOYMSFAVZKGJRIHW (matches the Clearing House page).
- Byrne Exhibit 1 (55 chars) -> CLYTZPNZKLDDQGFBOOTYSNEPUAGKIUNKNCRINRCVKJNHTOAFQPDPNCV.
- Exhibit 5 msg 3 (extended, 17 chars) -> JZHASQNRTKTTLZDYO.
- Calof & Rubin SENDMONEY -> NTVSKYAIF.
- Solved Exhibit 6 msgs 1–6: all 6 match; simultaneous cyclic rotation invariance holds for all 26 offsets.

## 2. Benchmark hashes vs claim/PREREG.md

| file | sha256 | PREREG match |
|---|---|---|
| claim/benchmark/meta.json | 919efedbc9cd5b0886a21541fe0a4035b0514ad17e21f6755b34ce8f49c7efe2 | yes |
| claim/benchmark/pairs_public.json | 16f4915ef4335e87f318309cd3557b1da1870d1ba6cd431ca09c691aa27e040c | yes |
| claim/benchmark/ground_truth.json | cb908119d831e7de394528a9309aa5678bae2c84930a7fd4120c27952102c15e | yes |
| claim/benchmark/null_pairs.json | 395edbf7dfd917c1bd5baff18d9d157db76cf557332e85c84c8268ded39e5c95 | yes |

Benchmark sanity (my encipherer): ground-truth (left_init, right_init, takeoff) re-encrypts pt -> ct for
100/100 public pairs; stored canonical_(left|right) equals my canonicalization ('A' at L[0]) for 100/100;
all texts are 500 chars of A–Z; 100 distinct plaintexts; null plaintexts equal the real plaintexts and no
null ciphertext equals its real counterpart; 100 distinct keys; takeoff L-fraction 0.499; no takeoff is
periodic with period <= 250. (The corpus origin, Gutenberg #1342 at offset 5000, was not re-derived
because the corpus itself is not in claim/; the hashes pin the frozen files.)

## 3. All 100 entries of claim/results/results_real.json (exhaustive, my encipherer)

- 100 entries, ids 0..99 exactly once. 87 solved (exit 0, status SOLVED...), 13 unsolved
  (exit 1, "FAILED tried=740"). Every solved entry has valid 26-letter permutation alphabets and a
  500-char L/R takeoff.
- Exact re-encryption encipher_extended(pt, LEFT, RIGHT, TAKEOFF) == ct: **87 / 87 solved (87/100)**.
- Canonical (L_0, R_0) exact match to ground_truth canonical_(left|right): **80 / 100**.
- Full state trajectory match: canonical states equal at every t = 0..499, and recovered TAKEOFF
  differs from ground truth only at self-encryption steps pt[t] == ct[t]: **78 / 100**. All takeoff
  differences on those 78 pairs occur only at self-encryption steps.
- The remaining 9 solved pairs are #13, #15, #21, #27, #30, #62, #83, #85, #93. All 9 re-encrypt exactly.
  Canonical states agree with ground truth on:
  - t = 1..499: #27, #30, #83 (3 pairs)
  - t = 2..499: #13, #21 (2 pairs)
  - t = 3..499: #15 (1 pair)
  - t = 4..499: #62 (1 pair)
  - t = 0..497: #85 (1 pair)
  - t = 0..498: #93 (1 pair)
  Boundary analysis: in each case the two trajectories run in parallel over the boundary window and
  merge (start boundary) or split (end boundary). At the step where they merge or split, both modes
  produce the same ciphertext letter from the recovered state, or the alternative mode carries the
  recovered state onto the ground-truth trajectory. Examples: #27/#30/#83 at t=0, both modes give the
  same ct and the opposite mode leads to the ground-truth state at t=1. #13 at t=1, #15 at t=2, #21 at
  t=1, #62 at t=3: both modes give the same ct and lead to the same next state. #85 at t=497 and #93 at
  t=498: both modes give the same ct from the shared state, after which the trajectories diverge. So
  each is an alternative valid key that re-encrypts pt -> ct identically, consistent with the claimed
  boundary ambiguity. The differences are confined to the stated boundary steps, and outside them the
  states agree exactly. The differing boundary states are related by longer permutation cycles, not
  literal 2-cycles, so I read "2-cycle" as meaning two alternative branches. That naming does not
  affect any count.
- 80 canonical matches = 78 full-trajectory matches + #85 and #93, whose starting states match but
  whose ends differ. This is consistent.

All expected counts in claim/REPRODUCE.md and claim/CLAIM.md are reproduced exactly:
87 re-encrypting, 80 canonical, 78 full trajectory, and the 3/2/1/1/1/1 boundary breakdown.

## 4. All 100 entries of claim/results/results_null.json (exhaustive)

- 100 entries, ids 0..99 exactly once, kind "null". All 100 have solved=false, exit_code=1,
  status "FAILED tried=740", and none carries LEFT/RIGHT/TAKEOFF. **False positives: 0 / 100.**
- Total elapsed 146,437.2 s, mean 1,464.4 s, median 736.1 s, matching claim/null_test.md.

## 5. Reference implementation

`python3 ref_chaocipher.py` printed `ALL 5 OFFICIAL REFERENCE VECTORS + CYCLIC INVARIANCE: PASS`
(exit 0). Its rules match my independent implementation, and my implementation independently
reproduces all of its embedded vectors (section 1).

## 6. Blind solver re-run

Compiled with `gcc -O3 -march=native -mavx2 -o skeptic_ext_kpa claim/ext_kpa_v9.c -lm` (binary built outside claim/)
(gcc 14.2.0, no errors). Ran `skeptic_ext_kpa <pt> <ct> 2500000 120` twice on each of 5 solved
pairs with saved elapsed_s < 1.0 s:

| pair | saved elapsed_s | status line (run = saved) | LEFT | RIGHT | TAKEOFF | run1 == run2 |
|---|---|---|---|---|---|---|
| 0 | 0.036 | SOLVED anchor=422 dir=+1 mode=0 beam=20000 tried=2 | bit-for-bit | bit-for-bit | bit-for-bit | yes |
| 14 | 0.146 | SOLVED anchor=273 dir=-1 mode=0 beam=20000 tried=8 | bit-for-bit | bit-for-bit | bit-for-bit | yes |
| 86 | 0.018 | SOLVED anchor=442 dir=+1 mode=0 beam=20000 tried=1 | bit-for-bit | bit-for-bit | bit-for-bit | yes |
| 90 | 0.019 | SOLVED anchor=244 dir=+1 mode=0 beam=20000 tried=1 | bit-for-bit | bit-for-bit | bit-for-bit | yes |
| 32 | 0.118 | SOLVED anchor=183 dir=+1 mode=0 beam=20000 tried=5 | bit-for-bit | bit-for-bit | bit-for-bit | yes |

Inspection of claim/ext_kpa_v9.c (770 lines): it includes only stdio, stdlib, stdint, string, math and
immintrin. Its inputs are only argv[1] (PT), argv[2] (CT), and optional beam/anchor limits. It has no
fopen, open, read, scanf, stdin, popen, system, getenv, mmap or similar calls. Its only string literals
are the usage and output format strings, and it contains no embedded 26-letter alphabets or long
L/R sequences. `strings` on the binary shows no file names or benchmark references. Its internal
verifier uses the same mode R/L and permutation rules as the definition. I found no sign of file
reads or cheating. This is a spot check of 5 of the 87 solved pairs; the exhaustive check is the
verification of all saved results in sections 3–4.

## 7. Conclusion

Every property and claimed value checked matches with zero mismatches: 4/4 hashes, 87/100 exact
re-encryption, 80/100 canonical match, 78/100 full trajectory, the 9 boundary pairs as described,
0/100 null false positives, the reference vectors pass, and the solver re-runs are deterministic and
match bit-for-bit. The verified counts (87 >= 50 at L = 500 <= 1000) meet partial win p2.

pass: true
