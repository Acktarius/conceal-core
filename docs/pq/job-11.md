# Job 11 — P1-5. Size model validation

**Source:** docs/pq/roadmap.md § P1-5. Confidence: 60. Fork: no.

## Task to accomplish
Validate the CCX-PQ-002 §7.3 size model and targets. The roadmap proposes a small script under `tools/` that publishes the formula, with the transaction cap and reward zone as inputs, so the model covers consensus economics as well as disk. It also names the HQC parameter set (HQC-128 is the only set that fits the 5.9 KB figure, per F-2).

## Current state (Today)
- Rows 2 and 10 reproduce (F-2). Inputs are self-reported.
- A 92 KB per-transaction proof plus 5.9 KB fits `CRYPTONOTE_MAX_TX_SIZE_LIMIT` (99,400 bytes) for one input only; two such transactions pass the 100,000-byte full-reward zone.

## How to reach 88
- Measured inputs from P1-1 and P1-2.
- The named parameter set.
- Each target tied to a column and transaction rate.
- Targets confirmed by the maintainer as a DEC.

## Flags & constraints
The roadmap lists no Flags line and no working-assumption constraint for P1-5.

## Open questions (gap)
1. Is HQC-128 named as the parameter set by a DEC?
2. Which column and transaction rate does each §7.3 target bind to?
3. Which HQC ciphertext figure is canonical: 4,433 bytes (IETF draft, as cited in [review-final.md](review-final.md)) or 4,497 bytes (HQC specification of 2025-02-19)?
4. Does the model include the block-reward penalty above the full-reward zone, so it covers consensus economics?
5. How does proof size grow with the number of inputs?
6. Which language is the `tools/` script? `tools/` holds only shell today.

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Is HQC-128 named as the parameter set by a DEC?" — (b) REQUIRES MAINTAINER DECISION. DEC-PQ-0002 proposes HQC-128 as the second family, but its Status is Proposed and DECISIONS.md states no entry is accepted. Naming it requires a maintainer DEC.

2. "Which column and transaction rate does each §7.3 target bind to?" — (b) REQUIRES MAINTAINER DECISION (target policy). review-final.md F-2 requires tying each target to a column and a transaction rate; which binding is adopted is a maintainer decision. Not answerable via Perplexity.

3. "Which HQC ciphertext figure is canonical: 4,433 bytes (IETF draft, as cited in [review-final.md](review-final.md)) or 4,497 bytes (HQC specification of 2025-02-19)?" — (a) EXTERNAL-FACT, via Perplexity. The HQC specification of 2025-02-19 (pqc-hqc.org) gives 4,497 bytes for HQC-128; the IETF overview draft (draft-prabel-pquip-pqc-overview-00) gives 4,433 bytes. The canonical figure is 4,497: it follows the specification's size formula (including a 16-byte salt) and matches NIST IR 8545's table; the IETF draft is an informational overview, not the defining specification. Sources: pqc-hqc.org/doc/hqc-specification_2025-02-19.pdf; datatracker.ietf.org/doc/html/draft-prabel-pquip-pqc-overview-00; nvlpubs.nist.gov/nistpubs/ir/2025/NIST.IR.8545.pdf. The repo already documents this discrepancy (formulaes.md:227).

4. "Does the model include the block-reward penalty above the full-reward zone, so it covers consensus economics?" — (b) REQUIRES MAINTAINER DECISION / source-doc question, not answerable via Perplexity. The §7.3 size model lives in CCX-PQ-002, which is not present in this repository, so whether it includes a block-reward penalty cannot be confirmed here. The repo's formulaes.md "Consensus fit" section shows the transaction cap (99,400 B) and full-reward zone (100,000 B) as inputs but does not state a penalty term. The plan author or maintainer must confirm.

5. "How does proof size grow with the number of inputs?" — (a) EXTERNAL-FACT, via Perplexity. Public-input count does not directly determine STARK proof size; size is driven mainly by the trace/domain size and protocol parameters (FRI query count, blowup, folding). For a Merkle-tree membership proof, each additional authenticated item can add data (more opened leaves and authentication paths). More public values alone need not mean a proportionally larger proof; more authenticated openings or a larger computation often do. Proof size is not constant as the trace grows. Sources: blockchainlab.com/whitepaper/stark-fri; arxiv.org/html/2512.10020.

6. "Which language is the `tools/` script? `tools/` holds only shell today." — (b) REQUIRES MAINTAINER DECISION (choice). The repository's `tools/` directory holds only shell scripts today (deploy.sh, fetch_checkpoints.sh, fetch_checkpoints_testnet.sh, make_swap.sh); the language of the new script is a project choice. Not answerable via Perplexity.
