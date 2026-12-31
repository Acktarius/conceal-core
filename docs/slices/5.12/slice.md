# Slice 5.12 — Persisted secondary indexes

- **Status:** placeholder. Opened 2026-12-30. No design and no code yet.
- **Last updated:** 2026-12-30, because slice 5.1 rebuilds these indexes from stored blocks at startup, and this folder records the later persist step.
- **Fork:** no. Local lookup speed only. Chain bytes and consensus rules stay the same.
- **Decision:** none yet.

## Goal

Persist the secondary indexes that [slice 5.1](../5.1/slice.md) rebuilds at startup from stored MDBX blocks: outputs, multisig outputs, `DepositIndex`, `InvestmentIndex`, payment-id, timestamp, generated-transactions, and message indexes.

Until this slice lands, an MDBX start rebuilds those indexes in memory, as `ack/wallet` `rebuildMdbxIndex` did (`src/Blockchain/BlockchainInit.cpp:41` at `5310a9be`).

## Depends on

[Slice 5.1](../5.1/slice.md).

## Scope

Placeholder. Detail waits until 5.1 stores blocks, hashes, transactions, spent key images, and meta.

## Out of scope

- Changing 5.1 tables or keys.
- Migration tooling (slice 5.11).
- Checkpoints and `poolstate.bin` (they stay files in 5.1).

## Done so far

- 2026-12-30: placeholder opened with slice 5.1 ([progress.md](progress.md)).

## Done when

- [ ] Each listed index is stored and loaded without a full rebuild on a healthy MDBX directory.
- [ ] A missing or stale persisted index rebuilds from stored blocks.
- [ ] Lookup results match the 5.1 rebuild path.
- [ ] Unit tests and lint on new and touched lines.
- [ ] The roadmap Status row is ticked.
