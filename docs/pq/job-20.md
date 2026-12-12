# Job 20 — P2-2. Testnet

**Source:** docs/pq/roadmap.md § P2-2. Confidence: 50. Fork: testnet. **Navigate:** [README.md](README.md) (entry point) · [roadmap.md](roadmap.md#job-index) (status, blockers, order) · [progress.md](progress.md) (event history). Roadmap sections and file line numbers cited in this file ("§ ID", "roadmap lines N", "roadmap.md:N", "README.md:N") refer to the files at `12ac86ad`, before the 2026-12-12 layout alignment; this file's own line numbers are unchanged.

## Task to accomplish
Stand up the testnet (§11 Phase 2). The proposed approach: reuse the existing testnet support — `--testnet`, `TESTNET_UPGRADE_HEIGHT_*`, and testnet DNS checkpoints — for a mixed-version run like the lite-block runs in DEC-0008 and DEC-0010, with scripted end-to-end tests including reorgs and the breaker. To reach 88: P2-1a to P2-1c at 88; seed nodes; a faucet; the scripts. Status-table note: after P2-1a to P2-1c.

## Current state (Today)
- `--testnet`, `TESTNET_UPGRADE_HEIGHT_*`, and testnet DNS checkpoints exist.

## How to reach 88
- P2-1a to P2-1c at 88.
- Seed nodes.
- A faucet.
- The scripts.

## Flags & constraints
No Flags line and no constraint (working assumption) line in the roadmap's P2-2 section; no flagged algorithms are listed for this job.

## Open questions (gap)
1. Who runs the testnet seed nodes, and where?
2. What are the faucet funding and rate limits?
3. What is the testnet PQ height?
4. Which mixed-version scenarios, reorg depths and breaker cases do the scripts cover?

## Status
Status: gap described; Perplexity pass recorded (see Answers section). MAINTAINER-DECISION items need the maintainer; all other external-fact questions are answered by Perplexity. Roadmap status remains ⬜.

## Answers (Perplexity pass)

Perplexity pass run 2026-12-11. Markings: (a) EXTERNAL-FACT answered via Perplexity; (b) REQUIRES MAINTAINER DECISION — not answerable via Perplexity. Where a question is a decision, the external facts Perplexity returned are listed as decision input only, not as the answer.

1. "Who runs the testnet seed nodes, and where?" — (b) REQUIRES MAINTAINER DECISION (operator and hosting choice for this project). Perplexity's external practices: public testnet seed nodes are usually run by the project team, sometimes with community members or independent operators; a seed's job is peer discovery, not validation, and its P2P address should not be confused with a public RPC endpoint. Common practice: host on internet-reachable VPS/cloud servers with stable public addresses; spread seeds across regions and ideally across hosting providers; run more than one seed; separate seed/P2P services from validators and RPC; aim for genuine operator independence (distinct teams, avoid concentrating validator identities).

2. "What are the faucet funding and rate limits?" — (b) REQUIRES MAINTAINER DECISION (funding source and limits are project policy). Perplexity's external typicals: small fixed drip per wallet with a cooldown, separate limits per network; typical amounts about 0.05–0.1 test ETH or 0.1 test SOL per claim (Chainlink lists 0.5 test ETH on some networks; Solana's devnet faucet allows up to 5 SOL per request); typical cooldown once every 12 or 24 hours per wallet per network (Alchemy 24h wallet-level; QuickNode 12h; Solana two requests per eight hours); per-IP or account-level controls, CAPTCHA/sign-in, and eligibility checks such as requiring a small mainnet balance or blocking wallets that already hold substantial test tokens.

3. "What is the testnet PQ height?" — (b) REQUIRES MAINTAINER DECISION (a project-specific parameter). Perplexity's external practice: for mixed-version testnet exercises the activation is usually a chain-relative trigger (block height, epoch, or slot) rather than a fixed date, with an estimated UTC time published for operator planning; the chain trigger is authoritative and the time a forecast. Teams typically choose a height sufficiently ahead of the current head so operators can install both versions and observe the transition, announced via release notes and operator channels with network, version, height/epoch, estimated time, required client version, and operator actions.

4. "Which mixed-version scenarios, reorg depths and breaker cases do the scripts cover?" — (b) REQUIRES MAINTAINER DECISION (project-specific test plan; Perplexity notes there is no universal standard reorg depth — it depends on the chain's consensus rules, finality model, rollback window, and upgrade mechanism). Perplexity's external scenario matrix: old/new compatibility with both versions running together before activation and during rollout (propagation, RPC compatibility, state agreement); activation-boundary tests (blocks immediately before, at, and after activation; nodes upgrading early, late, restarting during activation, or missing the activation block); upgrade-procedure and recovery rehearsals including failed or interrupted upgrades with the documented recovery path; state and invariant checks (balances, supply, indexes, replayed historical transactions); pause/circuit-breaker behavior testing both authorized and unauthorized pause attempts, verifying that pausing blocks the intended actions while preserving the rest.

### qwen4 pass — merged 2026-12-12 (audited against Perplexity adversarially)

Read-only qwen4 verification (`llamacpp/qwen4-35b-a3b-hermes` via opencode_2) of the Perplexity pass above and the open questions. Verdicts: AGREE / DISAGREE / UNVERIFIED with citations. All four questions are marked REQUIRES MAINTAINER DECISION — verdicts below apply only to factual claims embedded in each answer; no DEC is answered as a fact.

#### Internal claims verified

- **`--testnet` exists (:9, :6) — AGREE.** src/Common/CommandLine.cpp:15-17 (`arg_testnet_on = { "testnet", "Use testnet instead of mainnet" }`); wired in src/CryptoNoteCore/CoreConfig.cpp:21, src/P2p/NetNodeConfig.cpp:84.
- **`TESTNET_UPGRADE_HEIGHT_*` exists (:9) — AGREE.** src/CryptoNoteConfig.h:121-128 (`TESTNET_UPGRADE_HEIGHT` =1 through `TESTNET_UPGRADE_HEIGHT_V8` =72); consumed in src/CryptoNoteCore/Currency.h:672-676. These are **pre-PQ** upgrade heights (V3–V8: Cryptonight-Fast through LWMA1/CN-GPU/Halving), not a PQ height — see Q3 verdict.
- **Testnet DNS checkpoints exist (:9) — AGREE.** src/CryptoNoteCore/Checkpoints.cpp:119,164,206 (`set_testnet`); tools/fetch_checkpoints_testnet.sh (fetches DNS checkpoint records); docs/DECISIONS.md:855-868 — signed testnet TXT pins at heights 548795/551320 accepted under the DNSSEC trust anchor.
- **Source/roadmap (:3) — AGREE.** docs/pq/roadmap.md:76 (P2-2 ⬜, score 50, fork testnet, "After P2-1a to P2-1c"); docs/pq/roadmap.md:368 (`### P2-2. Testnet — 50`); also confidence.md:40,277.
- **No Flags/constraint line (:18) — AGREE.** roadmap.md:368-378 (plan/today/proposed/to-reach-88/open-questions only; no **Flags:**, no **Constraint** bullet).
- **Lite-block runs in DEC-0008/DEC-0010 (:6) — AGREE.** docs/DECISIONS.md:642 ("DEC-0008: Lite-block fallback with mixed-version testing hold"); :735-757 ("DEC-0010: Advertise P2P version 3", "Mixed v1/v3 interop is proven").
- **"§11 Phase 2" plan reference (:6) — AGREE as quoted** (mirrors roadmap.md:370; the network plan doc's §11 itself was not independently re-read).
- **Open questions match roadmap (:21-24) — AGREE.** roadmap.md:374-378 — the four questions match verbatim.

#### Q1 — Testnet seed nodes (b) — maintainer decision stands

- **Maintainer decision stands** — operator/hosting choice; no repo doc pins it.
- External practices — AGREE with caveat: "A seed's job is peer discovery, not validation" AGREE (Oasis docs, Krypton: seeds non-validating); "usually run by project team, sometimes community" AGREE by hedging (THORChain: team will never run mainnet in official capacity but will run a Seed Node service; Bisq: community-operated); "separate seed/P2P from validators and RPC" AGREE — seeds expose only P2P ports, JSON-RPC loopback/VPN-only (Krypton; Perplexity could not confirm Krypton directly — UNVERIFIED via Perplexity; kept at qwen4's cited source).
- **"Run more than one seed" — PARTLY SUPPORTED / UNVERIFIED as stated.** THORChain supports network-level redundancy ("many redundant seed nodes"); Bisq docs say only one seed node per host ("operated by Bisq contributors", one per host) and do not endorse per-operator multi-seed. Do not present "run more than one seed" as a universal practice.

#### Q2 — Faucet funding and rate limits (b) — maintainer decision stands

- **Maintainer decision stands** — funding source and limits are project policy.
- External typicals — **AGREE with caveats**: "Chainlink lists 0.5 test ETH on some networks" — AGREE (faucets.chain.link: "Ethereum Sepolia — Drips 0.5 ETH"). **"Solana devnet faucet up to 5 SOL per request" / "2 requests per 8 hours" — UNVERIFIED**: the values (0.5/1/2.5/5 SOL tiers; 2 requests/8h) come from a secondary guide (solanahub.app); Perplexity could not confirm the official terms. **"Alchemy 0.1 ETH every 24 hours / 24h wallet-level" — UNVERIFIED**: amount and cadence supported by secondary sources (dappatlas.com), not the official Alchemy page. **"QuickNode 12h per wallet per network" — UNVERIFIED**: secondary guide only (solanahub.app). **"Small mainnet balance eligibility" — AGREE** (Alchemy 0.001 ETH; QuickNode "small mainnet balance") — corroborated by secondary guides.
- Qwen4 caution worth recording: Solana's public RPC requestAirdrop path is now closed on devnet (HTTP 410); the web-faucet route is the live one. If the faucet design doc cites Solana practice, the web faucet is the live route.

#### Q3 — Testnet PQ height (b) — maintainer decision stands

- **Maintainer decision stands.** Repo context (new evidence): the existing `TESTNET_UPGRADE_HEIGHT_*` constants (src/CryptoNoteConfig.h:121-128, values 1–72) are **historical pre-PQ** upgrade heights (Cryptonight-Fast through LWMA1/CN-GPU/Halving), **not** a PQ height; no PQ testnet height is defined anywhere in the repo — this genuinely requires a maintainer decision rather than a repo lookup.
- External practice — **AGREE with caveat**: activation is usually a chain-relative trigger (height/epoch/slot), not a fixed date, with an estimated UTC time as a forecast (Monero hard forks activate at configured heights — per cuprate's monero book / monerotracker; BIP9 uses `starttime`/`timeout` and median-time-past, which is a defined deployment parameter, not an optional start-time — the wording caveat). The announcement checklist (network, version, height, est. time, required client version, operator actions) is generic best practice, not individually cited.

#### Q4 — Mixed-version scenarios/reorg depths/breaker cases (b) — maintainer decision stands

- **Maintainer decision stands** — no e2e test scripts for this exist yet in the repo; the "scripts" are a to-reach-88 item.
- "No universal standard reorg depth" — **UNVERIFIED** (no authoritative source exists to establish either way; presented as a negative general claim, hedged, decision-input — do not present as a sourced fact).
- The scenario matrix (compatibility before/during rollout; activation-boundary tests; upgrade recovery rehearsals; state/invariant checks; pause/breaker tests) — **UNVERIFIED as a cited standard**; it is a sensible composite of common upgrade-testing practice, presented as decision input only.

#### Items not verified / still open

1. **Q3/Q4 general-practice claims** and **Q4 reorg-depth claim**: no single authoritative source; verified only as consistent-with-documented-practice.
2. **Q1 "run more than one seed"** (per-operator): not supported by Bisq docs (one seed per host); network-level redundancy supported by THORChain.
3. **Q2 faucet numbers (Solana tiers, Alchemy 0.1 ETH/24h, QuickNode 12h)**: secondary-source only; recorded at qwen4's cited sources, NOT confirmed by Perplexity.
4. **"§11 Phase 2"**: reference matches roadmap.md:370 verbatim; the network plan doc's §11 itself was not re-read.
5. **Q3 announcement-content checklist**: generic best practice, not cited.
6. All four maintainer decisions — remain open by design.

#### Perplexity audit findings (sequential)

- **Audit 1** (Q2): Chainlink 0.5 ETH — **AGREE** (faucets.chain.link/sepolia). Solana 0.5/1/2.5/5 SOL + 2 requests/8h — **UNVERIFIED** (secondary guide solanahub.app; official terms not included). Alchemy 0.1 ETH / 24h cadence / 0.001 mainnet balance — **UNVERIFIED** (dappatlas.com; exact wording not confirmed). QuickNode 12h / small mainnet balance — **UNVERIFIED** (solanahub.app; official terms not included).
- **Audit 2** (Q1): Oasis "Seed Nodes do not play a direct role in consensus" — **AGREE**. THORChain team-never-mainnet/Seed-Node-service framing — **AGREE with scope caveat** (policy at publication time, not verified current operations). Bisq community-operated/reliability — **PARTLY AGREE**; "run more than one seed" — **UNVERIFIED** (Bisq docs: only one seed per host).
- **Audit 3** (Q3/Q4): BIP9 start-time/timeout + Monero fixed heights — **AGREE with caveat** (BIP9's start time is a defined parameter, not optional; Monero testnet has its own heights). "No universal standard reorg depth" — **UNVERIFIED** (no source either way). Krypton seed-port claims — **UNVERIFIED** (no Krypton docs in Perplexity results).

#### Suggested corrections

- **Q1 (job-20.md:33):** do not present "run more than one seed" as universal practice; present as network-level redundancy (THORChain) with per-host one-per-host (Bisq).
- **Q2 (job-20.md:35):** Solana faucet numbers and Alchemy/QuickNode specifics — retain secondary citations but do not present them as confirmed official terms; add the Solana RPC 410-closure caveat (web faucet is the live route).
- **Q3 (job-20.md:37):** add the internal note that `TESTNET_UPGRADE_HEIGHT_*` (src/CryptoNoteConfig.h:121-128) are pre-PQ heights; the PQ height is a new constant requiring a maintainer decision.
- Recording for the maintainer: all external faucet numbers remain secondary-source-only; the only fully verified faucet fact in this pass is Chainlink's 0.5 ETH listing.

**Bottom line:** no factual DISAGREE verdicts in the recorded Perplexity pass. Faucet numbers (Solana/Alchemy/QuickNode) are secondary-source-only and should not be presented as confirmed official terms; "run more than one seed" is not supported per-operator; the reorg-depth claim and Q4 scenario matrix remain UNVERIFIED decision input. All four maintainer decisions remain REQUIRES MAINTAINER DECISION.
