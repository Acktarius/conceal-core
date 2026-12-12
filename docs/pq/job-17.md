# Job 17 — P2-1f. Circuit breaker

**Source:** docs/pq/roadmap.md § P2-1f. Confidence: 45. Fork: yes. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Build a circuit breaker that stops a failing proof type, per FC12 "pause, roll back, pull the sunset forward" (§7.1.4). The proposed approach limits the breaker to "reject new transactions of suite N after height H", so it cannot move funds; the status table notes it is suite-scoped only. Simplest form: a release. If a no-release breaker is wanted, a threshold of ML-DSA-65 maintainer keys signs the message (OpenSSL 3.5 or later), with an expiry, delivered like checkpoints; P-384 only as a stopgap. To reach 88: a DEC choosing release-only, or naming key holders, threshold, scope, expiry, and node behaviour on an unsigned or conflicting message.

## Current state (Today)
- No runtime switch.
- Tools are a hard-fork release and checkpoints.

## How to reach 88
- A DEC choosing release-only, or naming key holders, threshold, scope, expiry, and node behaviour on an unsigned or conflicting message.

## Flags & constraints
No Flags line and no constraint (working assumption) line in the roadmap's P2-1f section; no flagged algorithms are listed for this job. Status-table note: suite-scoped only.

## Open questions (gap)
1. Release-only, or a signed message?
2. If signed: which key holders, what threshold, what expiry, and what does a node do on an unsigned or conflicting message?
3. The breaker filters on `crypto_suite_id`. Is P2-1a's first PR its prerequisite?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity. Roadmap status remains ⬜.

## Answers (Perplexity pass)

Perplexity pass run 2026-12-11. Markings: (a) EXTERNAL-FACT answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity. Where a question is a decision, the external facts Perplexity returned are listed as decision input only, not as the answer.

1. "Release-only, or a signed message?" — (b) REQUIRES MAINTAINER DECISION. Perplexity tradeoffs: release-only (new binary/fork) means no standing key can unilaterally change consensus behavior and the change is explicit and reviewable, but it is slow to build, distribute, and coordinate, which can be dangerous during an active cryptographic failure, and non-upgrading nodes may diverge or reject the new rules. A runtime signed control message reacts quickly and supports staged deprecation or emergency stop, but creates a high-value control surface — compromised, misused, or disputed keys can halt valid activity or split the network — and its authorization, scope, timing, replay protection, and node-adoption rules must be unambiguous. Perplexity stresses a runtime message is not automatically consensus: every validating node must apply the same authorization and state-transition rules, or nodes diverge.

2. "If signed: which key holders, what threshold, what expiry, and what does a node do on an unsigned or conflicting message?" — Split:
   - (a) EXTERNAL-FACT: OpenSSL 3.5 does support standardized ML-DSA (FIPS 204: ML-DSA-44, ML-DSA-65, ML-DSA-87) through its default and FIPS providers, with one-shot signing and verification; it does not provide pre-hash ML-DSA as a built-in mode. This confirms the job's premise that ML-DSA signing of the breaker message is available from OpenSSL 3.5 or later.
   - (b) REQUIRES MAINTAINER DECISION for key holders, threshold, expiry, and node behaviour. Perplexity's documented patterns: a fixed signer set with a k-of-n threshold (e.g. 3-of-5 tolerates unavailable or compromised keys without relying on one signer; Cosmos supports threshold multisig keys, Aragon's multisig governance uses a fixed member list and minimum-approval count); signatures bound to the exact action and chain context with replay and duplicate-signer protection; approvals either recorded on-chain individually or aggregated off-chain. Expiry is system-dependent: voting/execution windows, transaction deadlines, block-height timeouts, or no explicit expiry — no universal convention.

3. "The breaker filters on `crypto_suite_id`. Is P2-1a's first PR its prerequisite?" — (b) REQUIRES MAINTAINER DECISION (project PR ordering; Perplexity cannot establish this repository's conventions). Perplexity's general principle: a gate filtering by suite ID needs a stable registered identifier, a consensus/protocol definition of what the ID means, consistent labelling by transaction producers, and defined behaviour for unknown IDs; the suite-ID abstraction PR therefore usually lands first or alongside the gate's foundational work. That is a sensible dependency order but not a universal rule — teams may develop against a temporary interface or merge both changes together.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Read-only qwen4 verification (`llamacpp/qwen4-35b-a3b-hermes` via opencode_2) of the Perplexity pass and the open questions above. Verdicts: AGREE / DISAGREE / UNVERIFIED, with citations. REQUIRES MAINTAINER DECISION items are left unanswered as facts.

#### Current state (Today) — verification

- "No runtime switch." — AGREE. No circuit-breaker code exists (grep for `breaker|circuit` in `src/` returns zero matches); no `crypto_suite_id` in code (only unrelated `VER_SUITE_*` Windows masks in src/Common/Util.cpp:150-216); consensus changes are compile-time `const uint64_t` in src/CryptoNoteConfig.h:108-128 consumed at src/CryptoNoteCore/Currency.cpp:1424-1428; RPC surface exposes no consensus toggle (COMMAND_RPC_* get/send/mining-control only; UPGRADE_HEIGHT is an output field); transaction versions fixed 1-2 (CryptoNoteConfig.h:162-163; serializer throws on anything higher in CryptoNoteSerialization.cpp:186-188); checkpoints load at daemon start (Daemon.cpp:222-224).
- "Tools are a hard-fork release and checkpoints." — AGREE, one nuance: `tools/` holds only shell scripts plus checkpoint data (`deploy.sh` clone/build/install bootstrap, `fetch_checkpoints.sh` block-hash fetcher, `make_swap.sh`, two `checkpoints_2026*` output dirs); release distribution is via the `deploy.sh` bootstrap path, not a release-signing tool; "delivered like checkpoints" inherits the checkpoint delivery path's startup-time property (hardcoded CHECKPOINTS/TESTNET_CHECKPOINTS plus DNSSEC records from checkpoints.conceal.id/testpoints.conceal.id, Checkpoints.cpp:116-160; trust anchor `IN DS 1615 13 2 …` in CryptoNoteConfig.h:231-235; algorithm 13 = ECDSA P-256 SHA-256 digest type 2 per IANA/RFC 6605).

#### Q1 — Release-only, or a signed message?

**AGREE — correctly REQUIRES MAINTAINER DECISION, left unanswered.** The repo itself frames this as open (roadmap.md:335; confidence.md:245-248; confidence.md:53 lists P2-1f among DEC-gated jobs). The Perplexity tradeoff text (job-17.md:30) is qualitative decision input, not a repo fact; the one quasi-factual sentence ("a runtime message is not automatically consensus") is a general principle, correctly not presented as a repo convention.

#### Q2 — If signed: key holders, threshold, expiry, node behaviour

- (a) EXTERNAL-FACT — **AGREE** with a narrowing caveat. OpenSSL 3.5 added ML-DSA-44/65/87; primary OpenSSL 3.5 man pages (EVP_PKEY-ML-DSA(7), EVP_SIGNATURE-ML-DSA(7), docs.openssl.org/3.5) confirm: implementations support key generation and one-shot sign and verify; algorithm names correspond to FIPS 204 Section 4 Table 1 parameter sets; "OpenSSL does not support Pre Hash ML-DSA Signature Generation" (one-shot only, external pre-hash workaround possible via message-encoding=0/mu=1); HISTORY: added in OpenSSL 3.5. OpenSSL 3.5 Series Release Notes (8 Apr 2025): "Support for PQC algorithms (ML-KEM, ML-DSA and SLH-DSA)". Caveats: (i) Perplexity could not establish that each variant is available in BOTH providers in every 3.5 build — narrow to "OpenSSL 3.5 added the three variants; confirm provider availability and applicable FIPS validation for the exact build" (FIPS Provider 3.5.9 blog confirms FIPS 140-3 validation including post-quantum; 3.5.0 approval status not verified). (ii) Repo context: conceal-core does not currently link OpenSSL (no OpenSSL in CMakeLists.txt; cmake/Unbound.cmake:61-81 hints an OpenSSL root as a libunbound dependency) — OpenSSL 3.5+ is a new dependency, already tracked as cross-cutting (confidence.md:56). (iii) The "no prehash" claim is accurate as a built-in mode; an external pre-hash workaround exists (docs describe message-encoding=0).
- (b) Key holders / threshold / expiry / node behaviour — **AGREE** — correctly REQUIRES MAINTAINER DECISION. Cosmos-sdk multisig (threshold k-of-n) verified as a general pattern (cosmos-sdk crypto/keys/multisig/multisig.go; ADR-028 for multisig addresses) — Perplexity could not source ADR-028 specifically; treat ADR-028 attribution as UNVERIFIED, keep the cosmos-sdk code reference as the substantiated general pattern. Aragon's "fixed member list and minimum-approval count" — **UNVERIFIED** (no primary source; decision input only, carries no weight). The "3-of-5 tolerates unavailable/compromised keys" arithmetic is labeled an example; acceptable.

#### Q3 — `crypto_suite_id` / P2-1a prerequisite

**AGREE — correctly REQUIRES MAINTAINER DECISION (PR ordering), left unanswered; all repo facts check out.** `crypto_suite_id` does not exist (see §1); P2-1a is ⬜ (roadmap.md:68), its first PR "adds version 3 and `crypto_suite_id` behind a PQ height, with no new cryptography and serialization round-trip tests" (roadmap.md:259). DEC-PQ-0007 (Status: Proposed, DECISIONS.md:280-297) puts `crypto_suite_id` in the v3 transaction prefix and explicitly ties it to the breaker: "Per-transaction suites let one block mix suites during a transition and **let a breaker retire one suite**" (DECISIONS.md:301). So the repo's own proposed decision makes the suite-ID format the enabling prerequisite for suite-scoped retirement — but whether the breaker must wait for it, ship alongside, or develop against a temporary interface is PR ordering: maintainer-only. Observation (not a job-17 defect): DEC-PQ-0007 "Related work" names only P2-1a and P2-3 (DECISIONS.md:285); no DEC entry names P2-1f, though confidence.md:53 lists P2-1f among DEC-gated jobs; no breaker-specific DEC exists in DECISIONS.md (grep for breaker/circuit/P2-1f finds none — closest links are DEC-PQ-0007 :301 and DEC-PQ-0004 FC12 pull-forward :168).

#### Other premise checks

- Header metadata — AGREE: "Confidence: 45. Fork: yes." matches roadmap.md:73 (`| P2-1f | ⬜ | Circuit breaker | 2 | 45 | yes | Suite-scoped only |`).
- FC12 attribution — AGREE with nuance: FC12 is defined in CCX-PQ-002 §4.3 constraint table :114 (`| FC12 | Circuit breaker (pause, roll back, pull the sunset forward) | 8 |`); there is no literal "7.1.4" heading — §7.1 "Components" item 4 (:207) is "Consensus: ... circuit breaker able to stop a failing proof type"; roadmap uses the same shorthand (roadmap.md:332), job is faithful to source. Weight 8 verified in-repo (:114; also review-qwen.md:29 and review-ink-1.md:69).
- "reject new transactions of suite N after height H" / "cannot move funds" — AGREE: matches roadmap.md:334, formula `reject(tx) = (suite(tx) = N) ∧ (height ≥ H)` (formulaes.md:326-330), and confidence.md:251 ("The breaker must not be able to move funds — scope is rejection of new transactions only").
- "delivered like checkpoints" — AGREE (with startup-time nuance noted above).
- "P-384 only as a stopgap" — AGREE as faithful restatement of roadmap.md:334; consistent with AU-1 "P-384 or RSA-3072 stopgap" (roadmap.md:58) and P2-1g's DS 13→14 move (roadmap.md:345); IANA 14 = ECDSA P-384 SHA-384 (RFC 6605). (Context: IANA now lists 18 = ML-DSA-44 via draft-westerbaan-dnssec-mldsa-03 — relevant to P2-1g, not this job.)
- "Flags & constraints: no Flags line; no constraint line; no flagged algorithms" — AGREE (P2-1f section roadmap.md:330-339 contains only Plan/Today/Proposed/To reach 88/Open questions; contrast P2-1b's Flags :276 and P2-1c's Constraint :292). Status-table note "suite-scoped only" — AGREE (roadmap.md:73).
- "Perplexity pass run 2026-12-11" — AGREE (job-17.md added in 3e3d57d7, 2026-12-11, "docs(pq): add per-job roadmap pages with Perplexity answers").
- Cross-doc consistency — AGREE (confidence.md:243-251; formulaes.md:324-334 match the job framing).

#### Items not verified / still open

1. Aragon multisig governance pattern (job-17.md:34 decision input) — UNVERIFIED; no primary source found. Does not affect any answer status.
2. ML-DSA FIPS-approval indicator in the exact 3.5.0 build — not verified (FIPS 140-3 validation including post-quantum confirmed only for FIPS Provider 3.5.9). Premise does not rest on it.
3. Cosmos ADR-028 attribution — UNVERIFIED (Perplexity found no source); cosmos-sdk multisig code reference (multisig.go) substantiates the general k-of-n pattern.
4. Original Perplexity transcript — not in the repo; verified recorded answers against primary sources, not raw pass output.
5. Q1, Q2(b), Q3 remain REQUIRES MAINTAINER DECISION — explicitly unanswered as facts. No document in the repo answers them (DEC-PQ-0007 is Proposed; no breaker DEC exists).
6. Minor doc inconsistency (not a job-17 defect): confidence.md:53 counts P2-1f as DEC-gated, but no DEC entry in DECISIONS.md names P2-1f (closest: DEC-PQ-0007 :301, DEC-PQ-0004 :168).

#### Perplexity audit findings

Sequential Perplexity (2026-12-12) adversarial pass: (1) OpenSSL 3.5 ML-DSA support — PARTIAL SUPPORT: three variants added in 3.5 (FIPS provider docs list them as added in that release); availability in both providers in every 3.5 build NOT established — narrow claim to "OpenSSL 3.5 added the three ML-DSA variants; confirm provider availability and applicable FIPS validation for the exact build"; one-shot signing and no-built-in-prehash details NOT independently verified by Perplexity (kept per qwen4's man-page citations, flagged as needing version-specific doc check). (2) 3.5 release notes statement — SUPPORTED (openssl-3.5-notes; NEWS.md). (3) RFC 6605/IANA algorithm numbers — SUPPORTED (RFC 6605; IANA registry). (4) Cosmos SDK/ADR-028 attribution — REJECTED as stated (no source found); keep cosmos-sdk code reference as the general pattern, flag ADR-028 attribution as UNVERIFIED. (5) Aragon pattern — UNVERIFIED; do not accept as confirmed. (6) FC12 definition/§7.1 item 4 — UNVERIFIED by Perplexity; verified in-repo directly (§4.3 :114; §7.1 item 4 :207). (7) SP 800-227 relevance — UNVERIFIED; not relevant here (FC12 is a CCX-PQ-002 constraint, not an SP 800-227 concept).

#### Suggested corrections

- Job text/job file unchanged (accurate); no edits made.
- Recommended wording for Q2(a) external-fact sub-claim (file unchanged, for maintainer awareness): "OpenSSL 3.5 added ML-DSA (ML-DSA-44/65/87); confirm provider availability and FIPS validation for the exact build" — the current Perplexity-pass sentence is too broad on "default and FIPS providers" per Perplexity's audit.

**Bottom line:** the job file is accurate; every internal/repo claim checks out; the one external fact (OpenSSL 3.5 ML-DSA) is confirmed by primary OpenSSL 3.5 documentation and FIPS 204, with a narrowing caveat on per-provider availability; the three maintainer-decision items are left unanswered correctly.
