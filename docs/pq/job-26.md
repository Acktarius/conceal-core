# Job 26 — P4-3. Wallet migration tooling

**Source:** docs/pq/roadmap.md § P4-3. Confidence: 50. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Verified against the repo and external sources via qwen4 read-only verification plus sequential Perplexity adversarial audit (1 call, 4 topics). All Perplexity-pass content above is preserved verbatim; this subsection is additive. Nothing here changes the job's maintainer-choice items.

#### Internal claims (repo facts) — all AGREE
- Roadmap P4-3 row (roadmap.md:82): `| P4-3 | ⬜ | Wallet migration tooling | 4 | 50 | no | Once in WalletGreen, exposed by walletd |`; confidence.md:46, :343; 88 bar at roadmap.md:21 — AGREE.
- Plan section text matches §8.3 (plan doc 02_CCX-PQ-002...md:267 balances shown separately, :269 scheduled batches with random delay, :270 fresh-seed suggestion; §10.2 mitigation list at :309; formulaes.md:425–427 TODOs; roadmap.md:444 proposal) — AGREE.
- Current state: two wallet engines in tree (src/Wallet/WalletGreen.cpp; src/WalletLegacy/; src/PaymentGate/; walletd target ConcealWalletd → conceal-walletd at src/CMakeLists.txt:97); desktop/mobile/hardware wallets outside this repository (roadmap.md:443; confidence.md:347,353; docs/roadmap.md:110; no hardware-wallet code in tree) — AGREE.
- To-reach-88 list verbatim matches roadmap.md:445; open questions verbatim match roadmap.md:446–450 — AGREE.
- No Flags/Constraint line for P4-3 (roadmap.md:440–450; contrast :190, :292, :386) — AGREE.
- No P4-3-specific DEC in DECISIONS.md (incidental WalletGreen mention at :305, not a P4-3 entry) — AGREE.
- FS22 defined as functional requirement "Clear migration status and progress in the wallet", weight 7 (plan :72); FC3 = constraint "Hardware wallets and mobile", weight 7 (plan :117; review-qwen.md:82) — AGREE. Note: the hardware-wallet plan itself (vendors, needs, deadlines) does not exist anywhere in the repo; only the TODO at formulaes.md:427.
- Confidence 50 well below the 88 bar — AGREE.

#### Q1 — Which wallets must ship migration? — AGREE
Maintainer decision (scope). Wallets live outside the repo (roadmap.md:443; confidence.md:347). An external inventory of existing Conceal wallets could inform the scope choice, but the "must ship" question is a scope decision, not a fact. Stays REQUIRES MAINTAINER DECISION.

#### Q2 — Hardware-wallet plan (FC3)? — AGREE (precision note)
Maintainer decision. FC3 is a plan constraint function ID (plan :117), not a plan/flag with vendor/deadline detail — no such plan exists anywhere in the repo. Stays REQUIRES MAINTAINER DECISION.

#### Q3 — Batching parameters — AGREE, with one DISAGREE
- Split classification AGREE: no documented industry standard exists (external fact, VERIFIED); chosen parameters remain a maintainer decision.
- Fireblocks (developers.fireblocks.com/docs/sweep-funds) — VERIFIED: sweep immediately or batch over time; time/balance/fee-based triggers (wait for lower congestion or gas below a threshold); no standard batch size or jitter interval; chain-specific size limits (250 UTXOs Bitcoin, 16 KB Cardano).
- Canton performance-optimization — VERIFIED verbatim: "Optimal batch sizes depend on the workflow and the topology and need to be determined experimentally."
- arXiv 2607.06141 — VERIFIED (PoPETs 2026, "The Masks We (Think We) Wear"): linkability from address batching or short-interval requests; randomized delays or lightweight mixing as timing obfuscation. **Domain caveat**: context is browser-extension wallet RPC traffic, not on-chain sweep batching — topically relevant but not prescriptive.
- arXiv 2505.21008 — **UNVERIFIED** by the adversarial audit (not substantiated by audit-source results). The threat-side claim (timing analysis de-anonymizes even fully private on-chain transactions) is a plausible but unverified citation; treat as repo-cited-but-unverified rather than confirmed.
- Design guidance "separate congestion control from timing obfuscation" — AGREE as synthesis (bounded timing variation, identical-schedule avoidance, heuristic) and partially sourced (Fireblocks chain caps, fee/congestion triggers).
- DISAGREE: the design guidance "use a maximum wait time so low-volume batches do not stall" is **not supported by either cited page** (Fireblocks lists time/balance/fee triggers; the cited Canton page says nothing about maximum wait). It likely comes from Perplexity's wider search but is uncited — drop it or add a source when the job file is next edited.

#### Q4 — FS22 UX specification — AGREE
Maintainer decision / authoring task. FS22 one-line definition exists internally (plan :72); no UX spec exists in the repo (grep confirms only plan:72, roadmap.md:445,450, confidence.md:350, formulaes.md:427). Stays REQUIRES MAINTAINER DECISION.

#### Perplexity adversarial audit findings (1 call, 4 topics)
- Fireblocks: sweep-immediately-or-batch-over-time with time/balance/fee triggers confirmed; no standard size/jitter confirmed; chain caps (250 UTXO BTC / 16 KB Cardano) confirmed.
- Canton: exact quoted sentence confirmed.
- arXiv 2607.06141: supported (randomized delays/lightweight mixing for timing-correlation linkability).
- arXiv 2505.21008: **not substantiated** — flag as unverified.
- Maximum wait time: not documented on the Fireblocks page; no general-pattern documentation found — drop or cite.

#### Suggested corrections (for the maintainer to apply — not applied)
1. Drop the "maximum wait time so low-volume batches do not stall" sub-claim, or add a citable source (job-26.md:34-35).
2. Note the domain caveat on the 2607.06141 citation (browser-extension wallet RPC, not transaction-sweep timing) and treat arXiv 2505.21008 as unverified (job-26.md:34-35).
3. Q1: keep the scope-choice framing; if an external inventory of existing wallets is added, it is input, not an answer to "which must ship".

#### Items not verified
The expected timing-obfuscation distributions/parameter ranges (undocumented industry practice); the maximum-wait-time sub-claim (uncited); arXiv 2505.21008 specifics (unsubstantiated); hardware-wallet plan details (does not exist); wallet inventory (does not exist); FS22 UX spec (does not exist). All maintainer-chosen or unknowable externally.
