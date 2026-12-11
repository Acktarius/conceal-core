# Job 15 — P2-1d. Keys from the same 25-word seed

**Source:** docs/pq/roadmap.md § P2-1d. Confidence: 55. Fork: no.

## Task to accomplish
Derive new keys from the same seed by domain-separated hash derivation; a fresh-seed sweep is recommended after migration (CCX-PQ-002 §7.1.7). The roadmap proposes fresh seed by default for PQ notes. Same-seed derivation only for the migration action: SHAKE256 with a fixed domain label, feeding the deterministic key generation of FIPS 203 and FIPS 204 from the pinned library.

## Current state (Today)
- The seed is the spend secret.
- The spend public key is in every published address, so a discrete-log attacker recovers the seed and every PQ key derived from it.

## How to reach 88
- The pinned library's deterministic key generation verified for ML-KEM and ML-DSA (and HQC if kept).
- A domain-separation specification with vectors.
- A DEC on old seed against new seed.

## Flags & constraints
The roadmap lists no Flags line and no working-assumption constraint for P2-1d.

## Open questions (gap)
1. Old seed or new seed (DEC)?
2. Which domain label and output length? ML-KEM and ML-DSA take different seeds, so is there one label per scheme?
3. What is the fallback if no pinned library exposes FIPS 204 seeded key generation?
4. What seed length does liboqs `OQS_KEM_keypair_derand` take in the pinned release?
5. Is HQC kept?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Old seed or new seed (DEC)?" — (b) REQUIRES MAINTAINER DECISION. The roadmap proposes fresh seed by default for PQ notes with same-seed derivation only for the migration action; the old-vs-new choice is a DEC. Not answerable via Perplexity.

2. "Which domain label and output length? ML-KEM and ML-DSA take different seeds, so is there one label per scheme?" — split. Domain label and output length: (b) REQUIRES MAINTAINER DECISION (design choice). Seed-length facts: (a) EXTERNAL-FACT, via Perplexity. FIPS 203's public ML-KEM.KeyGen() takes no explicit input; the internal KeyGen_internal(d, z) uses d and z, each 32 random bytes (combined 64 bytes). ML-DSA (FIPS 204) uses a 32-byte seed ξ. So ML-KEM and ML-DSA take different seed lengths (64 vs 32 bytes), which supports one domain label per scheme. Sources: nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.203.pdf; nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.204.pdf.

3. "What is the fallback if no pinned library exposes FIPS 204 seeded key generation?" — (a) EXTERNAL-FACT (library capability), via Perplexity, with the fallback selection noted as a design decision. liboqs does NOT expose seeded key generation for ML-DSA: its signature API provides OQS_SIG_keypair() but no OQS_SIG_keypair_derand() (the derandomized keypair API is for KEMs, not signatures). OpenSSL 3.5 and later DO support deterministic ML-DSA key generation via the 32-byte OSSL_PKEY_PARAM_ML_DSA_SEED parameter (a DRBG generates the seed if omitted). Sources: openquantumsafe.org/liboqs/api/doxygen/sig_8h.html; docs.openssl.org/3.5/man7/EVP_PKEY-ML-DSA/. Which fallback to adopt remains a design decision.

4. "What seed length does liboqs `OQS_KEM_keypair_derand` take in the pinned release?" — (a) EXTERNAL-FACT, via Perplexity. For ML-KEM, the deterministic seed corresponds to the 64-byte concatenation d || z (32 bytes each, per FIPS 203); the liboqs API declaration identifies the seed pointer but does not state its length in the signature. Source: openquantumsafe.org/liboqs/api/doxygen/kem_8h.html. Note: which liboqs release is "pinned" is a project choice (DEC-PQ-0002 pins exact versions in the adding PR); the 64-byte ML-KEM seed length is the FIPS 203 fact.

5. "Is HQC kept?" — (b) REQUIRES MAINTAINER DECISION. Depends on DEC-PQ-0002 (Proposed), which keeps HQC-128 only after FIPS 207 is published or a separate entry accepts the pre-standard specification. Not answerable via Perplexity.
