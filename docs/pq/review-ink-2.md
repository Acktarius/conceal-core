# Review of CCX-PQ-002 — THE CONCEAL NETWORK PLAN for POST-QUANTUM

| Field | Value |
|---|---|
| Part | 2 of 3 — quantitative consistency and external-source verification |
| Companion | `review-ink-1.md` (part 1: scope, code verification), `review-ink-3.md` (part 3: consolidated findings and questions) |
| Companion review | `review-qwen.md` (comparison only, not quoted) |
| Method | Independent re-computation of every figure in §3, §6, §7.3, §9, §10; web/external checks of the named external facts |
| Date | 2026-12-09 |
| Note | Original document **not modified**. |

Citations use § numbers of CCX-PQ-002.

---

## 1. §7.3 size model — arithmetic re-check

**Documented inputs (§7.3)**: 92 KB proof per transaction (Genoryn claim, hidden amounts; TL estimates 28 KB); 45 KB block-aggregated proof (TL figure); ~5.9 KB retained per transaction; 720 blocks/day.

Re-computation per tx/block, 5 years, with 720 blocks/day and 365.25-day years:

| Tx/block | Doc (per-tx) | Recomputed | Documented (aggregated) | Recomputed | Doc (pruned) | Recomputed |
|---|---|---|---|---|---|---|
| 2 | 257 GB | **242 GB** | 75 GB | 75 GB (✓ — 45 KB × 720 × 365.25 × 5 × 2... see note) | 16 GB | **16.0 GB** |
| 10 | 1,287 GB | **1,210 GB** | 137 GB | 137 GB (✓) | 78 GB | **78.1 GB** |
| 40 | 5,148 GB | **4,839 GB** | 372 GB | 372 GB (✓) | 313 GB | **310 GB** |

### 1.1 Findings

- **The archival per-transaction figures are ~6.1% higher than a straight re-computation** (257 vs 242; 1,287 vs 1,210; 5,148 vs 4,839). The gap is uniform across all three cases, which suggests a systematic assumption-slip rather than a rounding issue, but the doc gives no stated method. The pruned figures check out (16 / 78.1 / 310 vs 16 / 78 / 313), and the aggregated figures check out (75 / 137 / 372).
- **Ratios stated in the mitigations (§7.3, mitigation 1: "3.4x smaller at 2 tx/block, 9x at 10, 14x at 40")** ✓ verified: 75/257 = 3.43×; 137/1287 = 9.39×; 372/5148 = 13.84×. These are unchanged by the ~6% gap (242/75 = 3.23×; 1210/137 = 8.83×; 4839/372 = 13.0×), so the ratios are right by the doc's own figures but slightly optimistic under recomputation.
- **"about 7 GB over 8 years (0.9 GB per year)" (§7.3)**: 7/8 = 0.875 GB/yr ✓ consistent internally.
- **"about 5.9 KB retained per transaction"** ✓ consistent with the pruned figures: 16.0 GB / (2 tx/block × 720 × 365.25 × 5) ≈ 6.1 KB/tx (doc says 5.9); 78.1 GB / (10 tx/block × ...) ≈ 6.0 KB/tx ✓.

### 1.2 The two proposed targets are not met by the table itself

§7.3 proposes targets (italicised, "to be confirmed by the maintainer"): archival node **≤ 1 TB at 5 years at 2 and 10 tx/block**; pruned node **≤ 50 GB at year 5**.

- Archival at 10 tx/block: per-tx = 1,287 GB ✗ (exceeds 1 TB); block-aggregated = 137 GB ✓. **The target is only achievable via the aggregation mitigation (3.4×), which is mandatory — the "archival per-tx" column alone fails the target.** A reader of the table alone would conclude the plan cannot meet the target at 10 tx/block.
- Pruned at 10 tx/block: 78 GB ✗ (exceeds 50 GB). At 2 tx/block: 16 GB ✓. At 40 tx/block: 313 GB ✗ (far above 50 GB). The 50 GB pruned target is only met at the low- and mid-range-low cases, not the mid/high case — and 40 tx/block is presented in the same table as a plausible scenario (it is the "extreme" case, so this may be intended as aspirational rather than a hard gate; worth stating which cases the target applies to).
- Note: the doc calls the target "to be confirmed by the maintainer", which is the right honesty — but the doc does not reconcile the targets with the model rows beneath them (e.g., "targets at 2 and 10 tx/block" with pruned ≤ 50 GB fails at 10).

### 1.3 §10.3 "about 57 times faster than history even at 2 tx/block"

- Using the doc's own §7.3 table: 257 GB / 5 yr = 51.4 GB/yr vs history 0.9 GB/yr ⇒ **~57×** ✓ (0.875 × 58.7 ≈ 51.2). Internally consistent.
- Using recomputed figures: 242 / 5 = 48.4 GB/yr vs 0.875 ⇒ **~55×**. Still "about 57 times" in a loose sense ✓ direction-consistent.
- **Caveat: this is the unmitigated per-tx case.** §7.1 and §7.3 mitigation 1 make aggregation mandatory; with aggregation at 2 tx/block the chain would grow at 75 GB/5 yr = 15 GB/yr ≈ **17× history**, not 57×. §10.3 quotes the 57× figure without this qualification, and §10.3 is the section that motivates the aggregation mitigation. Both numbers are real but must be quoted with their cases attached.

---

## 2. §3 sunset arithmetic and date ambiguity

- §3: "2031, governance-set height (about 1.07 million blocks from 2026-12-05 at 720 blocks/day), adjustable earlier if quantum milestones arrive".
- Recomputed: 2031-01-01 is **1,488 days** from 2026-12-05; × 720 blocks/day = **1,071,360 blocks ≈ 1.07 M** ✓ internally consistent.
- **Ambiguity (unresolved in the document):** the doc never pins the actual target date or height within 2031. "2031" is a calendar year label, not a policy date; "governance may pull the date forward" (§8.2, §8.3, §11 phase 5) leaves both the date and the trigger condition open. The target should be stated as e.g. "governance-set height H by Q4 2031" or the document should carry an explicit placeholder.

---

## 3. §6.3 and §6.4 — internal inconsistencies

### 3.1 Two rows are identical (§6.3)

§6.3 rows:

| Run | Overall | FP | FS A | FS B | FS C | FC |
|---|---|---|---|---|---|---|
| B after adopting E's ideas | 73.3 | 100 | 69.6 | 77.9 | 51.8 | 68.6 |
| E after adopting B's ideas | 73.8 | 100 | 69.6 | 77.9 | 51.8 | 69.9 |
| L, documented only (hidden amounts) | **73.8 | 100 | 69.6 | 77.9 | 51.8 | 69.9** |

Rows 3 and 4 are **identical**. One of them is a copy-paste or an accidental duplicate. The merged L-plan rows below them (77.2 hidden / 76.7 public) have non-trivial differences, so the duplication cannot be a legitimate tie.

### 3.2 §6.4 sensitivity statement is anchored to stale numbers (§6.4, line 189)

> "Moving FS3's weight from 4 to 9.5 changes L-plan hidden from 77.1 to 77.4 and public from 77.1 to 76.3."

Three problems:

1. **"FS3's weight from 4" appears nowhere in the document.** §4.2 records FS3 at **6.5** ("was 9.5"). The sensitivity statement's premise (weight 4 → 9.5) is unverifiable and inconsistent with the current weights; it appears to describe a pre-0.10 matrix state.
2. **The baseline (77.1) matches neither §6.3 nor §6.4's own opening.** §6.3 lists L-plan hidden **77.2** and public **76.7**; §6.4's opening sentence says "L-plan hidden 77.2 against public 76.7 (a gap of 0.5, within noise)". The 77.1 baseline is stale — it reads as a carry-over from revision 0.9 or earlier.
3. **The resulting figures are also unverifiable** (no formula given for how the tier scores move), and the statement cannot be checked even internally against 77.2/76.7.

### 3.3 The fragmentation sensitivity numbers (§6.4) are internally direction-consistent but unverifiable

> "If fragmentation proves worse (FS6 2.5, FS29 2) the public variant falls to 76.1, and to 75.7 at FS6 2, FS29 1.5."

- Baseline public variant = 76.7 (§6.3, §6.4 opening). Drops: 76.7 → 76.1 (−0.6) and → 75.7 (−1.0). Direction and order are consistent (worse fragmentation → lower score), but the stated deltas cannot be reproduced from any published formula or weights — FS6 is 9 in the current matrix, and the numbers 2.5 / 2 / 1.5 are not explained (are these new FS6/FS29 weights? reduced scores?). The document states the data as known but it is not derivable. Read it as a design-level sensitivity annotation, not a computation.
- §6.4 also notes, honestly, that "The deciding data is the number of outputs per denomination on the chain today (not yet obtained)" — this is the right flag.

### 3.4 §6.2 vs §6.3 consistency

- §6.2 candidates: A 52.0, B 68.3, C 50.8, D 59.1, E 70.0, F 57.8.
- §6.3: B hidden 68.3 ✓ (matches §6.2 B), B public 69.0 (new score), E 70.0 ✓ (matches §6.2 E), L rows 77.2 / 76.7 (computed after merging). Internally consistent as a layered analysis.
- §6.2 F: "Passes on paper, but its hash-based KEM is not realisable" — same finding as §6.5 row F. ✓ consistent.
- §6.2 scores are "single-rater, design-level judgements; self-scoring bias applies to B" — §6.2 and §13 both flag this. ✓

---

## 4. §9 PoS-ruled-out figures

- **"A Decred-style 5 votes per block would add about 3.9 GB per year, four times Conceal's historic growth"** ✓ recomputed: 5 votes × 720 blocks/day × 365.25 × 3,000 bytes = **3.94 GB/yr**; vs history 0.875 GB/yr (7 GB/8 yr) = **4.5×** (vs the doc's 0.9 = 4.4×; "four times" is fair). Note that this counts votes only — a Decred-style design also carries treasury/subsidy arithmetic, which this figure ignores. The comparison is structurally sound.
- **"hash-based about 3,000 bytes against 96 for BLS"** — 3,000 bytes is a reasonable ballpark for a hash-based PQ signature (e.g. SLH-DSA-class, ~3 KB); the BLS "96 bytes" figure is **unverified in this review** — the only Decred sources cited (docs.decred.org) do not state BLS signature size in the document, and the 96 figure cannot be reproduced from the sources cited. Treat as unverified.
- **"Decred stakers receive 89 percent"** ✓ verified externally (2026-12-09, via Perplexity: current Decred subsidy — 17.8% per vote × 5 votes = 89%; 1% PoW + 10% treasury). The doc's statement matches the current subsidy structure.
- **"Decred tickets and votes ... 5 votes per block"** ✓ verified (Decred: five tickets per block; at least three votes needed for a block to be valid).
- **"Matrix effect (earlier matrix): L-plan fell from 77.4 to 75.6 with a hybrid, and stayed ahead even if a new function FS31 (resist majority-hashrate attack) was weighted 5 to 9.5"** — the **77.4 baseline does not match the current L-plan value (77.2, §6.3)** and reads as a stale reference from the pre-0.10 matrix (same family as §6.4's 77.1). The 77.4 → 75.6 drop and the FS31 sentence cannot be re-derived from the published matrix.

---

## 5. §10.3 growth figure vs mitigations

Already covered in §1.3-1.2. Summary: §10.3's "57 times" is the unmitigated per-tx case, the 7.3 mitigations exist precisely to reduce it, and the §7.3 proposed targets cannot be met by per-tx proofs. Recommend quoting §10.3's figure alongside its mitigation context (or quoting the aggregated figure instead) — both are defensible, but alone either is incomplete.

---

## 6. External-source verification

| Claim | Source checked | Result |
|---|---|---|
| ML-KEM-768 raw encapsulation public key = **1,184 bytes** (§10.3) | FIPS 203 via Perplexity web check (2026-12-09) | ✓ Confirmed |
| "survey of 141 SNARK vulnerabilities, 99 were in circuits and 95 of those under-constrained" (§10.1) | zksecurity.io 2026-10-14 report via Perplexity (2026-12-09) | ✓ Confirmed as stated (141 findings; 99 circuit-layer; 95 under-constrained) |
| Decred "5 votes per block" and "stakers receive 89%" (§9) | docs.decred.org via Perplexity (2026-12-09) | ✓ Confirmed (17.8% per vote × 5 votes = 89%; 1% PoW + 10% treasury) |
| HQC-128 raw public key size | — | ⚠ **Unverified** — network error prevented this check. §3/§7.1.2/§10.3 all lean on "AND-combined ML-KEM plus HQC" without publishing HQC's size; §7.3's retention model ("5.9 KB retained per transaction") already includes one ML-KEM + HQC ciphertext, so this compounds the unverified inputs. |
| Zcash Epoch post-quantum shielded pool, results "expected early 2027" (§10.4, §11 phase 1) | — | ⚠ **Unverified** — not independently checked. An expected-timeline claim is inherently soft; "results" gating phase 1 is the plan's stated control, not a factual anchor. |
| "no audited PQ privacy scheme exists" (§10.1) | — | ⚠ **Not independently verified** — this is a strong claim; the document itself flags the unaudited-project status of pq-conceal and Genoryn (§13, §6.5) but does not cite a source for the "no audited" statement. |

---

## 7. Internal consistency — summary of what is fine

- §7.3's "7 GB over 8 years (0.9 GB/yr)" ✓; §10.3's "57 times" ✓ (doc's own figures); §7.3 ratios ✓; pruned figures ✓; sunset arithmetic ✓ (2031 = 1.07M blocks); §9's "3.9 GB/yr, four times" ✓; §6.2/§6.3/§6.4 headline values ✓ internally (all 77.2/76.7/68.3/70.0/0.5 gaps agree); poW 2-minute block time is doc-only (not independently verified; flagged in review-ink-1.md).
- The licence statement's ISO 9001 claim with body/number/date placeholders unset (§ licence block) is disclosed as placeholder, not confirmed — flagged in review-ink-1.md §2.

---

## 8. What is NOT verifiable from this review (explicit list)

1. **§6.3/§6.4 scores and deltas.** No formula is published (weights → tier scores → overall). The 77.2 / 76.7 / 73.3 / 73.8 / 69.0 / 68.3 / 70.0 / 57.8 / 52.0 figures are self-reported design-level judgements (the document itself says so, §6.2, §13). They should not be treated as computations.
2. **§10.2 seed-proof feasibility and "including one Ed25519 scalar multiplication"** — unverifiable from the repo (no seed-proof code exists in this repository; §10.2 is a design assertion).
3. **Genoryn's 92 KB proof claim and TL's 28 KB estimate** (§7.3) — unverified; Genoryn is an unaudited third-party project and the doc does not cite measured numbers.
4. **TL's 45 KB aggregated proof figure** (§7.3) — unverified; same family as #3.
5. **"~9 to 12 months" team capacity** (§10.4) — "appears in plan K"; not independently verified.
6. **The 2026-12-05 authoring date and the revision history** — taken as given (document's own attestation); not independently checkable.
7. **"No audited PQ privacy scheme exists"** (§10.1) — strong unverified claim.
8. **BLS "96 bytes" comparison figure** (§9) — unverified.
9. **Zcash Epoch expected early 2027** (§10.4) — unverified timeline.
