# Job 09 — P1-3. Seed-proof cost

**Source:** docs/pq/roadmap.md § P1-3. Confidence: 30. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Build a hash-based ZK proof of the seed derivation "including one Ed25519 scalar multiplication" (CCX-PQ-002 §10.2). The roadmap notes the real statement is larger than §10.2 says, and proposes: write the full statement (public inputs, witness, constraints) as a short doc under `docs/pq/`, implement it in the P1-1 harness, and measure early. Treat it as a late-recovery path, not the main migration route.

## Current state (Today)
The real statement is larger than §10.2 says:
- View secret `a = reduce(keccak(b))`.
- Derivation `8·a·R` (variable base).
- `Hs(derivation, index)`.
- Check `P = Hs·G + b·G`.
- Key image `(Hs + b)·hash_to_ec(P)`.

That is at least two variable-base and one fixed-base multiplication, a hash-to-curve map, and several Keccak calls. F-1 shows a discrete-log attacker spends without any seed proof.

## How to reach 88
- A reviewed statement.
- A decision on whether the legacy key image is in it.
- In-circuit Keccak and Ed25519 cost on the chosen stack.
- Prover time on target devices.
- The F-1 contingency written.

## Flags & constraints
Flags: Ed25519 (proven inside the circuit; legacy relation only). The roadmap lists no working-assumption constraint for P1-3.

## Open questions (gap)
1. Is the legacy key image a public input, or excluded?
2. Which public inputs exactly: the transaction public key, the output index and its encoding?
3. Who reviews the written statement under `docs/pq/`?
4. What does the F-1 contingency say ([review-final.md](review-final.md) F-1)?
5. Is the circuit checked against reference vectors produced by the existing C++ derivation code?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Is the legacy key image a public input, or excluded?" — (b) REQUIRES MAINTAINER DECISION. A statement-design choice; roadmap P1-3 lists it as open and its "To reach 88" requires "a decision on whether the legacy key image is in it." Not answerable via Perplexity.

2. "Which public inputs exactly: the transaction public key, the output index and its encoding?" — (b) REQUIRES MAINTAINER DECISION. Statement-design choice; the encoding of the output index is project-specific. Not answerable via Perplexity.

3. "Who reviews the written statement under `docs/pq/`?" — (b) REQUIRES MAINTAINER DECISION. Reviewer assignment is a process decision. Not answerable via Perplexity.

4. "What does the F-1 contingency say ([review-final.md](review-final.md) F-1)?" — (c) INTERNAL, answered from review-final.md §F-1. F-1: a discrete-log attacker spends legacy outputs using the published one-time public key and the key image `x·Hp(P)`; they need neither the seed, a published address, nor a forged seed proof, and the STARK's soundness is the hash proof, not curve hardness. After a public break every unmigrated output is in a race between owner and attacker; pulling the sunset forward stops honest ring-signature spends but does not claw back outputs an attacker already spent. The seed proof helps a late owner only while the one-time key has not been extracted. The plan needs a short contingency: what owners can do between a credible break and the sunset; the expected share of unmigrated supply; and the stranded-funds rule for outputs an attacker spends first. Phase 1 gating on seed-proof cost does not answer F-1.

5. "Is the circuit checked against reference vectors produced by the existing C++ derivation code?" — (b) REQUIRES MAINTAINER DECISION (process choice). Perplexity context: RFC 8032 §7.1 publishes Ed25519 test vectors covering 32-byte-seed-to-public-key derivation and 64-byte signatures (end-to-end vectors, not standalone scalar-multiplication results); Ed25519ctx and Ed25519ph have separate vectors. Source: rfc-editor.org/rfc/rfc8032.html. Whether the project cross-checks its circuit against vectors from its own C++ code is a process decision.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Preserved Perplexity pass content verbatim. The qwen4 pass below is an independent read-only verification of the Perplexity answers and the five open questions. Verdicts are AGREE/DISAGREE/UNVERIFIED with file:line citations. MAINTAINER-DECISION items remain flagged as maintainer decisions — no factual answer is asserted for them.

**Q1 — "Is the legacy key image a public input, or excluded?"** Classification (b) REQUIRES MAINTAINER DECISION — AGREE.
- No accepted decision governs it; all seven `DEC-PQ-XXXX` entries are Proposed (DECISIONS.md:7), and the only P1-3-related entry, DEC-PQ-0004 (sunset height / pull-forward, DECISIONS.md:146–151), does not touch statement design. The Perplexity answer's (b) mark and the roadmap's "To reach 88" requirement (decision on whether the legacy key image is in it) match the repo exactly.
- **Missed finding:** the repo docs already lean toward inclusion — the job's own Current state lists the key image as part of the statement (job-09.md:14), and confidence.md:161 requires "at least two variable-base and one fixed-base scalar multiplication" — the second variable-base multiplication *is* the key-image relation `(Hs+b)·hash_to_ec(P)`. The real open question is effectively "must the circuit *check* the key-image relation, or is it witness-only/out of scope," and existing docs presume it is in. Still a maintainer decision — flagged as such.

**Q2 — "Which public inputs exactly: the transaction public key, the output index and its encoding?"** Classification (b) — **SPLIT; the pass's single (b) mark is incorrect.**
- *Which inputs the statement takes* → REQUIRES MAINTAINER DECISION (design choice). The Perplexity answer is AGREE on this portion.
- *The output index's encoding* → INTERNAL (c), already answerable from code — the pass called it "project-specific" and left it open, which is incorrect. The index is serialized as a **varint** via `tools::write_varint` (crypto.cpp:119, buffer sized `(sizeof(size_t)*8+6)/7` at :115); `Hs = sc_reduce32(cn_fast_hash(derivation || varint(index)))` (crypto.cpp:112–122 + :60–64). The transaction public key `R` is an input by construction — `generate_key_derivation(key1=R, key2=a)` (crypto.cpp:97–110).
- Verdict: PARTIAL AGREE — AGREE that the design portion is (b); DISAGREE with treating the encoding sub-question as unanswerable.

**Q3 — "Who reviews the written statement under `docs/pq/`?"** Classification (b) REQUIRES MAINTAINER DECISION — AGREE.
- No reviewer is assigned anywhere in the repo docs; README.md:61 describes the review-file structure (review-final.md consolidating review-qwen/ink-1/ink-2/ink-3) but not a standing reviewer for statement docs. Not answerable via Perplexity; correct mark.
- No missed findings; minor note — the track's precedent is multi-reviewer consolidation (four independent reviews folded into review-final.md), which a maintainer could mirror for the statement doc — context, not a decision.

**Q4 — "What does the F-1 contingency say?"** Classification (c) INTERNAL — AGREE.
- review-final.md:72–80 F-1 summary is accurate: the key image `x · Hp(P)` at review-final.md:76 matches code `generate_key_image` = `sec · hash_to_ec(pub)` (crypto.cpp:481–488); "STARK's soundness is the hash proof, not curve hardness" matches review-final.md:76 and the F7/R14 consolidation at review-final.md:46 ("A STARK that checks an Ed25519 multiplication stays sound if the hash proof is sound. A curve break does not forge that proof."); the three contingency items (window actions, unmigrated share, stranded-funds rule for attacker-spent outputs; "Phase 1 gating does not answer F-1") match the final paragraph of F-1 (review-final.md:80) nearly verbatim.
- **Correction:** the answer cited `review-ink-2.md` in the task brief, but R14 (the seed-proof finding) lives in **review-ink-3.md:31**; review-ink-2.md contains no seed-proof/key-image/Ed25519 content (grep: zero matches). review-final.md:46 confirms R14 came from the ink reviews and was consolidated. readers should not cite review-ink-2.md. Adjacent: review-final.md:52 keeps FC18 ("only partly engineered") separate from F-1 at low–medium; the pass did not mention it, though it is adjacent to the contingency.

**Q5 — "Is the circuit checked against reference vectors produced by the existing C++ derivation code?"** Classification — the pass's (b) "process choice" mark is incomplete.
- **RFC 8032 external facts: VERIFIED — AGREE (with one nuance, see Perplexity audit findings below).** §7 preamble (p. 23): "Ed25519, Ed25519ctx, and Ed25519ph private and public keys are 32 octets; signatures are 64 octets." §7.1 (pp. 23–26) lists per-test `SECRET KEY` / `PUBLIC KEY` / `MESSAGE` / `SIGNATURE` test vectors; Ed25519ctx and Ed25519ph have separate sections (§7.2, §7.3; pp. 23–28).
- **Correction 1 — the repo already has the vectors the question asks about.** The pass missed that tests/crypto/tests.txt (~8 MB) contains deterministic reference vectors for the derivation chain, registered by CTest (tests/CMakeLists.txt:111: `add_test(CryptoTests crypto_tests .../crypto/tests.txt)`; dispatcher tests/crypto/main.cpp:101–193): `generate_key_derivation` ×272, `derive_public_key` ×288, `underive_public_key` ×288, `derive_secret_key` ×256, `generate_key_image` ×256, `hash_to_ec` ×256, `secret_key_to_public_key` ×272, plus signature/ring-signature vectors. So "reference vectors produced by the existing C++ derivation code" **exist today**; the only open part is whether P1-3 *must* reuse them (maintainer decision).
- **Correction 2 — RFC 8032 vectors cannot validate the repo's derivation chain.** RFC 8032 §5.1.5 key generation is SHA-512-based; the repo's is keccak + `sc_reduce32` (Account.cpp:22–26, crypto.cpp:74–80). The RFC vectors are relevant only to a generic Ed25519 gadget (the §10.2 "one Ed25519 scalar multiplication"), not to `a = reduce(keccak(b))` or the view/derivation path. The job's answer presents the RFC as context without this caveat.
- **Correction 3 — a real vector gap exists.** tests.txt has **no** `generate_keys_from_seed` and no keccak view-secret vectors (the command list contains neither; main.cpp has no such branch). The seed→view-secret step is exactly where a circuit is most likely to diverge, and it is the one step with no reference vectors. The statement doc should generate them.
- Minor: `generate_keys` vectors exist but the harness calls `crypto_ops::generate_keys`, which draws `random_scalar` under `setup_random()` seeding (main.cpp:37, :73–81) — whether that seeding is deterministic across builds was **not** verified; treat those vectors as seeding-dependent.

### Other premise checks
- Job-09 header (job-09.md:9–16) and :29–33 "Open questions" match roadmap.md:213–225 (P1-3, confidence 30) verbatim in substance; status table row and confidence score match confidence.md:29 and :157–163. ✓
- The job's five Current-state derivation claims were verified against code: `a = reduce(keccak(b))` (Account.cpp:22–26 generateViewFromSpend + crypto.cpp:74–80 generate_keys_from_seed); `8·a·R` variable base (crypto.cpp:97–110 ge_scalarmult then ge_mul8); `Hs(derivation, index)` (crypto.cpp:112–122, cn_fast_hash(derivation‖varint(index)) → sc_reduce32 at :60–64); `P = Hs·G + b·G` (crypto.cpp:151–169 derive_public_key); key image `(Hs+b)·hash_to_ec(P)` (CryptoNoteFormatUtils.cpp:46–67 + crypto.cpp:212–218 sc_add, :448–456 hash_to_ec, :481–488 generate_key_image). ✓
- formulaes.md:142–165 already anchors the same formulas; the job's Current state is internally consistent with the codebase. ✓

### items not verified / still open
1. **`setup_random()` determinism** in the crypto test harness — not checked; the `generate_keys` vectors' reproducibility depends on it (INTERNAL, minor).
2. **Q1, Q2 (design portion), Q3, Q5 (mandate portion)** — REQUIRES MAINTAINER DECISION; no accepted `DEC-PQ-XXXX` exists for any of them (DECISIONS.md:7).
3. **No reference vectors exist** for `generate_keys_from_seed` / the keccak view-secret step — a gap the P1-3 statement doc must fill (fact established; the fix is future work).
4. Everything else in the Perplexity pass is verified: the RFC 8032 §7.1 claims (external, VERIFIED — one nuance noted below), the F-1 summary (internal, VERIFIED against review-final.md:72–80 and crypto.cpp:481–488), and all five Current-state derivation claims (internal, VERIFIED against code).

### REQUIRES MAINTAINER DECISION items (explicitly not answered as facts)
Q1 (key image in statement?), Q2-design (exact public-input list), Q3 (reviewer), Q5-mandate (must the circuit reuse tests/crypto/tests.txt vectors; should new seed-step vectors be added?).

### Perplexity audit findings (adversarial, sequential)
- **A — Confirmed**: §7 preamble (p. 23) key/signature lengths (32/64 octets); §7.1–7.3 headings exact — "Test Vectors for Ed25519" / "Ed25519ctx" / "Ed25519ph" (pp. 23–28); §5.1.5 key generation uses SHA-512 (p. 10), pruning + little-endian scalar interpretation + fixed-base `[s]B`.
- **B — One nuance vs qwen4's wording**: "end-to-end vectors" overstates — the §7.1 vectors are signing/key-relationship test cases (`SECRET KEY` / `PUBLIC KEY` / `MESSAGE` / `SIGNATURE`), taken from external vector sets with the public key removed as a suffix of the private key and the message removed from the signature; they **are not standalone scalar-multiplication outputs** and do not demonstrate key generation. qwen4's "not standalone scalar-multiplication results" is correct; the "end-to-end" phrasing should be replaced with "per-variant signing test vectors."
- **C — Confirmed**: Ed25519ctx/Ed25519ph have separate vector sections (§7.2, §7.3).

### Suggested corrections (for the maintainer / file owner — no files changed by this pass)
1. job-09.md:42 (Q2, Perplexity pass) — mark the output-index encoding sub-question INTERNAL (varint via `tools::write_varint`, crypto.cpp:119; Hs construction at crypto.cpp:112–122), not "project-specific"; keep only the design-choice portion as (b).
2. job-09.md:50 / Q5 — add the corrected framing: repo already has derivation reference vectors (tests/crypto/tests.txt via tests/CMakeLists.txt:111); RFC 8032 vectors are signing test cases unrelated to keccak derivation; seed-step vectors (generate_keys_from_seed) are missing entirely and should be generated for the statement doc.
3. Any follow-up that cites the ink reviews — cite review-ink-3.md:31 for R14 (not review-ink-2.md); note FC18 kept separate at low–medium (review-final.md:52).
