# Slice 5.09 — One block-pop path for reorg and rollback

- **Status:** open. Opened 2026-12-31. Documentation only; no source or test change yet.
- **Last updated:** 2026-12-31, because the owner set one delivery workflow for every slice (red, third-party agent code, green, lint, orchestrator verification, human review, human commit and push). Earlier, 2026-12-31: because the slice opened after a review of rollback handling for [slice 5.1](../5.1/slice.md), prompted by nullcrypto's note that rollback was where `ack/wallet` MDBX went wrong.
- **Fork:** no. Local index consistency after a pop. Block validity, consensus rules, P2P, and RPC are unchanged.
- **Decision:** none yet. A DEC entry is added only if the fix changes behaviour beyond restoring consistency.

## Goal

`Blockchain` has two ways to remove the top block, and they undo different state. After this slice one shared helper undoes every index, and the only difference between the two callers is whether the block's transactions go back to the pool.

## Problem

On `development` at `32741c3c`:

| Step | `popBlock` (reorg, `src/CryptoNoteCore/Blockchain.cpp:3217`) | `removeLastBlock` (`rollbackBlockchainTo`, `:3616`) |
| --- | --- | --- |
| Transactions back to pool (`saveTransactions`) | yes | no (intended: rollback drops them) |
| `popTransactions` (spent keys, outputs, tx map) | yes | yes |
| `m_timestampIndex`, `m_generatedTransactionsIndex` | yes | yes |
| `m_depositIndex.popBlock()` | yes | **no** |
| `m_upgradeDetectorV2` … `V8` `blockPopped()` | yes | **no** |
| `m_blocks.pop_back()`, `m_blockIndex.pop()` | yes | yes |

`rollbackBlockchainTo` (`:3575`) is reached from:

- `Blockchain::init` when the current checkpoint is invalid (`:605-612`);
- `core::rollback_chain_to` (`src/CryptoNoteCore/Core.cpp:109-111`), called by the daemon console command `rollback_chain <height>` (`src/Daemon/DaemonCommandsHandler.cpp:36`, `:315-338`).

After a rollback, `m_depositIndex` keeps one entry per removed block, so deposit amount and interest totals at the top no longer match the chain until the index is rebuilt at restart. The upgrade detectors keep state for blocks that no longer exist. The practical effect of the detector gap on height-only upgrades is `TODO: verify` in the regression test.

## Relation to slice 5.1

`ack/wallet` had the same split and a storage pop that did not mirror the push: `MDBXBlockchainStorage::removeCompleteBlock` (`src/Storage/MDBXBlockchainStorage.cpp:218-251` at `5310a9be`) deleted from `heights`, `block_entries`, `block_headers`, and `filter_records` only, left `spent_key_images` and `block_heights` untouched, and ignored every `mdbx_del` result. In-memory maps were rolled back, so the damage showed after a restart. Slice 5.1 builds its storage pop on the single path from this slice. 5.1 depends on 5.09.

## Scope

1. One private helper that undoes every index for the top block. `popBlock` calls it with "return transactions to pool"; `removeLastBlock` calls it without.
2. Keep every call site and public signature.
3. clang-format and clang-tidy on the touched functions only.

## Out of scope

- Storage backends and MDBX (slice 5.1).
- Changing what `rollbackBlockchainTo` does with the removed transactions.
- The `rollback_chain` console command itself.

## Test plan

1. **Regression, fails today.** Push N blocks that include a deposit, call `rollbackBlockchainTo(K)`, and compare `DepositIndex` totals (`fullDepositAmount`, amount and interest at the top height) with a chain pushed straight to K. Must fail with the fix disabled.
2. **Parity.** After `rollbackBlockchainTo(K)` and after a reorg to the same height, every index (spent keys, outputs, tx map, timestamp, generated transactions, deposit index) matches a chain pushed straight to K.
3. **Upgrade detectors.** Rollback across an upgrade height leaves detector state equal to a chain pushed straight to K.
4. **Suites.** `UnitTests` locally with a throwaway `HOME`; `CoreTests` as recorded in [slice 5.0](../5.0/slice.md#test-facts) and 5.07.

## Done so far

- 2026-12-31: slice opened. Both pop paths, their callers, and the `ack/wallet` storage pop recorded ([progress.md](progress.md)). No code yet.

## Done when

- [ ] Regression test 1 fails without the fix and passes with it.
- [ ] Parity and detector tests pass.
- [ ] `UnitTests` and `CoreTests` results recorded in [progress.md](progress.md).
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
