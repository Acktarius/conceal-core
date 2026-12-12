# Job 18 — P2-1g. Signed checkpoints, authenticated peers

**Source:** docs/pq/roadmap.md § P2-1g. Confidence: 50. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Deliver signed checkpoints and authenticated peers (§7.1.6, §8.1); FS12 weight 4. The proposed approach: key exchange first — KX-1 for RPC; later, a hybrid X25519 plus ML-KEM-768 P2P handshake through a library, only with maintainer approval against DEC-0004. Then authentication: an ML-DSA-signed checkpoint file beside DNSSEC; move the `conceal.id` zone to DS algorithm 14 (P-384) as a stopgap, which needs a new constant in a release per DEC-0012. To reach 88: a peer threat model (data poisoning against privacy); a DEC on the DNSSEC algorithm; the checkpoint file design; maintainer approval for any handshake change. The roadmap cites arXiv 2606.07341 (checkpoint signature only): signature migrations are validated with a local sign-and-verify test; TLS, KX-1 and the P2P handshake are outside that citation. Roadmap citation, carried over verbatim on 2026-12-12: **Citation (checkpoint signature only):** [arXiv 2606.07341](https://arxiv.org/html/2606.07341) validates signature migrations with a local sign-and-verify test. That fits the slice that signs a checkpoint file with ML-DSA and verifies it locally. TLS, KX-1 and the P2P handshake are outside this citation.

## Current state (Today)
- DNSSEC checkpoints under DS algorithm 13 (P-256).
- No peer key or encryption in P2P.
- `proof_of_trust` uses an Ed25519 key under `ALLOW_DEBUG_COMMANDS` only.
- DEC-0004 keeps P2P on TCP/Levin with no TLS dependency.

## How to reach 88
- A peer threat model (data poisoning against privacy).
- A DEC on the DNSSEC algorithm.
- The checkpoint file design.
- Maintainer approval for any handshake change.

## Flags & constraints
Flags (roadmap Flags line): ECDSA P-256 (DS algorithm 13), Ed25519 (`proof_of_trust`), X25519 (hybrid only). No constraint (working assumption) line in this job's section.

## Open questions (gap)
1. What does the peer threat model say (data poisoning against privacy)?
2. Does the trust anchor move from DS algorithm 13 to 14, and in which release ([DEC-0012](../DECISIONS.md))?
3. What are the checkpoint file's format, signing key and rotation, and which wins on conflict: hardcoded, DNS or signed-file checkpoints?
4. Will a maintainer approve any P2P handshake change against DEC-0004?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity. Roadmap status remains ⬜.

## Answers (Perplexity pass)

Perplexity pass run 2026-12-11. Markings: (a) EXTERNAL-FACT answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity. Where a question is a decision, the external facts Perplexity returned are listed as decision input only, not as the answer.

1. "What does the peer threat model say (data poisoning against privacy)?" — (b) REQUIRES MAINTAINER DECISION (the project's threat model does not exist yet; it must be written and approved). Perplexity's standard scope for a privacy-focused P2P threat model: assets and goals (transaction-origin privacy, network metadata, an honest view of the chain, propagation, availability); adversaries and capabilities (Sybil/malicious peers, an attacker controlling many IP addresses, network-level observers — specify observe-only vs join vs disrupt vs full peer-set control); trust boundaries (peer discovery, address books, connection selection, inbound/outbound limits, message validation, chain sync, privacy relays); outcomes assessed as both safety (can false or stale data mislead a node?) and privacy (can an observer link a transaction to a node or user?), plus availability and censorship resistance. Eclipse attacks, misleading peer-supplied chain data, and traffic analysis are related but distinct risks; isolation enables both data manipulation and transaction-source inference.

2. "Does the trust anchor move from DS algorithm 13 to 14, and in which release ([DEC-0012](../DECISIONS.md))?" — Split:
   - (a) EXTERNAL-FACT: IANA DNSSEC algorithm 13 is ECDSA P-256 with SHA-256 (`ECDSAP256SHA256`), listed as recommended for signing and validation; algorithm 14 is ECDSA P-384 with SHA-384 (`ECDSAP384SHA384`), "MAY" for signing and recommended for validation (iana.org/assignments/dns-sec-alg-numbers). Moving algorithms is an algorithm rollover, not a key swap: publish new-algorithm signatures, let caches expire, publish the new DNSKEY and update the parent DS; keep the old algorithm during overlap; locally configured trust anchors additionally require resolver-side updates or an RFC 5011 automated update (RFC 6781 describes the conservative approach; a bad transition makes validating resolvers treat the zone as bogus).
   - (b) REQUIRES MAINTAINER DECISION: whether the anchor moves and in which release. Perplexity cannot answer this.

3. "What are the checkpoint file's format, signing key and rotation, and which wins on conflict: hardcoded, DNS or signed-file checkpoints?" — (b) REQUIRES MAINTAINER DECISION (project design). Perplexity's external input: treat a signed checkpoint as a trust-anchor update mechanism, not a consensus substitute (Ethereum weak-subjectivity guidance: trust a recent checkpoint source, then verify from there). Format: small, versioned, deterministic format with a precisely defined signature input — `format_version`, `network_id` including genesis identity, height plus block hash/state root, `issued_at`/`expires_at`, monotonic sequence number, key ID and signature; canonical serialization; reject unknown critical fields, duplicate keys, wrong networks, stale files, and invalid signatures. Keys: offline or HSM, narrowly scoped release process with independent review, separate keys per network and purpose, trusted public keys pinned in client releases. Conflict priority: Perplexity found no universal rule — Bitcoin Core's `nCheckpoints` are local chain-selection constraints, not a "hardcoded beats fetched" policy, and conflicting trusted checkpoints can split what clients accept rather than produce an objective winner; one documented example (OPACRA) ignores DNS checkpoints that contradict hardcoded/JSON ones and keeps the last accepted DNS set on retrieval failure. The project must define its own priority.

4. "Will a maintainer approve any P2P handshake change against DEC-0004?" — (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity (an approval question about this project's own decision record). Perplexity's external context on the underlying tradeoff: BIP 324 adds opportunistic, unauthenticated encryption to Bitcoin's plain TCP transport without TLS, exporting a session ID for application-layer authentication; Ethereum DevP2P/RLPx runs its own cryptography over TCP rather than TLS; Ethereum's consensus-layer networking names TLS 1.3 or Noise as the required authentication/encryption mechanism. Precedent exists both for and against TLS at the P2P layer; the approval itself is the maintainer's.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Read-only qwen4 verification (`llamacpp/qwen4-35b-a3b-hermes` via opencode_2) of the Perplexity pass above and the open questions. Verdicts: AGREE / DISAGREE / UNVERIFIED with citations. All four questions are marked REQUIRES MAINTAINER DECISION — verdicts below apply only to factual claims embedded in each answer; no DEC is answered as a fact.

#### Current state (Today) — verification

- **DNSSEC checkpoints under DS algorithm 13 (P-256) — AGREE.** src/CryptoNoteConfig.h:234-235 (`"conceal.id. IN DS 1615 13 2 68A6..."`), src/CryptoNoteCore/Checkpoints.cpp:127 (`fetchDnsTxtSecure`), DEC-0012 (docs/DECISIONS.md:826-875) records "key tag 1615, algorithm 13, digest type 2".
- **No peer key or encryption in P2P — AGREE.** `basic_node_data` (src/P2p/P2pProtocolDefinitions.h:47-65) carries only network_id/version/local_time/my_port/peer_id — no keys; `COMMAND_HANDSHAKE` (:83-111); grep for `openssl|SSL_|TLS|libssl` across src/ → zero matches.
- **`proof_of_trust` uses an Ed25519 key — AGREE with caveat.** `proof_of_trust` struct (P2pProtocolDefinitions.h:179-194) and `checkTrust` (NetNode.cpp:1283-1315) are genuinely debug-only (`#ifdef ALLOW_DEBUG_COMMANDS`), key `P2P_STAT_TRUSTED_PUB_KEY` at CryptoNoteConfig.h:214 (32-byte hex). But the scheme is **not RFC 8032 Ed25519** — `crypto_ops::check_signature` (src/crypto/crypto.cpp:313-331) is CryptoNote's Schnorr-style scheme over Curve25519 (`ge_double_scalarmult_base_vartime`, `hash_to_scalar` over prefix_hash+pubkey via `cn_fast_hash`/Keccak). The 32-byte key is Curve25519-shaped, so "Ed25519 key" is defensible shorthand — say "Curve25519 Schnorr-style (CryptoNote), not RFC 8032 Ed25519" if precision matters (same caveat applies to roadmap.md:348's Flags line).
- **DEC-0004 keeps P2P on TCP/Levin with no TLS dependency — AGREE.** docs/DECISIONS.md:391-463: "Keep discovery on TCP/Levin; defer QUIC and any transport abstraction," Accepted 2026-11-16; :433 "No OpenSSL/BoringSSL/MsQuic/ngtcp2 dependency is added to the daemon." Transport-scoped; job-18 does not repeat the earlier misattribution flagged in job-07.md:95.

#### Premise checks

- **FS12 weight 4 — AGREE.** docs/pq/02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md:94 ("FS12 | Node, peer and checkpoint authentication (data poisoning) | 4.").
- **§7.1 / §8.1 refs — AGREE.** §7.1 Components :202, item 6 at :209 lists "signed checkpoints and authenticated peers"; §8.1 mapping :238, table row :254.
- **Roadmap status — AGREE.** docs/pq/roadmap.md:74 (P2-1g ⬜, score 50, fork "no") matches job-18.md:3 and :30.
- **Flags line — AGREE.** roadmap.md:348 matches job-18.md:21 exactly; the P2-1g section (:341-353) has no Constraint line, confirming job-18.md:21's "No constraint" claim.
- **DEC-0012 citation — AGREE.** docs/DECISIONS.md:826-875 contains DEC-0012; the `../DECISIONS.md` link (job-18.md:25) resolves to docs/DECISIONS.md. Note: docs/pq/DECISIONS.md is a different DEC-PQ-* series — the link is unambiguous and correct.
- **arXiv 2606.07341 — AGREE (verified live).** arxiv.org/abs/2606.07341: "Empirical Evaluation of Large Language Models for Migration of Code Fragments to Post-Quantum Cryptography," Pallarés de Bonrostro, González-Tablas, González Vasco, submitted 5 Jun 2026 — matches confidence.md:379 and the citation scope in roadmap.md:347 / formulaes.md:343 / confidence.md:261,379. The "checkpoint signature only; TLS/KX-1/handshake outside the citation" scoping in job-18.md:6 is consistent.

#### Q1 — Peer threat model (b) — maintainer decision stands

- Correctly marked (b) — the project's threat model does not exist yet (only TODO/missing markers: formulaes.md:345, confidence.md:38); "must be written and approved" is correct, not an evasion.
- Perplexity's standard scope list (assets/goals — transaction-origin privacy, network metadata, honest view of chain, propagation, availability; adversaries — Sybil/malicious peers, attacker controlling many IPs, network-level observers; trust boundaries — discovery, address books, connection selection, inbound/outbound limits, message validation, chain sync, privacy relays; outcomes — safety vs privacy, plus availability/censorship) is standard P2P-privacy threat-model framing, presented as decision input only — AGREE.
- Not cited as the answer; the maintainer must write the project-specific threat model.

#### Q2 — DNSSEC rollover (split)

- (a) **EXTERNAL-FACT — AGREE** on the IANA algorithm facts and the rollover framing (RFC 5011 = STD 74, automated DNSSEC trust-anchor updates; RFC 6781 = DNSSEC Operational Practices, Version 2). **Date correction:** RFC 6781 was published **December 2012** (not 2021) — the recorded answer says nothing incorrect about the year (no date is claimed in job-18.md:39), so no DISAGREE; noting for precision.
- (b) **REQUIRES MAINTAINER DECISION stands** — unanswerable. Repo backs the constraint: DECISIONS.md:847 — "A rollover of this DS needs a new constant in a release" (DEC-0012).

#### Q3 — Checkpoint file design (b) — maintainer decision stands

- **Maintainer decision stands** — project design, correctly unanswered.
- Ethereum weak-subjectivity input — **AGREE** (ethereum.org weak-subjectivity docs and ethstaker checkpoint-sync guidance: "trust a recent checkpoint source, then verify from there").
- Bitcoin Core `nCheckpoints` input — **AGREE with note**: the substance (checkpoints were local chain-selection constraints, not a hardcoded-beats-fetched policy; conflicting trusted checkpoints can split what clients accept) is correct, verified via Bitcoin Core 0.14.0 release notes. **Imprecision/datedness:** the identifier does not exist — the actual symbols were `mapCheckpoints` / `GetLastCheckpoint` (src/chain.h, src/validation.cpp). Checkpoints were **removed** from Bitcoin Core entirely — PR #31649 ("consensus: Remove checkpoints (take 2)"), merged March 2025 ("All checkpoints and checkpoint logic are removed"); headers-presync (#25717, shipped v24.0) precedes and overlaps removal, not itself the removal mechanism; src/init.cpp now states "Checkpoints were removed" (-checkpoints remains as a no-op warning). Citing Bitcoin Core as a live precedent is dated; the conclusion is still sound.
- **OPACRA — UNVERIFIED.** No source found for a project named "OPACRA" with the described DNS-vs-hardcoded/JSON checkpoint behavior (ignoring DNS checkpoints contradicting hardcoded ones; keeping last accepted DNS set on retrieval failure). Perplexity corroborated UNVERIFIED. Do not rely on this example.
- Internal current behavior — **AGREE**: hardcoded beats DNS today (src/CryptoNoteCore/Checkpoints.cpp:151-156 — a DNS checkpoint at an existing height is ignored; :128-131 — unauthenticated DNS → "Keeping hardcoded checkpoints only"); load order src/Daemon/Daemon.cpp:220-224 (`load_checkpoints()` then `load_checkpoints_from_dns()`). An unsigned file loader exists (Checkpoints.cpp:181-204) but is **not** called by the daemon — no signed-file path exists today; the question is genuinely open.

#### Q4 — P2P handshake approval (b) — maintainer decision stands

- **Maintainer decision stands** — an approval question about this project's own decision record; correctly unanswered.
- **BIP 324 — AGREE with wording caveat.** BIP 324 adds opportunistic, unauthenticated encryption to Bitcoin's plain TCP transport without TLS (TLS and Noise were considered unsuitable), exporting a session ID that can be used to bind later application-layer authentication to the channel. It does not itself authenticate peers; the recorded answer's "exporting a session ID for application-layer authentication" is accurate as framing, with the added nuance that the export enables application-layer authentication — it does not perform it.
- **RLPx — AGREE.** Verified against ethereum/devp2p `rlpx.md`: TCP-based; ECIES over secp256k1, AES-128-CTR, HMAC/Keccak MACs — its own transport security, not TLS.
- **Consensus-layer TLS 1.3 / Noise — AGREE.** Verified against ethereum/consensus-specs `specs/phase0/p2p-interface.md`: QUIC transport "is secured using TLS 1.3"; for TCP, libp2p clients MUST support the Noise `XX` handshake pattern.

#### Items not verified / still open

1. **OPACRA checkpoint behavior (job-18.md:42)** — UNVERIFIED by both qwen4 and Perplexity; recommend removing or re-sourcing before relying on it.
2. **Bitcoin Core `nCheckpoints` identifier (job-18.md:42)** — imprecise (symbol was `mapCheckpoints`/`GetLastCheckpoint`) and dated (removed PR #31649, March 2025); substance of the claim holds.
3. **Q1 / Q2(b) / Q3 / Q4 maintainer decisions** — remain UNANSWERED by design; nothing in this pass resolves them. Perplexity does not resolve these.

#### Perplexity audit findings (sequential)

- Audit 1 (IANA algorithms / RFC 5011 / RFC 6781): AGREE with date correction — RFC 6781 published **December 2012** (not 2021). Job-18.md:39 claims no year, so no DISAGREE; the recorded "conservative approach" framing is accurate.
- Audit 2 (Bitcoin Core checkpoints): AGREE with timing nuance — PR #31649 merged March 2025 ("All checkpoints and checkpoint logic are removed"); headers-presync (#25717, 24.0) shipped earlier and precedes removal (not itself removal); src/init.cpp "Checkpoints were removed" confirmed. OPACRA — UNVERIFIED.
- Audit 3 (Q4 external context): AGREE — (a) BIP 324 = opportunistic, unauthenticated transport encryption exporting a session ID binding later authentication (does NOT authenticate itself); (b) RLPx = own cryptography (ECIES secp256k1, AES-128-CTR, Keccak MACs) over TCP, not TLS; (c) consensus-layer networking = TLS 1.3 (QUIC) / Noise XX (TCP).

#### Suggested corrections

- **Job text unchanged** (no edits made); corrections recorded in this merged subsection: OPACRA example to be removed or re-sourced; `nCheckpoints` renamed to `mapCheckpoints`/`GetLastCheckpoint` with the removal history noted; `proof_of_trust` relabeled from "Ed25519" to "Curve25519 Schnorr-style (CryptoNote)" if precision matters (same caveat on roadmap.md:348).
- Recording for the maintainer: IANA facts AGREE (alg 13 ECDSAP256SHA256 RECOMMENDED sign/validate MUST implement; alg 14 ECDSAP384SHA384 MAY sign RECOMMENDED validate); RFC 5011 (STD 74) automated anchor updates; RFC 6781 = conservative operational practices (Dec 2012).

**Bottom line:** the recorded Perplexity pass is accurate and correctly scoped. No factual DISAGREE verdicts in the recorded answer; one UNVERIFIED example (OPACRA), one imprecise identifier (nCheckpoints) + date precision (RFC 6781 Dec 2012, not 2021), and one shorthand caveat (proof_of_trust is CryptoNote Schnorr, not RFC 8032 Ed25519). All four maintainer-decision items remain REQUIRES MAINTAINER DECISION.
