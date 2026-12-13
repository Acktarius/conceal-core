# PQ progress

The single chronological log of events for the post-quantum track in [roadmap.md](roadmap.md) (entry point: [README.md](README.md)). Dates are America/Toronto. Append; do not rewrite history. Choices go in [DECISIONS.md](DECISIONS.md). Use the entry shape from [../progress.md](../progress.md): What changed / Checks / Live result (optional) / Next.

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

## 2026-12-11 — Formula anchors fixed; open questions per job

Branch `pq` at `2cbd81d4` (`origin/pq` after `git fetch origin pq`). That commit adds [review-final.md](review-final.md) and the four reviews it consolidates; code is unchanged since `80fcb804`.

### What changed

- [formulaes.md](formulaes.md): every anchor re-verified and the wrong ones fixed. `TRANSACTION_VERSION_1/2` at `src/CryptoNoteConfig.h:162-163`. The ring-size check at `src/CryptoNoteCore/Blockchain.cpp:2360`, inside `Blockchain::checkTransactionInputs`. `WalletGreen` writes `WalletSerializerV2::SERIALIZATION_VERSION = 6`; 5 is the V1 converter constant, and `walletd` has no container of its own. `check_inputs_types_supported` takes no height. The P1-4 Base58 length is recomputed with the block formula (8 bytes → 11 characters), giving 4,730 characters for the keys-only two-family address. The method citation is removed from P0-1. `roadmap.md:N` citations become section names. A re-verification table records each correction. The earlier "roadmap.md:88 anchor drift" note is marked superseded, because the roadmap was right.
- [roadmap.md](roadmap.md): each of the 27 jobs gained **Open questions before start**, drawn from a 2026-12-10 confidence-gap analysis and re-checked against the code. Questions only. P1-1, P2-1c and P2-3 record a working assumption, not a decision: the tree stays C++11, and new STARK code will probably be Rust behind a narrow interface. P2-1c now names `Blockchain::checkTransactionInputs` (it said `check_tx_inputs`). Sources link [review-final.md](review-final.md), the four input reviews and the two CCX documents; the line saying the CCX documents were held outside this repository is marked superseded.
- No code, config or consensus change. No score or status changed. DEC-PQ-0001 … DEC-PQ-0007 stay Proposed; the Rust assumption has no DEC.

### Checks

- Code anchors re-read on `2cbd81d4`: `CryptoNoteConfig.h`, `Blockchain.cpp`/`.h`, `CryptoNoteFormatUtils.cpp`, `CryptoNoteSerialization.cpp`, `crypto.cpp`, `Account.cpp`, `Mnemonics.cpp`, `chacha8.h`, `TransactionExtra.h`/`.cpp`, `WalletSerializationV1.cpp`, `WalletSerializationV2.h`, `WalletGreen.cpp`, `WalletLegacySerializer.cpp`, `PaymentGateService.cpp`, `WalletService.cpp`, `Base58.cpp`, `CMakeLists.txt`, and release workflows for `SHA256SUMS`.
- Doc anchors re-read: every `confidence.md:N`, `DECISIONS.md:83`, `docs/DECISIONS.md` DEC-0004, `review-final.md` and plan-document line cited by [formulaes.md](formulaes.md).
- Arithmetic: legacy address 71 bytes → 98 characters; two-family keys-only address 3,440 bytes → 4,730 characters.
- Documentation only. No build or tests run.

### Next

- Maintainers answer the open questions per job, starting with the DEC-PQ entries.
- If a DEC on the Rust working assumption is wanted, it needs its own Proposed entry; none was added here.
- P0-4 PR (unchanged, still first).

## 2026-12-11 — Per-job files

Commit `3e3d57d7` on `pq` (logged on 2026-12-12; dates in this log are America/Toronto).

### What changed

- Added [job-01.md](job-01.md) to [job-27.md](job-27.md), one per job in [roadmap.md](roadmap.md) order (job-01 is KX-1, job-27 is P5-1). Each holds the task, current state, how to reach 88, flags and constraints, open questions (the gap), status, and a Perplexity answer pass that marks each answer EXTERNAL-FACT, REQUIRES MAINTAINER DECISION or, in some files, INTERNAL.
- No roadmap, decision, score or status change. No code change.

### Checks

- Not logged at the time. Re-checked on 2026-12-12 during the layout alignment below: every open question and "to reach 88" item in the roadmap appears verbatim in its job file.

### Next

- Maintainers answer the REQUIRES MAINTAINER DECISION items, starting with the DEC-PQ entries.

## 2026-12-11 — PQ README

Commit `240050cf` on `pq` (logged on 2026-12-12).

### What changed

- Added [README.md](README.md): which file is the source of truth, the role of each file, how a job flows, reading order, and how to read confidence and answers.
- No plan, score, status or decision change.

### Checks

- Not logged at the time. A review on 2026-12-12 found it accurate against the tree, with three gaps: it did not describe the qwen4 pass (added the next day), this log had no entries for the job files or the README, and [roadmap.md](roadmap.md) did not link the job files. The layout alignment below closes all three.

### Next

- Superseded by the 2026-12-12 layout alignment below.

## 2026-12-12 — CI trigger scope (`check.yml`)

Commit `f69468ae` on `pq` (logged on 2026-12-12).

### What changed

- `.github/workflows/check.yml`: `push` and `pull_request` triggers limited to `master` and `development`. Push was `**`; pull_request had no branch filter. [../packaging.md](../packaging.md) carries the matching note.
- Effect on this track: pushes to `pq` and pull requests into `pq` no longer run the build check.

### Checks

- Diff read on 2026-12-12. Remote branches `master`, `development` and `pq` exist.

### Next

- PQ code PRs into `pq` get no automatic build check. Run the build locally, or target a branch the check covers, until a maintainer decides otherwise.

## 2026-12-12 — qwen4 verification pass

Commit `12ac86ad` on `pq` (logged on 2026-12-12).

### What changed

- Every job file gained a "qwen4 pass — merged 2026-12-12" subsection inside its Answers section: an independent read-only check of the Perplexity answers and open questions, audited against Perplexity. Verdicts are AGREE, DISAGREE or UNVERIFIED with file:line citations, followed by items not verified and suggested corrections.
- The Perplexity answers were preserved. The suggested corrections were **not applied**; they stay in the job files until a maintainer reconciles them. No roadmap, decision, confidence or score change.

### Checks

- Not logged at the time. Examples of open disagreements: the canonical HQC-128 ciphertext figure ([job-11.md](job-11.md): 4,433 bytes per the current specification, against the Perplexity pass's 4,497); "CCX-PQ-002 is not present in this repository" ([job-11.md](job-11.md), false); the DEC-0004 Rust-toolchain attribution ([job-07.md](job-07.md), transport-scoped); the Plonky3 audit statement in [job-14.md](job-14.md).

### Next

- A maintainer reconciles the suggested corrections job by job; until then the job text and the roadmap stay as they are.

## 2026-12-12 — Layout and linking alignment

Branch `cursor/pq-docs-layout-align-3bd9` off `pq` at `12ac86ad`. Documentation only.

### What changed

- Four-part layout: [README.md](README.md) is the entry point, [roadmap.md](roadmap.md) is orchestration, [job-01.md](job-01.md) to [job-27.md](job-27.md) are the per-job partition, and this file is the single chronological log.
- [roadmap.md](roadmap.md): the per-job sections were condensed into a **Job index** with, for each of the 27 jobs, number (01 to 27), job ID, a link to `job-NN.md`, phase, status, confidence, fork, blockers and dependencies, and a link to this log. Added a phase overview, cross-cutting blockers and a DEC pointer table. Kept Sources, rules, library facts, order of work (now linking job files), code facts, flagged algorithms and Later. The ⬜/✅ column is superseded by the status words `not started` / `started` / `incomplete` / `done`; all 27 jobs are `not started`.
- Job files: line 3 gained a navigation note linking [README.md](README.md), [roadmap.md](roadmap.md) and this log, and stating that cited roadmap and README line numbers refer to `12ac86ad`. No line was added, so `job-NN.md:N` citations in the qwen4 passes stay valid. The four roadmap arXiv citations were carried over verbatim into the Task sections of [job-12.md](job-12.md) (P2-1a), [job-13.md](job-13.md) (P2-1b), [job-16.md](job-16.md) (P2-1e) and [job-18.md](job-18.md) (P2-1g checkpoint-signature slice), with the HTML link [arXiv 2606.07341](https://arxiv.org/html/2606.07341); no other job cites it. Perplexity and qwen4 content untouched.
- [README.md](README.md): four-part layout, the "let's work on job N" convention, status words, and a description of the qwen4 pass and its unapplied corrections.
- [../README.md](../README.md): the PQ entry links this track's README as entry point and says 27 jobs.
- [formulaes.md](formulaes.md) and [confidence.md](confidence.md): a last-updated note says roadmap job sections named there now resolve to the job files. No formula, ask or score changed.
- No code, CMake, workflow, score, proposal, question or decision change. DEC-PQ-0001 … DEC-PQ-0007 stay Proposed.

### Checks

- Before removing each roadmap job section, a script compared it with its job file. All open questions, "to reach 88" items, Done-when lines, flags and working-assumption lines (Rust on P1-1, P2-1c, P2-3) are verbatim in the job files. The remaining differences are rewordings of the plan, today and proposed lines, each reviewed by hand. The four citations were the only content missing and were carried over.
- Link check over [../README.md](../README.md), [README.md](README.md), [roadmap.md](roadmap.md) and the 27 job files: 294 relative links, all new ones resolve, and [roadmap.md](roadmap.md) links all 27 job files with matching number, ID and file. 11 broken links pre-date this change and were left alone: `releases/6.7.7.md` in [../README.md](../README.md) (never tracked on `pq`), and ten absolute machine paths (`/home/…/conceal-core/…`) in the qwen4 pass of [job-06.md](job-06.md), lines 45 to 48.
- No build or tests: documentation only.

### Next

- Use the "let's work on job N" convention in [README.md](README.md).
- P0-4 PR (unchanged, still first).
- Maintainer reconciliation of the qwen4 suggested corrections.

## 2026-12-12 — Job 07 (P1-1) maintainer decisions Q1–Q3 and upstream verification

Branch `cursor/pq-job07-q1-q3-decisions-a257` off `origin/pq`. Documentation only.

### What changed

- [job-07.md](job-07.md): appended `## Maintainer decisions (Q1–Q3)` recording the maintainer's choices for Q1 (Plonky3 stack, custom audited Poseidon2 AIR over `p3-poseidon2` vs. maintained conventional AIR comparison, `catch_unwind` at C ABI boundary treating verifier panics as consensus + DoS risks), Q2 (three hash roles: Poseidon2 primary with Keccak-256 baseline and BLAKE3 secondary for note tree/commitment/nullifier; conventional vs. Poseidon2 benchmarked for FRI/PCS Merkle hash and Fiat–Shamir challenger; 9 × 31-bit or 4 × 64-bit digest width to clear 256 bits with BHT noted as theoretical only; `cn_fast_hash` vs. Plonky3 Keccak non-interoperability; crate deprecation status), and Q3 (exact spend statement `pk_spend`, `cm`, `nf`, `(root, nf, denom, tx_binding_hash)`, deterministic `rho`, suite-tagged domain constants, leaf-index non-reuse / exact reorg order invariant, binary start with arity-4 alternative, tree-root validity window DEC requirement, one proof per input), plus a verified codebase/upstream facts subsection and an `AGENTS.md` last-updated note. All existing Perplexity and qwen4 passes preserved verbatim; confidence score (40) and status (`not started`) unchanged.
- [job-14.md](job-14.md): appended a maintainer-decision cross-reference recording that Q4 (nullifier and membership relations) is answered by [job-07.md](job-07.md) Q3 (including the leaf-index reorg invariant and tree-root validity window DEC item) and recording the Plonky3 verifier-panic (`catch_unwind`, consensus/DoS audit risk) constraint for Q1, Q2, and Q7. Existing passes, confidence score (20), and status (`not started`) unchanged.
- [formulaes.md](formulaes.md): updated `## P1-1` with the maintainer-selected Q3 spend statement formulas, three hash roles, digest width, `cn_fast_hash` vs. Plonky3 Keccak anchors, Plonky3 challenger / DSFS typed transcript verification, crate deprecation status, verifier-panic constraint, Least Authority PDF scope/dates, and verified `CryptoNoteConfig.h` size-cap anchors (marked maintainer-selected for `P1-1`, pending accepted DEC). Added `AGENTS.md` last-updated and documentation-impact notes.
- No C++, CMake, workflow, confidence score, or DEC status changes; DEC-PQ-0001..0007 in [DECISIONS.md](DECISIONS.md) remain Proposed.

### Checks

- Local code verified on `origin/pq`: `src/CryptoNoteConfig.h:38` (`CRYPTONOTE_BLOCK_GRANTED_FULL_REWARD_ZONE = 100000`), `:39` (`CRYPTONOTE_COINBASE_BLOB_RESERVED_SIZE = 600`), `:95` (`CRYPTONOTE_MAX_TX_SIZE_LIMIT = 99,400` B); `src/crypto/hash-ops.h:38-43, 50-56`, `src/crypto/hash.c:19-27`, `src/crypto/keccak.c:78-118`, `src/crypto/keccak.h:11` confirming `cn_fast_hash` uses original pre-NIST Keccak-256 (`0x01` padding at `keccak.c:101`, `0x80` at `:103`, 136-byte rate, 24 rounds, 32-byte digest).
- Upstream `Plonky3/Plonky3` verified on `main` at `0d803737b681774186cd283b1fd2d8e493655c82` (workspace `Cargo.toml` version `0.8.0`):
  - Least Authority PDFs verified directly: in-repo `audits/` PDF dated 31 July 2024 (6 issues A–F, 6 suggestions) vs. website PDF updated 7 November 2024 (7 issues A–G, adding Issue G duplex-challenger capacity exposure resolved in PR #532); initial review `2edbd19b` (Mar 25 – May 9, 2024), verification `7bb6db50` (June 21, 2024), reports June 25 / July 12, 18, 31 / Nov 7, 2024; `keccak-air` reviewed against native implementation with no issues found (Polygon fixed a missing input constraint during review; no native KAT test at audit time); audit predates recursion and recommends a follow-up after recursion, hiding (ZK), and `circle-FRI`.
  - Challenger decoupling verified in `uni-stark/src/config.rs` (`StarkConfig::new(pcs, challenger)`), `examples/src/proofs.rs`, `examples/src/types.rs`, and `challenger/src/serializing_challenger.rs`; IETF-draft (`draft-irtf-cfrg-fiat-shamir`) typed Fiat–Shamir transcript layer verified in `challenger/src/fs/mod.rs`, `challenger/src/fs/domain_separator.rs`, `uni-stark/src/transcript.rs`, and `docs/caller-obligations.md`.
  - Crate statuses verified: `p3-poseidon2`, `p3-keccak-air`, `p3-blake3-air`, `p3-sha256-air` active; `p3-poseidon2-air` (plus `p3-poseidon1-air`, `p3-monolith`, `p3-monolith-air`, `p3-rescue`, `p3-bn254`) deprecated starting with v0.9.0 with no removal version scheduled; BLAKE3 small-leaf tuning unchecked in README; `Known issues` verifier-panic / `catch_unwind` note verified verbatim.
- Relative Markdown links verified across all four modified files. No build or tests: documentation only.

### Next

- Maintainer answers for Job 07 Q4–Q8 (reference hardware, Phase 1 gate fallback, repo location, Rust DEC, C ABI shape) and Job 14 Q1/Q2/Q3/Q6/Q7.
- Draft and accept `DEC-PQ-*` entries (including canonical `tx_binding_hash` encoding and tree-root validity window policy) alongside `P1-1` benchmark results and `P0-4` chain counts.
- P0-4 PR (unchanged, still first).

## 2026-12-12 — Proposed DEC-PQ-0008, DEC-PQ-0009, and Job 07 Q4–Q7 decisions

Branch `cursor/pq-dec-0008-0009-job07-q4-q7-e797` off `origin/pq`. Documentation only.

### What changed

- [DECISIONS.md](DECISIONS.md): appended two Proposed entries — [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark) (separate repository for the `P1-1` STARK benchmark; keeps `conceal-core` pure C++11/CMake for `P1-1` only, name/owner/licence TBD, git-tagged prover and toolchain pins referenced by commit hash from [job-07.md](job-07.md), C ABI measurement preserved, revisit at Stage 2) and [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) (Stage 1 Rust acceptance for the `P1-1` benchmark repository only, clarifying `DEC-0004` is transport-scoped and quiche-specific, three-layer pinning via `rust-toolchain.toml` / `Cargo.lock` `--locked` / `cargo vendor` `--offline`, `cargo deny` MIT-compatibility check, `catch_unwind` at the C ABI boundary, and Stage 2 daemon verifier gates). Kept `DEC-PQ-0001`..`0007` untouched and Proposed; updated header and `Last updated` note.
- [job-07.md](job-07.md): extended maintainer decisions from Q1–Q3 to **Q1–Q7** (noting Q8 remains open) covering Q4 (desktop prover machines and `< 30 s` / `< 2 GB` proposed caps, separate native/portable builds, optional GPU offload rules and `ack/gpu` OpenCL scaffolding context, mobile prove-locally-or-not-at-all rule with Raspberry Pi 5 proxy, modest-node FC2 floors — 2 vCPU / 4 GB VPS and Raspberry Pi 4 4 GB — with proposed `<= ~10%` of 120 s steady-state budget and IBD sync reporting, plus reproducibility requirements), Q5 (Phase 1 exits on `P1-1` alone, four-step pre-committed fallback order, Zcash Epoch as external comparison point only), Q6 (Proposed [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark)), and Q7 (Proposed [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1)). Preserved all Perplexity and qwen4 passes verbatim; confidence (40) and status (`not started`) unchanged.
- [job-14.md](job-14.md): extended maintainer-decision cross-references to cover **Q3** (FC2 verifier budget anchored to Job 07 Q4's two modest-node floors and proposed `<= ~10%` of 120 s steady-state block verification budget at `DIFFICULTY_TARGET = 120`, `src/CryptoNoteConfig.h:50`) and **Q6 & Q7** (linked to Proposed [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) Stage 1 benchmark-only scope and Stage 2 daemon verifier gates, plus [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark)). Preserved all Perplexity and qwen4 passes verbatim; confidence (20) and status (`not started`) unchanged.
- [roadmap.md](roadmap.md): added [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark) and [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) to the DEC pointer table, linked both from rows `07 P1-1` and `14 P2-1c` (keeping status `not started` and scores 40/20 unchanged), updated the Rust cross-cutting blocker line, and updated the `Last updated` note.
- [README.md](README.md): updated the `DECISIONS.md` summary count from seven (`DEC-PQ-0001`..`0007`) to nine (`DEC-PQ-0001`..`0009`, all Proposed) and added a `Last updated` note.
- No C++, CMake, workflow, confidence score, or DEC acceptance changes.

### Checks

- Local anchors verified on `origin/pq`: `docs/DECISIONS.md:391` (`DEC-0004` transport-scoped QUIC deferral), `docs/DECISIONS.md:447` (quiche-specific Rust note), `src/CryptoNoteConfig.h:50` (`DIFFICULTY_TARGET = 120`).
- All relative Markdown links and fragment anchors checked across every modified file (`docs/pq/DECISIONS.md`, `docs/pq/job-07.md`, `docs/pq/job-14.md`, `docs/pq/roadmap.md`, `docs/pq/progress.md`, `docs/pq/README.md`).
- No build or tests: documentation only.

### Next

- Maintainer decision on Job 07 Q8 (narrow C ABI shape, buffer ownership, error reporting) and Job 14 Q1/Q2/Q7 open items (FFI owner, audit plan, link model, dependency licence audit).
- Resolve `DEC-PQ-0008` TBD repository identity (name, owner, MIT-compatible licence) and `DEC-PQ-0009` open questions (exact stable Rust version, Windows MSVC/GNU ABI choices, CI checker) prior to acceptance.
- Maintainer acceptance of `DEC-PQ-0001`..`0009`.
- P0-4 PR (unchanged, still first).
