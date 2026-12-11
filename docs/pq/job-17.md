# Job 17 — P2-1f. Circuit breaker

**Source:** docs/pq/roadmap.md § P2-1f. Confidence: 45. Fork: yes.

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