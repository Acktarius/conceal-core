# Job 09 — P1-3. Seed-proof cost

**Source:** docs/pq/roadmap.md § P1-3. Confidence: 30. Fork: no.

## Task to accomplish
Build a hash-based ZK proof of the seed derivation "including one Ed25519 scalar multiplication" (CCX-PQ-002 §10.2). The roadmap notes the real statement is larger than §10.2 says, and proposes: write the full statement (public inputs, witness, constraints) as a short doc under `docs/pq/`, implement it in the P1-1 harness, and measure early. Treat it as a late-recovery path, not the main migration route.

## Current state (Today)
The real statement is larger than §10.2 says:
- View secret `a = reduce(keccak(b))`.
- Derivation `8·a·R` (variable base).
- `Hs(derivation, index)`.
- Check `P = Hs·G + b·G`.
- Key image `(Hs + b)·hash_to_ec(P)`.

That is at least two variable-base and one fixed-base multiplication, a hash-to-curve map, and several Keccak calls. F-1 shows a discrete-log attacker spends without any seed proof.

## How to reach 88
- A reviewed statement.
- A decision on whether the legacy key image is in it.
- In-circuit Keccak and Ed25519 cost on the chosen stack.
- Prover time on target devices.
- The F-1 contingency written.

## Flags & constraints
Flags: Ed25519 (proven inside the circuit; legacy relation only). The roadmap lists no working-assumption constraint for P1-3.

## Open questions (gap)
1. Is the legacy key image a public input, or excluded?
2. Which public inputs exactly: the transaction public key, the output index and its encoding?
3. Who reviews the written statement under `docs/pq/`?
4. What does the F-1 contingency say ([review-final.md](review-final.md) F-1)?
5. Is the circuit checked against reference vectors produced by the existing C++ derivation code?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Is the legacy key image a public input, or excluded?" — (b) REQUIRES MAINTAINER DECISION. A statement-design choice; roadmap P1-3 lists it as open and its "To reach 88" requires "a decision on whether the legacy key image is in it." Not answerable via Perplexity.

2. "Which public inputs exactly: the transaction public key, the output index and its encoding?" — (b) REQUIRES MAINTAINER DECISION. Statement-design choice; the encoding of the output index is project-specific. Not answerable via Perplexity.

3. "Who reviews the written statement under `docs/pq/`?" — (b) REQUIRES MAINTAINER DECISION. Reviewer assignment is a process decision. Not answerable via Perplexity.

4. "What does the F-1 contingency say ([review-final.md](review-final.md) F-1)?" — (c) INTERNAL, answered from review-final.md §F-1. F-1: a discrete-log attacker spends legacy outputs using the published one-time public key and the key image `x·Hp(P)`; they need neither the seed, a published address, nor a forged seed proof, and the STARK's soundness is the hash proof, not curve hardness. After a public break every unmigrated output is in a race between owner and attacker; pulling the sunset forward stops honest ring-signature spends but does not claw back outputs an attacker already spent. The seed proof helps a late owner only while the one-time key has not been extracted. The plan needs a short contingency: what owners can do between a credible break and the sunset; the expected share of unmigrated supply; and the stranded-funds rule for outputs an attacker spends first. Phase 1 gating on seed-proof cost does not answer F-1.

5. "Is the circuit checked against reference vectors produced by the existing C++ derivation code?" — (b) REQUIRES MAINTAINER DECISION (process choice). Perplexity context: RFC 8032 §7.1 publishes Ed25519 test vectors covering 32-byte-seed-to-public-key derivation and 64-byte signatures (end-to-end vectors, not standalone scalar-multiplication results); Ed25519ctx and Ed25519ph have separate vectors. Source: rfc-editor.org/rfc/rfc8032.html. Whether the project cross-checks its circuit against vectors from its own C++ code is a process decision.
