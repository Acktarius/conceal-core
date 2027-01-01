# Slice 5.11 — Migration tooling

- **Status:** open. Opened 2026-12-30. Documentation only; no source, CMake, or test change yet.
- **Last updated:** 2026-12-31, because the owner set one delivery workflow for every slice (red, third-party agent code, green, lint, orchestrator verification, human review, human commit and push). Earlier, 2026-12-31: because slice 5.1 fixed the legacy-data exit code at `64` and the MDBX path at `<data-dir>/blockchain-mdbx/blocks.mdbx`; the writer uses the 5.1 durable commit rule. Earlier, 2026-12-30, because the slice opened with `conceal-migrate`, the Tauri GUI under `rust/migrate-gui`, proposed Rust plumbing, and conceal-desktop integration. Ships in the same release as [slice 5.1](../5.1/slice.md).
- **Fork:** no. Local storage conversion only. Chain bytes and consensus rules stay the same.
- **Decision:** Proposed [DEC-0026](../../DECISIONS.md#dec-0026-rust-enters-through-slice-511-migration-tooling). CLI name checked against [binary-naming.md](../../binary-naming.md). Storage and `--no-mdbx` policy stay in 5.1 / DEC-0022 through DEC-0025.

## Goal

Ship a one-way migrator from the classic swapped-vector files to the 5.1 MDBX store. `conceal-migrate` is a C++ CLI built with the daemon. A Tauri GUI in this repository runs that CLI as a process and reads its JSON progress. conceal-desktop reacts to the "legacy data found" exit code by offering migration.

The tool never deletes the old files unless the operator passes `--remove-legacy` after success.

## Depends on

- [Slice 5.1](../5.1/slice.md): MDBX storage code, key encoding, tables, and the migration-complete marker.
- Slice 5.07: the classic reader uses the repaired `SwappedVector` open path.

## Scope

1. **`conceal-migrate` (C++ CLI, built with the daemon).**
   - Reads the SwappedVector files with the existing code, including the 5.07 repair.
   - Writes through the 5.1 MDBX storage code.
   - One write transaction per batch.
   - Resumable from the MDBX top height.
   - Checks each block hash.
   - Sets the migration-complete marker only at the end.
   - Prints one JSON line per batch for progress.
   - Never deletes the old files. `--remove-legacy` is explicit and allowed only after success.
   - Data directory flag: `--data-dir <dir>` (the daemon refusal text in 5.1 names this form).
2. **Name check.** [binary-naming.md](../../binary-naming.md) accepted `conceal-daemon`, `conceal-wallet`, `conceal-walletd`, and `conceal-optimizer`: branded, kebab-case, `conceal-` prefix, no legacy aliases. `conceal-migrate` matches that pattern. `ack/wallet` shipped `conceald-migrate` and `conceald-migrate-gui`; those names are not reused.
3. **Tauri GUI** under `rust/migrate-gui`. It runs `conceal-migrate` as a process and reads its JSON progress. No linking with the C++ code. It replaces the wxWidgets GUI and the `BUILD_MIGRATION_GUI` option from `ack/wallet`.
4. **First Rust plumbing (proposed).** Cargo workspace `rust/`, `rust-toolchain.toml`, `cargo fmt`, clippy and test in CI, and a `WITH_RUST` CMake option (off by default) so the PPA can still build without Rust.
5. **conceal-desktop.** React to the "legacy data found" exit code (`64`, or `StorageInitError::LegacyDataFound` for the in-process node; set in [slice 5.1](../5.1/slice.md#storage-exit-codes)) by offering migration. Desktop work lives in that repository; this slice records the contract.

## Out of scope

- Changing 5.1 tables, keys, or the startup matrix.
- wxWidgets, `BUILD_MIGRATION_GUI`, `conceald-migrate`, and `tools/migrate.sh`.
- Linking the GUI to C++.
- Automatic migration at daemon start.
- Deleting classic files without `--remove-legacy`.
- Sidechain, BoltCore / BoltHttp / ClientWallet, SPV, wallet indexer / dispatcher, GPU / OpenCL, and the `src/Blockchain/` split.
- Opening `ack/wallet` MDBX databases.
- Persisted secondary indexes (slice 5.12).
- ratatui concealcli (slice 5.4).

## Reference implementation (`origin/ack/wallet`)

Branch tip `5d74c9889100e90025eea9b91cce1c6c8b07c707`. Take only migration-related work.

| Path | Last commit on `ack/wallet` | Role for this slice |
| --- | --- | --- |
| `src/Tools/MigrationTool.cpp` | `d0e35a62ffe0622328862fc7befda35e5ca6704c` (merge). First add `3c065305`. `--help` in `c658dbd3` / `75793006`. | C++ migrator sketch. Binary was `conceald-migrate`. Used `--old-dir` / `--new-dir`, optional `--skip-validation`, default batch 50000. |
| `src/Tools/Migration-gui/` | `a4b4255f7f47c1afb689d2063b84b54f453a5747` | wxWidgets GUI. First add `b3aca0d1`. Replaced, not ported as wxWidgets. |
| `tools/migrate.sh` | `4199e030752d94b6c724555c09636e78e3466cb7` | Interactive bash launcher. Not ported. |
| `src/Storage/MDBXBlockchainStorage.{h,cpp}` | `5310a9beeec540177df408d72e198286173b8ea4` | Writer used by the old tool. 5.11 writes through the 5.1 storage code instead. |

### Candidate source commits per area

Same attribution rule as slice 5.1: cherry-pick only a purely MDBX / migration commit that applies cleanly, keeping its original author; otherwise port by hand and add `Ported from <sha>`. Collaborative `ack/wallet` work with nullcrypto carries:

```text
Co-authored-by: nullcrypto <155117721+nullcryptodev@users.noreply.github.com>
```

No other co-author trailers. Every commit waits for the owner's approval.

| Area | Candidate commits | Port or cherry-pick |
| --- | --- | --- |
| C++ migration tool | `965ee0d842de0390f2ea27accb82bf8060485c39` first tool; `efd98e60d3ec5f0d4bdad684c017591c5e199c50` batch size; `1fab70b0dd9e99600bb1a38cac7c800ef76335df` size limit; `9146a428fff0154fa0409beb3dcf8780c9a539e9` safe mode; `08974e5098b89dbf1cd5dd1f9c0ec62da093746a` update after storage refactor; `46e8c5496371244499db3073dc8ebc314b868244` migration loop | Likely port. Paths, binary name, validation, and storage API differ. |
| `--help` | `757930061e66aafb1997af6e9071b6a0888eae50`; `c658dbd353753d223f8ff42ab3c68475ef6614f8` | Small; port if the help text still applies. |
| wxWidgets GUI | `b3aca0d1c6a18aa47d31e7598ba9ac78c65e9d00` and later MinGW / CI fixes through `a4b4255f` | Do not port wxWidgets. Use only as a behavior sketch for the Tauri GUI. |
| Launcher script | `4199e030752d94b6c724555c09636e78e3466cb7` | Do not port. |
| Mixed | `5a811cf98a9b2b48b3b91ccba7c93ad4df339c05`; `87398ef77ed7290385b3df45f634c426c4a58fb9`; `8970eb26ad1b3022d7179bc01492b7ea4458c529` | Port only migration hunks that still apply. |

## Current file:line sites

`development` at `32741c3c`. There is no migration tool on this branch yet.

- Classic reader: `src/CryptoNoteCore/SwappedVector.h:349-357` (recovering open), `src/CryptoNoteCore/Blockchain.cpp:660-680` (`openBlocks`).
- File names: `src/CryptoNoteConfig.h:143-144`.
- Daemon data dir: `src/Daemon/Daemon.cpp:114`, `:161`.
- Shipped CLI names: `src/CMakeLists.txt:96-99`.
- `ack/wallet` tool flags and `conceald-migrate` name: see the reference table above.

## Decisions

| Topic | Decision |
| --- | --- |
| CLI | `conceal-migrate`, C++, built with the daemon. Matches [binary-naming.md](../../binary-naming.md). |
| Reader | Existing SwappedVector code, including 5.07 repair. |
| Writer | 5.1 MDBX storage code. One durable write transaction per batch of whole blocks; no `MDBX_SAFE_NOSYNC` ([DEC-0027](../../DECISIONS.md#dec-0027-mdbx-runtime-settings-and-storage-failure-reporting)). Resume from MDBX top height. Check each block hash. Marker only at the end. |
| Progress | One JSON line per batch. |
| Legacy files | Kept unless `--remove-legacy` after success. |
| GUI | Tauri, `rust/migrate-gui`, process + JSON. Replaces wxWidgets and `BUILD_MIGRATION_GUI`. |
| Rust plumbing | Proposed: workspace `rust/`, `rust-toolchain.toml`, fmt / clippy / test in CI, `WITH_RUST` off by default. |
| Desktop | Offer migration when the daemon exits with the 5.1 "legacy data found" code `64`. |
| Attribution | Same rule as slice 5.1. |

## Test plan

No tests are written in this documentation step.

1. Migrate a generated classic directory; daemon opens the MDBX result; marker is set only after the last block.
2. Interrupt a run and resume from the MDBX top height; hashes still match.
3. A damaged classic tail is repaired by the 5.07 open path before blocks are copied.
4. `--remove-legacy` is refused before success and removes the classic files only after success.
5. JSON progress is one object per batch and is readable by the GUI process.
6. Default CMake build (`WITH_RUST` off) still produces the daemon and `conceal-migrate` without a Rust toolchain.
7. Suites: follow [slice 5.0 test facts](../5.0/slice.md#test-facts) and the 5.1 note on `CoreTests`. Local: `UnitTests` with a throwaway `HOME`. CI: `CoreTests` if the comparison uses that generator.

## Open questions

- Whether the GUI is built from CMake (Corrosion) or by Cargo alone.
- Default batch size ( `ack/wallet` used 50000).
- JSON field names for progress lines.
- Whether `conceal-migrate` is installed by Arch / Debian packages in the same release.
- Exact conceal-desktop UX for the migration offer (that repository).

## Pitfalls

- Do not reuse `conceald-migrate` or `BUILD_MIGRATION_GUI`.
- Do not set the migration-complete marker before the last block is written and checked.
- Do not delete classic files unless `--remove-legacy` is passed after success.
- Do not link the Tauri GUI to C++.
- Do not require Rust for the default PPA / package build.
- Do not write `ack/wallet` string keys.
- Resume must not rewrite blocks already in MDBX with a different hash.
- `tools/migrate.sh` prompts interactively; the new CLI does not.

## Done so far

- 2026-12-30: slice opened. Goal, name check, references, proposed Rust plumbing, test plan, and open questions recorded ([progress.md](progress.md)). No code yet.

## Done when

- [ ] `conceal-migrate --data-dir <dir>` converts a classic directory and sets the marker only at the end.
- [ ] The daemon opens the migrated directory.
- [ ] Resume after interrupt keeps matching hashes.
- [ ] Classic files remain unless `--remove-legacy` after success.
- [ ] JSON progress is one line per batch.
- [ ] Tauri GUI runs the CLI as a process.
- [ ] Default build works with `WITH_RUST` off.
- [ ] conceal-desktop contract for the legacy-data exit code is recorded; desktop implementation may land in that repository.
- [ ] Proposed DEC-0026 is accepted or amended.
- [ ] Results are recorded in [progress.md](progress.md).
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
