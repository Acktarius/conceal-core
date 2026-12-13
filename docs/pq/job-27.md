# Job 27 — P5-1. Sunset of unmigrated legacy outputs

**Source:** docs/pq/roadmap.md § P5-1. Confidence: 30. Fork: yes. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
The plan sunsets legacy outputs in 2031 unless pulled forward; afterwards legacy outputs are spendable only with a STARK seed proof (§8.2 era 3, §11). The roadmap proposes writing the F-1 contingency and the F-5 procedure before Phase 1 ends, and pinning a height, not a year ([DEC-PQ-0004](DECISIONS.md#dec-pq-0004-sunset-height-and-pull-forward-procedure)). To reach 88 the job needs DEC-PQ-0004 accepted (height, who pulls forward, which milestone, notice), the F-1 contingency, P1-3 results, and a stranded-funds policy (FS23).

## Current state (Today)
Rejecting `KeyInput` after a height is simple code. The height is not pinned (F-5). The seed-proof route depends on P1-3. F-1: a discrete-log attacker can spend unmigrated outputs before the sunset; pulling the date forward does not recover them.

## How to reach 88
- DEC-PQ-0004 accepted (height, who pulls forward, which milestone, notice).
- The F-1 contingency.
- P1-3 results.
- A stranded-funds policy (FS23).

## Flags & constraints
The roadmap has no Flags line and no constraint (working assumption) line for this job.

## Open questions (gap)
1. What is the sunset height, and how is it derived from the PQ fork height?
2. Who may pull it forward, on which milestone, with what notice in blocks?
3. What does the F-1 contingency say, and what share of supply is expected to be unmigrated?
4. What is the stranded-funds rule (FS23)?

## Status
Confidence 30, well below the 88 bar for starting the job as written. The gap is the open questions above: the sunset height and its derivation from the PQ fork height, who may pull it forward and with what notice, the F-1 contingency and the expected unmigrated share, and the stranded-funds rule. Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "What is the sunset height, and how is it derived from the PQ fork height?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. DEC-PQ-0004 leaves the height open; deriving it from this project's PQ fork height is an internal decision. No external source can set it.

2. "Who may pull it forward, on which milestone, with what notice in blocks?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. A governance/policy choice about pull-forward authority, milestone, and notice; no external source determines it.

3. "What does the F-1 contingency say, and what share of supply is expected to be unmigrated?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. The F-1 contingency is internal risk planning for this project, and the unmigrated-share estimate cannot be known externally before migration begins; no external source answers either part.

4. "What is the stranded-funds rule (FS23)?"
   - The rule itself is REQUIRES MAINTAINER DECISION (policy); no external source sets it. Perplexity returned the external pattern landscape, which is EXTERNAL-FACT content.
   - Landscape from Perplexity: protocols have handled stranded, unspendable, or unmigrated funds in distinct ways, differing in whether missed funds are destroyed, remain stranded, or can still be recovered. (i) Provably unspendable outputs — Bitcoin's OP_RETURN output script fails unconditionally when spent, so value sent to it cannot be recovered, and nodes can omit these outputs from the spendable UTXO set; this is a deliberate burn mechanism, not automatic handling of funds left behind by an upgrade. (ii) Migration with a claim window — a documented pattern (Solana migration guidance for Cosmos app-chains): halt the old chain at a scheduled block, snapshot balances, and let holders claim tokens on the new chain by proving their snapshot entry with a Merkle proof; the guidance gives an example of a claim deadline and identifies possible outcomes for unclaimed balances: burn them, move them to a treasury, or keep them in escrow for later claims. (iii) Proof-based recovery — the claimant can be required to prove control of the original-chain account (for example, a signature linking that account to a new-chain recipient) alongside the Merkle proof of the balance, which prevents claiming another holder's allocation but adds wallet and signing requirements. Key distinction Perplexity drew: a burn makes recovery impossible by construction; a deadline makes recovery depend on acting in time; a proof-based claim makes recovery conditional on demonstrating entitlement. Perplexity's caveat: these examples support the patterns but do not establish specific historical cases of forced migration or old-address-format sunsets. (Sources: learnmeabitcoin.com/technical/script/return/; bitcoin.org/bip/110; solana.com/developers/docs/migrate-to-solana/cosmos/app-chain/halt-and-claim.)

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Verified against the repo and external sources via qwen4 read-only verification plus sequential Perplexity adversarial audit (1 call, batched two topics). All Perplexity-pass content above is preserved verbatim; this subsection is additive. Nothing here changes the job's maintainer-choice items.

#### Internal claims (repo facts) — all AGREE
- Roadmap P5-1 row (roadmap.md:83): confidence 30, fork yes — AGREE; section header roadmap.md:452 — AGREE.
- Plan sunsets legacy outputs in 2031 unless pulled forward; legacy outputs spendable only with a STARK seed proof (02_CCX-PQ-002:34, :263; §11 phase 5 at :330) — AGREE.
- DEC-PQ-0004 pins a height, not a year (DECISIONS.md:161) — AGREE. To-reach-88 items verbatim match roadmap.md:457; open questions verbatim match roadmap.md:459–462 — AGREE.
- Rejecting `KeyInput` after a height is trivial code: height-gated `KeyInput` handling exists at Blockchain.cpp:2242–2244, 2312 (check_tx_input); confidence.md:357 — AGREE.
- Height not pinned: review-final.md:120–134 (F-5: "2031" is not a height; 1.07M blocks from 2026-12-05 = 2030-12-30); DECISIONS.md:162 ("TODO: value unknown until then") — AGREE. 720 blocks/day arithmetic basis real (CryptoNoteConfig.h:50–51: DIFFICULTY_TARGET=120, EXPECTED_NUMBER_OF_BLOCKS_PER_DAY=720).
- Seed-proof route depends on P1-3 (roadmap.md:455; P1-3 confidence 30, unmeasured at roadmap.md:65, 213–225) — AGREE.
- F-1: discrete-log attacker can spend unmigrated outputs pre-sunset (review-final.md:72–78) — AGREE; pull-forward does not claw back already-spent outputs (review-final.md:78) — AGREE.
- No Flags/Constraint line in the P5-1 section (roadmap.md:452–462) — AGREE.
- docs/roadmap.md has no PQ/sunset content; docs/pq/roadmap.md:5 — AGREE.

#### Q1 — Sunset height and derivation — AGREE
Maintainer decision. Nuance: DEC-PQ-0004 already proposes deriving the height from the P4-1 fork height ("The height is fixed when the PQ fork height (P4-1) is fixed", DECISIONS.md:162); what remains open is the value and the maintainer's acceptance of the Proposed entry (DECISIONS.md:7: all seven entries Proposed, none accepted). The "maintainer decision, not externally answerable" classification is correct.

#### Q2 — Pull-forward authority, milestone, notice — AGREE
Maintainer decision. review-final.md:134: no section says who decides, which milestone counts, or how long the notice is; DECISIONS.md:163: "Pull-forward needs a written procedure: who decides, which milestone counts, minimum notice in blocks. TODO: maintainer to supply"; FC12/FS18 context at 02_CCX-PQ-002:114.

#### Q3 — F-1 contingency and unmigrated share — AGREE
Maintainer decision. review-final.md:80 (contingency text needed: what owners can do in the window; what share of supply is expected to be unmigrated; what stranded-funds rule does with outputs an attacker spends first). Unmigrated share is unknowable externally; internally would draw on P0-4 per-denomination data (roadmap.md:173–182), not yet run.

#### Q4 — Stranded-funds rule (FS23) — AGREE (rule) + external landscape AGREE with two nuances
Rule: REQUIRES MAINTAINER DECISION. FS23 is only a success-factor name (02_CCX-PQ-002:69), referenced but undefined (:271, :309); DEC-PQ-0004 lists it as an open question (DECISIONS.md:184); no rule text exists anywhere in the repo.
External landscape VERIFIED (with nuances):
- (i) OP_RETURN unspendable: VERIFIED for the standard pattern (learnmeabitcoin.com: "cannot be unlocked", "provably unspendable"). Nuance 1: standard OP_RETURN carries 0 value (non-standard nonzero-value outputs are non-standard and generally not relayed); Nuance 2: the job's "nodes can omit these outputs from the spendable UTXO set" slightly overstates current node behaviour — the cited sources support "need not be stored in the UTXO set", not "do omit" (Bitcoin stores them today). BIP 110 is a proposal, not deployed consensus — status Closed (chain split, stalled mining, 2026-08-09 changelog) — do not cite it as consensus behaviour.
- (ii) Solana halt-and-claim migration: VERIFIED (halting at a pre-announced height, snapshot, Merkle root, claim program verifies Merkle proof; optional migration-claim deadline; unclaimed-balance policies — Escrow/Burn/Treasury/Decaying — and signature-based linking via a Cosmos secp256k1 signature from the original owner). Qualifications: unclaimed-token handling is a policy choice, not a single prescribed outcome; permanent escrow is an option; a mandatory migration-claim deadline is optional. The job's "burn them, move them to a treasury, or keep them in escrow" matches (the docs list more options, a superset, not a conflict).
- (iii) Proof-based recovery via signature linking: VERIFIED (same page; claim program recovers the Cosmos secp256k1 key, checks the Merkle proof; wallet requirement via ADR-036 signArbitrary, e.g. Keplr). Matches "prevents claiming another holder's allocation but adds wallet and signing requirements".

#### Perplexity adversarial audit findings (1 call, 2 topics)
- OP_RETURN/BIP 110: standard pattern correct; standardness vs consensus distinction confirmed; 0-value standard; BIP 110 Closed.
- Solana halt-and-claim: core pattern confirmed; deadlines and escrow explicitly optional; policies not exhaustive.

#### Suggested corrections (for the maintainer to apply — not applied)
1. OP_RETURN phrasing (job-27.md:29-ish): reword "nodes can omit these outputs from the spendable UTXO set" to "nodes need not store them in the UTXO set"; add that standard OP_RETURN outputs carry 0 value.
2. BIP 110: do not cite it as deployed consensus behaviour — it is a Closed proposal.
3. Solana policies: keep "burn/treasury/escrow" as examples, not an exhaustive required set; note deadlines and escrow are optional policy choices.

#### Items not verified
The expected unmigrated share (unknowable externally; needs P0-4 data); F-1 contingency text and FS23 rule — all maintainer-chosen. No other unverified items.
