# Job 13 — P2-1b. AND-combined KEM notes and view tags

**Source:** docs/pq/roadmap.md § P2-1b. Confidence: 40. Fork: yes.

## Task to accomplish
Implement ML-KEM plus HQC, X25519 optional, under a domain-separated SHAKE256 combiner bound to transaction context, with two-byte view tags (CCX-PQ-002 §7.1.2). The roadmap proposes: ML-KEM-768 mandatory, from liboqs (C, MIT) or OpenSSL 3.5 or later; HQC from liboqs (on by default since 0.16.0) only if DEC-PQ-0002 keeps a second family; SHAKE256 from the same library. Use a published, reviewed combiner construction and follow NIST SP 800-227; do not design one. X25519 only inside the combiner. First PR: library in CMake on every CI platform plus known-answer vectors, no consensus use. Citation (closest match): arXiv 2606.07341 found leftover failures in key exchange and combined cases were API misuse; require a known-answer test for every KEM call path, not only an encapsulate/decapsulate round trip. Their target is Kyber1024 on its own; this job uses ML-KEM-768 inside a hybrid, so their results do not carry over to the combiner.

## Current state (Today)
- No ML-KEM, HQC or SHAKE256 in the tree.
- `cn_fast_hash` is Keccak-256 with original padding, not SHA3 or SHAKE.
- Wallet scanning does one EC derivation per transaction; view tags need a new output field.

## How to reach 88
- FIPS 207 published, or a DEC accepting pre-standard HQC.
- Library pinned and building on Linux, macOS, MSYS2 and Visual Studio.
- Combiner specification reviewed with vectors.
- View-tag leakage analysis.

## Flags & constraints
Flags: HQC (not ML-KEM; standard not yet published), X25519 (hybrid only). The roadmap lists no working-assumption constraint for P2-1b.

## Open questions (gap)
1. Is there a DEC accepting pre-standard HQC, or does the job wait for FIPS 207?
2. Which combiner instantiation (an X-Wing extension or another SP 800-227 §4.6 construction), with which KDF, input order and label, and who reviews it?
3. Is X25519 kept inside the combiner?
4. liboqs or OpenSSL 3.5 or later as the ML-KEM source?
5. Which HQC ciphertext figure is canonical (see P1-5)?
6. What is the view-tag derivation? Nothing in this repository specifies it.
7. What scan-cost and leakage target must the view-tag analysis meet?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Is there a DEC accepting pre-standard HQC, or does the job wait for FIPS 207?" — (b) REQUIRES MAINTAINER DECISION. No DEC-PQ entry accepts pre-standard HQC: DEC-PQ-0002 (Proposed) enables HQC-128 only after FIPS 207 is published or a separate entry accepts the pre-standard specification. Perplexity context: NIST selected HQC in March 2025 as a backup to ML-KEM; FIPS 207 (the planned HQC standard) was not published as of late 2026; FIPS 203 = ML-KEM, FIPS 204 = ML-DSA, FIPS 205 = SLH-DSA, FIPS 207 = HQC (planned). Sources: nist.gov/news-events/news/2025/03/nist-selects-hqc-fifth-algorithm-post-quantum-encryption; nvlpubs.nist.gov/nistpubs/ir/2026/NIST.IR.8547.pdf. The accept/wait choice is a maintainer decision.

2. "Which combiner instantiation (an X-Wing extension or another SP 800-227 §4.6 construction), with which KDF, input order and label, and who reviews it?" — (b) REQUIRES MAINTAINER DECISION (choice and reviewer). Perplexity context: SP 800-227 describes KEM composition and recommends a combiner that generically preserves IND-CCA security and binds relevant context (component ciphertexts and encapsulation keys); it approves deriving a shared secret from the concatenation of component secrets plus other input via an approved KDF, but does not prescribe a unique named combiner for ML-KEM+X25519. X-Wing is a purpose-built ML-KEM-768 + X25519 hybrid using SHAKE-256 for seed expansion and SHA3-256 in the combiner. Sources: tsapps.nist.gov/publication/get_pdf.cfm?pub_id=960583; datatracker.ietf.org/doc/draft-connolly-cfrg-xwing-kem/. The instantiation, KDF, order, label and reviewer are maintainer decisions.

3. "Is X25519 kept inside the combiner?" — (b) REQUIRES MAINTAINER DECISION. DEC-PQ-0002 (Proposed) allows X25519 only inside the combiner, never alone; acceptance is a maintainer decision. Not answerable via Perplexity.

4. "liboqs or OpenSSL 3.5 or later as the ML-KEM source?" — (b) REQUIRES MAINTAINER DECISION (choice). Perplexity context: liboqs supports standardized ML-KEM (FIPS 203) under MIT, has a documented MSYS2 MinGW package and Visual Studio build route; OpenSSL 3.5 added ML-KEM and ML-DSA under Apache License 2.0. Sources: packages.msys2.org/packages/mingw-w64-clang-x86_64-liboqs; docs.openssl.org/3.5/man7/OSSL_PROVIDER-base/. The source choice is a maintainer decision.

5. "Which HQC ciphertext figure is canonical (see P1-5)?" — (a) EXTERNAL-FACT, via Perplexity. Same as P1-5 Q3: the HQC specification of 2025-02-19 gives 4,497 bytes for HQC-128; the IETF overview draft gives 4,433 bytes; 4,497 is canonical (spec size formula with 16-byte salt; NIST IR 8545). Sources: pqc-hqc.org/doc/hqc-specification_2025-02-19.pdf; datatracker.ietf.org/doc/html/draft-prabel-pquip-pqc-overview-00.

6. "What is the view-tag derivation? Nothing in this repository specifies it." — (a) EXTERNAL-FACT (published reference), via Perplexity. Monero's view tag is a one-byte prefilter. Derivation for output index i: shared derivation D = 8(aR) (a = private view key, R = transaction public key); derivation-to-scalar d_i = Hs(D || varint(i)); tag = first byte of Keccak256("view_tag" || d_i). A random non-owned output matches with probability 1/256 (~0.39%), letting a scanner skip the ownership check for ~255 of 256 non-matching outputs; it is a partial, not a 256x, scan speedup, and the one-byte tag is a deliberate distinguisher with limited leakage. Specified in Monero MRL issue #73 and the protocol-upgrade proposal "Update Supplementary Transaction Content" (monero-project/monero issue #6456). Sources: github.com/monero-project/monero/issues/6456; ephemeral.money/docs/protocol/view-tags-and-scanning/. Note: this project must still specify and pin its own derivation; the above is the published reference.

7. "What scan-cost and leakage target must the view-tag analysis meet?" — (b) REQUIRES MAINTAINER DECISION (target and policy). The required scan-cost and leakage targets are project policy; Perplexity returns no target for this chain. Context: Monero's one-byte tag gives a ~1/256 false-positive rate and partial scan savings, with limited leakage as a tradeoff. The target is a maintainer decision.
