# docs/pq — the post-quantum (PQ) track

This directory holds the planning and working documents for moving conceal-core to post-quantum cryptography. It is separate from the node roadmap in [../roadmap.md](../roadmap.md): the PQ fork uses its own height and does not share the unscheduled height of node slices 3, 3.5, 3.6 and 4 ([roadmap.md](roadmap.md)).

This README explains what each file is for and how a job flows through the track. It is guidance only — for the plan itself see the files below.

## Which file is the source of truth

- **[roadmap.md](roadmap.md)** is the source of truth for *what jobs exist, their status (⬜/✅) and their confidence scores*. It is the plan, not the detail.
- **[DECISIONS.md](DECISIONS.md)** is the anchor for *durable choices* (algorithms, formats, heights, defaults, licences). Choices never live only in a job file or the progress log; they become `DEC-PQ-XXXX` entries here.
- **[progress.md](progress.md)** is the append-only *history*. Dated entries are added, never rewritten.

## The files, one by one

### [roadmap.md](roadmap.md) — a musician's partition for orchestration

The roadmap is the partition an orchestrator works from: it lists all **27 jobs** of the track — the 25 jobs of the CCX-PQ-002 §11 roadmap plus the two unscored infrastructure tracks KX-1 and AU-1 — each with its task, phase, confidence score, fork flag and status (⬜ or ✅). It also carries the rules of the track (no hand-rolled cryptography, key exchange first, the allowed public-key set ML-KEM/ML-DSA/P-384/RSA-3072, no consensus change without a DEC entry), the library facts checked against release notes, the code facts the jobs depend on, the order of work, a per-job section (intent, proposed shape, what would reach 88, open questions before start), and the flagged-algorithms table.

Like a partition, it tells you what to play and when — not how to play every note. It is the plan; the detail lives in the job files. When a job is done, its ⬜ is changed to ✅ *here*, a dated entry is appended to [progress.md](progress.md), and a job that fixes an algorithm, a format, a height or a default also gets an entry in [DECISIONS.md](DECISIONS.md).

### [job-01.md](job-01.md) … [job-27.md](job-27.md) — all tasks for the job, the questions, formulaes, progress

One file per job, numbered sequentially in roadmap order: [job-01.md](job-01.md) is KX-1, [job-02.md](job-02.md) is AU-1, [job-03.md](job-03.md) is P0-1, and so on through [job-27.md](job-27.md), which is P5-1. Each file holds:

- **Task to accomplish** — the job's task and the roadmap's proposed approach.
- **Current state (Today)** — what the code and repository show today.
- **How to reach 88** — the roadmap's "to reach 88" list (KX-1 and AU-1 are not scored and carry Done-when criteria instead).
- **Flags & constraints** — flagged algorithms and working assumptions.
- **Open questions (gap)** — the questions that still need answers before the job can start; this is the gap description.
- **Status** — where the job stands.
- **Answers (Perplexity pass)** — the external-research pass over the open questions, with each answer marked either **EXTERNAL-FACT answered via Perplexity** (with citations) or **REQUIRES MAINTAINER DECISION — not answerable via Perplexity** (some files also mark items INTERNAL, answered from or left open by repository source).

The formulas the job turns on are not restated in the job file; they are collected per job in [formulaes.md](formulaes.md), which job files cite where relevant (for example [job-11.md](job-11.md) cites `formulaes.md` for the HQC ciphertext discrepancy).

### [progress.md](progress.md) — the central progress log

Dated status notes for the whole track. Append; do not rewrite history. Entries follow the shape from [../progress.md](../progress.md): *What changed / Checks / Live result (optional) / Next*. Choices do not go here — they go in [DECISIONS.md](DECISIONS.md).

### [DECISIONS.md](DECISIONS.md) — the anchor

Durable choices for the PQ track, using their own `DEC-PQ-XXXX` numbering so they never collide with the node `DEC-XXXX` sequence. Entries are append-only; when a decision changes, the old entry is marked Superseded and linked to the new one. All seven current entries (DEC-PQ-0001 to DEC-PQ-0007: amount mode, KEM set, address form, sunset height, licence, ring-size floor, transaction version 3) are **Proposed** — none is accepted. Each records the open choice named by the 2026-12-10 feasibility assessment and the recommended option; a maintainer accepts, rejects or replaces it. Acceptance is the maintainer's call.

### [01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md](01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md) and [02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md](02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md) — the concept

These two v0.10 draft documents (both dated 2026-12-05) are what the PQ track is meant to achieve. CCX-PQ-001 is the problem statement and fact sheet: the facts, the problem (privacy resting on elliptic curves assumed breakable, with lattice-only replacements questioned), the need, the weighted key constraints (EC alone FC13, lattice alone FC14, …), what is at stake, and the success criteria. CCX-PQ-002 is the annex plan: the recorded decisions, the functional analysis (FP/FS/FC weights), the candidate comparison, the Plan L architecture (hash-based STARK shielded pool, AND-combined KEM, versioned crypto suites, aggregation and pruning, migration path with a sunset), the migration mapping, the §11 roadmap the job list is built from, and the §12 open decisions. Section references (§…) in the other files point to CCX-PQ-002.

## How a job flows

1. **Read the roadmap.** Find the job in [roadmap.md](roadmap.md): its intent, confidence, fork flag, "to reach 88" list and open questions before start.
2. **Open the job file.** `job-NN.md` (NN = the job's position in roadmap order) restates the task and holds the open questions (the gap) plus the Perplexity answer pass.
3. **Answer the questions.** External facts get answered and cited (EXTERNAL-FACT); maintainer-choice items stay marked REQUIRES MAINTAINER DECISION until a maintainer, a DEC, a measurement or a named document answers them.
4. **Log progress.** When work happens, append a dated entry to [progress.md](progress.md) — What changed / Checks / Next. Never rewrite earlier entries. When a job is done, flip its ⬜ to ✅ in the roadmap.
5. **Anchor the choice.** If the job fixes an algorithm, a format, a height or a default, add or update an entry in [DECISIONS.md](DECISIONS.md) (Proposed until a maintainer accepts; Superseded-and-link when it changes).

## Reading order

1. **Concept first:** [01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md](01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md), then [02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md](02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md).
2. **The plan:** [roadmap.md](roadmap.md).
3. **The jobs:** [job-01.md](job-01.md) … [job-27.md](job-27.md), in roadmap order.
4. **Choices and history:** [DECISIONS.md](DECISIONS.md) and [progress.md](progress.md).
5. **Supporting files:** [confidence.md](confidence.md) (per-job asks and the verification log), [formulaes.md](formulaes.md) (per-job formulas with anchors and sources), [review-final.md](review-final.md) (the final review of CCX-PQ-002, which consolidates [review-qwen.md](review-qwen.md), [review-ink-1.md](review-ink-1.md), [review-ink-2.md](review-ink-2.md) and [review-ink-3.md](review-ink-3.md); its findings F-1 to F-9 are cited throughout the track).

## Confidence, the 88 bar, and how to read answers

- **Confidence is judgement, not measurement.** It is the judgement that a job can be done as specified in CCX-PQ-002 in this codebase. **88 is the bar for starting a job as written.** 24 of the 25 §11 jobs are under 88; only P0-4 is at or above it (92). KX-1 and AU-1 are not scored. Each job under 88 says what would move it to 88 or above; [confidence.md](confidence.md) holds the concrete per-job asks.
- **Perplexity answers are split by kind.** In each job file, an **EXTERNAL-FACT** answer is something web research could answer, recorded with its citations; a **REQUIRES MAINTAINER DECISION** item is an internal choice (policy, custody, tag numbering, fork heights) that no web source can answer. Perplexity answers do not change scores or make decisions; decisions are made in [DECISIONS.md](DECISIONS.md) by the maintainer.

Last updated: 2026-12-11, because this README was created for guidance on navigating the docs/pq track. No plan, score, status or decision changed.
