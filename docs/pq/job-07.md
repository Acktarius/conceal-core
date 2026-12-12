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
