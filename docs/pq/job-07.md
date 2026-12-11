# Job 07 — P1-1. STARK spend benchmark

**Source:** docs/pq/roadmap.md § P1-1. Confidence: 40. Fork: no.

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