# Job 15 — P2-1d. Keys from the same 25-word seed

**Source:** docs/pq/roadmap.md § P2-1d. Confidence: 55. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Read-only qwen4 verification (`llamacpp/qwen4-35b-a3b-hermes` via opencode_2) of the Perplexity pass and the open questions above. Verdicts: AGREE / DISAGREE / UNVERIFIED, with citations. REQUIRES MAINTAINER DECISION items are left unanswered as facts.

#### Current state (Today) — verification

- "The seed is the spend secret." — AGREE. The 25-word mnemonic decodes directly to the spend secret key with no KDF (src/Mnemonics/Mnemonics.cpp:33-106 — word-index decode, std::copy into SecretKey, lines 100-105); wallet path: private_spend_key = mnemonics::mnemonicToPrivateKey(...) (src/ConcealWallet/ConcealWallet.cpp:591-602); view secret = Keccak of spend secret (src/CryptoNoteCore/Account.cpp:22-26). Matches confidence.md:232.
- "The spend public key is in every published address." — AGREE. Address struct holds spendPublicKey + viewPublicKey (include/CryptoNote.h:80-81); generate() fills m_keys.address.spendPublicKey (src/CryptoNoteCore/Account.cpp:28-32); spend public key used in output/address handling (src/CryptoNoteCore/CryptoNoteFormatUtils.cpp:56,434).
- "…a discrete-log attacker recovers the seed and every PQ key derived from it." — AGREE as a conditional inference. Logically valid given the job's premise: seed = spend secret (verified), so a DL solve yields the seed, and any deterministic PQ derivation from the seed is reproducible by anyone holding the seed. Faithful restatement of roadmap.md:305 and confidence.md:228; correctly framed as threat statement, not repo fact.
- Implied: no PQ derivation exists yet — AGREE. No ML-KEM/ML-DSA/SHAKE256/domain-label code anywhere in src/ (grep: zero matches); no PQ crypto library linked.

#### Q1 — Old seed or new seed (DEC)?

**AGREE — correctly REQUIRES MAINTAINER DECISION, left unanswered.** Roadmap proposes fresh seed by default with same-seed derivation for migration only (roadmap.md:306); proposal is not decision. No accepted DEC exists: DECISIONS.md:7 — "Every entry below is **Proposed**. None is accepted." No DEC-PQ entry covers old-vs-new seed; confidence.md:228 lists "DEC on old seed vs new seed" as still to provide. Correctly maintainer-only.

#### Q2 — Which domain label and output length?

**AGREE**, with a narrowing note on the algorithm numbers:

- **FIPS 203 ML-KEM.KeyGen_internal(d, z): d and z each 32 bytes → 64 bytes combined.** Sources: IETF 121 PQUIP slides ("ML-KEM.KeyGen_internal(d, z) ← 2x32 bytes = 64 bytes of seed") and NIST SP 800-227 workshop deck (2025, quoting FIPS 203 §3.3); corroborated by pqc-forum thread (S. Mueller) and OpenSSL EVP_PKEY-ML-KEM(7): `OSSL_PKEY_PARAM_ML_KEM_SEED` = "64-byte random value (seed), which is the concatenation of the 32-byte d and z parameters described in FIPS 203". PERPLEXITY CORRECTION: KeyGen_internal is **Algorithm 16**, not Algorithm 19 (Algorithm 19 is the outer ML-KEM.KeyGen). job-15 cites no algorithm numbers — nothing to correct in the file; any future edit should use Algorithm 16 / FIPS 204 Algorithm 6.
- **FIPS 203 public ML-KEM.KeyGen() takes no explicit input** (samples d, z from an approved RBG internally) — per IETF/NIST decks.
- **FIPS 204 ξ is 32 bytes; ML-DSA.KeyGen_internal(ξ)** — IETF 121 slides, draft-connolly-cfrg-ml-dsa-security-considerations-02 §2.1, FIPS 204 Table 2 via safecipher.co.uk, OpenSSL 3.5 man page. PERPLEXITY CORRECTION: ML-DSA.KeyGen_internal is **Algorithm 6**.
- "64 vs 32 bytes … supports one domain label per scheme" — an inference; the answer frames it as support, not requirement — acceptable. FIPS 203/204 prescribe no domain label at all; label/length choice is genuinely design-side (formulaes.md:297 carries [TODO] for exact label/length).

#### Q3 — Fallback if no pinned library exposes FIPS 204 seeded key generation?

**AGREE.**
- **liboqs has no seeded signature keygen:** sig.h doxygen function list (current main, fetched 2026-12-12) contains OQS_SIG_keypair() and no OQS_SIG_keypair_derand; the derand keypair API exists only in kem.h (OQS_KEM_keypair_derand). Confirmed verbatim — "the derandomized keypair API is for KEMs, not signatures".
- **OpenSSL 3.5+ exposes deterministic ML-DSA keygen:** OpenSSL 3.5 docs, EVP_PKEY-ML-DSA(7), "Keygen Parameters": `"seed"` (OSSL_PKEY_PARAM_ML_DSA_SEED) — "The length of the value supplied must be **32 bytes**. When this value is not supplied the seed is generated randomly using a **DRBG**." HISTORY: "This functionality was added in OpenSSL 3.5." Verbatim match to the recorded answer.
- **Caveat (not a disagreement):** no library is pinned in this repo (see §4) — "the pinned library" is hypothetical; the doxygen checked is liboqs main, not a release. Job-15 discloses this; the recorded answer stands.

#### Q4 — What seed length does liboqs OQS_KEM_keypair_derand take in the pinned release?

**AGREE, with one caveat.**
- **API states no length:** kem_8h.html documents OQS_KEM_keypair_derand(kem, public_key, secret_key, seed) with seed = "The input randomness represented as a byte string" — no length in the signature. Confirmed verbatim.
- **64-byte ML-KEM seed is the FIPS 203 fact** (d||z, 32 B each), per above; OpenSSL EVP_PKEY-ML-KEM(7) confirms 64-byte seed = concatenation of 32-byte d and z. liboqs ML-KEM implementation likewise uses a 64-byte derand seed (DeepWiki; liboqs GitHub issue #1985, Nov 2024).
- **Caveat:** the "in the pinned release" part is UNVERIFIED by construction — no pinned release exists in the repo; roadmap.md:28-37 lists OpenSSL 3.5.0 and liboqs 0.16.0/0.17.0 as candidates, not pins. DEC-PQ-0002 says "Exact versions pinned in the PR that adds them" (DECISIONS.md:75) — the recorded answer's note matches.

#### Q5 — Is HQC kept?

**AGREE — correctly REQUIRES MAINTAINER DECISION, left unanswered.** DEC-PQ-0002 Status: Proposed (DECISIONS.md:59); gate wording: "HQC-128 is the second family while FC14 stands. It is enabled only after FIPS 207 is published, or after a separate entry accepts the pre-standard specification" (DECISIONS.md:72). No entry is accepted (DECISIONS.md:7). Correctly maintainer-only.

#### Other premise checks

- **Header** (job-15.md:3): "Confidence: 55. Fork: no." — matches roadmap table row (roadmap.md:71). AGREE.
- **Task text** (job-15.md:6): matches roadmap.md:304-306 and plan doc. "Fresh-seed sweep recommended after migration" appears verbatim at CCX-PQ-002:210. AGREE, with citation-format note: there is **no subsection numbered §7.1.7** in CCX-PQ-002 — §7.1 is "Components" (plan doc:202) and the keys text is **item 7 of that list** (plan doc:210); "§7.1.7" is shorthand for §7.1 item 7; the cited content is exactly right. Same shorthand at roadmap.md:304.
- **"How to reach 88"** (job-15.md:12-15): matches roadmap.md:307 (ML-KEM + ML-DSA + HQC-if-kept deterministic keygen; domain-separation spec with vectors; DEC on old-vs-new seed). AGREE.
- **"Flags & constraints"** (job-15.md:18): the P2-1d section (roadmap.md:302-313) has neither a Flags line nor a Constraint line while other sections do (roadmap.md:114, 126, 139, 152, 190, 219, 276, 292, 348, 361, 386). AGREE.
- **Status/legend** (job-15.md:28,32): legend (a)/(b)/(c) applied consistently across answers 1-5; Q1/Q5 pure (b), Q2/Q3 split or (a)+design-note, Q4 (a) with the pin caveat. AGREE.
- **Q4's parenthetical** "(DEC-PQ-0002 pins exact versions in the adding PR)" — matches DECISIONS.md:75. AGREE.

#### Items not verified / still open

1. **Release-specific liboqs behavior (Q4):** UNVERIFIED — no pinned release exists; the doxygen consulted is liboqs main (unversioned). To be re-checked against the actual pinned header when the library PR lands (matches standing TODO at confidence.md:230 and formulaes.md:300).
2. **§7.1.7 numbering:** no literal subsection 7.1.7 exists in CCX-PQ-002; it is item 7 of §7.1. Content verified; notation only (roadmap.md:304 uses the same shorthand).
3. **Algorithm numbers:** secondary sources disagree (Grokipedia: KeyGen = Algorithm 19; OpenSSL man page / Perplexity: KeyGen_internal = Algorithm 16; pqc-forum: Algorithm 19). job-15 cites no algorithm numbers — nothing to correct; any future edit should avoid numbering until checked against the PDF.
4. **confidence.md:230's "ML-KEM only" derand claim** — not re-verified here (out of job-15's scope); job-15 does not make that claim.
5. **FIPS PDFs not fetched directly** (harness rejects PDF content type); the 64-byte d||z and 32-byte ξ facts rest on NIST/IETF presentation material, IETF drafts, and OpenSSL docs quoting the standards — all agree; no contradiction found.
6. **Maintainer-only items, deliberately left unanswered as facts:** Q1 (old vs new seed), Q2's label/length design choice, Q3's fallback selection, Q5 (HQC kept?). These stay with the maintainer.

#### Perplexity audit findings

Sequential Perplexity (2026-12-12) adversarial pass: (1) **Algorithm number correction** — FIPS 203 ML-KEM.KeyGen_internal is **Algorithm 16**, NOT Algorithm 19 (Algorithm 19 is the outer ML-KEM.KeyGen); FIPS 204 KeyGen_internal is **Algorithm 6**. (2) **liboqs signatures have no derand keypair** — SUPPORTED, with scope note: kem.h declaration does not specify seed length. (3) OpenSSL 3.5 ML-DSA 32-byte seed parameter + 3.5 addition — SUPPORTED. (4) OpenSSL 3.5 ML-KEM 64-byte seed — SUPPORTED. (5) AES-256/domain-separation/CCX-PQ-002 sweep details — NOT VERIFIABLE from search results; verified directly in-repo (plan doc:210, item 7 of §7.1). (6) No ML-KEM/ML-DSA/SHAKE256 code in repo — NOT VERIFIABLE from search results; verified by qwen4's own grep (zero matches).

#### Suggested corrections

- Job text unchanged (accurate); no edits made.
- Recommended wording for any future edit: "FIPS 203 algorithm 16 (KeyGen_internal), FIPS 204 algorithm 6 (KeyGen_internal), 64-byte ML-KEM seed (d||z), 32-byte ML-DSA seed (ξ)" — not present in the file; no change applied.

**Bottom line:** no DISAGREE verdicts. All five recorded answers and both "Current state" claims are accurate and appropriately hedged; the (a)/(b) classifications are correct; every REQUIRES-MAINTAINER-DECISION item is correctly left unanswered. Soft spots: the "§7.1.7" shorthand (content correct, numbering non-literal) and the unavoidable UNVERIFIED status of "the pinned release" until a library pin exists — which job-15 itself discloses.
