# Job 11 — P1-5. Size model validation

**Source:** docs/pq/roadmap.md § P1-5. Confidence: 60. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Validate the CCX-PQ-002 §7.3 size model and targets. The roadmap proposes a small script under `tools/` that publishes the formula, with the transaction cap and reward zone as inputs, so the model covers consensus economics as well as disk. It also names the HQC parameter set (HQC-128 is the only set that fits the 5.9 KB figure, per F-2).

## Current state (Today)
- Rows 2 and 10 reproduce (F-2). Inputs are self-reported.
- A 92 KB per-transaction proof plus 5.9 KB fits `CRYPTONOTE_MAX_TX_SIZE_LIMIT` (99,400 bytes) for one input only; two such transactions pass the 100,000-byte full-reward zone.

## How to reach 88
- Measured inputs from P1-1 and P1-2.
- The named parameter set.
- Each target tied to a column and transaction rate.
- Targets confirmed by the maintainer as a DEC.

## Flags & constraints
The roadmap lists no Flags line and no working-assumption constraint for P1-5.

## Open questions (gap)
1. Is HQC-128 named as the parameter set by a DEC?
2. Which column and transaction rate does each §7.3 target bind to?
3. Which HQC ciphertext figure is canonical: 4,433 bytes (IETF draft, as cited in [review-final.md](review-final.md)) or 4,497 bytes (HQC specification of 2025-02-19)?
4. Does the model include the block-reward penalty above the full-reward zone, so it covers consensus economics?
5. How does proof size grow with the number of inputs?
6. Which language is the `tools/` script? `tools/` holds only shell today.

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Is HQC-128 named as the parameter set by a DEC?" — (b) REQUIRES MAINTAINER DECISION. DEC-PQ-0002 proposes HQC-128 as the second family, but its Status is Proposed and DECISIONS.md states no entry is accepted. Naming it requires a maintainer DEC.

2. "Which column and transaction rate does each §7.3 target bind to?" — (b) REQUIRES MAINTAINER DECISION (target policy). review-final.md F-2 requires tying each target to a column and a transaction rate; which binding is adopted is a maintainer decision. Not answerable via Perplexity.

3. "Which HQC ciphertext figure is canonical: 4,433 bytes (IETF draft, as cited in [review-final.md](review-final.md)) or 4,497 bytes (HQC specification of 2025-02-19)?" — (a) EXTERNAL-FACT, via Perplexity. The HQC specification of 2025-02-19 (pqc-hqc.org) gives 4,497 bytes for HQC-128; the IETF overview draft (draft-prabel-pquip-pqc-overview-00) gives 4,433 bytes. The canonical figure is 4,497: it follows the specification's size formula (including a 16-byte salt) and matches NIST IR 8545's table; the IETF draft is an informational overview, not the defining specification. Sources: pqc-hqc.org/doc/hqc-specification_2025-02-19.pdf; datatracker.ietf.org/doc/html/draft-prabel-pquip-pqc-overview-00; nvlpubs.nist.gov/nistpubs/ir/2025/NIST.IR.8545.pdf. The repo already documents this discrepancy (formulaes.md:227).

4. "Does the model include the block-reward penalty above the full-reward zone, so it covers consensus economics?" — (b) REQUIRES MAINTAINER DECISION / source-doc question, not answerable via Perplexity. The §7.3 size model lives in CCX-PQ-002, which is not present in this repository, so whether it includes a block-reward penalty cannot be confirmed here. The repo's formulaes.md "Consensus fit" section shows the transaction cap (99,400 B) and full-reward zone (100,000 B) as inputs but does not state a penalty term. The plan author or maintainer must confirm.

5. "How does proof size grow with the number of inputs?" — (a) EXTERNAL-FACT, via Perplexity. Public-input count does not directly determine STARK proof size; size is driven mainly by the trace/domain size and protocol parameters (FRI query count, blowup, folding). For a Merkle-tree membership proof, each additional authenticated item can add data (more opened leaves and authentication paths). More public values alone need not mean a proportionally larger proof; more authenticated openings or a larger computation often do. Proof size is not constant as the trace grows. Sources: blockchainlab.com/whitepaper/stark-fri; arxiv.org/html/2512.10020.

6. "Which language is the `tools/` script? `tools/` holds only shell today." — (b) REQUIRES MAINTAINER DECISION (choice). The repository's `tools/` directory holds only shell scripts today (deploy.sh, fetch_checkpoints.sh, fetch_checkpoints_testnet.sh, make_swap.sh); the language of the new script is a project choice. Not answerable via Perplexity.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Preserved Perplexity pass content verbatim. The qwen4 pass below is an independent read-only verification of the Perplexity answers and the six open questions. Verdicts are AGREE/DISAGREE/UNVERIFIED with file:line citations. MAINTAINER-DECISION items remain flagged as maintainer decisions — no factual answer is asserted for them.

**Q1 — "Is HQC-128 named as the parameter set by a DEC?"** Classification (b) — AGREE.
- DECISIONS.md:7: "Every entry below is **Proposed**. None is accepted." DEC-PQ-0002 (DECISIONS.md:59–72) names HQC-128 as the second family with Status Proposed (:72: "HQC-128 is the second family while FC14 stands"). The plan never names the set (02_CCX-PQ-002 §7.3, plan doc:218 — only "one HQC plus ML-KEM ciphertext"); review-final.md:106 asks to name it.
- Nuance recorded: HQC-128 *is* named in a Proposed DEC; the open part is acceptance, not naming. Correctly kept as a maintainer decision.

**Q2 — "Which column and transaction rate does each §7.3 target bind to?"** Classification (b) — AGREE.
- review-final.md:104 ("Tie each target to a column and a tx rate, or change the target"); confidence.md:186 ("Maintainer DEC tying each §7.3 target to a column and a transaction rate"); the targets are unconfirmed by design (plan doc:226 — "Proposed targets (to be confirmed by the maintainer)"); roadmap.md:245–246 matches job-11.md:15–16. Correctly kept as a maintainer decision.

**Q3 — "Which HQC ciphertext figure is canonical: 4,433 or 4,497?"** Classification (a) — DISAGREE on the conclusion; source claims AGREE.
- Verified source facts: HQC spec revision 2025-02-19, Table 7 — hqc-128 pk 2,249 / sk 56 / ct 4,497 / ss 64; hqc-192 ct 9,042 (Wayback snapshot 20250312140308 of the exact cited URL; the live URL pqc-hqc.org/doc/hqc-specification_2025-02-19.pdf now 404s). NIST IR 8545 (March 2025), Table 7 — hqc-128 2,249/40/4,497; hqc-192 4,522/40/9,042. IETF draft-prabel-pquip-pqc-guidance-00 (July 2025), Table 5 — HQC-128 pk 2,249 / sk 2,305 / ct 4,433 / K 64; HQC-192 ct 8,978 / pk 4,522; HQC-256 ct 14,421.
- **Decisive correction:** the current defining spec — v5.0 (2025-08-22) Table 6 and v5.1 (2026-11-09) Table 9 — gives **4,433** (formula `|cKEM| = ceil(n/8) + ceil((n1·n′2)/8) + |salt|`, salt 16 B → 2,209 + 2,208 + 16 = 4,433). v5.1 Table 9: HQC-1 ek 2,241 / dk 32 / ct 4,433 / K 32; HQC-3 ek **4,514** / dk 32 / ct **8,978** / K 32. The 2025-02-19 revision is superseded by v5.0/v5.1; the Perplexity pass was committed 2026-12-11, ~16 months after v5.0. "4,497 is canonical" is wrong as of the current specification — 4,497 is historical (Feb-2025 revision + IR 8545, both predating v5.0).
- **Additional flags:** (i) the guidance-00 tables are revision-hybrid — pk 2,249 matches the old spec while ct 4,433 matches the new one; review-final.md:61 inherits this ("2,249-byte public key and a 4,433-byte ciphertext"). (ii) guidance-00 (July 2025) predates the v5.0 PDF (2025-08-22) yet already carries 4,433 — the new figures circulated before v5.0 was published. (iii) The old spec's own §2.6.1 formula evaluated at its Table 6 parameters computes to 4,433, suggesting 4,497 was the 2025-02-19 revision's *reference-implementation* table value, not its formula. (iv) NIST's forthcoming HQC standard (FIPS 207, unpublished per DECISIONS.md:67) has not adopted v5.x parameters — unverified; IR 8545 predates v5.0.
- Impact on the fit conclusion: none — formulaes.md:220–225 already shows HQC-128 fits (1,088 + 4,433 = 5,521 B, or 1,088 + 4,497 = 5,585 B) and HQC-192 does not (10,066 / 10,130 B > 5,900 B).

**Q4 — "Does the model include the block-reward penalty above the full-reward zone?"** Classification (b) — DISAGREE on the premise; (c) INTERNAL portion verified.
- The premise "CCX-PQ-002 is not present in this repository" is **false**: the plan doc is in the repo, added in fa1d9a6b (2026-12-10), an ancestor of job-11.md's commit 3e3d57d7. roadmap.md:13 records the correction explicitly ("Superseded 2026-12-11: this line said both documents were held outside this repository; they are in this directory").
- §7.3 (plan doc:216–234) contains **no block-reward penalty term** — inputs only: "92 KB proof per transaction … 45 KB block-level aggregated proof … about 5.9 KB retained per transaction … 720 blocks per day" (:218); targets at :226; mitigations at :228–234 (aggregation, pruning, one KEM ct/tx, tiered retention, snapshot, denominations/fusion). No mention of CRYPTONOTE_MAX_TX_SIZE_LIMIT, the full-reward zone, or any reward penalty in §7.3. The only fee-related item is "proof-size-aware fees" in the §8.1 mapping (:250), not a model term.
- The repo's "Consensus fit" block (formulaes.md:210–215 — 92 + 5.9 = 97.9 KB ≤ 99,400 B; two tx ≈ 195.8 KB > 100,000 B) is the repo's own addition, not §7.3 — job-11.md:42's description of formulaes.md is accurate. Constants verified: CryptoNoteConfig.h:38 `CRYPTONOTE_BLOCK_GRANTED_FULL_REWARD_ZONE = 100000`; :39 `CRYPTONOTE_COINBASE_BLOB_RESERVED_SIZE = 600`; :95 `CRYPTONOTE_MAX_TX_SIZE_LIMIT = ZONE − RESERVED` = 99,400.
- Corrected classification: **(c) INTERNAL and now settled — no, §7.3 has no penalty term.** What remains **(b)** is whether to *extend* the model — roadmap.md:245 and confidence.md:187 propose the tools/ script with the cap and reward zone as inputs "so the model covers consensus economics as well as disk", which presupposes the current model does not.

**Q5 — "How does proof size grow with the number of inputs?"** Classification (a) — AGREE with caveats.
- STARK proof size driven by trace/domain size and protocol parameters, not public-input count: supported by blockchainlab.com/whitepaper/stark-fri (a reading of the Ben-Sasson/Bentov/Horesh/Riabzev FRI paper — "The proof size depends on the number of queries and the folding"; HTTP 200) and arXiv 2512.10020 ("A Comparative Analysis of zk-SNARKs and zk-STARKs: Theory and Practice", Nainwal/Kamble/Awathare, v1 submitted 2025-12-10 — STARK proof size "results from the protocol's reliance on hash-based commitments and the FRI protocol, which requires extensive polynomial evaluations and layered Merkle proofs"). Per-item Merkle membership proofs add O(log N) authentication paths per opened leaf — standard.
- Caveats: (i) the blockchainlab page is a secondary analysis, not the primary whitepaper (primary FRI paper not independently fetched); (ii) neither source directly measures proof size vs input count — the arXiv paper's ~68,564 B STARK figure is for a toy circuit; (iii) project-specific: the planned circuit is a "fixed-shape" membership-plus-nullifier circuit (formulaes.md:117), so under the plan's design proof size is ~constant in input count (trace fixed by design) — consistent with job-11.md:10's "one input only" framing; extra inputs mean extra proofs or a wider circuit; (iv) definitive numbers await P1-1/P1-2 measurements (confidence.md:184; job-11.md:13).

**Q6 — "Which language is the `tools/` script?"** Classification (b) — AGREE.
- `git ls-files tools/` returns exactly: `tools/deploy.sh`, `tools/fetch_checkpoints.sh`, `tools/fetch_checkpoints_testnet.sh`, `tools/make_swap.sh` — matching job-11.md:46 (two untracked `checkpoints_*/` directories exist on disk; the tracked tree is shell-only, so "holds only shell today" is accurate). Language choice is correctly kept as a project/maintainer decision.

### Other premise checks
- job-11.md:3 "Confidence: 60. Fork: no." ✓ roadmap.md:67 (P1-5 row: confidence 60, fork no); P1-1 row ✓ :63.
- job-11.md:6 task summary ✓ roadmap.md:245; "HQC-128 is the only set that fits the 5.9 KB figure" ✓ confidence.md:185, DECISIONS.md:79, review-final.md:106.
- job-11.md:9–10 ✓ roadmap.md:244; rows 2/10 reproduce, row 40 drifts ✓ review-final.md:92, formulaes.md:204, confidence.md:188 ("document, do not 'fix' silently").
- Arithmetic re-checked: 92 + 5.9 = 97.9 KB ≤ 99,400 B ✓; 2 × 97.9 ≈ 195.8 KB > 100,000 B ✓; 1,088 + 4,433 = 5,521 ✓; 1,088 + 4,497 = 5,585 ✓; 1,088 + 8,978 = 10,066 and 1,088 + 9,042 = 10,130 ✓; ratios 257/75 = 3.43×, 1,287/137 = 9.39×, 5,148/372 = 13.84× ✓ (formulaes.md:205, confidence.md:296, review-final.md:168).
- Open questions job-11.md:22–27 match roadmap.md:248–253 verbatim ✓; "no Flags line" ✓ (roadmap.md:241–253 has none).

### items not verified / still open
1. **Exact mechanical cause of the 64-byte ct delta** between the 2025-02-19 revision (4,497) and v5.0 (4,433) — the old PDF's parameter table is garbled in text extraction; the old §2.6.1 formula evaluates to 4,433 at its tabulated parameters, suggesting 4,497 was the reference-implementation table value. Does not change any verdict.
2. **Whether the forthcoming HQC standard (FIPS 207, unpublished per DECISIONS.md:67) adopts the v5.x parameters** (4,433) — unverified; IR 8545 predates v5.0.
3. **The primary FRI whitepaper** (Ben-Sasson et al.) — not independently fetched; only the blockchainlab reading of it and arXiv 2512.10020 (a preprint) were verified.
4. **Q1, Q2, Q6 remain maintainer decisions** (correctly marked — not answered as fact). **Q4's extension question** (whether §7.3 *should* gain a penalty term) also remains maintainer decision, though its factual premise is now settled internally (no penalty term exists in §7.3).
5. **Measured proof sizes from P1-1/P1-2** — still open by design; Q5's project-specific numbers await them.
6. **formulaes.md:227's TODO** ("mark which spec revision the review used") — now resolvable: pin the repo's 4,433/8,978 citations to the IETF drafts / current spec v5.x rather than the superseded 2025-02-19 revision.

### REQUIRES MAINTAINER DECISION items (explicitly not answered as facts)
Q1 (acceptance of DEC-PQ-0002's HQC-128 naming), Q2 (column/transaction-rate bindings), Q6 (tools script language), Q4-extension (whether §7.3 should gain a penalty term).

### Perplexity audit findings (adversarial, sequential)
- **A — Confirmed**: v5.1 (2026-11-09) §4.2 formula `|cKEM| = ceil(n/8) + ceil((n1·n′2)/8) + |salt|`, salt 16 B; Table 9: HQC-1 ek 2,241 / dk 32 / ct 4,433 / K 32; HQC-3 ek **4,514** (not 4,522) / dk 32 / ct 8,978 / K 32.
- **B — Confirmed**: 4,497 / 9,042 are revision-specific values of the Feb-2025 revision and NIST IR 8545 (both predating v5.0); not the current spec's figures.
- **C — Confirmed**: the 2025-02-19 spec Table 7 is historical; pqc-hqc.org/doc/hqc-specification_2025-02-19.pdf now 404s (Wayback snapshot 20250312140308 is the cited source).
- **D — Partially confirmed**: guidance-00 (July 2025) Table 5 gives HQC-128 pk 2,249 / sk 2,305 / ct 4,433 / K 64 and HQC-192 ct 8,978 / pk **4,522** (a different table/version from v5.1 Table 9's 4,514); HQC-256 ct 14,421 confirmed. draft-prabel-pquip-pqc-overview-00 (March 2026) tables **not independently confirmed** — its stated values cannot be verified from search results. Guidance-00 cites a Feb-2025 spec and predates the v5.0 PDF while already carrying 4,433.
- **E — Confirmed**: arXiv 2512.10020 — title "A Comparative Analysis of zk-SNARKs and zk-STARKs: Theory and Practice", authors Ayush Nainwal, Atharva Kamble, Nitin Awathare, v1 submitted 2025-12-10; a preprint, not peer-reviewed.
- **F — Imprecise**: "proof size depends on the number of queries and the folding" is a reasonable high-level summary of FRI (also affected by query count, folding parameters, other protocol parameters, encoding/commitment overhead) — do not attribute the exact wording to the primary FRI paper; the primary whitepaper was not independently fetched.

### Suggested corrections (for the maintainer / file owner — no files changed by this pass)
1. job-11.md:40 (Q3, Perplexity pass) — mark 4,433 (current spec v5.x, consistent with the repo's citations) as canonical; record 4,497 as historical (Feb-2025 revision + IR 8545); note the HQC-192 pk 4,522 (guidance-00) vs 4,514 (v5.1 Table 9) discrepancy.
2. job-11.md:42 (Q4, Perplexity pass) — correct the premise: CCX-PQ-002 is in the repo (added fa1d9a6b, 2026-12-10); §7.3 (plan doc:216–234) has no penalty term; the extension question (whether to add one) remains maintainer decision.
3. formulaes.md:227 — resolve the TODO: pin the repo's 4,433/8,978 citations to the IETF drafts / current spec v5.x; keep 4,497/9,042 as historical (Feb-2025 revision / IR 8545).
4. review-final.md:61 — flag the revision-hybrid values it inherits (pk 2,249 from the old spec, ct 4,433 from the new one).
