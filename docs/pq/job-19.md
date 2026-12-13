# Job 19 — P2-1h. New deposit type

**Source:** docs/pq/roadmap.md § P2-1h. Confidence: 25. Fork: yes. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Verified against the repo and external sources via qwen4 read-only verification plus sequential Perplexity adversarial audits (3 calls). All Perplexity-pass content above is preserved verbatim; this subsection is additive. Nothing here changes the job's maintainer-choice items.

#### Internal claims (repo facts) — all AGREE
- Roadmap P2-1h row (roadmap.md:75) and section header (roadmap.md:355): confidence 25, fork yes, note "After node slices 3 to 4" — matches doc.
- Task/current-state/roadmap refs (roadmap.md:357–359, :361; docs/roadmap.md:33–35, :7, :12): slices 3.5/3.6/4 change deposit rules at an unscheduled height; ML-DSA-65 deposits as reference — all match.
- Deposits as `MultisignatureInput`/`MultisignatureOutput` (include/CryptoNote.h:26,37,43,45), Ed25519-style Schnorr-style signature verification at src/CryptoNoteCore/Blockchain.cpp:3223 (crypto.cpp:313) — AGREE; "Ed25519-style" is an accurate hedge (CryptoNote variant, not RFC 8032).
- Deposit term enforcement exists today: Blockchain.cpp:3200–3203 (`output.term != 0 && … > getCurrentBlockchainHeight()` rejects deposits whose term exceeds current height).
- No "Constraint (working assumption)" line in the P2-1h section (roadmap.md:355–366); confidence.md:270 repeats the ML-DSA-65 reference — AGREE.
- FC14 concept exists (DECISIONS.md:67; roadmap.md:139/143) — AGREE.
- Internal height fact: PQ roadmap.md:5 (P2-1h does not share the unscheduled node-slice height) — AGREE.

#### Q1 — Transparent or shielded? — AGREE
Maintainer decision (DEC on deposit model). Zcash external facts verified AGREE: t→t fully public (addresses/amount/fee); t→z exposes transparent source address, amount entering the shielded pool, fee (recipient shielded); commit-and-reveal pattern (deposit-time hiding, later reveal proving entitlement) is descriptive — unverifiable generic pattern, not a citable fact.

#### Q2 — ML-DSA-65 only, or a second family (FC14)? — AGREE, with one DISAGREE
Maintainer decision. External facts AGREE (ML-DSA finalized Aug 13 2024 as FIPS 204; FN-DSA/Falcon also lattice-based → little diversity; SLH-DSA FIPS 205 hash-based hedge with bandwidth cost). DISAGREE with the job's "possibly stale" caveat: as of Dec 2026 FIPS 206 (FN-DSA) is still **not finalized** — no public draft, no announced drafting/finalization date; IR 8547 (Oct 2026) still describes it as under development; the team's 28 Sep 2026 revised plan (fixed-point arithmetic) means the spec may still change. The "under development" claim is current, not stale — do not mark it stale. NIST agility/migration guidance does not prescribe dual PQ signatures — only weakly supported as an absence claim (no direct citation); soften wording rather than delete.

#### Q3 — Interest version and term bounds for PQ deposits — AGREE
Maintainer decision. Internal context AGREE (interest v4 is node slice 4, shared unscheduled height; term-enforcement code at Blockchain.cpp:3200–3203). External time-lock patterns (bounded terms, epoch vaults, fixed vs variable rates with day-count, preserve terms on rule change with version ID) are unverifiable generic best-practice prose — listed as decision input, not answer.

#### Q4 — Node slices 3–4 timing and height — AGREE, with one DISAGREE
Maintainer decision (schedule). External facts: testnet-first sequencing AGREE; Monero fixed-height forks — partially AGREE but the phrasing "compile the activation height into node software" is imprecise: Monero activates at pre-announced scheduled flag-day heights enforced by coordinated client upgrades, and also carries an unused minor-version voting mechanism. DISAGREE on BIP9 "optional minimum activation height": the original BIP 9 defines exactly name/bit/starttime/timeout (no min-activation-height parameter; 2,016-block retarget windows; 95% threshold, ~1,916 of 2,016; timeout is median-time-past cutoff). `min_activation_height` exists in Bitcoin Core as a later implementation parameter, not part of the BIP 9 spec.

#### Perplexity adversarial audit findings (3 sequential calls)
- BIP 9 (call 1): original spec = name/bit/starttime/timeout only; states evaluated in 2016-block retarget periods; LOCKED_IN then ACTIVE next period; timeout failure semantics — all confirmed. `min_activation_height` confirmed as later Bitcoin Core parameter.
- FIPS 206 (call 2): confirmed not finalized as of Dec 2026; FIPS 204/205 finalized Aug 13 2024 — AGREE.
- Zcash (call 3): t→t/t→z facts confirmed AGREE.

#### Suggested corrections (for the maintainer to apply — not applied)
1. Q2 caveat (job-19.md:35): replace "treat as possibly stale" with "as of Dec 2026 FIPS 206 is not finalized — no public draft, IR 8547 still lists it as under development; the 28 Sep 2026 revised plan (fixed-point arithmetic) may change the spec".
2. Q2 weakly-supported claim (job-19.md:35): soften "NIST does not prescribe dual algorithms" to an absence-of-requirement observation.
3. Q4 BIP9 (job-19.md:39): remove/reword "plus an optional minimum activation height" — no such parameter in the original BIP 9.
4. Q4 Monero (job-19.md:39): reword to "pre-announced scheduled flag-day heights enforced by coordinated client upgrades; an unused minor-version voting mechanism exists".

#### Items not verified
Commit-and-reveal deposit pattern details (job-19.md:33) and Q3 external time-lock patterns (job-19.md:37) — generic descriptive prose, unverifiable, listed as decision input.
