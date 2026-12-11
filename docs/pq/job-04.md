# Job 04 — P0-2. PQ message envelope

**Source:** docs/pq/roadmap.md § P0-2. Confidence: 30. Fork: no.

## Task to accomplish
A PQ message envelope under the KEM combiner (§8.1, §11) — roadmap lines 146–159. Proposed approach: Phase 0 ships the format specification, library integration and test vectors only. ML-KEM-768 (liboqs or OpenSSL 3.5) for encapsulation; an AEAD tag replaces the zero checksum (XChaCha20-Poly1305 from libsodium, or ChaCha20-Poly1305 from OpenSSL). A new versioned extra tag; `0x04` stays readable. On-chain use waits for PQ addresses (P1-4). Status-table note: "Needs recipient KEM keys (P1-4)" (phase 0).

## Current state (Today)
`tx_extra_message` uses an EC derivation to the recipient spend key, `chacha8`, and a zero checksum. No address carries a KEM key (roadmap line 149). Confirmed in tree: `TX_EXTRA_MESSAGE_TAG` is `0x04` (`src/CryptoNoteCore/TransactionExtra.h:25`).

## How to reach 88
DEC-PQ-0003 accepted (how the sender gets the recipient's KEM key); DEC-PQ-0002 accepted; the library builds on every CI platform including Visual Studio; known-answer vectors pass (roadmap line 151).

## Flags & constraints
Flags: HQC and X25519 if the envelope uses the full combiner (roadmap line 152). No constraint (working assumption) line for this job.

## Open questions (gap)
1. Will DEC-PQ-0002 and DEC-PQ-0003 be accepted?
2. Which AEAD: XChaCha20-Poly1305 (libsodium) or ChaCha20-Poly1305 (OpenSSL)?
3. Which extra tag number? `0x00` to `0x05` are taken, and nothing records the next one.
4. ML-KEM alone, or the full combiner (which brings the HQC and X25519 flags)?
5. Which fields does the key-schedule context bind, and which published construction defines it?
6. What is the nonce rule? Today the nonce is the message index.

## Status
Confidence 30. The gap is the six open questions above (DEC acceptance, AEAD choice, extra-tag number, combiner scope, key-schedule context, nonce rule) plus the "To reach 88" items, including the recipient-KEM-key dependency on P1-4. Status: gap described; Perplexity pass recorded (see Answers section). Answers marked MAINTAINER-DECISION need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "Will DEC-PQ-0002 and DEC-PQ-0003 be accepted?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** DEC acceptance is a governance outcome internal to the project.

2. "Which AEAD: XChaCha20-Poly1305 (libsodium) or ChaCha20-Poly1305 (OpenSSL)?"
   — Split: the **choice** is **REQUIRES MAINTAINER DECISION**; the comparison facts are **EXTERNAL-FACT answered via Perplexity**:
   - XChaCha20-Poly1305: 192-bit (24-byte) nonce; random nonces practical at high message volumes (collisions exceedingly unlikely with a secure RNG), but nonces still must not repeat under one key; specified in an Internet-Draft (draft-irtf-cfrg-xchacha), not an RFC; **not** available as a built-in OpenSSL AEAD.
   - ChaCha20-Poly1305: 96-bit (12-byte) nonce; defined in RFC 8439; RFC 8439 says the nonce must not be randomly generated and must be unique per key; available in OpenSSL.
   - Perplexity's guidance: XChaCha20-Poly1305 is more convenient when random nonces or very high nonce volume matter and OpenSSL interop is not required; RFC 8439 ChaCha20-Poly1305 with a guaranteed-unique (e.g. counter) nonce scheme is the interoperable choice.
   - Citations: RFC 8439 (rfc-editor.org / datatracker), doc.libsodium.org AEAD and xchacha20-poly1305_construction pages, draft-irtf-cfrg-xchacha.

3. "Which extra tag number? `0x00` to `0x05` are taken, and nothing records the next one."
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** The tag registry is internal to this codebase (`src/CryptoNoteCore/TransactionExtra.h`); no external source can allocate or reserve a tag number here.

4. "ML-KEM alone, or the full combiner (which brings the HQC and X25519 flags)?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** Combiner scope is a design/governance decision tied to DEC-PQ-0002/0003 (Q1).

5. "Which fields does the key-schedule context bind, and which published construction defines it?"
   — Split: the **published-construction fact** is **EXTERNAL-FACT answered via Perplexity**; **which fields to bind** is **REQUIRES MAINTAINER DECISION**:
   - Perplexity reports the clearest standard reference for key-schedule context binding is **HPKE, RFC 9180**: its key schedule hashes the caller-supplied `info` and includes that hash, plus the mode and PSK identifier hash, in `key_schedule_context`, which derives the AEAD key and base nonce. The caller must define and consistently encode what `info` represents.
   - **HKDF (RFC 5869)**: the `info` input is explicitly intended to bind derived key material to application/context-specific information; RFC 5869 defines the mechanism but not a standard field layout.
   - AAD (associated data) is authenticated with the ciphertext but does **not** enter the key schedule or change the derived key/nonce (per RFC 9180).
   - Key commitment is a separate property; Perplexity pointed to RFC 10032 discussing it, noting HKDF `info` as an alternative way to feed context into derivation — not a general-purpose key-schedule standard.
   - Neither construction automatically binds sender/recipient: the application must encode those fields into `info` unambiguously — that encoding choice is the maintainer decision.
   - Note: Perplexity returned RFC 9180 as HPKE (it did not treat RFC 9180 as the MLS key schedule as the question's phrasing assumed); recorded as returned.
   - Citations: rfc-editor.org/info/rfc5869, datatracker.ietf.org/doc/html/rfc9180, rfc-editor.org/info/rfc10032.

6. "What is the nonce rule? Today the nonce is the message index."
   — Split: the **standards' nonce rules** are **EXTERNAL-FACT answered via Perplexity**; the **adopted rule for this envelope** is **REQUIRES MAINTAINER DECISION**:
   - RFC 8439 ChaCha20-Poly1305: the nonce must be unique for every invocation under the same key (a repeat reuses both the keystream and the one-time Poly1305 key); the nonce MUST NOT be randomly generated; counters and other guaranteed-unique schemes are explicitly accepted. For multiple senders sharing a key, partition the nonce space (e.g. distinct prefix per sender, counter in the remaining bits).
   - A counter/message-index pattern is accepted for both schemes provided it cannot repeat under the same key; account for restarts, concurrent senders, and wraparound.
   - XChaCha20-Poly1305 (192-bit nonce): the draft specification permits secure random 192-bit nonces, estimating ~50% collision chance only near 2^96 messages under one key, with 2^80 messages as the ~2^-32 collision threshold; randomness does not remove the per-key uniqueness requirement in practice.
   - Citations: RFC 8439 (rfc-editor.org), draft-irtf-cfrg-xchacha, doc.libsodium.org AEAD pages.