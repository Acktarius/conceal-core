# Progress — slice 6.0

Dated status notes for [slice.md](slice.md). Append; do not rewrite history. Protocol or API detail stays in topic docs, not here.

When this slice finishes, tick it in the [roadmap](../../roadmap.md) Status table and add an entry below. Mid-slice checkpoints are fine when something useful was verified.

## Entry shape

```markdown
## YYYY-MM-DD — Slice 6.0 (short title)

What changed:
Checks:
Live result:
Next:
```

---

## 2026-12-30 — Slice 6.0 (opened)

What changed: slice opened for AI relay advertisements on the existing TCP/Levin session. [slice.md](slice.md) records the goal, scope, later UDP notes, open decisions, and Done when. Relay advertisement v1 omits reachability. No source or test change and no `DEC-XXXX` entry.

Checks:

- Read [roadmap.md](../../roadmap.md), [DECISIONS.md](../../DECISIONS.md) DEC-0004 and DEC-0005, and [ai-provider-discovery.md](../../ai-provider-discovery.md).
- Confirmed slice 6.0 Goal, Depends on, and Done when, including: no UDP listener; loopback RPCs off unless the discovery enable flag is set; TCP/Levin and provider v1 unchanged.

Live result: none. No code yet.

Next: lock the relay advertisement v1 field list and canonical bytes (no UDP endpoint, no host IP), then add the failing unit tests.
