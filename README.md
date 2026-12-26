# Extended Chaocipher known-plaintext attack: partial win p2 (87 / 100 at L = 500)

**Author:** lordmaster (mithril-logic)

## Result

This is a confirmed partial result. It meets partial win p2 and does not meet full Criterion B.

On the preregistered frozen benchmark of 100 Extended Chaocipher known-plaintext pairs of English length L = 500, the blind solver produced:

- 87 / 100 re-encrypting recoveries, each verified to reproduce the ciphertext exactly,
- 80 / 100 keys whose canonical starting alphabets exactly match ground truth,
- 78 / 100 keys whose full state trajectory t = 0..499 matches ground truth up to the unobservable self-encryption bits pt[t] == ct[t],
- 0 / 400 false positives on the null controls.

Partial win p2 asks for at least 50 / 100 at L <= 1000. Full Criterion B asks for at least 90 / 100 at L <= 500, and is not met.

Three fresh-context reviews passed, and the honesty gate recorded `CONFIRMED_PARTIAL`.

## Check it yourself

Python 3, standard library only.

```sh
git clone https://github.com/mithril-logic/chaocipher-extended-kpa-partial
cd chaocipher-extended-kpa-partial/package
sh verify-it-yourself/run_checks.sh
```

Expected last line: `PASS`.

The checker pins the SHA-256 of every object file, re-encrypts every recovered key, recounts the solved, canonical-alphabet and trajectory matches, regenerates the 300 extra null ciphertexts from seed 20261224, and counts false positives over all 400 null controls.

To rebuild the solver and spot-test it (needs gcc with AVX2):

```sh
gcc -O3 -march=native -mavx2 -o ext_kpa_v9 how-we-built-it/code/ext_kpa_v9.c -lm
python3 how-we-built-it/code/ref_chaocipher.py
```

## Not claimed

- Full Criterion B (at least 90 / 100 at L <= 500) is not claimed: the solver reached 87 / 100.
- Bit-for-bit recovery of the takeoff key is not claimed; bits at self-encryption steps are unobservable from the pair.
- Nothing is claimed about the single-ciphertext-only cells or about Classic Chaocipher.
- The 13 unsolved pairs (ids 2, 3, 16, 23, 24, 38, 42, 46, 48, 55, 64, 84, 97) are not claimed.

## Credits

- John F. Byrne, who devised Chaocipher.
- Moshe Rubin, "Chaocipher Revealed: The Algorithm" (2010), and the Chaocipher Clearing House.
- Kruh and Deavours, for the Extended variant.
- George Lasry, Moshe Rubin, Nils Kopal and Arno Wacker, Cryptologia 2016.
- Project Gutenberg, for the plaintexts (eBook #1342 and eBook #11).

## Layout

`package/` is the verified submission package, including the frozen benchmark, solver results, panel notes, and `SHA256SUMS`.

## License

Code is MIT. Text and data are CC BY 4.0. See `LICENSE` and `LICENSE-CC-BY-4.0.txt`.
