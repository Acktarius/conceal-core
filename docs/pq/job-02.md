# Job 02 — AU-1. ML-DSA release signing and host keys

**Source:** docs/pq/roadmap.md § AU-1. Confidence: not scored. Fork: no.

## Task to accomplish
Prove release origin, not only integrity. §6.5 lists signed releases; no phase holds it (roadmap line 123). Proposed approach: sign `SHA256SUMS` with an ML-DSA-65 key using OpenSSL 3.5 or later, as a detached signature published beside it. Add a P-384 or RSA-3072 detached signature as the stopgap for verifiers without ML-DSA. SSH host and user keys: OpenSSH has no ML-DSA keys, so use `ecdsa-sha2-nistp384` or RSA-3072 as the stopgap. The signing key stays off CI runners until a key-handling decision exists. Status-table note: "P-384 or RSA-3072 stopgap" (phase: infra).

## Current state (Today)
The roadmap gives AU-1 no explicit "Today" section. Relevant facts from the roadmap's "Code facts the jobs depend on" section: releases ship `SHA256SUMS` only, and macOS uses ad-hoc `codesign --sign -` (line 101); OpenSSL is linked only through libunbound, unpinned, and is absent on Visual Studio builds (line 98). AU-1 is not among the §11 jobs and is not scored; it comes from the assessment's recommendation to add an authentication track (line 53).

## How to reach 88
Not scored — AU-1 has no 88 bar and no "To reach 88" list. The roadmap states the Done-when criteria instead (line 125): a tag's release carries both signatures and a documented verify command works on a clean machine.

## Flags & constraints
Flags: none if Ed25519 host keys are retired (line 126). No constraint (working assumption) line for this job.

## Open questions (gap)
1. Who holds the ML-DSA-65 signing key, where does it live, and what key-handling decision allows or forbids CI use?
2. Which stopgap, P-384 or RSA-3072, for release signatures and for SSH host keys?
3. Which release flows are signed? The Debian, Arch Linux and PPA source workflows write a `SHA256SUMS` file. The macOS, Ubuntu 22/24/26 and Windows workflows only print a SHA-256 hash in the release text. What does the signature cover there?
4. Which verify command is documented, and on which clean machine is it checked?

## Status
Not scored. The gap is the four open questions above: key custody and the CI key-handling decision, the stopgap choice (P-384 vs RSA-3072), which release flows are signed and what the signature covers there, and the documented verify command. Status: gap described; Perplexity pass recorded (see Answers section). Answers marked MAINTAINER-DECISION need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "Who holds the ML-DSA-65 signing key, where does it live, and what key-handling decision allows or forbids CI use?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** Key custody, storage location, and the CI key-handling policy are internal governance decisions with no web-answerable component.

2. "Which stopgap, P-384 or RSA-3072, for release signatures and for SSH host keys?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity** (the choice itself is a maintainer decision). Perplexity supplied the following comparison facts to inform it:
   - NIST SP 800-57 strength mapping: RSA-3072 ≈ 128-bit strength; ECDSA P-384 ≈ 192-bit strength. P-384 is **not** strength-equivalent to RSA-3072 (RSA-3072's curve equivalent is P-256, not P-384).
   - Signature size: P-384 raw 96 bytes (DER typically ~102 bytes); RSA-3072 384 bytes. Public key: P-384 97 bytes uncompressed / 49 compressed; RSA-3072 384-byte modulus plus exponent.
   - Speed: P-384 generally signs faster; RSA-3072 generally verifies faster. For a small, once-signed checksum file these differences are unlikely to dominate.
   - NIST SP 800-131A Rev. 2 lists both RSA ≥ 2048-bit and ECDSA curves with order ≥ 224 bits as acceptable, so both meet the minimum threshold.
   - Perplexity's practical guidance: prefer P-384 for compact signatures/keys and stronger classical security; prefer RSA-3072 for RSA-only tooling compatibility or faster verification; use a standard signature container since ECDSA byte length depends on encoding.
   - Citations: NIST SP 800-131A Rev. 2 (nvlpubs.nist.gov), IETF draft-cheneau-csi-ecc-sig-agility-02, plus vendor/education sources listed by Perplexity.

3. "Which release flows are signed? The Debian, Arch Linux and PPA source workflows write a `SHA256SUMS` file. The macOS, Ubuntu 22/24/26 and Windows workflows only print a SHA-256 hash in the release text. What does the signature cover there?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** This concerns the project's own release workflows and what the signature is defined to cover; there is no external standard that decides it.

4. "Which verify command is documented, and on which clean machine is it checked?"
   — Split: the **verify command** is an **EXTERNAL-FACT answered via Perplexity**; the **clean-machine choice** is a **REQUIRES MAINTAINER DECISION**.
   - Perplexity reports for OpenSSL 3.5+ ML-DSA (FIPS 204) detached verification:
     - `openssl pkeyutl -verify -pubin -inkey mldsa65-public.pem -in file.bin -sigfile file.sig` (omit `-pubin` if the key file holds a private key); add `-pkeyopt context-string:...` only if a context string was used when signing.
     - ML-DSA `pkeyutl` verifies the raw message — do **not** pre-hash the file or pass `-digest`.
     - Alternative: `openssl dgst -verify mldsa65-public.pem -signature file.sig file.bin` (again, no digest option; ML-DSA is one-shot).
     - OpenSSL 3.5 supports ML-DSA-44/65/87 key generation, signing and verification in the built-in default provider and also in the FIPS provider, so no extra provider/software is required.
   - Citations: docs.openssl.org 3.5 man pages (`openssl-pkeyutl`, `openssl-dgst`, `EVP_PKEY-ML-DSA`, `EVP_SIGNATURE-ML-DSA`), OpenSSL 3.5 release announcement.