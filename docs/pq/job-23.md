# Job 23 — P3-2. Bug bounty

**Source:** docs/pq/roadmap.md § P3-2. Confidence: 75. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
The plan calls for a bug bounty (§11). The roadmap proposes starting on testnet with value caps (§10.1), with the scope and severity table recorded in `SECURITY.md`. To reach 88 the job needs funding, safe-harbour text, and a payout currency and terms.

## Current state (Today)
`SECURITY.md` exists.

## How to reach 88
- Funding.
- Safe-harbour text.
- Payout currency and terms.

## Flags & constraints
The roadmap has no Flags line and no constraint (working assumption) line for this job.

## Open questions (gap)
1. What is the funding?
2. What is the safe-harbour text?
3. What are the payout currency, value caps and testnet-first scope?

## Status
Confidence 75, below the 88 bar for starting the job as written. The gap is the open questions above: funding, safe-harbour text, and payout currency, value caps and testnet-first scope. Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "What is the funding?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. The funding amount is a project-funding/policy decision; no external source can set it.

2. "What is the safe-harbour text?"
   - EXTERNAL-FACT answered via Perplexity. Perplexity returned the standard structure and clauses of bug-bounty safe-harbour language, plus a concise template. A typical safe harbour is a limited, conditional promise: the organization authorizes in-scope, good-faith research conducted under the program rules and will not pursue or support legal action over it; it does not grant blanket permission for out-of-scope testing and cannot bind third parties.
   - Common clauses per Perplexity: (i) authorization and non-enforcement — compliant research is treated as authorized under applicable anti-hacking laws, with a commitment not to bring or support legal claims for good-faith in-scope activity; (ii) anti-circumvention/DMCA — the organization says it will not pursue anti-circumvention claims for policy-permitted testing; some policies reference the DMCA Section 1201 research exemption, but Perplexity notes that exemption is limited by its terms, is not a universal blanket exemption, and a program's promise can bind only the organization making it; (iii) limited waiver of conflicting Terms of Use, only to the extent they would prevent authorized research; (iv) conditions and boundaries — stay within listed assets and testing limits, avoid harm or disruption, protect data, stop if sensitive information is encountered, report promptly and privately, follow disclosure instructions (CISA guidance calls for clear testing boundaries and a commitment not to pursue legal action for good-faith research that follows the policy); (v) no third-party guarantee — safe harbour covers claims controlled by the program operator only, not unrelated vendors, customers, hosting providers, users, or government authorities; (vi) a distinct, narrower framework for active-exploit intervention — Immunefi's Security Alliance Safe Harbor, with strict procedures such as returning recovered funds to a designated vault within a specified period.
   - On CFAA: Perplexity reports policies often use general language such as "authorized under applicable anti-hacking laws" rather than guaranteeing immunity under the U.S. Computer Fraud and Abuse Act; CISA BOD 20-01 supports treating compliant good-faith research as authorized and declining legal action, but that commitment is the organization's position, not a court ruling or a blanket CFAA defense.
   - Perplexity also returned a concise template: "When you conduct security research in good faith, within the systems and testing limits expressly authorized by this policy, we consider that activity authorized. We will not initiate or support legal action against you for activity that complies with this policy. To the extent within our control, we waive restrictions in our terms that would prohibit such research and will not assert applicable anti-circumvention claims against compliant research. This safe harbor does not apply to out-of-scope activity, malicious conduct, or claims brought by third parties." Perplexity notes this is a drafting pattern, not a substitute for jurisdiction-specific legal review, and that HackerOne or every major vendor does not necessarily use identical language. (Sources: immunefi.com/bug-bounty/immunefi/safe-harbor/; immunefi.com/safe-harbor/; cisa.gov BOD 20-01 and vulnerability-disclosure-policy template; fil.org/security/coordinated-disclosure-policy; hackerone.com/policies.)

3. "What are the payout currency, value caps and testnet-first scope?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. The specific payout currency, value caps, and testnet-first scope are program-policy choices for this project; no external source sets them. Perplexity returned industry-practice context (no single standard exists): payout currency — stablecoins are common but not universal (Zest Protocol pays in USDC; Sky pays in DAI or USDS; Spark pays in DAI; GMX permits ETH or USDC; Ethereum's protocol bounty pays in ETH; Beefy lists stablecoin, BTC, or ETH at the team's discretion). Value caps — vary substantially and are often tied to severity or a percentage of funds at risk: Twyne caps its maximum at $50,000, Zest at $100,000, GMX and Spark at $5 million, and Sky at $10 million; these are program-specific ceilings, not typical payouts. Testnet-first — not a universal rule: Aleo announced a $500,000 reward pool while its network was in testnet, and Neo X ran a testnet bounty that ended at mainnet launch, while other programs target live mainnet (Metric's bounty launched alongside mainnet deployment; Hyperliquid's scope emphasizes mainnet issues while directing researchers to test on testnet or local forks). Useful distinction Perplexity drew: where a vulnerability is eligible is not always the same as where researchers may test. (Sources: immunefi.com program pages for zest-protocol-v2, sky, sparklend, twyne, gmx, metric; ethereum.org/bug-bounty/; aleo.org bug-bounty announcement; neo.org blog; hyperliquid.gitbook.io bug-bounty-program; bugbounty.fyi.)

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Verified against the repo and external sources via qwen4 read-only verification plus sequential Perplexity adversarial audit (1 call, 2 topics). All Perplexity-pass content above is preserved verbatim; this subsection is additive. Nothing here changes the job's maintainer-choice items.

#### Internal claims (repo facts) — all AGREE
- Roadmap P3-2 row (roadmap.md:79): `| P3-2 | ⬜ | Bug bounty | 3 | 75 | no | Testnet first, value caps |`; section header roadmap.md:405 — AGREE.
- Plan basis: plan doc :328 (§11: `| 3 | External audit(s), bug bounty | Audit passed |`); roadmap.md:409 (testnet-first with value caps, §10.1; plan doc :303 "staged launch with value caps" — flag the gloss difference: "testnet first" is the roadmap's gloss, the plan's exact wording is "staged launch with value caps") — AGREE.
- SECURITY.md exists (SECURITY.md:1-23; supported-versions table + report-to ccx@conceal.network only; no funding/safe-harbour/payout/severity content — confirms the gap) — AGREE.
- To-reach-88 items verbatim match roadmap.md:410; open questions verbatim match roadmap.md:411-414 — AGREE.
- No Flags/Constraint line for P3-2 (roadmap.md:405-414) — AGREE.
- Confidence 75 vs 88 bar (roadmap.md:21; confidence.md:43) — AGREE.
- No bounty decision in DECISIONS.md or SECURITY refs in docs/roadmap.md (grep: zero matches) — AGREE.

#### Q1 — Funding — AGREE
Maintainer decision. Funding amount is a project-funding/policy choice; no external source can set it; gap confirmed at confidence.md:314. Stays REQUIRES MAINTAINER DECISION.

#### Q2 — Safe-harbour text — AGREE, with one DISAGREE (citation) and one classification caveat
- Structure/clauses (EXTERNAL-FACT): safe harbor = limited, conditional authorization promise; cannot bind third parties (CISA VDP template authorization language; BOD 20-01) — AGREE (confirmed by adversarial audit).
- Clause (i) anti-hacking-laws phrasing — AGREE (BOD 20-01 text: "authorized... under relevant 'anti-hacking' laws"; organization's position, not a court ruling).
- Clause (ii) DMCA §1201 — AGREE as a limiting exemption (statutory text: access solely for good-faith testing with owner/operator authorization; neither word is blanket). The job's "not a universal blanket exemption" phrasing is accurate.
- Clause (iii) third-party carve-out — AGREE (CISA template concedes third-party legal action is outside the organization's control).
- Clause (iv) CISA guidance (clear boundaries + non-enforcement) — AGREE (BOD 20-01: types of testing allowed/not authorized; commitment to not recommend or pursue legal action).
- Clause (v) Immunefi Security Alliance Safe Harbor — AGREE on the core terms (return saved funds within six hours; default reward = 10% of funds saved, capped at 60% of max critical). DISAGREE/UNVERIFIED on the "SEAL framework" label and the "designated vault" mechanics: the adversarial audit confirmed the six-hour return and cap but could not verify the SEAL characterization or the specific Vault designation — treat those details as repo-cited-but-unverified.
- Concise template — AGREE as drafting pattern, not legal review; weakly supported as an absence claim (no legal-advice source).
- **DISAGREE (citation):** `hackerone.com/policies` (job-23.md:36) returns HTTP 404 (per qwen4). The citation should be corrected (HackerOne policy content lives elsewhere, e.g. hackerone.com/security and individual program pages). The substantive hedge it supports is unobjectionable.
- Classification caveat: the *adopted text* in SECURITY.md is a maintainer decision; the external facts (structure, clauses, template) inform it. The Status line (:25) — "all other external-fact questions are answered by Perplexity" — slightly overstates the boundary; treat Q2 as "external facts inform a maintainer decision", not as an answer.

#### Q3 — Payout currency, value caps, testnet-first scope — AGREE (maintainer decision), with a precision caveat
Maintainer decision. Industry-practice context — note: the adversarial audit **did not substantiate** any of the program-specific numbers or dates (Zest V2 USDC max $100,000; Sky DAI/USDS max $10M; GMX ETH/USDC max $5M; Spark DAI max $5M; Twyne max $50,000; Beefy stablecoin/BTC/ETH discretion; Ethereum protocol ETH bounty; Aleo $500,000 testnet pool 2023-05-30; Neo X testnet bounty ending at mainnet launch; Metric bounty 2026-11-10; Hyperliquid mainnet-eligible with testnet/local-fork guidance). The qwen4 report verified these against the cited Immunefi program pages and project announcements; the adversarial audit could not independently confirm them, so report them as **repo-cited context, not independently confirmed facts** — do not present them as audit-confirmed external facts. The no-single-standard framing (stablecoins common but not universal; caps vary widely and are tied to severity/funds at risk; testnet-first is non-universal; eligibility ≠ testing location) is AGREE.

#### Perplexity adversarial audit findings (1 call, 2 topics)
- Safe-harbour core facts (BOD 20-01, VDP template, DMCA §1201, third-party carve-out): confirmed.
- Immunefi recovery terms: six-hour return and 10%-of-funds-saved cap confirmed; SEAL framework and specific Vault mechanics unverified.
- Program-specific payouts/caps/dates/testnet-first examples: not substantiated by audit — treat as unverified context.
- HackerOne 404: not independently confirmable by the audit; qwen4 reported it and it stands as qwen4's observation.

#### Suggested corrections (for the maintainer to apply — not applied)
1. Correct the `hackerone.com/policies` citation (job-23.md:36) — 404 — or remove it.
2. Q2: reframe the Status line as "external facts inform a maintainer decision" rather than "answered by Perplexity" (the adopted text remains maintainer-chosen).
3. Q2: verify the SEAL-framework label and Vault mechanics against Immunefi's current terms before citing them.
4. Q3: mark all program-specific payout/cap/date claims as repo-cited context, not audit-confirmed facts; do not treat them as verified external facts.

#### Items not verified
Program-specific payout currency/value caps/testnet-first examples (repo-cited by qwen4, not audit-confirmed); Immunefi SEAL framework and designated-vault mechanics; hackerone.com/policies 404 (qwen4's observation, not audit-confirmed); funding amount (maintainer-chosen); safe-harbour text adoption (maintainer-chosen); payout currency/caps/testnet-first scope (maintainer-chosen).
