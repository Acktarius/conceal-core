# Job 07 — P1-1. STARK spend benchmark

**Source:** docs/pq/roadmap.md § P1-1. Confidence: 40. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Benchmark a STARK spend circuit on an existing audited stack (§10.1, §11) — roadmap lines 184–199. Proposed approach: a separate repository or `tools/` experiment that never links into `conceal-daemon`. Evaluate transparent FRI-based open-source provers (candidates: Winterfell, Plonky3, Stwo; licence, audit status and recursion support not verified here). Fixed-shape membership-plus-nullifier circuit. Publish raw numbers and scripts. Measure verifier time on a low-end node (FC2). Include recursion so P2-3 is not a surprise. Status-table note: "Outside `conceal-daemon`" (phase 1).

## Current state (Today)
No STARK, FRI, Merkle tree or algebraic hash code. DEC-0004 judged a Rust toolchain a bad dependency for `conceal-daemon`. The "reference code" is not named. No audited PQ privacy scheme exists (§10.1) (roadmap line 187).

## How to reach 88
A DEC naming the stack, its licence and an audit report; the in-circuit hash and its status; named reference hardware (desktop and mobile); measured proof size, prover time, verifier time and memory; a fallback if the external research named as a Phase 1 gate slips (roadmap line 189).

## Flags & constraints
No Flags line for this job. Constraint (working assumption, not a decision) — roadmap line 190: the tree stays C++11 (`CMAKE_CXX_STANDARD 11`). All three candidate stacks are Rust, and new STARK code will probably be Rust behind a narrow interface. This job does not wait for a C++11 STARK library. Measure through the interface P2-1c would call. No DEC accepts Rust; DEC-0004's judgement above stands until one does.

## Open questions (gap)
1. Which stack: Winterfell, Plonky3 or Stwo, and with which audit report? Only Plonky3 has a public one.
2. Which in-circuit hash?
3. What exactly is the statement: the nullifier and what binds it to the spend key, the note commitment, the tree hash, arity and depth, and the public inputs?
4. Which reference desktop and mobile devices?
5. What is the fallback if the external research named as the Phase 1 gate slips?
6. Separate repository or `tools/`? `tools/` holds only shell scripts today.
7. Is the Rust working assumption accepted, and by which DEC? Does that DEC supersede DEC-0004's Rust-toolchain judgement for this component?
8. What does the narrow interface look like (C ABI shape, buffer ownership, error reporting), and does the benchmark measure through it so P2-1c inherits the numbers?

## Status
Confidence 40. The gap is the eight open questions above (stack and audit report, in-circuit hash, exact statement, reference hardware, fallback, repo location, Rust acceptance via DEC, narrow-interface shape) plus the five "To reach 88" items. Status: gap described; Perplexity pass recorded (see Answers section). Answers marked MAINTAINER-DECISION need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "Which stack: Winterfell, Plonky3 or Stwo, and with which audit report? Only Plonky3 has a public one."
   — Split: the **stack choice** is **REQUIRES MAINTAINER DECISION — not answerable via Perplexity**; the **audit-status facts** are **EXTERNAL-FACT answered via Perplexity**, which refine the job's premise:
   - Perplexity reports the job's statement "only Plonky3 has a public one" is not fully accurate: **Plonky3** has a published audit of the stack itself by **Least Authority** (report completed July 2024, updated November 2024), dual-licensed MIT/Apache. **Stwo** has a public audit by **zkSecurity**, but scoped to the **Stwo-Cairo verifier** component, not clearly the core Rust `stwo` prover repository; Stwo is Apache-2.0, and its repo says external audit reports will be linked as published. **Winterfell**: no published third-party audit confirmed from available results, and its licence was not established by those results.
   - Citations: Least Authority Plonky3 final audit report (leastauthority.com, July/Nov 2024), reports.zksecurity.xyz/reports/starkware-stwo-cairo/, github.com/starkware-libs/stwo, Polygon blog on Plonky3.

2. "Which in-circuit hash?"
   — Split: the **choice** is **REQUIRES MAINTAINER DECISION**; the **facts about hash options per stack** are **EXTERNAL-FACT answered via Perplexity**:
   - There is no single hash "standard" for FRI-based STARKs: a collision-resistant hash for Merkle commitments and a Fiat–Shamir hash for transcript challenges are distinct roles, and systems may use different functions for each.
   - **Plonky3** is deliberately configurable: Poseidon, Poseidon2, Rescue, BLAKE3, Keccak-256, SHA-256, Monolith; example configs allow Poseidon2 or Keccak-f for the Merkle hash.
   - **Stwo**: documentation lists Blake2s as the default channel, with Blake3, Poseidon252 and Keccak256 available; Starknet S-two docs describe BLAKE2s-256 and Poseidon252 for Merkle commitments (distinct roles/configurations).
   - **Winterfell**: crypto library supports SHA3-256 and BLAKE3, plus Rescue Prime implementations; documentation says Rescue is arithmetization-friendly but **not yet supported by the Winterfell STARK prover and verifier**.
   - Algebraic hashes (Poseidon/Poseidon2, Rescue-Prime, Griffin, MiMC) are STARK-friendly (cheap in field arithmetic); SHA-2/SHA-3/Keccak/BLAKE are conventional — more expensive to arithmetize but usable; "non-STARK-friendly" means costly to prove, not cryptographically unsuitable.
   - Citations: github.com/Plonky3/plonky3, github.com/starkware-libs/stwo, docs.starknet.io S-two book (hash_functions), docs.rs/lib.rs winter-crypto.

3. "What exactly is the statement: the nullifier and what binds it to the spend key, the note commitment, the tree hash, arity and depth, and the public inputs?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** The exact public statement of the spend circuit is an internal design definition for this project's circuit; no external source defines it.

4. "Which reference desktop and mobile devices?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** Device selection for benchmarking is a project/ops choice (the "To reach 88" list requires named reference hardware).

5. "What is the fallback if the external research named as the Phase 1 gate slips?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** Fallback planning is a project risk-management decision.

6. "Separate repository or `tools/`? `tools/` holds only shell scripts today."
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** Repository layout is an internal project decision.

7. "Is the Rust working assumption accepted, and by which DEC? Does that DEC supersede DEC-0004's Rust-toolchain judgement for this component?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** DEC acceptance/supersession of DEC-0004 is internal governance.

8. "What does the narrow interface look like (C ABI shape, buffer ownership, error reporting), and does the benchmark measure through it so P2-1c inherits the numbers?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** The interface design is internal to the project and P2-1c; no external source dictates it.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Preserved Perplexity pass content verbatim. The qwen4 pass below is an independent read-only verification of the Perplexity answers and the eight open questions. Verdicts are AGREE/DISAGREE/UNVERIFIED with file:line citations. MAINTAINER-DECISION items remain flagged as maintainer decisions — no factual answer is asserted for them.

**Q1 — "Which stack… and with which audit report? Only Plonky3 has a public one."** Classification split (stack choice (b) / audit-status facts (a)) — AGREE.
- **Plonky3 / Least Authority**: confirmed — final report completed July 18, 2024, updated Nov 7, 2024; scope = the Plonky3 toolkit (dependencies/third-party code out of scope). Dual-licensed MIT/Apache (README: "Licensed under either of Apache License, Version 2.0 … MIT … at your option.").
- **Stwo / zkSecurity**: confirmed — "Audit of the Stwo-Cairo Verifier" (StarkWare, August 6, 2025; Circle STARK, STARK, FRI). Perplexity refines qwen4's severity note: the public-memory finding is marked **LOW** severity (Rust verifier was out of scope and "mainly for debugging"); the LogUp-manipulation finding is the one that can undermine soundness. qwen4's "both High" framing was overstated — corrected here. Stwo is Apache-2.0 per its README; the `dev`-branch README links no external audit reports yet ("Audits — External audit reports will be linked here as they are published").
- **Winterfell**: no published third-party audit — AGREE, stronger than claimed: its README states "This is a research project. It has **not been audited** and may contain bugs and security flaws. This implementation is NOT ready for production use."
- **Winterfell licence**: the Perplexity pass said the licence was "not established" — **DISAGREE**. The repo already records it: facebook/winterfell LICENSE = **MIT** (confidence.md:375 "Winterfell: MIT, unaudited research software"; formulaes.md:123).
- **Audit premise**: "Not fully accurate" is an overcorrection of the job's "only Plonky3 has a public one." Strict reading — Plonky3's own prover codebase is the only candidate with a public third-party audit **of that codebase** — is accurate (progress.md:63 records exactly this); the zkSecurity audit exists for the stwo-cairo *verifier* (ecosystem, not the core Rust stwo prover). The pass asserted "not fully accurate" unqualified and never reconciled with progress.md:63/confidence.md:375 — corrected here.
- **Missed findings (material to the stack decision):**
  1. **Plonky3 audit ≠ recursion.** job-07 requires recursion (§10.1 §11: "Include recursion so P2-3 is not a surprise"). The Least Authority audit covered the earlier non-recursive implementation, left findings partially resolved, and called for a follow-up after recursion and other features (job-21.md:47, repo record, not re-verified against the PDF this session); `plonky3-recursion` has not been audited (confidence.md:375, formulaes.md:124). "Audited stack" applies to Plonky3 core only, not the component P1-1 must include.
  2. **Stwo repo migration**: `dev`-branch README — "Starting from end of July 2026, all development on this repository is moved to `starkware-libs/proving`" (repo exists, Apache-2.0, no README at root). A benchmark vendoring "Stwo" must decide which repo — not recorded anywhere.
  3. Citation nuance: hash-channel/audit-link statements live on the **`dev`** branch README; the `main` README is a stale, shorter version ("a work in progress… not recommended in a production setting"). The pass cited "github.com/starkware-libs/stwo" without a branch.
  4. **Stwo ecosystem risk context** — Axiom blog (2026-07-27, corrected Aug 2026): soundness regression in stwo-cairo introduced by a June 2026 refactor (commit `819c080f`); Axiom's AI auditor found it; PoC forging a proof accepted by the unmodified verifiers; an Aug 2026 correction clarified the vulnerable path was not in the version zkSecurity audited. **NOT established** (vendor source, single): June 5 discovery date, mainnet fix, bounty, permissioned-prover exploitation requirement. Keep as risk context only, not as fact.
  5. The Least Authority report states "This audit makes no statements or warranties and is for discussion purposes only" — worth noting alongside any "audited stack" claim.
  6. **Cross-document inconsistency (not job-07's fault, surfaced by this check)**: job-14.md:38 says Plonky3 has "no established core audit" — this **contradicts** confidence.md:375, formulaes.md:124, job-21.md:47 and the verified Least Authority audit. job-14 needs correction, not job-07.
- **Perplexity audit outcome (A)**: confirmed with scope caveat — dependencies/third-party code out of scope.

**Q2 — "Which in-circuit hash?"** Classification split (choice (b) / hash-option facts (a)) — AGREE.
- **Plonky3 hash options**: Poseidon, Poseidon2, Rescue, BLAKE3, Keccak-256, SHA-256, **Monolith** — AGREE with material correction: Plonky3 README (v0.9.0+) deprecates `p3-bn254`, `p3-monolith`, `p3-monolith-air`, `p3-poseidon1-air`, `p3-poseidon2-air`, `p3-rescue` ("Avoid using these crates in new projects"). The pass listed all seven with **no deprecation caveat** — material if the maintainer picks Monolith or Rescue (or their AIR crates). `--merkle-hash` example configs allow `poseidon-2` or `keccak-f` — AGREE.
- **Stwo**: "Blake2s as the default channel, with Blake3, Poseidon252 and Keccak256 available" — AGREE (dev-branch README). **Missed internal tension**: confidence.md:375 and formulaes.md:125 record "Keccak-256 as Fiat–Shamir channel" for Stwo, while the verified upstream default is Blake2s. Both can be true (default vs. project-assumed channel) — the repo docs don't distinguish default from choice; the pass didn't flag the tension.
- **Starknet S-two docs**: BLAKE2s-256 and Poseidon252 for Merkle commitments — AGREE in spirit (Perplexity could not verify externally; trust repo record + docs.starknet.io as cited).
- **Winterfell**: SHA3-256, BLAKE3, Rescue Prime; Rescue Prime "not yet supported by the Winterfell STARK prover and verifier" — AGREE (near-verbatim from winterfell/crypto/README.md). Minor omissions: Jive-compression Rescue Prime variant; BLAKE3 192-bit output size "limits proof security level to at most 96 bits."
- **Algebraic vs conventional framing**: AGREE.
- **Perplexity audit outcome (D)**: Plonky3 v0.9.0 deprecations confirmed. Perplexity could not verify the Stwo hash-channel/default or Winterfell facts (UNVERIFIED externally) — these stand as qwen4's repo/upstream-sourced reading, not Perplexity-confirmed facts.

**Q3–Q8 — classifications**: all six (statement definition, reference devices, fallback, repo location, Rust acceptance/ DEC supersession, narrow interface) are correctly classified REQUIRES MAINTAINER DECISION — AGREE. The pass missed documented decision inputs in four of them:
- **Q3 (statement)**: formulaes.md:117 already records a "Statement shape (fixed-shape membership-plus-nullifier circuit)" with a first-suite proposal (public denominated amounts, one tree per denomination, public sum check) citing plan doc :204, :245 — existing partial design context the pass omitted.
- **Q5 (fallback)**: the gate is identified in-repo — Phase 1 gate = Zcash Epoch results (plan doc :319; URL :354 shieldedlabs.net/epoch-post-quantum-shielded-pool/); review-final.md:173 recommends "add a fallback benchmark, or stop calling Epoch data a gate"; review-ink-2.md:123,145 mark the Epoch timeline "Unverified." The pass recorded none of this — these are exactly the inputs a fallback decision needs.
- **Q6 (repo location)**: the premise "`tools/` holds only shell scripts today" is **internally verified TRUE** — git-tracked `tools/` contains exactly four shell scripts (deploy.sh, fetch_checkpoints.sh, fetch_checkpoints_testnet.sh, make_swap.sh); `checkpoints_2026*` data dirs are gitignored (.gitignore:35 `/tools/checkpoints*/`). The pass neither marked nor checked this INTERNAL premise.
- **Q7 (Rust acceptance / DEC supersession) — the most significant adversarial catch, and the pass missed it**: the premise in job-07.md:9 ("DEC-0004 judged a Rust toolchain a bad dependency for `conceal-daemon`"), repeated at roadmap.md:187 and :190, **overstates DEC-0004's scope**. DECISIONS.md:391: "DEC-0004: **Keep discovery on TCP/Levin; defer QUIC and any transport abstraction**" (2026-11-16, Accepted (deferral)) — its Decision section never mentions Rust. The only Rust mention is Evidence at docs/DECISIONS.md:447 ("quiche BSD-2-Clause requiring a Rust toolchain" — a library-selection note, not a general judgement). The phrase "bad dependency for `conceal-daemon`" is at quic-transport-evaluation.md:152 and is **quiche-specific** ("acceptable in a standalone PoC and a bad dependency for `conceal-daemon`, whose CI is CMake/C++"). formulaes.md:451 records this accurately (roadmap "cites DEC-0004" for the judgement). **No DEC issues a general Rust-toolchain judgement against `conceal-daemon`; DEC-0004 is transport-scoped.** job-14.md:48 repeats the same misattribution. job-07:15 and progress.md:101 confirm "the Rust assumption has no DEC."
- **Q8 (narrow interface)**: classification correct. Missed cross-reference: job-21.md:44 (P2-3) already records Perplexity-confirmed feasibility of recursion behind a narrow C-compatible FFI (coarse-grained API, opaque handles, stable error codes, boundary tests) and documents `Plonky3-recursion` — directly relevant decision input.
- **Marking-convention finding**: sibling job files (job-08/09/10/11/12/13/14/15) all use the three-mark scheme including INTERNAL. job-07's pass uses only EXTERNAL-FACT and REQUIRES MAINTAINER DECISION, leaving two INTERNAL-verifiable premises (Q6's tools/ fact; Q7's DEC-0004 fact) unmarked and unchecked — methodologically weaker.

### Other premise checks
- **C++11 constraint**: roadmap.md:190 matches job-07:15; `CMAKE_CXX_STANDARD 11` confirmed at CMakeLists.txt:10. The pass didn't discuss it (not one of the eight questions) — fine.
- **"To reach 88" list**: job-07:12 matches roadmap.md:189 item-for-item.
- **"No STARK, FRI, Merkle tree or algebraic hash code"**: verified — no stark/poseidon/blake3/rescue code in `src/` or `include/`; only `merkleRoot` serialization fields (CryptoNoteSerialization.cpp:346, TransactionExtra.h:48), not STARK infrastructure. §10.1 citation: plan doc :299-301 ("No audited PQ privacy scheme exists.") verified; plan doc §11 (:326) says "fork reference code" without naming the stack.

### Items not verified / still open
1. "Polygon blog on Plonky3" citation (job-07:35) — not re-fetched; substance verified at leastauthority.com, so the citation is redundant but harmless.
2. zkSecurity report full-scope text (exact crates/commit list) — existence, date (2025-08-06), title and the two findings verified from the report index; audited commit `aef7d09` (July 2025) comes from Axiom's correction note (vendor source). **Perplexity audit outcome (B)**: confirmed with severity nuance — public-memory finding LOW severity (Rust verifier out of scope); LogUp finding is the soundness-relevant one.
3. job-21.md:47's claim that the Least Authority report called for a follow-up after recursion — repo record, not re-verified against the PDF. **Perplexity audit outcome (H)**: unverifiable externally.
4. Whether the zkSecurity report is linked from the stwo-cairo repo — not checked (core repo links nothing).
5. Axiom blog claims (June 2026 regression, fix, bounty; Lean formal verification arxiv 2606.04311) — single vendor source, reported as such. **Perplexity audit outcome (C)**: partially confirmed — regression in commit `819c080f` June 2026 confirmed (AI auditor found it; PoC forges a proof accepted by the unmodified verifiers); June 5 discovery date, mainnet fix, bounty and permissioned-prover requirement NOT established.
6. `starkware-libs/proving` maturity/contents — repo exists (Apache-2.0, ~5,130 commits, no root README); migration statement verified only from Stwo's `dev` README. **Perplexity audit outcome (E)**: unverifiable.
7. Plonky3 v0.9.0 release date and current bare `p3-poseidon2` crate status — the README deprecation list is authoritative for what is deprecated. **Perplexity audit outcome (D)**: confirmed.
8. Winterfell maintenance recency — not checked; the README itself declares research status. **Perplexity audit outcome (F)**: unverifiable.
9. Recursion support per stack (roadmap.md:188 "recursion support not verified here") — not verified this session.
10. Winterfell/S-two hash facts — **Perplexity audit outcome (G)**: unverifiable externally.

### REQUIRES MAINTAINER DECISION items (explicitly not answered as facts)
Stack choice (Q1), statement definition (Q3), reference devices (Q4), fallback (Q5), repo location (Q6), Rust acceptance and whether any DEC supersedes DEC-0004's transport-scoped judgement (Q7), narrow-interface shape (Q8).

### Suggested corrections (for the maintainer / file owner — no files changed by this pass)
1. job-07:34 — Winterfell licence: "not established" → **MIT** (upstream LICENSE; recorded at confidence.md:375).
2. job-07:34 / roadmap:192 — reconcile "not fully accurate" with progress.md:63; keep the strict reading; record the zkSecurity stwo-cairo audit as ecosystem context, not a Stwo-core audit.
3. job-07:34 — add: Plonky3 audit predates recursion and called for a follow-up; `plonky3-recursion` unaudited; Stwo development moves to `starkware-libs/proving` end of July 2026; Axiom's June 2026 stwo-cairo soundness regression as risk context.
4. job-07:40 — add Plonky3 v0.9.0 deprecations (`p3-monolith`, `p3-rescue`, `p3-poseidon1-air`, `p3-poseidon2-air`, `p3-bn254`).
5. job-07:9 / roadmap:187,190 / job-14:48 — correct the DEC-0004 attribution (transport-scoped decision; Rust/toolchain note is quiche-specific: docs/DECISIONS.md:447, quic-transport-evaluation.md:152).
6. confidence.md:375 / formulaes.md:125 — update the Stwo audit cell (zkSecurity Stwo-Cairo verifier audit exists; core `stwo` repo remains unaudited; record repo migration).
7. job-14:38 — correct "no established core audit" for Plonky3.
8. Q5 answer — record the gate identity (Zcash Epoch, plan doc :319/:354), review-final.md:173's recommendation, and review-ink-2's "Unverified" timeline as decision inputs.
9. Apply the INTERNAL marking convention (docs/pq/README.md:31) to verifiable premises.

## Maintainer decisions (Q1–Q7)

Recorded 2026-12-12 (America/Toronto). Maintainer selections for `P1-1` (pending accepted `DEC-PQ-*` entries in [DECISIONS.md](DECISIONS.md); `DEC-PQ-0001`..`0009` remain Proposed, confidence remains 40, Job 07 remains `not started`). Existing Perplexity and qwen4 passes above are preserved verbatim. Open question **Q8** (narrow C ABI shape, buffer ownership, error reporting) remains open and still requires a maintainer decision.

### Q1 — Stack

- **Maintainer choice:** **Plonky3** (dual MIT/Apache-2.0, compatible with [DEC-PQ-0005](DECISIONS.md) Proposed).
- **Audit scope and recursion gap:** Least Authority's audit predates recursion; `plonky3-recursion` remains unaudited.
- **Explicit `P1-1` comparison outcome:** Benchmark and compare:
  1. Writing and auditing our own Poseidon2 AIR over `p3-poseidon2` parameters (with byte-for-byte KATs against `p3-poseidon2`), versus
  2. Using a maintained conventional in-circuit AIR (`p3-keccak-air`, `p3-blake3-air`, or `p3-sha256-air`, none of which are deprecated at top level).
- **Verifier panic risk (`catch_unwind`):** Plonky3's verifier may panic on certain malformed proofs. Wrap the C ABI boundary in `catch_unwind` so Rust panics never unwind across FFI or crash `conceal-daemon`, and treat malformed-proof panics as both **consensus** and **DoS** risks in the audit scope (carries into Q8 here and Q1/Q2/Q7 of [job-14.md](job-14.md)).

### Q2 — In-circuit hash and Fiat–Shamir channel (three hash roles)

- **(a) Note tree, commitment, nullifier (in-circuit for leaf and recursion):** **Poseidon2** (one gadget covering all three), with **Keccak-256** as the primary conventional baseline and **BLAKE3** as a secondary data point (noting Plonky3's unfinished small-leaf BLAKE3 tuning).
- **(b) FRI/PCS Merkle hash (out-of-circuit leaf, in-circuit recursion):** Benchmark conventional (`keccak-f`) vs. Poseidon2 (`poseidon-2`).
- **(c) Fiat–Shamir challenger (out-of-circuit leaf, in-circuit recursion):** Benchmark conventional vs. Poseidon2 so `P1-1` numbers decide between a two-channel plan and a single Poseidon2 transcript for `P2-3` ([job-21.md](job-21.md)).
  - **Plonky3 challenger configuration (verified):** At the library level, `StarkConfig<Pcs, Challenge, Challenger>::new(pcs, challenger)` (`uni-stark/src/config.rs`) decouples the PCS / Merkle MMCS (role b) from the Fiat–Shamir challenger (role c) as independent type parameters. Plonky3 provides permutation-based `DuplexChallenger` (e.g., Poseidon2) and conventional byte-hash `SerializingChallenger32`/`SerializingChallenger64` over `HashChallenger<u8, H, 32>` (`Keccak256Hash`, `Sha256`, `Blake3`; tested in `challenger/src/serializing_challenger.rs`). Note that the stock CLI example (`examples/examples/prove_prime_field_31.rs` via `examples/src/proofs.rs` and `examples/src/types.rs`) exposes only `--merkle-hash` (`keccak-f` / `poseidon-2`) and bundles the matching challenger in its helper configs; the `P1-1` benchmark harness instantiates `StarkConfig::new(pcs, challenger)` directly to cross-pair roles (b) and (c).
  - **Typed Fiat–Shamir transcript layer (verified):** `p3-challenger::fs` (`challenger/src/fs/mod.rs`, `challenger/src/fs/domain_separator.rs`) implements a Spongefish-style typed Fiat–Shamir transcript layer referencing the IETF draft (`draft-irtf-cfrg-fiat-shamir`) and `arkworks-rs/spongefish`. `DomainSeparator<U>` binds a 64-byte `protocol_id` (`[version | name | zero padding | name_len]`), a 32-byte `pattern_hash` of the declared `InteractionPattern`, length-prefixed `instance_label` chunks, and a `0x80` terminator tag over either byte sponges (`u8`) or prime-field sponges (`FieldUnit<F>`). It is already integrated across Plonky3's STARK/PCS transcript modules (`uni-stark/src/transcript.rs`, `batch-stark/src/transcript.rs`, `fri/src/transcript.rs`, `circle/src/transcript.rs`, `multi-stark/src/transcript.rs`, `stir/`, `whir/`). Remaining caller-side obligations (such as absorbing commitments before opening and enforcing digest width ≥ 2 × security bits) are tracked in upstream `docs/caller-obligations.md`.
- **Digest width:** **9 × 31-bit field elements (279 bits)** or **4 × 64-bit Goldilocks elements (256 bits)** to clear 256 bits (`8 × 31-bit = 248 bits` is under 256). The BHT quantum collision bound is recorded as a theoretical bound only, not the design target.
- **CryptoNote Keccak distinction:** `cn_fast_hash` uses CryptoNote's original pre-NIST Keccak-256 parameters (`0x01` padding, 136-byte rate, 24 rounds, 32-byte digest) and must **not** be assumed to interoperate with Plonky3 Keccak-f / Keccak-256 (see verified code and upstream details below).
- **Deprecated vs. active crates:** `p3-poseidon2` (native permutation) is **not** deprecated. `p3-poseidon2-air` — together with `p3-poseidon1-air`, `p3-monolith`, `p3-monolith-air`, `p3-rescue`, and `p3-bn254` — is deprecated starting with v0.9.0, with no removal version scheduled.

### Q3 — Exact spend statement (also answers Job 14 Q4)

Cross-referenced in [job-14.md](job-14.md) (Q4) and collected in [formulaes.md](formulaes.md) (`P1-1`):

- **Note commitment:** `cm = H(dom_cm || pk_spend || rho || denom)` with `pk_spend = H(dom_pk || sk)`.
  - `rho` must be unique per note, derived deterministically from the wallet/ephemeral seed and transaction output index (not an RNG).
  - No separate blinding factor for public denominations ([DEC-PQ-0001](DECISIONS.md) Proposed).
  - Fixed constant domain tags (`dom_cm`, `dom_pk`, `dom_nf`) that include `crypto_suite_id` to prevent cross-suite replay.
- **Nullifier:** `nf = H(dom_nf || sk || cm || leaf_index)`.
  - Binding `leaf_index` removes reliance on `rho` uniqueness.
  - **Invariant:** the note tree never reuses a leaf index, and reorgs must reproduce the exact leaf order (ties directly to `P2-1c` reorg tests in [job-14.md](job-14.md)).
- **Tree shape:** Start with a **binary** tree (fixed depth per denomination) and benchmark **arity 4** as the alternative. Fix final depth only after `P0-4` ([job-06.md](job-06.md)) provides real per-denomination chain counts (thin denominations are also an anonymity concern).
- **Public inputs and transaction binding:** `(root, nf, denom, tx_binding_hash)`.
  - Binding `tx_binding_hash` is mandatory to stop mempool malleability and proof splicing: it covers outputs, fee, tx version, `crypto_suite_id`, and all sibling input nullifiers (with canonical platform-independent byte encoding pinned in the DEC).
  - **Required DEC item:** tree-root validity window policy (which recent roots nodes accept across reorgs).
- **Proof granularity:** One proof per input for the first suite (fixed-shape circuit, simple verifier). Record per-input proof size in `P1-1` as a headline number against the verified transaction size cap (`CRYPTONOTE_MAX_TX_SIZE_LIMIT = 99,400` B) and full-reward zone (`CRYPTONOTE_BLOCK_GRANTED_FULL_REWARD_ZONE = 100,000` B) to determine whether per-input fits or aggregation (`P2-3`, [job-21.md](job-21.md)) is required.

### Q4 — Reference hardware (proposed targets; caps to be replaced by measurements)

- **Desktop prover:** Two named machines — maintainer's dev desktop (recording CPU model, RAM, OS, GPU) plus an older x86-64 floor (4 cores, AVX2, 8 GB RAM). Report single-thread and multi-thread numbers for all four metrics (proof size, prover time, verifier time, peak RAM). Publish both `-Ctarget-cpu=native` and portable builds separately. Proposed caps (to be replaced by measurements): `< 30 s` proof time, `< 2 GB` peak RAM.
- **Desktop GPU offload (optional, separate rows):** Profile the CPU prover first to measure hashing/FFT share before building kernels. Plonky3 has no upstream GPU backend (AVX2, AVX-512, NEON only); the `ack/gpu` branch provides OpenCL scaffolding (CPU fallback, GPU-vs-CPU equivalence tests, device assignment) but not kernels. Rules: byte-for-byte match with CPU `p3-poseidon2`, fallback to CPU on failure, never required for verification, and rows kept separate from FC2.
- **Mobile prover:** Raspberry Pi 5 as ARM proxy, then one named mid-range phone once Rust builds there. First suite rule: **prove locally or not at all** — remote delegation would expose `sk` (which is in the witness); delegation requires a different statement and is out of scope for `P1-1`.
- **Modest node (FC2 verifier — anchors [job-14.md](job-14.md) Q3):** Two named floors — 2 vCPU / 4 GB x86-64 VPS, and Raspberry Pi 4 (4 GB) as the stricter floor. Report verifier time per proof and per full block, peak RAM, and total IBD sync time for a stated chain length (single-core and multi-core; typical vs. full blocks). Proposed budget (to be replaced by measurements): steady-state block verification `<= ~10%` of the 120 s block time (`DIFFICULTY_TARGET = 120` at `src/CryptoNoteConfig.h:50`) and practical IBD sync time.
- **Reproducibility:** Publish hardware specs (CPU, RAM, OS), pinned Plonky3 version, Rust toolchain, exact CLI commands, and raw numbers (median and spread across runs).

### Q5 — Phase 1 gate and fallback

- **Gate:** Phase 1 exits on `P1-1` results alone, checked against pre-stated criteria from the plan (proof size, prover time, verifier time, peak RAM on the named Q4 hardware vs. §7.3 targets and the FC2 budget).
- **Pre-committed fallback order if Plonky3 misses:**
  1. Re-run with alternative hash config (Keccak vs. Poseidon2).
  2. Test wider tree (arity 4).
  3. Test Stwo as second prover.
  4. If all miss, treat as a "no" for public denominated amounts and revisit design.
- **Zcash Epoch role:** External comparison point only (cross-check when results arrive, especially hash-based proof-size predictions; investigate sharp divergences).

### Q6 — Repository location (working decision, Proposed [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark))

- **Separate repository:** Lives in its own repository rather than under `tools/` (which holds only 4 shell scripts today). Exact name (for example `conceal-pq-bench`), owner, and licence (expected MIT-compatible per [DEC-PQ-0005](DECISIONS.md#dec-pq-0005-licence-of-pq-code-in-conceal-core) Proposed) are **TBD / TODO** before formal acceptance.
- **Scoped C++11/CMake purity:** Keeps `conceal-core` pure C++11/CMake **for the `P1-1` benchmark only** (not a standing project rule; if Stage 2 under [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) accepts Rust for the daemon verifier, `conceal-core` will gain a Cargo dependency).
- **Traceability:** Each published result set is git-tagged, pins the prover version and Rust toolchain, and is referenced from this file (`docs/pq/job-07.md`) by exact commit hash.
- **C ABI requirement:** Even in a separate repository, the benchmark must measure through the narrow C ABI that `P2-1c` would call (Q8).
- **Revisit trigger:** Reconsider layout when Stage 2 ([DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) / Q7) is decided if the verifier is to be linked into `conceal-daemon`.

### Q7 — Rust acceptance and pinning (staged, Proposed [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1))

- **Stage 1 (Proposed in [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1)):** Rust is accepted for the `P1-1` benchmark repository named in [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark) only, and nowhere else (not linked into `conceal-daemon` or any `conceal-core` binary). Clarifies that `DEC-0004` (`docs/DECISIONS.md:391`) is transport-scoped (QUIC deferral) and its Rust mention (`docs/DECISIONS.md:447`) is quiche-specific, so it does not bar Rust here and is not superseded.
- **Three-layer pinning:**
  1. `rust-toolchain.toml` pins an exact stable release with components and targets listed (no nightly).
  2. `Cargo.lock` is committed and all builds use `--locked`.
  3. Builds producing a published number or release artifact use vendored sources (`cargo vendor`) and `--offline` / `--frozen`, recording `RUSTFLAGS` and `-Ctarget-cpu` per result set (native and portable builds published separately).
- **Prover pin and CI licence/advisory check:** Exact Plonky3 release or commit pinned and recorded per result set; CI runs a licence and advisory check (e.g. `cargo deny`) enforcing MIT-compatibility per [DEC-PQ-0005](DECISIONS.md#dec-pq-0005-licence-of-pq-code-in-conceal-core).
- **C ABI boundary:** Measures through the narrow C ABI that `P2-1c` would call (Q8), with `catch_unwind` panic containment at the boundary.
- **Stage 2 (separate future DEC — Rust in `conceal-daemon`):** Gated on all of: `P1-1` targets met on Q4 named hardware; green CI on four platforms (Linux, macOS, MinGW/MSYS2, Visual Studio) building the Rust crate behind the C ABI; a decided link model (in-process or out of process) and dependency licence review under [DEC-PQ-0005](DECISIONS.md#dec-pq-0005-licence-of-pq-code-in-conceal-core); a named FFI owner ([job-14.md](job-14.md) Q1); and `catch_unwind` panic containment.

### Verified codebase and upstream facts (2026-12-12)

All items below were verified directly against `origin/pq` and upstream `Plonky3/Plonky3` (`main` at commit `0d803737b681774186cd283b1fd2d8e493655c82`, workspace `Cargo.toml` version `0.8.0`) plus Least Authority's published PDF; no egress blocks occurred.

1. **Consensus size caps and block target on `origin/pq` (`src/CryptoNoteConfig.h`):**
   - `src/CryptoNoteConfig.h:38`: `CRYPTONOTE_BLOCK_GRANTED_FULL_REWARD_ZONE = 100000` (100,000 B).
   - `src/CryptoNoteConfig.h:39`: `CRYPTONOTE_COINBASE_BLOB_RESERVED_SIZE = 600` (600 B).
   - `src/CryptoNoteConfig.h:50`: `DIFFICULTY_TARGET = 120` (120 s block time).
   - `src/CryptoNoteConfig.h:95`: `CRYPTONOTE_MAX_TX_SIZE_LIMIT = CRYPTONOTE_BLOCK_GRANTED_FULL_REWARD_ZONE - CRYPTONOTE_COINBASE_BLOB_RESERVED_SIZE` (= 99,400 B).
2. **`cn_fast_hash` vs. NIST SHA-3 / Plonky3 Keccak:**
   - `src/crypto/hash-ops.h:38-43, 50-56`: `union hash_state` (200 B / 25 × `uint64_t`), `HASH_SIZE = 32`, `HASH_DATA_AREA = 136`, `cn_fast_hash` declaration.
   - `src/crypto/hash.c:19-27`: `cn_fast_hash` calls `hash_process(&state, data, length)` → `keccak1600(buf, (int)count, (uint8_t*)state)` and copies 32 bytes (`HASH_SIZE`).
   - `src/crypto/keccak.c:78-118` and `src/crypto/keccak.h:11`: `keccak1600` calls `keccak(in, inlen, md, sizeof(state_t))` (200 B); rate `rsiz = HASH_DATA_AREA = 136` bytes (`rsizw = 17` words, 512-bit capacity, `:86-89`); original pre-NIST Keccak-256 3rd-round submission padding `temp[inlen++] = 1;` (`0x01`, `:101`) and `temp[rsiz - 1] |= 0x80;` (`:103`), with `KECCAK_ROUNDS = 24` (`keccak.h:11`).
   - Upstream `Plonky3/Plonky3` (`keccak/src/lib.rs`) separates three primitives: `KeccakF` (raw 25 × `u64` / 200 B permutation used inside `PaddingFreeSponge<KeccakF, 25, 17, 4>` with no padding byte for `--merkle-hash keccak-f`), `Keccak256Hash` (`0x01` padding via `tiny_keccak::Keccak::v256()`), and `Sha3_256Hash` (NIST FIPS 202 `0x06` padding via `tiny_keccak::Sha3::v256()`); `p3-keccak-air` arithmetizes the raw 24-round `Keccak-f` permutation. `cn_fast_hash` therefore differs from NIST SHA3-256 (`0x06`), from Plonky3's padding-free `KeccakF` Merkle sponge, and from raw `p3-keccak-air` — do not assume interoperability without explicit sponge/padding alignment and KATs.
3. **Least Authority Plonky3 audit PDFs (scope, dates, `keccak-air`):**
   - **Two published editions:** `Plonky3/Plonky3/audits/Least Authority- Polygon Plonky3 Updated Final Audit Report.pdf` is the **31 July 2024** edition (6 issues A–F, 6 suggestions 1–6). Least Authority's website (`leastauthority.com/wp-content/uploads/2024/11/Updated_071124_Polygon_Plonky3_Final_Audit_Report.pdf`, linked from `leastauthority.com/blog/audit-of-plonky3/`) is the **7 November 2024** edition (7 issues A–G, 6 suggestions 1–6), which adds **Issue G: Exposed Capacity in the Challenger Sponge Undermines Collision and Preimage Resistance** (`challenger/src/duplex_challenger.rs#L50`, Resolved in PR #532).
   - **Exact dates (7 Nov 2024 PDF):** Initial Code Review March 25 – May 9, 2024; Initial Audit Report May 14, 2024; Verification Review June 21, 2024; Final Audit Report June 25, 2024; Updated Final Audit Reports July 12, July 18, July 31, and November 7, 2024.
   - **Revisions & scope:** Initial commit `2edbd19b0482decf20443e90c78f375672da8241`, verification commit `7bb6db50594e159010f11c97d110aa3ee121069b` (current `main` `0d803737` is far newer). Audited non-hiding STARK toolkit (`field`, `symmetric`, `keccak-air`, `matrix`, `commit`, `merkle-tree`, `mds`, `dft`, `interpolation`, `uni-stark`, `fri`, `challenger`, `air`, incomplete `circle`). Excluded `/brakedown`, `/code`, `/lde`, `/reed-solomon`, dependencies, and third-party code. Explicitly recommends a comprehensive follow-up audit after adding a recursive layer, hiding property (ZK), and completing `circle-FRI` (p. 6). Disclaimer: *"This audit makes no statements or warranties and is for discussion purposes only."*
   - **`keccak-air` finding (p. 4–5 of both PDFs):** Least Authority compared the Keccak constraint system against a native implementation and checked power-of-two trace padding: *"We could not identify any issues. During our review, the Polygon team identified a missing constraint on the input data (see the fix in this PR). We found that there is no test that checks Keccak Air's output against a native implementation."* (Note: `keccak-air/examples` was also cited under Issue B for incomplete Fiat–Shamir initialization.)
   - **Issue status summary (7 Nov 2024 edition):** Resolved: Issues A, C (PR #393), G (PR #532), Suggestion 3. Partially Resolved: Issue B (Fiat–Shamir initialization), Issues D, E, F and Suggestion 1 (verifier input/boundary checks and Rust `assert!` panics, PR #387), Suggestions 4, 5. Unresolved: Suggestions 2, 6.
4. **Upstream crate statuses and README panic warning (`Plonky3/Plonky3` `0d803737`):**
   - `p3-poseidon2`: **active (not deprecated)** (`poseidon2/Cargo.toml`, `poseidon2/src/lib.rs`).
   - `p3-poseidon2-air`: **deprecated since 0.9.0** (`poseidon2-air/Cargo.toml`, `#![deprecated(since = "0.9.0", ...)]` in `poseidon2-air/src/lib.rs`), along with `p3-bn254`, `p3-monolith`, `p3-monolith-air`, `p3-poseidon1-air`, `p3-rescue`; README: *"Avoid using these crates in new projects. A removal version has not yet been scheduled."* (Workspace `Cargo.toml` still lists `version = "0.8.0"` on `main` while the README/crate banners target v0.9.0.)
   - `p3-keccak-air`, `p3-blake3-air`, `p3-sha256-air`: **active (not deprecated)**; README Hashes checklist still leaves `- [ ] modifications to tune BLAKE3 for hashing small leaves` unchecked.
   - **README Known issues (verbatim):** *"The verifier may panic on certain malformed proofs. Downstream integrators that accept untrusted proofs should wrap `verify` in `catch_unwind` out of caution."*

Last updated: 2026-12-12, because maintainer decisions for Q4–Q7 (reference hardware and FC2 floors, Phase 1 gate/fallback, Proposed [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark) benchmark repo, and Proposed [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) Stage 1 Rust acceptance and pinning) were added alongside Q1–Q3; Q8 remains open. Earlier on 2026-12-12: maintainer decisions for Q1–Q3 and verified codebase/upstream facts (`CryptoNoteConfig.h`, `src/crypto/`, `Plonky3/Plonky3` at `0d803737`, and Least Authority's 31 July / 7 November 2024 audit PDFs) were appended. Existing sections, Perplexity/qwen4 passes, confidence score (40), job status (`not started`), and `DEC-PQ-0001`..`0009` (Proposed) are unchanged.
