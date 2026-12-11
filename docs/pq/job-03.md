# Job 03 — P0-1. Bridge signer

**Source:** docs/pq/roadmap.md § P0-1. Confidence: 30. Fork: no.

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