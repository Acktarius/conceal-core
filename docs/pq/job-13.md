# Job 13 — P2-1b. AND-combined KEM notes and view tags

**Source:** docs/pq/roadmap.md § P2-1b. Confidence: 40. Fork: yes. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Implement ML-KEM plus HQC, X25519 optional, under a domain-separated SHAKE256 combiner bound to transaction context, with two-byte view tags (CCX-PQ-002 §7.1.2). The roadmap proposes: ML-KEM-768 mandatory, from liboqs (C, MIT) or OpenSSL 3.5 or later; HQC from liboqs (on by default since 0.16.0) only if DEC-PQ-0002 keeps a second family; SHAKE256 from the same library. Use a published, reviewed combiner construction and follow NIST SP 800-227; do not design one. X25519 only inside the combiner. First PR: library in CMake on every CI platform plus known-answer vectors, no consensus use. Citation (closest match): arXiv 2606.07341 found leftover failures in key exchange and combined cases were API misuse; require a known-answer test for every KEM call path, not only an encapsulate/decapsulate round trip. Their target is Kyber1024 on its own; this job uses ML-KEM-768 inside a hybrid, so their results do not carry over to the combiner. Roadmap citation, carried over verbatim on 2026-12-12: **Citation (closest match):** in [arXiv 2606.07341](https://arxiv.org/html/2606.07341), leftover failures clustered in key exchange and combined cases, and the KEM ones were API misuse: wrong method signatures, and an invalid public-key buffer passed to encapsulation. Require a known-answer test for every KEM call path, not only an encapsulate/decapsulate round trip. Their target is Kyber1024 on its own; this job uses ML-KEM-768 inside a hybrid, so their results do not carry over to the combiner.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Read-only verification pass (qwen4) against the Perplexity-pass section and the seven open questions. Verdicts per question (a) EXTERNAL-FACT / (b) REQUIRES MAINTAINER DECISION / (c) INTERNAL.

**Q1 — AGREE.** No DEC accepts pre-standard HQC: DEC-PQ-0002 (Proposed) gates HQC-128 on "only after FIPS 207 is published, or after a separate entry accepts the pre-standard specification" (DECISIONS.md:59, :72). Live checks: NIST selected HQC in March 2025 (nist.gov); FIPS 207 still unpublished as of Dec 2026 (final expected 2027 — matches formulaes.md:263, :495); FIPS 203/204/205 = ML-KEM/ML-DSA/SLH-DSA; NIST IR 8547 is real (final Oct 2026, "Transition to Post-Quantum Cryptography Standards") and states HQC will be an approved post-quantum key-establishment scheme. The accept/wait choice is correctly left to the maintainer.

**Q2 — AGREE.** Perplexity context matches the repo record exactly: SP 800-227 (final 2025-09-18; progress.md:63) §4.6 — approved KDF over a context binding ciphertexts/encapsulation keys/domain separation, X-Wing a cited example, no prescribed suite (formulaes.md:249). Live check of draft-connolly-cfrg-xwing-kem-11 confirms the hash specifics: SHAKE256 for seed/sk expansion (line 369: `expanded = SHAKE256(sk, 96*8)`) and SHA3-256 in the combiner (line 423: `return SHA3-256(concat(...)`; rationale at lines 161/178). Instantiation/KDF/order/label/reviewer remain maintainer decisions — mark stands.

**Q3 — AGREE.** DEC-PQ-0002 allows X25519 only inside the combiner, never alone (DECISIONS.md:73); acceptance is a maintainer decision. Mark stands.

**Q4 — AGREE.** liboqs: MIT, standardized ML-KEM (FIPS 203), HQC on by default since 0.16.0 (roadmap.md:28-40, formulaes.md:261). The cited MSYS2 URL was fetched live and is valid (200, 0.16.0-1, MIT, ships `kem_ml_kem.h` and `kem_hqc.h`). OpenSSL 3.5.0 (2025-04-08) added ML-KEM/ML-DSA/SLH-DSA under Apache-2.0 (roadmap.md:28-40). Source choice is a maintainer decision — mark stands.

**Q5 — AGREE (with caveats).** The answer ("spec 2025-02-19 gives 4,497; IETF overview draft gives 4,433; 4,497 canonical") matches P1-5 (job-11.md:40) and the repo discrepancy record (formulaes.md:220-227, :255; review-final.md:61, :106). Live check: draft-prabel-pquip-pqc-overview-00 §3.1.2 table gives HQC-128 Ciphertext = 4,433 ✓. Caveats (none change the verdict):
- job-10.md:58 — HQC-128 pk size may still shift ~8 B (2,249 vs 2,241) until FIPS 207.
- Minor citation looseness: "NIST IR 8545" — the real IR is 8547 (Fourth-Round Status Report, 2025); topically relevant but the 4,497 figure itself comes from the HQC spec Table 7, which is how the repo attributes it (formulaes.md:227).
- Secondary observation: the same IETF draft table lists HQC-128 Private Key = 2,305, while the repo records spec sk = 56 (formulaes.md:227) — note 2,249 + 56 = 2,305 exactly, so the two documents likely record different key material under "sk". Worth resolving together with the formulaes.md:227 TODO; does not affect the ciphertext verdict.

**Q6 — DISAGREE (answer content); classification (a) is correct.** The broad strokes are confirmed (1-byte tag; 8-byte "view_tag" label; varint-encoded output index; Keccak-256 via cn_fast_hash; first byte taken; ~1/256 false-positive rate; MRL issue #73/#6456), but the formula as written does not match the primary sources. Wrong/garbled points:
1. "D = 8(aR)" is wrong. The merged implementation hashes the raw key derivation (ECDH shared secret aR); there is no ×8 cofactor step in `crypto_ops::derive_view_tag` (monero master, src/crypto/crypto.cpp), and no ×8 in issue #6456 either.
2. The intermediate "derivation-to-scalar d_i = Hs(D || varint(i))" does not exist in the merged code. It is a single-stage hash: `view_tag_full = cn_fast_hash("view_tag" || derivation || varint(output_index))`, first byte taken; no sc_reduce32, no intermediate scalar.
3. The structure is garbled relative to both sources. Merged code: label prefixes the whole concatenation. The answer's "tag = first byte of Keccak256("view_tag" || d_i)" wraps a second hash around an intermediate — matches neither the merged code (single stage) nor #6456 exactly (#6456's intermediate is plain H(aR, t), not Hs(8(aR) || varint(i))).
4. Bad citation: ephemeral.money/docs/protocol/view-tags-and-scanning/ describes a different project's scheme (no varint index, no "view_tag" label) and supports none of the claimed Monero formula.

Corrected formula (primary source: monero-project/monero master, src/crypto/crypto.cpp, crypto_ops::derive_view_tag; declaration/wrapper src/crypto/crypto.h):

`view_tag = first_byte( Keccak256( "view_tag" || aR || varint(i) ) )`

where aR is the 32-byte key derivation (ECDH shared secret), "view_tag" is an 8-byte salt without NUL, and varint(i) uses Monero's variable-length integer encoding. Note: Monero's view-tag hash is cn_fast_hash = Keccak-256 with original padding — the same primitive this repo already implements (hash.c:23-27, keccak.c:78-113, original padding at keccak.c:101/103). No new hash primitive needed, only concat + varint + first-byte logic — plus a new output field (CryptoNote.h:33-35). The repo plans two-byte tags (formulaes.md:259, roadmap §7.1.2), so Monero's 1-byte tag is a reference, not a drop-in.

**Q7 — AGREE.** Scan-cost/leakage targets are project policy; the repo specifies no target; the answer correctly returns no number. Monero context (1/256 FP, partial savings, limited leakage as deliberate tradeoff) confirmed by #73/#6456. Mark stands.

### Other premise checks (read-only verification)
- No ML-KEM/HQC/SHAKE256 in the tree: grep over src/ and include/ -> no matches (earlier "shake" hits were "handshake" noise).
- cn_fast_hash = Keccak-256 original padding: declared hash-ops.h:56, implemented hash.c:23-27 -> keccak1600; keccak.c:78-113 shows original padding (temp[inlen++] = 1; temp[rsiz-1] |= 0x80;), 24 rounds — not SHA3/SHAKE.
- One EC derivation per transaction in wallet scanning: findMyOutputs calls generate_key_derivation once per tx (TransfersConsumer.cpp:63), then per-output underive_public_key (:46); called from preprocessOutputs (:482). View tags need a new output field: KeyOutput has only key (CryptoNote.h:33-35); echoed by roadmap.md:272 and formulaes.md:259.

### Items not verified / still open
- HQC-128 private-key size oddity (2,305 IETF draft vs 56 spec; 2,249 + 56 = 2,305) — resolve with formulaes.md:227 TODO.
- HQC-128 pk size drift (2,249 vs 2,241) — job-10.md:58 caveat.
- Q6 corrected formula needs test-vector/commit verification on the exact merged revision before being adopted as a design reference (see Perplexity audit findings, item 6).

### REQUIRES MAINTAINER DECISION items (explicitly not answered as facts)
- Q1: accept pre-standard HQC vs wait for FIPS 207 (DEC-PQ-0002 gate).
- Q2: combiner instantiation (X-Wing extension vs another SP 800-227 §4.6 construction), KDF, input order, label, reviewer.
- Q3: whether X25519 is kept inside the combiner.
- Q4: liboqs vs OpenSSL 3.5+ as ML-KEM source.
- Q7: scan-cost and leakage target for the view-tag analysis.

### Perplexity audit findings (adversarial, sequential)
1. HQC selection/status: substantially correct, but IR 8547 says HQC will be an approved scheme *after publication*; "FIPS 207/2027" is a plan, not a published standard. (Unverified v5.1 2026-11-09 claim — see below.)
2. SP 800-227: broadly correct, but do not reduce to "concatenate secrets + context"; §4.6.2 approves combiner methods including a SHA-3-based construction; no unique named ML-KEM+X25519 combiner; the cited X-Wing draft's exact citation/wording remains unverified here.
3. X-Wing hash distinction (SHAKE256 expansion vs SHA3-256 combiner): plausible but NOT verified by the returned sources — treat as unverified.
4. liboqs/OpenSSL packaging: 0.16.0 release record (July 9, 2026) says HQC updated and enabled by default; no header paths or MIT license verified; OpenSSL 3.5.0 details/Apache-2.0 unverified. Confidence reduced for Q4's packaging sub-claims.
5. HQC-128 ciphertext size: numbers are version-specific; canonical cannot be decided from retrieved evidence; v5.1 (2026-11-09) claim NOT verified here — see job-11 merge for the repo-tracked v5.1 Table 9 -> 4,433 discrepancy resolution.
6. Monero view-tag: not verifiable from the returned sources — decisive comparison is the exact merged commit + test vectors, not a paraphrase. qwen4's primary-source correction stands as the working reference but needs commit/test-vector confirmation.
7. View-tag rationale: 1/256 probability statement supports the FP figure as a simple probability, but the deliberate-rationale and MRL issue #73 claims require direct source verification — unverified.

### Suggested corrections (for the maintainer / file owner — no files changed by this pass)
- Q6: replace the Perplexity-pass formula ("D = 8(aR); d_i = Hs(D || varint(i)); tag = first byte of Keccak256("view_tag" || d_i)") with the single-stage `first_byte(Keccak256("view_tag" || aR || varint(i)))` from monero master; drop the 8(aR) and intermediate-Hs claims; replace the ephemeral.money citation with monero master src/crypto/crypto.cpp (+ issues #73/#6456 for rationale).
- Q5: align the canonical HQC-128 ciphertext figure across this file and P1-5 with the repo's tracked resolution (job-11 merge: spec 2025-02-19 4,497 B is the stale figure; current v5.x table gives 4,433 B); resolve the private-key-size oddity together with formulaes.md:227 TODO.
- Q1/Q2: keep maintainer marks; note in any future DEC that FIPS 207 remains unpublished (expected ~2027, plan not guarantee).
