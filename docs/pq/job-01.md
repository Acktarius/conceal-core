# Job 01 — KX-1. TLS 1.3 and SSH hybrid key exchange

**Source:** docs/pq/roadmap.md § KX-1. Confidence: not scored. Fork: no.

## Task to accomplish
Protect RPC and operator traffic against harvest-now-decrypt-later now, with no daemon change (roadmap lines 109–119). Proposed approach: put public RPC endpoints behind a reverse proxy built on OpenSSL 3.5 or later, TLS 1.3 only, with `X25519MLKEM768` first in the group list (the OpenSSL 3.5 default). On seed, CI and deploy hosts, run OpenSSH 10.0 or later (default `mlkem768x25519-sha256`), or 9.9 with `KexAlgorithms mlkem768x25519-sha256` set. Document the proxy and SSH settings in `../packaging.md` or a new operator note. Status-table note: "X25519MLKEM768 at RPC proxies; mlkem768x25519-sha256 on hosts" (phase: infra).

## Current state (Today)
The roadmap gives KX-1 no explicit "Today" section; the job text starts at the intent line (line 111). Relevant facts from the roadmap's "Code facts the jobs depend on" section: RPC is plain HTTP (`DEC-0013`), and OpenSSL is linked only through libunbound, unpinned, and is absent on Visual Studio builds. KX-1 is not among the §11 jobs and is not scored; it comes from the assessment's recommendation to add a key-exchange track (line 53).

## How to reach 88
Not scored — KX-1 has no 88 bar and no "To reach 88" list. The roadmap states the Done-when criteria instead (line 113): a TLS handshake to each public endpoint negotiates X25519MLKEM768, and an SSH session to each operator host negotiates `mlkem768x25519-sha256`. Both checks are recorded in [progress.md](progress.md).

## Flags & constraints
Flags: X25519, allowed only inside these hybrids (line 114). No constraint (working assumption) line for this job.

## Open questions (gap)
1. Which public RPC endpoints and operator hosts exist, and who operates each?
2. Which OpenSSL 3.5 or later package or build goes on the proxy hosts?
3. What is the upgrade path from OpenSSH 9.6p1 (Ubuntu 24.04) to 9.9 or later on seed, CI and deploy hosts?
4. Are the settings documented in [../packaging.md](../packaging.md) or in a new operator note?

## Status
Not scored. The gap is the four open questions above: the endpoint and operator-host inventory, the proxy OpenSSL package choice, the OpenSSH upgrade path, and where the settings get documented. Status: gap described; Perplexity pass recorded (see Answers section). Answers marked MAINTAINER-DECISION need the maintainer; all other external-fact questions are answered by Perplexity.

## Answers (Perplexity pass)

1. "Which public RPC endpoints and operator hosts exist, and who operates each?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** This is an internal inventory of the project's own endpoints and hosts; no web source can supply it.

2. "Which OpenSSL 3.5 or later package or build goes on the proxy hosts?"
   — **EXTERNAL-FACT answered via Perplexity.** Perplexity reports:
   - Ubuntu 24.04 LTS (Noble) does **not** ship OpenSSL 3.5; its packages remain on the OpenSSL 3.0.13 series. Ubuntu 25.10 and 26.04 packages are listed as 3.5.x.
   - OpenSSL 3.5 adds TLS 1.3 hybrid key exchange including `X25519MLKEM768`, as a preferred default key share.
   - Practical options returned: (a) use a distribution release that packages OpenSSL 3.5+ and confirm the proxy links against it; (b) build and install an OpenSSL 3.5+ release from official OpenSSL source, isolated from the system OpenSSL unless the proxy is deliberately built to use it; (c) use a vendor repository only if that vendor explicitly supplies and maintains OpenSSL 3.5+ for the OS — Perplexity did not verify a specific vendor repo.
   - Caveat from Perplexity: installing a newer `openssl` CLI alone does not change the TLS library an already-installed proxy uses; confirm the proxy's linked OpenSSL version and test a TLS 1.3 handshake with `X25519MLKEM768` after deployment.
   - Citations: openssl-3.5 release notes (openssl-library.org, github.com/openssl/openssl/releases/tag/openssl-3.5.0), docs.openssl.org 3.5 man pages (`SSL_CONF_cmd`, `SSL_CTX_set1_curves`), packages.ubuntu.com/openssl, Ubuntu security notices USN-8414-1, USN-7278-1.
   - The final per-host selection remains an operational choice, but the available-options landscape is answered.

3. "What is the upgrade path from OpenSSH 9.6p1 (Ubuntu 24.04) to 9.9 or later on seed, CI and deploy hosts?"
   — **EXTERNAL-FACT answered via Perplexity.** Perplexity reports:
   - `mlkem768x25519-sha256` (X25519MLKEM768) was introduced in **OpenSSH 9.9p1**; **OpenSSH 10.0 made it the default key exchange** (client default preference; the server also supports it). OpenSSH 9.6p1 does not support this algorithm.
   - Routes returned for Ubuntu 24.04 servers on 9.6p1: (a) check Ubuntu's supported updates/backports first — Perplexity did **not** verify a specific Ubuntu 24.04 backport or PPA for OpenSSH 9.9/10.0; (b) use a distribution/vendor package only if it explicitly supports Ubuntu 24.04 with maintenance and a safe transition path, avoiding mixing packages from another release; (c) build from source if a specific upstream release is needed, keeping the distribution's OpenSSH as a recovery path, installing the custom build separately, and testing authentication/service startup before switching production traffic — replacing the system sshd in place can lock out remote administrators.
   - Citations: openssh.org release notes 9.9 and 10.0, openssh.org/pq.html, Red Hat blog on PQ SSH, Debian openssh 10.0p1-5 changelog.

4. "Are the settings documented in [../packaging.md](../packaging.md) or in a new operator note?"
   — **REQUIRES MAINTAINER DECISION — not answerable via Perplexity.** Documentation placement is a repo-internal policy choice; Perplexity has no bearing on it.