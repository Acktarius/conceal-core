# Job 14 — P2-1c. STARK spend layer and nullifier set in consensus

**Source:** docs/pq/roadmap.md § P2-1c. Confidence: 20. Fork: yes. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Add a hash-based STARK membership layer over per-denomination note trees, with nullifiers replacing key images and a public sum check (CCX-PQ-002 §7.1.1). The roadmap proposes keeping the verifier behind a narrow C ABI selected by `crypto_suite_id`, so it can be swapped. Ship nullifier set and tree storage first with test vectors and reorg tests; the verifier last. Storage on MDBX after node slice 5.

## Current state (Today)
- Needs a verifier inside `Blockchain::checkTransactionInputs`, note trees, a nullifier set beside `m_spent_keys`, and reorg handling.
- No verifier library for a C++11 build. No audited circuit.

## How to reach 88
- P1-1 at 88.
- A verifier library callable from C++11 with a licence compatible with DEC-PQ-0005.
- An audit plan.
- A per-block verifier cost budget measured.
- Reorg tests.

## Flags & constraints
The roadmap lists no Flags line for P2-1c. Constraint (working assumption, not a decision): the tree stays C++11 (`CMAKE_CXX_STANDARD 11`). The verifier will probably be Rust behind the narrow C ABI proposed above, not a C++11 library inside the daemon. Under that assumption, "no verifier library for a C++11 build" stops being the blocker. The open items become an accepted Rust toolchain, the ABI and the FFI owner. No DEC accepts Rust yet.

## Open questions (gap)
1. Which verifier library, with which C ABI shape, and who owns the FFI layer?
2. What is the audit plan?
3. What per-block verifier budget is acceptable on low-end hardware (FC2)?
4. Which nullifier and membership relations does the verifier check (inherited from P1-1)?
5. Does the nullifier set ship before MDBX (node slice 5) or after?
6. Is the Rust working assumption accepted by a DEC? How is the Rust toolchain pinned and built on Linux, macOS, MSYS2 and Visual Studio?
7. Is the Rust verifier linked into `conceal-daemon` or run out of process, and what licence does its dependency tree carry under DEC-PQ-0005?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Which verifier library, with which C ABI shape, and who owns the FFI layer?" — (b) REQUIRES MAINTAINER DECISION (choice and owner). Perplexity context on candidates: Winterfell (MIT; research project, explicitly not audited), Plonky3 (MIT or Apache-2.0 depending on components; pre-1.0, no established core audit), Stwo (Apache-2.0; StarkWare's Circle-STARK prover, production use but no established audit of the library or a given circuit), Lurk (MIT; dormant, research-oriented), Sonobe (MIT; experimental folding-scheme library, not a standalone STARK prover). A C ABI wrapper is integration work; no candidate is established as audited for this use. Sources: crates.io/crates/winterfell; zkpick.com. The library, ABI shape and FFI owner are maintainer decisions.

2. "What is the audit plan?" — (b) REQUIRES MAINTAINER DECISION. Audit scope and plan are governance items; not answerable via Perplexity.

3. "What per-block verifier budget is acceptable on low-end hardware (FC2)?" — (b) REQUIRES MAINTAINER DECISION (budget). A cost budget is a policy choice; not answerable via Perplexity.

4. "Which nullifier and membership relations does the verifier check (inherited from P1-1)?" — (c) INTERNAL, left open by repository source. roadmap.md P1-1 lists the statement as an open question: "the nullifier and what binds it to the spend key, the note commitment, the tree hash, arity and depth, and the public inputs". The exact relations are not fixed anywhere in the repo; they remain a design decision inherited from P1-1. Not a Perplexity question.

5. "Does the nullifier set ship before MDBX (node slice 5) or after?" — (c) INTERNAL, answered from roadmap.md P2-1c. The roadmap proposes: "Ship nullifier set and tree storage first with test vectors and reorg tests; the verifier last. Storage on MDBX after node slice 5." So the proposal is nullifier set first, MDBX storage after node slice 5. Not a Perplexity question.

6. "Is the Rust working assumption accepted by a DEC? How is the Rust toolchain pinned and built on Linux, macOS, MSYS2 and Visual Studio?" — split. DEC acceptance: (b) REQUIRES MAINTAINER DECISION — no DEC accepts Rust yet; DEC-0004 judged a Rust toolchain a bad dependency for conceal-daemon (roadmap P1-1). Toolchain pinning and build: (a) EXTERNAL-FACT, via Perplexity. rustup supports a repository-level rust-toolchain.toml pinning the channel, components, targets and profile; Rust supports both Windows ABIs (MSVC for Visual Studio interoperability, GNU for MinGW/MSYS2); Tier 1 targets with official releases and testing include x86-64 Linux, x86-64 macOS, and x86-64 Windows MSVC and GNU. rust-toolchain.toml pins the toolchain but does not by itself make a build reproducible (lock Cargo.lock and pin build tools too). Sources: rust-lang.github.io/rustup/devel/print.html; doc.rust-lang.org/rustc/platform-support.html; rust-lang.github.io/rustup/installation/windows.html.

7. "Is the Rust verifier linked into `conceal-daemon` or run out of process, and what licence does its dependency tree carry under DEC-PQ-0005?" — (b) REQUIRES MAINTAINER DECISION (architecture and licence). The linking model and the dependency-tree licence compatibility under DEC-PQ-0005 (Proposed: merged code stays MIT; third-party libraries must be MIT-compatible) are project decisions. Perplexity context on library licences is recorded under Q1. Not answerable via Perplexity as a decision.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Preserved Perplexity pass content verbatim. The qwen4 pass below is an independent read-only verification of the Perplexity answers and the seven open questions. Verdicts are AGREE/DISAGREE/UNVERIFIED with file:line citations. MAINTAINER-DECISION items remain flagged as maintainer decisions — no factual answer is asserted for them.

**Q1 — Verifier library, C ABI shape, FFI owner.** (b) REQUIRES MAINTAINER DECISION — AGREE on the mark; DISAGREE with part of the candidate context.
- **ERROR (corrected):** "Plonky3 … pre-1.0, no established core audit" (job-14.md:38) is WRONG. The Least Authority final audit report for Plonky3 was completed June 25, 2024, then updated July 18, 2024 and Nov 7, 2024 (leastauthority.com blog: "Our final audit report was completed on July 18, 2024 and was updated on November 7, 2024"; updated PDF "Updated_071124_Polygon_Plonky3_Final_Audit_Report.pdf"). This contradicts the repo's own records: confidence.md:375 ("public Least Authority audit report (Nov 2024)"), formulaes.md:124 and :504 (final report updated 2024-11-07, Keccak AIR reviewed, no issues found), job-21.md:47, progress.md:63 ("Plonky3 the only candidate with a public audit report"). job-14.md:38 must be corrected — the audit exists, is scoped to the Plonky3 toolkit, and reports no issues in the Keccak AIR.
- **AGREE — Winterfell:** MIT, research project, explicitly not audited; consistent with confidence.md:137, formulaes.md:123, job-07.md:71 (no published third-party audit confirmed).
- **PARTIAL — Stwo:** Apache-2.0 correct (job-07.md:34 and :70 record a public **zkSecurity audit of the Stwo-Cairo verifier**, StarkWare, 2025-08-06, scoped to the verifier component, not the core Rust `stwo` prover; repo says external audit reports will be linked as published). job-14.md:38's "no established audit of the library or a given circuit" is defensible as written but should cross-reference job-07's finding and omit the omission of the zkSecurity audit. job-07.md:76 also records the repo's migration to `starkware-libs/proving`, unmentioned in job-14.
- **UNVERIFIED — Lurk (MIT; dormant, research-oriented) and Sonobe (MIT; experimental folding-scheme library, not a standalone STARK prover):** not mentioned anywhere in the repository (grep `Lurk|Sonobe` across docs/pq returns only job-14.md:38 itself); no repo record contradicts them, but no repo record supports them either. Perplexity could not verify them either.

**Q2 — Audit plan.** (b) REQUIRES MAINTAINER DECISION — AGREE. Governance item; consistent with roadmap.md:291 ("an audit plan" to reach 88). Correctly left for the maintainer.

**Q3 — Per-block verifier budget on FC2.** (b) REQUIRES MAINTAINER DECISION — AGREE. Policy choice; roadmap.md:291 and :296 match. Correctly marked.

**Q4 — Nullifier/membership relations.** (c) INTERNAL, left open — AGREE. The quoted question matches roadmap.md:194 verbatim ("the nullifier and what binds it to the spend key, the note commitment, the tree hash, arity and depth, and the public inputs"). No relations are fixed anywhere in the repo; confirmed by inspection. Correctly not a Perplexity question.

**Q5 — Nullifier set before/after MDBX.** (c) INTERNAL — AGREE. The quote matches roadmap.md:290 exactly ("Ship nullifier set and tree storage first with test vectors and reorg tests; the verifier last. Storage on MDBX after node slice 5."). Correctly answered from source.

**Q6 — Rust DEC acceptance / toolchain pinning.** Split marking AGREE; the DEC-0004 attribution is WRONG.
- **ERROR (corrected):** job-14.md:48 states "DEC-0004 judged a Rust toolchain a bad dependency for conceal-daemon" — this overstates DEC-0004's scope (also at roadmap.md:187 and job-07.md:9). DEC-0004 is transport-scoped: docs/DECISIONS.md:391 "Keep discovery on TCP/Levin; defer QUIC and any transport abstraction" (Accepted, deferral, 2026-11-16); its Decision section (:409–418) never mentions Rust; the only Rust mention is a quiche-specific library-selection note in Evidence (docs/DECISIONS.md:447 — "quiche BSD-2-Clause requiring a Rust toolchain"); the phrase "bad dependency for `conceal-daemon`" is quiche-specific (quic-transport-evaluation.md:152). formulaes.md:451 records this accurately ("No DEC issues a general Rust-toolchain judgement against `conceal-daemon`; DEC-0004 is transport-scoped"). job-07.md:95 and :124 already flag job-14.md:48 in the adversarial review.
- **AGREE — toolchain facts (external):** rustup supports a repository-level rust-toolchain.toml pinning the channel, components, targets and profile; Rust supports both Windows ABIs (MSVC for Visual Studio interoperability, GNU for MinGW/MSYS2); Tier 1 targets with official releases and testing include x86-64 Linux, x86-64 macOS, and x86-64 Windows MSVC and GNU; rust-toolchain.toml pins the toolchain but does not by itself make a build reproducible (lock Cargo.lock and pin build tools too). **Nuance — Perplexity could not independently verify these fields or the Tier 1 list**; held as repo-consistent but unverified externally. Repo has **no** rust-toolchain.toml yet (glob `**/rust-toolchain.toml` returns nothing), so this is prospective, which the answer implies rather than claims. "Lock Cargo.lock for reproducibility" is consistent.
- **(b) mark on DEC acceptance:** correct — no DEC accepts Rust (roadmap.md:190, :292; job-21.md:45). Stays a maintainer decision.

**Q7 — Link model and dependency-tree licence.** (b) REQUIRES MAINTAINER DECISION — AGREE. DEC-PQ-0005 accurately characterized: docs/pq/DECISIONS.md:192–209, Status Proposed (2026-12-10), "Code merged into conceal-core stays MIT" (:207), "Third-party libraries must be MIT-compatible" (:209). Correctly marked; not answered as fact.

### Other premise checks
- job-14.md:38's Plonky3-adjacent details verified internally: CMAKE_CXX_STANDARD 11 (CMakeLists.txt:10); Blockchain::checkTransactionInputs takes BlockInfo with height (Blockchain.cpp:384, `.height` used at :386 — files live in `src/CryptoNoteCore/`, not `src/cryptonote_basic/`); key_images_container / m_spent_keys (Blockchain.h:270, :281); MultisignatureOutputUsage struct (Blockchain.h:224–236; container keyed by uint64_t at :273; amount-keyed use Blockchain.cpp:721, :742); merkleRoot serialization (CryptoNoteSerialization.cpp:346 `"merkle_root"`, TransactionExtra.h:48); no STARK/FRI/Merkle/algebraic-hash code in src/ or include/ (grep returns only the two merge-mining merkleRoot field hits; zero in include/).
- Cross-references: job-21.md:44 (recursion feasible behind narrow C-compatible FFI) and job-21.md:47 (Least Authority audit covered the earlier non-recursive implementation and called for a follow-up after recursion; `Plonky3-recursion` specifically "hasn't been audited yet") — job-14 does not mention this recursion gap, which is a real gap given P2-3 depends on it.
- job-07.md P1-1 exists and its adversarial review (:95, :124) already flags job-14.md:48's DEC-0004 misattribution — job-14 should note the shared origin of this error.

### items not verified / still open
1. **Rust toolchain fields and Tier 1 list** — Perplexity could not independently verify (rustup docs, rustc platform-support). Held as unverified-but-plausible.
2. **Lurk / Sonobe** — unverified (no repo record, no external confirmation).
3. **Plonky3 licence** (MIT vs Apache-2.0 dual) — repo records dual per confidence.md:375; Perplexity could not verify.
4. **Least Authority chronology nuance** — initial report June 25, 2024; updates July 18 and Nov 7, 2024 (the firm's page states July 18 as final, Nov 7 as update).
5. **Job-14's Stwo context omission** — zkSecurity audit (Aug 2025, Stwo-Cairo verifier, scoped to component) and the `starkware-libs/proving` migration are recorded in job-07.md:34/:70/:76 but not in job-14.
6. Everything else in the Perplexity pass is verified: the Plonky3 audit (internal + external), the toolchain build/pinning context (internal repo facts), DEC-PQ-0005 characterization, and the open-questions quotes (roadmap.md:194, :290) all check out.

### REQUIRES MAINTAINER DECISION items (explicitly not answered as facts)
Q1 (library choice / ABI shape / FFI owner), Q2 (audit plan), Q3 (FC2 budget), Q6-DEC (Rust acceptance and whether any DEC supersedes the transport-scoped DEC-0004), Q7 (link model and dependency-tree licence under DEC-PQ-0005).

### Perplexity audit findings (adversarial, sequential)
- **A — Confirmed (with nuance):** Plonky3 audit dates — initial final report June 25, 2024, updated July 18, 2024 and November 7, 2024 (leastauthority.com blog and updated PDF). The firm's page says the final report was completed July 18 and updated Nov 7.
- **B — Not confirmed:** Winterfell licence/research characterization; Stwo Apache-2.0/production-use/verifier-audit scope; Lurk dormant; Sonobe experimental; Rust toolchain fields and Tier 1 list — all unverified by Perplexity on the evidence available.
- **C — Internal facts unaffected:** the repository's own records (confidence.md:375, formulaes.md:124/:504, job-21.md:47, progress.md:63) corroborate the Plonky3 audit existence; these are repo-internal, not external, claims and remain as recorded.

### Suggested corrections (for the maintainer / file owner — no files changed by this pass)
1. job-14.md:38 — remove "no established core audit"; state the Least Authority final report (completed July 18, 2024, updated November 7, 2024; initial report June 25, 2024; dual MIT/Apache-2.0; Keccak AIR reviewed, no issues found); cross-reference job-07's zkSecurity Stwo-Cairo verifier audit (Aug 2025; scoped to the verifier component) and the Plonky3-recursion unaudited gap (job-21.md:47).
2. job-14.md:48 — correct the DEC-0004 attribution to transport-scoped (docs/DECISIONS.md:391-463; quiche-specific note at :447; quic-transport-evaluation.md:152; formulaes.md:451); the same error appears at roadmap.md:187 and job-07.md:9 — flag rather than edit.
3. job-14.md — add a note that the stable Rust working assumption is recorded as Proposed-but-not-accepted (roadmap.md:190; formulaes.md:452), not DEC-accepted.
4. job-14.md — note the `starkware-libs/proving` migration (job-07.md:76) is not recorded in job-14's Stwo context.

## Maintainer decisions (cross-reference from Job 07 Q1–Q7)

Recorded 2026-12-12 (America/Toronto). Existing Perplexity and qwen4 passes above are preserved verbatim; confidence remains 20, Job 14 remains `not started`, and `DEC-PQ-0001`..`0009` in [DECISIONS.md](DECISIONS.md) remain Proposed.

- **Q3 (Per-block FC2 verifier budget) — anchored by [job-07.md](job-07.md) Q4:**
  - Two named modest-node floors: **2 vCPU / 4 GB x86-64 VPS** and **Raspberry Pi 4 (4 GB)** as the stricter floor.
  - Proposed budget (to be replaced by `P1-1` measurements): steady-state block verification `<= ~10%` of the 120 s block time (`DIFFICULTY_TARGET = 120`, `src/CryptoNoteConfig.h:50`) plus practical IBD sync time for a stated chain length (reporting verifier time per proof and per full block, peak RAM, and total IBD sync time across single-core/multi-core and typical/full blocks).
- **Q4 (Nullifier and membership relations) — answered by [job-07.md](job-07.md) Q3** (maintainer-selected for `P1-1`, pending accepted DEC; formulas collected in [formulaes.md](formulaes.md)):
  - **Commitment:** `cm = H(dom_cm || pk_spend || rho || denom)` with `pk_spend = H(dom_pk || sk)`, `rho` derived deterministically from wallet/ephemeral seed and tx output index (not an RNG), no separate blinding factor for public denominations ([DEC-PQ-0001](DECISIONS.md) Proposed), and fixed constant domain tags (`dom_cm`, `dom_pk`, `dom_nf`) that include `crypto_suite_id`.
  - **Nullifier:** `nf = H(dom_nf || sk || cm || leaf_index)`. Binding `leaf_index` imposes a consensus/storage invariant directly tied to `P2-1c` reorg tests: **the note tree never reuses a leaf index, and reorgs must reproduce the exact leaf order.**
  - **Public inputs & tx binding:** `(root, nf, denom, tx_binding_hash)`, where `tx_binding_hash` is mandatory and covers outputs, fee, tx version, `crypto_suite_id`, and all sibling input nullifiers (canonical platform-independent byte encoding to be pinned in the DEC). A **tree-root validity window policy** (which recent roots nodes accept across reorgs) is a required DEC item.
  - **Tree shape & granularity:** Binary note tree to start (arity 4 benchmarked as alternative; final fixed depth per denomination deferred until `P0-4` in [job-06.md](job-06.md) measures chain counts); one proof per input for the first suite (with per-input proof size vs. `CRYPTONOTE_MAX_TX_SIZE_LIMIT = 99,400` B / `CRYPTONOTE_BLOCK_GRANTED_FULL_REWARD_ZONE = 100,000` B determining whether aggregation in `P2-3` / [job-21.md](job-21.md) is required).
- **Q1 / Q2 / Q7 — Plonky3 stack selection and verifier-panic constraint (from [job-07.md](job-07.md) Q1):**
  - Maintainer stack choice is **Plonky3** (dual MIT/Apache-2.0, compatible with [DEC-PQ-0005](DECISIONS.md) Proposed); Least Authority's 2024 audit predates recursion and `plonky3-recursion` remains unaudited.
  - Upstream `Plonky3/Plonky3` README (`Known issues`, verified at `0d803737`, tracing to Least Authority Issues D, E, F and Suggestion 1, Partially Resolved via PR #387) states that **the verifier may panic on certain malformed proofs** and instructs integrators accepting untrusted proofs to wrap `verify` in `catch_unwind`.
  - **Q1 (C ABI / FFI):** the narrow C ABI boundary must wrap verification in `catch_unwind` and map any caught panic to a deterministic proof-rejection error code (never unwinding across FFI).
  - **Q2 (Audit plan):** malformed-proof verifier panics must be scoped as both **consensus** and **DoS** risks in the audit plan, alongside any custom Poseidon2 AIR and recursive verifier (`plonky3-recursion`).
  - **Q7 (Linking model / licence):** the panic/DoS surface informs the still-open choice between in-process verification (with `catch_unwind` and `panic = "unwind"`) and out-of-process verifier isolation; dependency-tree licence verification under [DEC-PQ-0005](DECISIONS.md) remains open.
- **Q6 & Q7 (Rust DEC and link model) — linked to Proposed [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1):**
  - **Stage 1 ([DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) Proposed):** Accepts Rust for the separate `P1-1` benchmark repository ([DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark) Proposed) only, not linked into `conceal-daemon`. Clarifies that `DEC-0004` (`docs/DECISIONS.md:391`, quiche-specific Rust note at `:447`) is transport-scoped and not superseded.
  - **Stage 2 (separate future DEC — Rust in `conceal-daemon`):** Gated on all of: `P1-1` targets met on Job 07 Q4 named hardware; green CI on four platforms (Linux, macOS, MinGW/MSYS2 GNU, Visual Studio MSVC) building the Rust crate behind the C ABI; a decided link model (in-process vs. out-of-process) and dependency licence review under [DEC-PQ-0005](DECISIONS.md#dec-pq-0005-licence-of-pq-code-in-conceal-core); a named FFI owner (Q1); and `catch_unwind` panic containment at the C ABI boundary.
- **Still open in Job 14:** Q1 (exact C ABI shape and FFI owner), Q2 (audit plan), Q3 (measured FC2 verifier budget replacing the proposed `<= ~10%` target), Q6 (Stage 2 Rust DEC acceptance for `conceal-daemon`, exact stable Rust version, and Windows MSVC/GNU ABI choices), Q7 (in-process vs. out-of-process linking and dependency-tree licence audit under [DEC-PQ-0005](DECISIONS.md#dec-pq-0005-licence-of-pq-code-in-conceal-core)).

Last updated: 2026-12-12, because Q3 was anchored to Job 07 Q4's modest-node FC2 floors and `<= ~10%` of 120 s budget (`DIFFICULTY_TARGET = 120`, `src/CryptoNoteConfig.h:50`) and Q6/Q7 were linked to Proposed [DEC-PQ-0009](DECISIONS.md#dec-pq-0009-rust-accepted-for-the-p1-1-benchmark-only-stage-1) (Stage 1 benchmark only; Stage 2 daemon verifier gates) and Proposed [DEC-PQ-0008](DECISIONS.md#dec-pq-0008-separate-repository-for-the-p1-1-stark-benchmark). Earlier on 2026-12-12: Q4 was cross-referenced to the maintainer's Job 07 Q3 spend statement and the Plonky3 verifier-panic constraint (`catch_unwind`, consensus/DoS audit risk) was recorded for Q1, Q2 and Q7. Existing Perplexity/qwen4 passes, confidence score (20), job status (`not started`), and `DEC-PQ-0001`..`0009` (Proposed) are unchanged.
