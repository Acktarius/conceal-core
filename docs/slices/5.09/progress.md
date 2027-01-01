# Progress — slice 5.09

Dated status notes for [slice.md](slice.md). Append; do not rewrite history. Protocol or API detail stays in topic docs, not here.

When this slice finishes, tick it in the [roadmap](../../roadmap.md) Status table and add an entry below. Mid-slice checkpoints are fine when something useful was verified.

## Entry shape

```markdown
## YYYY-MM-DD — short title

One or two sentences: what this build does now.

### What changed

- …

### Checks

Commands or tests that passed (or what was skipped and why). Tick matching **Done when** bullets.

### Live result

Optional: what a real run showed. Redact secrets and personal data.

### Next

What remains for this slice, or which slice is next.
```

---

## 2026-12-31 — Slice opened

Documentation only. No source or test change.

### What changed

- [slice.md](slice.md) records the two block-pop paths on `development` at `32741c3c`, the missing `m_depositIndex.popBlock()` and upgrade-detector calls in `removeLastBlock`, the callers of `rollbackBlockchainTo`, and the `ack/wallet` storage pop that skipped `spent_key_images` and `block_heights`.

### Checks

- Read `Blockchain.cpp:3217-3250` (`popBlock`) and `:3575-3634` (`rollbackBlockchainTo`, `removeLastBlock`), `Core.cpp:109-111`, `DaemonCommandsHandler.cpp:36`, `:315-338`.
- `git show origin/ack/wallet:src/Storage/MDBXBlockchainStorage.cpp` lines 218-251 and `src/Blockchain/BlockchainStorage.cpp` lines 463-532 at `5310a9be`.
- `docs/af.md` and `docs/av.md` are absent.

### Live result

None.

### Next

Owner confirms the **Done when** list; then the failing regression test, then the fix.

## 2026-12-31 — Step 0: two pop paths checked

`popBlock` and `removeLastBlock` undo the same chain indexes except the deposit index and the upgrade detectors. They do not need to stay as two independent pop implementations. The only intended difference is whether the removed block's transactions go back to the pool.

py-indexer for conceal-core was ready at `0943f834` (755 files). Hits were read from the working tree with `read_code`. `docs/concepts` is absent; the delivery workflow is the block in [slice.md](slice.md). `docs/af.md` and `docs/av.md` are absent. No source or test change.

### Callers

| Caller | Path | Context | Lock | Pool | Deposit / detectors today |
| --- | --- | --- | --- | --- | --- |
| `rollback_blockchain_switching` (`Blockchain.cpp:1260-1268`) | `popBlock` | Failed alt-chain switch; restore the original main segment | Caller already holds `m_blockchain_lock` | Txs returned (`saveTransactions`) | Both popped |
| `switch_to_alternative_blockchain` (`:1341-1344`) | `popBlock` | Reorg onto a heavier alt chain | Caller already holds `m_blockchain_lock` (and the pool lock from `addNewBlock`) | Txs returned | Both popped |
| `Blockchain::init` (`:605-612`) | `rollbackBlockchainTo` → `removeLastBlock` | Invalid checkpoint, **before** `m_upgradeDetectorV*.init()` (`:624`) | `rollbackBlockchainTo` takes `m_blockchain_lock` | Txs dropped (intended) | Neither popped |
| `core::rollback_chain_to` (`Core.cpp:109-111`) ← daemon `rollback_chain <h>` (`DaemonCommandsHandler.cpp:315-338`) | `rollbackBlockchainTo` → `removeLastBlock` | Console rollback while P2P sync may run | `rollbackBlockchainTo` takes `m_blockchain_lock`; `addNewBlock` takes pool lock then `m_blockchain_lock` | Txs dropped (intended) | Neither popped |

`removeLastBlock` has one caller: `rollbackBlockchainTo`. `popBlock` has the two reorg callers above.

### Path comparison

| Item | `popBlock` (`:3217`) | `removeLastBlock` (`:3616`) |
| --- | --- | --- |
| Hash for `m_timestampIndex.remove` | Caller argument; reorg callers pass `get_block_hash(m_blocks.back().bl)` | `getBlockIdByHeight(m_blocks.back().height)` (`:3627`). That getter re-takes the recursive `m_blockchain_lock` (`:1119-1123`) |
| Return | `void` | `bool` |
| Empty chain | Log error, return | Log the same error, return `false` |
| Logging | Empty-chain error only | Empty-chain error plus `DEBUGGING` "Removing last block with height …" |
| `popTransactions` (spent keys, outputs, tx map, payment-id, multisig) | yes | yes |
| `m_timestampIndex`, `m_generatedTransactionsIndex` | yes | yes |
| `m_depositIndex.popBlock()` | yes | **no** |
| `m_upgradeDetectorV2`…`V8` `blockPopped()` | yes, **after** `m_blocks.pop_back()` | **no** |
| `m_blocks.pop_back()`, `m_blockIndex.pop()` | yes | yes |
| Pool | `saveTransactions` before `popTransactions` | no |
| Observers / `blockchainUpdated` | `popBlock` itself does not notify. `addNewBlock` notifies after a successful main-chain add (`:2890-2892`) | `rollbackBlockchainTo` does not notify. Leave that as today; observer policy is outside this slice |

Spent keys, outputs, the tx map, payment-id, timestamp, and generated-tx indexes are already undone on both paths. The gap is the deposit index and the detectors.

### Init-time `blockPopped()` before detector `init()`

`BasicUpgradeDetector` is constructed with `m_votingCompleteHeight = UNDEF_HEIGHT` (`UpgradeDetector.h:35-40`). `blockPopped()` (`:153-164`) runs its body only when `m_votingCompleteHeight != UNDEF_HEIGHT`. Before `init()`, that call is a **no-op**: it does not assert and does not change state.

`blockPopped()` also assumes the block is already gone: it cancels voting when `m_blockchain.size() == m_votingCompleteHeight`, otherwise it asserts `m_blockchain.size() > m_votingCompleteHeight`. The helper must keep `popBlock`'s order: pop `m_blocks` first, then `blockPopped()`.

On this tree every wired detector uses a hardcoded height (`Currency::upgradeHeight`, `Currency.cpp:197-223`). `init()` then never sets `m_votingCompleteHeight`, so `blockPopped()` stays a no-op even after `init()`. There is no V9 detector. The practical detector effect of today's rollback gap on height-only upgrades is therefore expected to be none. Test 3 still belongs in the suite; whether it fails before the fix is `TODO: verify` when the tests run.

**Choice:** no init flag and no skipped detector calls. The helper always calls `blockPopped()` after the block is removed. That is safe at init, keeps one path, and stays correct if a detector later uses voting (`upgradeHeight == UNDEF_HEIGHT`).

Init still needs the deposit pop: cache load (`:498-522`) runs **before** the checkpoint rollback, so `m_depositIndex` is already filled when `removeLastBlock` runs.

### Deposit index in the cache

Confirmed. `BlockCacheSerializer` writes and reads `m_depositIndex` as `"deposit_index"` (`Blockchain.cpp:236-237`). `DepositIndex::serialize` stores `blockCount` and the amount/interest entries (`DepositIndex.cpp:137-144`). Load accepts the cache when `last_block` matches the current tail (`Blockchain.cpp:192-194`). It does not check `m_depositIndex.size()` against `m_blocks.size()`.

`deinit` calls `storeCache()` (`:1005-1012`). After a rollback that left the deposit index long, exit writes that stale index under the new tail hash. The next open loads it. `fullDepositAmount()` then returns `index.back()` (`DepositIndex.cpp:32-34`), which can still describe a height that is no longer on the chain.

### InvestmentIndex

`InvestmentIndex` exists as its own class (`InvestmentIndex.h` / `.cpp`) and is not a `Blockchain` member (`Blockchain.h:326-343`). `Blockchain` holds `m_depositIndex` only. The helper does not pop an investment index.

### Helper design (approved 2026-12-31)

Private `bool popTopBlock(bool returnTxsToPool)` (name can follow existing camelCase). Caller already holds `m_blockchain_lock`. The helper does not take the lock.

Order, matching `popBlock` today plus the deposit and detector undos:

1. Empty chain → log, return `false`.
2. If `returnTxsToPool`, collect non-coinbase txs and `saveTransactions`.
3. `popTransactions`.
4. Remove timestamp and generated-tx index entries. Hash from `get_block_hash(m_blocks.back().bl)`, same value the reorg callers already pass. Stop using `getBlockIdByHeight` here so the pop does not depend on `BlockEntry::height` and does not re-enter the lock.
5. `m_depositIndex.popBlock()`.
6. `m_blocks.pop_back()`, `m_blockIndex.pop()`, size assert.
7. `blockPopped()` on V2, V3, V4, V7, V8.

Then:

- `popBlock(hash)` keeps its signature, calls `popTopBlock(true)`, stays `void`. Empty chain still logs and returns. The hash argument stays for the call sites; the helper uses the top block hash.
- `removeLastBlock()` keeps its signature, calls `popTopBlock(false)`, keeps the `DEBUGGING` line and the `bool` return.

Public signatures and call sites stay. Rollback still drops transactions. No observer notify is added. Slice 5.1's helper contract stays: one pop path, storage pop later hangs off it.

### Checks

- py-indexer `index_status`, `search_code`, `read_code` on the pop, rollback, detector, cache, pool, and observer sites listed above.
- Fallback `rg` only for `getBlockIdByHeight` and `m_paymentIdIndex.add` in `Blockchain.cpp`, after indexer queries missed those definitions.
- No build and no test run.

### Live result

None.

### Next

Owner approves this table and the helper design. Then Step 1: Opus writes the failing tests.

## 2026-12-31 — Step 0 approved; corrections before red tests

Owner approved the caller table and `popTopBlock(bool returnTxsToPool)`: no init flag, hash from `get_block_hash(m_blocks.back().bl)`, deposit pop, then detector `blockPopped()` after `m_blocks.pop_back()`.

### What changed

- [slice.md](slice.md) Scope now records the owner pool decision: startup checkpoint rollback and `rollback_chain` never return transactions to the pool, whatever the checkpoint's age. Only reorg (`popBlock`) passes `true`. Rationale: a rollback drops those transactions on purpose; returning them would make a rewind look like a reorg.
- Test plan: red tests are 1 and 4. Guard tests are 2, 3, and 5. Test 2 also checks that the timestamp-index entry is removed under the same hash as `get_block_hash`.

### Cache load (follow-up, not this slice)

Cache load accepts `blockscache.dat` when `last_block` matches the current tail (`Blockchain.cpp:192-194`). It does not check `m_depositIndex.size()` against `m_blocks.size()`. A wrong deposit index therefore loads with no error. This slice does not add a load-time check. Candidate follow-up for the owner or for slice 5.1 / 5.12.

### Lock note

The `false` path of `popTopBlock` does not call `saveTransactions` and does not touch the pool. `rollbackBlockchainTo` therefore still takes only `m_blockchain_lock`. `addNewBlock` still takes the pool lock, then `m_blockchain_lock`. Lock order does not change. No code change for this note.

### Checks

- Confirmed `storeCache` is public (`Blockchain.h:58`) and `deinit` calls it. Cache load is inside `init`.
- Confirmed `getBlockIdsByTimestamp` is the Blockchain timestamp lookup (`Blockchain.h`).
- No build and no test run in this correction step.

### Live result

None.

### Next

Opus writes tests 1–5. Orchestrator asks before building. Tests 1 and 4 must fail on the current code.

## 2027-01-01 — Step 1: red tests checked

On the current code, red tests 1 and 4 fail on deposit-index assertions after rollback. Guard 3 passes. Guards 2 and 5 fail on the same stale deposit totals. No production code change.

### What changed

- Added `tests/UnitTests/TestBlockchainRollback.cpp` (untracked). Tests 1–5 use a real `Blockchain` and pool in a temporary data dir from `createSecureTempDirectory`. Rollback is not mocked. The removed deposit sits at height 15; K is 14.
- No edit to `src/` or CMake.

### Checks

Configure and build, approved before this run:

```text
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build --target UnitTests -j14
```

Run, from the repository root:

```text
HOME=$(mktemp -d) build/tests/unit_tests --gtest_filter='BlockchainRollback.*'
```

The fixture never calls `Blockchain::init()` with no arguments. Pool and chain `init` take `m_dataDir`. `HOME` was a throwaway directory.

| # | Test | Role | Pre-fix result |
| --- | --- | --- | --- |
| 1 | `BlockchainRollback.RollbackRemovesDepositsAboveTheKeptHeight` | red | FAIL |
| 2 | `BlockchainRollback.RollbackAndReorgLeaveTheSameIndexesAsAStraightChain` | guard | FAIL |
| 3 | `BlockchainRollback.RollbackAcrossAnUpgradeHeightKeepsBlockVersions` | guard | PASS |
| 4 | `BlockchainRollback.RolledBackDepositsStayRemovedAfterReload` | red | FAIL |
| 5 | `BlockchainRollback.InitRollsBackToTheLastValidCheckpoint` | guard | FAIL |

Suite: 5 tests, 1 passed, 4 failed, 4640 ms. No crash, no setup `ASSERT` failure, no wrong-height failure. Failures are deposit-index comparisons.

**Test 1 FAIL.** After `rollbackBlockchainTo(14)`:

- `fullDepositAmount()`: expected `1000000`, actual `3000000` (`TestBlockchainRollback.cpp:545`)
- `depositInterestAtHeight(TOP_HEIGHT)`: expected `0`, actual `2416` (`:546`)
- vs chain pushed straight to K, `depositAmountAtHeight(15)`: expected `1000000`, actual `4000000` (`:423`)

**Test 2 FAIL (guard).** After rollback to K, same stale totals: `fullDepositAmount()` expected `1000000`, actual `3000000` (`:421`, trace "rolled back to the kept height"). Failures are only `fullDepositAmount` / `depositAmountAtHeight` / `depositInterestAtHeight`. Timestamp lookup of removed blocks by `get_block_hash` did not fail. The reorg-to-branch deposit comparison did not fail. Pool checks did not fail.

**Test 3 PASS (guard).** `RollbackAcrossAnUpgradeHeightKeepsBlockVersions` passed in 857 ms. The Step 0 `TODO: verify` is settled: on this tree, rollback across a height-only V3 upgrade leaves `get_block_major_version_for_height` equal to a chain pushed straight to K, including after the removed blocks are replayed.

**Test 4 FAIL.** After rollback, `deinit`, and `init` reload (no cache-rebuild message):

- at the kept height, `fullDepositAmount()`: expected `1000000`, actual `3000000` (`:421`, trace "reloaded at the kept height")
- after replaying to the top, `fullDepositAmount()`: expected `3000000`, actual `5000000` (`:421`, trace "synced again after the reload")
- after that replay, `depositInterestAtHeight(21)`: expected `2416`, actual `4832` (`:426`)

**Test 5 FAIL (guard).** Init-time checkpoint rollback reached height 14. Deposit totals still stale: `fullDepositAmount()` expected `1000000`, actual `3000000` (`:421`); `depositAmountAtHeight(15)` expected `1000000`, actual `4000000` (`:423`).

Red **Done when** half is met: tests 1 and 4 fail without the fix. They have not been rerun with a fix. Guards 2 and 5 do not pass before the fix; that pre-fix result is recorded here. Full `UnitTests` and `CoreTests` were not run in this step.

The test file was later committed as `ccc7d1f5`.

### Live result

None. Unit run only.

### Next

Owner reviews Step 1. Step 2 is the `popTopBlock` fix, written by Opus after approval. Do not start Step 2 until that approval.

## 2027-01-01 — Step 2: pop helper

The working tree now has private `popTopBlock(bool returnTxsToPool)`. `popBlock` calls it with `true`. `removeLastBlock` calls it with `false`. After that change, the owner reran the rollback tests: all five pass.

### Lint

clang-format on the changed ranges left the files unchanged. clang-tidy on `Blockchain.cpp` reported no finding inside `popTopBlock`, `popBlock`, or `removeLastBlock`.

Commands:

```text
git clang-format --diff HEAD -- src/CryptoNoteCore/Blockchain.cpp src/CryptoNoteCore/Blockchain.h
clang-format --dry-run --Werror --lines=3217:3254 --lines=3620:3626 src/CryptoNoteCore/Blockchain.cpp
clang-format --dry-run --Werror --lines=381:382 src/CryptoNoteCore/Blockchain.h
clang-tidy -p build --quiet src/CryptoNoteCore/Blockchain.cpp
```

Findings outside those functions were ignored. No build and no test run in this lint step.

### Checks

Owner ran, after the `popTopBlock` change:

```text
HOME=$(mktemp -d) build/tests/unit_tests --gtest_filter='BlockchainRollback.*'
```

Result: 5/5 pass.

Full `UnitTests` with `--gtest_filter='-DnsCheckpointTxt.*'` (DNS tests skipped: they need live network and hang). Baseline with the fix stashed: 209 failed. With the fix: 205 failed, 18 disabled. Diff of the sorted FAILED lists: the only difference is the four `BlockchainRollback` tests 1, 2, 4, and 5, which fail on the baseline and pass with the fix. No new failures. The 205 are pre-existing and out of scope for this slice.

| # | Test | Role | Before fix | After fix |
| --- | --- | --- | --- | --- |
| 1 | `BlockchainRollback.RollbackRemovesDepositsAboveTheKeptHeight` | red | FAIL | PASS |
| 2 | `BlockchainRollback.RollbackAndReorgLeaveTheSameIndexesAsAStraightChain` | guard | FAIL | PASS |
| 3 | `BlockchainRollback.RollbackAcrossAnUpgradeHeightKeepsBlockVersions` | guard | PASS | PASS |
| 4 | `BlockchainRollback.RolledBackDepositsStayRemovedAfterReload` | red | FAIL | PASS |
| 5 | `BlockchainRollback.InitRollsBackToTheLastValidCheckpoint` | guard | FAIL | PASS |

`CoreTests` is not recorded yet.

### Next

CoreTests, then owner review and commit.

## 2027-01-01 — Slice closed

`popTopBlock` is the one pop path. Owner `CoreTests` after the change: 105 run, 0 failures. The default data directory `blocks.dat` checksum, size, and mtime were unchanged. Slice 5.09 is closed.

### What changed

- Documentation only in this close step. The helper, tests, and lint stay as recorded in the Step 2 entry.

### Checks

Owner ran, after the `popTopBlock` change:

```text
cmake --build build --target CoreTests -j14
HOME=$(mktemp -d) build/tests/core_tests --generate_and_play_test_data
```

Result: 105 run, 0 failures.

The default data directory `blocks.dat` checksum and size/mtime were unchanged before and after. The data dir is a `createSecureTempDirectory` temp dir via `Chaingen.h` `do_replay_events`.

UnitTests (owner, Step 2): `BlockchainRollback.*` 5/5 pass. Full suite with DNS tests skipped (`-DnsCheckpointTxt.*`): 205 pre-existing failures vs 209 on the baseline with the fix stashed. The only difference is the four rollback tests 1, 2, 4, and 5. No new failures.

**Done when** now has UnitTests and CoreTests recorded, and the roadmap Status row ticked.

### Live result

See the live trial entry below.

### Next

Cache-load deposit-index size check stays a follow-up for slice 5.1 / 5.12.

## 2027-01-01 — Live trial on copies of mainnet data

Rollback on the fixed binary keeps the deposit index correct on mainnet data, across a restart and a re-sync. The old binary left the total stale.

### What changed

- No source or test change. Owner ran the daemon on copies of the owner's data directory. The default data directory was never opened.

### Checks

Setup:

- Test copy `conceal-rbtest` and reference copy `conceal-rbref`, each made with `cp -a` from the owner's data directory at tip 2226561.
- Both daemons offline: test on `--p2p-bind-port 15100 --rpc-bind-port 16100`, reference on `15200` / `16200`, both with `--hide-my-port`. Reference with `--add-exclusive-node 127.0.0.1:1` (no peers). Test with `127.0.0.1:1` for the rollback, then `127.0.0.1:15200` to sync from the reference only.
- Values read with `curl -s localhost:<rpc>/getinfo` (`height` is the block count, top block + 1; `full_deposit_amount`).

`full_deposit_amount` is the net locked amount: each block adds its deposit outputs (`MultisignatureOutput`, `term > 0`) and subtracts spent deposit inputs (`Blockchain.cpp`, `pushBlock` path before `m_depositIndex.pushBlock`). A rollback can move it up or down.

| Run | Binary | Step | Top block | `full_deposit_amount` |
| --- | --- | --- | --- | --- |
| A | old (`315fa507`, built 2026-12-31, before the fix) | `rollback_chain 2226540` | 2226540 | 11942641196725 |
| A | old | `rollback_chain 2224561` | 2224561 | 11942641196725 (stale, unchanged) |
| B | fixed | tip | 2226561 | 11942641196725 |
| B | fixed | `rollback_chain 2224561` | 2224561 | 11972790196725 |
| B | fixed | `rollback_chain 2220561` | 2220561 | 11362609196725 |
| B | fixed | `rollback_chain 2200561` | 2200561 | 11624600196725 |
| B | fixed | `exit`, restart (cache reload) | 2200561 | 11624600196725 (unchanged) |
| C | fixed, fresh copy | `rollback_chain 2224561` | 2224561 | 11972790196725 (same as B) |
| C | fixed | `exit`, restart, sync 2000 blocks from reference | 2226561 | 11942641196725 (equals the original tip) |

Run A is the live form of red test 1. Run B's restart is the live form of red test 4 at the kept height. Run C's sync-back is the live form of test 4's replay: the total returns to the original value, so removed deposits are not counted twice.

Run A used a daemon binary that predated the fix; only the test targets had been rebuilt. Run B and C used `cmake --build build --target conceal-daemon` after the fix.

### Live result

Pass. Rollback, restart, and re-sync on mainnet data agree with the unit and core tests.

Setup notes for the next live trial:

- Two copies of one data directory share `p2pstate.bin`, so both daemons have the same peer ID. The handshake then drops as "connection to self" (`NetNode.cpp` `handshake`, logged at TRACE; DEBUG shows only "Failed to HANDSHAKE"). Delete `p2pstate.bin` in the second copy.
- Sync between two local daemons above the last hardcoded checkpoint ran at about 45–100 blocks per minute (full validation). A 2000-block rollback took about 30 minutes to re-sync; 26000 blocks would take hours.
- Rebuild `conceal-daemon`, not only the test targets, before a live trial.

### Next

Owner review of the diff, then commit and push. Cache-load deposit-index size check stays a follow-up for slice 5.1 / 5.12.
