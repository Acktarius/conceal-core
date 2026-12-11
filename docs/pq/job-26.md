# Job 26 — P4-3. Wallet migration tooling

**Source:** docs/pq/roadmap.md § P4-3. Confidence: 50. Fork: no.

## Task to accomplish
The plan calls for scheduled batches with random delay, separate balances, and a sweep to a fresh seed (§8.3). The roadmap proposes implementing migration once in `WalletGreen` and exposing it through `walletd` RPC so external wallets reuse it. To reach 88 the job needs a list of wallets that must ship, a hardware-wallet plan (FC3), a batching policy, and a UX specification for FS22.

## Current state (Today)
Two wallet engines plus `walletd` are in tree. Desktop, mobile and hardware wallets are outside this repository.

## How to reach 88
- List of wallets that must ship.
- Hardware-wallet plan (FC3).
- Batching policy.
- UX specification for FS22.

## Flags & constraints
The roadmap has no Flags line and no constraint (working assumption) line for this job.

## Open questions (gap)
1. Which wallets must ship migration?
2. What is the hardware-wallet plan (FC3)?
3. What are the batching parameters: batch size and delay distribution?
4. What does the FS22 UX specification say?

## Status
Confidence 50, below the 88 bar for starting the job as written. The gap is the open questions above: which wallets must ship migration, the hardware-wallet plan, the batching parameters, and the FS22 UX specification. Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "Which wallets must ship migration?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. The set of wallets in scope is a project-scope decision (desktop, mobile and hardware wallets live outside this repository); no external source determines it.

2. "What is the hardware-wallet plan (FC3)?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. FC3 is an internal plan/flag for this project; no external source knows it.

3. "What are the batching parameters: batch size and delay distribution?"
   - The specific parameters are REQUIRES MAINTAINER DECISION. Perplexity's explicit finding is that no documented industry standard exists for them.
   - Finding from Perplexity: there is no widely adopted blockchain standard prescribing a transaction batch size or randomized delay distribution for sweeps, consolidations, or airdrop migrations; documented guidance is system-specific. Fireblocks describes sweeping immediately or batching over time, including waiting for lower congestion or gas prices, but sets no standard batch size or jitter interval; Canton's performance guidance says optimal batches depend on the workflow and topology and should be determined experimentally. For timing privacy, randomized delays are discussed as a possible mitigation against time-correlation, but the available sources do not establish commonly used distributions or parameter ranges — a fixed "add jitter" recipe would be an implementation choice, not a documented industry standard.
   - Design guidance Perplexity returned: separate congestion control (cap batches according to the chain's transaction-size and execution limits, submit adaptively based on fees and congestion, and use a maximum wait time so low-volume batches do not stall) from timing obfuscation (vary submission times in a bounded way and avoid identical schedules across batches; treat this as a heuristic — delays cannot reliably hide timing when transactions remain publicly observable, and longer waits trade off against confirmation time and operational risk). (Sources: developers.fireblocks.com/docs/sweep-funds; docs.canton.network performance-optimization; arxiv.org/html/2607.06141 and arxiv.org/pdf/2505.21008 on timing correlation.)

4. "What does the FS22 UX specification say?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. FS22 is an internal UX specification that does not yet exist publicly; no external source knows it.
