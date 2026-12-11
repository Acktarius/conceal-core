# Job 25 — P4-2. Fee discount on new notes

**Source:** docs/pq/roadmap.md § P4-2. Confidence: 70. Fork: yes.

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
