# Job 08 — P1-2. Both amount modes

**Source:** docs/pq/roadmap.md § P1-2. Confidence: 35. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Benchmark public denominated and hidden amounts (CCX-PQ-002 §6.4, §11). The roadmap proposes using the same harness as P1-1 (STARK spend benchmark), starting with public mode first because it has a smaller circuit and matches today's public amounts and FS30. Hidden mode is built only if P0-4 shows thin denominations, or as a later suite. The job depends on P1-1 because proof sizes are unmeasured.

## Current state (Today)
- The job depends on P1-1.
- Proof sizes are unmeasured.

## How to reach 88
- P1-1 at 88.
- P0-4 data.
- A fixed statement per mode.
- The same hardware and metrics as P1-1.
- DEC-PQ-0001 accepted.

## Flags & constraints
The roadmap lists no Flags line and no working-assumption constraint for P1-2.

## Open questions (gap)
1. Will DEC-PQ-0001 be accepted?
2. Which per-denomination count is "too thin" (DEC-PQ-0001's open question), and so decides whether hidden mode is built?
3. For hidden mode: which commitment scheme, balance statement and range proof?
4. Does the harness reuse P1-1's interface and hardware unchanged?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Will DEC-PQ-0001 be accepted?" — (b) REQUIRES MAINTAINER DECISION. DECISIONS.md records DEC-PQ-0001 as Proposed; the file states "Every entry below is Proposed. None is accepted" and "A maintainer accepts, rejects or replaces it." No web source can decide this.

2. "Which per-denomination count is "too thin" (DEC-PQ-0001's open question), and so decides whether hidden mode is built?" — (b) REQUIRES MAINTAINER DECISION. This is a project policy threshold (an anonymity-set floor); there is no published universal value, and Perplexity returns nothing that fixes a number for this chain. The maintainer must set it.

3. "For hidden mode: which commitment scheme, balance statement and range proof?" — (a) EXTERNAL-FACT (standard construction), via Perplexity. The established confidential-transaction design (Monero CT) hides amounts with Pedersen commitments `C(v,r) = vH + rG` and proves ranges with aggregated Bulletproofs. The balance statement is Σ inputs = Σ outputs + fee, checked in commitment form by additive homomorphism: `Σ C_in = Σ C_out + fH` (fee committed without blinding). Sources: Zero-to-Monero (web.getmonero.org/library/Zero-to-Monero-2-0-0.pdf); Bulletproofs (arxiv.org/pdf/1907.01688). Note: adopting a specific scheme for this suite remains a design step; the above is the established option.

4. "Does the harness reuse P1-1's interface and hardware unchanged?" — (c) INTERNAL. roadmap.md P1-2 proposes "same harness as P1-1" and "the same hardware and metrics as P1-1". Whether reuse is unchanged depends on P1-1's interface, which roadmap P1-1 itself lists as open ("What does the narrow interface look like (C ABI shape, buffer ownership, error reporting), and does the benchmark measure through it so P2-1c inherits the numbers?"). Not a Perplexity question; it is an internal design item pending P1-1.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Scope: read-only verification of the "Answers (Perplexity pass)" section and the open questions against the repo and external sources. Perplexity was run adversarially over the key claims (Bulletproofs citation, arXiv:1907.01688 identity, Pedersen/balance-statement facts). Perplexity confirmed the Bulletproofs and arXiv citations exactly; claim (3) is broadly accurate with a nuance; claim (4) is algebraically right under the stated convention but too simplified as a general description of Monero's transaction balance check.

1. "Will DEC-PQ-0001 be accepted?" — (b) REQUIRES MAINTAINER DECISION — **AGREE**. DEC-PQ-0001 status is Proposed (DECISIONS.md:13-16); the file states "Every entry below is **Proposed**. None is accepted." and "A maintainer accepts, rejects or replaces it." (DECISIONS.md:7). confidence.md:53 lists maintainer acceptance of DEC-PQ-0001 acceptance to DEC-PQ-0007 as blocker #1, gating P1-2. No web source can decide this — remains maintainer-only.

2. "Which per-denomination count is 'too thin' ...?" — (b) REQUIRES MAINTAINER DECISION — **AGREE, with one missed cross-reference**. The threshold is maintainer policy, not a published fact; the data half is owned by P0-4 (roadmap.md:62, confidence.md:54: "Gates DEC-PQ-0001 evidence, DEC-PQ-0006 (thin denominations vs ring floor), P1-2 (hidden mode only if denominations are thin), and P0-3"). DEC-PQ-0001's own open question (DECISIONS.md:46-48) names the same threshold. The pass did not record that thin denominations also constrain DEC-PQ-0006 ("Thin denominations may not have enough decoys; P0-4 shows where", DECISIONS.md:260) — the same P0-4 dataset feeds both, so the maintainer's threshold should be coherent across DEC-PQ-0001 and DEC-PQ-0006.

3. "For hidden mode: which commitment scheme, balance statement and range proof?" — hybrid (a)+(b) — **AGREE on facts, DISAGREE on citation and classification**.
   - Crypto facts verified (external): Pedersen commitment C(v,r) = vH + rG (Moneropedia "Pedersen Commitment"; original form Shen Noether, "Ring Confidential Transactions", IACR ePrint 2015/1098); aggregated Bulletproofs prove multiple committed amounts are in range at once (Moneropedia "Bulletproofs"; Bünz et al., IACR ePrint 2017/1066); balance statement Σ C_in = Σ C_out + fH as the standard textbook form. Nuance the pass omits: in Monero's actual Bulletproofs implementation the fee enters as a public value inside the proof statement; the equation is the textbook form, not a verbatim description of the proof. Zero-to-Monero 2.0.0 URL confirmed live (HTTP 200); the PDF body could not be parsed in this pass — the formula was verified via Moneropedia and ePrint 2015/1098 instead.
   - **Correction 1 (citation):** the pass's "Bulletproofs (arxiv.org/pdf/1907.01688)" is **wrong**. arXiv:1907.01688 is "Towards a formally verified implementation of the MimbleWimble cryptocurrency protocol" (Betarte, Cristiá, Luna, Silveira, Zanarini, posted 2019-07-03) — not the Bulletproofs paper. Correct citation: Bünz, Bootle, Boneh, Poelstra, Wuille, Maxwell, "Bulletproofs: Short Proofs for Confidential Transactions and More", IEEE S&P 2018 (39th S&P, pp. 315–334), IACR ePrint 2017/1066. Perplexity confirms both the identity of 1907.01688 and the 2017/1066 citation exactly.
   - **Correction 2 (classification):** hybrid, not pure (a). The factual half ("what is the established CT design") is EXTERNAL-FACT; the adoption half ("which one does this suite adopt") is a design/maintainer decision — roadmap.md:25 ("No consensus change without a DEC entry") and the pinned-library rule; this remains REQUIRES MAINTAINER DECISION.
   - **Missed finding:** CCX-PQ-002 §7.1 item 1 says the later hidden suite "may add **hash commitments** and a hidden-amount pool" with "Algebraic hash inside the circuit, BLAKE3 outside" (02_CCX-PQ-002...md:204). Plan L is a hash-based STARK (FRI) design, and confidence.md:374 notes "no audited Ed25519-in-hash-based-STARK gadget established". Bulletproofs are curve-based (Ed25519 scalar arithmetic); a Pedersen+Bulletproofs hidden mode would fight the chosen proof system. The repo's own P1-2 formula record stays scheme-neutral ("Hidden mode: commitment-based amounts", formulaes.md:138). The pass's "established option" framing is misleading for this project without the hash-commitment counterpoint.

4. "Does the harness reuse P1-1's interface and hardware unchanged?" — (c) INTERNAL — **AGREE**. roadmap.md P1-2 quotes verified verbatim (roadmap.md:205-206: "same harness as P1-1", "the same hardware and metrics as P1-1"); P1-1's open interface question (roadmap.md:199: "What does the narrow interface look like (C ABI shape, buffer ownership, error reporting), and does the benchmark measure through it so P2-1c inherits the numbers?"); confidence.md:153-154. The P1-2 section (roadmap.md:201-211) has no Flags/constraint line — consistent with job-08's own "Flags & constraints" claim. Reuse is blocked on P1-1's interface, so it stays an internal design item.

**REQUIRES MAINTAINER DECISION (never answer as fact):** Q1 (acceptance of DEC-PQ-0001); Q2 ("too thin" threshold — with the DEC-PQ-0006 coherence note); Q3 adoption half (which commitment scheme/balance statement/range proof the hidden suite actually adopts). Q4 is internal, blocked on P1-1, not maintainer-only.

**Not verified / open:** Zero-to-Monero 2.0.0 PDF body (URL live, body unparsed); Monero's Bulletproofs deployment date (Moneropedia says October 2018; other sources place the hardfork in 2019 — irrelevant to this job's claims, no date asserted); whether Monero still uses Bulletproofs in 2026 (the pass's "established design" framing remains true; no currency claim needed).
