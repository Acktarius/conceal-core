# Job 08 — P1-2. Both amount modes

**Source:** docs/pq/roadmap.md § P1-2. Confidence: 35. Fork: no.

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
