# Job 25 — P4-2. Fee discount on new notes

**Source:** docs/pq/roadmap.md § P4-2. Confidence: 70. Fork: yes. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
The plan calls for a fee discount on new notes (§8.2 era 2). The roadmap proposes discounting only turnstile transactions that meet the ring floor and a minimum input count, while keeping the DEC-0006 pool caps. To reach 88 the job needs a DEC on discount size, qualifying transactions and the per-block spam bound.

## Current state (Today)
Fee logic lives in `Currency` (`minimumFeeV2`, `getTransactionFee`) and in pool admission.

## How to reach 88
- A DEC on discount size, qualifying transactions and the per-block spam bound.

## Flags & constraints
The roadmap has no Flags line and no constraint (working assumption) line for this job.

## Open questions (gap)
1. What discount?
2. What minimum input count qualifies?
3. What per-block spam bound, and in what unit (bytes or transaction count)?

## Status
Confidence 70, below the 88 bar for starting the job as written. The gap is the open questions above: the discount size, the qualifying minimum input count, and the per-block spam bound and its unit. Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "What discount?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. The discount size is a fee-policy choice for this project; Perplexity returned no external standard for fee discounts on new/privacy notes.

2. "What minimum input count qualifies?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. A policy parameter for qualifying transactions; no external source sets it.

3. "What per-block spam bound, and in what unit (bytes or transaction count)?"
   - Sub-part (unit) — EXTERNAL-FACT answered via Perplexity: major chains bound per-block volume with resource budgets rather than transaction counts, and the number of transactions that fit depends on their size or execution cost. Bitcoin: a block may contain at most 4,000,000 weight units (non-witness bytes count as 4 WU each, witness data as 1 WU per byte). Monero: a dynamic block-weight cap — the reference M is the greater of 300 kB or the median block size over the previous 100 blocks; blocks can grow up to 2M, but weight above M reduces the miner's block reward according to a quadratic penalty. Ethereum: a gas limit capping the total gas consumed by a block's transactions (Perplexity cited a target of 30 million and a maximum of 60 million, adjustable through consensus); gas measures computational effort, not bytes or transaction count. Transaction fees also discourage spam, separately from the block-cap mechanism.
   - Sub-part (the bound's value) — REQUIRES MAINTAINER DECISION — not answerable via Perplexity; no external source sets this project's per-block bound.
   - (Sources: bipexplorer.com/glossary/block-weight; help.blockstream.com SegWit explainer; getmonero.org Zero-to-Monero 1.0.0/2.0.0; monero.stackexchange.com block-reward-penalties-and-dynamic-block-size; getmonero.org "A note on fees"; ethereum.org/developers/docs/blocks/ and /gas/.)

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Verified against the repo and external sources via qwen4 read-only verification plus sequential Perplexity adversarial audit (1 call, 3 topics). All Perplexity-pass content above is preserved verbatim; this subsection is additive. Nothing here changes the job's maintainer-choice items.

#### Internal claims (repo facts) — all AGREE
- Roadmap P4-2 row (roadmap.md:81): `| P4-2 | ⬜ | Fee discount on new notes | 4 | 70 | yes | Turnstile only |` — AGREE.
- Plan basis: plan doc :262 (§8.2 era 2: "Fee discount on new notes; wallet prompts; batches by denomination"; :250 also) — AGREE.
- Proposed scoping: roadmap.md:433 (discounting only turnstile transactions meeting the ring floor and a minimum input count, keeping DEC-0006 pool caps) — AGREE.
- To-reach-88 items verbatim match roadmap.md:434; open questions verbatim match roadmap.md:436-438; confidence.md:45,334,338 — AGREE.
- Fee logic location: `Currency::minimumFeeV2` (Currency.h:80; Currency.cpp:1388; minimumFeeV2 at Currency.cpp:490,552 via `getTransactionFee`); pool admission (TransactionPool.cpp:162 `m_currency.getTransactionFee(tx, height)`; :244 pool count/bytes cap check) — AGREE.
- Base fee constant: `MINIMUM_FEE_V2 = 1000` atomic units / 0.001 CCX (src/CryptoNoteConfig.h:46) — AGREE; base-fee-only (no discount) at this stage.
- DEC-0006 pool caps: 10000 tx / 44,784,000 bytes (docs/DECISIONS.md:531-553; CRYPTONOTE_MEMPOOL_TX_COUNT_LIMIT=10000 at CryptoNoteConfig.h:101; 360*124400=44,784,000 at CryptoNoteConfig.h:102) — AGREE.
- Ring-floor dependency: DEC-PQ-0006 (docs/pq/DECISIONS.md:237-276; rationale line 256: "The fee discount (P4-2) cannot reward a ring of 1.") — AGREE.
- No implementation exists (grep `turnstile|discount` in src/: zero matches) — AGREE; planning-stage gap, consistent with formulaes.md:419 `d`/qualifying set/spam bound `[TODO]`.
- Formula shape (fee(tx) = base_fee(tx)·(1−d)) for qualifying turnstile txs — AGREE (formulaes.md:416-419).
- No Flags/Constraint line for P4-2 (roadmap.md:429-438) — AGREE.
- Confidence 70 vs 88 bar (roadmap.md:21; confidence.md:45,334) — AGREE.

#### Q1 — Discount size — AGREE (maintainer decision), with a precision flag
Maintainer decision. Discount size `d` is a fee-policy choice; no external source sets it. qwen4 found an external precedent the original Perplexity pass's framing overlooks: **ELIP 200 / Elements 23.2.3** (Blockstream, merged 2026, on Liquid testnet) — discounts fees for Elements Confidential Transactions by ~90% via CT weight/virtual-size discount. This does not set conceal-core's discount (its motivation is CT size offset, not migration incentive), so the maintainer-decision classification stands — but the supporting statement "no external standard for fee discounts on new/privacy notes" is imprecise. **The adversarial audit could NOT independently confirm ELIP 200's merge status or the ~90% figure** — treat it as repo-cited qwen4-observed context, not audit-confirmed.

#### Q2 — Minimum input count — AGREE (maintainer decision)
Maintainer decision. Genuinely project-specific; no external source sets a minimum input count for a fee discount. (ZIP 317's grace_actions/marginal-fee is a different concept.) Keeps open.

#### Q3 — Per-block spam bound and unit — AGREE (unit EXTERNAL-FACT confirmed; value REQUIRES MAINTAINER DECISION)
- Unit (EXTERNAL-FACT): major chains bound per-block volume with resource budgets rather than transaction counts — confirmed by adversarial audit for Bitcoin (BIP 141: 4,000,000 WU/block; non-witness bytes 4 WU each; witness bytes 1 WU each — **AGREE**). **Monero 2017 formulation confirmed** (MN = max(300 kB, median of previous 100 blocks); max block weight 2MN; quadratic block-reward penalty above MN). **Caveat (more precise than qwen4's framing):** the *current* Monero mechanism is NOT a simplification of the 2017 rule — it adds a long-term effective-median-weight mechanism (100,000-block smoothing) alongside the ordinary 100-block median penalty. Directionally correct, but "simplification" understates the current mechanism. **Ethereum gas figures** (~30M target / ~60M max) NOT independently confirmed by the adversarial audit (the audit returned no verification for these) — the conceptual claim (gas = execution effort, not bytes/count) stands, but treat the numeric figures as repo-cited, not audit-confirmed.
- Value (REQUIRES MAINTAINER DECISION): no external source sets this project's per-block bound. Note the internal precedent ambiguity: DEC-0006 uses a **transaction count** (10000) as the spam bound (progress.md:334 "10000 stays the spam bound"), while external chains use resource budgets. So both precedent types exist internally and externally — the unit choice remains a maintainer call.

#### Perplexity adversarial audit findings (1 call, 3 topics)
- Bitcoin BIP 141 (4M WU/block; 4 WU non-witness; 1 WU witness): confirmed.
- Monero 2017 formulation (MN = max(300 kB, median of last 100 blocks); 2MN max; quadratic penalty above MN): confirmed for the 2017 note specifically.
- Monero current mechanism: the 2017 rule is accurate as a formulation; the *current* mechanism adds a separate long-term effective-median-weight mechanism (100,000-block smoothing) alongside the ordinary recent-median penalty — NOT a simplification of the 2017 rule.
- Ethereum gas-limit figures (30M target / 60M max) and ELIP 200 (merge status / ~90% CT fee discount): **not confirmed** by the audit. Treat as repo-cited context, not audit-confirmed facts.
- Gas-as-execution-effort conceptual distinction: sound.

#### Suggested corrections (for the maintainer to apply — not applied)
1. Q1: do not state "no external standard for fee discounts on new/privacy notes" — ELIP 200 (Elements 23.2.3) is a real precedent (CT fee discount ~90%, CT-size motivation, not migration incentive). Cite it as a precedent, not as a standard for conceal-core.
2. Q3 unit sub-part: prefer "resource budgets rather than counts" over any count-based framing; note that the project's own DEC-0006 precedent is count-based (10000) — surface this ambiguity.
3. Monero: correct "simplification" phrasing — the current long-term effective-median-weight mechanism is an *additional* 100,000-block smoothing, not a simplification of the 2017 rule.
4. Flag ELIP 200 and the Ethereum gas figures as repo-cited qwen4-observed context, not audit-confirmed external facts.

#### Items not verified
ELIP 200 merge status and ~90% CT-discount figure (qwen4-observed; not audit-confirmed); Ethereum ~30M/~60M gas-limit figures (not audit-confirmed; conceptual gas-effort distinction stands); exact current Monero effective-median parameters (flagged as 2017-formulation simplification, not contradiction); original Perplexity-pass output (cannot be re-run from this pass); discount size `d`, qualifying minimum input count, per-block spam bound value (all maintainer-chosen).
