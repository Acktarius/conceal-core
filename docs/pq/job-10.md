# Job 10 — P1-4. Address design

**Source:** docs/pq/roadmap.md § P1-4. Confidence: 50. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Design the PQ address as a hash of KEM public keys plus a spend commitment, short form or payment code (CCX-PQ-002 §8.1). The roadmap proposes a full-key address for the first suite, so no registry is needed: a new prefix, same checksum rule as today. Hash or payment-code forms come later, after a metadata review. See DEC-PQ-0003.

## Current state (Today)
- Base58 of two EC keys, prefix `0x7ad4`.
- A hash-only address needs a place to fetch full KEM keys (ML-KEM-768 encapsulation key 1,184 bytes, plus a second-family key). The plan does not say where.

## How to reach 88
- DEC-PQ-0003 accepted.
- Metadata review.
- Size per form.
- List of wallets, exchanges and pools that parse addresses.

## Flags & constraints
The roadmap lists no Flags line and no working-assumption constraint for P1-4.

## Open questions (gap)
1. Will DEC-PQ-0003 be accepted?
2. Which encoding and which exact prefix (DEC-PQ-0003's open questions)?
3. Does the first-suite address include an HQC key? That depends on DEC-PQ-0002.
4. What is the spend commitment, and how large is it? Size per form cannot be computed without it.
5. Which QR and form size limit must the address meet?
6. Which wallets, exchanges and pools parse addresses, and who does the metadata review?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Will DEC-PQ-0003 be accepted?" — (b) REQUIRES MAINTAINER DECISION. DECISIONS.md records DEC-PQ-0003 as Proposed; none of the DEC-PQ entries is accepted. Not answerable via Perplexity.

2. "Which encoding and which exact prefix (DEC-PQ-0003's open questions)?" — (b) REQUIRES MAINTAINER DECISION (choice). Perplexity context on the options: common schemes are Bitcoin Base58Check, SegWit Bech32/Bech32m, and Cardano Bech32; Monero uses Monero-specific Base58 (not Bitcoin Base58Check), encoding 1 prefix byte + 32-byte public spend key + 32-byte public view key + 4-byte Keccak-256 checksum (first 4 bytes) = 69 bytes, typically a 95-character address. Sources: docs.getmonero.org/public-address/standard-address/; developers.cardano.org. The encoding and prefix choice for this suite is a maintainer decision.

3. "Does the first-suite address include an HQC key? That depends on DEC-PQ-0002." — (b) REQUIRES MAINTAINER DECISION. Depends on DEC-PQ-0002, which is Proposed (HQC-128 enabled only after FIPS 207 is published or a separate entry accepts the pre-standard specification). Not answerable via Perplexity.

4. "What is the spend commitment, and how large is it? Size per form cannot be computed without it." — (b) REQUIRES MAINTAINER DECISION (design choice). Perplexity context on typical sizes: a Pedersen commitment on edwards25519 is a 32-byte compressed curve point; a plain hash commitment (SHA-256 or Keccak-256) is 32 bytes; there is no universal spend-commitment size. Sources: rfc-editor.org/rfc/rfc8032.html; eprint.iacr.org/2018/535.pdf. The commitment construction and its size are project design choices.

5. "Which QR and form size limit must the address meet?" — split. QR capacity: (a) EXTERNAL-FACT, via Perplexity. A standard QR Code Model 2 at version 40 (177×177 modules) holds at most 2,953 bytes in byte/binary mode at error-correction level L (2,331 at M, 1,663 at Q, 1,273 at H), or 4,296 alphanumeric characters at L. Source: qrcode.com/en/about/versionPage/versionPage31_40.html. Form-size limit: (b) REQUIRES MAINTAINER DECISION — the limit an address must meet in wallets and exchange forms is a project policy choice, not a web fact.

6. "Which wallets, exchanges and pools parse addresses, and who does the metadata review?" — (b) REQUIRES MAINTAINER DECISION (inventory and process). This project's ecosystem inventory and reviewer assignment are not knowable via Perplexity.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Preserved Perplexity pass content verbatim. The qwen4 pass below is an independent read-only verification of the Perplexity answers and open questions. Verdicts are AGREE/DISAGREE/UNVERIFIED with file:line citations. MAINTAINER-DECISION items remain flagged as maintainer decisions — no factual answer is asserted for them.

**Q1 — "Will DEC-PQ-0003 be accepted?"** Classification (b) REQUIRES MAINTAINER DECISION — matches the doc's mark (job-10.md:36). Verdict: AGREE. docs/pq/DECISIONS.md:7: "Every entry below is **Proposed**. None is accepted." DEC-PQ-0003 is Proposed (DECISIONS.md:106). Acceptance is a maintainer act; not answerable via Perplexity.

**Q2 — "Which encoding and which exact prefix?"** Classification (b) REQUIRES MAINTAINER DECISION (choice) — matches job-10.md:38. Verdict: AGREE with corrections. Monero-address context confirmed against the official spec (docs.getmonero.org/public-address/standard-address/): 69 bytes = 1 network/type byte + 32 B public spend key + 32 B public view key + 4 B checksum; ~95 characters; checksum = first 4 bytes of Keccak-256 over the preceding 65 bytes; Monero uses Monero-specific Base58, not Bitcoin Base58Check. Corrections:
- The *prefix* is genuinely open — DEC-PQ-0003 proposes "a new prefix" (DECISIONS.md:118); `0x7ad4` is only the *current* prefix (DECISIONS.md:114; CryptoNoteConfig.h:22). job-10.md:6 ("a new prefix, same checksum rule as today") is consistent with DEC-PQ-0003.
- Do not conflate Monero's 69 B/95 chars with this repo's address, which is **71 bytes / 98 chars** = varint(`0x7ad4`) (3 B) + 32 B spend + 32 B view + 4 B checksum (formulaes.md:34, :169; Base58.cpp encode_addr appends first `addr_checksum_size`=4 bytes of `cn_fast_hash` over `varint(tag) ‖ data`; hash.c keccakf 24 rounds). Perplexity's Monero context is accurate but describes Monero, not this suite's current format.

**Q3 — "Does the first-suite address include an HQC key?"** Classification (b) REQUIRES MAINTAINER DECISION — matches job-10.md:40. Verdict: AGREE. DEC-PQ-0002 is Proposed (DECISIONS.md:59), HQC-128 gated on FIPS 207 publication or a separate acceptance entry (DECISIONS.md:72); FIPS 207 unpublished per roadmap.md:37-38. DEC-PQ-0003's full-key decision explicitly names "the KEM public keys from DEC-PQ-0002" (DECISIONS.md:118). Caveat: the HQC-128 public key size is not uniquely fixed — repo uses **2,249 B** (confidence.md:176, formulaes.md:175 → 3,433 = 1,184 + 2,249), matching liboqs (pk 2,249 / sk 2,305 / ct 4,433) and corroborated by Utimaco/NIST IR 8545; RustCrypto/KEMs and libQ v5.0.0 give **2,241 B** (32-byte seed_ek, "inert zero-padding" dropped). The exact encoding (and the two-family address length) can shift ~8 B until FIPS 207 lands. The repo's 2,249 B value is legitimate and widely used; the dependency is flagged, not resolved.

**Q4 — "What is the spend commitment, and how large is it?"** Classification (b) REQUIRES MAINTAINER DECISION (design choice) with external size context — matches job-10.md:42. Verdict: AGREE on the factual claims; **citation corrected**. "A Pedersen commitment on edwards25519 is a 32-byte compressed curve point" — supported: edwards25519 point/public-key encoding is 32 octets (RFC 8032, §5.1.2-5.1.5). "A plain hash commitment (SHA-256 or Keccak-256) is 32 bytes" — correct. "There is no universal spend-commitment size" — reasonable. Correction: `eprint.iacr.org/2018/535.pdf` is **"Monero — Privacy in the Blockchain"** (Alonso & Herrera Joancomartí, 2018) — a *descriptive* paper on Monero's privacy, not the definitional reference for Pedersen commitments. Stronger references: T. P. Pedersen, "Non-Interactive and Information-Theoretic Secure Verifiable Secret Sharing" (EUROCRYPT 1991) for the primitive, and the Monero tech spec / Bulletproofs paper for Monero's actual usage. (Bulletproofs ePrint number not re-verified this pass — UNVERIFIED.) Missed findings: the repo's plan already commits to a spend commitment in the address — "PQ address: hash of KEM public keys plus spend commitment, short form or payment code" (02_CCX-PQ-002 §8.1, line 243) and "Addresses derived from keys by hash or payment code" (line 205). The two-family figure in formulaes.md:175 (3,433 B) is **keys-only** — no commitment added — consistent with Q4 being open.

**Q5 — "Which QR and form size limit must the address meet?"** Classification split — QR capacity (a) EXTERNAL-FACT, form limit (b) REQUIRES MAINTAINER DECISION — matches job-10.md:44. Verdict: AGREE with one applicability correction. QR Code Version 40 = 177×177 modules; byte/binary mode L 2,953 / M 2,331 / Q 1,663 / H 1,273; alphanumeric L 4,296 — confirmed against the cited page (qrcode.com/en/about/versionPage/versionPage31_40.html); Perplexity's figures match the doc verbatim. **Applicability correction:** the 4,296 alphanumeric figure does NOT apply to Base58 addresses — alphanumeric mode covers only 0–9 A-Z, no lowercase; this suite's addresses use Base58 (a–z included), so the governing capacities are byte-mode numbers (2,953 / 2,331 / 1,663 / 1,273), not 4,296. Derived size analysis (illustrative, not a claim): two-family keys-only address = 4,730 Base58 chars (progress.md:99; 3 + 3,433 + 4 = 3,440 B → 430×11) — exceeds v40 byte-mode L (2,953), so it does NOT fit a single v40 QR at any level. Single-family (ML-KEM-768 only) keys-only = 3 + 1,184 + 4 = 1,191 B → 1,638 chars; fits v40 byte-mode up to Q (1,638 < 1,663), not H. With a hypothetical 32 B commitment (1,223 B → 1,682 chars) it would fit only L/M. (Commitment size is Q4-open, so these are illustrative.) The form-size limit remains a maintainer/policy choice — correctly left open.

**Q6 — "Which wallets, exchanges and pools parse addresses, and who does the metadata review?"** Classification (b) REQUIRES MAINTAINER DECISION (inventory and process) — matches job-10.md:46. Verdict: AGREE. The ecosystem inventory and reviewer assignment are not in the repo and not a web fact; the repo itself flags this as unknown (confidence.md:175: "Inventory of wallets, exchanges and pools that parse addresses — every external parser must learn the new prefix"; DECISIONS.md:130, :138).

### Items not verified / still open
- Exact new address prefix — maintainer decision (DEC-PQ-0003 open question, DECISIONS.md:138).
- Encoding choice (Base58 vs. other) — maintainer decision (same open question).
- Whether the first suite includes an HQC key — depends on DEC-PQ-0002 (Proposed; FIPS 207 unpublished, roadmap.md:37-38).
- HQC-128 exact public-key encoding/size — unsettled until FIPS 207; repo's 2,249 B matches liboqs but RustCrypto/libQ v5.0.0 use 2,241 B (seed_ek 40 vs. 32 B). Could shift the two-family length.
- Spend-commitment construction and size — maintainer decision (Q4); blocks any "size per form" figure.
- Wallet/exchange/pool parser inventory + metadata reviewer — maintainer decision; not in repo.
- Whether DEC-PQ-0003 will be accepted — maintainer decision.
- Bulletproofs ePrint number — offered as a stronger Q4 citation; NOT re-verified this pass — UNVERIFIED.
- FIPS 207 publication status — repo states unpublished; not independently re-checked this pass.
- `cn_fast_hash` keccakf 24-round implementation detail — code-verified locally by qwen4 but unverifiable externally (UNVERIFIED externally).

### Perplexity audit findings (adversarial, sequential)
- A (QR v40 figures): **confirmed**.
- B (Monero address facts): **confirmed**, with wording caveat — official docs describe the encoding as Monero-specific Base58, not Bitcoin Base58Check.
- C (RFC 8032 edwards25519 point encoding 32 octets): **confirmed** (§5.1.2; public key = that encoding, §5.1.5).
- D (HQC-128 pk size 2,249 vs. 2,241): **uncertain** from available sources — no conclusion on the standardized figure.
- E (eprint 2018/535): **partially confirmed** — identified as "Monero — Privacy in the Blockchain"; the eprint version does NOT establish a Pedersen definition; it is a descriptive paper.
- F (keccak detail): **uncertain** externally; repo-specific implementation verified locally only.

### REQUIRES MAINTAINER DECISION items (explicitly not answered as facts)
Q1 (DEC-PQ-0003 acceptance), Q2 (encoding + exact prefix), Q3 (HQC key in first suite), Q4 (commitment construction/size), Q5-form-limit (wallet/exchange form policy), Q6 (parser inventory + reviewer). Left unresolved; no factual answer asserted for any of them.
