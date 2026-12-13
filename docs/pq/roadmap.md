# PQ roadmap

The orchestration document for the post-quantum (PQ) track of conceal-core. It lists all 27 jobs: the 25 jobs of the CCX-PQ-002 §11 roadmap as they apply to this repository, plus the two unscored infrastructure tracks KX-1 and AU-1. For each job it gives the job number, the job ID, the link to its job file, the status, the confidence, and the blockers. The detail of each job (task, current state, what would reach 88, flags, open questions and answers) is in its file, [job-01.md](job-01.md) to [job-27.md](job-27.md). Events go in [progress.md](progress.md), the single chronological log, and durable choices go in [DECISIONS.md](DECISIONS.md). Start at [README.md](README.md).

This track is separate from the node roadmap in [../roadmap.md](../roadmap.md). The PQ fork uses its own height. It does not share the unscheduled height of node slices 3, 3.5, 3.6 and 4. Pruning and new chain stores come after node slice 5 (MDBX).

**Working on job N:** find row N (01 to 27) or its job ID in the [Job index](#job-index) for status, blockers and the job file link, then read [progress.md](progress.md) for what has already happened. When the status changes, update the row here and append a dated entry to [progress.md](progress.md). A job that fixes an algorithm, a format, a height, or a default also gets an entry in [DECISIONS.md](DECISIONS.md).

Last updated: 2026-12-12, because Proposed [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark) (separate `P1-1` benchmark repository) and [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) (Stage 1 Rust acceptance for the `P1-1` benchmark only) were added to the DEC pointer table and linked from rows `07 P1-1` and `14 P2-1c` (status `not started` and scores 40/20 unchanged; see [progress.md](progress.md)).

Earlier: 2026-12-12, because the docs/pq layout was aligned: this file became the orchestration index. The per-job sections (plan, today, proposed, to reach 88, flags, working assumptions, citations and **Open questions before start**) were removed from here after each was checked against its job file; the job files carry the same content, and the four arXiv citations were carried over verbatim (see [progress.md](progress.md)). The ⬜/✅ Done column is superseded by the status words `not started` / `started` / `incomplete` / `done`; every job is `not started`, which is what ⬜ meant. A phase overview, cross-cutting blockers and a DEC pointer table were added. No score, proposal, question or decision changed. Line numbers cited inside the job files ("roadmap lines N", "roadmap.md:N") refer to this file at `12ac86ad`, before this change.

Earlier: 2026-12-11, because every job (KX-1, AU-1 and the 25 §11 jobs) gained an **Open questions before start** list: the questions that still need answers before the job can start, taken from a 2026-12-10 confidence-gap analysis and re-checked against the code on `pq` at `2cbd81d4`. Questions only; no score, status, proposal or decision changed. P1-1, P2-1c and P2-3 also record a working assumption, not a decision: the tree stays C++11, and new STARK code will probably be Rust behind a narrow interface. P2-1c now names the consensus function correctly, `Blockchain::checkTransactionInputs` (it said `check_tx_inputs`). [review-final.md](review-final.md) and the four reviews it consolidates are now in this directory, and Sources links them and the plan documents. [formulaes.md](formulaes.md) anchors were corrected the same day. (Superseded 2026-12-12: those lists and working assumptions now live in the job files; the job sections were condensed into the Job index.)

Earlier: 2026-12-10, because [confidence.md](confidence.md) was added: a per-job assessment of the information, code, tests and background knowledge each job needs to reach 88, with external facts re-verified by web research the same day. No score changed, no other job text changed. Earlier the same day, P2-1a, P2-1b, P2-1e and the P2-1g checkpoint-signature slice began citing arXiv 2606.07341 for test method (linked in those four jobs only). No other job cites it. Earlier the same day, [formulaes.md](formulaes.md) was added: per-job formulas, equations and cryptographic statements for the 27 jobs, a cross-cutting C++11-vs-Rust section, and a sources section recording every file read and every external fact verified. No score changed, no job text changed. Earlier the same day, the track was created from the 2026-12-10 feasibility assessment of CCX-PQ-002 v0.10 against `development` at `22815c8f`. No code changed.

## Sources

- CCX-PQ-001 v0.10 (problem statement) and CCX-PQ-002 v0.10 (plan), both 2026-12-05: [01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md](01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md) and [02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md](02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md). Section numbers below (§) are CCX-PQ-002. (Superseded 2026-12-11: this line said both documents were held outside this repository; they are in this directory.)
- Final review of CCX-PQ-002, 2026-12-09: [review-final.md](review-final.md). Findings F-1 to F-9 below are from it. It consolidates [review-qwen.md](review-qwen.md), [review-ink-1.md](review-ink-1.md), [review-ink-2.md](review-ink-2.md) and [review-ink-3.md](review-ink-3.md). All five were committed on `pq` in `2cbd81d4`.
- Feasibility assessment, 2026-12-10: the 25 jobs, the scores, and the code facts. Logged in [progress.md](progress.md).
- Per-job confidence assessment, 2026-12-10: what information, code, tests or background knowledge would move each job to 88 or above, with external fact checks. [confidence.md](confidence.md).
- Per-job formulas and crypto, 2026-12-10: the formulas, equations and cryptographic statements for each job in the track, plus the C++11-vs-Rust cross-cutting section. [formulaes.md](formulaes.md).
- [arXiv 2606.07341](https://arxiv.org/html/2606.07341), cited for test method in four jobs only: P2-1a ([job-12.md](job-12.md)), P2-1b ([job-13.md](job-13.md)), P2-1e ([job-16.md](job-16.md)) and the checkpoint-signature slice of P2-1g ([job-18.md](job-18.md)). No other job cites it.

## Rules for this track

- **Confidence** is a judgement that the job can be done as specified in CCX-PQ-002 in this codebase. It is not a measurement. 88 is the bar for starting a job as written. Each job under 88 says what would move it to 88 or above.
- **No hand-rolled cryptography.** Every primitive, combiner and proof system comes from a named, pinned library with known-answer test vectors. Prefer C libraries, because the build is C++11 (`CMAKE_CXX_STANDARD 11`).
- **Key exchange first, authentication next.** Key exchange protects today's traffic against harvest-now-decrypt-later. Authentication follows, with ML-DSA. RSA-3072 or NIST P-384 only as a stopgap where ML-DSA is not supported.
- **Allowed public-key algorithms:** ML-KEM, ML-DSA, NIST P-384, RSA-3072. Anything else is flagged where it appears (see [Flagged algorithms](#flagged-algorithms)).
- **No consensus change without a DEC entry** and a height that is separate from node slices 3 to 4.
- Do not quote a benchmark or a library version that was not measured or checked. Unknowns stay marked TODO.

## Library facts checked on 2026-12-10

Checked against the projects' release notes. Pin exact versions in the PR that adds a dependency.

| Library | Fact | Use here |
| --- | --- | --- |
| OpenSSL 3.5.0 (2025-04-08) | Adds ML-KEM (FIPS 203), ML-DSA (FIPS 204), SLH-DSA (FIPS 205), and the TLS hybrid groups X25519MLKEM768, SecP256r1MLKEM768, SecP384r1MLKEM1024. Default TLS 1.3 group list prefers X25519MLKEM768 and sends key shares for X25519MLKEM768 and X25519 | TLS proxies, release signing, ML-DSA and ML-KEM in tools. Apache-2.0 |
| OpenSSL 3.0.13 | Ubuntu 24.04 package on the assessment VM. `openssl list -kem-algorithms` shows RSA only. SHAKE256 works | Ubuntu 24.04 system OpenSSL cannot provide ML-KEM or ML-DSA |
| OpenSSH 9.9 / 10.0 (2025-04-09) | 9.9 adds `mlkem768x25519-sha256`; 10.0 makes it the default key exchange. Host and user keys stay classical | Operator hosts |
| liboqs 0.16.0 (2026-07-09) / 0.17.0 (2026-12-09) | HQC enabled by default from 0.16.0. 0.17.0 updates mlkem-native and mldsa-native to v2.0.0 and HQC to v5.1.0. MIT | ML-KEM, ML-DSA, HQC in a C library |
| HQC standard | Selected by NIST on 2025-03-11. FIPS 207 not published as a public draft as of early December 2026 (secondary trackers; NIST site not checked directly) | Blocks a "standardised second KEM" claim |

libsodium (ISC) is proposed in [job-16.md](job-16.md) (P2-1e) for Argon2id and XChaCha20-Poly1305. Version not pinned yet.

## Phase overview

| Phase | Jobs | What the phase does |
| --- | --- | --- |
| infra | 01 KX-1, 02 AU-1 | Key exchange, then authentication, on infrastructure. No daemon change. Not scored |
| 0 | 03 P0-1 to 06 P0-4 | Bridge signer, message envelope format, plan fixes and decisions, per-denomination data |
| 1 | 07 P1-1 to 11 P1-5 | Benchmarks outside `conceal-daemon`, address design, size model |
| 2 | 12 P2-1a to 21 P2-3 | The specification split into P2-1a to P2-1h, then testnet, then aggregation and pruning |
| 3 | 22 P3-1, 23 P3-2 | External audits and bug bounty |
| 4 | 24 P4-1 to 26 P4-3 | Fork activation, fee discount, wallet migration tooling |
| 5 | 27 P5-1 | Sunset of unmigrated legacy outputs |

## Order of work

1. [P0-4](job-06.md) per-denomination counts. Read-only, ready now.
2. Key exchange: [KX-1](job-01.md) (TLS and SSH on infrastructure, config only). Then the KEM library gate in [P2-1b](job-13.md) and the message format in [P0-2](job-04.md).
3. Authentication: [AU-1](job-02.md) (release signing, host keys). Then ML-DSA for checkpoints ([P2-1g](job-18.md)), the circuit breaker ([P2-1f](job-17.md)), and the bridge signer ([P0-1](job-03.md)).
4. Plan fixes and decisions: [P0-3](job-05.md) and the Proposed entries in [DECISIONS.md](DECISIONS.md).
5. Small consensus-free PRs in this order: wallet file format ([P2-1e](job-16.md)), transaction version 3 behind a height ([P2-1a](job-12.md)), KEM library and combiner with vectors ([P2-1b](job-13.md)), nullifier and tree storage ([P2-1c](job-14.md)), verifier last.
6. Benchmarks (Phase 1) run outside `conceal-daemon` and feed the size model.

## Job index

Status words:

- `not started`: no work on the job's deliverable yet. The gap analysis and the research passes in the job file do not count as starting.
- `started`: work on the deliverable is under way (a branch, PR, measurement or config change exists) and is logged in [progress.md](progress.md).
- `incomplete`: work stopped short of the job's Done-when or "to reach 88" criteria, or was reverted; the progress entry says what is missing.
- `done`: the deliverable landed and its check is recorded in [progress.md](progress.md).

KX-1 and AU-1 are not among the §11 jobs and are not scored. They come from the assessment's recommendation to add key exchange and authentication tracks. Job numbers follow this order and match the job file names. The History column points to [progress.md](progress.md), where entries name the job ID.

| # | ID | Job | File | Phase | Status | Confidence | Fork | Blockers / dependencies | History |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 01 | KX-1 | TLS 1.3 and SSH hybrid key exchange | [job-01.md](job-01.md) | infra | not started | not scored | no | X25519MLKEM768 at RPC proxies; mlkem768x25519-sha256 on hosts. Needs the endpoint and host inventory, OpenSSL 3.5 or later on proxies, OpenSSH 9.9 or later on hosts | [progress.md](progress.md) |
| 02 | AU-1 | ML-DSA release signing and host keys | [job-02.md](job-02.md) | infra | not started | not scored | no | P-384 or RSA-3072 stopgap. Needs a signing-key custody decision | [progress.md](progress.md) |
| 03 | P0-1 | Bridge signer | [job-03.md](job-03.md) | 0 | not started | 30 | no | Code not in this repository. Needs bridge repository access and a DEC on the signature families | [progress.md](progress.md) |
| 04 | P0-2 | PQ message envelope | [job-04.md](job-04.md) | 0 | not started | 30 | no | Needs recipient KEM keys (P1-4). [DEC-PQ-0002](DECISIONS.md#dec-pq-0002-kem-set-for-notes-and-messages), [DEC-PQ-0003](DECISIONS.md#dec-pq-0003-pq-address-form) | [progress.md](progress.md) |
| 05 | P0-3 | Matrix confirmation | [job-05.md](job-05.md) | 0 | not started | 65 | no | Fix F-1 to F-5 first. Second rater, P0-4 data, [DEC-PQ-0005](DECISIONS.md#dec-pq-0005-licence-of-pq-code-in-conceal-core) | [progress.md](progress.md) |
| 06 | P0-4 | Per-denomination output counts | [job-06.md](job-06.md) | 0 | not started | 92 | no | Ready. Extend `conceal-chain-audit`. Needs a synced node | [progress.md](progress.md) |
| 07 | P1-1 | STARK spend benchmark | [job-07.md](job-07.md) | 1 | not started | 40 | no | Outside `conceal-daemon`. Stack DEC, reference hardware; Proposed [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark), [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) (unaccepted) | [progress.md](progress.md) |
| 08 | P1-2 | Both amount modes | [job-08.md](job-08.md) | 1 | not started | 35 | no | Public mode first. After P1-1; P0-4 data; [DEC-PQ-0001](DECISIONS.md#dec-pq-0001-amount-mode-for-the-first-pq-suite) | [progress.md](progress.md) |
| 09 | P1-3 | Seed-proof cost | [job-09.md](job-09.md) | 1 | not started | 30 | no | Statement is larger than §10.2 says. After P1-1; F-1 contingency | [progress.md](progress.md) |
| 10 | P1-4 | Address design | [job-10.md](job-10.md) | 1 | not started | 50 | no | [DEC-PQ-0003](DECISIONS.md#dec-pq-0003-pq-address-form). HQC key depends on DEC-PQ-0002; metadata review | [progress.md](progress.md) |
| 11 | P1-5 | Size model validation | [job-11.md](job-11.md) | 1 | not started | 60 | no | Add tx cap and reward zone. Inputs from P1-1 and P1-2; HQC parameter set named by a DEC | [progress.md](progress.md) |
| 12 | P2-1a | Versioned suites, v3 transaction | [job-12.md](job-12.md) | 2 | not started | 70 | yes | [DEC-PQ-0007](DECISIONS.md#dec-pq-0007-transaction-version-3-and-crypto_suite_id). PQ fork height; external parser inventory | [progress.md](progress.md) |
| 13 | P2-1b | AND-combined KEM notes, view tags | [job-13.md](job-13.md) | 2 | not started | 40 | yes | [DEC-PQ-0002](DECISIONS.md#dec-pq-0002-kem-set-for-notes-and-messages). FIPS 207 or a pre-standard HQC DEC; library on every CI platform | [progress.md](progress.md) |
| 14 | P2-1c | STARK spend and nullifiers in consensus | [job-14.md](job-14.md) | 2 | not started | 20 | yes | Verifier last. After P1-1; verifier library and FFI owner; Proposed [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark), [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) (Stage 2 daemon Rust DEC still open); storage after node slice 5 | [progress.md](progress.md) |
| 15 | P2-1d | Keys from the 25-word seed | [job-15.md](job-15.md) | 2 | not started | 55 | no | Fresh seed by default. Old-or-new seed DEC; seeded key generation in the pinned library | [progress.md](progress.md) |
| 16 | P2-1e | Wallet file format and migration state | [job-16.md](job-16.md) | 2 | not started | 75 | no | Ships before PQ keys. DEC on library, pin and Argon2id limits | [progress.md](progress.md) |
| 17 | P2-1f | Circuit breaker | [job-17.md](job-17.md) | 2 | not started | 45 | yes | Suite-scoped only. Release-only or signed-message DEC; P2-1a first PR | [progress.md](progress.md) |
| 18 | P2-1g | Signed checkpoints, authenticated peers | [job-18.md](job-18.md) | 2 | not started | 50 | no | DS algorithm 13 today. Peer threat model; DNSSEC algorithm DEC ([DEC-0012](../DECISIONS.md)); any handshake change needs approval against [DEC-0004](../DECISIONS.md) | [progress.md](progress.md) |
| 19 | P2-1h | New deposit type | [job-19.md](job-19.md) | 2 | not started | 25 | yes | After node slices 3 to 4. Deposit-model DEC | [progress.md](progress.md) |
| 20 | P2-2 | Testnet | [job-20.md](job-20.md) | 2 | not started | 50 | testnet | After P2-1a to P2-1c. Seed nodes, faucet, scripts | [progress.md](progress.md) |
| 21 | P2-3 | Aggregation and pruning | [job-21.md](job-21.md) | 2 | not started | 20 | yes | After node slice 5. Recursion measured in P1-1; block format DEC with DEC-PQ-0007; the Rust working assumption has no DEC | [progress.md](progress.md) |
| 22 | P3-1 | External audit(s) | [job-22.md](job-22.md) | 3 | not started | 55 | no | Audit in slices. Budget; auditor shortlist | [progress.md](progress.md) |
| 23 | P3-2 | Bug bounty | [job-23.md](job-23.md) | 3 | not started | 75 | no | Testnet first, value caps. Funding; safe-harbour text | [progress.md](progress.md) |
| 24 | P4-1 | Fork activation, turnstile, supply invariant | [job-24.md](job-24.md) | 4 | not started | 40 | yes | [DEC-PQ-0006](DECISIONS.md#dec-pq-0006-consensus-minimum-ring-size-for-legacy-spends), DEC-PQ-0007. PQ height ordered against node slices 3 to 4 | [progress.md](progress.md) |
| 25 | P4-2 | Fee discount on new notes | [job-25.md](job-25.md) | 4 | not started | 70 | yes | Turnstile only. Discount DEC | [progress.md](progress.md) |
| 26 | P4-3 | Wallet migration tooling | [job-26.md](job-26.md) | 4 | not started | 50 | no | Once in `WalletGreen`, exposed by `walletd`. Wallet list; hardware-wallet plan | [progress.md](progress.md) |
| 27 | P5-1 | Sunset of unmigrated legacy outputs | [job-27.md](job-27.md) | 5 | not started | 30 | yes | [DEC-PQ-0004](DECISIONS.md#dec-pq-0004-sunset-height-and-pull-forward-procedure). F-1 contingency; P1-3 results | [progress.md](progress.md) |

24 of the 25 §11 jobs are under 88. Only P0-4 is at or above it.

## Cross-cutting blockers

Blockers shared by several jobs. [confidence.md](confidence.md) has the full cross-cutting asks, ordered by how many jobs they unlock.

- **Every DEC-PQ entry is Proposed.** None is accepted, so no job that depends on one can start as written. See the table below.
- **No PQ library is linked.** No PQ, STARK, SHAKE256, BLAKE3 or AEAD library is in the build, and OpenSSL is absent on Visual Studio builds (see Code facts below). A pinned library that builds on every CI platform gates 04 P0-2, 13 P2-1b, 15 P2-1d and 16 P2-1e.
- **No accepted DEC for Rust yet.** 07 P1-1, 14 P2-1c and 21 P2-3 assume new STARK code will probably be Rust behind a narrow interface while the tree stays C++11. [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) (Proposed, unaccepted) covers Stage 1 (the separate `P1-1` benchmark repository in [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark)) only; Stage 2 (Rust in `conceal-daemon`) remains a separate future DEC.
- **No PQ fork height.** It must be separate from node slices 3 to 4. Needed by 12 P2-1a, 20 P2-2 (testnet height), 24 P4-1 and 27 P5-1.
- **Node roadmap ordering.** Node slices 3 to 4 come before 19 P2-1h and are ordered against 24 P4-1. Node slice 5 (MDBX) comes before the storage of 14 P2-1c and the pruning of 21 P2-3.
- **Plan defects F-1 to F-5** ([review-final.md](review-final.md)) block 05 P0-3. F-1 also blocks 09 P1-3 and 27 P5-1; F-5 also blocks 27 P5-1.
- **HQC.** FIPS 207 is not published (13 P2-1b), and the canonical HQC-128 ciphertext figure is disputed between the Perplexity and qwen4 passes in [job-11.md](job-11.md) (11 P1-5, 13 P2-1b).
- **Unapplied corrections.** The qwen4 verification passes list suggested corrections in the job files. They are not applied to the job text, this index, scores or decisions until a maintainer reconciles them.

### DECISIONS.md pointers

| Entry | Jobs |
| --- | --- |
| [DEC-PQ-0001](DECISIONS.md#dec-pq-0001-amount-mode-for-the-first-pq-suite) amount mode | 08 P1-2 |
| [DEC-PQ-0002](DECISIONS.md#dec-pq-0002-kem-set-for-notes-and-messages) KEM set | 03 P0-1 (if FC14 is extended to signatures), 04 P0-2, 10 P1-4, 13 P2-1b |
| [DEC-PQ-0003](DECISIONS.md#dec-pq-0003-pq-address-form) address form | 04 P0-2, 10 P1-4 |
| [DEC-PQ-0004](DECISIONS.md#dec-pq-0004-sunset-height-and-pull-forward-procedure) sunset height | 27 P5-1 |
| [DEC-PQ-0005](DECISIONS.md#dec-pq-0005-licence-of-pq-code-in-conceal-core) licence | 05 P0-3, 14 P2-1c |
| [DEC-PQ-0006](DECISIONS.md#dec-pq-0006-consensus-minimum-ring-size-for-legacy-spends) ring-size floor | 24 P4-1 |
| [DEC-PQ-0007](DECISIONS.md#dec-pq-0007-transaction-version-3-and-crypto_suite_id) transaction version 3 | 12 P2-1a, 21 P2-3, 24 P4-1 |
| [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark) P1-1 benchmark repository | 07 P1-1, 14 P2-1c |
| [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) Stage 1 Rust (P1-1 benchmark only) | 07 P1-1, 14 P2-1c |

## Code facts the jobs depend on

Re-checked on `22815c8f`.

- Only `TRANSACTION_VERSION_1` and `_2` exist (`src/CryptoNoteConfig.h:162-163`). The serializer throws `"Wrong transaction version"` above version 2 (`src/CryptoNoteCore/CryptoNoteSerialization.cpp:187`).
- Witnesses are fixed 64-byte `crypto::Signature` vectors. No variable-length proof field. The block header has no suite id (`include/CryptoNote.h`).
- `CRYPTONOTE_MAX_TX_SIZE_LIMIT` is 99,400 bytes and `CRYPTONOTE_BLOCK_GRANTED_FULL_REWARD_ZONE` is 100,000 bytes (`src/CryptoNoteConfig.h:38,95`).
- Consensus checks ring size only between `UPGRADE_HEIGHT_V4` and `UPGRADE_HEIGHT_V5` (`outputIndexes.size() < 3`, `src/CryptoNoteCore/Blockchain.cpp`). `MINIMUM_MIXIN = 5` is a wallet default only.
- The 25-word mnemonic is the 32-byte spend secret, with no KDF. View secret = Keccak of the spend secret (`src/Mnemonics/Mnemonics.cpp`, `src/CryptoNoteCore/Account.cpp`).
- Messages (`TX_EXTRA_MESSAGE_TAG 0x04`) use an EC derivation, `chacha8`, and 4 zero bytes as checksum. No AEAD.
- Wallet container: `chacha8` keyed by `cn_slow_hash_v0(password)`. No AEAD, no tunable KDF.
- No PQ, STARK, SHAKE256, BLAKE3 or AEAD library is linked. OpenSSL is linked only through libunbound, unpinned, and is absent on Visual Studio builds ([DEC-0012](../DECISIONS.md)).
- P2P is plaintext TCP/Levin with no peer key ([DEC-0004](../DECISIONS.md)). RPC is plain HTTP ([DEC-0013](../DECISIONS.md)).
- DNSSEC checkpoint anchor is DS algorithm 13, ECDSA P-256 (`DNSSEC_CHECKPOINT_TRUST_ANCHOR`).
- Releases ship `SHA256SUMS` only. macOS uses ad-hoc `codesign --sign -`.
- `conceal-chain-audit` (`tests/ChainAudit/`) is an existing read-only chain walker.
- The repository licence is MIT. CCX-PQ-002 says research code is AGPL-3.0-or-later.

## Flagged algorithms

Rule: flag any public-key algorithm that is not ML-KEM, ML-DSA, NIST P-384 or RSA-3072.

| Algorithm | Where | Note |
| --- | --- | --- |
| Ed25519 (CryptoNote variant) | Ring signatures, key images, deposits, `proof_of_trust`, AI discovery signatures ([../ai-provider-discovery.md](../ai-provider-discovery.md)); plan: bridge composite, seed proof | Legacy, quantum-broken. Inside composites only during transition |
| X25519 | KX-1 hybrids; plan §7.1.2 optional KEM part | Only inside a hybrid with ML-KEM, never alone |
| HQC | Plan §7.1.2 | Not ML-KEM. FIPS 207 not published |
| SLH-DSA | Plan §7.1.6 bridge composite | Not ML-DSA. Hash-based; justified only by FC14 |
| ECDSA P-256 | DNSSEC DS algorithm 13, `DNSSEC_CHECKPOINT_TRUST_ANCHOR` | Stopgap move to algorithm 14 (P-384) |
| BLS12-381 | Plan §9 comparison only | Not proposed for use |

## Later

- An all-allowed-set TLS group exists: SecP384r1MLKEM1024 (OpenSSL 3.5). It is not in the OpenSSL default list. Consider it for operator-only endpoints if X25519 must be avoided.
- Revisit the HQC flag when FIPS 207 is published.
