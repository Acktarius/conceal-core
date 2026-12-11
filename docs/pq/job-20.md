# Job 20 — P2-2. Testnet

**Source:** docs/pq/roadmap.md § P2-2. Confidence: 50. Fork: testnet.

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