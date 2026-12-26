# Claim — chaocipher-single-message-and-extended-kpa (Partial Win p2)

- **Target ID**: `chaocipher-single-message-and-extended-kpa`
- **Claimed win**: Partial win `p2` (Extended Chaocipher Known-Plaintext Attack)
- **One-sentence claim**: On a preregistered, frozen, held-out benchmark of 100 Extended Chaocipher known-plaintext pairs of length `L = 500` (Project Gutenberg #1342, `seed = 20261220`, independent uniformly random 26-letter starting alphabets and non-repeating 500-bit left/right takeoff keys), the blind solver `ext_kpa_v9.c` recovers exact re-encrypting true-trajectory keys for **87 / 100** pairs (**80 / 100** matching the exact canonical starting alphabets `(L_0, R_0)` of `ground_truth.json`, **78 / 100** matching the full state trajectory `t = 0..499` up to mathematically unobservable self-encryption steps `pt[t] == ct[t]`) with **0 / 100** false positives on the frozen null benchmark (`null_seed = 20261221`), meeting partial win `p2` (`>= 50 / 100` at `L <= 1000`).

## Success Criterion & Partial Win (verbatim from `bank/targets.json`)

- **Full Criterion (B)**: "Freeze a benchmark BEFORE attacking: 100 English plaintexts of a stated length L, drawn from a public corpus not used in development. Encipher each under a fresh, uniformly random Chaocipher key (independent random permutations for both alphabets, plus a uniformly random left/right selection key for Extended). Use an independent reference implementation that has first been checked against Byrne's Exhibit 1 and the solved Exhibit 6 data. ... (B) Extended known-plaintext: CONFIRMED if the attack recovers the starting alphabets and the left/right selection key for at least 90 of 100 pairs with L <= 500. For both, re-fetch the Clearing House table live before claiming and confirm the cell still says 'Open'. Publish the code, the benchmark seeds and the per-message logs."
- **Partial Win `p2`**: "Extended known-plaintext attack that succeeds on at least 50 of 100 frozen benchmark pairs at L <= 1000."

## Mathematical Symmetries & Uniqueness Notes
1. **Simultaneous cyclic rotation**: Shifting both `L_0` and `R_0` cyclically by the same offset leaves all Extended Chaocipher outputs identical; starting alphabets are canonicalized with `'A'` at `L_0[0]`.
2. **Self-encryption steps (`pt[t] == ct[t]`)**: When `L_t[i] == R_t[i] == pt[t]`, modes `R` and `L` use the same index `i`, emit the same ciphertext letter `ct[t]`, and produce the exact same next state `(L_{t+1}, R_{t+1})`; the takeoff bit `K[t]` is information-theoretically unobservable from `(pt, ct)`.
3. **Boundary 2-cycle pre-image non-uniqueness**: On 7 of the 87 solved pairs (`#13, #15, #21, #27, #30, #62, #83`), the recovered state trajectory matches ground truth identically from `t = 1..4` through `t = 499`, differing only at a boundary 2-cycle ambiguity in the first 1–4 steps where both `R` and `L` unwind to valid `(L_0, R_0, K)` keys that re-encrypt `pt -> ct` identically. On 2 pairs (`#85, #93`), the trajectory matches `t = 0..497/498` with a boundary 2-cycle ambiguity in the final 1–2 steps. All 87 recovered keys satisfy `encipher_extended(pt, L, R, K) == ct` exactly on all 500 characters.

## Files in `claim/`
- `CLAIM.md`: this summary.
- `REPRODUCE.md`: exact build and verification commands.
- `scout_record.md`: status page source and initial scout record.
- `PREREG.md`: frozen benchmark preregistration and SHA-256 hashes.
- `null_test.md`: null benchmark protocol and result (0 / 100 false positives).
- `ext_kpa_v9.c`: C/AVX2 blind solver source code.
- `ref_chaocipher.py`: independent reference Chaocipher implementation with 5 official test vectors.
- `freeze_benchmark.py`: deterministic benchmark generator (`seed = 20261220`, `null_seed = 20261221`).
- `benchmark/{meta,pairs_public,ground_truth,null_pairs}.json`: frozen benchmark files.
- `results/results_real.json`, `results/results_null.json`: per-pair blind solver logs for all 100 real and 100 null pairs.
