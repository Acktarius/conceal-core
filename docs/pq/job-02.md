# Job 02 — AU-1. ML-DSA release signing and host keys

**Source:** docs/pq/roadmap.md § AU-1. Confidence: not scored. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

The following qwen4 findings were merged after an adversarial Perplexity review of the key claims. Existing Perplexity-pass content above is preserved unchanged; corrections and qwen4 verdicts are recorded here.

**1. Key custody / CI key-handling — REQUIRES MAINTAINER DECISION: AGREE.** No DEC in `docs/DECISIONS.md` covers release-signing key custody (searched for signing/key-handling/custody/HSM terms; the only signature-related DECs are DEC-0011 ring-signature buffers and DEC-0012 DNS checkpoint TXT); the PQ docs themselves mark it as an open TODO (`docs/pq/formulaes.md:64`, `docs/pq/confidence.md:82`). The proposed rule "signing key stays off CI runners until a key-handling decision exists" is a proposal, not a decision (`docs/pq/roadmap.md:124`). Custody, storage location, and the CI policy are maintainer decisions; not invented here.

**2. Stopgap P-384 vs RSA-3072 — REQUIRES MAINTAINER DECISION (the choice): AGREE with corrections.** The choice is a maintainer decision; both options are allowed by the track rules (`docs/pq/roadmap.md:23-24`, status note `:58`) and no DEC picks one. Verified EXTERNAL-FACT facts:
   - Strength mapping (NIST SP 800-57 Pt 1 Rev 5, Table 2): RSA-3072 → 128-bit strength; ECC 384–511 bits → 192-bit strength; 128-bit security corresponds to the 256–383-bit ECC band (P-256), so P-384 is **not** strength-equivalent to RSA-3072. AGREE.
   - Sizes: raw P-384 signature 96 B (DER ~101–104 B, "typically ~102" fair); P-384 public key 97 B uncompressed / 49 B compressed; RSA-3072 signature 384 B (modulus 384 B). AGREE.
   - Speed: general pattern P-384 signs faster / RSA-3072 verifies faster — AGREE, but benchmark-specific (one OpenSSL 3.5.9 run: P-384 5,843 sig/s vs RSA-3072 1,610 sig/s; verify 2,467 vs 34,065 sig/s; another run: P-384 153 µs sign / 455 µs verify vs RSA-3072 2.6 ms sign / 84 µs verify). Not a fixed constant.
   - NIST SP 800-131A Rev. 2, Table 2: RSA modulus len(n) ≥ 2048 and ECDSA order len(n) ≥ 224 are Acceptable for both generation and verification — both stopgaps clear the minimum. AGREE.
   - **OpenSSH side — DISAGREE on one fact.** The job file / Perplexity pass imply OpenSSH has no ML-DSA signature keys. OpenSSH 10.6 enables the hybrid `ssh-mldsa44-ed25519` signature scheme (ML-DSA-44 + Ed25519), so "no ML-DSA keys" is outdated as a description of current releases — but the PQ page's signature statement is itself stale ("OpenSSH will add support for post-quantum signature algorithms in the future") and mainline OpenSSH still has no standalone ML-DSA or SLH-DSA support. The stopgap shape (`ecdsa-sha2-nistp384` or RSA-3072) remains valid for host/user keys.
   - `draft-cheneau-csi-ecc-sig-agility-02` exists (datatracker.ietf.org/doc/draft-cheneau-csi-ecc-sig-agility) but is expired and scoped to ECC in CGA/SEND — a thin citation for this decision. The NIST citations carry the weight; downweight or drop the IETF draft.

**3. Signed flow scope — REQUIRES MAINTAINER DECISION: AGREE.** The question's premise is fully confirmed in the tree. Verified INTERNAL facts:
   - SHA256SUMS-writing flows: Debian (`.github/workflows/debian.yml:106-111`, `:179-181`, `:219-223`), Arch Linux (`.github/workflows/archlinux.yml:101-107`, `:171-173`, `:207-211`), PPA source (`.github/workflows/ppa-source.yml:160`).
   - Hash-in-body-only flows: macOS (`.github/workflows/macOS.yml:63,77`), Ubuntu 22.04 (`ubuntu22.yml:40`), Ubuntu 24.04 (`ubuntu24.yml:40,54`), Ubuntu 26.04 (`ubuntu26.yml:40`), Windows (`windows.yml:50,66`). None produce a `SHA256SUMS` asset.
   - No signing anywhere today: no gpg/cosign/sigstore/ML-DSA step in any workflow; the only "sign" hits are the ad-hoc macOS `codesign --force --sign -` (Apple Silicon leg only; Intel leg sets `codesign: "false"`, macOS.yml:21,55) and the PPA package being explicitly unsigned (`ppa-source.yml:116,144-149`).
   - Roadmap code facts accurate: `roadmap.md:101` ("Releases ship `SHA256SUMS` only. macOS uses ad-hoc `codesign --sign -`"), `roadmap.md:98` (OpenSSL linked only through libunbound, unpinned, absent on Visual Studio — confirmed in `cmake/Unbound.cmake:5,117-118,126`; OpenSSL linked only inside the libunbound static-build path at `:229-234`; libunbound itself is pinned 1.22.0 + SHA256 at `Unbound.cmake:7-8`).
   - §6.5 lists signed releases with no phase holding it: `roadmap.md:123` + plan §6.5 borrow column (`02_CCX-PQ-002...md:191-196`).
   Which flows get signatures and what the signature covers on hash-only flows is a project-internal release policy — maintainer decision.

**4. Verify command + clean machine — SPLIT: AGREE.**
   - Verify command (EXTERNAL-FACT): `openssl pkeyutl -verify -pubin -inkey <pub> -in <file> -sigfile <sig>` — correct; `-pubin` needed when the file holds only a public key (omit it with a private-key file). ML-DSA verifies the raw message — do not pre-hash or pass `-digest` ("ML-DSA algorithms ... support signing and verification of 'raw' messages"; `-digest` not supported). Alternative: `openssl dgst -verify <pub> -signature <sig> <file>` — correct, digest must be NULL. Context string: `-pkeyopt context-string:...` only if a context string was used at signing (same value required). OpenSSL 3.5 ML-DSA-44/65/87 in default and FIPS providers. All AGREE (docs.openssl.org/3.5 man pages + Perplexity).
   - Clean-machine choice (REQUIRES MAINTAINER DECISION): no signature-verify command is documented today (only integrity `sha256sum -c SHA256SUMS`, `docs/packaging.md:358-365`, `:479`). The done-when (`roadmap.md:125`) requires "a documented verify command works on a clean machine". Repo clean-machine patterns a maintainer could reuse: fresh pinned containers per release (`archlinux/archlinux:base`, `ubuntu:22.04/24.04/26.04` by digest, `docs/packaging.md:389-404`) and named developer-test machines (Arch x86_64, Omarchy, Ubuntu 22.04/24.04/26.04 x86_64, `docs/packaging.md:468-476`) — but which clean machine verifies the signature is a maintainer decision. Note: the OpenSSL 3.5 ML-DSA verify command requires a machine with OpenSSL 3.5+ (or the FIPS provider), so a clean machine whose OpenSSL predates 3.5 would not be a valid verifier.

**Flagged items / working assumptions — verified verbatim.**
   - "none if Ed25519 host keys are retired" (job-02.md:15, source `roadmap.md:126`): INTERNAL + REQUIRES MAINTAINER DECISION. Not met today — no Ed25519-retirement decision exists in `docs/DECISIONS.md`, and no SSH host-key documentation exists in the repo (searched `docs/`; only packaging install steps). The flag stands as "Ed25519 host keys in use / undecided"; retiring is a maintainer decision.
   - "No constraint (working assumption) line for this job" (job-02.md:15): verified true — only P1-1, P2-1c, P2-3 carry a "Constraint (working assumption)" line in the roadmap (`roadmap.md:190`, `:292`, `:386`); AU-1 has none.
   - Job-file line citations (lines 9, 12, 15 cite roadmap lines 53, 98, 101, 123, 125, 126) — all verified at exactly those lines: 53 ("KX-1 and AU-1 are not among the §11 jobs and are not scored"), 98, 101, 123 ("Intent"), 125 ("Done when"), 126 ("Flags").

**Items not fully verified / still open:**
   - FIPS 204 Table 2 exact bytes (ML-DSA-65 sig 3,309 B / pk 1,952 B) — not re-fetched; relied on three in-repo verifications (`formulaes.md:60`, `confidence.md:80`, `review-final.md:146` F-7) plus the OpenSSL "~2.5K–4.5K" range. Low risk.
   - P-384 DER signature "typically ~102 B" — measured sources give 101–104 B; fair typical, not a fixed constant.
   - Stopgap choice (P-384 vs RSA-3072), signed-flow scope and what the signature covers, clean-machine choice — REQUIRES MAINTAINER DECISION, still open.
