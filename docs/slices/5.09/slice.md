# Slice 5.09 — One block-pop path for reorg and rollback

- **Status:** open. Opened 2026-12-31. Step 1 red tests checked 2027-01-01: tests 1 and 4 fail on the current code. Waiting for owner approval before Step 2. No production code change yet.
- **Last updated:** 2027-01-01, because Step 1 ran `BlockchainRollback.*` on the current code and recorded the pre-fix results in [progress.md](progress.md). Earlier, 2026-12-31: because the owner approved the Step 0 helper design, recorded that rollback never returns transactions to the pool, and split the test plan into red tests 1 and 4 and guard tests 2, 3, and 5. Earlier the same day: because Step 0 compared `popBlock` and `removeLastBlock` and recorded the helper design in [progress.md](progress.md). Earlier the same day: because the owner set one delivery workflow for every slice (red, third-party agent code, green, lint, orchestrator verification, human review, human commit and push). Earlier, 2026-12-31: because the slice opened after a review of rollback handling for [slice 5.1](../5.1/slice.md), prompted by nullcrypto's note that rollback was where `ack/wallet` MDBX went wrong.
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

1. One private helper `popTopBlock(bool returnTxsToPool)` that undoes every index for the top block. Hash comes from `get_block_hash(m_blocks.back().bl)`. Deposit pop, then `m_blocks.pop_back()`, then detector `blockPopped()`. No init flag.
2. `popBlock` (reorg only) calls the helper with `returnTxsToPool = true`. `removeLastBlock` calls it with `false`.
3. **Pool decision (owner, 2026-12-31):** startup checkpoint rollback and `rollback_chain` never return the removed transactions to the pool, whatever the checkpoint's age. Those transactions left the main chain on purpose. Putting them back would make a rewind look like a reorg and could re-admit spends the operator meant to drop. Only a reorg returns transactions, because the displaced segment may still be mined again.
4. Keep every call site and public signature.
5. clang-format and clang-tidy on the touched functions only.

## Out of scope

- Storage backends and MDBX (slice 5.1).
- Changing what `rollbackBlockchainTo` does with the removed transactions.
- The `rollback_chain` console command itself.

## Test plan

The deposit in the fixture lands above K, so the rollback removes it. Tests use the real `Blockchain` / `core` with a temporary data dir. Do not mock the rollback.

**Red tests** (must fail on the current code):

1. Push N blocks that include a deposit, call `rollbackBlockchainTo(K)`, and compare `DepositIndex` totals (`fullDepositAmount`, amount and interest at the top height) with a chain pushed straight to K.
4. Rollback, `storeCache` through `deinit`, reload through `init`, and the deposit index (including `blockCount`, observed through `fullDepositAmount` and amount/interest at heights above K) equals the chain pushed straight to K.

**Guard tests** (may pass before the fix; keep them; record the pre-fix result):

2. After `rollbackBlockchainTo(K)` and after a reorg to the same height, every index (spent keys, outputs, tx map, timestamp, generated transactions, deposit index) matches a chain pushed straight to K. Also show that the timestamp-index entry for a removed block is gone when looked up by that block's timestamp, so the pop still uses the same hash as `get_block_hash` (today rollback uses `getBlockIdByHeight`).
3. Rollback across an upgrade height leaves detector state equal to a chain pushed straight to K.
5. Init-time checkpoint rollback, with detectors not yet initialised, leaves the chain and deposit index consistent with the kept prefix.

**Suites.** `UnitTests` locally with a throwaway `HOME`; `CoreTests` as recorded in [slice 5.0](../5.0/slice.md#test-facts) and 5.07.

## Done so far

- 2026-12-31: slice opened. Both pop paths, their callers, and the `ack/wallet` storage pop recorded ([progress.md](progress.md)). No code yet.
- 2026-12-31: Step 0 compared the two pop paths, the three `rollbackBlockchainTo` contexts, cache persistence of `m_depositIndex`, and `InvestmentIndex`. Helper design is in [progress.md](progress.md). Waiting for owner approval before tests.
- 2026-12-31: owner approved Step 0. Scope records the pool decision. Test plan splits red tests 1 and 4 from guard tests 2, 3, and 5.

## Done when

- [ ] Red tests 1 and 4 fail without the fix and pass with it.
- [ ] Guard tests 2, 3, and 5 pass; [progress.md](progress.md) records whether each one passed before the fix.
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
