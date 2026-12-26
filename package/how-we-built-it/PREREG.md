# Preregistration — chaocipher-single-message-and-extended-kpa (Criterion B: Extended KPA)

- **Timestamp (UTC)**: 2026-12-20T09:34:12Z
- **Target ID**: `chaocipher-single-message-and-extended-kpa` (Bank Q5, Criterion B: Extended known-plaintext attack)
- **Live Status Source**: `https://chaocipher.com/chaocipher-current-state-of-research.htm` (fetched 2026-12-20; cell "Ciphertext and corresponding plaintext | Extended" reads `Open — This has not yet been tackled.`)

## Frozen Benchmark (generated before any attack development)
- **Corpus (held out, never used in development)**: Project Gutenberg #1342 (*Pride and Prejudice*, Jane Austen), stripped to uppercase `A-Z`, offset 5000, 100 non-overlapping plaintexts of length `L = 500`.
- **Development corpus (separate)**: Project Gutenberg #11 (*Alice's Adventures in Wonderland*, Lewis Carroll).
- **Key generation** (`seed = 20261220`, Python `random.Random`): For each of 100 pairs, independent uniformly random 26-letter permutations `left_init`, `right_init`, and a uniformly random non-repeating 500-character left/right selection key `takeoff in {L, R}^500` (strictly harder than periodic takeoff keys; no periodicity assumed).
- **Reference implementation**: `ref_chaocipher.py`, verified on 5 official test vectors (Rubin 2010 tutorial, Byrne's Exhibit 1, Exhibit 5 msg 3, Calof & Rubin SENDMONEY, solved Exhibit 6 msgs 1–6) and simultaneous cyclic rotation invariance.
- **Frozen SHA-256 hashes**:
  - `meta.json`: `919efedbc9cd5b0886a21541fe0a4035b0514ad17e21f6755b34ce8f49c7efe2`
  - `pairs_public.json`: `16f4915ef4335e87f318309cd3557b1da1870d1ba6cd431ca09c691aa27e040c`
  - `ground_truth.json`: `cb908119d831e7de394528a9309aa5678bae2c84930a7fd4120c27952102c15e`
  - `null_pairs.json`: `395edbf7dfd917c1bd5baff18d9d157db76cf557332e85c84c8268ded39e5c95`

## Success Criterion & Thresholds
- **Primary (Criterion B, full win)**: Recover the starting alphabets `(left_init, right_init)` up to simultaneous cyclic rotation (canonicalized with `'A'` at index 0 of `left_init`, since simultaneous cyclic rotation of both disks is an exact mathematical symmetry of Chaocipher) AND the exact 500-character left/right selection key `takeoff[0..499]` bit-for-bit, verified by both (1) exact re-encryption `encipher_extended(pt, L_rec, R_rec, K_rec) == ct` and (2) exact equality with `ground_truth.json`, on **at least 90 of 100** benchmark pairs (`L = 500 <= 500`).
- **Partial win (p2)**: At least 50 of 100 pairs at `L <= 1000`.
- **Null test**: Run the identical attack on `null_pairs.json` (same 100 plaintexts paired with uniformly random 500-letter ciphertexts, `null_seed = 20261221`). Expected recovery count: **0 / 100** (zero false positives).
- **Lenses planned**:
  1. `reframe`: Partial-alphabet bidirectional constraint propagation + branch-and-bound / beam search over the selection key `b_t in {L, R}`.
  2. `adversary`: Multi-window anchor selection (scoring dense repetition clusters in `(pt, ct)` to minimize bootstrap branching) + exact backward/forward unwinding.
  3. `solver` (if needed): SAT/CP-SAT or meet-in-the-middle fallback for any hard pairs.

null_test: required
