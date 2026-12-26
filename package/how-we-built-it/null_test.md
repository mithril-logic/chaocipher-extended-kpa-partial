# Null Test — chaocipher-single-message-and-extended-kpa (Criterion B / p2)

controls: 400
best_control: 0
real: 87
command: ./ext_kpa_v9 <pt> <ct> 2500000 120
real_beats_all_controls: yes

- **Null benchmark files**: `benchmark/null_pairs.json` (ids 0..99, `null_seed = 20261221`, SHA-256 `395edbf7dfd917c1bd5baff18d9d157db76cf557332e85c84c8268ded39e5c95`) and `benchmark/null_pairs_ext300.json` (ids 100..399, `seed = 20261224`, SHA-256 `b04e49c4625b956e65504d9132e1c5d8a68a5623cc8160665a531f97f1d804c0`).
- **Construction**: The same 100 held-out English plaintexts (`L = 500`, Project Gutenberg #1342 *Pride and Prejudice*, offset 5000) paired with uniformly random 500-letter ciphertexts (`null_pairs.json`); the 300 additional controls pair those same 100 plaintexts (each reused three times) with fresh uniformly random 500-letter ciphertexts. All 400 null ciphertexts are distinct, and none equals a real benchmark ciphertext.
- **Pipeline**: The identical blind solver invocation as the real benchmark, `./ext_kpa_v9 <pt> <ct> 2500000 120`, for every control (`attempts/adversary/job-bench-v9/results/null_000.json` .. `null_099.json` and `attempts/adversary/job-null-ext300/results/null_100.json` .. `null_399.json`).
- **Result**: **0 / 400** false positives (0 solved; all 400 controls ended `FAILED tried=740` with exit code 1), vs **87 / 100** exact re-encrypting recoveries on the real frozen benchmark (**80 / 100** exact canonical `(L_0, R_0)`, **78 / 100** exact full trajectory `t = 0..499` up to `pt[t] == ct[t]`).
  - Original 100 controls (ids 0..99): **0 / 100** false positives; 146,437.2 core-seconds (40.68 core-hours; mean 1,464.4 s/pair, median 736.1 s/pair).
  - Additional 300 controls (ids 100..399): **0 / 300** false positives; 370,586.5 core-seconds (102.94 core-hours; mean 1,235.3 s/pair, median 693.5 s/pair).
  - All 400 controls: 517,023.8 core-seconds (143.62 core-hours).
- **Verdict**: **PASS** (matches PREREG.md expectation of zero false positives; satisfies the >= 400 control requirement).
