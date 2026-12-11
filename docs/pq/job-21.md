# Job 21 — P2-3. Aggregation and pruning

**Source:** docs/pq/roadmap.md § P2-3. Confidence: 20. Fork: yes.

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