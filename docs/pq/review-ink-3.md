# Review of CCX-PQ-002 — THE CONCEAL NETWORK PLAN for POST-QUANTUM

| Field | Value |
|---|---|
| Part | 3 of 3 — consolidated findings, companion comparison, questions, conclusion |
| Companion | `review-ink-1.md` (part 1), `review-ink-2.md` (part 2), `review-qwen.md` (background/comparison only) |
| Date | 2026-12-09 |
| Note | Original document **not modified**. |

---

## 1. Consolidated findings (severity-tagged)

Tag legend: **[CODE]** verified against the repo · **[ARITH]** arithmetic/consistency · **[EXT]** external-source checked · **[UNVER]** unverifiable from this review · **[DESIGN]** design/reasoning concern.

| # | Severity | Finding | § | Tag |
|---|---|---|---|---|
| R1 | Medium | §5's "Not read" list contradicts the §5 bullets — the sections it calls unread (mnemonic encoding, wallet deposit flow, ring-signature code, message-encryption code) are all readable and were verified in this repo. Either stale or ambiguous; must be clarified so "not read" cannot be misread as "unverified". | §5 | [CODE] |
| R2 | Low | §5 paraphrases one-time-key derivation backwards — code derives the one-time key from the *view public key, tx key and output index*, bound to the spend public key via `derive_public_key(...)`. spirit right, letter wrong. | §5 | [CODE] |
| R3 | Medium | "Ring built from other outputs of the same denomination" is subtly stronger than the code: mixin selection is amount-keyed (exact decomposed amount), requiring MINIMUM_MIXIN = 5 per amount; there is no coarse denomination class. §7.2's proposed coarse "powers of ten" is a design change, not a present fact — §5 should not read as confirming coarse grouping today. | §5, §7.2 | [CODE] |
| R4 | Medium | Deposit transparency is stronger than stated: the "reference an output index" is a structural index into plain EC keys in the deposit output (not a stealth index). §8.1/§8.4 must not assume a stealth index in the new design. Strengthens §5's "deposits are transparent" claim, but the mechanism stated in §8.1 differs from today's mechanism. | §5, §8.1, §8.4 | [CODE] |
| R5 | Medium | Archival per-transaction figures (257 / 1,287 / 5,148 GB) are ~6.1% higher than re-computation (242 / 1,210 / 4,839 GB), uniformly — likely a systematic assumption slip, not rounding. Pruned and aggregated figures check out. | §7.3 | [ARITH] |
| R6 | Medium | §7.3's proposed targets are not met by the table itself: archival ≤ 1 TB at 10 tx/block requires block-aggregation (137 GB); per-tx = 1,287 GB fails. Pruned ≤ 50 GB at year 5 fails at 10 tx/block (78 GB) and 40 tx/block (313 GB); met only at 2 tx/block (16 GB). The target needs a tx-rate qualifier or the model needs closing. | §7.3 | [ARITH] |
| R7 | Medium | §6.3 rows "E after adopting B's ideas" and "L, documented only (hidden amounts)" are identical (73.8 / 100 / 69.6 / 77.9 / 51.8 / 69.9). One is a copy-paste or an accidental duplicate. | §6.3 | [ARITH] |
| R8 | Medium | §6.4's FS3 sensitivity statement is stale: "from 4 to 9.5" (FS3 was 6.5, "was 9.5"; the figure 4 appears nowhere in the doc) and baselines 77.1 match neither §6.3 (77.2) nor §6.4's own opening (77.2). The "77.4 → 76.3" figures cannot be reproduced. | §6.4, §4.2 | [ARITH] |
| R9 | Low–Medium | §9 quotes "earlier matrix" scores (L-plan 77.4 → 75.6 with hybrid; FS31 weighted 5 to 9.5). Current L-plan is 77.2 (§6.3). Mixing scoring generations inside one document weakens traceability (§13's traceability posture is undercut here). | §9 | [ARITH] |
| R10 | Low–Medium | Sunset is labelled only "2031" — never pinned to a date or height (~1.07M blocks from 2026-12-05 ≈ 2031-01-01, but not stated). Governance may pull forward without bounding who decides, on what milestone, with what notice (FS18, FS23, FC12). | §3, §8.2, §8.3, §11 phase 5, §10.2 | [ARITH] + [DESIGN] |
| R11 | Low | §10.3's "57× faster than history even at 2 tx/block" is the unmitigated per-tx case; with the mandatory aggregation mitigation, growth at 2 tx/block is ~17× (75 GB/5 yr). The §10.3 sentence should carry its case or quote the aggregated figure. | §7.3, §10.3 | [ARITH] |
| R12 | Medium | Evidence gaps: HQC-128 raw key size unverified (§7.1.2/§10.3 lean on it); Zcash Epoch "expected early 2027" timeline unverified (§10.4, §11 phase 1); "no audited PQ privacy scheme exists" (§10.1) unverified; BLS "96 bytes" comparison (§9) unverified; Genoryn 92 KB and TL 28 KB / 45 KB figures unmeasured (§7.3); "~9–12 months" team capacity (§10.4) unverified. | §7.3, §10.1, §10.4, §9 | [EXT]/[UNVER] |
| R13 | Low | §6.4 fragmentation deltas (76.7→76.1; 76.7→75.7) are internally direction-consistent but unverifiable and unexplained (FS6 2.5 / FS29 2 / FS6 2, FS29 1.5 appear nowhere in the weights table). Read as a design-level annotation, not a computation. "The deciding data is the number of outputs per denomination on the chain today (not yet obtained)" is the honest flag and rightly placed. | §6.4, §12.1 | [ARITH] |
| R14 | Medium | Seed-proof route is acknowledged but not reconciled: §8.4 concedes published-address seed recovery, §10.2 concedes EC may break before 2031 and that the seed proof includes one Ed25519 scalar multiplication — the Ed25519 primitive is exactly the one a break invalidates, and exposed-address wallets can't use the seed proof at all (§10.2). The stranded-funds policy (FS23, §8.3 step 5) may become the default outcome, not the exception. | §8.4, §10.2, §8.3, §4.3 FC18 | [DESIGN]/[UNVER] |
| R15 | Low | Licence statement: ISO 9001 certification body, certificate number and date are placeholders; rights holder "[to be confirmed in writing]" (header comment, §12.8); commercial-licence contact "[to be completed]"; auditor certification "[to be completed by the author]". Blank at circulation time; §12.8 lists it as open. | §licence block, §12.8 | [ARITH]/[DESIGN] |
| R16 | Low | §12.6 asks about FS10/FS11 weights under the Tier C cap of 4 — both are already below the cap (FS10 = 2.5, FS11 = 2). What is open (raising, re-scoring, or doubting the cap) is not stated. | §12.6, §4.2 | [ARITH] |
| R17 | Low | §1 says the matrix "does not separate the two" (amount modes) while §6.3 scores them separately (77.2 vs 76.7) and §6.4 runs a full two-column comparison. The intended meaning ("gap within noise") is correct, but the summary wording overstates. | §1, §6.3, §6.4 | [ARITH] |
| R18 | Low | PoW "2-minute blocks" (§3, §7.1.4, §8.1) is doc-only — not independently verified in this repo. 2-minute block time is also inconsistent with 721-720 blocks/day arithmetic if the real cadence is 1440 blocks/day, which the sunset arithmetic (720 blocks/day) contradicts. Worth stating the configured cadence explicitly. | §3, §7.1.4, §8.1 | [UNVER] |

### 1.1 What is fine (recorded so the maintainer does not re-verify)

- §5 code facts: view seed = Keccak(spend secret) ✓; 25-word seed = one 256-bit spend secret ✓; key image = x·Hp(P) ✓; one-time-key derivation structurally ✓; deposits use derived one-time keys ✓; messages EC-based ✓; cn-gpu ≥ v8 ✓; amounts decomposed into denominations ✓.
- §7.3 aggregated and pruned figures ✓ (75 / 137 / 372 GB; 16 / 78 / 313 GB).
- Aggregation ratios ✓ (3.43× / 9.39× / 13.84×).
- Sunset arithmetic ✓ (1,071,360 blocks ≈ 2031-01-01).
- §9's 3.94 GB/yr and "four times" ✓ (4.4× vs 0.875 GB/yr).
- §9's Decred figures ✓ (5 votes/block; 17.8% per vote × 5 = 89%).
- ML-KEM-768 = 1,184 bytes ✓; zksecurity 141 / 99 / 95 ✓.
- §6.2/§6.3/§6.4 headline values internally consistent (77.2 / 76.7 / 68.3 / 70.0 / 0.5 gap).
- §7.3's "7 GB / 8 yr (0.9 GB/yr)" ✓ internally consistent.
- §10.3's 57× figure ✓ against the doc's own table (55× against re-computation).
- §11 phase gates (benchmark → audit → mainnet vote → governance sunset) ✓ consistent with §3 and the "not locked" status (header).

---

## 2. Comparison with `review-qwen.md` (companion review)

`review-qwen.md` is a thorough independent review: full read, arithmetic re-checks, F1–F14 findings, arithmetic verification list, questions, conclusion. This review does not copy it verbatim; the comparison below summarizes qwen's findings in substance and records divergences.

| qwen finding | This review | Agreement |
|---|---|---|
| F1 — §6.4 FS3 sensitivity baselines stale (77.1 vs 77.2/76.7; "from 4") | R8 | **Same finding, both confirmed** |
| F2 — §9 "earlier matrix" 77.4 vs current 77.2 | R9 | **Same finding, both confirmed** |
| F3 — pruned target 50 GB fails at 10 tx/block (78 GB) and 40 tx/block (313 GB) | R6 | **Same finding, both confirmed** |
| F4 — §1 "matrix does not separate" vs §6.3 separate scores | R17 | **Same finding, both confirmed** |
| F5 — §12.6 open question unclear | R16 | **Same finding, both confirmed** |
| F6 — sunset date never pinned | R10 | **Same finding, both confirmed** |
| F7 — seed-proof route vs early EC break unreconciled | R14 | **Same finding, both confirmed**; my review adds the code-level nuance that exposed-address wallets cannot use seed proofs at all (§10.2) |
| F8 — FC15 exemption argument unclear | (not in my quantitative parts; noted in §3) | **Same finding, both confirmed**; §3/§6.2 row F/§6.5 row F all carry it |
| F9 — Plan L winning margin (0.5) inside noise band (§6.4) | (not in my parts; R7/R8 cover the same family) | **Same finding, both confirmed** |
| F10 — external dependencies unowned/unmeasured | R12 | **Same finding, both confirmed** |
| F11 — size-model inputs unaudited third-party claims | R12 + R5 | **Same finding, both confirmed** |
| F12 — governance pull-forward trades user protection | R10 | **Same finding, both confirmed** |
| F13 — FC18 partially engineered | R14 (with the seed-proof nuance) | **Same family, both confirmed** |
| F14 — licence gaps | R15 | **Same finding, both confirmed** |

**Where this review adds:** code-level verification of §5 (the parts of qwen the review does not cover) — R1/R2/R3/R4 — plus a precise account of the deposit-index transparency (structural, not stealth) and the PoW block-time ambiguity (R18). This review's R5 (the ~6.1% uniform archival gap) is a quantitative detail qwen's F11 notes only as "unverified" — here it is confirmed as arithmetic overshoot, not simply "unverified".

**Where this review differs:** qwen F4 is stated as "low" severity; I carry the same issue as R17 at low severity (no disagreement). qwen's F13 and R14 are the same concern but qwen's phrasing stops at the anonymity claims; R14 adds the seed-proof/Ed25519/stranded-funds interaction.

---

## 3. Questions for the maintainer / author

1. **(§6.4, §4.2)** FS3's recorded history is "was 9.5" and its current weight is 6.5 — the sensitivity statement says "from 4 to 9.5". Was FS3 ever 4? If not, what is the correct sensitivity sentence, and what are the correct baselines (77.1 vs the current 77.2)?
2. **(§7.3)** Does the pruned target of 50 GB at year 5 apply at 10 tx/block? The table shows 78 GB. If the target applies at 2 tx/block only, say so; if at 10, the model or the target must change.
3. **(§7.3, §10.3)** Will the ~6.1% uniform archival overshoot (257 vs 242; 1,287 vs 1,210; 5,148 vs 4,839) be re-derived with an explicit assumption set (KB vs KiB, years vs days, roundings) so the model is auditable?
4. **(§10.2, §8.3, §8.4, §10.4)** For the early-EC-break scenario: what is the recovery path for unmigrated outputs? What share of supply is expected to be stranded, and is the stranded-funds policy (FS23) drafted anywhere?
5. **(§3, §8.2, §8.3)** What is the exact governance sunset height/date? Who decides, on what milestone definition, and with what notice period? Is 2031-01-01 intended, or a specific height?
6. **(§10.2)** What is the measured cost of the Ed25519-component seed proof, and is it implementable against the broken primitive? Is the stranded-funds policy drafted?
7. **(§7.1.2, §10.3, §7.3)** HQC-128's raw public key/ciphertext size is not stated or verified — please publish it (and the retained-per-tx figure's decomposition).
8. **(§6.4, §11 phase 0)** What is the expected timeline for per-denomination output counts, and is it the gating datum for open decision 1?
9. **(§12.6)** What exactly is open about FS10/FS11 — the cap, the weights, or the tier placement?
10. **(§12.4)** What is the precise argument for the FC15 spend-layer exemption, and is it as stated ("open") or settled?
11. **(§10.4)** If Zcash Epoch results slip past early 2027, does phase 1 of the roadmap block? Is there a fallback benchmark?
12. **(§11 phase 1, §11 phase 3)** What is the plan's response to "no audited PQ privacy scheme exists" — does the document accept the gap, and how does it gate the audit?
13. **(§12.8, licence statement)** Rights holder, commercial-licence contact and auditor certification details — are they filled in before circulation, or is circulation intended with placeholders?
14. **(§1, §6.3)** Should §1's "the matrix does not separate the two" be reworded to "the gap is within noise"?

---

## 4. Conclusion

CCX-PQ-002 v0.10 is a coherent, unusually honest draft whose architectural direction (Plan L: hash-based STARK pool, multi-family KEM, versioned suites, aggregated proofs, gated migration with a 2031 sunset — §1, §7.1) follows defensibly from its stated constraints (§4.3) and its current-chain facts (§5). It is **not yet ready to serve as the gating input for §11** because of:

- the unreconciled seed-proof route vs early EC break (R14) — the document acknowledges both facts (§8.4, §10.2) but never connects them to the stranded-funds policy (FS23, §8.3 step 5);
- the self-contradicted pruned-size target (R6) — the headline target fails in the doc's own mid-case;
- the stale sensitivity numbers and duplicate rows (R7, R8, R9) — the §6.3/§6.4 sensitivity statements carry pre-0.10 values;
- the unmeasured size-model inputs (R12) — all three archival figures and the targets inherit third-party unverified claims.

Fixing R7–R9, R11, R16, R17 is editorial and cheap. R6, R8, R10, R12 require analysis or measurement the document itself has not yet done. R14 requires the maintainer to state a contingency with a supply-share estimate. The roadmap's own gate structure (§11) already implies the right order of work — measurement first, specification second — and this review found no evidence that the plan should be re-architected, only that its numbers and contingencies need tightening before decisions are locked.

The document's honest posture (§13 limitations, §6.2 self-scoring flag, §5 not-read list, §5 code verification caveats, §11 phase gates) is the strongest part of the plan. It should be kept.

---

## 5. Doc-update statement (per AGENTS.md)

**No documentation update required to the existing docs.** The original document `02_CCX-PQ-002_the_Conceal_Network_Plan_for_Post-Quantum.md` was not modified — its findings (stale baselines, unverified inputs, unmeasured size model) are the maintainer's to fix through the ordinary revision-history process (§ header table revision history), not this reviewer's to edit silently. No existing doc covers the review findings beyond what is already in `docs/pq/review-qwen.md` (unchanged, background) and the new `review-ink-*.md` files, which are the only documentation artifacts created for this task. The companion `review-qwen.md` was not overwritten or copied verbatim.

*No part of the original document was modified in the course of this review.*
