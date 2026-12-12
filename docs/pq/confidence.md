# PQ job confidence assessment

What each job in [roadmap.md](roadmap.md) needs — information, code, tests, or background knowledge — to raise its confidence to the 88 bar. Companion to the roadmap: the roadmap holds the scores and the proposed shapes; this document holds the concrete asks per job, checked against the repository on `22815c8f`, the [final review](review-final.md), the [Proposed entries](DECISIONS.md), and external facts re-verified with web research on 2026-12-10 (see [Verification log](#verification-log)).

Last updated: 2026-12-12, because [roadmap.md](roadmap.md) became an orchestration index: scores and status stay there, while the proposed shapes and per-job sections moved to [job-01.md](job-01.md) … [job-27.md](job-27.md). A roadmap job section named here now resolves to that job's file. No ask or score changed.

Earlier: 2026-12-10, because the 25-job feasibility assessment was extended with per-job asks and external fact checks. No code changed. No confidence score changed.

## How to read

- **Confidence** is the roadmap's judgement that the job can be done as specified in CCX-PQ-002 in this codebase. 88 is the bar for starting as written. Scores here are copied from [roadmap.md](roadmap.md), not re-scored.
- Each ask is tagged by what it takes to produce:
  - **[info]** — a decision, a datum, an access grant, or an inventory that only maintainers or third parties can supply.
  - **[code]** — code to write, prototype, or land.
  - **[test]** — a test or measurement that must exist and pass.
  - **[bg]** — background knowledge or research to acquire before the job can be shaped.
- **Verified 2026-12-10** marks a fact re-checked with external research on that date. Items that research could not confirm are marked **TODO** and stay open per the roadmap rule "do not quote a benchmark or a library version that was not measured or checked".

## Summary

| Job | Score | Dominant blocker | Main ask |
| --- | --- | --- | --- |
| KX-1 | not scored | infra access; OpenSSL 3.5+ and OpenSSH 9.9+ on hosts | endpoint/host inventory + proxy config + handshake checks |
| AU-1 | not scored | key ownership undecided | signing-key decision + release-pipeline signing + verify doc |
| P0-1 | 30 | no bridge repository access; verifier location unknown | bridge repo access + signature-family DEC |
| P0-2 | 30 | DEC-PQ-0003 and DEC-PQ-0002 not accepted | accept both DECs + library PR that builds on all CI |
| P0-3 | 65 | F-1 to F-5 open; single-rater scores; licence unanswered | CCX-PQ-002 revision + second rater + DEC-PQ-0005 answer |
| P0-4 | 92 | none | land the `conceal-chain-audit` extension PR |
| P1-1 | 40 | stack unnamed; all candidates Rust with no C API; no audited scheme | stack DEC + external harness + measured numbers on named hardware |
| P1-2 | 35 | depends on P1-1 and P0-4 | DEC-PQ-0001 + P0-4 data + fixed statements |
| P1-3 | 30 | no audited in-circuit Ed25519 gadget; statement larger than §10.2 | reviewed statement doc + in-circuit Keccak/Ed25519 experiment |
| P1-4 | 50 | DEC-PQ-0003 open; address length; unknown parser inventory | accept DEC + codec PR + parser inventory |
| P1-5 | 60 | inputs self-reported; HQC parameter set unnamed | measured P1-1/P1-2 inputs + formula script + target DEC |
| P2-1a | 70 | DEC-PQ-0007 open; external parsers unlisted | accept DEC + version-3 PR with round-trip tests |
| P2-1b | 40 | FIPS 207 unpublished; combiner must be pre-existing | DEC-PQ-0002 or pre-standard acceptance + pinned library + combiner spec |
| P2-1c | 20 | no C++11-callable verifier; no audited circuit | P1-1 at 88 + verifier library DEC + audit plan + cost budget |
| P2-1d | 55 | seeded key generation not established in pinned libraries | library seed-keygen verification + domain-separation spec + DEC |
| P2-1e | 75 | Argon2id parameters undecided; three code paths | DEC on pin/limits + container PR covering both engines and `walletd` |
| P2-1f | 45 | breaker mechanism undecided | DEC: release-only or signed message with named key holders |
| P2-1g | 50 | peer threat model missing; DNSSEC change needs release | threat model + DNSSEC DEC + checkpoint-file design |
| P2-1h | 25 | node slices 3 to 4 unfinished; deposit model open | deposit-model DEC + slices done first |
| P2-2 | 50 | depends on P2-1a to P2-1c | seed nodes + faucet + e2e scripts |
| P2-3 | 20 | recursion unaudited; no block field; no pruning store | recursion measurement + block DEC + MDBX after node slice 5 |
| P3-1 | 55 | no budget; no audited PQ-privacy circuit to audit against | budget + auditor shortlist + frozen slice scopes |
| P3-2 | 75 | funding and legal text | funding + safe-harbour + payout terms |
| P4-1 | 40 | DEC-PQ-0006/0007 open; supply-counter design missing | accept DECs + counter design + ordering decision |
| P4-2 | 70 | discount policy undecided | DEC on size, qualifiers, spam bound |
| P4-3 | 50 | external wallet list and hardware plan missing | wallet inventory + FC3 plan + batching policy + UX spec |
| P5-1 | 30 | F-1 contingency and F-5 procedure unwritten | DEC-PQ-0004 accepted + contingency + FS23 policy |

## Cross-cutting asks

These unlock more than one job. Ordered by how many jobs they move:

1. **Maintainer acceptance of DEC-PQ-0001 to DEC-PQ-0007** ([DECISIONS.md](DECISIONS.md)). All seven are Proposed. They gate P0-2, P1-2, P1-4, P1-5, P2-1a, P2-1b, P2-1d, P2-1f, P4-1, P4-2, P5-1. Nothing else in the track can be locked while every decision is open.
2. **The P0-4 report** (per-denomination output counts). Gates DEC-PQ-0001 evidence, DEC-PQ-0006 (thin denominations vs ring floor), P1-2 (hidden mode only if denominations are thin), and P0-3.
3. **A stack DEC for P1-1 plus the external harness.** Gates P1-2, P1-3, P1-5 (measured inputs), P2-1c, P2-3. Verified 2026-12-10: Winterfell, Plonky3 and Stwo are all Rust with no verified C API, so the harness must live outside `conceal-daemon` regardless (consistent with DEC-0004 and [DEC-PQ-0005](DECISIONS.md#dec-pq-0005-licence-of-pq-code-in-conceal-core)).
4. **A pinned crypto-library PR that builds on every CI platform** (Linux, macOS, MSYS2, Visual Studio): liboqs and/or OpenSSL 3.5+, libsodium. Gates P0-2, P2-1b, P2-1d, AU-1, P0-1. Known-answer vectors land with it.
5. **A CCX-PQ-002 revision closing findings F-1 to F-5** ([review-final.md](review-final.md)). Gates P0-3, P5-1, and part of P1-5.
6. **A second independent rater for the §6 matrix.** Gates P0-3 only, but every score in this document inherits the single-rater caveat the final review records (§6.2, §13).
7. **FIPS 207 watch.** Verified 2026-12-10: no public HQC draft as of December 2026; NIST's stated expectation is final publication in 2027. This is the horizon for DEC-PQ-0002's "HQC only after publication" clause and for P2-1b.
8. **Bridge repository access** (P0-1 only).
9. **Funding and legal text** (P3-1, P3-2).

---

## Jobs

### KX-1. TLS 1.3 and SSH hybrid key exchange — not scored

- **Feasibility:** high. Configuration-only, no daemon change, no fork. The only real risks are host software versions and endpoint inventory.
- **What to provide:**
  - **[info]** Inventory of public RPC endpoints and operator hosts; who operates each.
  - **[info]** Confirm OpenSSL 3.5+ is installable on the proxy hosts. The Ubuntu 24.04 assessment VM carries system OpenSSL 3.0.13, which has no ML-KEM (roadmap, "Library facts"). A 3.5+ build or distro package must be named at deploy time. **TODO:** which package or build.
  - **[info]** Confirm OpenSSH 9.9+ (or 10.0) on operator hosts; Ubuntu 24.04's packaged OpenSSH is older than 9.9, so the upgrade path must be named.
  - **[code]** Reverse-proxy configuration: TLS 1.3 only, `X25519MLKEM768` first in the group list (OpenSSL 3.5 default, verified 2026-12-10). SSH: `KexAlgorithms mlkem768x25519-sha256` for 9.9, default for 10.0.
  - **[test]** Recorded handshake checks per endpoint (TLS negotiates X25519MLKEM768; SSH negotiates `mlkem768x25519-sha256`), logged in [progress.md](progress.md) as the job's done-when.
  - **[bg]** None beyond the roadmap's library facts.

### AU-1. ML-DSA release signing and host keys — not scored

- **Feasibility:** high. OpenSSL 3.5 exposes ML-DSA through `EVP_SIGNATURE` (verified 2026-12-10); ML-DSA-65 signatures are 3,309 bytes (final review F-7).
- **What to provide:**
  - **[info]** Key-ownership decision: who holds the ML-DSA-65 signing key, where it lives, and the rule that it stays off CI runners until a key-handling decision exists.
  - **[info]** Host-key stopgap choice: OpenSSH has no ML-DSA keys, so `ecdsa-sha2-nistp384` or RSA-3072 (roadmap rule allows both).
  - **[code]** Release-pipeline step that signs `SHA256SUMS` detached with ML-DSA-65 plus a P-384/RSA-3072 stopgap signature; a documented verify command.
  - **[test]** Verify on a clean machine for one tagged release; record in [progress.md](progress.md).
  - **[bg]** None.

### P0-1. Bridge signer — 30

- **Feasibility:** medium once access exists. The crypto is routine (OpenSSL 3.5 `EVP_SIGNATURE` for ML-DSA-65, composite with existing Ed25519). The blockers are access and unknowns, not code.
- **What to provide:**
  - **[info]** Access to the bridge repository and its signing flow. This is the single biggest blocker: the job cannot be specified from this repository at all.
  - **[info]** Where verification runs: off-chain quorum or on-chain contract. Determines whether the verifier is a library or a contract, and what "both signatures required" means in practice.
  - **[info]** A DEC on the signature families: Ed25519 + ML-DSA-65 composite; SLH-DSA only if FC14 reasoning is extended to bridge signatures.
  - **[info]** Key ceremony and rotation note; confirmation of OpenSSL 3.5+ on signer hosts.
  - **[code]** In the bridge repository: signer module, verifier, known-answer vectors. One PR, named "bridge signer" to avoid the conceal-guardian clash.
  - **[test]** FIPS 204 known-answer vectors; composite test proving both signatures are required and either alone is rejected.
  - **[bg]** FC14 (lattice-alone risk, weight 10) as it would apply to signatures rather than KEMs.

### P0-2. PQ message envelope — 30

- **Feasibility:** medium. The format spec and library integration are straightforward; on-chain use is blocked on P1-4 regardless.
- **What to provide:**
  - **[info]** DEC-PQ-0003 accepted (how the sender gets the recipient's KEM key) and DEC-PQ-0002 accepted (KEM set). Both are Proposed; until then the envelope has no defined recipient key.
  - **[code]** Format specification for a new versioned extra tag (0x04 stays readable): field layout, KEM encapsulation, AEAD tag replacing the zero checksum. Library integration in CMake on every CI platform including Visual Studio.
  - **[test]** Known-answer vectors for ML-KEM; AEAD encrypt/decrypt round trip; 0x04 still-parseable test.
  - **[bg]** Verified 2026-12-10: OpenSSL EVP has ChaCha20-Poly1305 but **not** XChaCha20-Poly1305, so the XChaCha20-Poly1305 option means libsodium (ISC, acceptable under DEC-PQ-0005). If the full combiner is used, NIST SP 800-227 §4.6 (verified 2026-12-10, see P2-1b) is the construction reference. HQC and X25519 remain flagged.
- **Note:** ships as spec + library + vectors only; no consensus use until PQ addresses exist.

### P0-3. Matrix confirmation — 65

- **Feasibility:** high as governance work; the code facts are already gathered. This is the highest-scoring blocked job because most of it is writing, not engineering.
- **What to provide:**
  - **[info]** A published CCX-PQ-002 revision that closes F-1 (break-before-sunset contingency), F-2 (size targets vs table), F-3 (stale §6.4 sensitivity), F-4 (FC15 exemption argument), F-5 (sunset height and procedure), and folds in the code facts that change scores (no consensus ring floor; seed proof larger than one scalar multiplication; per-transaction proofs exceed today's size limits).
  - **[info]** A second independent rater's scores for the §6 matrix. Current scores are single-rater (final review §6.2, §13).
  - **[info]** The P0-4 report as data for the amount-mode row.
  - **[info]** The licence question answered: DEC-PQ-0005 accepted or replaced.
  - **[code]** None. Decisions move out of Proposed in [DECISIONS.md](DECISIONS.md); outcomes are recorded there.
  - **[test]** None.
  - **[bg]** None new.

### P0-4. Per-denomination output counts — 92

- **Feasibility:** ready. Public data, existing read-only walker (`tests/ChainAudit/`), no consensus change, one small tested PR. The only job at or above the bar.
- **What to provide:**
  - **[code]** The PR extending `conceal-chain-audit`: outputs, key images, unspent per `Currency::PRETTY_AMOUNTS` entry and per non-pretty amount; multisig outputs and their spend state; node height and date recorded.
  - **[test]** Unit test of the report on a synthetic chain; the run itself in the same pass as node slice 2.95 and the slice 3 pretty-amount scan.
  - **[info]** Nothing external. This is the data other jobs wait on (DEC-PQ-0001, DEC-PQ-0006, P1-2), so it should land first.
  - **[bg]** None.

### P1-1. STARK spend benchmark — 40

- **Feasibility:** medium. Proving technology is mature, but this job carries three genuine unknowns: stack choice, circuit design, and audit status. Verified 2026-12-10: no audited PQ privacy scheme exists, and none of the candidate stacks is a drop-in for C++11.
- **What to provide:**
  - **[info]** A DEC naming the stack, its licence, and an audit report. Verified 2026-12-10 candidate status:
    - **Plonky3** — dual Apache-2.0/MIT; a public Least Authority audit report exists (Nov 2024, scope not re-verified here); Keccak AIR present; recursion exists as a separate actively-developed project (`plonky3-recursion`) that is unaudited.
    - **Winterfell** — MIT; repository describes itself as unaudited research software; recursion and native Keccak support not verified.
    - **Stwo** — Apache-2.0; audit status not established; lists a Keccak-256 Fiat–Shamir channel (not proof of a Keccak-computation AIR).
    - All three are Rust with **no verified C-callable API**; an FFI boundary must be written and maintained either way. Licences are compatible with DEC-PQ-0005 as written (Apache-2.0 listed).
  - **[info]** Named reference hardware: one desktop and one mobile/low-end device (FC2 verifier cost).
  - **[info]** A fallback if the external research named as the Phase 1 gate slips (final review §5 notes Phase 1 has no fallback if the Zcash Epoch estimate slips or does not measure this circuit).
  - **[code]** Separate repository or `tools/` experiment that never links into `conceal-daemon`: fixed-shape membership-plus-nullifier circuit, published scripts, raw numbers.
  - **[test]** Measured proof size, prover time, verifier time, memory on the named hardware; verifier time on a low-end node; recursion cost measured so P2-3 is not a surprise. Note: no stack publishes comparable membership-circuit numbers (verified 2026-12-10), so these measurements are net-new and cannot be replaced by citations.
  - **[bg]** Audit status and recursion support of the chosen stack; in-circuit hash choice (Keccak is expensive; Plonky3's published Keccak-f figures — about 265 ms proof for 1,365 permutations on one AWS configuration — are configuration-specific, verified 2026-12-10).

### P1-2. Both amount modes — 35

- **Feasibility:** medium; entirely derivative of P1-1 and P0-4. No independent technical risk beyond the harness.
- **What to provide:**
  - **[info]** P1-1 at 88 (harness and stack settled).
  - **[info]** P0-4 data: which denominations are thin, which decides whether hidden mode is needed at all.
  - **[info]** DEC-PQ-0001 accepted (public denominated first; hidden later as a new `crypto_suite_id`).
  - **[code]** Same harness, second fixed statement per mode. Public mode first: smaller circuit, matches today's public amounts and FS30.
  - **[test]** Same hardware and metrics as P1-1 for both modes.
  - **[bg]** None new.

### P1-3. Seed-proof cost — 30

- **Feasibility:** low-medium. This is the highest technical-risk job in the track. Verified 2026-12-10: no audited implementation of full Ed25519 verification inside a hash-based STARK is established by available sources; a 2026 paper (ISC 2026) reports feasibility of full Ed25519 verification under native SHA-3 but is not an audited library; SP1's Ed25519 syscall is a zkVM feature, not a reusable AIR gadget.
- **What to provide:**
  - **[info]** A reviewed statement document under `docs/pq/`: the real statement is at least two variable-base and one fixed-base scalar multiplication, a hash-to-curve map, and several Keccak calls (roadmap, P1-3) — larger than §10.2's "one Ed25519 scalar multiplication".
  - **[info]** A decision on whether the legacy key image is inside the proof statement.
  - **[info]** The F-1 contingency written: a discrete-log attacker spends unmigrated outputs without any seed proof; pulling the sunset forward does not recover them.
  - **[code]** In-circuit Keccak and Ed25519 implementation in the P1-1 harness. Keccak has published benchmarks (Plonky3, Binius64); Ed25519-in-STARK does not have a reusable audited gadget, so this is experiment code, not integration.
  - **[test]** Prover time on target devices; constraint counts; early measurement before Phase 1 ends.
  - **[bg]** Treat as a late-recovery path, not the main migration route. Study what the 2026 Ed25519-under-SHA-3 paper actually implemented and whether its cost figures are reproducible (**TODO**: not established by the 2026-12-10 check).
- **Flag:** Ed25519 proven inside the circuit; legacy relation only.

### P1-4. Address design — 50

- **Feasibility:** medium-high. A full-key address is a codec problem, not a protocol problem. The cost is length and the unknown is the parser ecosystem.
- **What to provide:**
  - **[info]** DEC-PQ-0003 accepted: full-key address for the first suite (KEM public keys + spend commitment, new prefix, today's checksum rule); short/payment-code forms deferred pending a metadata-leak review.
  - **[info]** Metadata review even for the full-key form (what leaks: key reuse across chains, QR metadata, exchange forms).
  - **[info]** Inventory of wallets, exchanges and pools that parse addresses — every external parser must learn the new prefix.
  - **[code]** Address codec PR: prefix, checksum rule, encode/decode. Size analysis per form: ML-KEM-768 encapsulation key alone is 1,184 bytes; with an HQC-128 public key (2,249 bytes) a two-family address exceeds 3.4 KB before Base58 expansion — check QR and form limits before fixing the format.
  - **[test]** Round-trip codec tests; rendering check in a QR generator and in the desktop wallet's address field.
  - **[bg]** None.

### P1-5. Size model validation — 60

- **Feasibility:** high. The arithmetic is already redone in the final review (F-2); what is missing is measured inputs and a pinned parameter set.
- **What to provide:**
  - **[info]** Measured inputs from P1-1 and P1-2 (proof sizes are self-reported today: 92 KB / 28 KB / 45 KB, final review §13).
  - **[info]** The HQC parameter set named in the model: HQC-128 is the only set that fits the ~5.9 KB per-transaction figure (F-2: ML-KEM-768 ciphertext 1,088 + HQC-128 ciphertext 4,433 = 5,521 bytes, leaving ~0.4 KB for nullifiers and extras; HQC-192 ciphertext is 8,978 and does not fit).
  - **[info]** Maintainer DEC tying each §7.3 target to a column and a transaction rate (the final review shows the targets and the table describe different nodes at different rates).
  - **[code]** Small script under `tools/` publishing the formula, with `CRYPTONOTE_MAX_TX_SIZE_LIMIT` (99,400 bytes) and `CRYPTONOTE_BLOCK_GRANTED_FULL_REWARD_ZONE` (100,000 bytes) as inputs, so consensus economics are covered as well as disk.
  - **[test]** Script reproduces the review's recomputed table (rows 2 and 10 match proof-plus-retention; row 40 drifts — document, do not "fix" silently).
  - **[bg]** None; F-2 arithmetic is already in [review-final.md](review-final.md).

### P2-1a. Versioned suites and v3 transaction — 70

- **Feasibility:** high. The gating pattern exists (`check_inputs_types_supported` gates `MultisignatureInput` on version 2); the work is a well-understood serializer change plus client updates.
- **What to provide:**
  - **[info]** DEC-PQ-0007 accepted: `crypto_suite_id` in the v3 transaction prefix (not the block header); block header carries the aggregate proof field only when P2-3 lands; version 3 accepted only from the PQ fork height.
  - **[info]** Wire layout fixed (width, position) — open question in DEC-PQ-0007.
  - **[info]** Inventory of external parsers: desktop, pools, exchanges, explorers, RPC JSON consumers.
  - **[code]** PR 1: `TRANSACTION_VERSION_3`, `crypto_suite_id`, serializer change (the throw at `src/CryptoNoteCore/CryptoNoteSerialization.cpp:187`), updates in `WalletGreen`, `WalletLegacy`, `Transfers`, RPC JSON, block explorer. PR 2: variable-length witness (today witnesses are fixed 64-byte `crypto::Signature` vectors).
  - **[test]** Serialization round-trip test landing with the version change (method citation: arXiv 2606.07341 — verified 2026-12-10 that this paper studies LLM-assisted migration of crypto code fragments checked by functional round-trip tests; the roadmap's use is method-only). Below-height rejection test: v3 rejected before the PQ height.
  - **[bg]** None.

### P2-1b. AND-combined KEM notes and view tags — 40

- **Feasibility:** medium. ML-KEM integration is routine; the blockers are standardisation timing and the rule that the combiner must be pre-existing and reviewed.
- **What to provide:**
  - **[info]** DEC-PQ-0002 accepted, or a separate DEC accepting pre-standard HQC. Verified 2026-12-10: FIPS 207 has no public draft as of December 2026; NIST's stated expectation is final publication in 2027. liboqs ships HQC-128/192/256, enabled by default, excluded from `OQS_ALGS_ENABLED=STD` builds.
  - **[info]** Combiner specification reviewed with vectors. Verified 2026-12-10: NIST SP 800-227, *Recommendations for Key-Encapsulation Mechanisms*, final 2025-09-18, §4.6 gives a combiner construction — component shared secrets combined via an approved KDF with context (ciphertexts, encapsulation keys, a domain-separation value); X-Wing (ML-KEM + X25519) is its cited example. SP 800-227 does **not** prescribe an ML-KEM+HQC suite: the suite must define components, inputs and protocol details on top of that construction. X-Wing itself is a candidate reference with existing test vectors if the optional X25519 part is kept inside the combiner.
  - **[code]** Pinned library in CMake on Linux, macOS, MSYS2 and Visual Studio (liboqs for ML-KEM and HQC, or OpenSSL 3.5+ for ML-KEM; SHAKE256 from the same library — OpenSSL EVP exposes SHAKE256, verified 2026-12-10). No consensus use in the first PR.
  - **[test]** Known-answer test for **every KEM call path**, not only an encapsulate/decapsulate round trip (the citation's lesson: leftover KEM failures were API misuse — wrong method signatures, invalid public-key buffer passed to encapsulation). View-tag leakage analysis: two-byte view tags need a new output field and a scan-path cost measurement (today wallet scanning does one EC derivation per transaction).
  - **[bg]** liboqs KAT workflow exists (`kat_kem`, `tests/test_kat.py`) but the checked-in vector file paths for ML-KEM/ML-DSA/HQC were not confirmed by the 2026-12-10 check — **TODO:** verify against the pinned release. The citation's target is Kyber1024 alone; its results do not carry over to ML-KEM-768 inside a hybrid.
- **Flags:** HQC (not ML-KEM; standard not yet published), X25519 (hybrid only).

### P2-1c. STARK spend layer and nullifier set in consensus — 20

- **Feasibility:** low. The lowest-scored implementation job: no verifier library callable from C++11, no audited circuit, and consensus integration (reorgs, per-block cost) on top.
- **What to provide:**
  - **[info]** P1-1 at 88 first — stack, circuit shape, and measured costs.
  - **[info]** A verifier library DEC: named library, C ABI shape, licence compatible with DEC-PQ-0005, audit plan. Verified 2026-12-10: all candidate stacks are Rust with no verified C API, so the "narrow C ABI selected by `crypto_suite_id`" in the roadmap means writing and maintaining an FFI layer.
  - **[info]** Per-block verifier cost budget, measured on low-end hardware (FC2).
  - **[code]** Nullifier set beside `m_spent_keys` and note trees first, with test vectors and reorg tests; verifier behind the C ABI last; storage on MDBX after node slice 5.
  - **[test]** Reorg tests for the nullifier set; storage vectors; verifier acceptance tests per suite.
  - **[bg]** Recursive-proof costs (dependency for P2-3); audit landscape for hash-based STARK circuits.

### P2-1d. Keys from the same 25-word seed — 55

- **Feasibility:** medium. The concept is simple; the open item is whether the pinned libraries actually expose standard seed-based key generation.
- **What to provide:**
  - **[info]** DEC on old seed vs new seed. The roadmap's recommendation stands: fresh seed by default for PQ notes, because the spend public key is published in every address, so a discrete-log attacker recovers the seed and any PQ key derived from it. Same-seed derivation only for the migration action.
  - **[info]** Domain-separation specification with vectors: SHAKE256 with a fixed domain label feeding deterministic key generation.
  - **[code]** Verified deterministic key generation. Verified 2026-12-10, this is a real gap: liboqs exposes `OQS_KEM_keypair_derand` (deterministic key generation) for **ML-KEM only**, and one wrapper reports the seed as 64 bytes, which conflicts with the FIPS 203 32-byte key-generation seed — **TODO:** verify seed length and semantics against the pinned liboqs release header before relying on it. ML-DSA seeded key generation was **not** established in liboqs by the 2026-12-10 check. If no pinned library exposes FIPS 204 seed-based key generation, the DEC must say what the fallback is (derive key material directly, departing from standard keygen, or wait for library support).
  - **[test]** Known-answer vectors for derived keys; cross-implementation check (e.g., library-generated key from seed vs spec vectors) for ML-KEM and ML-DSA, and HQC if kept.
  - **[bg]** FIPS 203 §7.1 and FIPS 204 seed-based key generation; the existing derivation chain (`src/Mnemonics/Mnemonics.cpp`, `src/CryptoNoteCore/Account.cpp`: 25-word seed is the spend secret, no KDF; view secret = Keccak of spend secret).

### P2-1e. Wallet file format and migration state — 75

- **Feasibility:** high. Symmetric-only change, known libraries, and it improves integrity on today's chain before any PQ key exists.
- **What to provide:**
  - **[info]** DEC on library pin and Argon2id limits (`crypto_pwhash` OPSLIMIT/MEMLIMIT), container version number, and the upgrade and rollback path.
  - **[code]** Container v8: read old (`chacha8` keyed by `cn_slow_hash_v0(password)`), write new (libsodium `crypto_pwhash` Argon2id + `crypto_aead_xchacha20poly1305_ietf`). Cover all three paths: `src/Wallet` (WalletGreen), `src/WalletLegacy`, and `walletd` (`src/PaymentGate`), plus the migration state machine.
  - **[test]** Old wallet files still open after the change; encrypt/decrypt round trip (the citation's local-swap test); migration-state tests across an interrupted upgrade.
  - **[bg]** Verified 2026-12-10: OpenSSL EVP does not provide XChaCha20-Poly1305, so libsodium (ISC) is the correct source for both Argon2id and XChaCha20-Poly1305; both are MIT-compatible under DEC-PQ-0005. AEAD is symmetric; it does not make the wallet quantum-safe by itself — keep that claim out of release notes.

### P2-1f. Circuit breaker — 45

- **Feasibility:** high if release-only; medium if a no-release breaker is wanted.
- **What to provide:**
  - **[info]** DEC choosing the mechanism: (a) release-only — "reject new transactions of suite N after height H" shipped as a release; or (b) a signed message with an ML-DSA-65 threshold of maintainer keys, expiry, delivered like checkpoints, with node behaviour on unsigned or conflicting messages specified.
  - **[info]** If (b): named key holders, threshold, scope (suite), expiry.
  - **[code]** Minimal: the release path. For (b): message format, verification, and delivery alongside checkpoints.
  - **[test]** Rejection tests at and after height H; conflicting-message tests if (b).
  - **[bg]** FC12 ("pause, roll back, pull the sunset forward") and its interaction with P5-1's pull-forward procedure. The breaker must not be able to move funds — scope is rejection of new transactions only.

### P2-1g. Signed checkpoints and authenticated peers — 50

- **Feasibility:** medium. The checkpoint-signature slice is small; the P2P handshake is policy-blocked by DEC-0004.
- **What to provide:**
  - **[info]** A peer threat model: data poisoning against privacy, not just against integrity.
  - **[info]** DEC on the DNSSEC algorithm: move the `conceal.id` zone from DS algorithm 13 (ECDSA P-256) to algorithm 14 (P-384) as a stopgap — this needs a new constant in a release per DEC-0012, so it is release-coupled.
  - **[info]** Checkpoint file design: ML-DSA-signed file beside DNSSEC; format, signing key, rotation.
  - **[info]** Maintainer approval for any P2P handshake change (hybrid X25519 + ML-KEM-768 through a library) against DEC-0004, which keeps P2P on plaintext TCP/Levin with no TLS dependency. KX-1 covers RPC first; the P2P handshake is a separate, later decision.
  - **[code]** Checkpoint signing and verification (the local sign-and-verify slice; method citation arXiv 2606.07341 applies to this slice only — TLS, KX-1 and the handshake are outside it).
  - **[test]** Sign-and-verify test on a clean machine; conflicting-checkpoint behaviour.
  - **[bg]** Note `proof_of_trust` uses an Ed25519 key under `ALLOW_DEBUG_COMMANDS` only — it is not a production authentication path and should not be cited as one.
- **Flags:** ECDSA P-256 (DS 13), Ed25519 (`proof_of_trust`), X25519 (hybrid only).

### P2-1h. New deposit type — 25

- **Feasibility:** medium technically, but ordering-blocked. Node slices 3, 3.5, 3.6 and 4 still change deposit rules at an unscheduled height.
- **What to provide:**
  - **[info]** DEC on the deposit model: transparent or not, signature family (ML-DSA-65 from the pinned library; a second family only if FC14 is held for deposits). pq-conceal's ML-DSA-65 deposits are the reference.
  - **[info]** Node slices 3 to 4 finished first — this is a schedule dependency, not a technical one.
  - **[code]** PQ deposit output under v3 (needs P2-1a), signed with ML-DSA-65.
  - **[test]** Deposit validation tests; interaction with interest v4 tested.
  - **[bg]** Current deposits are `MultisignatureOutput`/`MultisignatureInput` with Ed25519-style signatures (flagged, legacy).
- **Flag:** Ed25519 (legacy deposits).

### P2-2. Testnet — 50

- **Feasibility:** high once its dependencies land. The testnet scaffolding already exists (`--testnet`, `TESTNET_UPGRADE_HEIGHT_*`, testnet DNS checkpoints).
- **What to provide:**
  - **[info]** P2-1a to P2-1c at 88.
  - **[info]** Seed nodes: who runs them, where.
  - **[info]** Faucet: funding and rate limits.
  - **[code]** Scripted end-to-end tests including reorgs and the circuit breaker; a mixed-version run plan like the lite-block runs in DEC-0008 and DEC-0010.
  - **[test]** The e2e scripts are the test.
  - **[bg]** None.

### P2-3. Aggregation and pruning — 20

- **Feasibility:** low now; the longest-horizon job. Three hard dependencies: recursive proving, a block field, and a pruning store.
- **What to provide:**
  - **[info]** Recursion support and cost measured in P1-1. Verified 2026-12-10: recursion exists as a separate Plonky3 project (`plonky3-recursion`) that is actively developing and unaudited; Winterfell and Stwo recursion support was not verified. Do not assume built-in recursion.
  - **[info]** Block format DEC (the aggregate proof field, defined together with DEC-PQ-0007). `Block` has no field for it today (`include/CryptoNote.h`).
  - **[info]** Miner and pool workflow for producing aggregate proofs; trust model for pruned nodes.
  - **[code]** Block field with the DEC; pruning store only after node slice 5 (MDBX) — today storage is `blocks.dat` SwappedVector.
  - **[test]** Aggregation-ratio measurements against the §7.3 table (the final review's recomputed ratios: 3.43×, 9.39×, 13.84× on the paper's own cells); pruned-node sync tests.
  - **[bg]** Recursive STARK cost models; the review's finding that aggregation does not shrink the pruned cell (78 GB at 10 tx/block vs the 50 GB target).

### P3-1. External audit(s) — 55

- **Feasibility:** process-bound. The plan (audit in slices) is sound; the blockers are money and scope.
- **What to provide:**
  - **[info]** Budget.
  - **[info]** Auditor shortlist with circuit experience. Note: no audited PQ privacy scheme exists (final review §5, re-confirmed 2026-12-10), so the first circuit audit is novel work; auditors will price it as such.
  - **[info]** Frozen scope per slice: KEM combiner, wallet format, consensus verifier, circuit.
  - **[code]** Under-constraint tooling in CI (the survey counted 99 of 141 findings in circuits under-constrained — ink's pass, accepted by the final review; re-fetch before quoting).
  - **[test]** None of its own; audits produce findings.
  - **[bg]** Audit market for hash-based STARK circuits; typical turnaround.

### P3-2. Bug bounty — 75

- **Feasibility:** high. `SECURITY.md` exists; the rest is funding and legal text.
- **What to provide:**
  - **[info]** Funding.
  - **[info]** Safe-harbour text.
  - **[info]** Payout currency and terms; value caps; testnet-first scoping (§10.1).
  - **[code]** Scope and severity table in `SECURITY.md`.
  - **[test]** None.
  - **[bg]** None.

### P4-1. Fork activation, turnstile and supply invariant — 40

- **Feasibility:** medium. The code is small (a ring floor is a few lines in `Blockchain.cpp`); the governance surface is large.
- **What to provide:**
  - **[info]** DEC-PQ-0006 accepted: consensus minimum ring size for legacy `KeyInput` spends from the PQ fork height. Today the ring-size check exists only between `UPGRADE_HEIGHT_V4` and `UPGRADE_HEIGHT_V5`, and `MINIMUM_MIXIN = 5` is a wallet default only — a migration spend with a ring of 1 is valid and links the legacy output to the new note (final review F-8 correction).
  - **[info]** DEC-PQ-0007 accepted (v3 format).
  - **[info]** Supply-counter design: public per-denomination supply counters such that legacy total + pool total = supply (§8.2).
  - **[info]** Decision on forcing rewards and change into new notes (§12.9).
  - **[info]** Ordering against node slices 3 to 4: the PQ fork height must stay separate from them.
  - **[code]** Ring-floor consensus rule at the PQ height; public per-denomination supply counters.
  - **[test]** Ring-floor tests (ring of 1 rejected after height, accepted before); supply-invariant tests.
  - **[bg]** P0-4 data on thin denominations decides whether the floor is feasible everywhere (DEC-PQ-0006 consequence).

### P4-2. Fee discount on new notes — 70

- **Feasibility:** high. Fee logic is local (`Currency::minimumFeeV2`, `getTransactionFee`, pool admission).
- **What to provide:**
  - **[info]** DEC on discount size, which transactions qualify (turnstile transactions meeting the ring floor and a minimum input count), and the per-block spam bound.
  - **[code]** Discount in `Currency` and pool admission; keep the DEC-0006 pool caps.
  - **[test]** Spam-bound tests: discount cannot be farmed below the bound.
  - **[bg]** None.

### P4-3. Wallet migration tooling — 50

- **Feasibility:** medium. In-tree part is straightforward; the external wallet ecosystem is the risk.
- **What to provide:**
  - **[info]** List of wallets that must ship migration (desktop, mobile, hardware — outside this repository).
  - **[info]** Hardware-wallet plan (FC3): which vendors, what they need, by when.
  - **[info]** Batching policy: scheduled batches with random delay, separate balances, sweep to a fresh seed (§8.3).
  - **[info]** UX specification for FS22.
  - **[code]** Migration implemented once in `WalletGreen`, exposed through `walletd` RPC so external wallets reuse it rather than reimplementing.
  - **[test]** Batching and delay tests; separate-balance tests; sweep-to-fresh-seed tests.
  - **[bg]** Both wallet engines and `walletd` are in tree; the constraint is that in-tree code cannot force external wallets to upgrade.

### P5-1. Sunset of unmigrated legacy outputs — 30

- **Feasibility:** the code is trivial (reject `KeyInput` after a height); the policy is the hard part, and two review findings sit directly on this job.
- **What to provide:**
  - **[info]** DEC-PQ-0004 accepted: sunset as a block height recorded in config, not a year (verified 2026-12-10 context: "about 1.07 million blocks from 2026-12-05" is 2030-12-30, not a point inside 2031 — F-5); who may pull it forward, on which milestone, with what notice in blocks.
  - **[info]** The F-1 contingency written before Phase 1 ends: a discrete-log attacker can spend unmigrated outputs after a credible break, with or without a published address, and pulling the sunset forward does not claw back outputs already spent. What owners can do in the window; expected unmigrated share; what the stranded-funds rule does with coins spent first.
  - **[info]** P1-3 results: the seed-proof route is the post-sunset spend path for late owners, and its cost is unmeasured.
  - **[info]** Stranded-funds policy (FS23).
  - **[code]** Reject `KeyInput` after the height — small, behind the pinned height.
  - **[test]** Height-boundary tests (spend accepted at H-1, rejected at H).
  - **[bg]** F-1 and F-5 in [review-final.md](review-final.md); DEC-PQ-0004's TODOs (height value, pull-forward procedure) are maintainer inputs.

---

## Verification log

External facts checked on 2026-12-10 with web research (Perplexity). These support the asks above; they do not change any roadmap score. Items marked TODO stay open per the roadmap rule on unmeasured claims.

1. **FIPS 207 / HQC.** No public draft as of December 2026; NIST's stated plan is final publication in 2027; HQC selected 2025-03-11. liboqs ships HQC-128/192/256, enabled by default, excluded from `OQS_ALGS_ENABLED=STD` builds. Sources: research.cafesecurity.com/pqc/status; stockter.info/en/forecast-cryptography.html; android.googlesource.com liboqs snapshot. Used by: P2-1b, DEC-PQ-0002, cross-cutting ask 7.
2. **NIST SP 800-227.** *Recommendations for Key-Encapsulation Mechanisms*, final 2025-09-18. §4.6 covers composite KEMs: component shared secrets combined with an approved KDF and context (ciphertexts, encapsulation keys, domain separation). X-Wing (ML-KEM + X25519) is a cited example. It does not mandate an ML-KEM+HQC suite. Sources: tsapps.nist.gov pub_id=960583; nvlpubs.nist.gov SP 800-227. Used by: P0-2, P2-1b.
3. **STARK stacks.** Winterfell: MIT, unaudited research software. Plonky3: dual Apache-2.0/MIT, public Least Authority audit report (Nov 2024), Keccak AIR present, separate unaudited `plonky3-recursion` project. Stwo: Apache-2.0, audit status not established, Keccak-256 as Fiat–Shamir channel. All Rust, no verified C API; no comparable published membership-circuit benchmarks. Sources: github.com/Plonky3/Plonky3; leastauthority.com Plonky3 audit report; github.com/starkware-libs/stwo. Used by: P1-1, P2-1c, P2-3.
4. **In-circuit Keccak and Ed25519.** Keccak-f permutation benchmarks exist (Plonky3 ~265 ms proof for 1,365 permutations, ~1,861 KiB, one AWS configuration; Binius64 reports ~112–142 ms multithreaded on listed machines — configuration-specific, not comparable). No audited Ed25519-in-hash-based-STARK gadget established; a 2026 paper (ISC 2026, paper_8188) reports full Ed25519 verification under native SHA-3 (feasibility, not audited library); SP1's Ed25519 syscall is a zkVM feature. Sources: binius.xyz/benchmarks; isc2026.github.io/papers/paper_8188.pdf. Used by: P1-1, P1-3.
5. **liboqs seeded key generation.** `OQS_KEM_keypair_derand` exists for ML-KEM only; one wrapper reports a 64-byte seed, conflicting with the FIPS 203 32-byte key-generation seed — TODO: verify against the pinned release. ML-DSA seeded key generation not established. KAT workflow (`kat_kem`, `tests/test_kat.py`) exists; checked-in vector paths not confirmed — TODO. Sources: liboqs release notes via packagehub.suse.com; packagist.org/php-liboqs. Used by: P2-1d.
6. **OpenSSL 3.5.** ML-KEM via `EVP_KEM`; ML-DSA and SLH-DSA via `EVP_SIGNATURE`; TLS groups X25519MLKEM768 (first in default list), SecP256r1MLKEM768, SecP384r1MLKEM1024; SHAKE256 via EVP digest; ChaCha20-Poly1305 present, XChaCha20-Poly1305 absent. LTS status not confirmed by this check — TODO: confirm at pin time. Sources: docs.openssl.org/3.5 man pages. Used by: KX-1, AU-1, P0-1, P0-2, P2-1b, P2-1e.
7. **arXiv 2606.07341.** "Empirical Evaluation of Large Language Models for Migration of Code Fragments to Post-Quantum Cryptography" (Pallarés de Bonrostro, González-Tablas, González Vasco, 2026-06-05): 800 paired Python snippets, six crypto families plus combined cases, functional checks (round trips, signature verification, KEM encapsulation/decapsulation); 92.5% dynamic functional correctness for the best fine-tuned model. The 2026-12-10 web pass did not independently confirm the roadmap's "leftover failures clustered in key exchange and combined cases" claim from excerpts; the repository's own paper read (progress.md, 2026-12-10, "KEM failure cases in the error analysis") is the basis for that claim. Used by: P2-1a, P2-1b, P2-1e, P2-1g (method only).

## Documentation impact

- Docs updated: `docs/pq/confidence.md` (this file, new).
- Docs reviewed, cross-referenced, unchanged in substance: `docs/pq/roadmap.md` (Sources and last-updated line extended to cite this file), `docs/pq/DECISIONS.md`, `docs/pq/review-final.md`, `docs/pq/progress.md` (new dated entry appended).
- No confidence score changed. No code, config or consensus change.