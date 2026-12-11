# PQ formulas per job

Last updated: 2026-12-10, because this file was added: per-job formulas, equations and cryptographic statements for the 27 jobs of the PQ track (KX-1, AU-1, P0-1 … P5-1, in [roadmap.md](roadmap.md) order), a cross-cutting C++11-vs-Rust section, and a sources section recording every file read and every external fact verified by Perplexity this day. No confidence score changed. No decision was made: DEC-PQ-0001 to DEC-PQ-0007 stay Proposed. No code changed.

## How to read this file

- **Scope.** Formulas and crypto statements only. Where a job has no formula (governance, process), the section says so. This file does not restate job scores or proposals; it collects the math each job turns on, with anchors.
- **Labels.**
  - `[repo]` — fact read from this repository's code or docs, with a file:line anchor.
  - `[verified 2026-12-10]` — external fact checked with Perplexity web research on 2026-12-10 (log in [Sources](#sources)). Where an earlier check the same day is recorded in [confidence.md](confidence.md)'s verification log, that is cross-referenced.
  - `[TODO]` — unknown or unverified. Per the roadmap rule, no benchmark value, library version, or decision is invented here; unknowns stay marked.
- **Scores.** Not reproduced. Confidence is a judgement, 88 is the start bar, and only P0-4 is at or above it (92) `[repo: roadmap.md:82]`.
- **Decisions.** DEC-PQ-0001 … DEC-PQ-0007 are all Proposed `[repo: DECISIONS.md]`. This file records facts and formulas; it changes no status.
- **Notation.** `·` is elliptic-curve scalar multiplication; `‖` is concatenation; `H(·)` a hash; `sc_reduce32(x)` reduces a 32-byte value mod the ed25519 group order; sizes in decimal bytes/KB/GB unless stated. Formulas are plain-text/LaTeX-ish so they survive any renderer.

## Shared primitives

These appear in several job sections; each job section cites them by number.

1. **Mnemonic to spend secret.** A 25-word mnemonic encodes the 32-byte spend secret `b` directly; no KDF. `[repo: src/Mnemonics/Mnemonics.cpp:33-37]`
2. **Spend public key.** `B = b·G`, with `b = sc_reduce32(seed)` first (`generate_keys_from_seed`). `[repo: src/crypto/crypto.cpp:74-80]`
3. **View secret.** `a_seed = Keccak-256(b)`; `a = sc_reduce32(a_seed)`; view public key `A = a·G` (`generateViewFromSpend`). `[repo: src/CryptoNoteCore/Account.cpp:22-26]` Roadmap P1-3 writes this as `a = reduce(keccak(b))` `[repo: roadmap.md:167]`.
4. **One-time (derived) public key.** `P = B + Hs·G`, where `Hs = sc_reduce32(cn_fast_hash(derivation ‖ index [‖ suffix]))` (`derive_public_key` via `derivation_to_scalar`/`hash_to_scalar`). `[repo: src/crypto/crypto.cpp:151-191, 60-64]`
5. **Hash to curve.** `Hp(P)`: `h = cn_fast_hash(P)`; decode `h` as a curve point (`ge_fromfe_frombytes_vartime`); multiply by the cofactor (`ge_mul8`). `[repo: src/crypto/crypto.cpp:448-456]`
6. **Key image.** `I = x·Hp(P)`, where `x` is the one-time spend secret passed by the caller (`generate_key_image`). For a seed-derived output the roadmap expands `x = Hs + b`, giving `I = (Hs + b)·Hp(P)`. The code form and the roadmap form agree; the roadmap statement is the expansion. `[repo: src/crypto/crypto.cpp:481-488; roadmap.md:167]`
7. **`cn_fast_hash`.** Keccak-256 with the original (pre-SHA3) padding. It is not SHA3 and not SHAKE. `[repo doc: roadmap.md:93, 197]`
8. **Wallet container key.** `key = cn_slow_hash_v0(password)`; container cipher `chacha8`; current `SERIALIZATION_VERSION = 5`. No AEAD, no tunable KDF. `[repo: src/crypto/chacha8.h:45-52; src/Wallet/WalletSerializationV1.cpp:267, 334, 632; roadmap.md:94]`
9. **Message extra.** Tag `TX_EXTRA_MESSAGE_TAG = 0x04`; payload uses an EC derivation to the recipient spend key, `chacha8`, and 4 zero bytes as checksum. No AEAD. `[repo: src/CryptoNoteCore/TransactionExtra.h:25; src/CryptoNoteCore/TransactionExtra.cpp:398, 426; roadmap.md:93]`
10. **Consensus constants.** Full-reward zone 100,000 B (`CRYPTONOTE_BLOCK_GRANTED_FULL_REWARD_ZONE`); coinbase blob reservation 600 B; `CRYPTONOTE_MAX_TX_SIZE_LIMIT = 99,400` B; `DIFFICULTY_TARGET = 120` s; 720 blocks/day; `MINIMUM_MIXIN = 5` (wallet default only); `UPGRADE_HEIGHT_V4 = 45,000`; `UPGRADE_HEIGHT_V5 = 98,160`; transaction versions 1 and 2 only. `[repo: src/CryptoNoteConfig.h:38, 39, 95, 50, 51, 65, 111, 112, 164-165]`
11. **Ring floor.** Consensus rejects a ring smaller than 3 only between `UPGRADE_HEIGHT_V4` and `UPGRADE_HEIGHT_V5`; after V5 there is no consensus ring floor. `MINIMUM_MIXIN = 5` is a wallet default only. `[repo: src/CryptoNoteCore/Blockchain.cpp:2403; roadmap.md:91]`
12. **Chain stores.** `m_outputs` is keyed by amount; `m_spent_keys` is the key-image container. `[repo: src/CryptoNoteCore/Blockchain.h:284, 281]`
13. **Address.** Base58 with prefix `0x7ad4` over two EC public keys (32 B spend + 32 B view) plus checksum. `[repo: src/CryptoNoteConfig.h:22; roadmap.md:175]`
## KX-1. TLS 1.3 and SSH hybrid key exchange (not scored)

No code in this repository; infrastructure configuration only `[repo: roadmap.md:106-111]`.

**Formulas.**

- TLS 1.3 group `X25519MLKEM768`: the handshake shared secret is a hybrid of the X25519 ECDH secret and the ML-KEM-768 shared secret; the TLS 1.3 key schedule consumes both. Exact binding/construction detail per the negotiated spec: `[TODO]` (not re-checked this session; OpenSSL 3.5 implements the group).
- SSH `mlkem768x25519-sha256`: ML-KEM-768 combined with `curve25519-sha256`; both shared secrets contribute to the derived keys `[verified 2026-12-10]`.
- ML-KEM-768 sizes: encapsulation key 1,184 B, ciphertext 1,088 B, shared secret 32 B (FIPS 203, Table 3) `[verified 2026-12-10; also confidence.md log item 6]`.

**Facts.**

- OpenSSL 3.5.0 (2025-04-08) adds ML-KEM (FIPS 203), ML-DSA (FIPS 204), SLH-DSA (FIPS 205) and the TLS hybrid groups `X25519MLKEM768`, `SecP256r1MLKEM768`, `SecP384r1MLKEM1024`; the default TLS 1.3 group list prefers `X25519MLKEM768` and sends key shares for it and X25519 `[verified 2026-12-10; roadmap.md:31]`.
- OpenSSL 3.5 **is** an LTS release: 3.5.0 released 2025-04-08, supported until 2030-04-08 `[verified 2026-12-10]`. This resolves the TODO at confidence.md:378 ("LTS status not confirmed"); confidence.md is not modified here, per task scope.
- OpenSSH 9.9 adds `mlkem768x25519-sha256`; OpenSSH 10.0 (April 2025) makes it the default key exchange; host and user keys stay classical `[verified 2026-12-10, source openssh.org/pq.html; one secondary source said 9.9 was added in 9.8 — openssh.org is used]`.
- Ubuntu 24.04 assessment VM: OpenSSL 3.0.13 (`openssl list -kem-algorithms` shows RSA only; SHAKE256 works) and OpenSSH 9.6p1 (default post-quantum KEX `sntrup761x25519-sha512`) — neither provides ML-KEM/ML-DSA or the mlkem768 hybrid `[verified 2026-12-10; roadmap.md:32]`.

**TODO.** Exact hybrid KDF binding per spec; proxy/SSH settings documentation (roadmap points at `../packaging.md` or a new operator note, roadmap.md:109).

## AU-1. ML-DSA release signing and host keys (not scored)

No code in this repository; releases ship `SHA256SUMS` only, and macOS uses ad-hoc `codesign --sign -` `[repo: roadmap.md:98, 113-118]`.

**Formulas.**

- Release signature: `sig = ML-DSA-65.Sign(sk, SHA256SUMS)`, published detached beside the sums. `|sig| = 3,309` B; ML-DSA-65 public key 1,952 B (FIPS 204) `[verified 2026-12-10]`.
- Stopgap for verifiers without ML-DSA: a detached P-384 or RSA-3072 signature `[repo: roadmap.md:116]`. Signature sizes for those stopgaps: `[TODO]` (not verified this session).
- SSH host/user keys: OpenSSH has no ML-DSA keys `[repo doc: roadmap.md:116]`; stopgap `ecdsa-sha2-nistp384` or RSA-3072.

**TODO.** Key ceremony and key handling ("signing key stays off CI runners until a key-handling decision exists", roadmap.md:116).

## P0-1. Bridge signer — 30

No bridge, wCCX or signing code in this repository; "guardian" in the plan means a different program than conceal-guardian `[repo: roadmap.md:120-126]`.

**Formula.** Composite guardian signature, verifier requires both families:

```
valid(sig) = Ed25519_Verify(pk_e, msg, sig_e)  AND  MLDSA65_Verify(pk_m, msg, sig_m)
```

- Sizes: Ed25519 signature 64 B `[verified 2026-12-10]`; ML-DSA-65 signature 3,309 B `[verified 2026-12-10]`; optional SLH-DSA-SHA2-128s: signature 7,856 B, public key 32 B (FIPS 205) `[verified 2026-12-10]`. SLH-DSA is added only if the FC14 reasoning is extended to signatures for the bridge `[repo: roadmap.md:124]`.
- Method citation (arXiv 2606.07341): FIPS 204 known-answer vectors land with the signer PR, per the roadmap's functional-check method `[repo: roadmap.md:124]`.

**TODO.** Access to the bridge repository and its signing flow; where verification runs (off-chain quorum or contract); a DEC on the signature families; key ceremony and rotation; OpenSSL 3.5+ confirmed on signer hosts.

## P0-2. PQ message envelope — 30

**Current message (no PQ):** EC derivation to the recipient spend key + `chacha8` + 4 zero bytes as checksum; no AEAD `[repo: shared primitive 9]`.

**Proposed envelope formulas.**

- Encapsulation: `(ct, ss) = MLKEM768.Encaps(pk_recipient)` with `|ct| = 1,088` B, `|ss| = 32` B `[verified 2026-12-10]`.
- Key schedule: `K = SHAKE256_combiner(ss, context)` — the combiner must be a published, reviewed construction following NIST SP 800-227, not designed here `[repo: roadmap.md:198, 132]`.
- AEAD: `XChaCha20-Poly1305` (24-byte nonce, 16-byte tag) from libsodium, or `ChaCha20-Poly1305` (12-byte nonce) from OpenSSL. OpenSSL 3.5 has ChaCha20-Poly1305 (12-byte nonce only; `EVP_CTRL_AEAD_SET_IVLEN` is redundant) but **not** XChaCha20-Poly1305 `[verified 2026-12-10]` → libsodium is the route for the extended nonce `[repo doc: roadmap.md:132, 37]`.
- A new versioned extra tag carries the envelope; `0x04` stays readable `[repo: roadmap.md:132]`.

**TODO.** DEC-PQ-0002 and DEC-PQ-0003 acceptance (how the sender gets the recipient's KEM key); library builds on every CI platform including Visual Studio; known-answer vectors. On-chain use waits for PQ addresses (P1-4).

## P0-3. Matrix confirmation — 65

No formula. Governance/documentation work: confirm the matrix and the §12 open decisions after fixing review findings F-1 to F-5 `[repo: roadmap.md:136-141; review-final.md]`. Scores are single-rater `[repo: roadmap.md:139]`. The formula-relevant defects that change scores are recorded in the job sections below (no consensus ring floor — P4-1; seed proof larger than §10.2 says — P1-3; per-transaction proofs exceed today's size limits — P1-5).

## P0-4. Per-denomination output counts — 92

**Formulas.** With `m_outputs` keyed by amount `[repo: shared primitive 12]` and `KeyInput.amount` public:

```
spent(a)     = |{ key images with amount a }|
outputs(a)   = |{ outputs keyed by amount a }|
unspent(a)   = outputs(a) − spent(a)        (exact, without revealing which output)
supply check = legacy_total + pool_total = supply
```

`[repo: roadmap.md:146; Blockchain.h:284, 281]`

**Anchors.** Extend the existing read-only walker `conceal-chain-audit` (`tests/ChainAudit/`) with a per-amount report over each `Currency::PRETTY_AMOUNTS` entry, non-pretty amounts separately, and multisig outputs with spend state; record node height and date `[repo: roadmap.md:147]`.

## P1-1. STARK spend benchmark — 40

No STARK, FRI, Merkle tree or algebraic hash code in the tree; the benchmark lives outside `conceal-daemon` `[repo: roadmap.md:150-155]`.

**Statement shape (fixed-shape membership-plus-nullifier circuit).** Membership over a per-denomination note tree plus a nullifier; public sum check. First-suite proposal: public denominated amounts, one tree per denomination (or group), public sum check `[repo: 02_CCX-PQ-002 plan doc:204, 245]`.

**Stack facts (all `[verified 2026-12-10]`, cross-referenced to confidence.md log item 3):**

| Stack | Licence | Audit | Notes |
| --- | --- | --- | --- |
| Winterfell | MIT | unaudited research software | — |
| Plonky3 | dual Apache-2.0/MIT | Least Authority audit; final report updated 2024-11-07 | Keccak AIR reviewed, no issues found, but no native KAT test; separate `plonky3-recursion` project (Apache-2.0/MIT) whose README says it "hasn't been audited yet" |
| Stwo | Apache-2.0 | audit status not established | Keccak-256 as the Fiat–Shamir channel |

All three are Rust with **no verified C API**, so an FFI boundary must be written either way; no comparable published membership-circuit benchmarks exist `[confidence.md:55, 139, 375]`.

**In-circuit hash cost figures (cite as reported, configuration-specific, not measured here):** Plonky3 ~265 ms proof for 1,365 Keccak-f permutations, ~1,861 KiB proof, one AWS configuration; Binius64 reports ~112–142 ms multithreaded on listed machines `[verified 2026-12-10; confidence.md log item 4]`.

**TODO.** Stack DEC (named library, licence, audit report); in-circuit hash and its status; named reference hardware (desktop and mobile); measured proof size, prover time, verifier time, memory on low-end nodes (FC2); recursion included so P2-3 is not a surprise; fallback if the Phase 1 research gate slips. No audited PQ privacy scheme exists `[repo: roadmap.md:153]`.

## P1-2. Both amount modes — 35

**Formulas.**

- Public mode: per-denomination sum check `Σ_in amount(a) = Σ_out amount(a) + fee`, amounts public, matching today's public amounts (FS30) `[repo: roadmap.md:157-162; plan doc:245]`.
- Hidden mode: commitment-based amounts; proof sizes unmeasured; only pursued if P0-4 shows thin denominations, or as a later suite `[repo: roadmap.md:161]`. DEC-PQ-0001 (amount mode for the first suite) is Proposed.

**TODO.** P1-1 at 88; P0-4 data; a fixed statement per mode; same hardware and metrics.

## P1-3. Seed-proof cost — 30

The full statement the seed proof must cover (plan §10.2 says "including one Ed25519 scalar multiplication"; the real statement is larger) `[repo: roadmap.md:164-170]`:

```
Public inputs:  P, index, derivation parameters (legacy key image: in or out — TODO)
Witness:        b (spend secret)
Constraints:
  1. a      = sc_reduce32(Keccak-256(b))            [repo: Account.cpp:22-26]
  2. D      = 8·a·R            (variable-base)      [repo doc: roadmap.md:167]
  3. Hs     = sc_reduce32(cn_fast_hash(D ‖ index))
  4. P      = B + Hs·G         (check)              [repo: crypto.cpp:151-169]
  5. I      = (Hs + b)·Hp(P)   = x·Hp(P) with x = Hs + b
                                                     [repo: crypto.cpp:481-488; roadmap.md:167]
```

Cost characterisation: at least two variable-base and one fixed-base multiplication, a hash-to-curve map, and several Keccak calls `[repo: roadmap.md:167]`. The roadmap's key-image expression and the code's `generate_key_image` agree once `x = Hs + b` is expanded (shared primitive 6).

**F-1 interaction.** A discrete-log attacker can spend unmigrated outputs without any seed proof; pulling the sunset forward does not recover them `[repo: review-final.md F-1, 78-80]`.

**In-circuit Ed25519 status.** No audited Ed25519-in-hash-based-STARK gadget is established. A 2026 paper (ISC 2026, paper_8188) demonstrates STARK verification of full signature verification for RSA-2048, ECDSA-P256, Ed25519 and ML-DSA — feasibility, unaudited `[verified 2026-12-10; confidence.md log item 4]`. SP1 exposes Ed25519 as a zkVM precompile (patched crates include ed25519-consensus 2.1.0 and curve25519-dalek, called via `ecall`) — a zkVM feature, not a standalone audited gadget `[verified 2026-12-10]`.

**TODO.** A reviewed written statement under `docs/pq/`; decision on whether the legacy key image is in it; in-circuit Keccak and Ed25519 cost on the chosen stack; prover time on target devices; the F-1 contingency written.

## P1-4. Address design — 50

**Current address.** `Base58(0x7ad4 ‖ spendPublicKey(32 B) ‖ viewPublicKey(32 B) ‖ checksum)` `[repo: shared primitive 13]`.

**Two-family full-key address size.**

```
raw   = 1,184 (ML-KEM-768 enc key) + 2,249 (HQC-128 pk) = 3,433 B   [verified 2026-12-10]
base58 encoded ≈ n · ln(256)/ln(58) ≈ 1.365 · n  →  ~4.7 KB for 3,433 B   [arithmetic]
```

A two-family address exceeds 3.4 KB before Base58 expansion — check QR and form limits before fixing the format `[repo: confidence.md:176]`. A hash-only address needs a place to fetch full KEM keys; the plan does not say where `[repo: roadmap.md:175]`. Proposal: full-key address for the first suite (no registry), new prefix, same checksum rule; hash or payment-code forms later `[repo: roadmap.md:176]`. DEC-PQ-0003 is Proposed.

**TODO.** DEC-PQ-0003 accepted; metadata review; size per form; inventory of wallets, exchanges and pools that parse addresses.

## P1-5. Size model validation — 60

**Model formulas** (reproduce the final review's recomputed table; assumptions as stated there: 365.25-day years, 720 blocks/day, 5 years = 1,314,900 blocks, decimal KB/GB) `[repo: review-final.md:84]`:

```
blocks(T)      = 720 · 365.25 · T
tx(T, t)       = t · blocks(T)                       (t = tx per block)

archival(t)    = tx · (92 KB proof + 5.9 KB retained) / 10^9
aggregated(t)  = [ blocks · 45 KB + tx · 5.9 KB ] / 10^9
pruned(t)      = tx · 5.9 KB / 10^9
```

| t | Archival (recomputed) | Paper | Aggregated (recomputed) | Paper | Pruned (recomputed) | Paper |
| --- | --- | --- | --- | --- | --- | --- |
| 2 | 257 GB | 257 | 75 GB | 75 | 15.5 GB | 16 |
| 10 | 1,287 GB | 1,287 | 137 GB | 137 | 77.6 GB | 78 |
| 40 | 5,149 GB | 5,148 | 369 GB | 372 | 310 GB | 313 |

- Rows 2 and 10 reproduce within ordinary rounding. **Row 40 drifts: archival 1 GB low, aggregated ~2.5 GB high, pruned ~3 GB high. Documented here, not fixed** `[repo: review-final.md:92; confidence.md:188 ("document, do not 'fix' silently")]`.
- Aggregation ratios on the paper's own cells: `257/75 = 3.43×`, `1,287/137 = 9.39×`, `5,148/372 = 13.84×` `[repo: confidence.md:296]`.
- Proof-size inputs are self-reported: 92 KB / 28 KB (TL estimate) / 45 KB aggregated `[repo: roadmap.md:184; plan doc:218; review-final.md §13]`.

**Consensus fit.**

```
92 KB + 5.9 KB = 97.9 KB ≤ CRYPTONOTE_MAX_TX_SIZE_LIMIT (99,400 B)   for one input
two such transactions ≈ 195.8 KB > full-reward zone (100,000 B)
```

`[repo: CryptoNoteConfig.h:38, 95; roadmap.md:182]`

**AND-combined KEM budget (the 5.9 KB retained figure).**

```
repo/review figures:   1,088 (ML-KEM-768 ct) + 4,433 (HQC-128 ct) = 5,521 B → ~0.4 KB left
verified spec figures: 1,088 + 4,497 (HQC-128 ct) = 5,585 B          → ~0.3 KB left
HQC-192: 1,088 + 8,978 (repo) = 10,066 B, or 1,088 + 9,042 (verified) = 10,130 B > 5.9 KB → does not fit
```

Conclusion is unchanged either way: HQC-128 fits the ~5.9 KB figure, HQC-192 does not `[repo: DECISIONS.md:83; confidence.md:185; review-final.md:61, 106]`.

**HQC ciphertext discrepancy (documented, not resolved).** The repo cites HQC-128 ct 4,433 B and HQC-192 ct 8,978 B (DECISIONS.md:83, confidence.md:185, review-final.md:61, 106), sourced to IETF `draft-prabel-pquip-pqc-guidance-00` Tables 5 and 9 (review-final.md:36). The HQC specification revision of 2025-02-19 (pqc-hqc.org), Table 7, gives hqc-128: pk 2,249 / sk 56 / ct 4,497 / ss 64, and hqc-192: pk 4,522 / ct 9,042 `[verified 2026-12-10]`. **TODO:** mark which spec revision the review used; the fit/no-fit conclusion does not change.

**TODO.** Measured inputs from P1-1/P1-2; the named HQC parameter set; a `tools/` script publishing the formula with the tx cap and reward zone as inputs; each target tied to a column and transaction rate; maintainer DEC.

## P2-1a. Versioned suites and v3 transaction — 70

**Gating rule.**

```
accept(tx with version 3 ∧ crypto_suite_id ∈ S)  only at height ≥ H_pq
```

- Today only versions 1 and 2 exist, and the serializer throws `"Wrong transaction version"` above version 2 `[repo: CryptoNoteConfig.h:164-165; src/CryptoNoteCore/CryptoNoteSerialization.cpp:187]`. (Note: roadmap.md:88 cites these constants at `CryptoNoteConfig.h:162-163`; verified location is `:164-165`. Roadmap not modified, per task scope.)
- Gating pattern to follow: `check_inputs_types_supported` gates `MultisignatureInput` on version 2 `[repo: roadmap.md:189]`.
- The block header has no suite id today `[repo: roadmap.md:89]`; `get_block_longhash` branches on block major version `[repo: src/CryptoNoteCore/CryptoNoteFormatUtils.cpp:508-526]`. DEC-PQ-0007 (transaction prefix vs block header; wire layout) is Proposed.
- First PR: version 3 + `crypto_suite_id` behind a PQ height, no new cryptography, serialization round-trip tests; second PR: variable-length witness (witnesses are fixed 64-byte `crypto::Signature` vectors today) `[repo: roadmap.md:89, 190]`.
- Method citation (arXiv 2606.07341, method only): land the version/serializer change with a serialization round-trip test; the paper defines no wire format and is not a design source `[repo: roadmap.md:192]`.

**TODO.** DEC-PQ-0007 accepted; inventory of external parsers (desktop, pools, exchanges, explorers); round-trip and below-height rejection tests. Client updates needed in `WalletGreen`, `WalletLegacy`, `Transfers`, RPC JSON, block explorer `[repo: roadmap.md:189]`.

## P2-1b. AND-combined KEM notes and view tags — 40

**Combiner.** Per NIST SP 800-227 (*Recommendations for Key-Encapsulation Mechanisms*, final 2025-09-18) §4.6: component shared secrets are combined with an approved KDF over a context binding the ciphertexts, encapsulation keys and domain separation; X-Wing (ML-KEM + X25519) is a cited example. SP 800-227 does **not** prescribe an ML-KEM+HQC suite `[verified 2026-12-10; confidence.md log item 2]`. The construction must be published and reviewed, not designed here `[repo: roadmap.md:198]`. DEC-PQ-0002 is Proposed (ML-KEM-768 mandatory; HQC-128 second family while FC14 stands, enabled only after FIPS 207 or a separate acceptance entry; X25519 only inside the combiner).

**Sizes.**

```
ML-KEM-768 ct  1,088 B  [verified 2026-12-10]
HQC-128 ct     4,433 B  [repo: DECISIONS.md:83]   |   4,497 B  [verified 2026-12-10, spec 2025-02-19]
sum            5,521 B / 5,585 B  vs ~5.9 KB retained per tx  → see P1-5 budget
```

**View tags.** Two-byte view tags per output are planned (`§7.1.2`) `[repo: roadmap.md:196]`; the exact derivation is not specified anywhere in this repository. `[TODO]` — do not invent; wallet scanning today does one EC derivation per transaction and view tags need a new output field `[repo: roadmap.md:197]`.

**Libraries.** ML-KEM-768 from liboqs (C, MIT) or OpenSSL 3.5+; HQC from liboqs (enabled by default since 0.16.0; 0.17.0 updates mlkem-native and mldsa-native to v2.0.0 and HQC to v5.1.0); SHAKE256 from the same library `[repo: roadmap.md:34, 198; verified 2026-12-10]`. `cn_fast_hash` is Keccak-256 with original padding, not SHA3/SHAKE — SHAKE256 is a genuinely new primitive in this tree `[repo: roadmap.md:197]`.

**Standard status.** FIPS 207 (HQC): no public draft as of December 2026; NIST's stated plan is final publication 2027; HQC selected 2025-03-11. FIPS 203/204/205 final 2024-08-13; FIPS 206 (FN-DSA) pending `[verified 2026-12-10; confidence.md log item 1; roadmap.md:35]`.

**Method citation (arXiv 2606.07341, method only):** leftover failures clustered in key exchange and combined cases and were API misuse; require a known-answer test for every KEM call path, not only an encapsulate/decapsulate round trip. Their target (Kyber1024 alone) does not carry over to an ML-KEM-768-in-hybrid combiner `[repo: roadmap.md:200]`.

**TODO.** FIPS 207 published or a DEC accepting pre-standard HQC; library pinned and building on Linux, macOS, MSYS2, Visual Studio; combiner specification reviewed with vectors; view-tag leakage analysis.

## P2-1c. STARK spend layer and nullifier set in consensus — 20

**Consensus rule shape.**

```
valid_spend(tx) = STARK_Verify(proof)                       (membership + nullifier statement)
              ∧ nullifier ∉ N                              (nullifier set, beside m_spent_keys)
              ∧ Σ_in amount(a) = Σ_out amount(a) + fee     (public sum check, per denomination)
```

`[repo: plan doc:245; roadmap.md:203-208; Blockchain.h:281]`

- Verifier behind a narrow C ABI selected by `crypto_suite_id`, so it can be swapped; ship nullifier set and tree storage first with test vectors and reorg tests, verifier last; storage on MDBX after node slice 5 `[repo: roadmap.md:207]`.
- All candidate STARK stacks are Rust with no verified C API, so the "narrow C ABI" means writing and maintaining an FFI layer regardless `[confidence.md:218; verified 2026-12-10]`.
- Circuit soundness context, **cited as reported, not re-fetched**: in a survey of 141 SNARK vulnerabilities, 99 were in circuits and 95 of those were under-constrained; a nullifier not tied to the private key is a classic example `[repo: plan doc:301 (ink's pass, accepted by the final review); confidence.md:306 says re-fetch before quoting]`.

**TODO.** P1-1 at 88; a verifier library callable from C++11 with a licence compatible with DEC-PQ-0005; an audit plan; a measured per-block verifier cost budget; reorg tests.

## P2-1d. Keys from the same 25-word seed — 55

**Derivation shape.**

```
seed_pq = SHAKE256(domain_label ‖ b, L)   →  deterministic keygen (FIPS 203 / FIPS 204) from the pinned library
```

Exact domain label and output length: `[TODO]` — a domain-separation specification with vectors is required `[repo: roadmap.md:214-215]`.

- The seed **is** the spend secret (shared primitive 1), and the spend public key is in every published address, so a discrete-log attacker recovers the seed and every PQ key derived from it `[repo: roadmap.md:213]`. Fresh seed by default for PQ notes is the proposal; same-seed derivation only for the migration action `[repo: roadmap.md:214]`.
- FIPS 203 key-generation seed is 32 bytes; OpenSSL's ML-KEM uses an internal 64-byte seed (`d‖z`, with `d` = 32 B) `[verified 2026-12-10]`. liboqs `OQS_KEM_keypair_derand` exists for ML-KEM only, and one wrapper reports a 64-byte seed, conflicting with the FIPS 203 32-byte seed — `[TODO]` verify against the pinned release `[repo: confidence.md:377]`. ML-DSA seeded key generation not established `[repo: confidence.md:377]`.
- `OQS_ALGS_ENABLED=STD` builds contain only NIST-standardised algorithms, so HQC is excluded from STD builds `[verified 2026-12-10; confidence.md:373]`.

**TODO.** Pinned library's deterministic keygen verified for ML-KEM and ML-DSA (and HQC if kept); domain-separation spec with vectors; a DEC on old seed vs new seed.

## P2-1e. Wallet file format and migration state — 75

**Read path (today).** `key = cn_slow_hash_v0(password)`; `chacha8`; `SERIALIZATION_VERSION = 5` `[repo: shared primitive 8; src/Wallet/WalletSerializationV1.cpp:267, 334, 632]`.

**Write path (proposed, pq-conceal v8 as reference).**

```
KDF:  libsodium crypto_pwhash (Argon2id)
AEAD: libsodium crypto_aead_xchacha20poly1305_ietf   (24-byte nonce, 16-byte tag)
```

`[repo: roadmap.md:219-221]` OpenSSL 3.5 cannot provide XChaCha20-Poly1305 (verified above, P0-2), so libsodium (ISC) is the route; the roadmap proposes libsodium with the version unpinned `[repo: roadmap.md:37]`. Symmetric only — no PQ claim; AEAD does not make the wallet quantum-safe by itself `[repo: roadmap.md:221, 223]`.

- Container rule: read old, write new; own PR before any PQ key exists `[repo: roadmap.md:221]`.
- Coverage: all three paths — `src/Wallet` (WalletGreen), `src/WalletLegacy`, and `walletd` (`src/PaymentGate`) — plus the migration state machine `[repo: confidence.md:239; roadmap.md:220]`.
- Method citation (arXiv 2606.07341): an AEAD swap is a local change checked by an encrypt/decrypt test; here, a test that an old wallet file still opens `[repo: roadmap.md:223]`.

**TODO.** A DEC on library, pin and Argon2id limits; upgrade and rollback path; tests that old files still open; both engines and `walletd` covered.

## P2-1f. Circuit breaker — 45

**Rule shape (suite-scoped only; cannot move funds).**

```
reject(tx) = (suite(tx) = N) ∧ (height ≥ H)
```

`[repo: roadmap.md:225-229]` Simplest form: a release. A no-release breaker, if wanted, signs the message with a threshold of ML-DSA-65 maintainer keys (OpenSSL 3.5+), with an expiry, delivered like checkpoints; P-384 only as a stopgap.

**TODO.** A DEC choosing release-only, or naming key holders, threshold, scope, expiry, and node behaviour on an unsigned or conflicting message.

## P2-1g. Signed checkpoints and authenticated peers — 50

**Formulas / shapes.**

- Checkpoint file: `sig = MLDSA65_Sign(sk, checkpoint_file)` published beside DNSSEC `[repo: roadmap.md:236]`. DNSSEC checkpoint anchor today is DS algorithm 13 (ECDSA P-256) `[repo: roadmap.md:97, 235]`; the stopgap move to DS algorithm 14 (P-384) needs a new constant in a release per DEC-0012 `[repo: roadmap.md:236]`. DS record sizes for algorithm 14: `[TODO]` (not verified this session).
- P2P today: plaintext TCP/Levin with no peer key, no TLS dependency (DEC-0004, Accepted deferral) `[repo: roadmap.md:96; docs/DECISIONS.md:391-414]`. A hybrid X25519 + ML-KEM-768 P2P handshake is possible only with maintainer approval against DEC-0004 `[repo: roadmap.md:236]`.
- `proof_of_trust` uses an Ed25519 key under `ALLOW_DEBUG_COMMANDS` only `[repo: roadmap.md:235]`.
- Method citation (arXiv 2606.07341, checkpoint signature only): validate the signature migration with a local sign-and-verify test; TLS, KX-1 and the P2P handshake are outside that citation `[repo: roadmap.md:238]`.

**TODO.** A peer threat model (data poisoning against privacy); a DEC on the DNSSEC algorithm; the checkpoint file design; maintainer approval for any handshake change.

## P2-1h. New deposit type — 25

- Today: deposits are `MultisignatureOutput`/`MultisignatureInput` with Ed25519-style signatures; node slices 3.5, 3.6 and 4 still change deposit rules at an unscheduled height `[repo: roadmap.md:241-244]`.
- Proposed: a PQ deposit output under v3 signed with ML-DSA-65 (signature 3,309 B `[verified 2026-12-10]`) from the pinned library; a second family only if FC14 is held for deposits. Reference: pq-conceal's ML-DSA-65 deposits `[repo: roadmap.md:245; plan doc:195]`.
- Size context from the plan: PQ signatures are large (hash-based about 3,000 bytes against 96 for BLS); a Decred-style 5 votes per block would add about 3.9 GB per year, four times Conceal's historic growth, unless aggregated `[repo: plan doc:288]`. (BLS12-381: compressed G1 48 B, G2 96 B `[verified 2026-12-10]`.)

**TODO.** A DEC on the deposit model (transparent or not, signature family); node slices 3 to 4 done; interaction with interest v4 tested.

## P2-2. Testnet — 50

No new formula. Reuse `--testnet`, `TESTNET_UPGRADE_HEIGHT_*`, and testnet DNS checkpoints; a mixed-version run like the lite-block runs in DEC-0008 and DEC-0010; scripted end-to-end tests including reorgs and the breaker `[repo: roadmap.md:249-254]`.

**TODO.** P2-1a to P2-1c at 88; seed nodes; a faucet; the scripts.

## P2-3. Aggregation and pruning — 20

**Shapes.**

```
block_proof = recursive composition of the per-tx STARK proofs     (recursion cost: unmeasured → TODO)
pruning:    drop individual per-tx proofs after a finality depth d;
            keep the aggregated block proof + retained per-tx data (5.9 KB/tx)
```

`[repo: roadmap.md:256-261; plan doc §7.3]`

- Ratios on the paper's own cells: 3.43× / 9.39× / 13.84× (see P1-5) `[repo: confidence.md:296]`.
- `Block` has no aggregation field today; storage is `blocks.dat` SwappedVector; MDBX is node slice 5; pruning only after it `[repo: roadmap.md:259-260]`.
- Recursion candidate: `plonky3-recursion` exists but its README says it "hasn't been audited yet" `[verified 2026-12-10]`.

**TODO.** Recursion support and cost measured (P1-1); block format DEC (with DEC-PQ-0007); miner and pool workflow; trust model for pruned nodes.

## P3-1. External audit(s) — 55

No formula. Plan: at least two independent audits; audit in slices as each lands (KEM combiner, wallet format, consensus verifier, circuit); under-constraint tooling in CI `[repo: roadmap.md:263-267]`.

- Circuit-survey context, **cited as reported (ink's pass), not re-fetched or re-attributed**: 141 SNARK vulnerability findings, 99 in circuits, 95 of those under-constrained `[repo: plan doc:301; confidence.md:306]`.

**TODO.** Budget; auditor shortlist with circuit experience; frozen scope per slice.

## P3-2. Bug bounty — 75

No formula. `SECURITY.md` exists; start on testnet with value caps; scope and severity table in `SECURITY.md` `[repo: roadmap.md:269-274]`.

**TODO.** Funding; safe-harbour text; payout currency and terms.

## P4-1. Fork activation, turnstile and supply invariant — 40

**Formulas.**

```
supply invariant:  legacy_total + pool_total = supply
per denomination:  unspent(a) = outputs(a) − keyimages(a)          (see P0-4)
ring floor (proposed):  |ring| ≥ R_min  for legacy spends at the PQ height   (DEC-PQ-0006, Proposed)
```

`[repo: roadmap.md:276-281]`

- Today there is **no** consensus ring floor after `UPGRADE_HEIGHT_V5` (the `< 3` check applies only between V4 and V5, shared primitive 11), so a migration spend with a ring of 1 is valid and links the legacy output to the new note `[repo: roadmap.md:279; Blockchain.cpp:2403]`.
- `MINIMUM_MIXIN = 5` is a wallet default only, not consensus `[repo: CryptoNoteConfig.h:65; roadmap.md:91]`.
- Public per-denomination supply counters are proposed; PQ height separate from node slices 3 to 4 `[repo: roadmap.md:280]`.

**TODO.** DEC-PQ-0006 and DEC-PQ-0007 accepted; supply-counter design; a decision on forcing rewards and change into new notes (§12.9); ordering against node slices 3 to 4.

## P4-2. Fee discount on new notes — 70

**Shape.**

```
fee(tx) = base_fee(tx) · (1 − d)   for turnstile transactions meeting the ring floor and a minimum input count
```

`d`, the qualifying set and the per-block spam bound: `[TODO]` — a DEC is required `[repo: roadmap.md:283-288]`.

- Fee logic anchors: `Currency::minimumFeeV2`, `getTransactionFee`, and pool admission; keep the DEC-0006 pool caps `[repo: roadmap.md:286-287]`.

## P4-3. Wallet migration tooling — 50

No formula beyond the policy shape: scheduled batches with random delay, separate balances, sweep to a fresh seed `[repo: roadmap.md:290-295]`. Implement once in `WalletGreen`, expose through `walletd` RPC so external wallets reuse it. Desktop, mobile and hardware wallets are outside this repository.

**TODO.** List of wallets that must ship; hardware-wallet plan (FC3); batching policy; UX specification for FS22.

## P5-1. Sunset of unmigrated legacy outputs — 30

**Rule shape.** After a pinned height `H_sunset`, a legacy `KeyInput` is rejected unless accompanied by a STARK seed proof (route depends on P1-3). Rejecting `KeyInput` after a height is simple code; the height is not pinned (F-5) `[repo: roadmap.md:297-302]`.

**Block arithmetic** (720 blocks/day, from 2026-12-05) `[repo: review-final.md:56, 120-122]`:

```
1.07M blocks           = 1,069,920 blocks  → 2030-12-30   (NOT inside 2031)
2031-01-01             = 1,488 days = 1,071,360 blocks
2031-12-31             ≈ 1,333,440 blocks  (~1.33M; the 1.81M figure in the review row is wrong)
```

- Pin a height, not a year; DEC-PQ-0004 (height, who pulls forward, which milestone, notice) is Proposed `[repo: roadmap.md:301-302]`.
- F-1: a discrete-log attacker can spend unmigrated outputs before the sunset; pulling the date forward does not recover them. The plan needs a break-before-sunset contingency: what owners can still do in the window, the expected unmigrated share, and the stranded-funds rule (FS23) `[repo: review-final.md:78-80]`.

**TODO.** DEC-PQ-0004 accepted; the F-1 contingency; P1-3 results; a stranded-funds policy.

## Cross-cutting: C++11 build vs Rust crypto stacks

- **The build is C++11.** `CMAKE_CXX_STANDARD 11` `[repo: CMakeLists.txt:10]`; the roadmap rule is to prefer C libraries because of it, with no hand-rolled cryptography `[repo: roadmap.md:19]`.
- **Nothing PQ is linked today.** No PQ, STARK, SHAKE256, BLAKE3 or AEAD library is linked; OpenSSL is linked only through libunbound, unpinned, and absent on Visual Studio builds `[repo: roadmap.md:95; DEC-0012]`.
- **Every STARK candidate is Rust with no verified C API** (Winterfell, Plonky3, Stwo — see P1-1), so the benchmark/verifier harness must live outside `conceal-daemon` regardless of the C-vs-Rust decision; the "narrow C ABI selected by `crypto_suite_id`" in P2-1c means writing and maintaining an FFI layer either way `[repo: confidence.md:55, 139, 218; verified 2026-12-10]`.
- **The prior Rust-toolchain judgement.** DEC-0004 (Accepted, deferral, 2026-11-16) keeps discovery on TCP/Levin and defers QUIC; its context records that server-side QUIC options include quiche (BSD-2-Clause) requiring a Rust toolchain and a TLS stack this tree does not link `[repo: docs/DECISIONS.md:391-414, 447]`. Roadmap P1-1 cites DEC-0004 for the "Rust toolchain is a bad dependency for `conceal-daemon`" judgement `[repo: roadmap.md:153]`.
- **C-vs-Rust for an in-daemon verifier remains open.** `[TODO]` — no decision has been taken, and no benchmark may be quoted until one exists (roadmap rule: do not quote a benchmark or library version that was not measured or checked, roadmap.md:23).
- **Licences.** Repository licence MIT; CCX-PQ-002 says research code is AGPL-3.0-or-later, and AGPL research code stays out under DEC-PQ-0005 as written (Proposed); the Apache-2.0/MIT stacks are compatible with DEC-PQ-0005 as written; libsodium is ISC and proposed `[repo: roadmap.md:37, 100; confidence.md:139; DECISIONS.md DEC-PQ-0005]`.

## Sources

### Files read (2026-12-10, for this file)

Docs:

- `docs/pq/roadmap.md` — job list and order, status table, library facts, code facts, per-job sections, flagged algorithms.
- `docs/pq/confidence.md` — per-job asks, cross-cutting asks, verification log items 1–7, HQC 4,433 B citation (:185), address size analysis (:176), aggregation ratios (:296), circuit-survey note (:306).
- `docs/pq/DECISIONS.md` — DEC-PQ-0001 … DEC-PQ-0007 (all Proposed); HQC-128 ct 4,433 B at :83.
- `docs/pq/review-final.md` — F-1 … F-5, size table and row-40 drift (:86-92), HQC citation to IETF draft (:36, :61, :106), sunset block arithmetic (:56).
- `docs/pq/02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md` — §5 spend/privacy layer (:204), deposits (:127, :131), size inputs (:218, :288), circuit survey (:301), PQ candidate table (:195), phase table (:326).
- `docs/pq/01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md` — per-job facts (start of file).
- `docs/pq/progress.md` — entry format and the 2026-12-10 re-check entry.
- `docs/DECISIONS.md` — DEC-0004 (TCP/Levin, QUIC deferral, quiche/Rust-toolchain note at :447).

Code:

- `src/CryptoNoteConfig.h` — :22 (address prefix 0x7ad4), :38 (reward zone 100,000), :39 (coinbase reservation 600), :50 (DIFFICULTY_TARGET 120), :51 (720 blocks/day), :65 (MINIMUM_MIXIN 5), :95 (MAX_TX_SIZE_LIMIT 99,400), :111-112 (UPGRADE_HEIGHT_V4/V5), :164-165 (TRANSACTION_VERSION_1/2).
- `src/crypto/crypto.cpp` — :60-64 (`hash_to_scalar`), :74-80 (`generate_keys_from_seed`), :151-191 (`derive_public_key`), :448-456 (`hash_to_ec`), :481-488 (`generate_key_image`).
- `src/CryptoNoteCore/Account.cpp` — :22-26 (`generateViewFromSpend`).
- `src/Mnemonics/Mnemonics.cpp` — :33-37 (25-word mnemonic → SecretKey, no KDF).
- `src/CryptoNoteCore/CryptoNoteSerialization.cpp` — :187 (`"Wrong transaction version"` throw).
- `src/CryptoNoteCore/Blockchain.cpp` — :2403 (ring-size `< 3` check between V4 and V5).
- `src/CryptoNoteCore/Blockchain.h` — :281 (`m_spent_keys`), :284 (`m_outputs` keyed by amount).
- `src/CryptoNoteCore/TransactionExtra.h` — :25 (`TX_EXTRA_MESSAGE_TAG 0x04`); `src/CryptoNoteCore/TransactionExtra.cpp` — :398, :426 (message chacha8 path).
- `src/crypto/chacha8.h` — :45-52 (`generate_chacha8_key = cn_slow_hash_v0(password)`).
- `src/Wallet/WalletSerializationV1.cpp` — :267 (`SERIALIZATION_VERSION = 5`), :334, :632.
- `src/CryptoNoteCore/CryptoNoteFormatUtils.cpp` — :508-526 (`get_block_longhash` major-version branches).
- `CMakeLists.txt` — :10 (`CMAKE_CXX_STANDARD 11`).
- `tests/ChainAudit/` — present (read-only chain walker).

### Perplexity verification log (all 2026-12-10)

Each item below was checked with Perplexity web search this day. Items overlapping confidence.md's verification log (items 1–7) are cross-referenced; this file's log records what the formulas above rest on.

1. **FIPS status.** FIPS 203/204/205 final 2024-08-13; FIPS 206 (FN-DSA) pending; FIPS 207 (HQC) has no public draft as of December 2026, NIST expects final publication 2027; HQC selected 2025-03-11. (confidence.md item 1.)
2. **NIST SP 800-227** *Recommendations for Key-Encapsulation Mechanisms*, final 2025-09-18; §4.6 multi-algorithm KEMs, §4.6.2 approved combiners; X-Wing (ML-KEM + X25519) cited example; no ML-KEM+HQC suite prescribed. (confidence.md item 2.)
3. **ML-KEM-768 sizes** (FIPS 203 Table 3): enc key 1,184 B, dec key 2,400 B, ct 1,088 B, ss 32 B. **ML-DSA-65**: sig 3,309 B, pk 1,952 B. **SLH-DSA-SHA2-128s**: sig 7,856 B, pk 32 B.
4. **HQC specification, revision 2025-02-19 (pqc-hqc.org), Table 7**: hqc-128 pk 2,249 / sk 56 / ct 4,497 / ss 64; hqc-192 pk 4,522 / ct 9,042. Conflicts with the repo's 4,433 / 8,978 (IETF draft-prabel-pquip-pqc-guidance-00 Tables 5/9, per review-final.md:36); revision the review used is TODO. Conclusion unchanged: HQC-128 fits the ~5.9 KB budget, HQC-192 does not.
5. **Curve/signature sizes.** BLS12-381: compressed G1 48 B, G2 96 B. Ed25519 signature 64 B.
6. **OpenSSL 3.5.** 3.5.0 released 2025-04-08; adds ML-KEM (`EVP_KEM`), ML-DSA and SLH-DSA (`EVP_SIGNATURE`), TLS groups X25519MLKEM768 / SecP256r1MLKEM768 / SecP384r1MLKEM1024 with X25519MLKEM768 first in the default list; SHAKE128/256 in the FIPS provider since 3.0.0; ChaCha20-Poly1305 present (12-byte nonce only), XChaCha20-Poly1305 **absent**; **3.5 is LTS, supported until 2030-04-08** (resolves the TODO at confidence.md:378). (confidence.md item 6.)
7. **Ubuntu 24.04.** OpenSSL 3.0.13 (no ML-KEM/ML-DSA; `list -kem-algorithms` shows RSA only; SHAKE256 works); OpenSSH 9.6p1 (default post-quantum KEX `sntrup761x25519-sha512`).
8. **OpenSSH.** `mlkem768x25519-sha256` added in 9.9, default in 10.0 (April 2025); source openssh.org/pq.html (one secondary source said 9.8 — openssh.org used).
9. **liboqs.** 0.16.0: `KEM_hqc_<1|3|5>` enabled by default; `OQS_ALGS_ENABLED=STD` excludes non-standardised algorithms (so HQC); `OQS_KEM_keypair_derand` / `encaps_derand` exist in the API; OpenSSL's ML-KEM uses an internal 64-byte seed (`d‖z`, `d` = 32 B per FIPS 203); liboqs' own derand seed length not directly confirmed — TODO at pin. 0.17.0 updates mlkem-native/mldsa-native to v2.0.0 and HQC to v5.1.0. (confidence.md items 1, 5.)
10. **Plonky3.** Least Authority audit, final report updated 2024-11-07; Keccak AIR reviewed, no issues found, no native KAT test; `plonky3-recursion` Apache-2.0/MIT, README: "hasn't been audited yet". **Winterfell**: MIT, unaudited research software. **Stwo**: Apache-2.0, audit status not established, Keccak-256 Fiat–Shamir channel. All Rust, no verified C API. (confidence.md item 3.)
11. **ISC 2026 paper_8188 (Holmes).** STARK verification of full signature verification for RSA-2048, ECDSA-P256, Ed25519, ML-DSA — feasibility demonstrated, unaudited; also characterises Winterfell (SHA3-256 option, defaults BLAKE3) and the Plonky2/Plonky3/Stwo algebraic-hash Merkle paths. (confidence.md item 4.)
12. **SP1.** Precompiles exposed as syscalls via `ecall`; patched crates include ed25519-consensus 2.1.0 and curve25519-dalek — Ed25519 is a zkVM precompile feature, not a standalone audited gadget. (extends confidence.md item 4.)
13. **arXiv 2606.07341** (method citations only; recorded in confidence.md item 7 from the earlier same-day pass): 800 paired Python snippets, six crypto families plus combined cases, functional checks; 92.5% dynamic functional correctness for the best fine-tuned model. The roadmap's "leftover failures clustered in key exchange and combined cases" claim rests on the repository's own paper read, not independently confirmed.

### Documented drift and discrepancies (not fixed, per task scope)

- **Row-40 size drift:** archival 1 GB low, aggregated ~2.5 GB high, pruned ~3 GB high against the paper's cells (review-final.md:92). Documented in P1-5; not "fixed" silently.
- **HQC ciphertext figures:** repo 4,433 / 8,978 B vs verified spec 4,497 / 9,042 B (P1-5, P2-1b). Both recorded; the fit conclusion is unchanged; the spec revision the review used is TODO.
- **roadmap.md:88 anchor drift:** cites `CryptoNoteConfig.h:162-163` for `TRANSACTION_VERSION_1/2`; verified at `:164-165`. Roadmap not modified.
- **confidence.md:378 OpenSSL LTS TODO:** resolved by this file's check (3.5 LTS until 2030-04-08); confidence.md not modified.

### Documentation impact (per AGENTS.md)

- New file: `docs/pq/formulaes.md` (this file). No other file was created or modified; roadmap.md, DECISIONS.md, confidence.md, progress.md and review-final.md were reviewed and are unchanged, per task scope.
- No code, config, consensus or default changed, so no further doc sync is required by this change. No existing doc links to this file yet; adding a cross-reference from roadmap.md or confidence.md is a follow-up for the maintainers, not done here.
- No confidence score changed; no decision status changed; DEC-PQ-0001 … DEC-PQ-0007 stay Proposed.
