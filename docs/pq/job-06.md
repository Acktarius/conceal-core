# Job 06 — P0-4. Per-denomination output counts

**Source:** docs/pq/roadmap.md § P0-4. Confidence: 92. Fork: no.

## Task to accomplish
Obtain the number of outputs per denomination on the chain (§6.4, §11) — roadmap lines 173–182. Proposed approach: one PR extending `conceal-chain-audit` (`tests/ChainAudit/`) with a per-amount report: outputs, key images, unspent, for each `Currency::PRETTY_AMOUNTS` entry and for non-pretty amounts separately; multisig outputs and their spend state. Record node height and date. Run in the same pass as node slice 2.95 and the slice 3 pretty-amount scan. Read-only, no fork. Status-table note: "Ready. Extend `conceal-chain-audit`" (phase 0).

## Current state (Today)
`m_outputs` is keyed by amount. `KeyInput.amount` is public, so spent count per amount is the number of key images with that amount, and unspent = outputs minus key images, exactly, without revealing which output (roadmap line 176). The existing read-only walker `conceal-chain-audit` is in tree at `tests/ChainAudit/` (roadmap line 102, confirmed by directory listing).

## How to reach 88
Why at 88 or above (roadmap line 178): public data, existing walker, no consensus change, one small tested PR. P0-4 is the only one of the 25 §11 jobs at or above the 88 bar (line 85).

## Flags & constraints
The roadmap records no Flags line and no constraint (working assumption) line for P0-4.

## Open questions (gap)
1. None blocking.
2. Non-blocking, settle in the PR: multisig outputs are spent by output index, not key image. How does the report count their spend state?
3. Which synced node and height does the run use?

## Status
Confidence 92 — the only §11 job at or above the bar; no blocking gap. The two non-blocking questions are to be settled in the PR (multisig spend-state counting, synced node and height). Status: gap described; Perplexity pass recorded (see Answers section). Answers marked MAINTAINER-DECISION need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

No Perplexity query was run for this file: all items are internal design or operational choices about this repository's own audit tooling and run environment, which web search cannot answer.

1. "None blocking."
   — Not a question; recorded verbatim. Consistent with the file's confidence-92 status: there is no blocking gap to answer.

2. "Non-blocking, settle in the PR: multisig outputs are spent by output index, not key image. How does the report count their spend state?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** This is a design choice for the report inside `tests/ChainAudit/` (how spend state is attributed when the spend mechanism is by output index rather than key image); it is settled in the PR, not by an external source.

3. "Which synced node and height does the run use?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** The choice of synced node and recorded height is an operational decision for the run; the file already requires recording node height and date.