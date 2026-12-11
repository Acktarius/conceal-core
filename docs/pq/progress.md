# PQ progress

Dated status notes for the post-quantum track in [roadmap.md](roadmap.md). Append; do not rewrite history. Choices go in [DECISIONS.md](DECISIONS.md). Use the entry shape from [../progress.md](../progress.md): What changed / Checks / Live result (optional) / Next.

## 2026-12-10 — Feasibility assessment of CCX-PQ-002

The CCX-PQ-002 v0.10 §11 roadmap was assessed against branch `development` at commit `22815c8f05acff8b2ae602eb24aefb8ca1b2e92a`, with CCX-PQ-001 v0.10 and the 2026-12-09 final review. 25 jobs (the §11 items, with the Phase 2 specification split into P2-1a to P2-1h). 24 of 25 score under 88. Only P0-4 (per-denomination output counts) is at 92.

### What changed

- Created [roadmap.md](roadmap.md): all 25 jobs with intent, confidence, status ⬜, a proposed library, config or PR shape, and what would move each job under 88 to 88 or above. Added two unscored tracks, KX-1 (TLS 1.3 X25519MLKEM768, SSH mlkem768x25519-sha256) and AU-1 (ML-DSA release signing), so key exchange comes first and authentication next.
- Created [DECISIONS.md](DECISIONS.md) with seven Proposed entries: amount mode, KEM set, address form, sunset, licence, ring-size floor, transaction version 3. None is accepted.
- `.gitignore`: `docs/pq` was ignored (commit `060e3cf5`). Narrowed to `docs/pq/*` with exceptions for these three files, so other local files under `docs/pq/` stay untracked.
- Linked the track from [../README.md](../README.md).
- No code, config or consensus change.

### Checks

- Code facts re-read on `22815c8f`: transaction versions 1 and 2 only, serializer throw at `CryptoNoteSerialization.cpp:187`; `CRYPTONOTE_MAX_TX_SIZE_LIMIT` 99,400 and full-reward zone 100,000; ring-size check only between `UPGRADE_HEIGHT_V4` and `UPGRADE_HEIGHT_V5`; `MINIMUM_MIXIN = 5` wallet-only; `TX_EXTRA_MESSAGE_TAG 0x04`; prefix `0x7ad4`; `CMAKE_CXX_STANDARD 11`; `LICENSE` MIT; `tests/ChainAudit/` present.
- Assessment VM (Ubuntu 24.04): OpenSSL 3.0.13; `openssl list -kem-algorithms` lists RSA only; SHAKE256 digest works.
- Release notes checked 2026-12-10: OpenSSL 3.5.0 (ML-KEM, ML-DSA, SLH-DSA, X25519MLKEM768 default); OpenSSH 9.9 and 10.0 (`mlkem768x25519-sha256`, default in 10.0); liboqs 0.16.0 and 0.17.0 (HQC on by default from 0.16.0). HQC FIPS 207 not published as a public draft per secondary trackers dated early December 2026.
- No build or tests: documentation only.

### Next

- P0-4: extend `conceal-chain-audit` with the per-denomination report, in the same pass as node slice 2.95.
- KX-1: proxy and SSH settings on public endpoints and operator hosts.
- Maintainer review of DEC-PQ-0001 to DEC-PQ-0007.
- CCX-PQ-002 revision fixing review findings F-1 to F-5 (P0-3).

## 2026-12-10 — Citation on four jobs

[roadmap.md](roadmap.md) cites [arXiv 2606.07341](https://arxiv.org/html/2606.07341), an empirical study of migrating Python crypto code fragments to PQ algorithms, each checked by a functional test.

### What changed

- P2-1a: method only, landing version 3 and the serializer with a round-trip test. Not a wire-format source.
- P2-1b: closest match. Their leftover KEM failures were API misuse, so a known-answer test is required. Their target is Kyber1024 alone, not ML-KEM-768 in a hybrid.
- P2-1e: local AEAD swap with an old-file-still-opens test. Symmetric, not quantum-safe by itself.
- P2-1g: checkpoint-file signature slice only. TLS and the P2P handshake are excluded.
- No other job cites the paper. No confidence score changed.

### Checks

Paper read on 2026-12-10 (HTML v1): Kyber1024 key-exchange target and Dilithium5/SPHINCS+ signature targets via liboqs-python; ChaCha20-Poly1305 AEAD target; KEM failure cases in the error analysis. Documentation only.

### Next

Unchanged from the entry above.

## 2026-12-10 — Per-job confidence assessment

[confidence.md](confidence.md) was added: for each of the 25 §11 jobs plus the unscored KX-1 and AU-1, the information, code, tests and background knowledge needed to raise confidence to 88, plus nine cross-cutting asks ordered by how many jobs they unlock.

### What changed

- Created [confidence.md](confidence.md): summary table, cross-cutting asks, one section per job with tagged asks ([info], [code], [test], [bg]), and a verification log.
- [roadmap.md](roadmap.md): Sources bullet and last-updated line extended to cite it. No score, status or job text changed.
- No code, config or consensus change.

### Checks

- External facts re-checked on 2026-12-10 with web research (Perplexity): FIPS 207 has no public draft (NIST expects final publication 2027); NIST SP 800-227 final 2025-09-18, §4.6 combiner construction, X-Wing as cited example; Winterfell/Plonky3/Stwo all Rust with no verified C API, Plonky3 the only candidate with a public audit report and a separate unaudited recursion project; no audited Ed25519-in-STARK gadget established; liboqs `OQS_KEM_keypair_derand` ML-KEM-only with a reported 64-byte seed conflicting with FIPS 203 (TODO: verify at pin); OpenSSL 3.5 EVP exposes ML-KEM/ML-DSA/SLH-DSA, SHAKE256, ChaCha20-Poly1305 but not XChaCha20-Poly1305; arXiv 2606.07341 confirmed as the LLM-migration testing study (the roadmap's failure-clustering claim rests on the repository's own paper read, not the web pass).
- Documentation only. No build or tests run.

### Next

- P0-4 PR (unchanged, still first).
- Maintainer review of DEC-PQ-0001 to DEC-PQ-0007 (unchanged, now also the top cross-cutting ask in confidence.md).
- Resolve the three TODOs in confidence.md's verification log when libraries are pinned: liboqs seed-keygen length, liboqs KAT vector paths, OpenSSL 3.5 LTS status.

## 2026-12-10 — Per-job formulas file

[formulaes.md](formulaes.md) was added: for each of the 27 jobs (KX-1, AU-1, P0-1 … P5-1, in [roadmap.md](roadmap.md) order), the formulas, equations and cryptographic statements the job turns on, plus a cross-cutting C++11-vs-Rust section and a sources section recording every file read and every external fact verified. No confidence score changed, no job text changed, no decision made. DEC-PQ-0001 … DEC-PQ-0007 stay Proposed.

### What changed

- Created [formulaes.md](formulaes.md).
- [roadmap.md](roadmap.md): last-updated line and Sources bullet extended to cite it. No code, config or consensus change. No file under docs/pq/ other than progress.md and roadmap.md was modified.

### Checks

- External facts re-verified on 2026-12-10 with Perplexity: SLH-DSA-SHA2-128s (pk 32 B, sig 7,856 B, sk 64 B) and HQC-128 (pk 2,249 B) against FIPS 205 and the 2025-02-19 HQC spec; earlier logs: ML-KEM-768 sizes, ML-DSA-65 sizes, SP 800-227 final 2025-09-18, OpenSSL 3.5 LTS and hybrid group facts, all logged in [formulaes.md](formulaes.md#sources).
- Arithmetic re-checked by hand: two-family address ≈ 4.7 KB (3,433 B × 1.365); P1-5 rows 2/10/40 reproduce (row 40 drift documented, not fixed); sunset blocks from 2026-12-05 (1,069,920 → 2030-12-30; 2031-01-01 = 1,071,360; 2031-12-31 ≈ 1,333,440, not the review row's 1.81M).
- Documentation only. No build or tests run.

### Next

- Maintainer review of [formulaes.md](formulaes.md); no decision changed.
- P0-4 PR (unchanged, still first).
- Resolve the TODOs in [formulaes.md](formulaes.md) and [confidence.md](confidence.md)'s verification log when libraries are pinned: liboqs seed-keygen length, liboqs KAT vector paths, hybrid KDF binding, P-384/RSA-3072 sizes, domain separation, HQC spec revision.
