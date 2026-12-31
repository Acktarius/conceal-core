# Progress — slice 5.11

Dated status notes for [slice.md](slice.md). Append; do not rewrite history.

When this slice finishes, tick it in the [roadmap](../../roadmap.md) Status table and add an entry below.

## Entry shape

```markdown
## YYYY-MM-DD — Slice 5.11 (file)

What changed:
Checks:
Live result:
Next:
```

---

## 2026-12-30 — Slice 5.11 (opened)

What changed: slice opened for migration tooling that ships with [slice 5.1](../5.1/slice.md).
[slice.md](slice.md) records `conceal-migrate`, the name check against
[binary-naming.md](../../binary-naming.md), the Tauri GUI, proposed Rust plumbing, desktop
integration, `ack/wallet` references, the test plan, and open questions. Proposed
[DEC-0026](../../DECISIONS.md#dec-0026-rust-enters-through-slice-511-migration-tooling).
No source, CMake, or test change.

Checks:

- [binary-naming.md](../../binary-naming.md): shipped names are `conceal-daemon`,
  `conceal-wallet`, `conceal-walletd`, `conceal-optimizer`. `conceal-migrate` follows that
  kebab-case `conceal-` pattern. `ack/wallet` `conceald-migrate` does not.
- `origin/ack/wallet` `src/Tools/MigrationTool.cpp`, `src/Tools/Migration-gui/`,
  `tools/migrate.sh` read at tip `5d74c988`.
- `docs/af.md` and `docs/av.md` are absent.

Live result: none.

Next: owner review. Implementation follows slice 5.1 storage code.
