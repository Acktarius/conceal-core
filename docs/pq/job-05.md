# Job 05 — P0-3. Matrix confirmation

**Source:** docs/pq/roadmap.md § P0-3. Confidence: 65. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Confirm the matrix and the §12 open decisions (§11 gate: maintainer decisions and data) — roadmap lines 161–171. Proposed approach: a CCX-PQ-002 revision that fixes F-1 to F-5 and adds the code facts above that change scores (no consensus ring floor; seed proof larger than one scalar multiplication; per-transaction proofs exceed today's size limits). Record outcomes by moving the DECISIONS.md entries out of Proposed. Status-table note: "Fix F-1 to F-5 first" (phase 0).

## Current state (Today)
Documentation and governance work. The final review lists defects to fix first: F-1 (break-before-sunset contingency), F-2 (size targets against the table), F-3 (stale §6.4 sensitivity), F-4 (FC15 exemption not argued), F-5 (sunset height and procedure). Scores are single-rater (roadmap line 164).

## How to reach 88
F-1 to F-5 closed in a published revision; a second independent rater's scores; P0-4 data; the licence question (DEC-PQ-0005) answered (roadmap line 166).

## Flags & constraints
The roadmap records no Flags line and no constraint (working assumption) line for P0-3.

## Open questions (gap)
1. Who is the second independent rater?
2. What rule turns the §4 weights and per-function ratings into the §6 0–100 scores, including the hard-gate constraints? Nothing in this repository writes it down, so a second rater cannot reproduce §6.2 or re-derive F-3.
3. When is the CCX-PQ-002 revision closing F-1 to F-5 published, and who signs it off?
4. Will DEC-PQ-0005 be accepted or replaced, and who is the rights holder and commercial-licence contact?

## Status
Confidence 65. The gap is the four open questions above (second rater, the §4→§6 scoring rule, revision publication and sign-off, licence/rights-holder answer) plus the "To reach 88" items, including the F-1–F-5 closure and P0-4 data. Status: gap described; Perplexity pass recorded (see Answers section). Answers marked MAINTAINER-DECISION need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

All four open questions in this file are governance/decision items internal to the project. No Perplexity query was run for them, because web search cannot answer maintainer-choice or policy questions; each is marked accordingly.

1. "Who is the second independent rater?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** Selection of an independent rater is a project governance decision.

2. "What rule turns the §4 weights and per-function ratings into the §6 0–100 scores, including the hard-gate constraints? Nothing in this repository writes it down, so a second rater cannot reproduce §6.2 or re-derive F-3."
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** The scoring rule is an internal methodology question; the file itself notes nothing in this repository writes it down, and no external source defines this project's scoring.

3. "When is the CCX-PQ-002 revision closing F-1 to F-5 published, and who signs it off?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** Publication timing and sign-off are project governance decisions.

4. "Will DEC-PQ-0005 be accepted or replaced, and who is the rights holder and commercial-licence contact?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** DEC acceptance and rights-holder/licence-contact identity are internal decisions and factual details not publicly answerable via web search.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

The following qwen4 findings were merged after an adversarial Perplexity review of the key claims. Existing Perplexity-pass content above is preserved unchanged; corrections and qwen4 verdicts are recorded here.

**1. Second independent rater — REQUIRES MAINTAINER DECISION: AGREE.** No second rater is named anywhere; the only recorded identity is "the author" of the final review (review-final.md:204) and "Conceal maintainers (TBD)" (DECISIONS.md:17). Reviewer identity and assignment are governance decisions; confidence.md:58/:115 and roadmap.md:164 record the single-rater caveat. qwen4 AGREE; nothing external can resolve it.

**2. §4→§6 scoring rule — REQUIRES MAINTAINER DECISION / INTERNAL, AGREE with nuance.** Nothing written down in this repository defines the rule that turns §4 weights and per-function ratings into the §6 0–100 scores, including the hard-gate constraints (review-ink-2.md:137/:81/:87; plan:159/:346; formulaes.md:96). The ingredients exist and are verifiable internally: plan §4 weights (:41-122), Tier C cap (:90-96), §6.2 hard gates FC13/FC14/FC15 (:148-157), §6.3 (:161-174). A second rater cannot reproduce §6.2 or re-derive F-3 until the rule is written down. Classification nuance: the "nothing is written down" fact is INTERNAL (verified); the rule's adoption is maintainer-only. qwen4 AGREE; caveat — the rule may live off-repo or in a gitignored/private file, so "not written down" is verified against this repo, not the world.

**3. CCX-PQ-002 revision publication and sign-off — REQUIRES MAINTAINER DECISION: AGREE.** No revision is published (review-final.md:9/:204 — "not modified" through F-5; no committed revision; undated progress.md:29). Content at roadmap.md:165 and confidence.md:114. F-1–F-5 match job-05.md:9's descriptions (F-1 break-before-sunset contingency :72-80; F-2 size targets :82-106; F-3 stale §6.4 sensitivity :108-112; F-4 FC15 exemption :114-118; F-5 sunset height and procedure :120-134). qwen4 AGREE. F-3 re-derivation remains unknown pending rule — flag as UNVERIFIED.

**4. DEC-PQ-0005 accept/replace + rights holder/contact — split; AGREE with corrections.**
   - **DEC-PQ-0005 (licence) — REQUIRES MAINTAINER DECISION: AGREE.** Status Proposed (DECISIONS.md:195; open question at :229; conceal-core MIT vs CCX-PQ-002 AGPL-3.0-or-later at :203; roadmap.md:103). Licence block deliberately blank (plan §12.8 :341, licence block :368, code AGPL-3.0-or-later :369, ownership :370); no rights holder/contact is documented internally.
   - **Rights holder / contact — external lead, AGREE with nuance.** Perplexity confirmed **ccx@conceal.network** is a documented general project contact (conceal.network wiki + GitHub organization profile); it is **not a rights holder or legal contact**. The project documents no company or formal legal entity, states no one owns Conceal, and describes itself as community-driven (Conceal Developers, overseen by the Conceal Team; wiki lists division leads GiomarX7 (community) and Taegus (development), along with bomb-on and ThrownLemon). Publicly listed contributors/maintainers, not a single rights holder. ccx@conceal.network is a lead, not an answer — the maintainer must confirm the actual commercial-licence contact.
   - **Perplexity-pass audit: zero queries was incomplete.** Q4 has an external-fact component (contact identity) that Perplexity can answer; it did not run one. The correct verdict is that Q4 is split: DEC-PQ-0005 acceptance MAINTAINER-DECISION; the contact lead EXTERNAL-FACT answered via Perplexity (ccx@conceal.network, general project contact, not rights holder).

**Flags/constraints line — verified verbatim: AGREE.** P0-3 section carries no Flags line and no constraint (working assumption) line (roadmap.md:161-171; only P1-1/P2-1c/P2-3 carry constraint lines). The status note ("Fix F-1 to F-5 first", confidence 65, §11 gate) is accurate.

**Items not verified / still open:**
- Maintainer identity / second-rater identity — REQUIRES MAINTAINER DECISION (no identity in repo beyond "the author" and "Conceal maintainers (TBD)").
- Rule may live off-repo/gitignored — "not written down" verified against this repo only.
- F-3 re-derivation — UNVERIFIED (pending rule).
- Rights holder/contact — only the general contact ccx@conceal.network is documented; no single rights holder. Confirmation of the actual commercial-licence holder and contact is REQUIRES MAINTAINER DECISION.
