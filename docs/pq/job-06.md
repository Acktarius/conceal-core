# Job 06 — P0-4. Per-denomination output counts

**Source:** docs/pq/roadmap.md § P0-4. Confidence: 92. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

The following qwen4 findings were merged after an adversarial review. No Perplexity query was needed — all items are internal design or operational choices about this repository's own audit tooling and run environment, which web search cannot answer (consistent with the existing Perplexity-pass note). Existing Perplexity-pass content above is preserved unchanged; qwen4 verdicts are recorded here.

**1. "None blocking." — AGREE.** Not a question; recorded verbatim. Consistent with roadmap.md:62 (status row), confidence.md:124, and review-final.md:158 (the amount-mode decision is "still open, waiting on per-denomination counts").

**2. Multisig spend-state counting — AGREE on classification, with corrections to the evidence.**
   - Premise verified TRUE (INTERNAL, repo-verifiable): `MultisignatureInput` carries no key-image field (`uint64_t amount; uint8_t signatureCount; uint32_t outputIndex; uint32_t term`, [CryptoNote.h:26-31](/home/katana/project_CPP/conceal-core/include/CryptoNote.h:26)); consensus marks multisig usage by `(amount, outputIndex)` (`m_multisignatureOutputs[in.amount][in.outputIndex].isUsed = true`, [Blockchain.cpp:2985](/home/katana/project_CPP/conceal-core/src/CryptoNoteCore/Blockchain.cpp:2985) push path; :721-727 apply; :3111-3126 rollback); usage record `MultisignatureOutputUsage` ([Blockchain.h:224-236](/home/katana/project_CPP/conceal-core/src/CryptoNoteCore/Blockchain.h:224)) keyed by amount ([Blockchain.h:273](/home/katana/project_CPP/conceal-core/src/CryptoNoteCore/Blockchain.h:273)). Contrast: key-image spends live in `m_spent_keys` ([Blockchain.h:270](/home/katana/project_CPP/conceal-core/src/CryptoNoteCore/Blockchain.h:270), :281), pop erases `KeyInput.keyImage` ([Blockchain.cpp:3105](/home/katana/project_CPP/conceal-core/src/CryptoNoteCore/Blockchain.cpp:3105)).
   - The design question — how the report counts multisig spend state — remains **REQUIRES MAINTAINER DECISION** (settle in the PR), AGREE.
   - Two missing evidence-based notes: (a) the current walker **tracks no spend state at all** (`auditTransactionOutputs` only validates outputs — zero-signature check, term/amount validation, [ChainAudit.cpp:174-206](/home/katana/project_CPP/conceal-core/tests/ChainAudit/ChainAudit.cpp:174); `hasMultisignatureDepositOutput` at :151-162; `main.cpp` walks blocks from storage via `core.get_blocks`, [main.cpp:313](/home/katana/project_CPP/conceal-core/tests/ChainAudit/main.cpp:313), :360, not reading in-memory `m_multisignatureOutputs`). The PR must *replay* `MultisignatureInput` spends against an observed per-amount output list — mirroring the consensus logic above — not just read existing state. (b) node slice 2.95 is a "Multisig output scan" ("Read-only chain walk. Gates slices 3.5 and 3.6" — docs/roadmap.md:31, :240-243); the "run in the same pass" is corroborated, and the multisig spend-state design should be settled **jointly with slice 2.95's scan output**.
   - Caveat on `unspent = outputs − key images, exactly` (roadmap line 176): exact for KeyInput spends only, and only for a full walk from genesis; the formula does not cover multisig outputs; the walker supports `--start/--end` ranges ([main.cpp:37-38](/home/katana/project_CPP/conceal-core/tests/ChainAudit/main.cpp:37)), so a partial-range run would not yield exact unspent counts. Worth a note in the PR, not a blocker.

**3. Synced node and height — REQUIRES MAINTAINER DECISION: AGREE.** Operational decision; no specific node/height pinned anywhere in the repo. Walker accepts `--data-dir <path> [--start N] [--end N] [--testnet]` ([main.cpp:44](/home/katana/project_CPP/conceal-core/tests/ChainAudit/main.cpp:44), parsing :92-109), defaults `endHeight` to `chainHeight - 1` (:297), refuses mdbx data dirs (:47), records `start_height`/`end_height` in JSON output (:427-428). confidence.md:126 requires "node height and date recorded". qwen4 AGREE; no external source can answer it.

**Items not verified / still open:**
- The run's node and height — genuinely maintainer/ops decision (Q3).
- The maintainer's preferred multisig reporting policy (e.g. same per-amount table vs separate section; term-0 vs term≠0 grouping) — open by design (Q2b).
- "One small tested PR" effort estimate — judgment call; the extension is slightly more than "add a report" because spend-state tracking must be added to a walker that currently has none.
- Slice 3 pretty-amount scan details — cross-reference only (docs/roadmap.md:243); the slice 3 section itself was not audited.
- Roadmap commit stamps (2cbd81d4, 22815c8f) — not re-verified against git history.
- Line-number citations — accurate at f69468ae, but the project has moved to section-name citations (formulaes.md:3); job-06.md's line refs are a drift risk, not a current error.
