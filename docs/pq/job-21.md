# Job 21 — P2-3. Aggregation and pruning

**Source:** docs/pq/roadmap.md § P2-3. Confidence: 20. Fork: yes. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Deliver mandatory recursive block-level proof aggregation and prune individual proofs after a finality depth (§7.3). The proposed approach: measure recursion in P1-1; define the block field with DEC-PQ-0007; pruning only after node slice 5. To reach 88: recursion support and cost measured; block format DEC; miner and pool workflow; trust model for pruned nodes. Status-table note: after node slice 5.

## Current state (Today)
- Needs recursive STARKs, a block field (`Block` has none), and a pruning store.
- Storage is `blocks.dat` SwappedVector; MDBX is node slice 5.

## How to reach 88
- Recursion support and cost measured.
- Block format DEC.
- Miner and pool workflow.
- Trust model for pruned nodes.

## Flags & constraints
No Flags line in this job's section. Constraint (working assumption, not a decision), verbatim from the roadmap: "the tree stays C++11 (`CMAKE_CXX_STANDARD 11`). Recursive aggregation will probably be Rust behind the same narrow interface as P2-1c, not a C++11 library inside the daemon. No DEC accepts Rust yet."

## Open questions (gap)
1. What is the block format DEC (the aggregate field, with DEC-PQ-0007)?
2. What is the miner and pool workflow?
3. What is the trust model for pruned nodes, and what is the finality depth?
4. Is recursion done in the same Rust stack behind the same interface as P2-1c, and is that accepted by a DEC?
5. Does the chosen stack's recursion have an audit? Plonky3's recursion project says it has not been audited.

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity. Roadmap status remains ⬜.

## Answers (Perplexity pass)

Perplexity pass run 2026-12-11. Markings: (a) EXTERNAL-FACT answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity. Where a question is a decision, the external facts Perplexity returned are listed as decision input only, not as the answer.

1. "What is the block format DEC (the aggregate field, with DEC-PQ-0007)?" — (b) REQUIRES MAINTAINER DECISION (the DEC does not exist yet; it is this job's deliverable). Perplexity's external input: there is no single standard for putting aggregated or recursive proofs into blocks; designs choose among including the proof itself, a compact commitment to a separately transported proof, or keeping the proof outside the block in a settlement transaction. Common fields: proof bytes or proof commitment; public statement/inputs (previous and new state roots, batch or transaction-data root, sometimes withdrawal root or block range); scope and ordering (block number, start/end sequence numbers); verifier identity (verifying-key or aggregation-key hash, circuit/program or configuration hash); and a format or proof-system version byte with a policy for unknown versions (typically reject or ignore per protocol).

2. "What is the miner and pool workflow?" — (b) REQUIRES MAINTAINER DECISION (project-specific workflow). Perplexity's external input: if blocks must carry an aggregated recursive proof, the protocol must define who constructs the proof, what data and verifier version it commits to, how it is checked, and whether proving is part of block production or a separate role. Common adaptations: specify and version the proof interface (statement, public inputs, aggregation format, verification-key/circuit identifiers, activation height) with compatible verification logic live before activation; separate mining from proving where possible (a pool operates or contracts a prover service while miners keep producing shares, and the pool submits only blocks meeting the new requirement); distribute canonical block candidates and job parameters to provers, with the coordinator checking returned proofs before inclusion; plan for proving latency and failure (benchmark proving time, capacity-plan, queue jobs, define fallback for stale jobs or unavailable provers).

3. "What is the trust model for pruned nodes, and what is the finality depth?" — Split:
   - (a) EXTERNAL-FACT (standard models): a pruned node's storage policy is separate from its trust model. Documented models: full validation with pruned storage (verify everything, delete what is no longer needed; archive nodes needed for old-state queries); light-client verification (headers checked against a trusted or consensus-verified header chain, data fetched from peers); checkpoint/weak-subjectivity sync (start from a recent trusted checkpoint instead of replaying from genesis); external history providers (archives, torrents, Portal Network — Ethereum's history-expiry roadmap names these sources for expired history, with answers ideally independently checked).
   - (b) REQUIRES MAINTAINER DECISION for this project's finality depth. External reference point from Perplexity: Ethereum finality is roughly two epochs after the relevant checkpoint (one epoch to justify, the next to finalize; an epoch is 32 slots ≈ 6.4 minutes, so ≈ 64 slots / ≈ 12.8 minutes, longer if participation is low); LMD-GHOST selects the head while Casper FFG supplies finality; EIP-4444 sets a 14,299-epoch (about one year) retention window for execution headers, bodies, and receipts, which clients may prune locally and must stop serving over p2p.

4. "Is recursion done in the same Rust stack behind the same interface as P2-1c, and is that accepted by a DEC?" — Split:
   - (a) EXTERNAL-FACT (feasibility): Perplexity confirms recursion is feasible behind a narrow C-compatible FFI, with the Rust library owning the proof lifecycle and exposing a coarse-grained API (e.g. `create_context`, `prove_base`, `prove_next_layer`/`aggregate`, `verify`, `free`), opaque handles and byte buffers across the boundary, stable error/status codes, and boundary tests for panic containment, cancellation, concurrency, and resource limits. Plonky3's recursion is documented in the separate `Plonky3-recursion` project (recursive verification of uni-STARK/batch-STARK proofs, chaining and aggregating recursive layers). Perplexity could not verify recursion support for Lasso/Javy or RISC Zero from the returned sources.
   - (b) REQUIRES MAINTAINER DECISION: whether the same stack as P2-1c is chosen, and whether a DEC accepts it — the job's own constraint line states "No DEC accepts Rust yet," so this needs a maintainer/DEC action, not a web search.

5. "Does the chosen stack's recursion have an audit? Plonky3's recursion project says it has not been audited." — (a) EXTERNAL-FACT, and Perplexity confirms the premise: Least Authority's 2024 Plonky3 audit (report finalized November 2024) covered the earlier, non-recursive STARK implementation, left some findings partially resolved or unresolved, and specifically called for a follow-up audit after recursion and other major features were added; the separate `Plonky3-recursion` repository states it is under active development and "hasn't been audited yet," warning against production use. Other stacks per Perplexity: SP1 recursion (Succinct) was listed in Veridise's audit archive as a June 2024 engagement — not evidence about Lasso; Lasso's and the MIR/ethSTARK lineage's audit status could not be established from the returned sources; RISC Zero's security documentation lists its recursion prover's latest audit as October 31, 2023, with scope and version mattering.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Read-only qwen4 verification (`llamacpp/qwen4-35b-a3b-hermes` via opencode_2) of the Perplexity pass above and the open questions, adversarially audited via sequential Perplexity calls. Verdicts: AGREE / DISAGREE / UNVERIFIED with citations. Questions 1, 2, 3(b), 4(b) are REQUIRES MAINTAINER DECISION — verdicts below apply only to factual claims embedded in each answer; no DEC is answered as a fact.

#### Internal claims verified

- **Source/confidence/fork (:3) — AGREE.** roadmap.md:380 (`### P2-3. Aggregation and pruning — 20`); status table row roadmap.md:77 (`P2-3 | ⬜ | Aggregation and pruning | 2 | 20 | yes | After node slice 5`).
- **§7.3 plan ref (:6) — AGREE.** roadmap.md:382 verbatim ("mandatory recursive block-level proof aggregation and prune individual proofs after a finality depth (§7.3)"); plan doc `docs/pq/02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md`:216 section 7.3, mitigations at :229-230.
- **'after node slice 5' (:6) — AGREE.** roadmap.md:77 Note column; roadmap.md:5 ("Pruning and new chain stores come after node slice 5 (MDBX)").
- **`Block` has no proof field (:9) — AGREE.** roadmap.md:383 verbatim; `include/CryptoNote.h:66-77` — BlockHeader carries majorVersion/minorVersion/nonce/timestamp/previousBlockHash; Block adds baseTransaction/transactionHashes; no `aggregate|aggregation|proof` matches in include/CryptoNote.h; confidence.md:293.
- **Storage/MDBX (:10) — AGREE.** roadmap.md:383; `src/CryptoNoteConfig.h:139` (`CRYPTONOTE_BLOCKS_FILENAME[] = "blocks.dat"`); `src/CryptoNoteCore/Blockchain.h:290` (`using Blocks = SwappedVector<BlockEntry>;`); node roadmap docs/roadmap.md:12, :36 (Slice 5 MDBX).
- **How-to-reach-88 list (:12-16) — AGREE.** roadmap.md:385 verbatim ("recursion support and cost measured; block format DEC; miner and pool workflow; trust model for pruned nodes").
- **Constraint quote (:19) — AGREE.** roadmap.md:386 exact match; `CMAKE_CXX_STANDARD 11` at CMakeLists.txt:10; "same narrow interface as P2-1c" matches roadmap.md:290 (P2-1c "narrow C ABI").
- **Five open questions (:22-26) — AGREE.** roadmap.md:388-392, all five match verbatim.
- **'Roadmap status remains ⬜' (:29) — AGREE.** roadmap.md:77 Done column ⬜.
- **Confidence 20 cross-refs — AGREE.** confidence.md:41; formulaes.md:361, :374, :377.
- **Cross-references (job-07.md:75, job-14.md:79 → job-21.md:44/:47) — AGREE.** line numbers match.

#### Q1 — Block format DEC (b) — maintainer decision stands

- Classification (b) AGREE; maintainer decision stands. Nuance: **DEC-PQ-0007 exists (Proposed, DECISIONS.md:280/283)** but only fixes that the block header carries the aggregate proof field when P2-3 lands — it does not define the wire format (DECISIONS.md:295; confidence.md:195-196). The wording "the DEC does not exist yet" could misread as DEC-PQ-0007 not existing; suggested precision recorded below.
- "No single standard for proofs-in-blocks" — **UNVERIFIED** (negative/general claim; treated as reasonable, not falsifiable by one source).
- Design-survey framing (proof bytes vs compact commitment vs settlement-transaction, common fields) — **AGREE** (general practice; Bitquery/GoldRush rollup verifier input patterns). Version-byte/unknown-version policy is generic engineering practice, not tied to one citable source.

#### Q2 — Miner and pool workflow (b) — maintainer decision stands

- Classification (b) AGREE. All external input is general design advice; UNVERIFIED as fact (no specific external fact to verify). Consistent with industry analogues (separate prover service; coordinator checks returned proofs). Not presented as a sourced fact.

#### Q3a — Pruned-node models (a, external) — AGREE with header correction

- Full validation with pruned storage / archive nodes needed for old-state queries — **AGREE** (EF blog, July 2025 partial-history-expiry post).
- Checkpoint/weak-subjectivity sync — **AGREE** (EIP-4444: "Clients MUST use a valid Weak Subjectivity Checkpoint to bootstrap… 'checkpoint sync'").
- External history providers (archives, torrents, Portal Network, The Graph) — **AGREE in substance**: EIP-4444 names torrent magnet links/IPFS/Portal Network/The Graph for expired history; "ideally independently checked" is consistent with its guidance that independent organizations seed history.
- **HEADER CORRECTION:** the recorded answer's "light-client verification (headers checked against a trusted or consensus-verified header chain…)" is AGREE as light-client verification, but note that under EIP-4444 headers are NOT exempt — all three (headers, bodies, receipts) expire at the retention window. Under the July 2025 *partial pre-Merge* expiry only pre-Merge data was removed; headers remain served then. The full rolling EIP-4444 window (Draft) prunes all three.
- "Light-client verification" overall — AGREE (EF blog: execution layer continues to provide headers under partial pre-Merge expiry).

#### Q3b — Finality depth (b, maintainer) — standards facts AGREE, one genuine DISAGREE

- "Finality ≈ two epochs after the relevant checkpoint (one to justify, the next to finalize; ~12.8 min; 32 slots × 12s)" — **AGREE with timing caveat** (checkpoint-to-finality interval; blocks later in an epoch may wait longer for the next checkpoint). ethereum.org Gasper page + eth2book.
- "Longer if participation is low" — **AGREE** (ethereum.org Gasper: too-few scenario; inactivity leak after 4 epochs).
- "LMD-GHOST selects the head; Casper FFG supplies finality" — **AGREE** (eth2book; ethereum.org).
- "EIP-4444 sets a 14,299-epoch (about one year) retention window" — **DISAGREE on the duration.** Canonical EIP-4444 (fetched this session): `HISTORY_PRUNE_EPOCHS` = **14,299 epochs** (all three: headers/bodies/receipts; clients MAY locally prune, SHOULD NOT serve over p2p). At 32 slots × 12 s = 384 s/epoch: 14,299 × 384 = 5,490,816 s ≈ **63.6 days ≈ 2.1 months**, not one year. One year ≈ 82,125 epochs — the secondary-source figure (The Block, EIP Fun, cryptobriefing), not the canonical EIP. The job pairs the canonical epoch count with a non-canonical duration. **Note:** EIP-4444 is **Draft**; only partial pre-Merge expiry (July 2025) has shipped — full rolling expiry remains ongoing (EF blog; EIP-7927). The spec section uses "SHOULD NOT" for p2p serving (the abstract says "must").
- "Clients may prune locally and must stop serving over p2p" — **AGREE (minor nuance)** (abstract "must"; spec section "SHOULD NOT").

#### Q4a — Recursion feasibility (a, external) — AGREE with corrections

- Recursion feasible behind a narrow C-compatible FFI (Rust owns the proof lifecycle; `create_context`/`prove_base`/`prove_next_layer`/`aggregate`/`verify`/`free`; boundary tests) — **UNVERIFIED as a citation** (illustrative engineering guidance; Plonky3-recursion repo exposes no C ABI — its `recursion.rs` is native Rust). Consistent with P2-1c's own "narrow C ABI" plan (roadmap.md:290), not an external fact.
- Plonky3 recursion documented in `Plonky3-recursion` (recursive verification of uni-STARK/batch-STARK proofs) — **AGREE** (README: "Plonky3 native support for recursive STARK verification…"; benchmarks page; `recursion.rs` entry point).
- **CORRECTION (job-21.md:44):** the sentence "Perplexity could not verify recursion support for Lasso/Javy or RISC Zero" overstates — **RISC Zero recursion is publicly documented** (dev.risczero.com "Recursive Proving": "unbounded computation size, constant proof size, proof aggregation…"; `lift`/`join`/`resolve` recursion programs). Perplexity audit confirmed AGREE. Narrow the unverified claim to **Lasso/Javy** (recursion status unestablished there); do not leave RISC Zero as unverified.
- Lasso/Javy recursion support — **UNVERIFIED** (not established).

#### Q4b — Same Rust stack + DEC acceptance (b) — maintainer decision stands

- **AGREE.** Correctly not answered as fact. roadmap.md:386: "No DEC accepts Rust yet." All DEC-PQ entries are Proposed (DECISIONS.md:283; README.md:41). Maintainer/DEC action, not a web fact.

#### Q5 — Audit status (a, external) — AGREE with date nuance

- Least Authority 2024 Plonky3 audit (report finalized November 2024) — **AGREE with nuance.** Final report completed **July 18, 2024**, updated final report delivered **November 7, 2024** (leastauthority.com blog + PDF titled "Updated Final Audit Report: 7 November 2024"). "Finalized November 2024" is defensible as the update date but imprecise.
- Covered the earlier, non-recursive STARK implementation — **AGREE.** Audit covered Plonky3 core (uni-stark, FRI, challenger) at 2024 revisions.
- Some findings partially resolved/unresolved — **AGREE.** Report status table: Issues B, D, E, F "Partially Resolved"; Suggestions 2 and 6 "Unresolved."
- Follow-up audit recommended after recursion added — **AGREE, verbatim.** "We recommend performing a comprehensive, follow-up audit once the codebase is updated — that is, after the addition of a recursive layer… as well as the completion of circle-FRI."
- `Plonky3-recursion` README — **AGREE, verbatim:** "⚠️ This codebase is under active development and hasn't been audited yet… not recommend[ed] in any production software."
- SP1 recursion (Succinct) — **AGREE.** Veridise archive: "Succinct: SP1 Recursion | Jun 2024 | Rust"; report: audit ran June 3–17, 2024, published July 18, 2024. Not evidence about Lasso.
- Lasso / MIR-ethSTARK audit status — **UNVERIFIED** (consistent; job file already says so).
- RISC Zero recursion-prover audit (Oct 31, 2023) — **AGREE.** dev.risczero.com security-model (api/1.2, api/2.3): "Recursion Prover | 10/31/2023". Caveat: component-table audits are per-component and dated — Veridise phase 1 (Jul 29–Oct 14, 2024) covered "the recursive STARK-to-STARK and STARK-to-SNARK circuits" (veridise.com/audits-archive/company/risc-zero/zkvm-2025-02-24). Scope/version mattering is correct.

#### Items not verified / still open

1. "No single standard for proofs-in-blocks" (Q1) — negative/general claim; unfalsifiable, treated as reasonable.
2. Q2 external input (miner/pool workflow adaptations) — generic design advice.
3. Q4a FFI API shape (`create_context` etc.) — illustrative, not tied to a citable source; Plonky3-recursion exposes no C ABI.
4. Lasso/Javy recursion support and Lasso/MIR-ethSTARK audit status — unestablished by any source found.
5. "Perplexity pass run 2026-12-11" (job-21.md:33) — internal metadata; plausible (roadmap.md:7) but not independently verified.
6. EIP-4444 Draft status and partial-expiry-shipped distinction — flagged; not resolved by this pass (per canonical spec).
7. All maintainer decisions — remain open by design.

#### Perplexity audit findings (sequential)

- **Audit 1 (Q3b):** EIP-4444 14,299 epochs — **AGREE** (canonical spec; 14,299 × 384 s ≈ 63.6 days, not one year). One-year/82,125 figure — **DISAGREE** (secondary sources; superseded by canonical parameter). Draft status — **AGREE**; July 2025 = partial pre-Merge expiry, not full rolling expiry — **AGREE**.
- **Audit 2 (Q5/Plonky3-recursion):** Least Authority final report July 18, 2024, updated Nov 7, 2024 — **AGREE**; follow-up audit recommendation — **AGREE**; report findings partially resolved — **AGREE**; Plonky3-recursion README "under active development, hasn't been audited yet" — **AGREE**, verbatim.
- **Audit 3 (Q5):** Veridise archive "Succinct: SP1 Recursion | Jun 2024 | Rust" — **AGREE**; RISC Zero recursion-prover audit 10/31/2023 — **AGREE**; RISC Zero recursion publicly documented (lift/join/resolve) — **AGREE** (corrects the recorded "could not verify" claim).
- **Audit 4 (Q3a/Q3b):** Checkpoints finalized ~two epochs / ~12.8 min — **AGREE with timing caveat**; EIP-4444 Weak Subjectivity Checkpoint bootstrap — **AGREE**; **headers are NOT exempt** under EIP-4444 (all three expire at the retention window) — **DISAGREE** as stated in the child's nuance; EF blog partial pre-Merge expiry (July 2025) — **AGREE** (headers continue under partial pre-Merge expiry).

#### Suggested corrections

- **job-21.md:41** — the one genuine factual error: "14,299-epoch (about one year)" → "14,299-epoch (≈ 64 days; the canonical EIP is still Draft and the one-year/~82,125-epoch figure circulates in secondary sources as a proposed revision)". Also record: the full rolling EIP-4444 window covers headers/bodies/receipts (spec section uses SHOULD NOT for p2p serving); only partial pre-Merge expiry shipped July 2025.
- **job-21.md:35** — clarify DEC-PQ-0007 exists (Proposed); the block-format DEC does not yet exist — it fixes only that the block header carries the aggregate proof field.
- **job-21.md:47** — "report finalized November 2024" → "final report completed July 18, 2024; updated final report delivered November 7, 2024".
- **job-21.md:44** — narrow "could not verify recursion support for Lasso/Javy or RISC Zero" → RISC Zero recursion is publicly documented (audit exists; Veridise 2024 recursion-circuit audit); only Lasso/Javy recursion remains UNVERIFIED.
- **Optional caveats:** EIP-4444 is Draft (not shipped); only partial pre-Merge expiry shipped July 2025; Veridise SP1 report published July 18, 2024 (audit ran June 3–17, 2024); RISC Zero component-table audit 10/31/2023 is per-component (later recursion-circuit audits exist).

**Bottom line:** one genuine factual DISAGREE in the recorded Perplexity pass (14,299 epochs ≈ 2.1 months, not "about one year") plus a header-exemption nuance the child recorded imprecisely, and a recorded sentence overstating the RISC Zero unverified claim (recursion is public and audited). All other external facts verified AGREE. All maintainer decisions remain REQUIRES MAINTAINER DECISION.
