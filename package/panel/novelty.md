# Novelty panel report — chaocipher-single-message-and-extended-kpa (partial win p2)

context: subagent

Role: independent NOVELTY skeptic.
Claim under review: `claim/CLAIM.md`, an Extended Chaocipher known-plaintext attack (KPA). It reports recovering exact re-encrypting keys for **87 / 100** frozen held-out pairs at `L = 500`, with 0 / 100 false positives on the null benchmark. `claim/results/results_real.json` has `solved: true` on 87 of its 100 entries, which matches the headline count. Whether those recoveries are correct is for the other panel roles to judge. This report only asks whether the result is new.

## 1. Primary status page (fetched once)

- URL: https://chaocipher.com/chaocipher-current-state-of-research.htm
- Fetch: one plain HTTP GET with curl (default curl User-Agent, no spoofing, no retries)
- Time: 2026-12-24 09:32:28 UTC (04:32:28 ET)
- HTTP status: 200 (8164 bytes)
- SHA-256 of response body: `ea089aab4b64ddc9bebbdb5c20ea4f1c4f2771de77df500615090c3b18044a56`
- Page footer: "Created: 11 March 2017  Last Updated: 13 January 2023"
- Target cell, "Ciphertext and corresponding plaintext | Extended", quoted exactly:
  > Ciphertext and corresponding plaintext | Extended | **Open** | This has not yet been tackled.
- This matches the scout record in `claim/scout_record.md`: HTTP 200, the same SHA-256, and the same cell text.
- Neighbouring cells on the same table:
  - "Ciphertext and corresponding plaintext | Classic": Solved (Scheffler 2010, Rubin 2011, Crypto Forum 2015).
  - "In-depth messages, given ciphertext and plaintext | Extended": Solved, "(requires at least 20 messages)", 2016, Lasry/Rubin.
  - "In-depth ciphertext-only messages | Extended": Solved, "(requires 600-800 messages)".
  - "A single ciphertext message | Classic" and "| Extended": both Open.

## 2. This repo

- `TROPHY_CASE.md`: a case-insensitive search for "chaocipher" finds nothing. The only cipher entries are two sealed J.-F. Bouchaudy commitments (Hebern 5-rotor Problem 8 and Kryha v2 Problem 5), which are a different cipher.
- `known-knowns/`: no Chaocipher directory, and a case-insensitive search for "chaocipher" finds nothing across all 46 entries.
- elder-plinius/V3R1T4S pull requests: I listed every page. That is 7 pages of open PRs (616 PRs, #9 to #1566) and 9 pages of closed PRs (888 PRs, #1 to #1544). No PR title or body contains "chaocipher". The GitHub issue/PR search for "chaocipher" in that repo also returned 0. The repo has no releases.

## 3. Literature and code, last 24 months (2025–2026), plus the established prior art

- **Clearing House Progress Report #29** (19 April 2026, https://chaocipher.com/chaocipher-029.htm): lists publications and historical items. It re-poses a 2020 Reddit *Classic* Chaocipher KPA challenge (202 characters, plaintext later supplied). It reports no Extended single-message KPA result. **Progress Report #28** (12 January 2023) has no Extended KPA result either.
- **Established prior art:** Lasry, Rubin, Kopal, Wacker, *Cryptologia* 40(6), 2016, "Cryptanalysis of Chaocipher and solution of Exhibit 6". It solves Extended Chaocipher from *in-depth* messages (at least 20 with known plaintext). It does not solve a single known plaintext/ciphertext pair. Scheffler (2010) and Rubin (2011) solve the Classic single-pair KPA.
- **arXiv API** (`all:chaocipher` and `abs:chaocipher`): 0 results.
- **IACR ePrint search** for "chaocipher": no Chaocipher papers.
- **Zenodo API** (`q=chaocipher`): 2 records.
  - 23858884, Dincer (2026-11-01), "On the Non-Linear Resolution of Millennium Singular Topologies… Chaocipher Dynamic Permutation Matrix". The abstract is non-technical and grandiose. It claims a "resolution" of the cipher but gives no benchmark, no Extended-KPA statement and no verifiable result. The PDF download returned HTTP 403, so I read the metadata only. Nothing in the metadata claims an Extended single-message KPA.
  - 24763709, "Phoenix 1…" (2026-12-02). It says random-wheel Chaocipher is "honestly unresolved" in its K4 work, so it is not a competing result.
- **Cryptologia:** searches turned up only the 2011 and 2015/2016 papers above. I found no 2025–2026 Cryptologia paper on Extended Chaocipher KPA.
- **GitHub repositories** named "chaocipher" (18 found):
  - 123abdul456/ChaoCipher- (2026-12-23): a Classic encrypt/decrypt web app. No releases.
  - jaws-1684/chaocipher (2026-06): a TypeScript implementation. No releases.
  - IPochynyukCoding/Extended-Chaocipher-in-C: "extended" here means an extended *character set* (lower case, digits, symbols), not Rubin's Extended system. Its 6 releases (main_versions through version_1.2.3, including release assets) are encode/decode binaries only.
  - marzelop/chaocipher-visual, brainwagon/chaocipher, pedroalbanese/chaocipher: implementations only, with no releases.
  - Older repos (davityourway, forbesb, mavxg and others) are implementations or Classic crackers.
- **GitHub code search** ("extended chaocipher", "chaocipher extended known plaintext", "chaocipher takeoff", "chaocipher \"left/right\""):
  - stblake/colossus `chaocipher_solver.c` does constructive backtracking KPA for **Classic** Chaocipher only. It has no Extended / left-right takeoff key. No releases.
  - 0xdiid/buttcrack: an implementation that states there is no keyless attack. No releases.
  - Macuyiko/noita-eyes and FlareZ123/liber-primus: experiments on Noita/Liber Primus puzzles that use Chaocipher-like 83-symbol wheels. They are not Extended Chaocipher KPA. No releases.
  - No public code implements or reports a single-message Extended Chaocipher KPA.

## 4. Comparison with published objects

- For this cell, no published object exists. The status page still says "Open — This has not yet been tackled."
- Neighbouring cells:
  - Classic single-pair KPA is solved. The Extended problem adds an unknown left/right takeoff key of up to 500 bits, so a Classic solver does not become an Extended solver through deletion, restriction, relabelling, symmetry or a local polish.
  - Extended in-depth KPA needs at least 20 messages that share the same key. Restricting that to one message does not give a single-message attack.
- The claim does not say it was seeded from a published object. It is a blind solver (`claim/ext_kpa_v9.c`) on a frozen benchmark.
- Baseline for "everything known" on this cell: no result (0 / 100, or "not tackled"). If the claimed 87 / 100 at L = 500 holds up under the correctness and reproducibility checks, it strictly beats that baseline and meets the p2 bar of at least 50 / 100 at L <= 1000. It is not a tie.

## 5. Caveats

- The status page was last updated on 13 January 2023. Progress Report #29 (April 2026) is the later Clearing House summary, and it reports no Extended KPA solution.
- The Dincer Zenodo PDF could not be downloaded (HTTP 403). My judgement relies on its metadata and abstract.
- GitHub PR bodies were searched, but not the file contents inside each PR.

## Verdict

The status page still lists the Extended cell as Open. I found no prior Extended Chaocipher single-message KPA result in the literature, in code or release assets, in TROPHY_CASE.md, in known-knowns/, or in the open or closed V3R1T4S PRs. On novelty, the claim passes.

pass: true
