# Slice 5.1 — MDBX blockchain storage

- **Status:** open. Opened 2026-12-30. Documentation only; no source, CMake, or test change yet.
- **Last updated:** 2027-01-01, because [slice 5.09](../5.09/slice.md) closed and this slice's dependency line now records that. Earlier: 2026-12-31, because a startup measurement on mainnet height 2,226,561 showed that rebuilding the secondary indexes takes about 8 minutes, so the owner moved [slice 5.12](../5.12/slice.md) (persisted indexes) into the same release as 5.1. Earlier the same day, because the owner set one delivery workflow for every slice (red, third-party agent code, green, lint, orchestrator verification, human review, human commit and push). Earlier, 2026-12-31: because the owner closed the open questions one at a time: exit codes `64`–`68`, on-disk names `blockchain-mdbx/blocks.mdbx`, `meta` fields, geometry sized from a measured `ack/wallet` database, durable commits with bounded sync batches, scoped transactions with `MDBX_TXN_CHECKOWNER` on, the refused-volume message, backend selection in `CoreConfig`, the walletd `core.init` check, and a storage pop that mirrors the push, built on new [slice 5.09](../5.09/slice.md). Earlier, on 2026-12-30, a corrective pass recorded the CMake 3.5 download path, MDBX runtime settings, the measurement plan, and the unverified checkpoint-file path. Earlier the same day the slice opened with the owner decisions below, the `origin/ack/wallet` MDBX references, and the test plan. Migration tooling is [slice 5.11](../5.11/slice.md). Persisted secondary indexes are [slice 5.12](../5.12/slice.md).
- **Fork:** no. Chain bytes, consensus rules, P2P, and RPC stay the same. Local storage layout changes.
- **Decision:** Proposed [DEC-0022](../../DECISIONS.md#dec-0022-storage-interface-beside-a-whole-blockchaincpp), [DEC-0023](../../DECISIONS.md#dec-0023-mdbx-keys-are-big-endian-and-use-the-default-byte-order-comparator), [DEC-0024](../../DECISIONS.md#dec-0024---no-mdbx-startup-matrix-and-legacy-data-refusal), [DEC-0025](../../DECISIONS.md#dec-0025-libmdbx-0144-download-and-hash-policy), [DEC-0027](../../DECISIONS.md#dec-0027-mdbx-runtime-settings-and-storage-failure-reporting). Owner-agreed policy is recorded under [Decisions](#decisions). The DEC entries stay Proposed until the owner accepts them.
- **On disk:** `<data-dir>/blockchain-mdbx/blocks.mdbx` and `blocks.mdbx-lck` (testnet: `<data-dir>/testnet/blockchain-mdbx/`).

## Goal

Keep `src/CryptoNoteCore/Blockchain.cpp` whole, including the work from slices 5.0, 5.05, and 5.07, and add a storage interface next to it. One binary supports two backends, chosen when the daemon starts: today's swapped vector, and MDBX. MDBX is the default. `--no-mdbx` keeps the classic `blocks.dat` / `blockindexes.dat` store, including the slice 5.07 repair at open.

Chain bytes and consensus rules stay the same. [DEC-0003](../../DECISIONS.md#dec-0003-align-p2p-layer-1-api-to-camelcase-manual-port-from-ackwallet) left MDBX out of the P2P naming port; this slice is that deferred storage work, without the `ack/wallet` file split.

Migration of an existing classic data directory is [slice 5.11](../5.11/slice.md) and ships in the same release.

## Depends on

- Slice 5.05 (clang-tidy cleanup of `Core.cpp`, `Daemon.cpp`, `DaemonCommandsHandler.cpp`, `CryptoNoteProtocolHandler.cpp`). Slice 5.05 follows 5.0.
- Slice 0: the empty-index lookup behavior stays.
- [Slice 5.09](../5.09/slice.md): one block-pop path for reorg and rollback. Closed 2027-01-01. The storage pop in this slice is built on it.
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
   - `meta`: four small fixed fields, see [`meta` fields](#meta-fields). No top height and no serialized indexes.
   A block push or pop never spans two write transactions, and a write transaction holds only whole blocks. At the tip each push or pop is its own durable transaction. While the node is behind, one transaction may hold several whole blocks (bounded; see [Durability](#durability)). No `block_headers` table and no second hash → height table: `ack/wallet` kept both and they overlapped `block_entries`.
4. **Secondary indexes.** 5.1 rebuilds them from stored blocks when they are missing or stale; [slice 5.12](../5.12/slice.md) persists them, and 5.12 ships in the same release, so a healthy MDBX start does not rebuild. Indexes: outputs, multisig outputs, `DepositIndex`, `InvestmentIndex`, payment-id, timestamp, generated-transactions, and message indexes. The rebuild path stays as the fallback and as the reference for 5.12's lookup tests. Measured 2026-12-31 on the classic backend: a full rebuild took 487 s against 3.6 s with the sidecar caches ([progress.md](progress.md)).
5. **`--no-mdbx` and the startup matrix.** See [Decisions](#decisions). Never migrate, delete, or rename files automatically. No interactive prompt. Backend options live in `cn::CoreConfig` so the daemon, walletd `--local`, and the conceal-desktop in-process node share one selection point; see [Backend selection](#backend-selection).
6. **`cmake/mdbx.cmake`.** Download or locate libmdbx 0.14.4, check the hash, and build a first-party static target from the extracted amalgamated sources. `cmake_minimum_required(VERSION 3.5)` stays. No `external/mdbx` in the repository. Do not use libmdbx's `CMakeLists.txt`. `MDBX_BUILD_TOOLS=OFF`.
7. **Lint.** Every new file written for the MDBX feature must pass clang-tidy and clang-format (the repository `.clang-tidy` / `.clang-format`). Existing files are formatted only in the parts the port touches. Downloaded libmdbx sources are excluded.
8. **Files that stay files.** Checkpoints and the transaction pool stay files and behave identically under both backends. See [Out of scope](#out-of-scope).
9. **Rust.** Not used in 5.1. Rust arrives in [slice 5.11](../5.11/slice.md).
10. **Storage pop mirrors storage push.** One write transaction removes the block from `blocks`, `block_hashes`, each of its transaction hashes from `transactions`, and each input key image from `spent_key_images`. Every delete is checked; `MDBX_NOTFOUND` aborts the transaction and fails loudly, because it means the database is already inconsistent. Both pop callers reach it through the single helper from [slice 5.09](../5.09/slice.md). `ack/wallet`'s `removeCompleteBlock` skipped `spent_key_images` and `block_heights` and ignored every `mdbx_del` result (`MDBXBlockchainStorage.cpp:218-251` at `5310a9be`).
11. **walletd `core.init` check.** `PaymentGateService.cpp:160` stops ignoring the result. On failure walletd logs the storage reason and exits with the same storage exit code as the daemon. Only the `--local` path changes. Owner kept this in 5.1 (2026-12-31) because 5.1 creates the new refuse paths.
12. **README.** Document `--db-max-size` / `db-max-size`, the 80 % warning, and when to raise the cap.

## Out of scope

- The `src/Blockchain/` file split from `ack/wallet`.
- Sidechain (now in its own repository), BoltCore / BoltHttp / ClientWallet, the SPV light client, the wallet indexer or dispatcher, and GPU / OpenCL code under `src/pow/` (slices 5.2 / 5.3).
- Supporting databases written by `ack/wallet`.
- Vendoring `external/mdbx` 0.12.10.
- Persisting the secondary indexes listed above. That is slice 5.12, shipped in the same release.
- Migration CLI, Tauri GUI, and conceal-desktop migration offer (slice 5.11).
- Moving checkpoints into MDBX. On `development` at `32741c3c` the daemon loads compiled-in checkpoints (`Checkpoints::load_checkpoints`, `src/CryptoNoteCore/Checkpoints.cpp:162`) and DNS appends (`load_checkpoints_from_dns`, `:116`; `src/Daemon/Daemon.cpp:220-223`). `Checkpoints::load_checkpoints_from_file` (`Checkpoints.cpp:181`) has no caller in this tree, so where `~/.conceal/checkpoint.dat` is written and read is unverified. `TODO: verify`. Slice 5.1 does not change checkpoint behaviour either way. Checkpoints agreed automatically between nodes are out of scope and are not recorded in this slice.
- Moving the transaction pool into MDBX. The pool stays `poolstate.bin`, saved at shutdown and reloaded at startup (`src/CryptoNoteCore/TransactionPool.cpp:722-778`, `src/CryptoNoteConfig.h:146`). The `ack/wallet` `pool_state` table is not ported.
- Removing `SwappedVector`, or deciding how long `--no-mdbx` lives.
- Rust in this slice.
- Compaction of an MDBX file (a compacting copy). Out of scope (owner, 2026-12-31); raising `db-max-size` is the documented fix at the cap.
- Several MDBX environments per chain (for example `blocks_1.mdbx`, `blocks_2.mdbx`). Rejected for 5.1: a write transaction covers one environment, so one block push across files would lose atomicity, and key-image and hash lookups would need every file. Follow-up idea kept: frozen, read-only segment files for old finalized ranges beside one MDBX environment for recent data (prior art: Erigon). Follow-up [slice 5.13](../5.13/slice.md).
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

Owner decisions (2026-12-30, questions closed 2026-12-31). Full proposed text: DEC-0022 through DEC-0025 and DEC-0027.

| Topic | Decision |
| --- | --- |
| Architecture | `Blockchain.cpp` stays whole. Storage interface beside it. Two backends, chosen at start. One binary. Keep 5.0 / 5.05 / 5.07 work. |
| Keys | Big-endian, default comparator, no `MDBX_INTEGERKEY`. Heights 4-byte big-endian `uint32`. One helper header with unit tests. `MDBX_APPEND` on sequential block inserts. No `ack/wallet` string-key databases. |
| Tables | `blocks`, `block_hashes`, `transactions`, `spent_key_images`, `meta`. A push or pop never spans two write transactions; a transaction holds only whole blocks. |
| On-disk names | `<data-dir>/blockchain-mdbx/blocks.mdbx` + `blocks.mdbx-lck`, opened with `MDBX_NOSUBDIR`; the daemon creates the directory. Testnet under `<data-dir>/testnet/`. |
| `meta` | `schema_version`, `network_id`, `genesis_hash`, `migration_complete`. No top height; no large values. |
| Exit codes | Storage range `64`–`68`, plus `StorageInitError` in `core` for in-process users. |
| Secondary indexes | Rebuilt from blocks only when missing or stale. Persisted by slice 5.12, same release as 5.1 (owner, 2026-12-31, after the startup measurement). |
| Release | 5.1, 5.11, and 5.12 ship together, after slice 5.09. |
| Default backend | MDBX everywhere, including conceal-desktop. `--no-mdbx` keeps SwappedVector, including 5.07 repair. Config key `no-mdbx=1`. Command-line flag wins over the config file. Options live in `cn::CoreConfig`. |
| Runtime | See [MDBX runtime settings](#mdbx-runtime-settings). |
| walletd | Checks `core.init` and exits with the storage code (in 5.1). |
| Startup matrix | See below. Distinct exit code when legacy data is found. Never migrate, delete, or rename automatically. No interactive prompt. |
| libmdbx | 0.14.4 amalgamated tarball, SHA256 `0dd6bf6048d5d208bc20d325cf93c8f88beda95802e9e3aa7958346611c36922`. Order: `USE_SYSTEM_MDBX` (≥ 0.14, off by default) → `MDBX_SOURCE_ARCHIVE` (hash still checked) → configure-time `file(DOWNLOAD <MDBX_URL> <path> EXPECTED_HASH SHA256=<MDBX_SHA256>)`, then `execute_process(COMMAND ${CMAKE_COMMAND} -E tar xJf ...)` into the build directory. A hash mismatch is fatal. Own static target from the extracted amalgamated sources. No `external/mdbx`. `cmake_minimum_required(VERSION 3.5)` is unchanged. |
| Lint | New MDBX files: clang-tidy and clang-format. Touched existing files: format only the port hunks. Downloaded libmdbx excluded. |
| Checkpoints and pool | Stay files. Identical under both backends. |
| Rust | Not in 5.1. |
| Attribution | `Co-authored-by: nullcrypto <155117721+nullcryptodev@users.noreply.github.com>` when reusing collaborative `ack/wallet` work. Cherry-pick only pure clean MDBX commits. Otherwise port and write `Ported from <sha>`. Owner approval before every commit. |

### Startup matrix

| Data directory | Flags | Result | Exit |
| --- | --- | --- | --- |
| No chain data | default or `--no-mdbx` | Create the selected backend and sync. | — |
| MDBX only | `--no-mdbx` | Refuse to start and explain. | `65` |
| Legacy only (`blocks.dat` / `blockindexes.dat`) | default | Refuse to start and print three choices: (1) migrate with `conceal-migrate --data-dir <dir>`, (2) move or delete `blocks.dat` and `blockindexes.dat` and resync from block 0, (3) restart with `--no-mdbx`. | `64` |
| Both present | default | Use MDBX only if the migration-complete marker is set; otherwise refuse as legacy only. | `64` on refuse |
| Both present | `--no-mdbx` | Use the legacy files. | — |
| `mdbx_blocks/` (from `ack/wallet`) and no `blockchain-mdbx/` | default | Refuse: unsupported `ack/wallet` database. Never opened. | `67` |
| `blockchain-mdbx/` with unknown or newer `schema_version`, or wrong `network_id` / `genesis_hash` | default | Refuse to start and explain. | `67` |

### Storage exit codes

Today `Daemon.cpp` returns only `0` and `1`. The storage range is reserved so conceal-desktop, systemd (`RestartPreventExitStatus=64 65 66 67 68`), and scripts can tell each case apart. `core` exposes the same reason as `StorageInitError` for in-process users that never see an exit code.

| Code | `StorageInitError` | Meaning |
| --- | --- | --- |
| `64` | `LegacyDataFound` | Classic files without a completed migration, default backend. |
| `65` | `MdbxWithNoMdbx` | Only MDBX data, started with `--no-mdbx`. |
| `66` | `RemoteVolume` | libmdbx refused the volume (`MDBX_EREMOTE`). |
| `67` | `IncompatibleDatabase` | `ack/wallet` `mdbx_blocks/`, unknown schema, or wrong network / genesis. |
| `68` | `MapFull` | `MDBX_MAP_FULL` or out of disk while growing the file. |

`--no-mdbx` lifetime and any eventual removal of SwappedVector are a separate, later decision.

### libmdbx 0.14.4 notes

- URL: `https://libmdbx.dqdkfa.ru/release/libmdbx-amalgamated-${MDBX_VERSION}.tar.xz`
- SHA256SUMS (checked 2026-12-30): `0dd6bf6048d5d208bc20d325cf93c8f88beda95802e9e3aa7958346611c36922  libmdbx-amalgamated-0.14.4.tar.xz`. The downloaded archive matched that hash.
- Archive `VERSION.json`: `"git_describe": "v0.14.4-0-g716ce9d5"`, `"git_commit": "716ce9d5ae5458fa1de44097dc6e8f80ed1e4809"`.
- GitHub mirror tag `v0.14.4` peels to `a032e40c1c06eaf695a163cfc32d4a01ffb8b26c`. The SHA256SUMS hash matches the official archive, so this is treated as mirror rewriting, not a blocker.
- Follow-ups: the PPA must ship the archive in the source package (`docs/packaging.md`, branch `ci/ppa-source-packages`); cache it in CI under a key that includes `MDBX_SHA256`; upgrading means changing version and hash in one commit, with a docs note.
- Download on CMake 3.5: configure-time `file(DOWNLOAD <MDBX_URL> <path> EXPECTED_HASH SHA256=<MDBX_SHA256>)`, then `execute_process(COMMAND ${CMAKE_COMMAND} -E tar xJf ...)` into the build directory. `file(DOWNLOAD)` with `EXPECTED_HASH` is in the CMake 3.5 documentation. A hash mismatch fails configure.

## MDBX runtime settings

All items decided 2026-12-31 ([DEC-0027](../../DECISIONS.md#dec-0027-mdbx-runtime-settings-and-storage-failure-reporting)). Constants live in one place in the MDBX backend.

### `meta` fields

`meta` is the only table with ASCII string keys. It is small and never range-scanned. It holds no large values: `ack/wallet` stored serialized indexes there, and that one table reached 1.24 GB (see the 2026-12-31 measurement in [progress.md](progress.md)).

| Key | Value | Check at open |
| --- | --- | --- |
| `schema_version` | `uint32` big-endian, starts at `1` | Unknown or newer: refuse, exit `67`. |
| `network_id` | 16 raw bytes of `CryptoNote::CRYPTONOTE_NETWORK` | Mismatch: refuse, exit `67`. Stops a testnet database being opened as mainnet. |
| `genesis_hash` | 32 raw bytes | Mismatch: refuse, exit `67`. |
| `migration_complete` | `uint32` big-endian height reached by the migration; present only after slice 5.11 finishes | Used by the "both present" startup row. |

The top height is not stored. It is the last key in `blocks`, read with one cursor step at open, so there is one source of truth.

### Geometry

Sized from the measured `ack/wallet` database, not copied from it. `ack/wallet` changed its upper limit four times between 2026-05-02 and 2026-05-22 (`1<<40` → 32 GiB → 128 GiB for migration → `--size-limit` / `--no-limit` → 128 GiB at the tip). Those changes covered file growth, not chain size. The measured file was 15.4 GB, of which `block_entries` was 7.86 GB (about the classic `blocks.dat`, 7.2 GB), free pages 4.53 GB, and `meta` 1.24 GB. The 5.1 schema is projected at about 9.5–10 GB live at the same height (about 2.08 M blocks).

| Parameter | Value | Reason |
| --- | --- | --- |
| `size_lower` | default (`-1`) | No reason to pin a minimum. |
| `size_now` | default (`-1`) | The file grows with the chain. |
| `size_upper` | 32 GiB | About 3× the projected live size. It guards against runaway growth. On 64-bit it reserves address space, not disk. |
| `growth_step` | 128 MiB | About 1–2 % of the projected size. Fewer remaps during initial sync. |
| `shrink_threshold` | 512 MiB | 4 × growth step, so the file does not flap between sizes. |
| `pagesize` | default (OS, 4 KiB) | The measurement plan compares 4 KiB with 16 KiB, because overflow-page rounding is where the block table wastes space. |
| Flags | `MDBX_NOSUBDIR`, `MDBX_NORDAHEAD`, `MDBX_LIFORECLAIM` | As run on `ack/wallet`. `MDBX_NOSUBDIR` gives the `blocks.mdbx` file name. No `MDBX_WRITEMAP` (dropped in `b30861bf` for corruption risk). |

- Override: `--db-max-size=<GiB>` and config key `db-max-size`. The command line wins. No `--no-limit`: an uncapped database is how `ack/wallet` hid its growth. libmdbx applies a new upper limit on the next open; no migration.
- Warning: log a warning when the file passes 80 % of `size_upper` (about 25.6 GiB at the default).
- At the cap: `MDBX_MAP_FULL` aborts the write transaction. The database stays at the last good block. The daemon logs the current cap and the flag, then exits `68`.
- Disk full while growing: same clean refusal and exit `68`, with a message that says to free disk space.
- The README documents `db-max-size` and when to raise it. Compaction is out of scope.

### Durability

- **Decided (option C):** every commit is `MDBX_SYNC_DURABLE`. At the tip each block push or pop is one transaction. While the node is behind the network, one transaction may hold several whole blocks, bounded by 500 blocks or 2 s, whichever comes first. The bounds are a starting point to confirm in the measurement plan.
- **Rationale:** libmdbx reuses a freed page only after a later durable commit. `ack/wallet` used `MDBX_SAFE_NOSYNC` with 1000- to 50000-block batches (`b30861bf`, `efd98e60`, `1fab70b0`). `7002c7a2` turned it off to stop "runaway file growth", and the migration tool turned it back on. The measured file had 29 % free pages. Durable commits keep page reuse working, and the bounded batches recover most of the initial-sync speed that per-block `fsync` would cost.
- **Crash result:** at most one open batch is lost and downloaded again. The reopened top is always a whole block. No block is ever half written across tables.
- No `MDBX_SAFE_NOSYNC`, no `MDBX_UTTERLY_NOSYNC`, and no periodic `mdbx_env_sync()` path.

### Concurrency

- **Decided:** a single writer for block push and pop, plus read transactions for RPC and P2P readers.
- **Decided (option A):** `MDBX_TXN_CHECKOWNER` stays on (the 0.14.4 default). No `MDBX_NOSTICKYTHREADS`. Rules:
  1. Transactions are scoped RAII objects, never stored as members.
  2. Read transactions end before the function that began them returns.
  3. No transaction is held while waiting on the network or on locks outside storage.
- **Rationale:** `ack/wallet` already began and ended a short transaction in each storage method (`MDBXBlockchainStorage.cpp:101-591` at `5310a9be`), so the check never triggered there. `Blockchain` serializes callers with `m_blockchain_lock`, so a transaction begun in a `Blockchain` call ends on the same thread. A long-lived read transaction holds old pages and grows the file.

### Placement

- **Library fact (0.14.4):** on Windows, libmdbx refuses network, shared, layered, and compressed (WOF) volumes with `MDBX_EREMOTE`. The 0.14.4 changelog records this as a compatibility break. Cooperative mode requires a local filesystem.
- **Decided:** the daemon logs exactly:

  ```text
  Unfortunately, MDBX storage is not supported on the volume holding <data-dir>
  (network, shared, or compressed storage). Please restart with --no-mdbx.
  ```

  and exits `66`. No automatic fallback to `--no-mdbx`: switching backends silently would create classic files the user did not ask for.
- **Why both backends ship:** this is the case the one-binary, two-backend design exists for. A node on a refused volume still runs, with `--no-mdbx`.
- **conceal-desktop impact:** the in-process node opens the chain under `tools::getDefaultDataDirectory(testnet)` (`conceal-desktop/src/NodeAdapter.cpp:443-447`; Windows default is `%APPDATA%` plus the blockchain directory, `src/Common/Util.cpp:289-317`). A refused volume makes `m_core.init` fail, and `core` sets `StorageInitError::RemoteVolume`. Mapping that reason to a message, and offering classic storage by setting `coreConfig.noMdbx = true`, is a follow-up in the conceal-desktop repository.

### Directory and file names

- **Decided:** `<data-dir>/blockchain-mdbx/blocks.mdbx` and `<data-dir>/blockchain-mdbx/blocks.mdbx-lck`, opened with `MDBX_NOSUBDIR`. The daemon creates `blockchain-mdbx/`. Testnet: `<data-dir>/testnet/blockchain-mdbx/blocks.mdbx`.
- **Why not libmdbx directory mode:** directory mode hardcodes `mdbx.dat` / `mdbx.lck` (`MDBX_DATANAME`, `MDBX_LOCKNAME` in `mdbx.h`). `MDBX_NOSUBDIR` keeps a descriptive file name and leaves room for other files in the directory. Tools such as `mdbx_stat -n` must be pointed at the file.
- **Why not `mdbx_blocks`:** `ack/wallet` used `<data-dir>/mdbx_blocks` with incompatible `be_%010d` keys. If `mdbx_blocks/` exists and `blockchain-mdbx/` does not, the daemon refuses with exit `67` and never opens it.

### Backend selection

- **Decided:** `cn::CoreConfig` (`src/CryptoNoteCore/CoreConfig.h`) gains `bool noMdbx = false` (`--no-mdbx` / `no-mdbx=1`) and `uint64_t dbMaxSizeGiB = 32` (`--db-max-size` / `db-max-size=`). Both are registered in `CoreConfig::initOptions`. `Blockchain::init` reads only `CoreConfig`.
- The daemon (`Daemon.cpp:132-135`) and walletd `--local` (`ConfigurationManager.cpp:46`, `:85`, `:95`) get both options from the command line and the config file with no code of their own. walletd already applies the config file first and the command line second.
- conceal-desktop builds `CoreConfig` directly. It needs no change to use MDBX, because `noMdbx` defaults to `false`.
- **Precedence pitfall:** a `bool_switch` is always present in a `variables_map`, with default `false`. walletd calls `coreConfig.init(cmdOptions)` after the config file, so `init` must only assign when the option is not defaulted (`!options["no-mdbx"].defaulted()`), or the command line would reset `no-mdbx=1` from the file.

## Test plan

No tests are written in this documentation step.

1. **Key-encoding unit tests.** Ordering of heights and hashes; composite keys; round-trip of the helper header. Default comparator order must match numeric height order.
2. **Backend comparison.** The same generated chain (`TestBlockchainGenerator` / `CoreTests`) pushed and popped through SwappedVector and through MDBX must give identical results for block, hash, transaction, and key-image lookups, and identical results across reorgs.
3. **Crash atomicity.** Kill during a block push at the tip and during a sync batch, then reopen. The top is always a whole block and no block is half written across tables. At the tip the last committed block is still there.
4. **Startup matrix.** One test per row of the table above, checking the exit code and the `StorageInitError` reason.
5. **`meta` checks.** Unknown schema, wrong `network_id`, and wrong `genesis_hash` each refuse with `67`.
6. **Option precedence.** `no-mdbx=1` in the config file with no flag on the command line stays set, for the daemon and for walletd `--local`. Same for `db-max-size`.
7. **walletd init failure.** walletd `--local` on a legacy-only data directory exits `64` instead of serving RPC.
8. **Rollback parity.** On both backends: push N blocks, then reach height K by `rollbackBlockchainTo(K)` and, separately, by a reorg. Every table, entry count, and lookup must equal a chain pushed straight to K, before and after a reopen. A transaction whose block was popped can be mined again.
9. **Map full.** A small `db-max-size` in a test reaches `MDBX_MAP_FULL`, refuses cleanly, exits `68`, and reopens at the last good block.
10. **`--no-mdbx` regression.** The existing 5.07 repair tests in `tests/UnitTests/TestBlockchainStorageRecovery.cpp` still pass.
11. **Suites.** Follow the existing test-suite notes in [slice 5.0](../5.0/slice.md#test-facts):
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
- memory of the running node at that height;
- MDBX file size and free pages (`mdbx_stat -n -e -f -a <data-dir>/blockchain-mdbx/blocks.mdbx`) after full sync, with 4 KiB and 16 KiB pages;
- initial-sync time with the 500-block / 2 s batch bounds against per-block durable commits;
- startup time on an existing chain with persisted indexes (5.12) against the classic cached start (3.6 s chain load, measured 2026-12-31);
- a full cursor scan of `blocks` with and without `MDBX_LIFORECLAIM`. Page reuse can scatter the physical layout that SwappedVector kept in block order; drop the flag if the scan cost is material.

Baseline: the `ack/wallet` database measured 2026-12-31 is recorded in [progress.md](progress.md). Confirm or change `size_upper`, `growth_step`, and the batch bounds from these results.

Use one machine, one chain, and one height for both backends. Do not mix a partial sync on one backend with a full sync on the other.

## Open questions

Closed 2026-12-31 by the owner, one at a time; answers are in [Decisions](#decisions) and [MDBX runtime settings](#mdbx-runtime-settings). Remaining:

- `--no-mdbx` lifetime and any later removal of SwappedVector. Deferred to a separate, later decision.
- conceal-desktop: message per `StorageInitError` and a "use classic storage" fallback. Follow-up in that repository.
- `checkpoint.dat` writer and reader (`TODO: verify`, see [Out of scope](#out-of-scope)). Does not block 5.1.

## Pitfalls

- Do not split `Blockchain.cpp` to match `ack/wallet`.
- Do not copy `be_%010d` keys, `MDBX_INTEGERKEY`, or the `pool_state` / `filter_records` / `block_headers` tables.
- A storage pop that does not undo every table the push wrote is a slice failure. Check every `mdbx_del` result.
- Do not store serialized indexes or other large values in `meta`.
- Do not use `MDBX_SAFE_NOSYNC`, `MDBX_WRITEMAP`, or `--no-limit`.
- `bool_switch` options are always present; assign from `CoreConfig::init` only when not defaulted.
- Do not open an `ack/wallet` MDBX directory.
- A hash mismatch on the libmdbx archive is fatal. Do not fall back to an unchecked download.
- Do not vendor `external/mdbx`.
- Do not migrate, delete, or rename classic files at daemon start.
- `--no-mdbx` must keep the 5.07 repair path.
- A push or pop never spans two write transactions; a torn multi-table update is a slice failure.
- `cmake_minimum_required(VERSION 3.5)` is unchanged. The download path is `file(DOWNLOAD)` plus `cmake -E tar`, which CMake 3.5 already supports.
- A long-lived read transaction holds old pages and grows the MDBX file.
- On Windows, libmdbx 0.14.4 can refuse a network, shared, or layered volume with `MDBX_EREMOTE`.
- Slice 5.0 lists `Blockchain::init` as consensus code. Keep consensus-sensitive logic out of storage helpers.
- PaymentGateService ignores `core.init` failure today (`PaymentGateService.cpp:160`). 5.1 fixes it.
- Downloaded libmdbx is excluded from clang-tidy / clang-format; first-party MDBX files are not.

## Done so far

- 2026-12-30: slice opened. Owner decisions, `ack/wallet` references, current `file:line` sites, test plan, open questions, and pitfalls recorded ([progress.md](progress.md)). No code yet.
- 2026-12-30: corrective pass. CMake 3.5 download path, MDBX runtime settings, measurement plan, and unverified checkpoint-file path recorded. No code yet.
- 2026-12-31: open questions closed by the owner; `ack/wallet` database measured with `mdbx_stat`. No code yet.

## Done when

- [ ] Proposed DEC-0022 through DEC-0025 and DEC-0027 are accepted or amended by the owner.
- [ ] walletd `--local` exits with the storage code on `core.init` failure.
- [ ] README documents `db-max-size`.
- [ ] Storage interface and both backends land; `Blockchain.cpp` stays whole.
- [ ] Key-encoding unit tests pass.
- [ ] Backend comparison tests pass for lookups and reorgs.
- [ ] Crash-atomicity test passes.
- [ ] Rollback parity test passes on both backends, before and after reopen.
- [ ] One startup-matrix test per row passes.
- [ ] `--no-mdbx` still runs the 5.07 repair tests.
- [ ] Empty data directory creates the selected backend and can sync.
- [ ] libmdbx 0.14.4 is obtained by the recorded policy; hash mismatch fails the configure. `cmake_minimum_required(VERSION 3.5)` stays.
- [ ] Measurement results for SwappedVector and MDBX are recorded in [progress.md](progress.md).
- [ ] `UnitTests` results, and CI `CoreTests` if used, are recorded in [progress.md](progress.md).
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
