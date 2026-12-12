# Job 12 — P2-1a. Versioned suites and v3 transaction

**Source:** docs/pq/roadmap.md § P2-1a. Confidence: 70. Fork: yes. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Add `crypto_suite_id` in a v3 transaction header so a broken family can be retired by fork (CCX-PQ-002 §7.1.3; §8.1 says the block header carries it). The roadmap proposes a two-PR plan: the first PR adds version 3 and `crypto_suite_id` behind a PQ height, with no new cryptography and serialization round-trip tests; the second PR adds the variable-length witness. See DEC-PQ-0007. Citation (method only): arXiv 2606.07341 checks every migrated code fragment with a functional round-trip test; apply the same method here. The paper defines no wire format and is not a design source for `crypto_suite_id`. Roadmap citation, carried over verbatim on 2026-12-12: **Citation (method only):** [arXiv 2606.07341](https://arxiv.org/html/2606.07341) checks every migrated code fragment with a functional round-trip test. Apply the same method here: land the version and serializer change with a serialization round-trip test. The paper defines no wire format and is not a design source for `crypto_suite_id`.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Preserved Perplexity pass content verbatim. The qwen4 pass below is an independent read-only verification of the Perplexity answers and the five open questions. Verdicts are AGREE/DISAGREE/UNVERIFIED with file:line citations. MAINTAINER-DECISION items remain flagged as maintainer decisions — no factual answer is asserted for them.

**Q1 — "Will DEC-PQ-0007 be accepted (transaction prefix or block header)?"** Classification (b) REQUIRES MAINTAINER DECISION — AGREE.
- DECISIONS.md:7 ("Every entry below is **Proposed**. None is accepted."), DECISIONS.md:283 (DEC-PQ-0007 Status: Proposed), roadmap.md:260 (P2-1a "to reach 88": "DEC-PQ-0007 accepted"), confidence.md:32 and :53 (all seven DEC-PQ entries Proposed). The job's answer matches the repo exactly; the proposed decision already leans transaction prefix (DECISIONS.md:295), but acceptance is a pending maintainer act — (b) is right and must remain.

**Q2 — "What is the `crypto_suite_id` width, and where does it sit relative to `unlockTime`?"** Classification (b) REQUIRES MAINTAINER DECISION (wire layout) — AGREE.
- DECISIONS.md:317 ("Wire layout of `crypto_suite_id` (width, position). The external parser inventory.") verbatim; roadmap.md:264 and confidence.md:196 name it the open question. No width or position is fixed anywhere in the repo; not answerable via Perplexity — (b) must remain.

**Q3 — "What is the PQ fork height?"** Classification (b) REQUIRES MAINTAINER DECISION — AGREE.
- DECISIONS.md:296 ("Version 3 is accepted only from the PQ fork height, which is separate from the node slice 3 height") — fixed as a relationship only, no value; DECISIONS.md:162 (DEC-PQ-0004: height fixed only when P4-1 fixes it, "TODO: value unknown until then"); roadmap.md:5 and roadmap.md:424 (P4-1 open question); no height value in `progress.md`, `confidence.md` (dependency-only mentions :195, :329) or node-level `docs/DECISIONS.md`. (b) must remain.

**Q4 — "Which external parsers need updating, and who tracks them?"** Classification (b) REQUIRES MAINTAINER DECISION (inventory and process) — AGREE.
- roadmap.md:260 and :266 (P2-1a requirement and question), DECISIONS.md:305 ("External parsers must be listed before the height is set") and :317 ("The external parser inventory"). No § P2-1a document names a single external parser — only categories (desktop, pools, exchanges, explorers) plus in-tree components (`WalletGreen`, `WalletLegacy`, `Transfers`, RPC JSON, block explorer — roadmap.md:258); same pattern in DEC-PQ-0003 (DECISIONS.md:130/:138) and P1-4 (roadmap.md:232/:239). Which third-party implementations exist is in principle an ecosystem fact, but the repo holds no inventory, no tracking owner is documented, and "who tracks them" is governance — (b) is correct and must remain.

**Q5 (INTERNAL) — "Where does the height gate live?"** Classification (c) INTERNAL — AGREE on substance; one citation wrong and one caller omitted; the remaining claims check out.
- `check_inputs_types_supported(const TransactionPrefix& tx)` takes no height, at CryptoNoteFormatUtils.cpp:287 (declaration CryptoNoteFormatUtils.h:84); gates `MultisignatureInput` on `tx.version < TRANSACTION_VERSION_2` at :291. ✓
- Called without height from `tx_memory_pool::add_tx` at TransactionPool.cpp:125 ✓ (note: `add_tx` already receives `uint32_t height` at :123 but does not pass it — the pool has the height context; whether it is the intended hook is an implementation question, not a gate-location fact).
- Called without height from `core::check_tx_semantic` at Core.cpp:282 (function starts :276) ✓ — the job file's own citation is correct; the task prompt's "core.cpp / WalletCore" phrasing is loose (no WalletCore caller exists; grep over `src/` found none).
- **WRONG citation**: `TransactionPrefixImpl.cpp:17` is blank (between an `#include` and `using namespace crypto;`). The actual call is at TransactionPrefixImpl.cpp:197, inside `TransactionPrefixImpl::validateInputs() const` (:196). Likely a dropped digit (17 → 197).
- **Incomplete caller list**: the job lists three callers; there are four — `TransactionImpl::validateInputs() const` calls it at Transaction.cpp:532 (function :530). Unmentioned.
- `Blockchain::checkTransactionInputs(const cn::Transaction&, BlockInfo&)` carries `BlockInfo` with height, at Blockchain.cpp:384 (uses `maxUsedBlock.height` at :386; a two-arg overload with `lastFailed` exists at :389; the job cites the public two-arg form, exact). ✓
- Substantive claim — "the gate must be placed at a caller that has the height, plus pool admission" — holds: `Blockchain::checkTransactionInputs` has `BlockInfo.height`; `tx_memory_pool::add_tx` already has a `height` parameter; the `validateInputs()` paths have no height context.

### Other premise checks
- DEC-PQ-0007 acceptance status: roadmap.md:260 and DECISIONS.md:7/:283, :295 — AGREE. Job header (job-12.md:3) "Confidence: 70. Fork: yes" matches the roadmap status table row (roadmap.md:68). ✓
- arXiv 2606.07341 method-only claim — externally confirmed (Perplexity audit, below). confidence.md:379 bibliographics: title "Empirical Evaluation of Large Language Models for Migration of Code Fragments to Post-Quantum Cryptography"; authors Pallarés de Bonrostro, González-Tablas, González Vasco; submitted 2026-06-05. ✓
- "checks every migrated code fragment with a functional round-trip test" (roadmap.md:261, job-12.md:6) — supported in substance; "round-trip" is a fair compression of category-specific functional tests ("successful encrypt/decrypt round-trips, valid sign/verify flows, correct encapsulation/decapsulation behavior, or correct tag generation and verification"), not a verbatim paper term (hashing/MAC categories are digest/tag checks rather than literal round-trips).
- "92.5% dynamic functional correctness for the best fine-tuned model" (confidence.md:379) ✓ — fine-tuned GPT-4.1-mini per the abstract.
- "The paper defines no wire format and is not a design source for `crypto_suite_id`" — confirmed; the paper is an LLM-migration evaluation with no wire-format or consensus/PQ-transaction design content.
- Uncommitted state: the working tree carries modifications to job-01..06, job-08, job-10 (not job-12); their content was not part of this verification.

### items not verified / still open
1. **Q1, Q2, Q3, Q4 remain genuinely open** — all must stay marked (b). No repository or external source answers them.
2. **Paper §7 "Insights from error analysis"** was not read in full (fetch truncated); it is the basis the repo cites for P2-1b's failure-clustering claim, which confidence.md:379 already flags as resting on the repository's own paper read rather than the web pass. Not needed for P2-1a's method-only claim.
3. Whether `tx_memory_pool::add_tx`'s existing `height` parameter (TransactionPool.cpp:123) is the intended pool-admission hook — not assessed (design question for the implementer, beyond this read-only check).

### REQUIRES MAINTAINER DECISION items (explicitly not answered as facts)
Q1 (DEC-PQ-0007 acceptance), Q2 (wire layout / width / position), Q3 (PQ fork height), Q4 (parser inventory and tracking process).

### Perplexity audit findings (adversarial, sequential)
- **A — Confirmed**: arXiv 2606.07341 title, all three authors, 2026-06-05 submission date (arxiv.org listing).
- **B — Partly confirmed**: 800 paired Python fragments across six families plus combined cases confirmed; the exact 600 single-family + 200 combined split and the specific test examples are **uncertain externally** (Perplexity: "The available source does not establish the proposed split"). The functional-test description is supported in substance; the 600/200 breakdown remains qwen4's reading of the paper.
- **C — Confirmed**: 92.5% dynamic functional correctness for fine-tuned GPT-4.1-mini.
- **D — Confirmed**: the paper is an evaluation framework, not a wire-format definition; P2-1a's method-only framing is accurate.

### Suggested corrections (for the maintainer / file owner — no files changed by this pass)
1. job-12.md:42 — `TransactionPrefixImpl.cpp:17` → `:197`; add the missing fourth caller `TransactionImpl::validateInputs()` at Transaction.cpp:532.
2. Job-12/roadmap:261 and confidence.md:199 — keep the method-only framing; note the "round-trip" wording as a compression of the paper's category-specific functional tests.
