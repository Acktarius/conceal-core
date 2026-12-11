 Review of CCX-PQ-002 — THE CONCEAL NETWORK PLAN for POST-QUANTUM

| Field | Value |
|---|---|
| Reviewed document | `02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md`, v0.10 draft, dated 2026-12-05 (§ header table) |
| Companion document | `01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md`, v0.10, same date (CCX-PQ-002 is declared an annex to CCX-PQ-001, § header table) |
| Reviewer | OpenCode agent (automated read-through) |
| Review date | 2026-12-09 |
| Method | Full read of CCX-PQ-002 (all 14 sections plus licence statement); spot cross-check against CCX-PQ-001; independent arithmetic re-checks of the size model (§7.3) and score/sensitivity figures (§6.3, §6.4, §9). Original document not modified. |

All citations below refer to numbered sections of CCX-PQ-002 unless marked "PQ-001".

---

## 1. Overall assessment

The document is a well-structured draft: it states a tabula-rasa starting assumption (§3), records decisions with weights (§3, §4), scores six candidates (§6.2), shortlists and merges two designs into Plan L (§6.3), maps the migration element-by-element (§8.1), rules out PoS with reasons (§9), lists challenges and mitigations (§10), gates a roadmap (§11), and — unusually for a design doc of this kind — publishes its own limitations (§13) and open decisions (§12). The internal logic is mostly traceable, and several quantitative claims re-compute correctly (see §5 of this review).

The main weaknesses are: (a) a set of small internal numeric inconsistencies in the sensitivity and PoS sections (§6.4, §9); (b) a size target (§7.3) that the document's own model contradicts at 10 tx/block; (c) an unreconciled tension between the seed-proof migration route and an early EC break (§10.2 vs §8.2/§10.4); (d) heavy dependence on unmeasured, self-reported or news-sourced figures (§7.3, §6.5, §13, §14); and (e) scoring that is single-rater with acknowledged self-bias, where the winning plan's margin is inside the document's own stated noise band (§6.2, §6.3, §6.4, §13). None of these are fatal for a 0.10 draft; all are fixable before the document is used as a gating input for the roadmap in §11.

---

## 2. Strengths

1. **Honest epistemics.** The document repeatedly separates fact from judgement: single-rater, design-level scores with self-scoring bias flagged for candidate B (§6.2), self-reported Genoryn and TL figures flagged (§6.5, §7.3, §13), code areas "not read" listed explicitly (§5), and explorer claims attributed to maintainer description with the page itself unverified (§13). The limitations section (§13) is the strongest part of the document from a review standpoint.
2. **Gated roadmap.** Phase gates tie each step to evidence rather than dates: benchmark gates on measured proof size and Zcash Epoch data (§11, phases 1–2), audit gate before mainnet (§11, phase 3), governance gate for sunset (§11, phase 5). This matches the "not locked" status declared in the header (§ header table) and PQ-001 §7.
3. **Migration is treated as a first-class design problem.** Element-by-element mapping (§8.1), era model with a public supply invariant (§8.2), user flow (§8.3), and an explicit observer analysis of what entry transactions leak (§8.4). The residual risks in §8.4 (thin-denomination singling-out, retroactive ring exposure, published-address seed recovery) are stated plainly rather than papered over.
4. **Negative results recorded.** PoS is ruled out with a reasons table and a matrix effect (§9); the "hash-only KEM is not realisable" finding (§3, §6.2 row F) is carried through consistently.
5. **Circuit-soundness posture.** The mitigations in §10.1 (fixed-shape circuit on an audited STARK stack, differential/tampered-witness tests, two independent audits, staged launch with value caps, public pool counters, circuit breaker per FC12) are concrete and map to named constraints elsewhere (§4.3).
6. **Amount-mode analysis is genuinely two-sided.** §6.4 lists real trade-offs in both directions (auditability and silent-inflation detectability favour public amounts; anonymity-set breadth and bootstrap favour hidden), and correctly identifies the missing deciding datum — outputs per denomination on the live chain (§6.4, §12.1).

---

## 3. Findings — internal inconsistencies

### F1. §6.4 sensitivity numbers do not reconcile with §6.3 or with §4.2 (severity: medium)

- §6.4 opens with "L-plan hidden 77.2 against public 76.7", consistent with §6.3. Two sentences later the same section says "Moving FS3's weight **from 4** to 9.5 changes L-plan hidden **from 77.1** to 77.4 and public **from 77.1** to 76.3."
- Two problems: (a) FS3's current weight is 6.5, and its previous weight is recorded as 9.5, not 4 (§4.2, Tier B table: "FS3 … was 9.5" — the figure "4" appears nowhere else in the document); (b) the baselines 77.1/77.1 match neither §6.3 (77.2/76.7) nor the first sentence of §6.4 itself. One of these number sets is stale; the sentence should be re-derived from the current matrix.

### F2. §9 quotes matrix scores from an "earlier matrix" that differ from the current one (severity: low–medium)

- §9 states "L-plan fell from 77.4 to 75.6 with a hybrid" but explicitly attributes this to the "earlier matrix". The current matrix gives L-plan hidden 77.2 (§6.3). Mixing two scoring generations inside one document weakens traceability (§13's stated ISO-9001-style traceability principle is undercut here, see also the licence statement's "traceability" claim). The hybrid-vs-Plan-L comparison should be re-run on the current matrix, or the earlier-matrix numbers should be labelled with their matrix version.

### F3. §7.3's pruned-node target is contradicted by §7.3's own table (severity: medium)

- The proposed target is "pruned node at most 50 GB at year 5" (§7.3; also PQ-001 §6 criterion 3, which likewise says 50 GB without a tx-rate qualifier). The table in the same section shows pruned size of **78 GB** at 10 tx/block (and 313 GB at 40 tx/block). The target is met only at 2 tx/block (16 GB). Either the target needs a tx-rate qualifier (e.g., "at ≤2 tx/block"), the mitigations in §7.3 need to close the gap, or FC17's proposed weight of 9.5 (§4.3) is not actually satisfied by the model. As written, the document's headline feasibility target fails in its own mid-case.

### F4. §1 says the matrix "does not separate" the amount modes, but §6.3/§6.4 score them separately (severity: low)

- §1 (executive summary): "the matrix does not separate the two, so the choice awaits per-denomination data." §6.3 nonetheless produces distinct scores (77.2 vs 76.7) and §6.4 runs a full two-column comparison. The intended meaning is presumably "the gap is within noise" (§6.4 says exactly this), but the executive summary wording overstates it and could mislead a reader who skips §6.4.

### F5. §12.6's open question is unclear given §4.2 (severity: low)

- §12.6 asks about "Weights of FS10 and FS11 under the Tier C cap of 4", but both are already below the cap (FS10 = 2.5, FS11 = 2, §4.2 Tier C table). It is not stated whether the question is about raising them, re-scoring them, or whether the cap itself is in doubt. The open-decision list should state the actual ambiguity.

### F6. Sunset block arithmetic in §3 depends on an unstated exact date (severity: low)

- §3 gives the 2031 sunset as "about 1.07 million blocks from 2026-12-05 at 720 blocks/day". 1.07M blocks ≈ 1,486 days ≈ 4.07 years, which corresponds to a sunset around **2031-01-01**, not to any point in late 2031 (a 2031-12-31 sunset would be ≈1.81M blocks; even 2030-12-05 would be ≈1.05M). The number is plausible but the target date is never pinned down anywhere in §3, §8.2 (era 3) or §11 (phase 5), all of which say only "2031". Since governance may "pull the date forward" (§8.2, §10.2), an explicit target height/date should be recorded.

---

## 4. Findings — design and reasoning concerns

### F7. Seed-proof route vs. early EC break is acknowledged but not reconciled (severity: high)

- §10.2 concedes "EC may break before 2031" and §10.4 lists "possibility of EC breaking before 2031" as a cross-cutting risk. Yet the post-sunset recovery path (§8.2 era 3, §8.3 step 5) requires a "hash-based zero-knowledge proof of the seed derivation including one Ed25519 scalar multiplication" (§10.2). If discrete logarithms on the legacy curve are solvable, then (a) the Ed25519 component of that derivation proof is exactly the broken primitive, and (b) §8.4's own warning applies — "a user whose address was published can have the seed recovered by a quantum attacker" — making the seed proof useless for precisely the users most at risk. The document states both facts (§8.4, §10.2) but never connects them: the stranded-funds policy (FS23, §4.2; §8.3 step 5) may become the *default* outcome rather than the exception if a break precedes migration. This deserves an explicit contingency analysis (e.g., what fraction of supply is recoverable under which break scenario), not just a passing mention.

### F8. FC15 exemption for the spend layer needs a clearer argument (severity: medium)

- FC15 is defined as "Two independent families on security-critical functions" (§4.3, weight 9), yet §3 and §12.4 leave open an exemption for the hash-only spend layer — the single most security-critical function in the design. The implicit argument (the spend layer is hash-only, so *some* security-critical function is single-family, but the KEM layer is multi-family) is never spelled out. A reader cannot tell whether the exemption is considered acceptable *because* hash-only is itself family-independent, or whether FC15 is simply being relaxed where it matters most. Given that candidate F was downgraded partly for "treating FC15 as optional" (§6.5, row F), the same standard should be applied explicitly here.

### F9. The winning margin of Plan L is inside the document's own noise band (severity: medium)

- §6.2 flags scores as "single-rater, design-level judgements" with "self-scoring bias … to B". §6.4 calls the 0.5-point hidden-vs-public gap "within noise". The top-line result — L-plan 77.2/76.7 vs E 70.0 and B 68.3 (§6.3) — rests on the same scoring apparatus. The document is candid about this (§13), and the *architectural* convergence argument in §6.3 ("B and E are one architecture … once each absorbs the other's ideas they converge") is more convincing than the scores. Recommendation: present §6.3 as a tie-breaker aid, not as evidence of superiority, and prioritise the measurement gates in §11 phase 1 over further re-scoring.

### F10. Key external dependencies are unowned and unmeasured (severity: medium)

- Zcash Epoch results "expected early 2027 are a gating input" (§10.4; §11 phase 1 gate) — an external team's timeline is now on this project's critical path, with no fallback stated if Epoch slips or disappoints.
- The FC14 premise ("structured lattice alone is treated as at risk", §4.3) rests on a theoretical attack reported via news coverage (§14, lattice-attack links; PQ-001 §1 dates it 30 Nov 2026 and notes independent reviews call it impractical at real parameters). The plan's central architectural choice — multi-family KEM, hash-based spend — is therefore sensitive to a fast-moving external dispute that the document resolves by assumption rather than by measurement.
- On-device proving "is unproven for Conceal" (§10.3), and mobile prover benchmarks are listed only as a mitigation (§10.3) and phase-1 item (§11), with no budget or feasibility bound anywhere.
- Team capacity: "an unvalidated estimate of 9 to 12 months appears in plan K" (§10.4). No cost, audit-budget, or hardware-wallet (FC3, §4.3) analysis exists in the document.

### F11. Size model inputs are unaudited third-party claims propagated into targets (severity: medium)

- The §7.3 chain-size model uses: 92 KB per-tx proof ("Genoryn claim, hidden amounts"), 28 KB (TL estimate), 45 KB aggregated block proof ("TL figure"), and ~5.9 KB retained per tx. §13 and §6.5 both flag these as self-reported/unverified; §6.5 even lists "unverified size estimates" as something to *avoid* from E, while §7.3 uses them anyway. The model is internally consistent (see §5 below), but its outputs — including the 1 TB / 50 GB targets (§7.3) and the "57 times faster" growth claim (§10.3) — inherit that uncertainty. The document correctly gates this on measurement (§11 phase 1: "size model validation"), so the fix is sequencing, not analysis.

### F12. Governance pull-forward trades user protection for security (severity: low–medium)

- §8.2 era 3 and §10.2 allow governance to pull the 2031 sunset forward "if quantum milestones arrive". But pulling forward shortens the migration window (FS18, §4.2) and increases stranded funds (FS23, §4.2; §8.3 step 5) exactly when users are most motivated to migrate and least prepared. The document does not discuss who decides, on what milestone definition, or with what notice period — a governance gap worth a paragraph, since FC12 (circuit breaker, §4.3) assigns this power without bounding it.

### F13. Anonymity claim FC18 is only partially engineered (severity: low–medium)

- FC18 ("Migration shall preserve anonymity", weight 9.5, §4.3) is mitigated by batching, random delay, and no change-linking (§8.5, §10.2), but §8.4 concedes three residual leaks: thin-denomination singling-out of early migrators, retroactive exposure of legacy rings after any quantum break, and published-address seed recovery. The first is addressable with the §8.5 mitigations; the second and third are structural. The document should state explicitly whether FC18 is considered "satisfied to the extent possible" or "not satisfied", because §6.3's FC score of 74.9–77.6 for L-plan does not say.

### F14. Licence and rights-holder gaps are operationally relevant (severity: low)

- The rights holder is "[to be confirmed in writing]" (header comment; §12.8), the commercial-licence contact is "[to be completed]" (licence statement), and auditor certification details are incomplete (licence statement; §12.8). Separately, CC BY-NC-SA on a protocol plan (§ header, licence statement) may deter exchanges and partners — the very audience listed in §2 — from reusing the analysis, though the document itself acknowledges the copyright scope limit (text vs ideas, licence statement). Flagged because §12.8 already lists it as open; noted here for completeness.

---

## 5. Arithmetic and cross-check verification (performed for this review)

These checks passed; recorded so the maintainer does not need to redo them:

1. **Aggregation ratios (§7.3, mitigation 1):** 257/75 ≈ 3.4×, 1,287/137 ≈ 9.4×, 5,148/372 ≈ 13.8× — consistent with the claimed "3.4x at 2 tx/block, 9x at 10, 14x at 40".
2. **Growth claim (§10.3 vs §7.3):** 257 GB / 5 yr ≈ 51.4 GB/yr vs history 0.9 GB/yr (§7.3: "about 7 GB over 8 years") ≈ 57×, matching "about 57 times faster than history even at 2 tx/block".
3. **History figure (§7.3 vs PQ-001 §1):** 7 GB / 8 yr ≈ 0.9 GB/yr — consistent across both documents.
4. **Explorer example (§4.2 FS30 vs §5):** the "40 CCX" auditability example appears identically in both places, and matches PQ-001 §1.
5. **Candidate count (§1 vs §6.2):** six candidates (A–F) in both.
6. **FS19 de-duplication (§4.2 note):** folded into FC18 (§4.3) — no double counting found elsewhere.
7. **PoW/block-time consistency:** "2 minutes, flexible" (§3) matches §7.1.4 and §8.1 ("cn-gpu PoW, 2-minute blocks … Unchanged").
8. **Sunset block count (§3):** ≈1.07M blocks corresponds to a 2031-01-01 target (see F6 for the ambiguity).

Known discrepancies found during checking are reported as F1, F2, F3, F6.

---

## 6. Questions for the maintainer / author

1. (§6.4, §4.2) Which FS3 weight history is correct — was FS3 ever 4, and what are the true baselines behind the "77.1 → 77.4 / 76.3" sensitivity sentence?
2. (§7.3) Is the 50 GB pruned target meant to apply at 10 tx/block, given the table shows 78 GB? If not, at what tx rate?
3. (§10.2, §8.2) If EC breaks in, say, 2029 before the sunset, what is the recovery path for unmigrated outputs, and what share of supply is expected to be stranded? Is the stranded-funds policy (FS23) drafted anywhere?
4. (§3, §12.4) What is the precise argument for the FC15 spend-layer exemption, and is it acceptable as-is or pending?
5. (§6.4, §11 phase 0) What is the expected timeline to obtain per-denomination output counts — it is the stated deciding datum for open decision 1 (§12.1).
6. (§9) Will the hybrid PoS comparison be re-run on the current matrix so §9 and §6.3 share one scoring generation?
7. (§10.4) If Zcash Epoch slips past early 2027, does phase 1 of the roadmap (§11) block, or is there a fallback benchmark?
8. (§12.8, licence statement) Status of the rights-holder confirmation and commercial-licence contact — the document is being circulated for review while these are blank.

---

## 7. Conclusion

CCX-PQ-002 v0.10 is a coherent, unusually self-critical draft whose architectural direction (Plan L: hash-based STARK pool, multi-family KEM, versioned suites, aggregated proofs, gated migration with a 2031 sunset — §1, §7.1) follows defensibly from its stated constraints (§4.3) and current-chain facts (§5). It is **not yet** ready to serve as the gating input for §11 because of: the unreconciled seed-proof/EC-break contingency (F7), the self-contradicted pruned-size target (F3), the stale sensitivity numbers (F1, F2), and the unmeasured size-model inputs (F11). Fixing F1–F6 is editorial; F7–F13 need analysis the document itself has not yet done. The document's own gate structure (§11) already implies the right order of work — measurement first, specification second — and this review found no evidence that the plan should be re-architected, only that its numbers and contingencies need tightening before decisions are locked.

*No part of the original document was modified in the course of this review.*
