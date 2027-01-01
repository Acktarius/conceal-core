# Progress — slice 5.1

Dated status notes for [slice.md](slice.md). Append; do not rewrite history.

When this slice finishes, tick it in the [roadmap](../../roadmap.md) Status table and add an entry below.

## Entry shape

```markdown
## YYYY-MM-DD — Slice 5.1 (file)

What changed:
Checks:
Live result:
Next:
```

---

## 2026-12-30 — Slice 5.1 (opened)

What changed: slice opened for MDBX blockchain storage. [slice.md](slice.md) records the goal,
owner decisions, `origin/ack/wallet` references with commit SHAs, current `file:line` sites on
`development` at `32741c3c`, the test plan, open questions, and pitfalls. Migration tooling is
[slice 5.11](../5.11/slice.md). Persisted secondary indexes are [slice 5.12](../5.12/slice.md).
Proposed [DEC-0022](../../DECISIONS.md#dec-0022-storage-interface-beside-a-whole-blockchaincpp)
through [DEC-0025](../../DECISIONS.md#dec-0025-libmdbx-0144-download-and-hash-policy). No source,
CMake, or test change.

Checks:

- py-indexer `index_status`: conceal-core snapshot unused (index policy mismatch). Related
  `search_code` for `checkpoint.dat` returned no hits. Fell back to working-tree reads and
  `git show origin/ack/wallet:…`.
- Read `Blockchain.cpp`, `Blockchain.h`, `SwappedVector.h`, `Core.cpp`, `Daemon.cpp`,
  `TransactionPool.cpp`, `Checkpoints.cpp`, `PaymentGateService.cpp` on `development` at
  `32741c3c`.
- `origin/ack/wallet` tip `5d74c988`. `development...ack/wallet` left-right count 242 / 159.
  Three-dot diff: 782 files.
- libmdbx: `SHA256SUMS` lists
  `0dd6bf6048d5d208bc20d325cf93c8f88beda95802e9e3aa7958346611c36922` for
  `libmdbx-amalgamated-0.14.4.tar.xz`. Downloaded archive matched. `VERSION.json` commit
  `716ce9d5`. GitHub tag `v0.14.4` peels to `a032e40c`.
- `docs/af.md` and `docs/av.md` are absent.

Live result: none.

Next: owner review of the slice docs and Proposed DEC entries. Implementation stays after V9
mainnet activation, unless the owner changes that sequencing.

## 2026-12-30 — Slice 5.1 (corrective pass)

What changed: documentation only. [slice.md](slice.md) now records the CMake 3.5
`file(DOWNLOAD)` / `cmake -E tar` path, MDBX runtime settings, the measurement
plan, and the unverified `checkpoint.dat` path (`TODO: verify`).
[DEC-0025](../../DECISIONS.md#dec-0025-libmdbx-0144-download-and-hash-policy)
matches that download path. Measurement numbers are still unrecorded.

Checks:

- CMake 3.5 `file(DOWNLOAD)` documentation lists `EXPECTED_HASH`.
- `cmake/Unbound.cmake` hash-pins with `ExternalProject_Add(... URL_HASH SHA256=...)`.
- libmdbx 0.14.4 amalgamated sources and the 0.14.4 changelog: Windows
  `MDBX_EREMOTE` on refused volumes; `MDBX_TXN_CHECKOWNER` default on.
- `git grep load_checkpoints_from_file` on `development` at `32741c3c`: definition
  only, no caller.

Live result: none.

Next: owner review. Record SwappedVector vs MDBX measurements here when they exist.

## 2026-12-31 — Slice 5.1 (open questions closed)

What changed: documentation only. The owner closed the open questions one at a time.
[slice.md](slice.md) records storage exit codes `64`–`68` and `StorageInitError`;
`<data-dir>/blockchain-mdbx/blocks.mdbx` with `MDBX_NOSUBDIR` and a `mdbx_blocks/`
refusal; `meta` fields `schema_version`, `network_id`, `genesis_hash`,
`migration_complete` (no top height); geometry 32 GiB / 128 MiB / 512 MiB with
`--db-max-size`; durable commits with bounded sync batches (500 blocks or 2 s);
`MDBX_TXN_CHECKOWNER` on with three transaction rules; the refused-volume message;
backend options in `CoreConfig`; the walletd `core.init` check in this slice.
Compaction and multi-file environments are out of scope; frozen segment files are
roadmap placeholder 5.13. DEC-0023 and DEC-0024 updated in place; Proposed
[DEC-0027](../../DECISIONS.md#dec-0027-mdbx-runtime-settings-and-storage-failure-reporting).
Slice 5.11 now names exit code `64`. No source, CMake, or test change.

Checks:

- `git log` on `origin/ack/wallet`: `b30861bf`, `7002c7a2`, `efd98e60`, `1fab70b0`
  (2026-05-02 to 2026-05-03) and tip `5310a9be` (2026-05-22), all by nullcrypto;
  author and commit dates match.
- `mdbx_stat` built from the `ack/wallet` vendored libmdbx 0.12.10 in `/tmp`, run
  read-only: `mdbx_stat -n -e -f -a ~/.conceal-mdbx/mdbx_blocks`. No daemon running.
- `CoreConfig.h`, `ConfigurationManager.cpp:46-96`, `PaymentGateService.cpp:135-175`
  read on `development`.

Baseline (`ack/wallet` database, last written 2026-05-24, about 2.08 M blocks, 4 KiB pages):

| Item | Pages | Size |
| --- | --- | --- |
| File | 3,760,863 | 15.40 GB |
| Live | 2,654,589 | 10.87 GB |
| Free (GC) | 1,106,274 | 4.53 GB |
| `block_entries` | 1,918,368 (1,752,299 overflow) | 7.86 GB |
| `spent_key_images` (19,853,739 entries) | 301,934 | 1.24 GB |
| `meta` | 301,856 | 1.24 GB |
| `block_headers` | 56,521 | 231 MB |
| `heights` + `block_heights` | 74,483 | 305 MB |
| Geometry on disk | upper 128 GiB, growth 256 MiB, shrink 512 MiB | |

Classic `blocks.dat` at a similar height: 7.2 GB (owner).

Live result: none.

Next: owner review of the doc changes and DEC-0022 through DEC-0025 and DEC-0027.
Implementation stays after V9 mainnet activation.

## 2026-12-31 — Slice 5.1 (rollback)

What changed: documentation only. After nullcrypto's note that rollback broke `ack/wallet`
MDBX, [slice.md](slice.md) adds scope item 10 (storage pop mirrors storage push, every delete
checked), a rollback parity test on both backends before and after reopen, a pitfall, and a
dependency on new [slice 5.09](../5.09/slice.md) (one block-pop path; owner chose a separate
slice before 5.1).

Checks: `removeCompleteBlock` at `5310a9be` deletes four tables only; `development`
`removeLastBlock` skips `m_depositIndex.popBlock()` and upgrade detectors.

Live result: none.

Next: owner review.

## 2026-12-31 — Slice 5.1 (startup measurement; 5.12 joins the release)

What changed: documentation only. Classic-backend startup was measured to decide whether an
MDBX start can rebuild secondary indexes every time. It cannot: the owner moved
[slice 5.12](../5.12/slice.md) (persisted indexes) into the same release as 5.1.
[slice.md](slice.md) scope item 4, Decisions, and the measurement plan are updated, including
a `blocks` scan with and without `MDBX_LIFORECLAIM`.

Checks:

- Mainnet chain copied from the owner's data directory to a local ext4 directory; the live
  chain was not opened. `conceal-daemon` rebuilt at `development` `d49061ef`.
- Each run: `--data-dir <copy> --no-console --add-exclusive-node 127.0.0.1:1`, non-default
  P2P and RPC ports, no sync. Stopped with SIGINT after `Blockchain initialized`. Timed with
  `/usr/bin/time -v`. Page cache not dropped (no sudo), so reads were warm.
- Machine: AMD Ryzen 7 7840U, 16 threads, 46 GB RAM, NVMe.
- Second `ack/wallet` database `~/.conceal-mdbx-test/mdbx_blocks` (July 2026, 2,126,278
  blocks, later schema) read with `mdbx_stat`: 9.66 GB file, 13 free pages,
  `block_entries` 7.94 GB, `filter_records` 1.16 GB, no `spent_key_images` or `meta` table.
  A freshly written file has almost no free pages, which supports that the May file's 29 %
  came from update churn.

Live result (height 2,226,561):

| Run | Mode | Chain load (`Loading blockchain` → `Blockchain initialized`) | Process start → initialized | Peak RSS |
| --- | --- | --- | --- | --- |
| M1a | sidecar caches present | 3.6 s | 14.9 s | 2.06 GB |
| M1b | sidecar caches present | 3.6 s | 15.1 s | 2.06 GB |
| M2a | `blockscache.dat` removed, `rebuildCache()` | 487.1 s | 499.1 s | 2.20 GB |

M2b (repeat rebuild) was skipped by choice. The rebuild ran at about 30 s per 100,000 blocks
early in the chain and faster later.

Next: slice 5.12 design in the same release; owner review of the doc changes. The chain copy
at height 2,226,561 and the timing script are kept locally by the owner and reused for the
SwappedVector vs MDBX and 5.12 startup measurements, so later runs use the same chain and height.
