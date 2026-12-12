# Job 22 — P3-1. External audit(s)

**Source:** docs/pq/roadmap.md § P3-1. Confidence: 55. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
The plan calls for at least two independent audits of the PQ work (§10.1, §11). The roadmap proposes auditing in slices as each lands — KEM combiner, wallet format, consensus verifier, circuit — with under-constraint tooling in CI. To reach 88 the job needs a budget, an auditor shortlist with circuit experience, and a frozen scope per slice.

## Current state (Today)
The roadmap provides no Today section for this job. Its status-table note is "Audit in slices", and its open questions note that the circuits live outside this repository.

## How to reach 88
- Budget.
- Auditor shortlist with circuit experience.
- Frozen scope per slice.

## Flags & constraints
The roadmap has no Flags line and no constraint (working assumption) line for this job.

## Open questions (gap)
1. What is the budget?
2. Which auditors with circuit experience are on the shortlist?
3. What is the frozen scope per slice (KEM combiner, wallet format, consensus verifier, circuit)?
4. Where does the under-constraint tooling run, given that the circuits live outside this repository?

## Status
Confidence 55, below the 88 bar for starting the job as written. The gap is the open questions above: budget, auditor shortlist, frozen scope per slice, and where the under-constraint tooling runs. Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "What is the budget?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. The budget is a project-funding decision; no external source can set it. Perplexity returned only general audit-pricing context, not a budget for this project: conventional DeFi audits are commonly about $25,000–$100,000; specialized ZK-circuit work is commonly estimated at roughly 80–120% above a comparable EVM audit (one 2026 guide lists ZK/highly specialized systems at $50,000–$120,000+); complex or multi-chain protocols $100,000–$250,000+; re-audit passes about $5,000–$20,000; rush premiums around 20–40%. Cost drivers Perplexity listed: lines of code in scope, logic density and novelty, number of contracts and integrations, manual cryptographic reasoning, and reviewer fluency in the circuit framework and underlying cryptography. Perplexity notes these are budget estimates, not a standardized price list. (Sources: sherlock.xyz audit-pricing market reference for 2026; shield.quillaudits.com; ginete.in pricing guide; cysoro.com.)

2. "Which auditors with circuit experience are on the shortlist?"
   - (i) EXTERNAL-FACT answered via Perplexity — firms with a public ZK/circuit audit track record: zkSecurity (audited Aleo, OpenVM, Zcash Orchard; public reports cover Bulletproofs and R1CS; lists post-quantum cryptography among its work areas); Trail of Bits (reviewed Axiom's Halo2 circuits and Scroll's zkEVM circuits; publishes cryptography research); NCC Group (reviewed Penumbra's R1CS circuits and Aleo's snarkVM; public history includes Zcash work); Least Authority (reviews of TACEO's Noir ownership-proof circuit and Lightec's zkBTC bridge cryptography); Veridise (ZK circuit and proof-system security, incl. the Scroll zkEVM ecosystem); ABDK Consulting (early ZK-SNARK circuit auditor, public zkSync work); Cryspen (formally verified cryptography and post-quantum implementations); Galois (formal verification of cryptographic code, post-quantum implementation work); Kudelski Security (cryptography audits, quantum-readiness assessments); Quarkslab (cryptography and secure-implementation research, incl. post-quantum work); atsec information security (FIPS 140-3/CAVP cryptographic-module validation — a compliance-testing record rather than ZK-circuit audits). Perplexity explicitly noted: the sources surfaced did not identify a clear, named public ring-signature audit, and a firm's broader cryptography or ZK experience should not be taken as evidence it has audited a particular ring-signature scheme. (Sources: pqaudit.org/auditors/; zksecurity.io/auditors/firms/; reports.zksecurity.xyz; blog.trailofbits.com/categories/cryptography/; leastauthority.com.)
   - (ii) REQUIRES MAINTAINER DECISION — which of these firms actually form the shortlist is a maintainer selection; Perplexity cannot make that choice.

3. "What is the frozen scope per slice (KEM combiner, wallet format, consensus verifier, circuit)?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. Audit scope is explicitly a governance/maintainer-choice item; the frozen scope for each slice must be set by the maintainer. No external source determines it.

4. "Where does the under-constraint tooling run, given that the circuits live outside this repository?"
   - REQUIRES MAINTAINER DECISION — not answerable via Perplexity. This is an internal CI/infrastructure decision about this repository's pipelines and the external circuit repository; no external source determines where this project's tooling runs.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Verified against the repo and external sources via qwen4 read-only verification plus sequential Perplexity adversarial audits (3 calls). All Perplexity-pass content above is preserved verbatim; this subsection is additive. Nothing here changes the job's maintainer-choice items.

#### Internal claims (repo facts) — all AGREE
- Roadmap P3-1 row (roadmap.md:78): `| P3-1 | ⬜ | External audit(s) | 3 | 55 | no | Audit in slices |`; table header roadmap.md:55; section header roadmap.md:394 — matches doc (confidence 55, fork no, note "Audit in slices").
- Plan: "at least two independent audits (§10.1, §11)" at roadmap.md:396 (underlying plan docs/pq/02_CCX-PQ-002...md:303 §10.1: "at least two independent audits and a bug bounty"; §11 roadmap table Phase 3 "External audit(s), bug bounty | Audit passed") — AGREE.
- Slices named at roadmap.md:397: "KEM combiner, wallet format, consensus verifier, circuit" + "Under-constraint tooling in CI" (roadmap.md:397; §11 refs at roadmap.md:403: circuits live outside this repository; consistent with roadmap.md:187 "no STARK, FRI, Merkle tree or algebraic hash code" in tree) — AGREE.
- P3-1 section (roadmap.md:394–404) has no Today line; roadmap.md:405 (P3-2) does — AGREE.
- No Flags / no constraint line in the P3-1 section (roadmap.md:394–404) — AGREE.
- Four open questions (job-22.md:20–23) verbatim match roadmap.md:400–403 — AGREE.
- Confidence 55 below the 88 bar (roadmap.md:394; confidence.md:9 "88 is the bar...") — AGREE.

#### Q1 — Budget — AGREE, with one DISAGREE (attribution)
Maintainer decision. External pricing facts AGREE against qwen4's findings: conventional DeFi audits ~$25,000–$100,000 (sherlock.xyz reference; cysoro.com mid-complexity $40k–$100k); ZK-circuit work estimated ~80–120% above comparable EVM audits (published benchmark, not a settled rule); re-audit passes ~$5,000–$20,000; rush premiums 20–40% (some guides give 30–50%); complex/multi-chain protocols $100,000–$250,000+ (sherlock: $250k+; cysoro: $150k+); cost drivers (LOC, logic density/novelty, integrations, manual crypto reasoning, reviewer fluency) — AGREE. DISAGREE: the "$50,000–$120,000+" ZK figure attributed to ginete.in/cysoro.com appears in kannaudits.com's 2026 guide; ginete.in lists complex protocols/ZK systems at $250,000–$500,000+ and cysoro.com does not carry the figure. Keep the ranges labeled estimates with the source spread noted.

#### Q2 — Auditor shortlist — AGREE (facts), maintainer selection stays REQUIRES MAINTAINER DECISION
Firm-capability facts verified: zkSecurity (Aleo synthesizer Oct 2023; OpenVM 2.0 — report June 9 2026, engagement March 27 2026; Zcash Orchard audit Jul 14 2026 for the Tachyon Foundation; Bulletproofs and R1CS coverage) — AGREE with date corrections; Trail of Bits (Axiom Halo2 — 2023 work, blog post 2025; Scroll zkEVM 2023) — AGREE; NCC Group (Penumbra R1CS implementation review, 2023 — cryptoservices.github.io; also zkSecurity's "Audit of Penumbra's Circuits" Jul 28 2023 — both engagements exist, not a contradiction) — AGREE; NCC Aleo snarkVM review (late summer 2023) — AGREE; Least Authority (TACEO Noir ownership-proof circuit; Lightec zkBTC bridge cryptography) — UNVERIFIED by adversarial audit (no supporting record in audit-source results; leastauthority.com cited by the report, treat as repo-cited but unverified); Veridise (Scroll ZkEVM engagement starting Jan 2023, ZK Circuits tag — scope caveat, not limited to constraint code) — AGREE; ABDK (early zk-SNARK auditor; zkSync audits from June 2020) — UNVERIFIED by adversarial audit (no supporting record; treat as repo-cited, unverified); Cryspen (libcrux ML-KEM/ML-DSA — broadly supported, but top-level APIs may not themselves be verified) — AGREE with caveat; Galois (qsafe: AES, SHA-3, Dilithium, XMMS) — UNVERIFIED by adversarial audit (no supporting record); Kudelski Security (quantum-computing security assessment service) — AGREE; Quarkslab (bug-hunting HQC implementations; narrow, engagement scope unconfirmed) — AGREE; atsec (FIPS 140-3 testing lab; CAVP algorithm validation; distinguish the two — not one validation) — AGREE with caveat; ring-signature negative claim — UNVERIFIED (statement about Perplexity's search results, appropriately hedged). Firm selection itself remains (ii) REQUIRES MAINTAINER DECISION.

#### Q3 — Frozen scope per slice — AGREE
Maintainer decision. Slice names fixed at roadmap.md:397; audit scope is governance; no external source determines it.

#### Q4 — Where under-constraint tooling runs — AGREE
Maintainer decision. Roadmap.md:397 already proposes "Under-constraint tooling in CI", narrowing the decision to which repository/pipeline runs it, given the circuits live outside this repository (roadmap.md:403, consistent with roadmap.md:187).

#### Perplexity adversarial audit findings (3 sequential calls)
- Pricing (call 1): all ranges broadly supported as planning estimates; ginete vs kannaudits distinction confirmed; rush premium 20–40% confirmed with 30–50% caveat; 80–120% ZK markup confirmed as published benchmark.
- Firm records (call 2): zkSecurity Aleo/OpenVM/Orchard dates corrected (Aleo synthesizer Oct 2 2023; OpenVM 2.0 report June 9 2026; Orchard Jul 14 2026 Tachyon Foundation); Trail of Bits Axiom work was 2023 (blog May 2025); Least Authority claims not substantiated by available results; Penumbra — both NCC Group (2023) and zkSecurity (Jul 28 2023) audited.
- Firm records (call 3): Veridise Scroll Jan 2023 (scope caveat); Cryspen libcrux (verified parts; top-level APIs may not be verified); Quarkslab HQC (narrow); Kudelski quantum-readiness (supported); atsec FIPS 140-3 vs CAVP (distinguish); ABDK/Galois claims unsupported.

#### Suggested corrections (for the maintainer to apply — not applied)
1. Q1 (job-22.md:31): re-attribute the "$50,000–$120,000+" parenthetical to kannaudits.com's 2026 guide, not ginete.in/cysoro.com; note ginete.in's complex-protocol range ($250k–$500k+) and cysoro.com's $150k+ figure to show the spread; add rush-premium 30–50% caveat.
2. Q2 (job-22.md:34): correct dates — OpenVM 2.0 report June 9 2026 (engagement March 27 2026); zkSecurity Orchard audit Jul 14 2026 (Tachyon Foundation); Trail of Bits Axiom work 2023 (blog May 2025); "zkSecurity lists post-quantum cryptography among its work areas" rests on the third-party directory (zksecurity.xyz homepage lists ZKP/MPC/FHE only).
3. Q2: keep Least Authority, ABDK, Galois as UNVERIFIED (repo-cited) — flag as unverified, not fact.
4. Q2: ring-signature negative claim stays hedged as a statement about Perplexity's search.
5. Q4: note that roadmap.md:397 already proposes "in CI", narrowing the decision to which repository/pipeline runs it.

#### Items not verified
Least Authority TACEO/Lightec claims; ABDK zkSync dates; Galois qsafe project; ring-signature absence claim — all unverified by the adversarial audit; retained as hedged.
