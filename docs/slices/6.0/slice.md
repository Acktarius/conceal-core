# Slice 6.0 — AI relay advertisements

- **Status:** open. Opened 2026-12-30. No code yet.
- **Last updated:** 2026-12-31, because the owner set one delivery workflow for every slice (red, third-party agent code, green, lint, orchestrator verification, human review, human commit and push).
- **Fork:** no. Discovery and RPC only. Consensus, chain storage, and the TCP/Levin peer session stay as they are.
- **Decision:** none yet. Open choices are listed below and are not written as `DEC-XXXX` until they are confirmed.

## Goal

A discovery-capable daemon can advertise, cache, gossip, and list Concealed-AI relays on the existing TCP/Levin session, so concealed-ai and the miner can find a relay without publishing a host IP.

TCP P2P stays as it is. QUIC stays between concealed-ai and the miner. The node does not terminate QUIC. Relay advertisement v1 omits reachability: there is no public UDP endpoint field. The dedicated UDP relay socket is a later slice. The endpoint is added then as a versioned or extension field.

## Depends on

None among other slices. Independent of slice 5.1 (MDBX). Does not wait for V9 mainnet.

Provider discovery on TCP/Levin already ships (`--enable-ai-discovery`, commands 3001–3003, [ai-provider-discovery.md](../../ai-provider-discovery.md), [DEC-0004](../../DECISIONS.md), [DEC-0005](../../DECISIONS.md)).

## Scope

- Relay advertisement v1: signed identity, lifetime, status, and capacity. No public UDP endpoint. No host IP. Canonical bytes and locked vectors on that basis.
- Separate in-memory registry from the provider registry. Same acceptance ideas as provider discovery: accepted, duplicate, stale, invalid, capacity, rate limit.
- Gossip and paged directory on the existing Levin session. Command ids stay in the 3000 pool. 3004 and 3005 are unused today and are the candidate ids; lock them when the code lands.
- Loopback `POST /registerairelay` and `POST /getairelays`. Both stay off unless `--enable-ai-discovery` or `enable-ai-discovery=TRUE` is set. Registration stays loopback-only, same rule as `/registeraiprovider`.
- `/getinfo` may add relay counts. Do not embed the directory.
- Unit tests in the same style as `tests/UnitTests/TestAiProviderDiscovery.cpp`.
- Topic note for the new wire and RPC, either a new doc or a section that does not rewrite provider discovery v1.

## Out of scope

- UDP listener, UDP bind, UPnP UDP mapping, and any claim that a listed relay is reachable.
- QUIC termination, TLS in `conceal-daemon`, or a transport interface on `P2pConnectionContext`.
- Reservation, lease open, CID table, meter, receipts, and the 5% relay reward.
- Provider advertisement v2 and a home-relay field (O3).
- Miner `accept` and session-key fields.
- Slice 5.1 MDBX.
- New `DEC-XXXX` entries. Those wait until the open decisions below are confirmed.

## Affected code (as of 2026-12-30)

No change yet. The implementation is expected to follow the provider-discovery pattern:

- `src/P2p/AiDiscoveryLimits.h` — command pool 3000; 3001–3003 used; 3004/3005 free.
- `src/P2p/` — advertisement type, validation, registry, gossip. `P2pConnectionContext` stays TCP-only.
- `src/Rpc/RpcServer.cpp` — loopback register and bounded get, gated by the discovery flag.
- `tests/UnitTests/TestAiProviderDiscovery.cpp` — pattern for locked vectors and registry tests.

## Captured for later UDP slices

These notes come from the 2026-12-30 discussion. They are not built in 6.0.

- Two sockets: TCP P2P unchanged; dedicated UDP for the AI relay between concealed-ai and the miner.
- The relay is a raw UDP switch keyed by QUIC connection ID. It never decrypts and never sees prompts.
- First packet: derived 16-byte `route_id` as the Initial DCID. Host registers the lease at `accept`. Later packets use unlinkable host CIDs of fixed length. Short headers omit CID length (RFC 9000).
- CID registration by the endpoints. Passive observation cannot follow encrypted `NEW_CONNECTION_ID`.
- Control channel proposal: authenticated TCP from host to relay for reservation and CID register/retire. The host still needs UDP keepalives for NAT (O4).
- Unknown ids dropped. Client Initials under 1200 bytes dropped. Relay rate limits.
- `quinn` API allows a custom Initial DCID and a custom server CID generator; not yet verified in client or miner code.

## Decisions to address separately

Listed only. Do not write a `DEC-XXXX` until each item is confirmed.

1. **O1.** UDP relay lives in `conceal-daemon` or in a separate `conceal-relay` process. Proposed: separate process, loopback RPC. Needs a DEC that cites DEC-0004.
2. **O3.** Home-relay reference in the provider advert vs only in the quote. Miner advert v1 has no endpoint.
3. Miner spec needs `accept` plus session public keys. Client DEC-0008 already has that timeline. Miner ready token stays application-layer only.
4. HKDF label, `route_id` length, CID length, unlinkable prefix layout, `LEASE_OPEN` / `LEASE_OK` wire format and signing keys.
5. **O4.** Reservation/control channel: TCP vs UDP control on the same socket. Proposed: TCP.
6. UDP port, bind address, optional UPnP UDP mapping. Today UPnP maps TCP only.
7. **O5.** Receipt and meter format, 5% split. Payment stays out of the node. Whether a payout address belongs in relay advertisement v1 is also open; v1 vectors for this slice omit it.
8. **O8.** Whether relay adverts gossip to discovery peers that only know provider v1.
9. **O9.** Host-to-client routing without a wrap. Forwarding datagrams unchanged is not decided. Host-to-client routing without `{lease_id} || datagram` requires one of: the host registers client-issued CIDs, a per-lease host UDP source port, or the wrap. Undecided.
10. DEC-0005 is still Proposed even though provider discovery shipped.

## Test plan

No measurement is recorded here. Suggested commands, for the operator to run after the code lands:

```text
cmake --build build --target UnitTests ConcealDaemon -j$(nproc --ignore=2)
./build/tests/unit_tests --gtest_filter='AiRelay*'
ctest --test-dir build -R '^UnitTests$' --output-on-failure
```

## Pitfalls

- Do not put a UDP endpoint in relay advertisement v1. Reachability is not claimed in this slice.
- Do not mix UDP into `P2pConnectionContext` or Levin.
- Do not share the 1024 provider registry slots.
- Do not open `/registerairelay` or `/getairelays` when discovery is off.
- Do not publish a host IP in a relay or provider advertisement.
- Do not treat a listed relay as reachable.
- Keep provider advertisement v1 and commands 3001–3003 unchanged.

## Done so far

- 2026-12-30: slice opened. Goal, scope, later UDP notes, and open decisions recorded ([progress.md](progress.md)). No code yet. No `DEC-XXXX`.

## Done when

- [ ] Locked canonical-byte vectors for relay advertisement v1, with no public UDP endpoint field.
- [ ] Unit tests for validation, registry, expiry, and gossip limits, in the same style as provider discovery.
- [ ] Loopback `/registerairelay` and `/getairelays`; both stay off unless the existing discovery enable flag is set.
- [ ] TCP P2P, Levin handshake, and provider discovery v1 unchanged. No UDP listener in this slice.
- [ ] Provider adverts still carry no host IP. Relay advertisement v1 omits reachability.
- [ ] `UnitTests` and the daemon build recorded in [progress.md](progress.md).
- [ ] Open decisions above listed in this file; no new `DEC-XXXX` until those choices are confirmed.

### Delivery workflow

Every step is required, in this order. Record each in [progress.md](progress.md).

- [ ] **Red:** the tests for this slice are written first and fail without the change.
- [ ] **Code:** the change is written by a third-party coding agent, not by the orchestrator.
- [ ] **Green:** the same tests pass with the change, and the suites named above pass.
- [ ] **Lint:** clang-format and clang-tidy are clean on new first-party files and on touched lines.
- [ ] **Orchestrator verification:** the orchestrator (Perplexity Computer or the Cursor agent) reruns the tests and lint and checks the diff against this slice's scope.
- [ ] **Human review** of the diff.
- [ ] **Commit and push by a human**, after that review.
