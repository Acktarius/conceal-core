# Final review of CCX-PQ-002 — THE CONCEAL NETWORK PLAN for POST-QUANTUM

| Field | Value |
|---|---|
| Reviewed document | `02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md`, v0.10 draft, 2026-12-05 |
| Reviews read | `review-qwen.md`; `review-ink-1.md`; `review-ink-2.md`; `review-ink-3.md` |
| This review | Skeptical consolidation. Disagreements are resolved against the paper and, where a number or a code fact was in dispute, against a fresh check |
| Date | 2026-12-09 |
| Note | The plan was not modified |

Citations use section numbers of CCX-PQ-002.

---

## 1. Verdict

CCX-PQ-002 v0.10 is a coherent draft. Plan L (hash-based STARK spend, AND-combined ML-KEM plus HQC, versioned suites, aggregated proofs, cn-gpu kept, migration with a sunset) follows from the constraints in §4 and from the current-chain facts in §5. The limitations in §13 are real and should stay.

It is not ready to lock decisions for the §11 roadmap. Three gaps are enough to hold that line:

1. The early-EC-break story does not match how legacy outputs are actually spent.
2. The §7.3 targets are not met by the §7.3 table at the rates the targets name.
3. §6.4 still quotes a sensitivity run from an older weight set.

Nothing in the four reviews, or in the checks below, is a reason to throw out the architecture.

---

## 2. Method

Read the plan and all four reviews. Recomputed the §7.3 size model, the sunset block count, the aggregation ratios, and the §9 vote-growth figure. Re-opened the code for the claims the reviews fought over:

- `src/CryptoNoteConfig.h`: `DIFFICULTY_TARGET = 120` (comment: two minutes); `EXPECTED_NUMBER_OF_BLOCKS_PER_DAY = 720`; `MINIMUM_MIXIN = 5`.
- `src/crypto/crypto.cpp`: `generate_key_image` is `x · Hp(P)`; `derive_public_key` is `Hs(derivation, index)·G + spend public`.

HQC-128 and SLH-DSA sizes were checked against IETF draft-prabel-pquip-pqc-guidance-00 (Tables 5 and 9) and against FIPS 203 / FIPS 205 sizes reported alongside that draft. ML-KEM-768 encapsulation key 1,184 bytes and ciphertext 1,088 bytes match FIPS 203.

Ink's line-by-line pass over messages, mnemonics, and the deposit validator was not repeated. Where this review accepts those passes, it says so. Where it rejects an ink or qwen claim, the reason is in §4.

---

## 3. Disagreements, resolved

| Point | Qwen | Ink | Resolution |
|---|---|---|---|
| Seed proof vs early EC break | F7, severity high. Says the Ed25519 multiplication inside the proof is the broken primitive, so the proof fails, and that the paper never connects this to stranded funds | R14, severity medium. Same mechanism, plus "exposed addresses cannot use the seed proof" | **High, but both mechanisms are wrong.** A STARK that checks an Ed25519 multiplication stays sound if the hash proof is sound. A curve break does not forge that proof. It lets an attacker solve for the one-time secret already published in the output. The paper does connect published addresses and imported wallets to the stranded-funds policy (§8.3 step 5, §10.2). The missing case is theft of every unmigrated output once discrete log is practical, with or without a published address. See F-1 |
| Archival GB figures ~6% high | Not found. F11 says the inputs are unverified and the model is internally consistent | R5, medium. 257 / 1,287 / 5,148 vs a 92 KB-only recompute of 242 / 1,210 / 4,839 | **Reject R5.** The archival column matches `(92 + 5.9) KB` per transaction, not 92 KB alone. The 6% is the retention term, omitted from ink's formula. The column header does not say that. The 40 tx/block row still drifts. See F-2 |
| Pruned 50 GB target | F3, medium | R6, medium | **Agree, medium.** At 10 tx/block the pruned cell is 78 GB. Aggregation does not shrink that cell. §12.2 already leaves the target open; the table still contradicts the sentence next to it |
| "57× history" | Checked as true against 257 GB | R11: that is the per-tx case; aggregation at 2 tx/block is ~17× | **Agree with ink's qualification.** Add what neither review said: ~17× still misses the paper's own "about 10 times history" target. See F-2 |
| Plan L's lead is inside the noise band | F9, medium. Treats the 0.5 amount-mode gap as the noise on 77 vs 70 | Says agreed, then maps F9 onto the duplicate-row and stale-baseline findings | **Reject F9 as stated.** §6.4 calls the 0.5 hidden-vs-public gap noise. It does not call a 7-point gap over candidate E noise. Scores remain single-rater judgements, which §6.2 and §13 already say |
| FC15 spend-layer exemption | F8, medium | Comparison table says "agreed"; no finding of its own | **Agree with qwen, medium.** The exemption is marked open (§3, §12.4) and never argued, while §6.5 marks candidate F down for treating FC15 as optional |
| FC18 only partly engineered | F13, low–medium | Folded into R14 | **Keep, separate from F-1, low–medium.** Residual leaks are written down in §8.4. The paper never says whether FC18 is met, partly met, or waived |
| Duplicate §6.3 rows | Not found | R7, medium, asserted as copy-paste | **Keep, downgrade to low.** The two rows are identical. The paper does not say whether "L, documented only" was meant to equal "E after adopting B". Copy-paste is possible and not shown |
| FS3 sensitivity 77.1 / weight 4 | F1, medium | R8, medium | **Agree, medium.** Stale against §4.2 (FS3 is 6.5, was 9.5) and against §6.3 / the first sentence of §6.4 (77.2 / 76.7) |
| §9 "earlier matrix" 77.4 | F2, low–medium | R9, low–medium | **Downgrade to low.** The paper already says "earlier matrix". The missing piece is a revision id, not a hidden second score |
| Sunset "2031" and 1.07M blocks | F6, low. Also says 2031-12-31 would be ~1.81M blocks | R10, low–medium. 2031-01-01 = 1,488 days = 1,071,360 blocks | **The year is not pinned. Qwen's 1.81M is wrong.** From 2026-12-05, 1.07 million blocks is 2030-12-30 (1,069,920 blocks). 2031-01-01 is 1,071,360. 2031-12-31 is 1,333,440, about 1.33 million. See F-5 |
| 2-minute blocks vs 720/day | Treated as consistent inside the paper; code not checked | R18: unverified, and possibly inconsistent if the chain is really 1,440 blocks/day | **Reject R18.** Two minutes and 720 blocks/day are the same cadence. The code sets both: `DIFFICULTY_TARGET = 120`, `EXPECTED_NUMBER_OF_BLOCKS_PER_DAY = 720` |
| One-time key sentence | Not checked | R2, low: "roughly backwards" | **Downgrade.** The sentence is incomplete, not reversed. See F-8 |
| "Same denomination" | Not checked | R3, medium | **Downgrade to low.** Today's ring is the exact decomposed amount, with `MINIMUM_MIXIN = 5`. §7.2 already treats powers of ten as a new, unverified design. See F-8 |
| Deposit index | Not checked | R4, medium: transparency is "stronger" and §8.1 must not assume a stealth index | **Reject as a finding.** §5 already says a plain signature and an output index, and that deposits are transparent. §8.1 repeats "plain signature, transparent" and leaves the new deposit type open. No stealth index is assumed |
| HQC size unknown | Not raised | R12: unverified, and it undermines the 5.9 KB figure | **Partly closed.** HQC-128 is a 2,249-byte public key and a 4,433-byte ciphertext (IETF draft above). Plus ML-KEM-768 ciphertext 1,088 is 5,521 bytes. The paper's ~5.9 KB leaves ~0.4 KB for nullifiers and extras. That fits HQC-128. It does not fit HQC-192 (ciphertext 8,978). The paper never names the parameter set |
| BLS "96 bytes" | Not checked | R12: unverified because Decred's docs do not say it | **Not a defect.** §9 uses 96 bytes as the BLS comparison, not as a Decred parameter. A compressed BLS12-381 signature in G2 is 96 bytes. Name the curve if the sentence stays |
| Hash-based vote "about 3,000 bytes" | Not checked | Called a fair SLH-DSA ballpark | **Ink is wrong. The paper's figure is optimistic for NIST SLH-DSA.** SLH-DSA-SHA2-128s signatures are 7,856 bytes. At that size the same formula is ~10.3 GB/year, not 3.9. PoS still loses on data. See F-7 |
| §1 "the matrix does not separate the two" | F4, low | R17, low | **Agree, low** |
| §12.6 on FS10 / FS11 | F5, low | R16, low | **Agree, low.** Both weights are already under the cap of 4 (2.5 and 2) |
| Licence / ISO 9001 blanks | F14, low | R15, low | **Agree, low.** Already open decision 8. The quality paragraph still states "certified ISO 9001 auditor" as a fact beside an empty certificate field |

---

## 4. Findings that stand

### F-1. High. A curve break spends legacy outputs without the seed proof

§10.2 says a post-sunset seed proof is a hash-based proof of the derivation, including one Ed25519 scalar multiplication, and that it protects only outputs whose address was never exposed. §8.4 says a published address lets a quantum attacker recover the seed. §8.3 step 5 sends imported and exposed-address wallets to the stranded-funds policy. §10.2 also says EC may break before 2031, and the listed response is to pull the sunset forward.

That is not the attack. Legacy outputs already publish the one-time public key. The spend needs that one-time secret and the key image `x · Hp(P)` (`generate_key_image` in `src/crypto/crypto.cpp`). Someone who can solve the discrete log on that public key can spend the output. They do not need the seed, a published address, or a forged seed proof. The STARK remains a proof about a curve relation; its soundness is the hash proof, not the hardness of the curve.

After a public break, every unmigrated output is in a race between the owner and the attacker. Pulling the sunset forward stops honest ring-signature spends. It does not claw back outputs an attacker has already spent. The seed proof helps an owner who is late only while the one-time key has not been extracted.

The plan needs a short contingency, not a new architecture: what owners can still do in the window between a credible break and the sunset; what share of supply is expected to be unmigrated; and what the stranded-funds rule does with outputs an attacker spends first. Phase 1 already gates on seed-proof cost. That measurement does not answer this.

### F-2. Medium. The size targets and the size table do not describe the same node

Assumptions used for the recompute, because the paper does not state them: 365.25-day years, 720 blocks/day, 5 years = 1,314,900 blocks, decimal KB and GB (1,000 and 10^9).

| Tx/block | Proof only, 92 KB | Proof + 5.9 KB | Paper, "per-tx proofs" | Aggregated, 45 KB + 5.9 KB per tx | Paper, aggregated | Pruned, 5.9 KB | Paper, pruned |
|---|---|---|---|---|---|---|---|
| 2 | 242 GB | 257 GB | 257 | 75 GB | 75 | 15.5 GB | 16 |
| 10 | 1,210 GB | 1,287 GB | 1,287 | 137 GB | 137 | 77.6 GB | 78 |
| 40 | 4,839 GB | 5,149 GB | 5,148 | 369 GB | 372 | 310 GB | 313 |

Rows 2 and 10 match proof-plus-retention within ordinary rounding. Row 40 does not: archival is 1 GB low, aggregated about 2.5 GB high, pruned about 3 GB high. Publish the formula. Rename the first column so it is obvious the 5.9 KB is inside it.

Read against that table, the proposed targets (§7.3) land as follows. Aggregation is mandatory in the same section, so the per-tx column is the "if we do not aggregate" case, not the plan.

| Target | At 2 tx/block, aggregated and pruned | At 10 tx/block |
|---|---|---|
| Archival ≤ 1 TB at 2 and 10 tx/block | 75 GB, met | 137 GB aggregated, met; 1,287 GB per-tx, not met |
| Pruned ≤ 50 GB at year 5 | 16 GB, met | 78 GB, not met. Aggregation does not change this |
| Growth within about 10× history (0.9 GB/year) | Pruned ~3.6×, met. Aggregated 75 GB / 5 years = 15 GB/year ≈ 17×, not met | Aggregated ≈ 30×. Pruned ≈ 17× |

§10.3's "about 57 times faster than history even at 2 tx/block" matches 257 GB / 5 years against 0.9 GB/year. It must say it is the non-aggregated column. The organic aggregated case is about 17×, and that still misses the 10× target. "Organic" is not defined.

§12.2 already leaves the numbers open, and §13 already says the 92 KB / 28 KB / 45 KB inputs are self-reported. The defect is that the target sentence can be quoted as if the table had met it. Tie each target to a column and a tx rate, or change the target. Do not treat the 6% gap as an arithmetic bug.

One related input is now checkable. HQC-128 ciphertext is 4,433 bytes and ML-KEM-768 ciphertext is 1,088 bytes (5,521 together). "~5.9 KB retained" is plausible only for HQC-128 plus a few hundred bytes of nullifiers and extras. Name the HQC parameter set in §7.1.2 and §7.3.

### F-3. Medium. The §6.4 sensitivity sentence is from an older matrix

§6.4 first says hidden 77.2 against public 76.7. The next sensitivity sentence says moving FS3 "from 4 to 9.5" moves hidden "from 77.1 to 77.4" and public "from 77.1 to 76.3".

FS3 in §4.2 is 6.5, and the note says it was 9.5. The weight 4 does not appear. The baseline 77.1 matches neither §6.3 nor the sentence above it. Re-run the sentence on the current weights or delete it. The same section's fragmentation line (public falls to 76.1, then 75.7, at "FS6 2.5, FS29 2" and "FS6 2, FS29 1.5") points the right way and cannot be reproduced from §4.2, where FS6 is 9 and FS29 is 8. Label those as unscored illustrations or show the arithmetic.

### F-4. Medium. The FC15 exemption is open, and the score table already punished the same move

FC15 is "two independent families on security-critical functions", weight 9, with the parenthetical "hash-only spend exempt, open" (§4.3, §3, §12.4). The spend is the function that moves value. §6.5 tells the reader to avoid candidate F's habit of "treating FC15 as optional".

The exemption may be the right call if a hash-only spend is one family by construction and the KEM layer carries the second family. The paper never makes that argument. Until it does, a reader cannot tell an accepted exception from a hole in the highest-weight constraint. This is a writing and scoring gap. It is not, by itself, a reason to add a second spend family.

### F-5. Low–medium. "2031" is not a height, and the pull-forward rule has no procedure

§3, §8.2, §11 phase 5, and FS25 all say 2031. The only number is "about 1.07 million blocks from 2026-12-05 at 720 blocks/day".

That count is early, not late, in the year:

| Date | Days after 2026-12-05 | Blocks at 720/day |
|---|---|---|
| 2030-12-30 | 1,486 | 1,069,920 |
| 2031-01-01 | 1,488 | 1,071,360 |
| 2031-12-31 | 1,852 | 1,333,440 |

"About 1.07 million" is the last days of 2030 or the first days of 2031. It is not a generic point inside 2031. Qwen's figure of ~1.81 million blocks for 2031-12-31 is not usable; the count is ~1.33 million.

§8.2 lets governance pull that date forward if "quantum milestones arrive". FS18 asks for a bounded window and advance notice (weight 7). FC12 assigns the pull-forward. No section says who decides, which milestone counts, or how long the notice is. That is the same hole as F-1's response plan. One short rule closes both.

### F-6. Low–medium. Say whether FC18 is met

FC18, "migration shall preserve anonymity", weight 9.5, is mitigated by batching, delay, and not linking change (§8.5, §10.2). §8.4 then lists three leftovers: thin denominations, retroactive exposure of legacy rings after a quantum break "whatever we do", and seed recovery from a published address. The first can be reduced. The other two are properties of migrating this chain.

The L-plan FC column (74.9 hidden, 77.6 public) does not say how FC18 was scored. State "partial, and the structural leftovers are accepted" or do not leave the weight looking like a pass.

### F-7. Low. The 3,000-byte hash-based vote is not an SLH-DSA size

§9: hash-based signatures "about 3,000 bytes against 96 for BLS", hence ~3.9 GB/year for five votes per block. The 3.9 GB arithmetic is right for a 3,000-byte payload (recomputed 3.94 GB/year; about four times 0.9 GB/year). BLS at 96 bytes is the usual compressed BLS12-381 G2 signature, not a claim about Decred.

NIST SLH-DSA-SHA2-128s, the smallest standardized hash-based signature at level 1, is 7,856 bytes. Five such votes are about 10.3 GB/year. ML-DSA-65 is 3,309 bytes and is a lattice signature, which §3 has already treated as a weak sole family. If the 3,000-byte figure is a specific scheme, name it. The PoS rejection does not depend on it: a larger signature makes the data argument stronger. Decred's 5 votes per block and 89 percent staker subsidy were accepted by both earlier reviews; this pass did not re-fetch those two Decred pages.

### F-8. Low. Three §5 wordings to tighten, not design errors

- **Not-read list.** §5 states mnemonic, deposit, ring, and message facts and then says that code was not read. Ink checked those areas and reports they match. This pass re-checked the key image, the one-time derivation, mixin 5, and the 120-second target; those match. Replace the list with what was read and what was taken from the maintainers.
- **One-time keys.** §5 says they are "derived from the view key and the spend public key". In `derive_public_key` the output key is the spend public key plus `Hs(derivation, index)·G`. The derivation is from the transaction key and the view **public** key. The sentence drops the transaction key and the index. It is not the reverse of the code.
- **Denomination.** A ring is built from outputs of the same decomposed amount, at least `MINIMUM_MIXIN` of 5. §7.2's powers-of-ten set is a proposal, and the paper already says the live denomination count is unverified. One clause in §5, "exact decomposed amount, not a coarser class", stops a reader from merging the two.

### F-9. Low. Scoring and housekeeping the paper already half-owns

- §6.3 rows "E after adopting B's ideas" and "L, documented only (hidden amounts)" are the same six numbers (73.8, 100, 69.6, 77.9, 51.8, 69.9). Say that this identity is intended, or re-score the row.
- §9's 77.4 → 75.6 hybrid result is labeled "earlier matrix" and does not match L-plan 77.2. Attach the matrix revision or re-run it. The PoS decision does not rest on the 0.2 difference.
- §1 says the matrix "does not separate" public and hidden amounts. §6.3 separates them by 0.5 and §6.4 calls that gap noise. The decision (still open, waiting on per-denomination counts) matches. The summary sentence should say the gap is inside noise.
- §12.6 asks about FS10 and FS11 "under the Tier C cap of 4". They are 2.5 and 2. Ask whether the cap, the weights, or the tier is the question.
- The licence block states a certified ISO 9001 auditor and leaves the body, certificate number, and date blank. §12.8 already lists this. Do not circulate the certificate sentence as evidence until it is filled. CC BY-NC-SA on a plan whose audience includes exchanges (§2) is a distribution choice, not a technical defect. The paper already says ideas are not the copyrighted part.

---

## 5. What both reviews got right, and this pass did not reopen

- Plan L is the same design from §1 through §7.1, §8.1, and §11. PoS is ruled out with reasons that survive a larger signature (§9). A hash-only KEM is rejected in §3, §6.2 row F, and §6.5.
- §11 gates on measurement, audit, a mainnet vote, and governance. That order is the right response to unaudited proof sizes and to a single rater.
- Aggregation ratios on the paper's own cells: 257/75 = 3.43×, 1,287/137 = 9.39×, 5,148/372 = 13.84×. The text's "3.4x, 9x, 14x" matches those cells. Ink wrote the first ratio upside down as "75/257 = 3.43×"; the value is right, the fraction as written is not.
- History "about 7 GB over 8 years (0.9 GB per year)" is 7/8 = 0.875. Fine as "about 0.9".
- Key image, 25-word spend secret, view seed from the spend secret, cn-gpu from major version 8, and public decomposed amounts were accepted from ink's code pass plus the spot checks in §2.
- ML-KEM-768 public key 1,184 bytes matches FIPS 203. The circuit-survey counts (141 findings, 99 in circuits, 95 under-constrained) were accepted from ink and not re-fetched here.
- §6.2 headline scores (A 52.0, B 68.3, C 50.8, D 59.1, E 70.0, F 57.8) match the later shortlist where the same candidate reappears. The L-plan pair 77.2 / 76.7 is stable across §6.3 and the first sentence of §6.4.
- Genoryn 92 KB, TL 28 KB and 45 KB, "no audited PQ privacy scheme", Zcash Epoch "expected early 2027", and the 9-to-12-month estimate are not facts this review established. The paper already marks the sizes and the schedule estimate as unverified (§7.3, §10.4, §13). Phase 1 has no fallback if Epoch slips or is irrelevant. That is F-4's neighbor: add a fallback benchmark, or stop calling Epoch data a gate.

---

## 6. Questions that still change the draft

1. For a break in, say, 2028: who races for unmigrated one-time keys, what share of supply is still legacy, and what does the stranded-funds rule do with coins the attacker spends first? (§8.3, §10.2, FS23)
2. Which column and which tx rate is each §7.3 target supposed to survive? Does "about 10 times history" apply to the aggregated chain or the pruned chain?
3. Is the HQC parameter set HQC-128? Please show the 5.9 KB as a sum of named lengths.
4. Replace the FS3 sentence. Was the weight ever 4, or is that sentence leftover from before 0.10?
5. Is the identical §6.3 row intentional?
6. What is the sunset height, who can pull it forward, on what milestone, and with what notice?
7. Is FC15's hash-only spend exemption accepted because the spend is one family and the KEM is two, or is it still open because the argument is missing?
8. If Zcash Epoch slips past early 2027 or does not measure this circuit, what is the phase 1 benchmark instead?

---

## 7. Conclusion

Keep Plan L. Do not add proof of stake, and do not replace the hash-based spend to satisfy a misreading of the seed proof.

Before this document gates §11, fix the break-before-sunset contingency (F-1), make the size targets describe a real column and rate (F-2), and delete or recompute the stale sensitivity sentence (F-3). Write the FC15 argument (F-4) and the sunset procedure (F-5) in the same pass. The rest is labeling.

The honest parts of the draft — §13, the open-decision list, the amount-mode trade-offs, and the gates — are why the reviews could check it at all. Leave them in place.

---

## Documentation impact

- Docs updated: `docs/pq/review-final.md` (this review).
- Docs reviewed but unchanged: CCX-PQ-002, CCX-PQ-001 (cited by the earlier reviews, not re-litigated), `review-qwen.md`, `review-ink-1.md`, `review-ink-2.md`, `review-ink-3.md`.
- The plan text was not edited. Stale numbers and the missing contingency belong in the author's next revision, not in a silent edit by the reviewer.
- Planning impact: no roadmap, decision, or strategy document was changed. This review does not adopt or reject a migration phase. Strategy shift: no.
