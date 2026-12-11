# Job 24 — P4-1. Fork activation, turnstile and supply invariant

**Source:** docs/pq/roadmap.md § P4-1. Confidence: 40. Fork: yes.

## Task to accomplish
The plan runs v3 transactions beside legacy transactions, keeps the turnstile open, holds the invariant that the legacy total plus the pool total equals supply (§8.2), and has migration spends use the usual ring signature on legacy outputs (§8.3). The roadmap proposes a consensus minimum ring size for legacy spends at the PQ height ([DEC-PQ-0006](DECISIONS.md#dec-pq-0006-consensus-minimum-ring-size-for-legacy-spends)), public per-denomination supply counters, and a PQ height separate from node slices 3 to 4. To reach 88 the job needs DEC-PQ-0006 and DEC-PQ-0007 accepted, a supply-counter design, a decision on forcing rewards and change into new notes (§12.9), and ordering against node slices 3 to 4.

## Current state (Today)
Height-gated rules and version voting exist. No consensus ring floor exists after `UPGRADE_HEIGHT_V5`, so a migration spend with a ring of 1 is valid and links the legacy output to the new note.

## How to reach 88
- DEC-PQ-0006 and DEC-PQ-0007 accepted.
- Supply-counter design.
- A decision on forcing rewards and change into new notes (§12.9).
- Ordering against node slices 3 to 4.

## Flags & constraints
The roadmap has no Flags line and no constraint (working assumption) line for this job.

## Open questions (gap)
1. What is the ring floor value (DEC-PQ-0006 leaves it open)?
2. What is the PQ fork height, and how is it ordered against node slices 3 to 4?
3. Are rewards and change forced into new notes (§12.9)?
4. What is the supply-counter design?
5. How does the supply invariant account for deposit interest minted at withdrawal, coins locked in deposits, and coinbase emission?

## Status
Confidence 40, well below the 88 bar for starting the job as written. The gap is the open questions above: the ring floor value, the PQ fork height and its ordering against node slices 3 to 4, forced rewards and change, the supply-counter design, and how the supply invariant accounts for deposit interest, locked deposits and coinbase emission. Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "What is the ring floor value (DEC-PQ-0006 leaves it open)?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. The floor value is an open consensus parameter that DEC-PQ-0006 explicitly leaves to the project; no external source can set it. Perplexity returned the external landscape as context: there is no universal consensus minimum across privacy cryptocurrencies — some use fixed-size ring signatures, others use shielded proofs or optional privacy systems with no ring-size rule.
   - Context from Perplexity — Monero's mandatory ring-size history: before 22 March 2016 no network-wide minimum (zero-mixin spends possible); 22 March 2016 minimum ring size 3 (one real output plus at least two mixins); 16 September 2017 minimum increased to 5 and RingCT became mandatory; 6 April 2018 minimum increased to 7; 18 October 2018 ring size fixed at exactly 11; 13 August 2022 fixed ring size increased to exactly 16 at block 2,688,888. Trade-offs Perplexity listed: a larger ring raises the nominal anonymity set, but ring-signature data grows with ring size, so transactions take more space and can cost more to relay or include; a mandatory uniform size raises the privacy floor but makes every affected transaction carry the larger data burden; decoy selection and blockchain patterns can reduce the effective anonymity set. Zcash's shielded system uses zero-knowledge proofs rather than ring signatures, so there is no corresponding ring-size minimum; the sources described Dash and Pirate Chain without consensus ring-size requirements. (Sources: monerotracker.com/blog/monero-hard-forks; prifi.info/anonymity-sets/ and prifi.info/protocols/monero/; web.getmonero.org roadmap; arxiv.org/html/2408.05332.)

2. "What is the PQ fork height, and how is it ordered against node slices 3 to 4?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. Fork-height selection and ordering against this project's node slices are internal release-planning decisions; no external source can determine them.

3. "Are rewards and change forced into new notes (§12.9)?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. This is a consensus/wallet design choice for the fork; no external source prescribes it for this project.

4. "What is the supply-counter design?"
   - The design choice itself is REQUIRES MAINTAINER DECISION; Perplexity returned the external design landscape (how chains make supply verifiable), which is EXTERNAL-FACT content.
   - Landscape from Perplexity: blockchains combine consensus-checked issuance rules with accounting of value already created. Transparent outputs can be summed directly; private amounts need cryptographic balance proofs, public pool-level accounting, or both. Zcash: transparent balances are the sum of unspent outputs; for shielded pools, public transaction balance data lets nodes maintain each pool's aggregate balance (Zcash documentation describes this as a "turnstile" calculation), with consensus rules constraining issuance and preventing a pool from going negative; total issued supply is the sum of the transparent and shielded pool balances, making aggregate shielded supply publicly auditable without revealing individual notes. Monero: the emission schedule is defined by consensus (main emission tapered toward roughly 18.132 million XMR, then a tail emission of 0.6 XMR per two-minute block indefinitely); the supply counter can be derived from valid block rewards and fees; transfer amounts remain hidden, but Pedersen commitments and range proofs let nodes verify that inputs and outputs balance. Commitments hide a value while binding its creator to it, with range proofs and balance proofs for transaction-level accounting; accumulators compactly represent a set and support membership/non-membership proofs but do not by themselves prove the sum of values — total-supply verification additionally needs an authenticated value structure or an aggregate-sum proof, plus consensus rules governing issuance and conservation. (Sources: zips.z.cash/protocol/protocol.pdf; zcash.readthedocs.io addresses page; zebra.zfnd.org RFC 0012 value pools; blog.monerica.com "how many monero exist"; docs.getmonero.org/technical-specs/.)

5. "How does the supply invariant account for deposit interest minted at withdrawal, coins locked in deposits, and coinbase emission?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. The treatment of this project's deposit/interest mechanics is internal design; no external source knows them. Perplexity returned the general accounting framework as external context:
   - Framework from Perplexity: a blockchain's total supply is the amount of units that currently exist, net of units permanently burned. Staking or depositing existing coins normally changes where they are held or whether they can be transferred, not how many exist. Newly minted rewards increase supply when the protocol credits them; a reward paid by another holder or from a pre-funded pool merely moves existing coins. Accounting identity: total supply = sum of all on-chain balances, and that sum must include balances held by staking contracts, validator accounts, deposit contracts, treasuries, and other protocol-controlled accounts; coins recorded as "locked" still count in total supply unless they are actually burned. Equivalent identity: total supply = genesis supply + cumulative issuance − cumulative burns; emission is the accounting flow that explains how the total changed, not an extra pile to add if the minted coins are already included in the balances (Ethereum credits staking rewards to validator balances, while issuance and burns together determine the change in ETH supply). For deposits, the key is whether the deposit represents the same asset or creates a new token: if the original coins are held in a contract, count them once — the deposit does not create supply; if the protocol issues a receipt or liquid-staking token, that token is a separate asset with its own supply accounting, and adding it to the original coin's supply would double-count unless the metric explicitly aggregates both. Circulating supply is a separate, less uniform metric; data providers differ on treating staked/locked balances (CoinGecko counts ordinary holder-initiated staking as circulating while excluding certain vesting or timelocked balances). (Sources: ethereum.org/roadmap/merge/issuance/; CoinGecko supply methodology, assets.coingecko.com/methodology/Coingecko-Supply-Methodology.pdf; coingecko.com/learn/what-is-circulating-supply-crypto.)
