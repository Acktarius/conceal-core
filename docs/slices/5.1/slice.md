# Slice 5.1 — MDBX blockchain storage

- **Status:** open. Opened 2026-12-30. Documentation only; no source, CMake, or test change yet.
- **Last updated:** 2026-12-30, because a corrective pass recorded the CMake 3.5 download path, MDBX runtime settings, the measurement plan, and the unverified checkpoint-file path. Earlier the same day the slice opened with the owner decisions below, the `origin/ack/wallet` MDBX references, and the test plan. Migration tooling is [slice 5.11](../5.11/slice.md). Persisted secondary indexes are [slice 5.12](../5.12/slice.md).
- **Fork:** no. Chain bytes, consensus rules, P2P, and RPC stay the same. Local storage layout changes.
- **Decision:** Proposed [DEC-0022](../../DECISIONS.md#dec-0022-storage-interface-beside-a-whole-blockchaincpp), [DEC-0023](../../DECISIONS.md#dec-0023-mdbx-keys-are-big-endian-and-use-the-default-byte-order-comparator), [DEC-0024](../../DECISIONS.md#dec-0024---no-mdbx-startup-matrix-and-legacy-data-refusal), [DEC-0025](../../DECISIONS.md#dec-0025-libmdbx-0144-download-and-hash-policy). Owner-agreed policy is recorded under [Decisions](#decisions). The DEC entries stay Proposed until the owner accepts them.

## Goal

Keep `src/CryptoNoteCore/Blockchain.cpp` whole, including the work from slices 5.0, 5.05, and 5.07, and add a storage interface next to it. One binary supports two backends, chosen when the daemon starts: today's swapped vector, and MDBX. MDBX is the default. `--no-mdbx` keeps the classic `blocks.dat` / `blockindexes.dat` store, including the slice 5.07 repair at open.

Chain bytes and consensus rules stay the same. [DEC-0003](../../DECISIONS.md#dec-0003-align-p2p-layer-1-api-to-camelcase-manual-port-from-ackwallet) left MDBX out of the P2P naming port; this slice is that deferred storage work, without the `ack/wallet` file split.

Migration of an existing classic data directory is [slice 5.11](../5.11/slice.md) and ships in the same release.

## Depends on

- Slice 5.05 (clang-tidy cleanup of `Core.cpp`, `Daemon.cpp`, `DaemonCommandsHandler.cpp`, `CryptoNoteProtocolHandler.cpp`). Slice 5.05 follows 5.0.
- Slice 0: the empty-index lookup behavior stays.
- Slice 5.07 is already closed. It is not a hard dependency of 5.1. `--no-mdbx` and the 5.11 reader both use the repaired `SwappedVector` open path.

**Sequencing (kept from 2026-12-15):** start implementation only after V9 has activated on mainnet. The V9 release is a mandatory upgrade. Shipping a storage migration in that same release would give operators a reason to delay, would block rollback to the previous binary, and would make an activation failure harder to attribute. MDBX ships later as a non-fork release. The earlier "opt-in first" wording is superseded: MDBX is the default, and `--no-mdbx` keeps the classic files ([DEC-0024](../../DECISIONS.md#dec-0024---no-mdbx-startup-matrix-and-legacy-data-refusal)).

Scheduled after slices 3, 3.5, 3.6, and 4 so the upgrade is not blocked on the storage port.

## Scope

1. **Architecture.** `Blockchain.cpp` stays one file. Add a storage interface next to it, with two implementations: the swapped vector and MDBX. The daemon chooses the backend at start. One binary supports both. Do not take the `ack/wallet` split into `src/Blockchain/`.
2. **Key encoding.** Every key is big-endian and compared with MDBX's default byte-order comparator. Do not set `MDBX_INTEGERKEY`. Heights are 4-byte big-endian `uint32`. Composite keys are concatenated big-endian fields. Keep all encoding in one helper header with its own unit tests. Sequential block inserts use `MDBX_APPEND`. Databases created by `ack/wallet` (string keys such as `be_%010d`) are not supported, because `ack/wallet` was never released.
3. **Tables in 5.1.**
   - `blocks`: height → serialized block entry
   - `block_hashes`: hash → height
   - `transactions`: tx hash → height + index in block
   - `spent_key_images`: key image → height
   - `meta`: schema version, network id, top height, migration-complete marker
   Each block push or pop is exactly one MDBX write transaction covering all of these tables.
4. **Indexes rebuilt at startup in 5.1.** Rebuild from stored blocks: outputs, multisig outputs, `DepositIndex`, `InvestmentIndex`, payment-id, timestamp, generated-transactions, and message indexes. Persist them later in [slice 5.12](../5.12/slice.md).
5. **`--no-mdbx` and the startup matrix.** See [Decisions](#decisions). Never migrate, delete, or rename files automatically. No interactive prompt.
6. **`cmake/mdbx.cmake`.** Download or locate libmdbx 0.14.4, check the hash, and build a first-party static target from the extracted amalgamated sources. `cmake_minimum_required(VERSION 3.5)` stays. No `external/mdbx` in the repository. Do not use libmdbx's `CMakeLists.txt`. `MDBX_BUILD_TOOLS=OFF`.
7. **Lint.** Every new file written for the MDBX feature must pass clang-tidy and clang-format (the repository `.clang-tidy` / `.clang-format`). Existing files are formatted only in the parts the port touches. Downloaded libmdbx sources are excluded.
8. **Files that stay files.** Checkpoints and the transaction pool stay files and behave identically under both backends. See [Out of scope](#out-of-scope).
9. **Rust.** Not used in 5.1. Rust arrives in [slice 5.11](../5.11/slice.md).

## Out of scope

- The `src/Blockchain/` file split from `ack/wallet`.
- Sidechain (now in its own repository), BoltCore / BoltHttp / ClientWallet, the SPV light client, the wallet indexer or dispatcher, and GPU / OpenCL code under `src/pow/` (slices 5.2 / 5.3).
- Supporting databases written by `ack/wallet`.
- Vendoring `external/mdbx` 0.12.10.
- Persisting the secondary indexes listed above (slice 5.12).
- Migration CLI, Tauri GUI, and conceal-desktop migration offer (slice 5.11).
- Moving checkpoints into MDBX. On `development` at `32741c3c` the daemon loads compiled-in checkpoints (`Checkpoints::load_checkpoints`, `src/CryptoNoteCore/Checkpoints.cpp:162`) and DNS appends (`load_checkpoints_from_dns`, `:116`; `src/Daemon/Daemon.cpp:220-223`). `Checkpoints::load_checkpoints_from_file` (`Checkpoints.cpp:181`) has no caller in this tree, so where `~/.conceal/checkpoint.dat` is written and read is unverified. `TODO: verify`. Slice 5.1 does not change checkpoint behaviour either way. Checkpoints agreed automatically between nodes are out of scope and are not recorded in this slice.
- Moving the transaction pool into MDBX. The pool stays `poolstate.bin`, saved at shutdown and reloaded at startup (`src/CryptoNoteCore/TransactionPool.cpp:722-778`, `src/CryptoNoteConfig.h:146`). The `ack/wallet` `pool_state` table is not ported.
- Removing `SwappedVector`, or deciding how long `--no-mdbx` lives.
- Rust in this slice.
- GPU PoW verification offload (5.2), GPU solo mining on the node (5.3), and ratatui concealcli (5.4).

## Reference implementation (`origin/ack/wallet`)

Branch tip `5d74c9889100e90025eea9b91cce1c6c8b07c707`. Compared with `development` at `32741c3c`: `development` is 242 commits ahead; `ack/wallet` is 159 commits ahead; the three-dot diff is 782 files. Take only the MDBX-related work. Last commit that touched each reference path:

| Path | Last commit on `ack/wallet` | Role for this slice |
| --- | --- | --- |
| `src/Storage/IBlockchainStorage.h` | `5310a9beeec540177df408d72e198286173b8ea4` | Interface shape. Drop pool and filter methods. |
| `src/Storage/MDBXBlockchainStorage.h` | `5310a9beeec540177df408d72e198286173b8ea4` | MDBX backend sketch. Replace string keys and the table set. |
| `src/Storage/MDBXBlockchainStorage.cpp` | `5310a9beeec540177df408d72e198286173b8ea4` | Same. `blockEntryKey` writes `be_` + 8 decimal digits (`:46-49`). Tables: `block_entries`, `block_headers`, `heights`, `pool_state`, `filter_records` (`:87`, `:121-125`). |
| `src/Blockchain/BlockchainInit.cpp` | `5310a9beeec540177df408d72e198286173b8ea4` | `initMdbxStorage` (`:26`), `rebuildMdbxIndex` (`:41`), `initMdbx` (`:138`). Port the rebuild idea onto whole `Blockchain.cpp`. Do not take the file split. |
| `src/Tools/Migration-gui/` | `a4b4255f7f47c1afb689d2063b84b54f453a5747` | wxWidgets GUI, replaced in 5.11. First added in `b3aca0d1`. `BUILD_MIGRATION_GUI` default ON (`CMakeLists.txt:209`). |
| `tools/migrate.sh` | `4199e030752d94b6c724555c09636e78e3466cb7` | Interactive launcher around `conceald-migrate`. Replaced by `conceal-migrate` in 5.11. |
| `external/mdbx` | `a3f6dc888a517c326f562eb77e730131c195300d` | Vendored 0.12.10 (`VERSION.txt`). Replaced by the 0.14.4 download. Do not copy this tree. |

`src/Tools/MigrationTool.cpp` (`OUTPUT_NAME` `conceald-migrate`) is the 5.11 reference, last path commit `d0e35a62ffe0622328862fc7befda35e5ca6704c` (merge). First added in `3c065305`.

### Candidate source commits per area

Cherry-pick only when a commit is purely MDBX work and applies cleanly, keeping its original author. Otherwise port by hand and add `Ported from <sha>` to the message. Many commits mix MDBX with excluded work, so most will be ported. Any commit that reuses work from `ack/wallet` done in collaboration with nullcrypto carries:

```text
Co-authored-by: nullcrypto <155117721+nullcryptodev@users.noreply.github.com>
```

No other co-author trailers. Every commit waits for the owner's approval.

| Area | Candidate commits | Port or cherry-pick |
| --- | --- | --- |
| MDBX integration and block backend | `975c554b8b49451ba0b348347d3434fc834388ab` MDBX integration; `5e82338620d5b9f364ecee9435e8b3d116392368` block storage backend; `7362cc0d68063329f66931d86c7429e9c9c7494f` write batching; `06bab14415a51c5a5b7e8bb422d7385388d0160a` atomic writes and padded keys; `b30861bfbfe32933a4010c816fc5dde3fa417c35` storage bloat; `7002c7a284d16c72cbf7b631d4257f43ccb1e67d` transaction safety | Likely port. Keys, tables, and `SwappedVector` removal do not match this slice. |
| Init and index rebuild | `aa4dbe9698e40c854bd720bd4432e936f01d2460` Blockchain split + MDBX init; `5a811cf98a9b2b48b3b91ccba7c93ad4df339c05` "No more SwappedVector!" | Port only. Both mix the file split and SwappedVector removal. |
| Windows / C API build notes | `f467284aea43191ef8229b87f730f3508482cd1b`; `a0c6b7c9f80a304401b5deb4413bfced1d389267`; `5ffbe7fe981c14135374a2411c8841ef36921288` | Read for C-API and `/Zc:__cplusplus` notes. Do not cherry-pick: they assume vendored `external/mdbx` and mix other work. |
| Mixed, do not cherry-pick | `87398ef77ed7290385b3df45f634c426c4a58fb9` SPV; `8970eb26ad1b3022d7179bc01492b7ea4458c529` dispatcher and mdbx lib fixes; `5310a9beeec540177df408d72e198286173b8ea4` view tags / indexer / client wallet | Port only the MDBX hunks that still apply. |
| Vendored 0.12.10 | `4bf87ffbb99996a9a7fa3839138e21c94fba17ec`; `a3f6dc888a517c326f562eb77e730131c195300d` | Do not bring `external/mdbx` into this tree. |
| Migration (slice 5.11) | See [slice 5.11](../5.11/slice.md) | — |

## Current file:line sites

`development` at `32741c3c` (2026-12-30). These are today's sites, before the port.

**Classic store**

- `src/CryptoNoteConfig.h:143-148` — `blocks.dat`, `blockindexes.dat`, `blockscache.dat`, `poolstate.bin`, `blockchainindices.dat`.
- `src/CryptoNoteCore/Blockchain.h:265-283` — `BlockEntry`.
- `src/CryptoNoteCore/Blockchain.h:318` — `using Blocks = SwappedVector<BlockEntry>`. `:326` is `m_blocks`.
- `src/CryptoNoteCore/Blockchain.h:303` — `m_spent_keys`. `:312` `m_outputs`. `:327-330` block, deposit, transaction, and multisig maps. `:340-343` payment-id, timestamp, generated-transactions, orphan indexes.
- `src/CryptoNoteCore/SwappedVector.h:295-347` — unrepaired `open`. `:349-357` — recovering `open` (slice 5.07).
- `src/CryptoNoteCore/Blockchain.cpp:476-658` — `Blockchain::init`. `:492-496` opens storage. `:498-522` cache load / `rebuildCache`.
- `src/CryptoNoteCore/Blockchain.cpp:660-680` — `openBlocks`. `:678-679` recovering open when `load_existing`.
- `src/CryptoNoteCore/Blockchain.cpp:812` — `rebuildCache`. `:3202-3215` `pushBlock(BlockEntry)` appends `m_blocks`. `:3217` `popBlock`. `:3616` `removeLastBlock`.
- `src/CryptoNoteCore/Blockchain.cpp:209-227` — cache sidecar files `transactionsmap.dat` and `spentkeys.dat`.
- `src/CryptoNoteCore/Blockchain.cpp:3788` — `loadBlockchainIndices`.

**Callers**

- `src/CryptoNoteCore/Core.cpp:155-177` — `core::init`.
- `src/Daemon/Daemon.cpp:49` — `--config-file` default `conceal.conf`. `:107-109` — settings that also load from the config file. `:133-177` — command line is stored first, then the config file, so a flag already present is kept. `:218` — `core` construction. `:271-274` — `core.init`. Failure today returns `1`.
- `src/PaymentGateService/PaymentGateService.cpp:144`, `:160` — walletd local node. The result of `core.init` is ignored.
- `src/CryptoNoteCore/TransactionPool.cpp:722-757` — load `poolstate.bin`. `:759-778` — save at `deinit`.

**Build**

- Top-level `CMakeLists.txt:1` — `cmake_minimum_required(VERSION 3.5)`. Unchanged.
- `cmake/Unbound.cmake` — existing hash-pinned download: `ExternalProject_Add(... URL_HASH SHA256=...)` (`:168-170`, `:197-199`). That form works on CMake 3.5.
- No `cmake/mdbx.cmake` yet.

## Decisions

Owner decisions (2026-12-30). Full proposed text: DEC-0022 through DEC-0025.

| Topic | Decision |
| --- | --- |
| Architecture | `Blockchain.cpp` stays whole. Storage interface beside it. Two backends, chosen at start. One binary. Keep 5.0 / 5.05 / 5.07 work. |
| Keys | Big-endian, default comparator, no `MDBX_INTEGERKEY`. Heights 4-byte big-endian `uint32`. One helper header with unit tests. `MDBX_APPEND` on sequential block inserts. No `ack/wallet` string-key databases. |
| Tables | `blocks`, `block_hashes`, `transactions`, `spent_key_images`, `meta`. One write transaction per push or pop. |
| Secondary indexes | Rebuilt at startup in 5.1. Persisted in 5.12. |
| Default backend | MDBX. `--no-mdbx` keeps SwappedVector, including 5.07 repair. Config key `no-mdbx=1`. Command-line flag wins over the config file. |
| Startup matrix | See below. Distinct exit code when legacy data is found. Never migrate, delete, or rename automatically. No interactive prompt. |
| libmdbx | 0.14.4 amalgamated tarball, SHA256 `0dd6bf6048d5d208bc20d325cf93c8f88beda95802e9e3aa7958346611c36922`. Order: `USE_SYSTEM_MDBX` (≥ 0.14, off by default) → `MDBX_SOURCE_ARCHIVE` (hash still checked) → configure-time `file(DOWNLOAD <MDBX_URL> <path> EXPECTED_HASH SHA256=<MDBX_SHA256>)`, then `execute_process(COMMAND ${CMAKE_COMMAND} -E tar xJf ...)` into the build directory. A hash mismatch is fatal. Own static target from the extracted amalgamated sources. No `external/mdbx`. `cmake_minimum_required(VERSION 3.5)` is unchanged. |
| Lint | New MDBX files: clang-tidy and clang-format. Touched existing files: format only the port hunks. Downloaded libmdbx excluded. |
| Checkpoints and pool | Stay files. Identical under both backends. |
| Rust | Not in 5.1. |
| Attribution | `Co-authored-by: nullcrypto <155117721+nullcryptodev@users.noreply.github.com>` when reusing collaborative `ack/wallet` work. Cherry-pick only pure clean MDBX commits. Otherwise port and write `Ported from <sha>`. Owner approval before every commit. |

### Startup matrix

| Data directory | Flags | Result |
| --- | --- | --- |
| No chain data | default or `--no-mdbx` | Create the selected backend and sync. |
| MDBX only | `--no-mdbx` | Refuse to start and explain. |
| Legacy only (`blocks.dat` / `blockindexes.dat`) | default | Refuse to start and print three choices: (1) migrate with `conceal-migrate --data-dir <dir>`, (2) move or delete `blocks.dat` and `blockindexes.dat` and resync from block 0, (3) restart with `--no-mdbx`. Exit with a distinct exit code so conceal-desktop can detect it. |
| Both present | default | Use MDBX only if the migration-complete marker is set; otherwise refuse. |
| Both present | `--no-mdbx` | Use the legacy files. |

`--no-mdbx` lifetime and any eventual removal of SwappedVector are a separate, later decision.

### libmdbx 0.14.4 notes

- URL: `https://libmdbx.dqdkfa.ru/release/libmdbx-amalgamated-${MDBX_VERSION}.tar.xz`
- SHA256SUMS (checked 2026-12-30): `0dd6bf6048d5d208bc20d325cf93c8f88beda95802e9e3aa7958346611c36922  libmdbx-amalgamated-0.14.4.tar.xz`. The downloaded archive matched that hash.
- Archive `VERSION.json`: `"git_describe": "v0.14.4-0-g716ce9d5"`, `"git_commit": "716ce9d5ae5458fa1de44097dc6e8f80ed1e4809"`.
- GitHub mirror tag `v0.14.4` peels to `a032e40c1c06eaf695a163cfc32d4a01ffb8b26c`. The SHA256SUMS hash matches the official archive, so this is treated as mirror rewriting, not a blocker.
- Follow-ups: the PPA must ship the archive in the source package (`docs/packaging.md`, branch `ci/ppa-source-packages`); cache it in CI under a key that includes `MDBX_SHA256`; upgrading means changing version and hash in one commit, with a docs note.
- Download on CMake 3.5: configure-time `file(DOWNLOAD <MDBX_URL> <path> EXPECTED_HASH SHA256=<MDBX_SHA256>)`, then `execute_process(COMMAND ${CMAKE_COMMAND} -E tar xJf ...)` into the build directory. `file(DOWNLOAD)` with `EXPECTED_HASH` is in the CMake 3.5 documentation. A hash mismatch fails configure.

## MDBX runtime settings

Each item is decided or an explicit open question. No numeric geometry or durability choice is recorded yet.

### Geometry

- **Decided:** the node sets initial size, growth step, and upper limit through `mdbx_env_set_geometry()`. When the disk is full, or the upper limit is reached, the write fails with a clean refusal and the database stays uncorrupted. libmdbx reports a full map as `MDBX_MAP_FULL`.
- **Open question:** the values for initial size, growth step, and upper limit.

### Durability

- **Open question:** which sync mode is used for block commits, for example `MDBX_SYNC_DURABLE` versus `MDBX_SAFE_NOSYNC` with periodic `mdbx_env_sync()`.
- **Tradeoff against the crash-atomicity test:** `MDBX_SYNC_DURABLE` flushes each commit, so a kill during a block push reopens with the top block either entirely there or absent, and that committed block stays. `MDBX_SAFE_NOSYNC` with periodic sync still keeps the database from corrupting, but a crash can drop the last unsynced commits, so the reopened top may sit below the last accepted push. The crash-atomicity test still requires that whatever remains is a whole block, never a torn multi-table update.

### Concurrency

- **Decided:** a single writer for block push and pop, plus read transactions for RPC and P2P readers. Read transactions must be short-lived so they do not hold old pages and grow the file.
- **Note:** libmdbx 0.14.4 builds with `MDBX_TXN_CHECKOWNER` on by default (`mdbx-internals.h` in the amalgamated tree; CMake option `MDBX_TXN_CHECKOWNER`). A transaction used from a thread other than the one that began it then fails. RPC and P2P readers must begin and end each read transaction on the same thread.
- **Open question:** whether this build keeps `MDBX_TXN_CHECKOWNER` on.

### Placement

- **Library fact (0.14.4):** on Windows, libmdbx now runs stricter placement checks on network, shared, and layered volumes. A refused open returns `MDBX_EREMOTE` (`ERROR_REMOTE_STORAGE_MEDIA_ERROR` on Windows). The 0.14.4 changelog records this as a backward-compatibility break, including compressed volumes where WOF is active. Cooperative mode requires a local filesystem (`mdbx.h`, `MDBX_EXCLUSIVE` notes).
- **Open question:** how the daemon reports `MDBX_EREMOTE` (log text, exit path, and whether `--no-mdbx` is offered).
- **conceal-desktop impact:** the in-process node opens the chain under `tools::getDefaultDataDirectory(testnet)` (`conceal-desktop/src/NodeAdapter.cpp:443-447`; Windows default is `%APPDATA%` plus the blockchain directory, `src/Common/Util.cpp:289-317`). If that volume is refused, `m_core.init` fails and desktop reports `InitFailureKind::Blockchain` / `NOT_INITIALIZED` (`conceal-desktop/src/CryptoNoteWrapper.cpp:200-203`). Desktop users cannot pass daemon flags the same way. Whether desktop shows a volume-specific message is an open question in that repository.

### Directory and file names

- **Open question:** on-disk MDBX directory and file names under the data directory, including the testnet subdirectory (`tools::getDefaultDataDirectory(true)` appends `/testnet`). `ack/wallet` used `mdbx_blocks`.

## Test plan

No tests are written in this documentation step.

1. **Key-encoding unit tests.** Ordering of heights and hashes; composite keys; round-trip of the helper header. Default comparator order must match numeric height order.
2. **Backend comparison.** The same generated chain (`TestBlockchainGenerator` / `CoreTests`) pushed and popped through SwappedVector and through MDBX must give identical results for block, hash, transaction, and key-image lookups, and identical results across reorgs.
3. **Crash atomicity.** Kill during a block push, reopen: the top block is either entirely there or absent.
4. **Startup matrix.** One test per row of the table above.
5. **`--no-mdbx` regression.** The existing 5.07 repair tests in `tests/UnitTests/TestBlockchainStorageRecovery.cpp` still pass.
6. **Suites.** Follow the existing test-suite notes in [slice 5.0](../5.0/slice.md#test-facts):
   - Local: `UnitTests` (and the new encoding, comparison, crash, and matrix tests once they live there), with a throwaway `HOME`.
   - `CoreTests`: slice 5.0 recorded that this suite was CI-only because it opened the default data directory. Slice 5.07 moved each `do_replay_events` run onto an isolated temp dir (`tests/CoreTests/Chaingen.h`). Comparison runs that need `CoreTests` still belong in CI unless a later note says local `CoreTests` is the default again.
   - `SystemTests` stay the local suite they are today if a daemon start is required.
   - `NodeRpcProxyTests`, `IntegrationTests`, and `TransfersTests` do not count as coverage (slice 5.0).

```text
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build --target UnitTests CoreTests ConcealDaemon -j$(nproc --ignore=2)
ctest --test-dir build -R '^(UnitTests|CoreTests)$' --output-on-failure
```

## Measurement plan

No numbers in this step. Record results later in [progress.md](progress.md).

On the same machine and the same chain height, measure SwappedVector and MDBX for:

- full sync from block 0;
- startup time on an existing chain;
- disk size of the data directory after that height;
- memory of the running node at that height.

Use one machine, one chain, and one height for both backends. Do not mix a partial sync on one backend with a full sync on the other.

## Open questions

- Distinct daemon exit code for "legacy data found" (must not collide with today's `1`).
- On-disk MDBX directory and file names under the data directory, including testnet (`ack/wallet` used `mdbx_blocks`).
- Exact `meta` encodings for schema version, network id, top height, and the migration-complete marker.
- Geometry values: initial size, growth step, and upper limit.
- Durability: sync mode for block commits (`MDBX_SYNC_DURABLE` versus `MDBX_SAFE_NOSYNC` with periodic sync).
- Whether this build keeps `MDBX_TXN_CHECKOWNER` on.
- How the daemon reports a libmdbx `MDBX_EREMOTE` refusal, and how conceal-desktop shows that failure to the user.
- `--no-mdbx` lifetime and any later removal of SwappedVector.
- How conceal-walletd and the conceal-desktop in-process node select a backend, since they do not take daemon flags the same way.
- Whether walletd should keep ignoring `core.init` failure after the new refuse paths exist.

## Pitfalls

- Do not split `Blockchain.cpp` to match `ack/wallet`.
- Do not copy `be_%010d` keys, `MDBX_INTEGERKEY`, or the `pool_state` / `filter_records` tables.
- Do not open an `ack/wallet` MDBX directory.
- A hash mismatch on the libmdbx archive is fatal. Do not fall back to an unchecked download.
- Do not vendor `external/mdbx`.
- Do not migrate, delete, or rename classic files at daemon start.
- `--no-mdbx` must keep the 5.07 repair path.
- One MDBX write transaction per push or pop; a torn multi-table update is a slice failure.
- `cmake_minimum_required(VERSION 3.5)` is unchanged. The download path is `file(DOWNLOAD)` plus `cmake -E tar`, which CMake 3.5 already supports.
- A long-lived read transaction holds old pages and grows the MDBX file.
- On Windows, libmdbx 0.14.4 can refuse a network, shared, or layered volume with `MDBX_EREMOTE`.
- Slice 5.0 lists `Blockchain::init` as consensus code. Keep consensus-sensitive logic out of storage helpers.
- PaymentGateService ignores `core.init` failure today (`PaymentGateService.cpp:160`).
- Downloaded libmdbx is excluded from clang-tidy / clang-format; first-party MDBX files are not.

## Done so far

- 2026-12-30: slice opened. Owner decisions, `ack/wallet` references, current `file:line` sites, test plan, open questions, and pitfalls recorded ([progress.md](progress.md)). No code yet.
- 2026-12-30: corrective pass. CMake 3.5 download path, MDBX runtime settings, measurement plan, and unverified checkpoint-file path recorded. No code yet.

## Done when

- [ ] Proposed DEC-0022 through DEC-0025 are accepted or amended by the owner.
- [ ] Storage interface and both backends land; `Blockchain.cpp` stays whole.
- [ ] Key-encoding unit tests pass.
- [ ] Backend comparison tests pass for lookups and reorgs.
- [ ] Crash-atomicity test passes.
- [ ] One startup-matrix test per row passes.
- [ ] `--no-mdbx` still runs the 5.07 repair tests.
- [ ] Empty data directory creates the selected backend and can sync.
- [ ] libmdbx 0.14.4 is obtained by the recorded policy; hash mismatch fails the configure. `cmake_minimum_required(VERSION 3.5)` stays.
- [ ] Measurement results for SwappedVector and MDBX are recorded in [progress.md](progress.md).
- [ ] clang-format and clang-tidy are clean on every new MDBX file and on touched lines of existing files.
- [ ] `UnitTests` results, and CI `CoreTests` if used, are recorded in [progress.md](progress.md).
- [ ] The roadmap Status row is ticked.
