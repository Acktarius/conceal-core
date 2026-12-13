# Job 24 — P4-1. Fork activation, turnstile and supply invariant

**Source:** docs/pq/roadmap.md § P4-1. Confidence: 40. Fork: yes. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Verified against the repo and external sources via qwen4 read-only verification plus sequential Perplexity adversarial audit (2 calls: Monero/emission+RingCT topics; Zcash value pools/supply accounting/CoinGecko/Ethereum/Dash/Pirate Chain topics). All Perplexity-pass content above is preserved verbatim; this subsection is additive. Nothing here changes the job's maintainer-choice items.

#### Internal claims (repo facts) — all AGREE
- Roadmap P4-1 row (roadmap.md:80): phase 4, confidence 40, fork "yes"; §P4-1 section (roadmap.md:416) — AGREE.
- Plan basis (02_CCX-PQ-002): §8.2 era 1 (:261) — v3 transactions beside legacy, turnstile open, "legacy total plus pool total equals total supply"; §8.3 step 3 (:269) — migration spends legacy outputs with the usual ring signature; §8.2 also marks rewards/change "(proposal)" — AGREE.
- Roadmap proposal line (roadmap.md:420): consensus min ring size for legacy spends at the PQ height (DEC-PQ-0006), public per-denomination supply counters, PQ height separate from node slices 3 to 4 — AGREE verbatim; DEC-PQ-0007 (DECISIONS.md:296) — "Version 3 is accepted only from the PQ fork height, which is separate from the node slice 3 height" — AGREE.
- To-reach-88 (roadmap.md:421) and Open questions (roadmap.md:423-427) verbatim — AGREE.
- DEC-PQ-0006: Proposed (DECISIONS.md:240); "From the PQ fork height, a `KeyInput` must have a ring of at least `MINIMUM_MIXIN + 1` members. Exact value open." (:252) — AGREE (the DEC proposes `MINIMUM_MIXIN + 1` as the formula but still states the exact value is open; the job file's "leaves it open" matches).
- DEC-PQ-0007: Proposed (DECISIONS.md:283) — AGREE.
- Consensus ring check: `getCurrentBlockchainHeight() > UPGRADE_HEIGHT_V4 && < UPGRADE_HEIGHT_V5 && txin.outputIndexes.size() < 3` — Blockchain.cpp:2360, inside `Blockchain::checkTransactionInputs` (starts :2230); UPGRADE_HEIGHT_V4 = 45000 ("MixIn 2"), UPGRADE_HEIGHT_V5 = 98160 (CryptoNoteConfig.h:111-112) — AGREE. No other ring-size check in src/CryptoNoteCore (grep) or TransactionPool.cpp (grep) — AGREE.
- `MINIMUM_MIXIN = 5` (CryptoNoteConfig.h:65) — referenced only by wallet/UI code (WalletGreen.cpp:468, WalletTransactionSender.cpp:228, PaymentServiceJsonRpcMessages.h:503/528, WalletService.cpp:1197, ConcealWallet.cpp:1357), never by Blockchain/Currency consensus — AGREE. Consequence: no consensus floor after V5 (98160) → a migration spend with a ring of 1 is valid — AGREE.
- Version voting: `UpgradeDetector` (UpgradeDetector.h:167-200) — vote counting on `majorVersion == target-1 && minorVersion == BLOCK_MINOR_VERSION_1`, threshold×window test; threshold 90%, window = blocks/day (CryptoNoteConfig.h:116-117); wired Currency.cpp:1429-1430 — AGREE.
- Deposit interest is minted at withdrawal and added to the supply counter: `calculateTotalTransactionInterest` sums `getInterestForInput` with `term != 0` (Currency.cpp:450-466); `alreadyGeneratedCoins = alreadyGeneratedCoinsPrev + emissionChange + interest` (Blockchain.cpp:807; same pattern :2781); field at Blockchain.h:256 (serialized :265) — AGREE.
- Locked deposits: spend rejected when `output.term != 0 && outputIndex.transactionIndex.block + output.term > getCurrentBlockchainHeight()` — Blockchain.cpp:3198 (inside the deposit-term check path ~3195-3205) — AGREE.
- Coinbase emission: `emissionChange` + `getBlockReward`/`baseRewardFunction` (Currency.h:159, :211; Blockchain.cpp:807, :2781) — AGREE.
- No per-denomination supply counter anywhere in src (grep for `perDenomination|per_denomination|denominationCount|supplyCounter|totalSupply`: zero matches); wire Block/BlockHeader (include/CryptoNote.h:66-77) carries no supply field; `already_generated_coins` is internal block-entry state — AGREE.
- Roadmap P4-1 section (roadmap.md:416-427) has no Flags/Constraint line — AGREE (contrast: roadmap.md:114, :190, :276, :292, :348, :361, :386).
- Job file is a faithful extraction: Current state ≡ roadmap.md:419; How-to-reach-88 ≡ roadmap.md:421; Open questions ≡ roadmap.md:423-427 — AGREE.
- F-8 lineage (review-final.md:148-152): the F-8 review described the ring/mixin facts as if `MINIMUM_MIXIN` were consensus-enforced; the job file/DEC correct this — AGREE.
- No Flags/Constraint line, no open Height/status beyond Proposed decisions — AGREE.

#### Q1 — Ring floor value — AGREE (maintainer decision), with caveats
- Classification: AGREE (keep). Floor value is a consensus parameter; DEC-PQ-0006 (:252) leaves it open; no external source sets it.
- Monero ring-size history — confirmed by the adversarial audit (Perplexity, 1st call): no network-wide minimum before March 2016 (zero-mixin spends possible); 22 March 2016 (block 1,009,827, v2): minimum ring size 3 (≥3 incl. one real + ≥2 mixins); 16 September 2017 (block 1,400,000, v6): minimum 5 + RingCT mandatory; 6 April 2018 (block 1,546,000, v7): minimum 7; 18 October 2018 (block 1,685,555, v8): ring size fixed at exactly 11; 13 August 2022 (block 2,688,888, v15): ring size fixed at exactly 16 — AGREE.
- Date caveat (minor, not a job-file error): the March 2016 ring-3 fork is dated 2016-03-22 by the Monero StackExchange hard-fork-versions table (block 1,009,827) but 23 March 2016 by monerotracker's node-read timestamps. Job file uses 22 March 2016 (matches SE table). Fork identity (block 1,009,827, minimum ring 3) is not in doubt.
- Outlier flag: chainscorelabs.com's 0-mixin page claims "before the April 2018 hard fork, no minimum ring size" — contradicted by the SE table, arxiv 1812.02808, and weuse.cash; the job file sides with the consensus. Do not cite the outlier.
- Trade-offs (larger ring → more data/cost; uniform size raises floor but burdens every tx; decoy selection/patterns reduce effective anonymity set) — AGREE (general, well-supported).
- Zcash: zk-SNARKs, not ring signatures — AGREE (confirmed by audit); no ring-size minimum — AGREE.
- Dash: optional CoinJoin-based PrivateSend, no ring signatures — **UNVERIFIED by adversarial audit** (search results in the 2nd call returned no confirming source for the PrivateSend claims). Treat as qwen4-observed context, not audit-confirmed.
- Pirate Chain: mandatory zk-SNARK shielding, no ring signatures — **UNVERIFIED by adversarial audit** (same). qwen4-observed context only.
- Zcash "turnstile"/value pools: mechanism confirmed (transparent = sum of unspent outputs; aggregate shielded supply publicly auditable without revealing notes); the word "turnstile" is ecosystem terminology (chainscorelabs, zodl, Blockworks) — the official Zebra RFC 0012 uses "value pool" terminology. The **"pool balances must be non-negative"** requirement was NOT confirmed by the available Perplexity source — UNVERIFIED; treated as qwen4-observed context.
- Monero emission: main emission tapered to ~18.132M XMR by end of May 2022; tail emission 0.6 XMR per 2-minute block indefinitely since block 2,641,623 (9 June 2022) — confirmed by audit (1st call) — AGREE. Caveat: the technical spec phrasing "~18.293M + 0.6 XMR/2min" also appears; the job file's "roughly 18.132 million" matches the widely-cited main-emission figure.
- Prifi.info URLs, arxiv.org/html/2408.05332 — not fetched; repo-cited context only (no claim depends solely on an unfetched URL).
- Monero amounts hidden via Pedersen commitments + range proofs — confirmed by audit (1st call) — AGREE.

#### Q2 — PQ fork height & ordering — AGREE (maintainer decision)
Pure internal release planning; no fork height exists in repo or roadmap (docs/roadmap.md:7 "No height chosen" for node slices 3/3.5/3.6/4; confidence.md:268,271); DEC-PQ-0007 proposes separation but remains Proposed (DECISIONS.md:296); DEC-PQ-0006 references the node slice 3 height (DECISIONS.md:272). No external-fact component; maintainer decision stands.

#### Q3 — Forced rewards/change — AGREE (maintainer decision)
Plan's own §12 item 9 (02_CCX-PQ-002:342): "Whether mining rewards and change must land in new notes after the fork height" — open decision; §8.2 marks it "(proposal)". No external source prescribes this project's fork behavior; maintainer decision stands.

#### Q4 — Supply-counter design — AGREE (maintainer decision; landscape EXTERNAL-FACT with caveats)
- Design choice: REQUIRES MAINTAINER DECISION (no per-denomination counter exists in src; no source sets the design).
- Internal fact precedent: no per-denomination supply counter exists today (grep); `already_generated_coins` exists as a supply-like internal counter and already includes emission + interest — AGREE.
- Zcash landscape — AGREE with caveats: transparent balances = sum of unspent outputs (mechanism confirmed); "turnstile" is ecosystem terminology, official Zebra RFC 0012 uses "value pool" (attribution caveat); per-pool aggregate balances maintainable from public tx data — AGREE; total = transparent + shielded pool balances making aggregate shielded supply publicly auditable — AGREE. The non-negative pool requirement is UNVERIFIED by the audit.
- Monero: emission schedule defined by consensus (~18.132M XMR main emission; tail 0.6 XMR/2-min); supply counter derivable from valid block rewards and fees — AGREE (confirmed by audit).
- Monero amounts hidden; Pedersen commitments + range proofs; accumulators prove set membership, not value sums; total-supply verification additionally needs an authenticated value structure or aggregate-sum proof plus consensus rules governing issuance and conservation — AGREE (standard cryptographic properties, consistent with Zcash value-pool design).
- Note: Monero's emission figure "~18.132M" matches the widely-cited main-emission figure; the technical spec phrasing "~18.293M + 0.6/2min" also appears — treat the spec figure as unverified.

#### Q5 — Supply invariant vs deposit interest / locked deposits / coinbase — AGREE (maintainer decision)
- Treatment of this project's deposit/interest mechanics is a design choice — REQUIRES MAINTAINER DECISION; do not resolve as fact.
- Internal premises (all AGREE, spot-verified this turn): deposit interest minted at withdrawal and added to the supply counter (Currency.cpp:450-466; Blockchain.cpp:807, :2781; Blockchain.h:256); locked deposits (spend rejected while `term > 0 && block + term > current height`, Blockchain.cpp:3198); coinbase emission (Blockchain.cpp:807, :2781; Currency.h:159, :211); no per-denomination counter exists today.
- External framework — confirmed by audit (2nd call): total supply = amount of units currently existing, net of permanently burned; staking/depositing moves custody, not supply (CoinGecko: holder-initiated staked tokens counted as circulating, excluding verified non-circulating locked/vested balances — confirmed by audit); new mints increase supply when credited; Ethereum: staking rewards create new ETH; EIP-1559 base-fee burn; net supply = issuance − burns (confirmed by audit). Deposit-as-same-asset counts once (receipt/LST = separate asset; adding both double-counts) — AGREE (framework; spark.money glossary notes CoinGecko's LSD-inclusion gaps — repo-cited context).
- CoinGecko methodology: counting holder-initiated staked tokens as circulating — confirmed by audit; the cited PDF asset URL itself was not fetched (support.coingecko.com article found instead) — UNVERIFIED at the URL level, substance confirmed.

#### Perplexity adversarial audit findings
- (1st call, Monero/emission/amount-hiding): timeline (ring 3/5/7/11/16; pre-2016 no minimum) AGREE; emission ~18.132M main + 0.6/2-min tail (since block 2,641,623, 9 June 2022) AGREE; Pedersen commitments + range proofs AGREE; Pedersen/range-proof amount-hiding AGREE; chainscorelabs outlier ("no minimum before April 2018") contradicted — flagged, not cited.
- (2nd call, Zcash/Supply): Zcash zk-SNARKs AGREE; value-pool mechanism AGREE; "turnstile" = ecosystem terminology (Zebra RFC 0012 uses "value pool") — partially confirmed; non-negative pool requirement **UNVERIFIED**; CoinGecko staked-tokens-as-circulating AGREE; Ethereum validator issuance + EIP-1559 base-fee burn + net supply = issuance − burns AGREE; base-fee burn is the EIP-1559 burn category ("fee burn" is not a separate general category) — note, no job-file error; Dash (private-send/no-ring) **UNVERIFIED**; Pirate Chain (mandatory zk-SNARK, no ring) **UNVERIFIED**.

#### Suggested corrections (for the maintainer to apply — not applied)
1. Q1: do not cite the chainscorelabs 0-mixin outlier ("no minimum before April 2018"); keep the SE table / arxiv timeline. Keep 22 March 2016 (matches SE table), with the date caveat noted.
2. Q1/Q4: reframe "Zcash documentation describes this as a 'turnstile' calculation" — the mechanism is real, but "turnstile" is ecosystem terminology; the official Zebra RFC 0012 uses "value pool". Worth a wording tweak if the job file is revised.
3. Q4/Q5: treat the non-negative pool requirement and the Zcash non-negative / turnstile specifics as qwen4-observed context, not audit-confirmed.
4. Q1/Q2: Dash and Pirate Chain ring-size claims are UNVERIFIED by the audit — do not treat them as audit-confirmed facts.
5. Q5: correct "CoinGecko PDF URL" as not fetched (support.coingecko.com article is the live reference); substance confirmed.

#### Items not verified
Zcash non-negative pool-balance requirement (Qwen4-observed; audit lacked the source); Dash PrivateSend claims (audit returned no confirming source); Pirate Chain mandatory zk-SNARK shielding (audit returned no confirming source); technical-spec phrasing "~18.293M + 0.6/2min" vs job file's "roughly 18.132 million" (both appear in sources; job file matches the widely-cited figure); chainscorelabs 0-mixin outlier (flagged as contradictory); prifi.info / arxiv 2408.05332 URLs (not fetched); CoinGecko PDF asset URL (not fetched; methodology article found and substance confirmed); exact chainscorelabs/zodl/Blockworks "turnstile" page content (partial confirmation); original Perplexity-pass output (cannot be re-run); all five maintainer-chosen items (ring floor value; PQ fork height + ordering; forced rewards/change; supply-counter design; invariant treatment of deposits/interest/coinbase).
