# Job 27 — P5-1. Sunset of unmigrated legacy outputs

**Source:** docs/pq/roadmap.md § P5-1. Confidence: 30. Fork: yes.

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
