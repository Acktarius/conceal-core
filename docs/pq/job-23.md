# Job 23 — P3-2. Bug bounty

**Source:** docs/pq/roadmap.md § P3-2. Confidence: 75. Fork: no.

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
