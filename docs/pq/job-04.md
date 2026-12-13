# Job 04 — P0-2. PQ message envelope

**Source:** docs/pq/roadmap.md § P0-2. Confidence: 30. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

The following qwen4 findings were merged after an adversarial Perplexity review of the key claims. Existing Perplexity-pass content above is preserved unchanged; corrections and qwen4 verdicts are recorded here.

**1. DEC-PQ-0002/0003 acceptance — REQUIRES MAINTAINER DECISION: AGREE.** DEC-PQ-0002/0003 are both in status Proposed (DECISIONS.md:59, DECISIONS.md:107; roadmap.md:151-154). qwen4 confirmed acceptance is undecided and remains maintainer's call; internal governance, never web-answerable.

**2. AEAD choice (XChaCha20-Poly1305 vs ChaCha20-Poly1305) — split; AGREE with corrections.** Choice maintainer / facts external.
   - XChaCha20-Poly1305: 192-bit (24-byte) nonce; the draft (draft-irtf-cfrg-xchacha) permits **secure random nonces**, estimating ~50% collision near **2^96** messages and a **2^-32 collision threshold at 2^80** messages per key (draft-irtf-cfrg-xchacha/02, datatracker.ietf.org). It is an **expired Internet-Draft, never an RFC** (expired 2020-07-13; latest -03 archived, no intended RFC status). Random nonces do **not** waive the per-key uniqueness requirement in practice — the draft relies on collision probability, and the per-key uniqueness obligation still stands. It is **not** a built-in OpenSSL AEAD: the OpenSSL 3.5 `EVP_CIPHER-CHACHA` man page lists only **ChaCha20** and **ChaCha20-Poly1305** in the default provider (docs.openssl.org/3.0/man7/EVP_CIPHER-CHACHA).
   - ChaCha20-Poly1305 (RFC 8439): 96-bit (12-byte) nonce; available in OpenSSL; RFC 8439 §2.3: nonce **MUST not be repeated for the same key**; §2.7: nonce **MUST be unique for each invocation under the same key and MUST NOT be randomly generated** (counters/LFSR accepted); §2.8: counter/LFSRs/encrypting counter acceptable; uniqueness explicitly called "the most important security consideration". No tension between §2.7 (rejects random nonces) and §2.8 (accepts unique schemes): §2.8 accepts pseudorandom-unique schemes, not random nonces.
   - qwen4's claim "randomness does not remove the per-key uniqueness requirement" — softened: the draft explicitly allows random 192-bit nonces; the honest reading is that randomness lowers collision risk but does not remove the requirement, and a random-nonce scheme is not RFC-specified.

**3. Extra tag number — REQUIRES MAINTAINER DECISION: AGREE.** Registry is internal (`src/CryptoNoteCore/TransactionExtra.h:21-26`; `TX_EXTRA_MESSAGE_TAG` 0x04 at :25; 0x00-0x05 all defined; no next-free tag recorded; switch has no default case at `TransactionExtra.cpp:42-112`). No external source can allocate a tag; qwen4's classification AGREE.

**4. Combiner scope (ML-KEM alone vs full combiner) — REQUIRES MAINTAINER DECISION: AGREE.** Tied to DEC-PQ-0002/0003 (Q1) and the flags line (HQC and X25519 if the full combiner is used, roadmap.md:152). qwen4 AGREE.

**5. Key-schedule context binding — split; AGREE with corrections.** Choice maintainer / published-construction fact external.
   - **RFC 9180 (HPKE)** — AGREE on the mechanism, corrected on wording: key schedule computes `psk_id_hash` (labeled extract) and `info_hash` (labeled extract of the caller-supplied `info`); `key_schedule_context = concat(mode, psk_id_hash, info_hash)` — the PSK is mixed separately with `shared_secret` in the `secret` extraction, not part of `key_schedule_context`. The exact wording for `info` is **"Application-supplied information (optional; default value \"\")."** (rfc-editor.org/info/rfc9180). The caller must define and consistently encode what `info` represents; no auto sender/recipient binding — encoding is maintainer's choice.
   - **RFC 5869 (HKDF)** — AGREE on wording: `info` is **"optional context and application specific information (can be a zero-length string)"** (rfc-editor.org/info/rfc5869). RFC 5869 defines the mechanism, not a standard field layout.
   - AAD authenticated with ciphertext but does **not** enter the key schedule (RFC 9180) — AGREE.
   - **Key commitment — DISAGREE on citation.** The Perplexity pass cited RFC 10032 as the "key commitment" reference, noting HKDF `info` as an alternative way to feed context into derivation. Perplexity confirms RFC 10032 is "The AEGIS Authenticated Encryption Algorithms" (informational RFC, Sept 2026, F. Denis & S. Lucas); it discusses key commitment in its security section (suggesting HKDF as one way to derive a key from associated data) but does **not** define key schedules for key transport. The citation must not be cited as a general key-schedule standard; key commitment should be presented as a separate property, with AEGIS as the cited discussion, or dropped.
   - qwen4 confirms AAD does not enter the key schedule; AGREE.

**6. Nonce rule — split; AGREE with corrections.** Standards fact external / adopted rule maintainer.
   - RFC 8439: nonce must be unique for each invocation under the same key; **MUST NOT be randomly generated**; counters/LFSRs/encrypting counter accepted; multiple senders sharing a key must partition the nonce space (distinct prefix per sender, counter in remaining bits). AGREE.
   - Counter/message-index pattern accepted for both schemes provided it cannot repeat under the same key; account for restarts, concurrent senders, wraparound — AGREE.
   - XChaCha20-Poly1305: draft permits secure random 192-bit nonces with ~50% collision near 2^96 messages and 2^-32 at 2^80; randomness does not remove the per-key uniqueness requirement in practice — AGREE, softened per Q2 above.
   - Adoption rule (which rule the envelope adopts) — REQUIRES MAINTAINER DECISION; qwen4 AGREE.

**Items not verified / still open:**
- RFC 9180/5869 field definitions — verified against Perplexity (wording confirmed).
- AEGIS RFC 10032 — citation softened (see Q5 correction).
- The next free extra tag number — REQUIRES MAINTAINER DECISION (registry internal).
- Combiner scope, DEC acceptance, AEAD choice, nonce-rule adoption — all REQUIRES MAINTAINER DECISION (internal).
- Nonce rule adoption — REQUIRES MAINTAINER DECISION.
