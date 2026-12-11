# Job 19 — P2-1h. New deposit type

**Source:** docs/pq/roadmap.md § P2-1h. Confidence: 25. Fork: yes.

## Task to accomplish
Introduce a new deposit type: existing deposits run to term; withdrawals land in new notes; the new deposit type is to be decided, with pq-conceal's ML-DSA-65 deposits as reference (§8.1). The proposed approach: finish node slices 3 to 4 first; then a PQ deposit output under v3, signed with ML-DSA-65 from the pinned library; a second family only if FC14 is held for deposits. To reach 88: a DEC on the deposit model (transparent or not, signature family); node slices 3 to 4 done; interaction with interest v4 tested. Status-table note: after node slices 3 to 4.

## Current state (Today)
- Deposits are `MultisignatureOutput` and `MultisignatureInput` with Ed25519-style signatures.
- Node slices 3.5, 3.6 and 4 still change deposit rules at an unscheduled height.

## How to reach 88
- A DEC on the deposit model (transparent or not, signature family).
- Node slices 3 to 4 done.
- Interaction with interest v4 tested.

## Flags & constraints
Flags (roadmap Flags line): Ed25519 (legacy deposits). No constraint (working assumption) line in this job's section.

## Open questions (gap)
1. Transparent or shielded?
2. ML-DSA-65 only, or a second family (FC14)?
3. Which interest version and term bounds apply to PQ deposits?
4. When do node slices 3 to 4 land, and at which height?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity. Roadmap status remains ⬜.

## Answers (Perplexity pass)

Perplexity pass run 2026-12-11. Markings: (a) EXTERNAL-FACT answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity. Where a question is a decision, the external facts Perplexity returned are listed as decision input only, not as the answer.

1. "Transparent or shielded?" — (b) REQUIRES MAINTAINER DECISION (the job's own DEC on the deposit model). Perplexity's external context on the tradeoff: transparent deposits are easy for exchanges, merchants, and public auditors but permanently expose relationships and amounts; shielded deposits conceal more but require compatible wallets/services, and the deposit/withdrawal boundary can still leak clues. Zcash's model: t→t fully public; t→z exposes the transparent source and amount entering the shielded pool while shielding the recipient (entry amount and timing aid inference); commit-and-reveal designs hide the secret at deposit time with a later reveal proving entitlement, and privacy depends on the commitment's construction, the anonymity set, and whether timing or transaction details link the two steps.

2. "ML-DSA-65 only, or a second family (FC14)?" — (b) REQUIRES MAINTAINER DECISION. Perplexity's external facts: ML-DSA-65 is the finalized FIPS 204 standard. ML-DSA and Falcon/FN-DSA are both lattice-based, so a second lattice family adds little assumption diversity; SLH-DSA (FIPS 205, based on SPHINCS+) is hash-based and therefore a more distinct backup, but its signatures and performance can be costly in bandwidth-sensitive systems. NIST guidance supports planning for agility and migration but does not prescribe running two post-quantum signature algorithms at once; hybrid/dual-signature use during migration typically requires all component signatures to verify and adds complexity and interoperability burden. Caveat: the NIST material Perplexity cited described FIPS 206 (FN-DSA) as still under development — treat that statement as possibly stale and verify FIPS 206's current status before relying on it.

3. "Which interest version and term bounds apply to PQ deposits?" — (b) REQUIRES MAINTAINER DECISION (project-specific interest version and term parameters). Perplexity's external patterns for time-locked deposits: bounded, explicit term choices (minimum/maximum lock durations or a menu of maturity dates) with clearly defined accrual and withdrawal rules; epoch-based vaults publishing entry, accrual, and exit windows per term with rate, maturity, and capacity fixed per epoch and interest stopping at maturity; rates either fixed for the life of each deposit or variable and governance-controlled, with a stated day-count convention. When rules change, the robust pattern is to preserve the terms attached to existing deposits and apply new terms only to new deposits or a new term cohort, recording an explicit version/epoch ID per position and using a timelock for governance changes.

4. "When do node slices 3 to 4 land, and at which height?" — (b) REQUIRES MAINTAINER DECISION (project schedule; Perplexity cannot know this repository's plan). Perplexity's external patterns: testnet activation usually comes first to exercise the upgrade, mainnet is announced once release and testing are mature; Bitcoin-style BIP9 signaling uses a start time and timeout with miner signaling tallied in ~2,016-block windows, plus an optional minimum activation height; Monero-style fixed-height forks compile the activation height into node software with separate testnet and mainnet heights; announcements should state the mechanism (height, epoch, time, or signaling) unambiguously.