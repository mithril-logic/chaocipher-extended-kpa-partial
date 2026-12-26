# Honesty Gate — chaocipher-single-message-and-extended-kpa (partial win p2)

- **Gate timestamp (UTC)**: 2026-12-25 02:58:00 UTC
- **Panel review**:
  - `panel/reproduce.md`: `context: subagent`, `pass: true`
  - `panel/novelty.md`: `context: subagent`, `pass: true` (live fetch `2026-12-24 09:32:28 UTC`, HTTP 200, cell still `Open — This has not yet been tackled.`)
  - `panel/criterion.md`: `context: subagent`, `pass: true` (meets partial win `p2`, not full Criterion B)
- **Gate re-fetch (step 7, panel fetch > 6 hours old)**: `https://chaocipher.com/chaocipher-current-state-of-research.htm` fetched once at `2026-12-25 02:57:37 UTC`, HTTP 200, 8164 bytes, SHA-256 `ea089aab4b64ddc9bebbdb5c20ea4f1c4f2771de77df500615090c3b18044a56` (identical to the panel fetch and the scout record); cell `Ciphertext and corresponding plaintext | Extended` still reads `Open — This has not yet been tackled.` Saved in `refs/refetch/`.
- **Null test**: `null_test.md` reports `controls: 400`, `best_control: 0`, `real: 87`, `real_beats_all_controls: yes`. All 400 controls (`null_000..null_399`) ran through the identical pipeline `./ext_kpa_v9 <pt> <ct> 2500000 120` and ended `FAILED tried=740`: **0 / 400** false positives.
- **Gate checks**: no hedging panelist; no reproduction mismatch; cell still Open; criterion read literally (partial win `p2`, not full Criterion B); scope no wider than reproduced. The earlier hold at `PROMISING` was only for the `>= 400` control requirement, which is now met.

status: CONFIRMED_PARTIAL
confirmed_scope: On the preregistered frozen benchmark of 100 Extended Chaocipher known-plaintext pairs of English length L=500, the blind solver produced 87/100 re-encrypting recoveries, each verified to reproduce the ciphertext exactly, 80/100 keys whose canonical starting alphabets exactly match ground truth, and 78/100 keys whose full state trajectory t=0..499 matches ground truth up to the unobservable self-encryption bits pt[t]==ct[t], with 0/100 false positives on the null benchmark, which meets partial win p2 (>= 50/100 at L <= 1000) but not full Criterion B (>= 90/100 at L <= 500).
