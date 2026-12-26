# How we built it

- `code/ext_kpa_v9.c`: the blind solver (C, AVX2). Build: `gcc -O3 -march=native -mavx2 -o ext_kpa_v9 code/ext_kpa_v9.c -lm`. Run: `./ext_kpa_v9 PT CT 2500000 120`, where PT and CT are the 500-letter plaintext and ciphertext.
- `code/ref_chaocipher.py`: independent reference implementation, checked on five official test vectors (`python3 code/ref_chaocipher.py`).
- `code/freeze_benchmark.py`: deterministic generator of the frozen benchmark (`seed = 20261220`, `null_seed = 20261221`). Paths are relative to the script; pass the Project Gutenberg #1342 plain-text file as its argument (corpus SHA-256 `3f6bb9d6f78e0293b56acd4714dd68cb7d6d1d293402031ce9d5a216bcaf9d75`). It writes to `object/benchmark_regenerated/`, which can then be compared with the frozen files.
- `PREREG.md`: preregistration written before the attack was developed, with the frozen benchmark hashes.
- `null_test.md`: null-control protocol and result over all 400 controls.
- `CLAIM.md`: claim summary.
- Results: `../object/results_real.json` (100 real pairs), `../object/results_null.json` (null ids 0..99), `../object/results_null_ext300.json` (null ids 100..399).
