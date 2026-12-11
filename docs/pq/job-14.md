# Job 14 — P2-1c. STARK spend layer and nullifier set in consensus

**Source:** docs/pq/roadmap.md § P2-1c. Confidence: 20. Fork: yes.

## Task to accomplish
Add a hash-based STARK membership layer over per-denomination note trees, with nullifiers replacing key images and a public sum check (CCX-PQ-002 §7.1.1). The roadmap proposes keeping the verifier behind a narrow C ABI selected by `crypto_suite_id`, so it can be swapped. Ship nullifier set and tree storage first with test vectors and reorg tests; the verifier last. Storage on MDBX after node slice 5.

## Current state (Today)
- Needs a verifier inside `Blockchain::checkTransactionInputs`, note trees, a nullifier set beside `m_spent_keys`, and reorg handling.
- No verifier library for a C++11 build. No audited circuit.

## How to reach 88
- P1-1 at 88.
- A verifier library callable from C++11 with a licence compatible with DEC-PQ-0005.
- An audit plan.
- A per-block verifier cost budget measured.
- Reorg tests.

## Flags & constraints
The roadmap lists no Flags line for P2-1c. Constraint (working assumption, not a decision): the tree stays C++11 (`CMAKE_CXX_STANDARD 11`). The verifier will probably be Rust behind the narrow C ABI proposed above, not a C++11 library inside the daemon. Under that assumption, "no verifier library for a C++11 build" stops being the blocker. The open items become an accepted Rust toolchain, the ABI and the FFI owner. No DEC accepts Rust yet.

## Open questions (gap)
1. Which verifier library, with which C ABI shape, and who owns the FFI layer?
2. What is the audit plan?
3. What per-block verifier budget is acceptable on low-end hardware (FC2)?
4. Which nullifier and membership relations does the verifier check (inherited from P1-1)?
5. Does the nullifier set ship before MDBX (node slice 5) or after?
6. Is the Rust working assumption accepted by a DEC? How is the Rust toolchain pinned and built on Linux, macOS, MSYS2 and Visual Studio?
7. Is the Rust verifier linked into `conceal-daemon` or run out of process, and what licence does its dependency tree carry under DEC-PQ-0005?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

Marks: (a) EXTERNAL-FACT — answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity; (c) INTERNAL — answered from or left open by repository source (not a Perplexity question).

1. "Which verifier library, with which C ABI shape, and who owns the FFI layer?" — (b) REQUIRES MAINTAINER DECISION (choice and owner). Perplexity context on candidates: Winterfell (MIT; research project, explicitly not audited), Plonky3 (MIT or Apache-2.0 depending on components; pre-1.0, no established core audit), Stwo (Apache-2.0; StarkWare's Circle-STARK prover, production use but no established audit of the library or a given circuit), Lurk (MIT; dormant, research-oriented), Sonobe (MIT; experimental folding-scheme library, not a standalone STARK prover). A C ABI wrapper is integration work; no candidate is established as audited for this use. Sources: crates.io/crates/winterfell; zkpick.com. The library, ABI shape and FFI owner are maintainer decisions.

2. "What is the audit plan?" — (b) REQUIRES MAINTAINER DECISION. Audit scope and plan are governance items; not answerable via Perplexity.

3. "What per-block verifier budget is acceptable on low-end hardware (FC2)?" — (b) REQUIRES MAINTAINER DECISION (budget). A cost budget is a policy choice; not answerable via Perplexity.

4. "Which nullifier and membership relations does the verifier check (inherited from P1-1)?" — (c) INTERNAL, left open by repository source. roadmap.md P1-1 lists the statement as an open question: "the nullifier and what binds it to the spend key, the note commitment, the tree hash, arity and depth, and the public inputs". The exact relations are not fixed anywhere in the repo; they remain a design decision inherited from P1-1. Not a Perplexity question.

5. "Does the nullifier set ship before MDBX (node slice 5) or after?" — (c) INTERNAL, answered from roadmap.md P2-1c. The roadmap proposes: "Ship nullifier set and tree storage first with test vectors and reorg tests; the verifier last. Storage on MDBX after node slice 5." So the proposal is nullifier set first, MDBX storage after node slice 5. Not a Perplexity question.

6. "Is the Rust working assumption accepted by a DEC? How is the Rust toolchain pinned and built on Linux, macOS, MSYS2 and Visual Studio?" — split. DEC acceptance: (b) REQUIRES MAINTAINER DECISION — no DEC accepts Rust yet; DEC-0004 judged a Rust toolchain a bad dependency for conceal-daemon (roadmap P1-1). Toolchain pinning and build: (a) EXTERNAL-FACT, via Perplexity. rustup supports a repository-level rust-toolchain.toml pinning the channel, components, targets and profile; Rust supports both Windows ABIs (MSVC for Visual Studio interoperability, GNU for MinGW/MSYS2); Tier 1 targets with official releases and testing include x86-64 Linux, x86-64 macOS, and x86-64 Windows MSVC and GNU. rust-toolchain.toml pins the toolchain but does not by itself make a build reproducible (lock Cargo.lock and pin build tools too). Sources: rust-lang.github.io/rustup/devel/print.html; doc.rust-lang.org/rustc/platform-support.html; rust-lang.github.io/rustup/installation/windows.html.

7. "Is the Rust verifier linked into `conceal-daemon` or run out of process, and what licence does its dependency tree carry under DEC-PQ-0005?" — (b) REQUIRES MAINTAINER DECISION (architecture and licence). The linking model and the dependency-tree licence compatibility under DEC-PQ-0005 (Proposed: merged code stays MIT; third-party libraries must be MIT-compatible) are project decisions. Perplexity context on library licences is recorded under Q1. Not answerable via Perplexity as a decision.
