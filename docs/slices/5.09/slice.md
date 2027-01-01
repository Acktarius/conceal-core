# Slice 5.09 — One block-pop path for reorg and rollback

- **Status:** closed 2027-01-01. Opened 2026-12-31. Owner recorded `CoreTests` (105 run, 0 failures), the UnitTests rollback results after `popTopBlock`, and a passing live trial on copies of mainnet data. Roadmap row is ticked. Human review, commit, and push are pending.
- **Last updated:** 2027-01-01, because a live trial on copies of mainnet data passed (rollback, restart, and re-sync keep `full_deposit_amount` correct; the old binary left it stale), recorded in [progress.md](progress.md). Earlier the same day: because the owner recorded `CoreTests` and closed the slice in [progress.md](progress.md). Earlier the same day: because the owner recorded green `BlockchainRollback.*` and full `UnitTests` results after the pop helper, in [progress.md](progress.md). Earlier the same day: because Step 1 ran `BlockchainRollback.*` on the current code and recorded the pre-fix results in [progress.md](progress.md). Earlier, 2026-12-31: because the owner approved the Step 0 helper design, recorded that rollback never returns transactions to the pool, and split the test plan into red tests 1 and 4 and guard tests 2, 3, and 5. Earlier the same day: because Step 0 compared `popBlock` and `removeLastBlock` and recorded the helper design in [progress.md](progress.md). Earlier the same day: because the owner set one delivery workflow for every slice (red, third-party agent code, green, lint, orchestrator verification, human review, human commit and push). Earlier, 2026-12-31: because the slice opened after a review of rollback handling for [slice 5.1](../5.1/slice.md), prompted by nullcrypto's note that rollback was where `ack/wallet` MDBX went wrong.
- **Fork:** no. Local index consistency after a pop. Block validity, consensus rules, P2P, and RPC are unchanged.
- **Decision:** none. The fix restores index consistency only, so no DEC entry is needed.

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
- 2027-01-01: Step 1 red tests recorded. Tests 1, 2, 4, and 5 failed on stale deposit totals; test 3 passed. Test file later committed as `ccc7d1f5`.
- 2027-01-01: Step 2 `popTopBlock` in the tree. Owner reran rollback tests: 5/5 pass. Full UnitTests: 205 pre-existing failures vs 209 baseline; only the four rollback tests differ.
- 2027-01-01: owner `CoreTests` 105 run, 0 failures. Slice closed. Cache-load deposit-index size check stays a follow-up for 5.1 / 5.12.
- 2027-01-01: live trial on copies of mainnet data passed. Old binary: rollback to 2224561 left the total stale. Fixed binary: rollback, restart, and a 2000-block re-sync returned the total to the original 11942641196725.

## Done when

- [x] Red tests 1 and 4 fail without the fix and pass with it.
- [x] Guard tests 2, 3, and 5 pass; [progress.md](progress.md) records whether each one passed before the fix.
- [x] `UnitTests` and `CoreTests` results recorded in [progress.md](progress.md).
- [x] The roadmap Status row is ticked.

### Delivery workflow

Every step is required, in this order. Record each in [progress.md](progress.md).

- [x] **Red:** the tests for this slice are written first and fail without the change.
- [x] **Code:** the change is written by a third-party coding agent, not by the orchestrator.
- [x] **Green:** the same tests pass with the change, and the suites named above pass.
- [x] **Lint:** clang-format and clang-tidy are clean on new first-party files and on touched lines.
- [x] **Orchestrator verification:** the orchestrator (Perplexity Computer or the Cursor agent) reruns the tests and lint and checks the diff against this slice's scope. 2027-01-01: Perplexity Computer checked the diff against Scope and read the owner's test output (baseline vs fix failure lists, CoreTests, live trial); the owner ran the tests and Grok ran the lint.
- [ ] **Human review** of the diff.
- [ ] **Commit and push by a human**, after that review.
