# Job 16 — P2-1e. Wallet file format and migration state

**Source:** docs/pq/roadmap.md § P2-1e. Confidence: 75. Fork: no. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Implement an authenticated-encryption wallet file format plus a migration state machine (§6.5, §8.1), with pq-conceal's wallet file v8 (Argon2id plus XChaCha20-Poly1305) as reference. The proposed approach: libsodium `crypto_pwhash` (Argon2id) and `crypto_aead_xchacha20poly1305_ietf`; a new container version that reads the old file and writes the new one; its own PR before any PQ key exists, because it improves integrity and KDF strength on today's chain. Symmetric only; no PQ claim. The status table notes it ships before PQ keys. To reach 88: a DEC on library, pin and Argon2id limits; upgrade and rollback path; tests that old files still open; both engines and `walletd` covered. The roadmap cites arXiv 2606.07341 (method only): an AEAD swap is a local change checked by an encrypt/decrypt test, and AEAD does not make the wallet quantum-safe by itself. Roadmap citation, carried over verbatim on 2026-12-12: **Citation:** [arXiv 2606.07341](https://arxiv.org/html/2606.07341) treats an AEAD swap as a local change, checked by an encrypt/decrypt test. Here the change is local too: swap the container cipher and add a test that an old wallet file still opens. AEAD is symmetric; it does not make the wallet quantum-safe by itself.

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

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Read-only qwen4 verification (`llamacpp/qwen4-35b-a3b-hermes` via opencode_2) of the Perplexity pass and the open questions above. Verdicts: AGREE / DISAGREE / UNVERIFIED, with citations. All six questions are marked REQUIRES MAINTAINER DECISION — the verdicts below apply only to the factual claims embedded in each answer; no DEC is answered as fact.

#### Current state (Today) — verification

- `chacha8` keyed by `cn_slow_hash_v0(password)` — AGREE (src/crypto/chacha8.h:45-49 `generate_chacha8_key` → `cn_slow_hash_v0(context, password…)`; used at src/Wallet/WalletGreen.cpp:918,1258).
- No AEAD — AGREE (grep across src/: no libsodium/AEAD/XChaCha20-Poly1305/Argon2; only borrowed `sodium_memzero`/`sodium_compare` in src/crypto/crypto-util.h:6,16-18).
- No tunable KDF — AGREE (grep `kdf`/`rounds` in src/Wallet/, src/WalletLegacy/, src/crypto/chacha8.h: zero hits; no work-factor parameter exists in the wallet file format).
- Two engines + `walletd` — AGREE (src/Wallet = WalletGreen; src/WalletLegacy = own serializer; walletd constructs WalletGreen at src/PaymentGateService/PaymentGateService.cpp:227 and src/PaymentGate/WalletService.cpp:422; target `conceal-walletd` at src/CMakeLists.txt:81,97).
- Other premise checks — AGREE: job-16.md:19 ("No Flags line and no constraint line in the roadmap's P2-1e section") matches roadmap.md:315-328 (neither); the six roadmap open questions match job-16.md:22-27 verbatim; roadmap cites arXiv 2606.07341 method-only (roadmap.md:321); formulaes.md:307 already records the next container version as 7 (repo constants V2=6 at src/Wallet/WalletSerializationV2.h:56-57; V1=5 at src/Wallet/WalletSerializationV1.cpp:267).

#### Q1 — libsodium version, OPSLIMIT/MEMLIMIT (DEC — left unanswered)

- **Release date — DISAGREE.** job-16.md:36 says "released 5 December 2026". The libsodium releases listing (download.libsodium.org/libsodium/releases) dates `libsodium-1.0.22-stable.tar.gz` **11-Dec-2026 14:23** (Windows -stable builds 12-Dec-2026). The version (1.0.22-stable) is right; the date is wrong. **Correction:** read the 11-Dec-2026 tarball timestamp as the archive/release timestamp, not 5 December.
- **Presets — AGREE.** INTERACTIVE (opslimit 2, memlimit 64 MiB) / MODERATE (3, 256 MiB) / SENSITIVE (4, 1 GiB) — confirmed in libsodium header `src/libsodium/include/sodium/crypto_pwhash_argon2id.h` (OPSLIMIT_INTERACTIVE 2U / MEMLIMIT_INTERACTIVE 67108864U; MODERATE 3U/268435456U; SENSITIVE 4U/1073741824U) and the gitbook default_phf doc.
- **OWASP minimum — AGREE.** OWASP Password Storage Cheat Sheet: minimum 19 MiB memory, 2 iterations, parallelism 1 (citing RFC 9106 §3.1). Note: OWASP's is a password-storage recommendation, not RFC 9106's own recommended profile.
- **opslimit vs t/m/p — DISAGREE (material error in the recorded answer).** The recorded answer warns that libsodium's `opslimit` "is not the same knob as Argon2's t/m/p and `opslimit = 2` must not be treated as equivalent to OWASP's t=2 configuration". **That is itself unfounded.** libsodium master `src/libsodium/crypto_pwhash/argon2/pwhash_argon2id.c` calls `argon2id_hash_raw((uint32_t) opslimit, (uint32_t) (memlimit / 1024U), (uint32_t) 1U, …)` — **opslimit is passed directly as Argon2's iteration count t**, memlimit maps bytes→KiB (÷1024), and parallelism is hard-coded to 1. **Consequence: `opslimit = 2` IS t = 2**, and libsodium's INTERACTIVE preset (t=2, m=64 MiB, p=1) already meets/exceeds the OWASP minimum (t=2, 19 MiB, p=1). Perplexity audit corroborated the INTERACTIVE settings exceed the OWASP memory minimum (with t=2, p=1), though it could not verify the exact source-level mapping — the mapping was verified directly against libsodium source (raw call site confirmed).

#### Q2 — container version number (DEC — left unanswered)

- Repo facts — AGREE: WalletGreen writes version 6 today (src/Wallet/WalletSerializationV2.h:56-57); "v8" is the reference project's numbering (CCX-PQ-002 :195,:252; formulaes.md:307).
- "Perplexity found no universal convention" plus the listed "common practices" — **UNVERIFIED as stated** (generic, no cited source). One component is corroborated by the repo itself: fail-closed on unknown newer versions is current behavior (src/Wallet/WalletGreen.cpp:1276 rejects `version > SERIALIZATION_VERSION`; :1268 converts `< MIN_VERSION` through V1).

#### Q3 — rollback path (DEC — left unanswered)

- Bitcoin Core fresh backup after migration — **AGREE (primary source).** bitcoin/bitcoin master `doc/managing-wallets.md`, "Migrating Legacy Wallets to Descriptor Wallets": "After migrating, a new backup of the wallet(s) will need to be created"; the original is kept as `<name>-<timestamp>.legacy.bak`.
- Backup after encryption — **AGREE with nuance.** Current `managing-wallets.md` does not say "fresh backup after encryption"; it deprecates `encryptwallet` outright. The underlying fact is confirmed by Bitcoin Core #36387 via Bitcoin Optech Newsletter #433 (2026-11-27): encryption "can also generate a new seed, so earlier backups may not be able to recover funds sent to newly generated addresses." Substance holds; "Bitcoin Core documents" is loose for the encryption half.
- Monero forward migration — **AGREE.** monero-docs wallet-files.md, "File encryption": "Very old wallets encrypted their files with ChaCha8, or derived the cache key from the wallet's secret keys instead of the password. Monero can still read these files, and upgrades them when it rewrites them." Notable: Monero's legacy scheme (ChaCha8 + CryptoNight KDF) is essentially conceal-core's current scheme — the closest precedent for this job.
- "Older binary cannot be assumed to open a wallet after a newer version has rewritten it" — **UNVERIFIED** (generic universal claim, no source), though consistent with observed fail-closed behavior in Bitcoin Core and Monero.

#### Q4 — WalletLegacy upgraded or read-only (DEC — left unanswered)

- Repo fact (own chacha8 serializer) — AGREE: src/WalletLegacy/WalletLegacySerializer.cpp:28 (`WALLET_SERIALIZATION_VERSION = 2`), own chacha8 encrypt/decrypt at :96-107 and :228-235.
- bitcoinj example — **AGREE.** bitcoinj.org release notes, Version 0.4: "Protocol buffers are now a supported serialization format for the wallet. Java serialization will continue to be supported for the next release, and then we'll start breaking serialize compatibility."
- Bitcoin Core migratewallet example — **AGREE** on the backup (`.legacy.bak`, above); "documents lost legacy functionality" is loose phrasing — the doc says migration is best-effort and descriptor wallets can't hold both private keys and watch-only scripts, not that functionality is formally "lost."
- Electrum/BTCPrivate example — **UNVERIFIED / not found.** No source located; Electrum's storage is pickle-based (`.dat`/`.wallet`) with a "storage upgrade" mechanism (Electrum git log), not a documented JSON conversion; nothing found for BTCPrivate at all. Treat as unsupported Perplexity output; recommend striking or re-sourcing it.
- Monero wallet3 example — **UNVERIFIED, partially contradicted.** monero-project/monero issue #8157 (2022) proposed wallet3 as "a reasonably thin layer above wallet2, with that former class still doing almost [everything]" — supports "largely unmodified" only as a proposal scenario; no source for "marks it deprecated"; and an Oct-2026 report (monero.forum thread "Monero Wallet Development: Replacing wallet2", linking a hivesuite article) describes active work replacing wallet2 in both CLI and RPC interfaces with the Wallet API — the opposite of keeping it unmodified. Recommend rewording to the issue-#8157 proposal framing or dropping it.

#### Q5 — per-record key encryption and cache encryption coverage (DEC — left unanswered)

- Repo facts (both layers exist in WalletGreen) — AGREE: per-record `encryptKeyPair`/`decryptKeyPair` (src/Wallet/WalletGreen.cpp:643-672, 623-640); cache `saveWalletCache` :815, `encryptAndSaveContainerData` :1208-1223, `loadAndDecryptContainerData` :1133-1143; password-change re-encrypt :1493-1504; `exportWallet` uses an empty-password key when `encrypt=false` (:1039) — a third key-derivation case the migration must handle.
- Monero distinct cache-encryption key — **AGREE.** monero-docs wallet-files.md: cache "encrypted with a separate key, the Keccak hash of the password-derived key followed by a domain separator byte (`0x8D`)."
- Temp-file pattern — corroborated pattern: Monero writes `<walletname>.new`/`.keys.new` temp files that "replace the existing files once the write has completed, so a crash during saving does not corrupt the wallet" (same doc, "Temporary and recovery files").
- Remaining recommendations (versioned readers per layer, mixed-version fixtures, recorded migration state) — **UNVERIFIED** as external facts (generic design advice, no source).

#### Q6 — walletd beyond tests (DEC — left unanswered)

- Repo facts (walletd constructs WalletGreen and has no container of its own) — AGREE: PaymentGateService.cpp:227, WalletService.cpp:422; no wallet serialization code under src/PaymentGate* / src/PaymentGateService*.
- The operational checklist (startup version validation, migration policy, verified restorable backup, atomicity) — **UNVERIFIED** as external facts (generic advice, no source). The question's own framing ("is a project choice") is preserved; nothing here answers it.

#### Items not verified / still open

1. **Q2's "common practice" list** and **Q5/Q6's design-pattern lists**: generic, uncited; unverifiable as facts (harmless as decision input, but should not be presented as sourced).
2. **Q4's Electrum/BTCPrivate example**: no supporting source found; recommend striking or re-sourcing it.
3. **Q4's wallet3 characterization**: contradicted by 2026 direction of Monero wallet development; recommend rewording to the issue-#8157 proposal framing or dropping it.
4. **Q1's release date** (5 Dec vs 11 Dec 2026) and **Q1's opslimit claim**: both wrong in the recorded answer; the opslimit error is the one that could mislead the maintainer's DEC (INTERACTIVE already satisfies OWASP minimums).
5. All six DECs themselves: unanswered, maintainer-only, as required.

#### Perplexity audit findings

Sequential Perplexity (2026-12-12) adversarial pass: (1) libsodium 1.0.22-stable — the stable tarball is timestamped **11 Dec 2026 (14:23)**; the documented release is dated 11 Dec 2026, not 5 Dec — SUPPORTED, correction confirmed and verified directly against download.libsodium.org listing. (2) INTERACTIVE/MODERATE/SENSITIVE presets (opslimit 2/3/4; memlimit 64 MiB/256 MiB/1 GiB, p=1) — SUPPORTED. (3) OWASP minimum 19 MiB / t=2 / p=1 — SUPPORTED; note it's a password-storage recommendation, not RFC 9106 §3.1's own recommended profile. (4) opslimit→t mapping — PARTLY SUPPORTED: the source confirms the profile comparison lists INTERACTIVE as t=2, 64 MiB, p=1 (exceeds OWASP memory minimum), but could not independently establish the source-level call mapping — the mapping was verified directly against libsodium master `pwhash_argon2id.c` (opslimit → argon2id_hash_raw's `(uint32_t) opslimit` iteration count; memlimit ÷1024; parallelism 1U). The correction stands. (5) WalletGreen serialisation versions — UNVERIFIED by Perplexity; verified by qwen4 in-repo (constants above). (6) Monero cache key / ChaCha8 migration — UNVERIFIED by Perplexity; kept at qwen4's cited source (monero-docs wallet-files.md). (7) Bitcoin Core migration/backup — UNVERIFIED by Perplexity; kept at qwen4's cited primary source (bitcoin/bitcoin master doc/managing-wallets.md). (8) bitcoinj 0.4 release notes — UNVERIFIED by Perplexity; kept at qwen4's cited source. (9) Monero issue #8157 — UNVERIFIED by Perplexity; kept at qwen4's cited source.

#### Suggested corrections

- **Job text unchanged** (no edits made to job-16.md); the recorded answer's release date and the opslimit/OWASP claim are wrong in the recorded answer — corrections are recorded in the Perplexity audit findings above and in Q1/Q4 per-question sections.
- Recommended wording for Q1's external-fact sub-claim: "libsodium 1.0.22-stable (11-Dec-2026 tarball); INTERACTIVE (opslimit 2 = Argon2 iteration count t=2, 64 MiB, p=1) already meets the OWASP minimum (19 MiB, t=2, p=1); opslimit is passed directly as iteration count, memlimit is stored in bytes and converted to KiB (÷1024), parallelism is hard-coded to 1" — for maintainer awareness, not applied.

**Bottom line:** two substantive DISAGREE verdicts in the recorded Perplexity answer (release date 5 → 11 Dec 2026; opslimit ≠ OWASP t=2 → opslimit IS t=2 and INTERACTIVE already satisfies OWASP minimums). Remaining corrections are internal-only (Electrum/BTCPrivate example unsupported; wallet3 characterization contradicted). All six DECs remain REQUIRES MAINTAINER DECISION and are left unanswered as facts.
