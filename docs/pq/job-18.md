# Job 18 — P2-1g. Signed checkpoints, authenticated peers

**Source:** docs/pq/roadmap.md § P2-1g. Confidence: 50. Fork: no.

## Task to accomplish
Deliver signed checkpoints and authenticated peers (§7.1.6, §8.1); FS12 weight 4. The proposed approach: key exchange first — KX-1 for RPC; later, a hybrid X25519 plus ML-KEM-768 P2P handshake through a library, only with maintainer approval against DEC-0004. Then authentication: an ML-DSA-signed checkpoint file beside DNSSEC; move the `conceal.id` zone to DS algorithm 14 (P-384) as a stopgap, which needs a new constant in a release per DEC-0012. To reach 88: a peer threat model (data poisoning against privacy); a DEC on the DNSSEC algorithm; the checkpoint file design; maintainer approval for any handshake change. The roadmap cites arXiv 2606.07341 (checkpoint signature only): signature migrations are validated with a local sign-and-verify test; TLS, KX-1 and the P2P handshake are outside that citation.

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