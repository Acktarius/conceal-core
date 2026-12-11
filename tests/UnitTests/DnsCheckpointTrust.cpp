#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 license, see the accompanying file COPYING.

// Spec for DNS checkpoint loading. These tests fail while an unauthenticated
// TXT answer for the checkpoint name is stored and used as a checkpoint.
//
// A later fix should make them pass. Accept a checkpoint from DNS only when
// the record is signed by a key shipped with the daemon, or when the response
// is authenticated with DNSSEC (a validating check, not the AD flag alone:
// the host that answers the query can set AD). An unauthenticated record must
// not extend the checkpoint zone and must not make check_block reject any
// other hash.
//
// The harness is a local authoritative server. glibc res_query, ns_initparse,
// and Checkpoints::load_checkpoints_from_dns run as they do in the daemon.
// Run with user namespaces enabled:
//   ./unit_tests --gtest_filter=DnsCheckpointTrust.*

#include "gtest/gtest.h"

#include <Logging/LoggerGroup.h>

#include "Common/StringTools.h"
#include "CryptoNoteConfig.h"
#include "CryptoNoteCore/Checkpoints.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <sched.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

const char kAttackerHex[] = "abababababababababababababababababababababababababababababababab";
const char kHonestHex[] = "cdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcd";
const char kArbitraryHex[] = "1111111111111111111111111111111111111111111111111111111111111111";
const char kMainnetName[] = "checkpoints.conceal.id";
const char kTestnetName[] = "testpoints.conceal.gq";
const uint32_t kAboveCompiled = 500000;

bool write_text(const char *path, const std::string &text) {
  int fd = open(path, O_WRONLY);
  if (fd < 0) {
    return false;
  }
  const char *p = text.data();
  size_t left = text.size();
  while (left > 0) {
    ssize_t n = write(fd, p, left);
    if (n < 0) {
      close(fd);
      return false;
    }
    p += n;
    left -= static_cast<size_t>(n);
  }
  close(fd);
  return true;
}

bool bring_loopback_up() {
  int fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) {
    return false;
  }
  struct ifreq ifr;
  std::memset(&ifr, 0, sizeof(ifr));
  std::strncpy(ifr.ifr_name, "lo", IFNAMSIZ - 1);
  if (ioctl(fd, SIOCGIFFLAGS, &ifr) < 0) {
    close(fd);
    return false;
  }
  ifr.ifr_flags = static_cast<short>(ifr.ifr_flags | IFF_UP);
  bool ok = ioctl(fd, SIOCSIFFLAGS, &ifr) == 0;
  close(fd);
  return ok;
}

bool install_local_resolv_conf() {
  const char *path = "/tmp/conceal-dns-checkpoint-resolv.conf";
  FILE *fp = std::fopen(path, "w");
  if (fp == nullptr) {
    return false;
  }
  // trust-ad keeps the AD bit glibc would otherwise clear, so a fix that
  // only inspects AD still has to reject an answer we minted ourselves.
  std::fputs("nameserver 127.0.0.1\noptions timeout:1 attempts:1 trust-ad\n", fp);
  std::fclose(fp);
  if (mount(nullptr, "/", nullptr, MS_REC | MS_PRIVATE, nullptr) != 0) {
    std::perror("mount private");
    return false;
  }
  if (mount(path, "/etc/resolv.conf", nullptr, MS_BIND, nullptr) != 0) {
    std::perror("mount resolv.conf");
    return false;
  }
  return true;
}

std::string qname_at(const uint8_t *msg, size_t len, size_t &end) {
  size_t i = 12;
  std::string name;
  if (len < 12) {
    end = 0;
    return name;
  }
  while (i < len && msg[i] != 0) {
    uint8_t lab = msg[i];
    if ((lab & 0xc0) != 0 || i + 1 + lab >= len) {
      end = 0;
      return std::string();
    }
    if (!name.empty()) {
      name.push_back('.');
    }
    name.append(reinterpret_cast<const char *>(msg + i + 1), lab);
    i += 1 + lab;
  }
  if (i >= len || msg[i] != 0) {
    end = 0;
    return std::string();
  }
  end = i + 1;
  return name;
}

std::vector<uint8_t> txt_response(const uint8_t *query, size_t qlen, const std::string &txt, bool ad) {
  size_t name_end = 0;
  qname_at(query, qlen, name_end);
  if (name_end == 0 || name_end + 4 > qlen || txt.size() > 255) {
    return {};
  }
  uint16_t qtype = static_cast<uint16_t>((query[name_end] << 8) | query[name_end + 1]);
  size_t qend = name_end + 4;
  std::vector<uint8_t> resp(query, query + qend);
  uint16_t flags = 0x8000 | 0x0400 | 0x0080;
  if (query[2] & 0x01) {
    flags = static_cast<uint16_t>(flags | 0x0100);
  }
  if (ad) {
    flags = static_cast<uint16_t>(flags | 0x0020);
  }
  resp[2] = static_cast<uint8_t>(flags >> 8);
  resp[3] = static_cast<uint8_t>(flags);
  resp[4] = 0;
  resp[5] = 1;
  bool answer = qtype == 16 && !txt.empty();
  resp[6] = 0;
  resp[7] = answer ? 1 : 0;
  resp[8] = resp[9] = resp[10] = resp[11] = 0;
  if (!answer) {
    return resp;
  }
  resp.push_back(0xc0);
  resp.push_back(0x0c);
  resp.push_back(0);
  resp.push_back(16);
  resp.push_back(0);
  resp.push_back(1);
  resp.push_back(0);
  resp.push_back(0);
  resp.push_back(0);
  resp.push_back(60);
  uint16_t rdlen = static_cast<uint16_t>(1 + txt.size());
  resp.push_back(static_cast<uint8_t>(rdlen >> 8));
  resp.push_back(static_cast<uint8_t>(rdlen));
  resp.push_back(static_cast<uint8_t>(txt.size()));
  resp.insert(resp.end(), txt.begin(), txt.end());
  return resp;
}

[[noreturn]] void serve_txt(int fd, bool ad, const std::string &mainnet_txt, const std::string &testnet_txt) {
  while (getppid() != 1) {
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLIN;
    int pr = poll(&pfd, 1, 200);
    if (pr <= 0) {
      continue;
    }
    uint8_t query[4096];
    struct sockaddr_in from;
    socklen_t fromlen = sizeof(from);
    ssize_t n = recvfrom(fd, query, sizeof(query), 0, reinterpret_cast<struct sockaddr *>(&from), &fromlen);
    if (n < 12) {
      continue;
    }
    size_t name_end = 0;
    std::string name = qname_at(query, static_cast<size_t>(n), name_end);
    std::cerr << "dns-query " << name << " ad-bit-we-set=" << (ad ? 1 : 0) << std::endl;
    const std::string *txt = nullptr;
    if (name == kMainnetName) {
      txt = &mainnet_txt;
    } else if (name == kTestnetName) {
      txt = &testnet_txt;
    }
    std::string empty;
    std::vector<uint8_t> resp = txt_response(query, static_cast<size_t>(n), txt != nullptr ? *txt : empty, ad && txt != nullptr);
    if (!resp.empty()) {
      sendto(fd, resp.data(), resp.size(), 0, reinterpret_cast<struct sockaddr *>(&from), fromlen);
    }
  }
  _exit(0);
}

uint32_t compiled_max(bool testnet) {
  uint32_t height = 0;
  const auto &points = testnet ? cn::TESTNET_CHECKPOINTS : cn::CHECKPOINTS;
  for (const auto &cp : points) {
    if (cp.height >= height) {
      height = cp.height;
    }
  }
  return height;
}

std::string compiled_hash(bool testnet, uint32_t height) {
  const auto &points = testnet ? cn::TESTNET_CHECKPOINTS : cn::CHECKPOINTS;
  for (const auto &cp : points) {
    if (cp.height == height) {
      return cp.blockId;
    }
  }
  return std::string();
}

crypto::Hash must_hash(const std::string &hex) {
  crypto::Hash hash;
  if (!common::podFromHex(hex, hash)) {
    std::cerr << "FAIL: test hash is not 32 bytes" << std::endl;
    _exit(2);
  }
  return hash;
}

// Same branch as Blockchain::handle_block in the main-chain accept path.
bool main_chain_rejects(const cn::Checkpoints &cp, uint32_t height, const crypto::Hash &block_hash) {
  if (cp.is_in_checkpoint_zone(height)) {
    if (!cp.check_block(height, block_hash)) {
      return true;
    }
  }
  return false;
}

bool main_chain_skips_pow_and_accepts(const cn::Checkpoints &cp, uint32_t height, const crypto::Hash &block_hash) {
  if (cp.is_in_checkpoint_zone(height)) {
    return cp.check_block(height, block_hash);
  }
  return false;
}

int expect_true(bool cond, const std::string &msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << std::endl;
    return 1;
  }
  return 0;
}

int reject_unsigned_checkpoint(bool testnet, bool ad) {
  const uint32_t compiled_tip = compiled_max(testnet);
  const uint32_t forged = compiled_tip + kAboveCompiled;
  const std::string forged_txt = std::to_string(forged) + ":" + kAttackerHex;
  const std::string mainnet_txt = testnet ? std::string() : forged_txt;
  const std::string testnet_txt = testnet ? forged_txt : std::string();

  if (!bring_loopback_up() || !install_local_resolv_conf()) {
    std::cerr << "FAIL: could not point the process resolver at the local server" << std::endl;
    return 2;
  }

  int fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) {
    std::perror("socket");
    return 2;
  }
  int one = 1;
  setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
  struct sockaddr_in addr;
  std::memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(53);
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (bind(fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) != 0) {
    std::perror("bind port 53");
    close(fd);
    return 2;
  }

  pid_t server = fork();
  if (server < 0) {
    return 2;
  }
  if (server == 0) {
    serve_txt(fd, ad, mainnet_txt, testnet_txt);
  }
  close(fd);

  logging::LoggerGroup logger;
  cn::Checkpoints checkpoints(logger);
  checkpoints.set_testnet(testnet);
  checkpoints.load_checkpoints();
  // Daemon startup and every alternative block both call this.
  checkpoints.load_checkpoints_from_dns();
  checkpoints.load_checkpoints_from_dns();

  const crypto::Hash attacker = must_hash(kAttackerHex);
  const crypto::Hash honest = must_hash(kHonestHex);
  const crypto::Hash arbitrary = must_hash(kArbitraryHex);
  const crypto::Hash compiled = must_hash(compiled_hash(testnet, compiled_tip));

  const char *net = testnet ? "testnet" : "mainnet";
  std::ostringstream where;
  where << net << " AD=" << (ad ? "1" : "0") << " forged height " << forged;

  int failed = 0;
  failed |= expect_true(!checkpoints.is_in_checkpoint_zone(forged),
                         where.str() + " is inside the checkpoint zone");
  failed |= expect_true(!checkpoints.is_in_checkpoint_zone(compiled_tip + 1),
                         where.str() + " extended the zone past the compiled checkpoints, "
                         "which skips proof of work and deposit signature checks");
  failed |= expect_true(checkpoints.is_in_checkpoint_zone(compiled_tip),
                         std::string(net) + " dropped the compiled checkpoint zone");
  failed |= expect_true(!main_chain_rejects(checkpoints, forged, honest),
                         where.str() + " would reject an honest block on the main chain");
  failed |= expect_true(!main_chain_skips_pow_and_accepts(checkpoints, forged, attacker),
                         where.str() + " would accept the attacker hash with proof of work skipped");
  failed |= expect_true(!main_chain_skips_pow_and_accepts(checkpoints, compiled_tip + 1, arbitrary),
                         where.str() + " would skip proof of work for a height that is not a compiled checkpoint");

  bool is_a_checkpoint = true;
  bool alternative_ok = checkpoints.check_block(forged, honest, is_a_checkpoint);
  failed |= expect_true(alternative_ok && !is_a_checkpoint,
                         where.str() + " is enforced on the alternative-chain checkpoint check");

  failed |= expect_true(checkpoints.check_block(compiled_tip, compiled),
                         std::string(net) + " compiled checkpoint hash is no longer accepted");
  failed |= expect_true(!checkpoints.check_block(compiled_tip, honest),
                         std::string(net) + " compiled checkpoint no longer rejects a different hash");

  kill(server, SIGTERM);
  waitpid(server, nullptr, 0);
  return failed == 0 ? 0 : 1;
}

int isolated_reject(bool testnet, bool ad) {
  int ready[2];
  int go[2];
  if (pipe(ready) != 0 || pipe(go) != 0) {
    return 2;
  }
  pid_t pid = fork();
  if (pid < 0) {
    return 2;
  }
  if (pid == 0) {
    close(ready[0]);
    close(go[1]);
    if (unshare(CLONE_NEWUSER | CLONE_NEWNS | CLONE_NEWNET) != 0) {
      std::perror("unshare");
      _exit(2);
    }
    char byte = 'R';
    if (write(ready[1], &byte, 1) != 1) {
      _exit(2);
    }
    if (read(go[0], &byte, 1) != 1) {
      _exit(2);
    }
    _exit(reject_unsigned_checkpoint(testnet, ad));
  }

  close(ready[1]);
  close(go[0]);
  char byte = 0;
  if (read(ready[0], &byte, 1) != 1) {
    kill(pid, SIGKILL);
    waitpid(pid, nullptr, 0);
    return 2;
  }
  uid_t uid = getuid();
  gid_t gid = getgid();
  std::string proc = "/proc/" + std::to_string(pid);
  if (!write_text((proc + "/setgroups").c_str(), "deny\n") ||
      !write_text((proc + "/uid_map").c_str(), "0 " + std::to_string(uid) + " 1\n") ||
      !write_text((proc + "/gid_map").c_str(), "0 " + std::to_string(gid) + " 1\n")) {
    std::cerr << "FAIL: could not map the user namespace: " << std::strerror(errno) << std::endl;
    close(go[1]);
    kill(pid, SIGKILL);
    waitpid(pid, nullptr, 0);
    return 2;
  }
  byte = 'G';
  if (write(go[1], &byte, 1) != 1) {
    kill(pid, SIGKILL);
    waitpid(pid, nullptr, 0);
    return 2;
  }
  close(go[1]);
  close(ready[0]);

  int status = 0;
  if (waitpid(pid, &status, 0) < 0 || !WIFEXITED(status)) {
    return 2;
  }
  return WEXITSTATUS(status);
}

} // namespace

TEST(DnsCheckpointTrust, mainnet_unsigned_response_ad_clear) {
  EXPECT_EQ(0, isolated_reject(false, false));
}

TEST(DnsCheckpointTrust, mainnet_unsigned_response_ad_set_by_answerer) {
  EXPECT_EQ(0, isolated_reject(false, true));
}

TEST(DnsCheckpointTrust, testnet_unsigned_response_ad_clear) {
  EXPECT_EQ(0, isolated_reject(true, false));
}

TEST(DnsCheckpointTrust, testnet_unsigned_response_ad_set_by_answerer) {
  EXPECT_EQ(0, isolated_reject(true, true));
}
