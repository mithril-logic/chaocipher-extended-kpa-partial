# CRITERION skeptic report: chaocipher-single-message-and-extended-kpa

context: subagent

Role: independent CRITERION skeptic. I inspected only the files in claim/.

## Verdict summary

- Full Criterion B (>= 90/100 pairs at L <= 500 with recovery of starting alphabets and the left/right selection key): **NOT met**. The best count is 87/100, and the strictest ground-truth count is 80/100.
- Partial win p2 ("Extended known-plaintext attack that succeeds on at least 50 of 100 frozen benchmark pairs at L <= 1000"): **met**. Every reasonable success metric gives 78, 80 or 87 out of 100, and all are >= 50 at L = 500 <= 1000.
- Null model: 0/100 false positives.

## 1. Benchmark frozen before attacking

- The SHA-256 hashes of claim/benchmark/meta.json, claim/benchmark/pairs_public.json, claim/benchmark/ground_truth.json and claim/benchmark/null_pairs.json all match the frozen hashes listed in claim/PREREG.md exactly.
- Caveat: every file in claim/ has the same filesystem mtime, so the claim/ copy does not independently timestamp the freeze relative to the attack. The ordering rests on the claim/PREREG.md statement (timestamp 2026-12-20T09:34:12Z) plus the hash agreement. Hash agreement shows the benchmark has not changed since preregistration, but it cannot by itself prove that the attack was not developed against it.
- claim/freeze_benchmark.py writes to a benchmark directory at the run root rather than to claim/benchmark/. The hashes still agree, so the frozen content is the same.

## 2. Plaintexts

- claim/freeze_benchmark.py reads Project Gutenberg #1342 (Pride and Prejudice), strips non-letters, uppercases, starts at OFFSET = 5000, and takes 100 slices letters[5000 + i*500 : 5000 + (i+1)*500]. These slices are non-overlapping and contiguous. L = 500, N = 100, SEED = 20261220, NULL_SEED = 20261221.
- I checked claim/benchmark/pairs_public.json directly: it has 100 pairs, and every plaintext and ciphertext has length 500 and uses only A-Z. All 100 plaintexts are distinct. The boundaries between consecutive plaintexts join into continuous English words (for example "...ATALLT" | "IMESEASIER...", "...WICKH" | "AM..."). That fits contiguous, non-overlapping extraction.
- The text is English prose that mentions Miss Austen and Wickham. It begins "ULTLESSPLOTACTED...", which looks like it comes from a critical introduction in the same PG file. That is still English from the public corpus.
- The corpus file itself is outside claim/, so I did not recompute meta.json's corpus_sha256. The statement that the development corpus (PG #11) was kept separate comes from claim/PREREG.md and cannot be checked from claim/ alone.

## 3. Keys

- In claim/freeze_benchmark.py, left and right are each shuffled independently with rng.shuffle, so they are independent uniformly random permutations. The takeoff is built from L independent rng.choice("LR") draws, which gives a uniformly random sequence in {L,R}^500. Here "non-repeating" means non-periodic (fresh bits, no assumed period), not that symbols never repeat.
- Sanity checks on claim/benchmark/ground_truth.json:
  - All 200 alphabets are valid permutations, all distinct, and left never equals right.
  - The stored canonical fields match canonical_pair().
  - The takeoff L fraction is 0.49898. The runs test gives z = 1.42. The bigram counts are roughly balanced. No takeoff has a period <= 250.
- Re-enciphering each ground-truth key with claim/ref_chaocipher.py reproduces the public ciphertext for 100/100 pairs. claim/ref_chaocipher.py passes its 5 official test vectors, including Byrne's Exhibit 1 and the solved Exhibit 6, plus the cyclic-rotation invariance check.
- The solver claim/ext_kpa_v9.c takes only PT, CT and search limits as arguments. It does not open files, so it does not read the ground truth directly.

## 4. Success counts (independently recomputed from claim/results/results_real.json)

I re-enciphered every recovered (LEFT, RIGHT, TAKEOFF) with my own run of the reference implementation:

| Metric | Count |
|---|---|
| Pairs flagged solved | 87/100 (13 FAILED: ids 2, 3, 16, 23, 24, 38, 42, 46, 48, 55, 64, 84, 97) |
| Exact re-encryption enc(pt, L, R, K) == ct over all 500 chars | **87/100** |
| Canonical starting alphabets (L_0, R_0) equal to ground truth | **80/100** |
| Full state trajectory t = 0..499 equal to ground truth (states compared up to simultaneous rotation), with takeoff differences only where pt[t] == ct[t] | **78/100** |
| Recovered TAKEOFF string literally identical to ground truth | **0/87** |

The 9 solved pairs that miss the full-trajectory metric:
- **Starting-alphabet mismatches (7):** #13, #15, #21, #27, #30, #62, #83. Their states differ from ground truth only at the start: t = 0 for #27, #30, #83; t = 0..1 for #13, #21; t = 0..2 for #15; t = 0..3 for #62. From then on they match through t = 499.
- **End mismatches (2):** #85 and #93 match the canonical starting alphabets, but their states differ at t = 498..499 (#85) and t = 499 (#93).

So the split claimed in claim/CLAIM.md and claim/REPRODUCE.md is confirmed exactly.

### Why self-encryption bits are unobservable
At a step where pt[t] == ct[t], the true mode maps pt[t] to the same letter. That means L_t and R_t hold pt[t] at the same index i. Both modes therefore use the same index i, emit the same ct[t], and apply the same permutations, giving the same next state. The (pt, ct) data therefore carry zero information about K[t]. Any value of that bit gives an equally valid key.

The solver always writes R at these steps: all 1714 self-encryption positions across the 87 solved pairs have recovered bit R, while the ground-truth bits there are mixed (824 R, 890 L). As a result, literal bit-for-bit equality of the takeoff with ground truth is 0/87. This does not weaken the recovery, because those bits cannot be recovered by any method. In all 78 full-trajectory pairs, the recovered takeoff differs from ground truth at some self-encryption positions and nowhere else.

### Boundary ambiguity
In the 9 boundary pairs, the differing takeoff bit falls at a step where pt[t] != ct[t] but both modes happen to emit the same ct[t] from different disk positions. The two bit choices therefore lead to different successor or predecessor states, yet both keys re-encipher the whole message correctly.
- At the start there is no earlier constraint, so an alternative initial state can be chosen. It merges into the true trajectory within 1 to 4 steps.
- At the end there is no later constraint, so the trajectory can diverge in the final 1 to 2 steps (#85 at t >= 497, #93 at t >= 498).

I verified that the alternative states differ from ground truth and rejoin it (or split from it) exactly at those boundaries. I did not independently prove that the mechanism is specifically a "pre-image 2-cycle", as claim/CLAIM.md calls it. That label is not needed for the verdict. What matters is that both keys are valid re-encrypting solutions, so the ground-truth starting alphabets are not uniquely determined by the pair in the 7 starting-boundary cases.

### Interpretation against p2
p2 says "succeeds" without defining the metric. Under the loosest defensible reading (a verified re-encrypting key that matches the true trajectory away from the boundaries), the count is 87. Under exact canonical starting alphabets it is 80. Under full trajectory up to unobservable bits it is 78. All three are >= 50 at L = 500.

A literal demand for bit-for-bit takeoff equality with ground truth would give 0. I reject that reading because it asks for information that the data cannot contain. Hidden-quantifier check: nothing in the evidence supports a count of 90 or more, so full Criterion B is not reached.

## 5. Null model

- claim/benchmark/null_pairs.json uses the same 100 plaintexts as the real benchmark, each paired with a different ciphertext. The ciphertext letter counts range from 1793 to 1989 per letter over 50,000 letters, which is consistent with uniformly random letters.
- In claim/results/results_null.json, all 100 entries are "FAILED tried=740" with exit_code 1, none is flagged solved, and none contains a recovered key. That is **0/100 false positives**, matching claim/null_test.md and the claim/PREREG.md expectation.
- The null runs used substantial compute (about 146,437 s total), so the failures do not look like early aborts.

## 6. Other full-criterion items
The live re-fetch of the Clearing House status is recorded only as a 2026-12-20 scout entry in claim/scout_record.md ("Open"). I did not re-fetch it, because it is outside claim/ and belongs to full Criterion B, not p2.

confirmed_scope: On the preregistered frozen benchmark of 100 Extended Chaocipher known-plaintext pairs of English length L=500, the blind solver produced 87/100 re-encrypting recoveries, each verified to reproduce the ciphertext exactly, 80/100 keys whose canonical starting alphabets exactly match ground truth, and 78/100 keys whose full state trajectory t=0..499 matches ground truth up to the unobservable self-encryption bits pt[t]==ct[t], with 0/100 false positives on the null benchmark, which meets partial win p2 (>= 50/100 at L <= 1000) but not full Criterion B (>= 90/100 at L <= 500).

pass: true
