# Job 12 — P2-1a. Versioned suites and v3 transaction

**Source:** docs/pq/roadmap.md § P2-1a. Confidence: 70. Fork: yes.

## Task to accomplish
Add `crypto_suite_id` in a v3 transaction header so a broken family can be retired by fork (CCX-PQ-002 §7.1.3; §8.1 says the block header carries it). The roadmap proposes a two-PR plan: the first PR adds version 3 and `crypto_suite_id` behind a PQ height, with no new cryptography and serialization round-trip tests; the second PR adds the variable-length witness. See DEC-PQ-0007. Citation (method only): arXiv 2606.07341 checks every migrated code fragment with a functional round-trip test; apply the same method here. The paper defines no wire format and is not a design source for `crypto_suite_id`.

## Current state (Today)
- Known pattern: `check_inputs_types_supported` gates `MultisignatureInput` on version 2.
- Needed: `TRANSACTION_VERSION_3`, the serializer, a new input type, a variable-length witness, and updates in `WalletGreen`, `WalletLegacy`, `Transfers`, RPC JSON and the block explorer.

## How to reach 88
- DEC-PQ-0007 accepted (transaction prefix or block header; wire layout).
- Inventory of external parsers (desktop, pools, exchanges, explorers).
- Round-trip and below-height rejection tests passing.

## Flags & constraints
The roadmap lists no Flags line and no working-assumption constraint for P2-1a.

## Open questions (gap)
1. Will DEC-PQ-0007 be accepted (transaction prefix or block header)?
2. What is the `crypto_suite_id` width, and where does it sit relative to `unlockTime`?
3. What is the PQ fork height?
4. Which external parsers (desktop, pools, exchanges, explorers) need updating, and who tracks them?
5. Where does the height gate live? `check_inputs_types_supported` takes no height, so the gate needs a caller that has one, as `Blockchain::checkTransactionInputs` does, plus pool admission.

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Will DEC-PQ-0007 be accepted (transaction prefix or block header)?" — (b) REQUIRES MAINTAINER DECISION. DECISIONS.md records DEC-PQ-0007 as Proposed; none of the DEC-PQ entries is accepted. Not answerable via Perplexity.

2. "What is the `crypto_suite_id` width, and where does it sit relative to `unlockTime`?" — (b) REQUIRES MAINTAINER DECISION (wire layout). DEC-PQ-0007's open questions name "Wire layout of `crypto_suite_id` (width, position)". Not answerable via Perplexity.

3. "What is the PQ fork height?" — (b) REQUIRES MAINTAINER DECISION. The fork height is a project parameter; DEC-PQ-0007 fixes it only as "separate from the node slice 3 height" without a value. Not answerable via Perplexity.

4. "Which external parsers (desktop, pools, exchanges, explorers) need updating, and who tracks them?" — (b) REQUIRES MAINTAINER DECISION (inventory and process). The parser inventory and tracking owner are project-specific; not knowable via Perplexity.

5. "Where does the height gate live? `check_inputs_types_supported` takes no height, so the gate needs a caller that has one, as `Blockchain::checkTransactionInputs` does, plus pool admission." — (c) INTERNAL, answered from repository source. `check_inputs_types_supported(const TransactionPrefix& tx)` takes no height (src/CryptoNoteCore/CryptoNoteFormatUtils.cpp:287) and is called without one from TransactionPool.cpp:125, Core.cpp:282 and TransactionPrefixImpl.cpp:17. `Blockchain::checkTransactionInputs(const cn::Transaction&, BlockInfo&)` carries a `BlockInfo` with the height (src/CryptoNoteCore/Blockchain.cpp:384). The job file's description matches the code; the gate must be placed at a caller that has the height, plus pool admission. Not a Perplexity question.
