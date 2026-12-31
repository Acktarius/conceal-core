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
