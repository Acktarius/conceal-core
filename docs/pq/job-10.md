# Job 10 — P1-4. Address design

**Source:** docs/pq/roadmap.md § P1-4. Confidence: 50. Fork: no.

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
