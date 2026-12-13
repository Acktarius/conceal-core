# docs/pq — the post-quantum (PQ) track

This directory holds the planning and working documents for moving conceal-core to post-quantum cryptography. It is separate from the node roadmap in [../roadmap.md](../roadmap.md): the PQ fork uses its own height and does not share the unscheduled height of node slices 3, 3.5, 3.6 and 4 ([roadmap.md](roadmap.md)).

This README is the entry point. It explains the layout, the working convention and how a job flows through the track. It is guidance only; the plan itself is in the files below.

## Layout: four parts

| Part | File | Role |
| --- | --- | --- |
| Entry point | [README.md](README.md) | This file: layout, convention, reading order |
| Orchestration | [roadmap.md](roadmap.md) | The job index (number, ID, job file link, status, confidence, blockers), phase overview, order of work, cross-cutting blockers, DEC pointers, sources, rules |
| Per-job partition | [job-01.md](job-01.md) … [job-27.md](job-27.md) | One file per job: its own task, current state, what would reach 88, flags, open questions and answers |
| Event log | [progress.md](progress.md) | The single chronological log of events for the whole track. Append only |

Durable choices live in [DECISIONS.md](DECISIONS.md), the anchor. The concept documents and supporting files are listed under [Reading order](#reading-order).

## Which file is the source of truth

- **[roadmap.md](roadmap.md)** is the source of truth for *what jobs exist, their status and their confidence scores*. It is the plan, not the detail.
- **[job-01.md](job-01.md) … [job-27.md](job-27.md)** are the source of truth for *each job's task and questions*, and they hold the answer passes.
- **[DECISIONS.md](DECISIONS.md)** is the anchor for *durable choices* (algorithms, formats, heights, defaults, licences). Choices never live only in a job file or the progress log; they become `DEC-PQ-XXXX` entries here.
- **[progress.md](progress.md)** is the append-only *history*. Dated entries are added, never rewritten.

## Working convention: "let's work on job N"

When someone says "let's work on job N" (N is 01 to 27, or a job ID such as P1-5):

1. **Check [roadmap.md](roadmap.md) first.** Find row N in the [Job index](roadmap.md#job-index): its status, confidence, blockers and dependencies, and the link to `job-NN.md`. Check the cross-cutting blockers and DEC pointers below the index.
2. **Check [progress.md](progress.md)** for the job's event history. Entries name the job ID.
3. **Open `job-NN.md`** for the task, the open questions and the answers so far.

Status words in the roadmap:

- `not started`: no work on the deliverable yet. The gap analysis and research passes in the job file do not count as starting.
- `started`: work on the deliverable is under way and logged in [progress.md](progress.md).
- `incomplete`: work stopped short of the job's criteria, or was reverted; the progress entry says what is missing.
- `done`: the deliverable landed and its check is recorded in [progress.md](progress.md).

All 27 jobs are `not started` today.

## The files, one by one

### [roadmap.md](roadmap.md): a musician's partition for orchestration

The roadmap is the partition an orchestrator works from. Its job index lists all **27 jobs** of the track (the 25 jobs of the CCX-PQ-002 §11 roadmap plus the two unscored infrastructure tracks KX-1 and AU-1) by job number (01 to 27) and job ID (KX-1 to P5-1), each with its job file link, phase, status, confidence score, fork flag, blockers and a pointer to [progress.md](progress.md). It also carries the rules of the track (no hand-rolled cryptography, key exchange first, the allowed public-key set ML-KEM/ML-DSA/P-384/RSA-3072, no consensus change without a DEC entry), the library facts checked against release notes, the phase overview, the order of work, the cross-cutting blockers, the DEC pointers, the code facts the jobs depend on, and the flagged-algorithms table.

Like a partition, it tells you what to play and when, not how to play every note. The detail lives in the job files. When a job's status changes, the row is updated *here*, a dated entry is appended to [progress.md](progress.md), and a job that fixes an algorithm, a format, a height or a default also gets an entry in [DECISIONS.md](DECISIONS.md).

### [job-01.md](job-01.md) … [job-27.md](job-27.md): the per-job partition

One file per job, numbered in roadmap order: [job-01.md](job-01.md) is KX-1, [job-02.md](job-02.md) is AU-1, [job-03.md](job-03.md) is P0-1, and so on through [job-27.md](job-27.md), which is P5-1. Line 3 of each file links back to this README, [roadmap.md](roadmap.md) and [progress.md](progress.md). Each file holds:

- **Task to accomplish**: the job's task and the proposed approach.
- **Current state (Today)**: what the code and repository show today.
- **How to reach 88**: the "to reach 88" list (KX-1 and AU-1 are not scored and carry Done-when criteria instead).
- **Flags & constraints**: flagged algorithms and working assumptions, such as the Rust working assumption on P1-1, P2-1c and P2-3.
- **Open questions (gap)**: the questions that still need answers before the job can start.
- **Status**: where the job's gap description and answer passes stand.
- **Answers (Perplexity pass)**: the external-research pass over the open questions, with each answer marked **EXTERNAL-FACT answered via Perplexity** (with citations), **REQUIRES MAINTAINER DECISION — not answerable via Perplexity**, or, in some files, INTERNAL (answered from, or left open by, repository source).
- **qwen4 verification pass** (merged 2026-12-12, inside the Answers section): an independent read-only check of the Perplexity answers and the open questions, audited against Perplexity. Verdicts are AGREE, DISAGREE or UNVERIFIED with file:line citations, followed by items not verified and **suggested corrections**. The corrections are not applied: they stay in the job file until a maintainer reconciles them, and until then the task text, the roadmap, the scores and the decisions are unchanged. Some verdicts contradict the Perplexity answer above them (for example the HQC-128 ciphertext figure in [job-11.md](job-11.md)); read both.

Line numbers that the job files cite for other files (`roadmap lines N`, `roadmap.md:N`, `README.md:N`) refer to those files at `12ac86ad`, before the 2026-12-12 layout alignment. Their `job-NN.md:N` references are still valid, because the alignment added no lines to the job files.

The formulas a job turns on are not restated in the job file; they are collected per job in [formulaes.md](formulaes.md), which job files cite where relevant (for example [job-11.md](job-11.md) cites `formulaes.md` for the HQC ciphertext discrepancy).

### [progress.md](progress.md): the single chronological log

Dated notes for every event on the track, in order. Append; do not rewrite history. Entries follow the shape from [../progress.md](../progress.md): *What changed / Checks / Live result (optional) / Next*. Dates are America/Toronto. Choices do not go here; they go in [DECISIONS.md](DECISIONS.md).

### [DECISIONS.md](DECISIONS.md): the anchor

Durable choices for the PQ track, using their own `DEC-PQ-XXXX` numbering so they never collide with the node `DEC-XXXX` sequence. Entries are append-only; when a decision changes, the old entry is marked Superseded and linked to the new one. All nine current entries (`DEC-PQ-0001` to `DEC-PQ-0009`: amount mode, KEM set, address form, sunset height, licence, ring-size floor, transaction version 3, separate `P1-1` benchmark repository, Stage 1 Rust acceptance for the `P1-1` benchmark only) are **Proposed**; none is accepted. Entries `DEC-PQ-0001` to `DEC-PQ-0007` record the open choices named by the 2026-12-10 feasibility assessment and the recommended option; `DEC-PQ-0008` and `DEC-PQ-0009` record maintainer-proposed decisions for `P1-1`. Acceptance is the maintainer's call.

### [01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md](01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md) and [02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md](02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md): the concept

These two v0.10 draft documents (both dated 2026-12-05) are what the PQ track is meant to achieve. CCX-PQ-001 is the problem statement and fact sheet: the facts, the problem (privacy resting on elliptic curves assumed breakable, with lattice-only replacements questioned), the need, the weighted key constraints (EC alone FC13, lattice alone FC14, …), what is at stake, and the success criteria. CCX-PQ-002 is the annex plan: the recorded decisions, the functional analysis (FP/FS/FC weights), the candidate comparison, the Plan L architecture (hash-based STARK shielded pool, AND-combined KEM, versioned crypto suites, aggregation and pruning, migration path with a sunset), the migration mapping, the §11 roadmap the job list is built from, and the §12 open decisions. Section references (§…) in the other files point to CCX-PQ-002.

## How a job flows

1. **Read the roadmap.** Find the job in the [Job index](roadmap.md#job-index): status, confidence, fork flag and blockers.
2. **Open the job file.** `job-NN.md` (NN = the job's number in the index) holds the task, the open questions (the gap), and the answer passes.
3. **Answer the questions.** External facts get answered and cited (EXTERNAL-FACT); maintainer-choice items stay marked REQUIRES MAINTAINER DECISION until a maintainer, a DEC, a measurement or a named document answers them. Reconcile the qwen4 suggested corrections in the job file when you touch its subject.
4. **Log progress.** When work happens, append a dated entry to [progress.md](progress.md): What changed / Checks / Next. Never rewrite earlier entries. When the job's status changes, update its row in the roadmap.
5. **Anchor the choice.** If the job fixes an algorithm, a format, a height or a default, add or update an entry in [DECISIONS.md](DECISIONS.md) (Proposed until a maintainer accepts; Superseded-and-link when it changes).

## Reading order

1. **Concept first:** [01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md](01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md), then [02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md](02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md).
2. **The plan:** [roadmap.md](roadmap.md).
3. **The jobs:** [job-01.md](job-01.md) … [job-27.md](job-27.md), in roadmap order.
4. **Choices and history:** [DECISIONS.md](DECISIONS.md) and [progress.md](progress.md).
5. **Supporting files:** [confidence.md](confidence.md) (per-job asks and the verification log), [formulaes.md](formulaes.md) (per-job formulas with anchors and sources), [review-final.md](review-final.md) (the final review of CCX-PQ-002, which consolidates [review-qwen.md](review-qwen.md), [review-ink-1.md](review-ink-1.md), [review-ink-2.md](review-ink-2.md) and [review-ink-3.md](review-ink-3.md); its findings F-1 to F-9 are cited throughout the track).

## Confidence, the 88 bar, and how to read answers

- **Confidence is judgement, not measurement.** It is the judgement that a job can be done as specified in CCX-PQ-002 in this codebase. **88 is the bar for starting a job as written.** 24 of the 25 §11 jobs are under 88; only P0-4 is at or above it (92). KX-1 and AU-1 are not scored. Each job under 88 says what would move it to 88 or above; [confidence.md](confidence.md) holds the concrete per-job asks.
- **Answers are split by kind.** In each job file, an **EXTERNAL-FACT** answer is something web research could answer, recorded with its citations; a **REQUIRES MAINTAINER DECISION** item is an internal choice (policy, custody, tag numbering, fork heights) that no web source can answer. The qwen4 pass checks those answers and may disagree with them. Neither pass changes scores or makes decisions; decisions are made in [DECISIONS.md](DECISIONS.md) by the maintainer.

Last updated: 2026-12-12, because the `DECISIONS.md` summary was updated from seven to nine Proposed entries after `DEC-PQ-0008` and `DEC-PQ-0009` were added ([progress.md](progress.md)). Earlier on 2026-12-12: the layout was aligned into four parts (README entry point, roadmap orchestration index, per-job files, single progress log), the "let's work on job N" convention and the status words were added, and the answer description now covers the qwen4 verification pass and its unapplied suggested corrections. The earlier text said the roadmap held a per-job section and ⬜/✅ status; both are superseded by the job index. Earlier: 2026-12-11, because this README was created for guidance on navigating the docs/pq track. No plan, score, status or decision changed.
