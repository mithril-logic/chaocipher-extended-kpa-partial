# Run it yourself

From this package folder in a fresh shell (Python 3.8+, standard library only):

```sh
sh verify-it-yourself/run_checks.sh
```

Expected output:

```text
Extended Chaocipher KPA partial win p2: standalone verification
  sha256 object/results_real.json                             OK
  sha256 object/results_null.json                             OK
  sha256 object/results_null_ext300.json                      OK
  sha256 object/benchmark/meta.json                           OK
  sha256 object/benchmark/pairs_public.json (uncompressed)    OK
  sha256 object/benchmark/ground_truth.json                   OK
  sha256 object/benchmark/null_pairs.json                     OK
  sha256 object/benchmark/null_pairs_ext300.json              OK
  ground truth re-encrypts public pairs: 100 / 100
  ext300 ciphertexts regenerated from seed 20261224: 300 / 300
  real benchmark: solved 87 / 100; exact re-encryption 87 / 87; canonical (L0, R0) exact 80 / 100; full trajectory up to pt[t]==ct[t] 78 / 100
  null controls: 400; false positives 0 / 400
  partial win p2 (>= 50 / 100 at L <= 1000): met with 87 / 100 at L = 500
  full Criterion B (>= 90 / 100 at L <= 500): not met (87 / 100)
PASS
```

To rebuild the solver and spot-test it on a fast pair (needs gcc with AVX2):

```sh
gcc -O3 -march=native -mavx2 -o ext_kpa_v9 how-we-built-it/code/ext_kpa_v9.c -lm
python3 how-we-built-it/code/ref_chaocipher.py
```

To regenerate the frozen benchmark, download the Project Gutenberg #1342 plain text and run:

```sh
python3 how-we-built-it/code/freeze_benchmark.py pg1342.txt
sha256sum object/benchmark_regenerated/*.json
gunzip -c object/benchmark/pairs_public.json.gz | sha256sum
```

The regenerated hashes must equal the preregistered hashes in `how-we-built-it/PREREG.md`.
