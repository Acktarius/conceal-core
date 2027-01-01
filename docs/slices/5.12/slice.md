# Slice 5.12 — Persisted secondary indexes

- **Status:** open. Opened 2026-12-30. No design and no code yet. Ships in the same release as [slice 5.1](../5.1/slice.md) (owner, 2026-12-31).
- **Last updated:** 2026-12-31, because a classic-backend measurement showed a full index rebuild takes 487 s against 3.6 s with caches, so the owner made this slice part of the 5.1 release. Earlier the same day, because the owner set one delivery workflow for every slice (red, third-party agent code, green, lint, orchestrator verification, human review, human commit and push). Earlier, 2026-12-30: because slice 5.1 rebuilds these indexes from stored blocks at startup, and this folder records the later persist step.
- **Fork:** no. Local lookup speed only. Chain bytes and consensus rules stay the same.
- **Decision:** none yet.

## Goal

Persist the secondary indexes that [slice 5.1](../5.1/slice.md) rebuilds at startup from stored MDBX blocks: outputs, multisig outputs, `DepositIndex`, `InvestmentIndex`, payment-id, timestamp, generated-transactions, and message indexes.

Without this slice an MDBX start would rebuild those indexes in memory on every start, as `ack/wallet` `rebuildMdbxIndex` did (`src/Blockchain/BlockchainInit.cpp:41` at `5310a9be`). `ack/wallet` worked around that by serializing indexes into `meta`, which reached 1.24 GB. Measured 2026-12-31 on the classic backend at height 2,226,561: the rebuild (`rebuildCache`) took 487 s, the cached load 3.6 s ([slice 5.1 progress](../5.1/progress.md)). This slice ships in the same release as 5.1 so MDBX does not start slower than `--no-mdbx`.

Direction (to be designed): indexes are MDBX tables updated in the same write transaction as each block push or pop, so they can never drift from the blocks. No large values in `meta` ([DEC-0023](../../DECISIONS.md#dec-0023-mdbx-keys-are-big-endian-and-use-the-default-byte-order-comparator)). The 5.1 rebuild path stays as the fallback.

## Depends on

[Slice 5.1](../5.1/slice.md). Same release as 5.1 and [slice 5.11](../5.11/slice.md).

## Scope

Placeholder. Detail waits until 5.1 stores blocks, hashes, transactions, spent key images, and meta.

## Out of scope

- Changing 5.1 tables or keys.
- Migration tooling (slice 5.11).
- Checkpoints and `poolstate.bin` (they stay files in 5.1).

## Done so far

- 2026-12-30: placeholder opened with slice 5.1 ([progress.md](progress.md)).
- 2026-12-31: moved into the 5.1 release after the startup measurement.

## Done when

- [ ] Each listed index is stored and loaded without a full rebuild on a healthy MDBX directory.
- [ ] A missing or stale persisted index rebuilds from stored blocks.
- [ ] Each index is written in the same write transaction as the block push or pop, and a rollback parity test covers it on reopen.
- [ ] MDBX startup with persisted indexes is measured against the classic cached start and recorded in [progress.md](progress.md).
- [ ] Lookup results match the 5.1 rebuild path.
- [ ] Unit tests on new and touched code.
- [ ] The roadmap Status row is ticked.

### Delivery workflow

Every step is required, in this order. Record each in [progress.md](progress.md).

- [ ] **Red:** the tests for this slice are written first and fail without the change.
- [ ] **Code:** the change is written by a third-party coding agent, not by the orchestrator.
- [ ] **Green:** the same tests pass with the change, and the suites named above pass.
- [ ] **Lint:** clang-format and clang-tidy are clean on new first-party files and on touched lines.
- [ ] **Orchestrator verification:** the orchestrator (Perplexity Computer or the Cursor agent) reruns the tests and lint and checks the diff against this slice's scope.
- [ ] **Human review** of the diff.
- [ ] **Commit and push by a human**, after that review.
