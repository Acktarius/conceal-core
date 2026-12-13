# Job 03 — P0-1. Bridge signer

**Source:** docs/pq/roadmap.md § P0-1. Confidence: 30. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Guardian signing for the wCCX bridge with Ed25519 plus SLH-DSA, deployable early (§7.1.6, §11) — roadmap lines 133–144. Proposed approach: in the bridge repository, not here, a composite signer: the existing Ed25519 key plus ML-DSA-65 from OpenSSL 3.5 or later. The verifier requires both. SLH-DSA is added only if DEC-PQ-0002's FC14 reasoning is extended to signatures for the bridge. One PR: signer module, verifier, FIPS 204 known-answer vectors. Call it "bridge signer" to avoid the conceal-guardian clash. Status-table note: "Code not in this repository" (phase 0).

## Current state (Today)
No bridge, wCCX or signing code in this repository. "Guardian" here means the conceal-guardian supervisor (DEC-0002), a different program. Where signatures are verified is unknown (roadmap line 136).

## How to reach 88
Access to the bridge repository and its signing flow; where verification runs (off-chain quorum or contract); a DEC on the signature families; a key ceremony and rotation note; OpenSSL 3.5 or later confirmed on the signer hosts (roadmap line 138).

## Flags & constraints
Flags: Ed25519 (composite only), SLH-DSA (not ML-DSA; hash-based, justified only by FC14) (roadmap line 139). No constraint (working assumption) line for this job.

## Open questions (gap)
1. Where is the bridge repository, and who grants access?
2. Does verification run off-chain (quorum) or on-chain (contract)? If on-chain, what verification cost is acceptable?
3. Ed25519 plus ML-DSA-65 only, or SLH-DSA too (FC14 extended to bridge signatures)? No DEC is proposed for this yet.
4. What are the key ceremony, the rotation rule, and the OpenSSL version on the signer hosts?

## Status
Confidence 30. The gap is the four open questions above plus the five items under "To reach 88" (repo access, verification location, signature-family DEC, key ceremony and rotation, OpenSSL version on signer hosts). Status: gap described; Perplexity pass recorded (see Answers section). Answers marked MAINTAINER-DECISION need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "Where is the bridge repository, and who grants access?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** The bridge repository location and access grants are internal to the project ecosystem; no external source can answer.

2. "Does verification run off-chain (quorum) or on-chain (contract)? If on-chain, what verification cost is acceptable?"
   — Split: the **location choice (off-chain vs on-chain) and the acceptable cost** are **REQUIRES MAINTAINER DECISION — not answerable via Perplexity**. Perplexity supplied the following external cost facts to inform the decision:
   - Measured EVM costs (per cited arXiv benchmark and EIPs): optimized NIST-compliant ML-DSA-44 Solidity verifier ≈ 1.19M gas; an EVM-friendly variant ≈ 845k gas but **not interoperable with standard ML-DSA signatures** (different hash construction); less optimized implementations ≈ 4.8–8.1M gas.
   - Falcon-512 Solidity verifiers ≈ 1.5M (EVM-friendly) to 4.8M gas (NIST-compliant), with other implementations ≈ 1.8M+.
   - Proposed precompiles (prospective, not deployed): EIP-8052 Falcon at 3,000 gas; EIP-8355 ML-DSA at ~6,500 gas + 6 gas per message word; older EIP-7619 Falcon at 1,465 gas + 6 per payload word.
   - Comparison: `ecrecover` (secp256k1) costs 3,000 gas; Ed25519 has no standard EVM precompile, with a cited estimate ≈ 10,000 gas.
   - Bottom line from Perplexity: pure-contract PQ verification today is typically hundreds of times more expensive than `ecrecover` (~0.8–8M gas measured); precompile figures are chain-dependent proposals.
   - Citations: arxiv.org/html/2611.08108, EIP-7619, EIP-8052, EIP-7885, zkSecurity/ETHFALCON sources as listed by Perplexity.

3. "Ed25519 plus ML-DSA-65 only, or SLH-DSA too (FC14 extended to bridge signatures)? No DEC is proposed for this yet."
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** Whether FC14 reasoning extends to bridge signatures is an open governance question with no proposed DEC. Relevant external fact recorded from Perplexity: OpenSSL 3.5 does include SLH-DSA support alongside ML-DSA (see Q4), so the tooling exists either way; the decision itself is not web-answerable.

4. "What are the key ceremony, the rotation rule, and the OpenSSL version on the signer hosts?"
   — Split: the **key ceremony and rotation rule** are **REQUIRES MAINTAINER DECISION — not answerable via Perplexity**; the **OpenSSL capability fact** is an **EXTERNAL-FACT answered via Perplexity**:
   - OpenSSL added both SLH-DSA and ML-DSA in **OpenSSL 3.5**, available in the default and FIPS providers.
   - SLH-DSA parameter-set names: `SLH-DSA-SHA2-{128,192,256}{s,f}` and `SLH-DSA-SHAKE-{128,192,256}{s,f}` (s/f = small/fast). ML-DSA names: `ML-DSA-44`, `ML-DSA-65`, `ML-DSA-87`.
   - Perplexity's correction, recorded as returned: SLH-DSA is FIPS 205, not FIPS 203; FIPS 203 specifies ML-KEM, and ML-DSA is FIPS 204.
   - Citations: docs.openssl.org 3.5 man pages (`EVP_PKEY-SLH-DSA`, `EVP_SIGNATURE-SLH-DSA`, `OSSL_PROVIDER-default`, `OSSL_PROVIDER-base`), OpenSSL 3.5 release announcement (2025-02-04) and 3.5.0 notes.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

The following qwen4 findings were merged after an adversarial Perplexity review of the key claims. Existing Perplexity-pass content above is preserved unchanged; corrections and qwen4 verdicts are recorded here.

**1. Bridge repository location/access — REQUIRES MAINTAINER DECISION: AGREE.** No bridge/wCCX/signing code exists in this tree (only doc matches; the one source hit is an unrelated `gtest` string in `external/gtest/src/gtest.cc:206`); the plan doc itself notes the bridge spec was not found in public repositories and may be private (`docs/pq/02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md:338`; `docs/pq/confidence.md:92` calls bridge access "the single biggest blocker"). Location and grants must come from a maintainer.

**2. Cost facts (arXiv 2611.08108 Table 4 + EIP-8052/8355/7619) — AGREE with corrections.** Perplexity verified Table 4 exactly: optimized NIST-compliant ML-DSA-44 Solidity 1,196,707 published / 1,192,929 reproduced (≈ 1.19M); EVM-friendly 847,709 / 845,438 (≈ 845k, **not interoperable with standard ML-DSA** — different hash construction); less optimized 8,100,000 / 8,128,360 (NIST main) and 4,900,000 / 4,833,650 (EVM-friendly main) ≈ 4.8–8.1M; Falcon-512 NIST 4,818,843 (≈ 4.8M) / EVM-friendly 1,547,336 (≈ 1.55M). Bottom line (hundreds of times more expensive than ecrecover; Falcon-512 NIST Solidity 358.7× ECDSA, ML-DSA-44 Solidity 118.1× in the quorum table): AGREE. EIP-8052: 3,000 gas total per Falcon-512 verification (1,000 hash-to-point + 2,000 FALCON_CORE), no additional per-word charge, draft — AGREE on the 3,000 figure (fixed total). EIP-8355: base 6,500 / 9,000 / 13,500 for ML-DSA-44 / -65 / -87, plus 6 gas per 32-byte message word, figures explicitly provisional placeholders needing benchmarking — AGREE with nuance ("~6,500" in the Perplexity pass applies to ML-DSA-44 only). EIP-7619: 1,465 base + 6 gas/word, draft — AGREE. `ecrecover` 3,000 gas — AGREE.
   Corrections/unverified:
   - Falcon "other implementations ≈ 1.8M+": **UNVERIFIED** — no matching figure in the cited sources; closest recorded values: ETHFALCON-512 1,333,506 and Falcon-1024 845,839 (`proofofian/pq-quorum-gas`). Needs the original source identified or the figure dropped.
   - Ed25519 ≈ 10,000 gas estimate: **UNVERIFIED** — no standard Ed25519 precompile exists, but the 10k figure is not stated in the cited paper or EIPs; needs the original citation identified.
   - **EIP-7885 citation — DISAGREE.** EIP-7885 covers NTT (number-theoretic transform) precompiles, not MODEXP gas repricing (MODEXP repricing is EIP-7883). Neither defines a signature scheme; it is still not a PQ-verification-cost EIP. Remove or replace the EIP-7885 citation with EIP-8052/8355/7619.
   - `EIP-7619` is a pre-existing (not new) proposal; "older EIP-7619" phrasing is accurate enough as a draft, not adopted.

**3. Signature families (Ed25519 + ML-DSA-65 vs SLH-DSA too) — REQUIRES MAINTAINER DECISION: AGREE.** FC14 is a KEM-side constraint ("Structured lattice alone is treated as at risk", weight 10; `docs/pq/02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md:105`; `docs/pq/01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md:38`) and DEC-PQ-0002 applies it to KEM families only (`docs/pq/DECISIONS.md:56-99`, status Proposed). No DEC entry for bridge signature families exists; extending FC14 to signatures is a governance call for a maintainer. The parallel deposit question (job-19, `docs/pq/job-19.md:35`) is recorded as maintainer-only — the two should be decided consistently.

**4. Key ceremony, rotation, OpenSSL version on signer hosts — split; corrections.** Split classification AGREE. Key ceremony and rotation rule remain REQUIRES MAINTAINER DECISION (no key ceremony/rotation note or signer-host inventory exists anywhere in the tree; the "OpenSSL version on signer hosts" sub-question is internal ops, recorded nowhere). EXTERNAL-FACT items verified AGREE: OpenSSL 3.5 added SLH-DSA and ML-DSA in the default and FIPS providers (CHANGES 3.5.0: "Add SLH-DSA as specified in FIPS 205", "Add ML-DSA as specified in FIPS 204"; man page `EVP_PKEY-SLH-DSA`; `OSSL_PROVIDER-FIPS`); SLH-DSA parameter names (all 12: `SLH-DSA-SHA2-{128,192,256}{s,f}` and `SLH-DSA-SHAKE-{128,192,256}{s,f}`); ML-DSA names (`ML-DSA-44/65/87`); FIPS mapping — FIPS 203 = ML-KEM, FIPS 204 = ML-DSA, FIPS 205 = SLH-DSA.
   - **OpenSSL 3.5 release date — DISAGREE.** The job file cites "OpenSSL 3.5 release announcement (2025-02-04)". 2025-02-04 was an upcoming release announcement (April 8 listed as the planned date); the **final release and announcement were 2025-04-08** (https://openssl-library.org/post/2025-04-08-openssl-35-final-release/; `github.com/openssl/openssl/releases/tag/openssl-3.5.0`). The repo's own roadmap already records 2025-04-08 (`docs/pq/roadmap.md:34`). The job file must cite 2025-04-08 (final release), or label 2025-02-04 as an announcement.
   - The answer also does not address the "OpenSSL version on the signer hosts" sub-question itself — correctly left for the maintainer (internal ops fact).

**5. Flags / working-assumption line — verified verbatim: AGREE.** Flags line (job-03.md:15) matches `docs/pq/roadmap.md:139` ("Ed25519 (composite only), SLH-DSA (not ML-DSA; hash-based, justified only by FC14)"); roadmap § P0-1 (lines 133–144) contains no "Constraint (working assumption)" line, unlike P1-1, P2-1c and P2-3. Line references (136, 138, 139) and score 30/fork-no match the roadmap (`docs/pq/roadmap.md:59`, `136`, `138`, `139`, `473`). One presentational nit (not a factual error): job-03.md:9 says "No bridge, wCCX **or signing code** in this repository" — the repo contains Ed25519 signing code for ring signatures, key images, deposits and `proof_of_trust` (roadmap.md:470); the accurate claim is "no **bridge** signing code". Left unedited here to keep the merge to the Answers section only.

**Items not verified / still open:**
- Ed25519 ≈ 10,000 gas — unverified; no standard Ed25519 EVM precompile exists; source must be identified.
- Falcon "other implementations ≈ 1.8M+" — unverified; closest measured: ETHFALCON-512 1,333,506; Falcon-1024 845,839 (`proofofian/pq-quorum-gas`).
- EIP-7885 citation — replaced by EIP-8052/8355/7619.
- OpenSSL 3.5 release date — correct to 2025-04-08 (final release; 2025-02-04 was an upcoming announcement).
- Bridge repo location/access, verification location, signature-family DEC, key ceremony/rotation, signer-host OpenSSL versions — REQUIRES MAINTAINER DECISION / ops input, confirmed maintainer-only.
