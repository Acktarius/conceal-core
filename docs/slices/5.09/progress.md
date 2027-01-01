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
