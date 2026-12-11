# Job 16 — P2-1e. Wallet file format and migration state

**Source:** docs/pq/roadmap.md § P2-1e. Confidence: 75. Fork: no.

## Task to accomplish
Implement an authenticated-encryption wallet file format plus a migration state machine (§6.5, §8.1), with pq-conceal's wallet file v8 (Argon2id plus XChaCha20-Poly1305) as reference. The proposed approach: libsodium `crypto_pwhash` (Argon2id) and `crypto_aead_xchacha20poly1305_ietf`; a new container version that reads the old file and writes the new one; its own PR before any PQ key exists, because it improves integrity and KDF strength on today's chain. Symmetric only; no PQ claim. The status table notes it ships before PQ keys. To reach 88: a DEC on library, pin and Argon2id limits; upgrade and rollback path; tests that old files still open; both engines and `walletd` covered. The roadmap cites arXiv 2606.07341 (method only): an AEAD swap is a local change checked by an encrypt/decrypt test, and AEAD does not make the wallet quantum-safe by itself.

## Current state (Today)
- Wallet container: `chacha8` keyed by `cn_slow_hash_v0(password)` (no AEAD, no tunable KDF).
- Two wallet engines (`src/Wallet`, `src/WalletLegacy`) plus `walletd` (`src/PaymentGate`).

## How to reach 88
- A DEC on library, pin and Argon2id limits.
- Upgrade and rollback path.
- Tests that old files still open.
- Both engines and `walletd` covered.

## Flags & constraints
No Flags line and no constraint (working assumption) line in the roadmap's P2-1e section; no flagged algorithms are listed for this job.

## Open questions (gap)
1. Which libsodium version, and which Argon2id OPSLIMIT and MEMLIMIT (DEC)?
2. Which container version number? `WalletGreen` writes version 6 today; "v8" is the reference project's numbering.
3. What is the rollback path: can older binaries open the new file, or is a backup kept?
4. Is `WalletLegacy` upgraded or kept read-only? It has its own `chacha8` serializer.
5. Are both the per-record key encryption and the cache encryption in `WalletGreen` covered?
6. `walletd` constructs `WalletGreen` and has no container of its own. Does it need anything beyond tests?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity. Roadmap status remains ⬜.

## Answers (Perplexity pass)

Perplexity pass run 2026-12-11. Markings: (a) EXTERNAL-FACT answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity. Where a question is a decision, the external facts Perplexity returned are listed as decision input only, not as the answer.

1. "Which libsodium version, and which Argon2id OPSLIMIT and MEMLIMIT (DEC)?" — (b) REQUIRES MAINTAINER DECISION (the question is an explicit DEC). External-fact input from Perplexity: the latest stable libsodium is 1.0.22-stable, released 5 December 2026 (download.libsodium.org/libsodium/releases). libsodium's Argon2id presets are INTERACTIVE (opslimit 2, memlimit 64 MiB), MODERATE (3, 256 MiB), and SENSITIVE (4, 1 GiB) (libsodium.gitbook.io/doc/password_hashing/default_phf). The OWASP Password Storage Cheat Sheet's current Argon2id minimum is 19 MiB memory, 2 iterations, parallelism 1; Perplexity notes libsodium's `opslimit` is not the same knob as Argon2's t/m/p and `opslimit = 2` must not be treated as equivalent to OWASP's t=2 configuration (cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html).

2. "Which container version number? `WalletGreen` writes version 6 today; 'v8' is the reference project's numbering." — (b) REQUIRES MAINTAINER DECISION; the number is project-specific. Perplexity found no universal convention. Common practice: separate the container format version from the encryption scheme; bump the format version only when structure or interpretation changes, and store an explicit cipher/KDF identifier plus parameters (salt, nonce, work factor) alongside the payload; readers accept known older versions and fail closed on unknown newer versions rather than guessing the format from ciphertext.

3. "What is the rollback path: can older binaries open the new file, or is a backup kept?" — (b) REQUIRES MAINTAINER DECISION. External facts from Perplexity: an older binary generally cannot be assumed to open a wallet after a newer version has rewritten or migrated it; forward compatibility (new reads old) is preserved, backward compatibility is not guaranteed. Common practices: back up before changing anything (Bitcoin Core documents a fresh backup after encryption or migration); migrate to a new file rather than overwrite, retaining the original; explicit version markers and fail-closed on unknown formats; dual-write only for a concrete compatibility requirement; document downgrade limits and test rollback on a copy. Monero reads older encryption variants and upgrades them on rewrite — forward migration, not a downgrade guarantee.

4. "Is `WalletLegacy` upgraded or kept read-only? It has its own `chacha8` serializer." — (b) REQUIRES MAINTAINER DECISION. Perplexity: no universal rule; the common safe pattern is to keep the legacy reader as an import/conversion path, stop writing the legacy format, and deprecate the legacy path once a supported migration route exists. Examples returned: bitcoinj (Java-serialized wallets migrated to Protocol Buffers, Java serialization supported for one release before compatibility broke); Bitcoin Core's `migratewallet` RPC (creates a legacy backup, documents lost legacy functionality); Electrum/BTCPrivate (one-way conversion to a new JSON format older software cannot read); Monero's wallet3 strategy (keeps `wallet2` largely unmodified, marks it deprecated).

5. "Are both the per-record key encryption and the cache encryption in `WalletGreen` covered?" — (b) REQUIRES MAINTAINER DECISION. Perplexity's pattern for such designs: treat wallet records and the disk cache as two separately versioned encrypted stores even when they share a password (Monero derives a distinct cache-encryption key from the password-derived key); provide versioned readers and writers for both layers; migrate each layer only if its scheme actually changes; make the two-file update recoverable (write to temporary paths, verify reopen, then replace, with recorded migration state and backups); test the combined lifecycle with fixtures for old+old, mixed-version, and new+new pairs.

6. "`walletd` constructs `WalletGreen` and has no container of its own. Does it need anything beyond tests?" — (b) REQUIRES MAINTAINER DECISION. Perplexity's operational checklist for a daemon wrapping a wallet library, beyond tests: version detection and compatibility validation at startup; a migration policy (automatic on open vs explicit command, retry-safe, concurrency-safe, with progress/failure states); a verified restorable backup before any one-way migration; documented rollback/downgrade behavior and required restore path; atomicity of the migration write. Whether `walletd` needs more than tests is a project choice.