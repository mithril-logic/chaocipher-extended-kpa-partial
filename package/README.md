# Extended Chaocipher known-plaintext attack: partial win p2 (87 / 100 at L = 500)

## What
On the preregistered frozen benchmark of 100 Extended Chaocipher known-plaintext pairs of English length L=500, the blind solver produced 87/100 re-encrypting recoveries, each verified to reproduce the ciphertext exactly, 80/100 keys whose canonical starting alphabets exactly match ground truth, and 78/100 keys whose full state trajectory t=0..499 matches ground truth up to the unobservable self-encryption bits pt[t]==ct[t], with 0/100 false positives on the null benchmark, which meets partial win p2 (>= 50/100 at L <= 1000) but not full Criterion B (>= 90/100 at L <= 500).

The 400 null controls run through the same pipeline afterwards gave 0 / 400 false positives (see `how-we-built-it/null_test.md`).

## Check it yourself
Run from this package folder (Python 3 standard library only, takes a few seconds on a laptop):

```sh
sh verify-it-yourself/run_checks.sh
```

Expected last line: `PASS`.

The checker pins the SHA-256 of every object file (the public benchmark and the 300 extra null pairs are stored gzipped as `object/benchmark/pairs_public.json.gz` and `object/benchmark/null_pairs_ext300.json.gz`, and their uncompressed SHA-256 values are checked against the recorded values), re-encrypts every recovered key with an Extended Chaocipher implementation written from the published definition, recounts the solved, canonical-alphabet and trajectory matches against `ground_truth.json`, regenerates the 300 extra null ciphertexts from seed 20261224, and counts false positives over all 400 null controls.

## Compared to
- **Status source**: Chaocipher Clearing House, "Current State of Research" table
- **Cell**: `Ciphertext and corresponding plaintext | Extended`: `Open — This has not yet been tackled.`
- **URL**: `https://chaocipher.com/chaocipher-current-state-of-research.htm`
- **Fetch time (UTC)**: `2026-12-25T02:57:37Z` (panel fetch `2026-12-24T09:32:28Z`, same SHA-256)
- **Claimed value**: partial win p2, 87 / 100 frozen held-out pairs of length L = 500 solved with exact re-encryption (80 / 100 exact canonical starting alphabets, 78 / 100 full trajectory up to unobservable self-encryption bits), 0 / 400 null false positives. Full Criterion B needs at least 90 / 100 and is not claimed.

## Not claimed
- Full Criterion B (recovering the starting alphabets and the left/right selection key for at least 90 of 100 pairs with L <= 500) is not claimed: the solver reached 87 / 100.
- Bit-for-bit recovery of the takeoff key is not claimed; bits at self-encryption steps (pt[t] == ct[t]) are unobservable from the pair.
- Nothing is claimed about the single-ciphertext-only cells or about Classic Chaocipher.
- The 13 unsolved pairs (ids 2, 3, 16, 23, 24, 38, 42, 46, 48, 55, 64, 84, 97) are not claimed.

## Credits
- John F. Byrne, who devised Chaocipher.
- Moshe Rubin, "Chaocipher Revealed: The Algorithm" (2010), and the Chaocipher Clearing House for the published algorithm and status table.
- Kruh and Deavours, for the Extended variant.
- George Lasry, Moshe Rubin, Nils Kopal and Arno Wacker, Cryptologia 2016, solution of Exhibit 6 from in-depth messages.
- Project Gutenberg, for the plaintexts (eBook #1342, Pride and Prejudice; eBook #11, Alice's Adventures in Wonderland, used only in development).
