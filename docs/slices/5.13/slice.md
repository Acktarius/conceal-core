# Slice 5.13 — Frozen segment files

- **Status:** open. Opened 2026-12-31. Placeholder; documentation only, no design, source, or test change yet.
- **Last updated:** 2026-12-31, because the owner set one delivery workflow for every slice (red, third-party agent code, green, lint, orchestrator verification, human review, human commit and push). Earlier, 2026-12-31: because the slice opened from the slice 5.1 review of several MDBX files per chain.
- **Fork:** no. Local storage layout only. Chain bytes, consensus rules, P2P, and RPC stay the same.
- **Decision:** none yet.

## Goal

Move old, finalized block ranges out of the single MDBX environment from [slice 5.1](../5.1/slice.md) into immutable, read-only segment files. Recent data stays in MDBX. Frozen data never takes part in a write transaction, so a block push or pop stays atomic inside one MDBX environment.

## Background

During the slice 5.1 review (2026-12-31) the owner asked about splitting the chain across several MDBX files (`blocks_1.mdbx`, `blocks_2.mdbx`). That was rejected for 5.1: a libmdbx write transaction covers one environment, so one push would span files and lose atomicity, and key-image and hash lookups would have to check every file ([slice 5.1 Out of scope](../5.1/slice.md#out-of-scope)). Frozen segments avoid both problems because they are written once and then only read.

Prior art: Erigon (Ethereum) keeps recent state in MDBX and exports finalized ranges to read-only snapshot segment files.

## Depends on

- [Slice 5.1](../5.1/slice.md): the MDBX environment and storage interface.
- [Slice 5.12](../5.12/slice.md): persisted secondary indexes, so lookups into frozen ranges do not rely on a startup rebuild.

## Open questions

- Which height counts as finalized (checkpoints, a fixed depth, or both).
- Segment format, size, and naming under `<data-dir>/blockchain-mdbx/`.
- How hash and key-image lookups reach frozen ranges (index kept in MDBX, or per-segment index).
- How segments are verified at open, and whether they can be shared between nodes.
- How `--no-mdbx` and slice 5.11 migration interact with segments.

## Done so far

- 2026-12-31: slice opened as a placeholder ([progress.md](progress.md)). No design or code yet.

## Done when

- [ ] Meaningful unit tests for writing, verifying, and reading segments, and for lookups that cross the segment / MDBX boundary.
- [ ] Open questions above answered and recorded, with a DEC entry for the segment format.
- [ ] Results recorded in [progress.md](progress.md).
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
