# Verification receipts

Command: `sh verify-it-yourself/run_checks.sh`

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
