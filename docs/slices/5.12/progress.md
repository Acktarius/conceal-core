# Progress — slice 5.12

Dated status notes for [slice.md](slice.md). Append; do not rewrite history.

When this slice finishes, tick it in the [roadmap](../../roadmap.md) Status table and add an entry below.

## Entry shape

```markdown
## YYYY-MM-DD — Slice 5.12 (file)

What changed:
Checks:
Live result:
Next:
```

---

## 2026-12-30 — Slice 5.12 (placeholder opened)

What changed: placeholder folder for persisted secondary indexes after slice 5.1. [slice.md](slice.md)
lists the indexes that 5.1 rebuilds at startup. No design, source, CMake, or test change.

Checks: documentation only. Slice skill requires both `slice.md` and `progress.md` in every slice folder.

Live result: none.

Next: wait for slice 5.1 storage to land, then write the persist design.

## 2026-12-31 — Joins the 5.1 release

A classic-backend startup measurement at height 2,226,561 showed a full index rebuild takes
487 s against 3.6 s with the sidecar caches ([slice 5.1 progress](../5.1/progress.md)). The
owner moved this slice into the same release as 5.1. [slice.md](slice.md) records the
direction (indexes written in the same transaction as each block) and two new Done-when items.

Next: design the index tables after 5.1's storage interface is mapped.
