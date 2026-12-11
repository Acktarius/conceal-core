# Review of CCX-PQ-002 — THE CONCEAL NETWORK PLAN for POST-QUANTUM

| Field | Value |
|---|---|
| Part | 1 of 3 — scope, method, strengths, and §5 code verification |
| Reviewed document | `02_CCX-PQ-002_THE_CONCEAL_NETWORK_PLAN_for_POST-QUANTUM.md`, v0.10 draft, 2026-12-05 |
| Companion document | `01_CCX-PQ-001_Problem_Statement_Fact_Sheet.md` (background only) |
| Companion review | `review-qwen.md` (comparison only, not quoted) |
| Method | Full read of CCX-PQ-002 plus a line-level verification of §5's code claims against `conceal-core` (branch `development`) and re-computation of §7.3/§6.3/§6.4/§9 figures |
| Date | 2026-12-09 |
| Note | The original document was **not modified**. |

---

## 1. Scope and method

This review checks three things, not just prose quality:

1. **§5 code facts** — every claim about how the current chain and code work (amounts, keys, outputs, signatures, deposits, messages, PoW), verified line-by-line against `conceal-core`.
2. **Quantitative consistency** — §7.3 size model, §6.3/§6.4 scores and sensitivity, §9 PoS estimates, §10.3 growth figures, §3 sunset arithmetic.
3. **External claims** — ML-KEM-768 key size, the circuit-vulnerability study, and the Decred PoS figures, each checked against a source.

Citations use the section numbers of CCX-PQ-002 (§) unless marked otherwise. This part covers 1 and the strengths; quantitative checks and external cross-checks live in review-ink-2.md; the consolidated findings, companion comparison and questions in review-ink-3.md.

## 2. The document's own position (read before the findings)

The header (§ title block) states the status honestly: 0.10 draft, "not locked", alternatives open until audit gates and benchmarks are met; revision history 0.1–0.10 in December 2026. The executive summary (§1) commits to Plan L: hash-based STARK spend, multi-family KEM, versioned suites, aggregated proofs — a tabula-rasa approach with EC and lattice alone both treated as weak (§3), 2-minute PoW (§3, §7.1.4), and a sunset of unmigrated EC outputs in 2031 (§3, §8.2, §11 phase 5). §13 lists the document's own limitations explicitly (single-rater scores, unaudited dependencies, unmeasured figures). This is unusual honesty for a draft of this kind and should be credited in fairness before any findings are read.

The header licence/quality block (licence statement, "Quality management") claims "research conducted by a certified ISO 9001 auditor" while listing the certification body, certificate number and date as `[certification body, certificate number, date to be completed by the author]`. That is a stated-but-unverified practice claim; it is not a finding, but it should not be circulated as evidence of certification until the placeholder is filled in.

## 3. §5 facts verified against conceal-core

Every §5 bullet was checked in the repo. The two caveats below matter more than the passes.

### 3.1 Verified

| §5 claim | Code verification (conceal-core, branch `development`) |
|---|---|
| "view seed = Keccak(spend secret)" (§5, keys) | `src/CryptoNoteCore/Account.cpp` `generateViewFromSpend`: keccak over the spend secret produces the view key seed; `generate_keys_from_seed(viewPublic, viewSecret, viewKeySeed)` derives the view key pair. ✓ |
| "25-word seed holds a single secret" (§5, keys) | `src/Mnemonics/Mnemonics.cpp` `mnemonicToPrivateKey`: requires exactly 25 words; last word is the checksum; words 0..23 fill 8 groups of 3 characters → 4 bytes each → 32 bytes, i.e. one 256-bit spend secret (not a view seed). ✓ (Note: §8.1 says the same seed; the mnemonic is the *spend* secret — the view key is a derived downstream value. The doc does not conflate these, but the §5 bullet "The 25-word seed holds a single secret" is consistent with this.) |
| "key image = x times Hp(P)" (§5, outputs) | `src/crypto/crypto.cpp` `generate_key_image` (~L481-488): `hash_to_ec(pub, point)` then `ge_scalarmult(sec, point)`. `generate_incomplete_key_image` (~L490-494) is the hash-to-EC step only. ✓ |
| "one-time keys derived from the view key and the spend public key" (§5, outputs) | `Transaction.cpp` `derivePublicKey` (anonymous namespace): `generate_key_derivation(viewPublicKey, txKey, derivation)` then `derive_public_key(derivation, outputIndex, spendPublicKey, ephemeralKey)`; the matching secret is recovered at sign time via `derive_secret_key`. Structurally consistent with the doc's phrasing; see note below. |
| "key image = x times Hp(P) … Deposit outputs also use derived one-time keys" (§5, outputs) | `Transaction.cpp` deposit add-output path (~L26-30 + multisig addOutput): same derivation — `derivePublicKey(to, txKey, outputIndex, ...)` with `generate_key_derivation(to.viewPublicKey, txKey, derivation)`. Deposits use derived one-time keys, not the raw per-address key. ✓ |
| "legacy per-member ring signatures over same-denomination rings" (§5, signatures; §7.1.5/§8.4) | Ring membership is amount-keyed: the wallet selects mixin outputs per amount (`WalletGreen.cpp` `selectTransfers` ~L479, `get_random_outs_for_amounts` in `Core`, `outs_for_amount` grouped by exact amount), decomposing amounts via `decompose_amount_into_digits` (`CryptoNoteFormatUtils.h` ~L98) and requiring `>= MINIMUM_MIXIN` (5) per amount (`WalletGreen.cpp` L468, L4448; `CryptoNoteConfig.h` L65). "Same denomination" in practice means *exact same decomposed amount*, not a coarse denomination class. |
| "Deposits: spends use a plain signature and reference an output index, so deposits are transparent today" (§5, deposits) | `include/CryptoNote.h` `MultisignatureInput` (L26-31) carries `amount, signatureCount, outputIndex, term` and `MultisignatureOutput` (L37-41) carries `keys[]`. `Blockchain.cpp` `validateInput` (multisig, ~L3149-3232): structural checks (amount exists, outputIndex bounds, double-spend via `isUsed`, unlock time, amount match, term match, maturity `block + term <= height`) then plain Schnorr `crypto::check_signature(transactionPrefixHash, output.keys[outputKeyIndex], transactionSignatures[inputSignatureIndex])`. `getMultisigOutputReference` (~L3379) and the `m_multisignatureOutputs[amount]` cache (Blockchain.h L224-236) index deposits by amount + output index. ✓ — with one qualification: the "reference an output index" is a *structural* index into the deposit output's key set (verified against plain EC keys stored in the deposit output), not a cryptographic stealth-style index. |
| "Messages: encrypted to the recipient address with the transaction key (EC-based)" (§5, messages) | `TransactionExtra.cpp` `tx_extra_message::decrypt`: `generate_key_derivation(txkey, recipient_secret_key)` + ChaCha8 (EC-based). ✓ |
| "Proof of work: block major version 8 and above uses cn-gpu" (§5, PoW; §7.1.4; §8.1) | `CryptoNoteFormatUtils.cpp` `get_block_longhash` (~L515): majorVersion >= 8 → `cn_gpu_hash_v0`; >= 7 → `cn_conceal_slow_hash_v0`; >= 3 → `cn_fast_slow_hash_v1`; else `cn_slow_hash_v0`. ✓ |
| "amounts are public but decomposed into standard 'pretty' denominations" (§5, amounts; §7.2) | `decompose_amount_into_digits` (`CryptoNoteFormatUtils.h` L98-118) splits an amount into standard denomination chunks plus a dust chunk; called from `src/WalletLegacy/WalletTransactionSender.cpp` L114, `src/WalletGreen.cpp` L58, `src/WalletLegacy/WalletTransactionSender.cpp` L771/L777 (via `splitAmount`), and the donation path (L58). ✓ |
| "ring is built from other outputs of the same denomination" (§5, amounts) | Verified in part — mixin selection is amount-keyed; see note below. |
| PoS "cn-gpu retained", 2-minute blocks (§3, §7.1.4, §8.1) | PoW = cn-gpu (v8+) unchanged; 2-minute block time is the configured PoW epoch (§3 states it; `get_block_longhash` confirms the algorithm family, not the block time; block-time value is taken from the doc itself, not independently from the repo). |

### 3.2 Two caveats to §5

- **The "Not read" list (§5) is stale or contradicted by the rest of the section.** §5's own bullets state facts the author simultaneously says were not read ("mnemonic encoding, wallet deposit flow, ring-signature code, message-encryption code"). The review verified those areas — they are readable in this repo (`Mnemonics.cpp`, `TransactionExtra.cpp`, `WalletGreen.cpp`, `Transaction.cpp`). Either the not-read list refers to a different authoring pass or it is simply stale. Either way, §5's epistemic status should be clarified so readers do not confuse "not read" with "unverified".
- **"Ring built from same denomination" (§5) is subtly stronger than the code.** The wallet groups mixin outputs by the *exact decomposed amount* (and rejects mixes smaller than MINIMUM_MIXIN = 5 per amount). It does not select outputs from a coarse denomination class (e.g. powers of ten). §7.2's proposed coarse denominations ("powers of ten") are a *design* change, not a present fact — the doc is internally clear about that, but §5 should not read as confirming a coarse-denomination grouping today.
- **"one-time keys derived from the view key and the spend public key" (§5)** is the doc's paraphrase; in code the one-time key is derived from the *view public key, the tx key and the output index* and is bound to the spend public key via `derive_public_key(..., to.spendPublicKey, ephemeralKey)`. The spirit is right, but the letter ("derived from the view key") is roughly backwards. Worth a one-line rewording in the doc; not a design error.

## 4. §5 code-check — deposit nuance (important for §8.1/§8.4)

§5 says deposits are "transparent today" because they "reference an output index". From `Blockchain.cpp` the reference is structural: `MultisignatureInput.outputIndex` selects which plain EC key in the deposit output's `keys[]` to verify against. There is no cryptographic stealth index linking the spend to the deposit note beyond that index and the deposit output's plain keys (derived via `derivePublicKey`). This actually strengthens the §5 claim (deposits are transparent) — the transparency is plaintext-structural rather than stealth-derivation-based, not merely "EC-based". A reader of §8.1 should not assume the new design's deposit replacement inherits a stealth index; it will not.

## 5. Strengths (recorded before findings)

1. **Honest scope.** §13's limitations, the §5 "Not read" list, the unaudited-project flags (§6.5, §13), and the attribution of maintainer-reported explorer claims (§13) are the strongest parts of the document for a review. The limitations section reads like a checklist someone actually consulted.
2. **Gated roadmap.** §11's phases gate on evidence (measured proof size, Zcash Epoch data, external audit, mainnet activation vote, governance sunset) rather than calendar dates.
3. **Migration as a first-class problem.** §8.1's element-by-element mapping, §8.2's era model with a supply invariant, §8.3's user flow, §8.4's observer analysis and §8.5's weak points are concrete and not decorative. §8.4 in particular states exactly what entry reveals and what leaks remain — the honesty is good.
4. **Two-sided amount-mode analysis.** §6.4 lists real trade-offs (auditability and silent-inflation detectability for public amounts vs. anonymity-set breadth and bootstrap for hidden) and identifies the missing datum itself (per-denomination output counts, §6.4/§12.1).
5. **Negative results recorded.** PoS is ruled out with reasons (§9); the "hash-only KEM is not realisable" finding is carried consistently (§3, §6.2 row F, §6.5 row F).
6. **Circuit-soundness posture.** §10.1's mitigations map to named constraints (§4.3 FC5, FC12, FC2) and to the circuit-audit evidence quoted in §10.1. The two-audits + bounty + value-cap structure is concrete.
7. **Consistency between the summary and the evidence.** §1's commitments, §7.1's architecture, §8.1's migration mapping and §11's roadmap are internally coherent — the plan is architecturally legible end-to-end, not only in its headline claims.
