// Copyright (c) 2018-2023 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

// Spec for the peer-protocol memory exhaustion bug.
// These tests fail while a remote peer can pin a large body buffer by
// advertising that length in a Levin header and then sending no body.
// They pass once readCommand rejects or streams that length, and does not
// block holding the allocation.
//
// Run:
//   cmake -S . -B build -DBUILD_TESTS=ON
//   cmake --build build --target SystemTests -j$(nproc)
//   ./build/tests/system_tests --gtest_filter='LevinPreallocate.*'

#include <P2p/LevinProtocol.h>

#include <System/ContextGroup.h>
#include <System/Dispatcher.h>
#include <System/Ipv4Address.h>
#include <System/TcpConnection.h>
#include <System/TcpConnector.h>
#include <System/TcpListener.h>
#include <System/Timer.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Shipped LevinProtocol accepts any m_cb up to 100000000 and resizes to that
// size before the first body byte. A fixed listener must not pin more than
// this many bytes for a command whose body has not arrived, and must not
// leave the read blocked.
constexpr uint64_t kAttackDeclaredBody = 100000000;
constexpr uint64_t kMaxAcceptedDeclaredBody = 256 * 1024;
constexpr size_t kMaxIdleHeapGrowth = 64 * 1024;
constexpr std::chrono::milliseconds kReadDeadline(3000);

constexpr uint64_t kLevinSignature = 0x0101010101012101LL;

#pragma pack(push, 1)
struct LevinHeader {
  uint64_t signature;
  uint64_t bodySize;
  uint8_t haveToReturnData;
  uint32_t command;
  int32_t returnCode;
  uint32_t flags;
  uint32_t protocolVersion;
};
#pragma pack(pop)

static_assert(sizeof(LevinHeader) == 33, "packed Levin header must match bucket_head2");

LevinHeader makeHeader(uint64_t bodySize) {
  LevinHeader header{};
  header.signature = kLevinSignature;
  header.bodySize = bodySize;
  header.haveToReturnData = 0;
  header.command = 1;
  header.returnCode = 0;
  header.flags = 0x00000001;
  header.protocolVersion = 1;
  return header;
}

size_t statusBytes(const char* key) {
  const size_t keyLength = std::char_traits<char>::length(key);
  std::ifstream status("/proc/self/status");
  std::string line;
  while (std::getline(status, line)) {
    if (line.compare(0, keyLength, key) != 0) {
      continue;
    }
    std::istringstream in(line.substr(keyLength));
    size_t valueKb = 0;
    in >> valueKb;
    return valueKb * 1024;
  }
  return 0;
}

struct ProcessMemory {
  size_t rss = 0;
  size_t virtualSize = 0;
};

ProcessMemory processMemory() {
  ProcessMemory memory;
  memory.rss = statusBytes("VmRSS:");
  memory.virtualSize = statusBytes("VmSize:");
  return memory;
}

// Compare each counter with its own baseline. A small body can be carved out of
// an existing virtual mapping (RSS moves, VmSize does not); a large body is a
// fresh mapping (both move).
size_t memoryGrowth(const ProcessMemory& baseline, const ProcessMemory& current) {
  const size_t rssGrowth = current.rss > baseline.rss ? current.rss - baseline.rss : 0;
  const size_t virtualGrowth = current.virtualSize > baseline.virtualSize ? current.virtualSize - baseline.virtualSize : 0;
  return std::max(rssGrowth, virtualGrowth);
}

void writeAll(platform_system::TcpConnection& connection, const uint8_t* data, size_t size) {
  size_t offset = 0;
  while (offset < size) {
    const size_t wrote = connection.write(data + offset, size - offset);
    if (wrote == 0) {
      throw std::runtime_error("peer write returned no bytes");
    }
    offset += wrote;
  }
}

struct IdleRead {
  bool finished = false;
  std::string outcome;
};

struct ObservedRead {
  bool finished = false;
  size_t growth = 0;
  std::string outcomes;
};

// Accepts one connection per declared size, sends only the Levin header, and
// lets LevinProtocol::readCommand run. This is the call NodeServer::connectionHandler
// makes on every accepted peer socket before any handshake.
ObservedRead observeIdleReads(platform_system::Dispatcher& dispatcher,
                              const std::vector<uint64_t>& declaredSizes,
                              std::chrono::milliseconds deadline) {
  using namespace platform_system;

  TcpListener listener;
  uint16_t port = 0;
  for (uint16_t candidate = 23000; candidate < 23200; ++candidate) {
    try {
      listener = TcpListener(dispatcher, Ipv4Address("127.0.0.1"), candidate);
      port = candidate;
      break;
    } catch (const std::exception&) {
    }
  }
  if (port == 0) {
    throw std::runtime_error("could not bind a loopback peer port");
  }

  struct Slot {
    TcpConnection server;
    TcpConnection client;
    IdleRead read;
  };
  std::vector<Slot> slots(declaredSizes.size());
  for (size_t i = 0; i < slots.size(); ++i) {
    slots[i].client = TcpConnector(dispatcher).connect(Ipv4Address("127.0.0.1"), port);
    slots[i].server = listener.accept();
  }

  ContextGroup group(dispatcher);
  for (size_t i = 0; i < slots.size(); ++i) {
    group.spawn([&, i] {
      try {
        cn::LevinProtocol protocol(slots[i].server);
        cn::LevinProtocol::Command command;
        const bool ok = protocol.readCommand(command);
        slots[i].read.outcome = ok ? "returned true, buf=" + std::to_string(command.buf.size())
                                   : "returned false";
        if (ok && command.buf.size() == declaredSizes[i] && declaredSizes[i] > kMaxIdleHeapGrowth) {
          slots[i].read.outcome += " (full declared body stored without a payload)";
        }
      } catch (const std::exception& ex) {
        slots[i].read.outcome = std::string("threw: ") + ex.what();
      }
      slots[i].read.finished = true;
    });
  }

  ObservedRead observed;
  group.spawn([&] {
    const ProcessMemory baseline = processMemory();
    for (size_t i = 0; i < slots.size(); ++i) {
      const LevinHeader header = makeHeader(declaredSizes[i]);
      writeAll(slots[i].client, reinterpret_cast<const uint8_t*>(&header), sizeof(header));
    }

    Timer timer(dispatcher);
    const auto started = std::chrono::steady_clock::now();
    size_t peakGrowth = 0;
    for (;;) {
      const bool allFinished = std::all_of(slots.begin(), slots.end(), [](const Slot& slot) {
        return slot.read.finished;
      });
      peakGrowth = std::max(peakGrowth, memoryGrowth(baseline, processMemory()));
      if (allFinished || std::chrono::steady_clock::now() - started >= deadline) {
        break;
      }
      timer.sleep(std::chrono::milliseconds(50));
    }
    observed.growth = peakGrowth;
    observed.finished = std::all_of(slots.begin(), slots.end(), [](const Slot& slot) {
      return slot.read.finished;
    });

    for (size_t i = 0; i < slots.size(); ++i) {
      if (!slots[i].read.outcome.empty()) {
        observed.outcomes += slots[i].read.outcome;
      } else {
        observed.outcomes += "still blocked in readCommand";
      }
      if (i + 1 != slots.size()) {
        observed.outcomes += "; ";
      }
      slots[i].client = TcpConnection();
    }
  });

  group.wait();
  return observed;
}

} // namespace

TEST(LevinPreallocate, SmallBodyIsDelivered) {
  platform_system::Dispatcher dispatcher;
  platform_system::TcpListener listener(dispatcher, platform_system::Ipv4Address("127.0.0.1"), 23210);
  platform_system::TcpConnection client =
      platform_system::TcpConnector(dispatcher).connect(platform_system::Ipv4Address("127.0.0.1"), 23210);
  platform_system::TcpConnection server = listener.accept();

  const std::vector<uint8_t> payload = {1, 2, 3, 4, 5, 6, 7, 8};
  bool finished = false;
  std::string outcome;
  cn::BinaryArray received;

  platform_system::ContextGroup group(dispatcher);
  group.spawn([&] {
    try {
      cn::LevinProtocol protocol(server);
      cn::LevinProtocol::Command command;
      if (!protocol.readCommand(command)) {
        outcome = "returned false";
      } else {
        received = std::move(command.buf);
        outcome = "ok";
      }
    } catch (const std::exception& ex) {
      outcome = ex.what();
    }
    finished = true;
  });
  group.spawn([&] {
    LevinHeader header = makeHeader(payload.size());
    std::vector<uint8_t> bytes(sizeof(header) + payload.size());
    std::memcpy(bytes.data(), &header, sizeof(header));
    std::memcpy(bytes.data() + sizeof(header), payload.data(), payload.size());
    writeAll(client, bytes.data(), bytes.size());
  });
  group.wait();

  ASSERT_TRUE(finished) << outcome;
  ASSERT_EQ("ok", outcome);
  ASSERT_EQ(payload, received);
}

TEST(LevinPreallocate, AttackHeaderDoesNotPinDeclaredBody) {
  platform_system::Dispatcher dispatcher;
  const ObservedRead observed = observeIdleReads(dispatcher, {kAttackDeclaredBody}, kReadDeadline);

  EXPECT_TRUE(observed.finished)
      << "readCommand kept the peer socket blocked after a " << kAttackDeclaredBody
      << "-byte Levin header with no body. outcome=" << observed.outcomes;
  EXPECT_LE(observed.growth, kMaxIdleHeapGrowth)
      << "heap/rss grew by " << observed.growth
      << " bytes after a header declaring " << kAttackDeclaredBody
      << " body bytes and no payload. outcome=" << observed.outcomes;
}

TEST(LevinPreallocate, SeveralAttackHeadersDoNotMultiplyThePin) {
  platform_system::Dispatcher dispatcher;
  const std::vector<uint64_t> sizes(3, kAttackDeclaredBody);
  const ObservedRead observed = observeIdleReads(dispatcher, sizes, kReadDeadline);

  EXPECT_TRUE(observed.finished)
      << "one or more idle peer reads were still blocked. outcome=" << observed.outcomes;
  EXPECT_LE(observed.growth, kMaxIdleHeapGrowth * sizes.size())
      << "three idle peers grew heap/rss by " << observed.growth
      << " bytes. outcome=" << observed.outcomes;
}

TEST(LevinPreallocate, AboveSafeMaximumDoesNotPinOrBlock) {
  platform_system::Dispatcher dispatcher;
  const uint64_t declared = kMaxAcceptedDeclaredBody + 1;
  const ObservedRead observed = observeIdleReads(dispatcher, {declared}, kReadDeadline);

  EXPECT_TRUE(observed.finished)
      << "readCommand blocked on a " << declared << "-byte declared body. outcome=" << observed.outcomes;
  EXPECT_LE(observed.growth, kMaxIdleHeapGrowth)
      << "heap/rss grew by " << observed.growth
      << " bytes for a declared body of " << declared
      << ". outcome=" << observed.outcomes;
}
