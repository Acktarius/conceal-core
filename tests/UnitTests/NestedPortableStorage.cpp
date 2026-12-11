// Copyright (c) 2011-2017 The Cryptonote developers
// Copyright (c) 2018-2023 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

// Spec for the peer-message nesting bug.
//
// NodeServer::connectionHandler reads a Levin packet and, for every known
// command, calls LevinProtocol::decode before it checks the handshake or the
// connection state. decode constructs KVBinaryInputStreamSerializer, which
// walks nested objects (loadSection) and arrays (loadArray) with no depth
// cap. That walk runs on the 512 KiB heap stack from Dispatcher::getReusableContext.
// A fault there is not a C++ exception, so the catch in connectionHandler does
// not keep the process up.
//
// These tests fail while that is true: the child is killed by the fault, or a
// deeply nested body is accepted. They pass when excessive nesting is rejected
// with a C++ exception and the process stays alive. Modest nesting must still
// decode, including a real object produced by KVBinaryOutputStreamSerializer.
//
// Covered operations:
//   - nested objects (loadSection -> loadEntry -> loadValue -> loadSection)
//   - nested arrays (loadArray -> loadValue -> loadArray)
//   - arrays of objects (loadEntry array flag -> loadArray -> loadSection)
//   - LevinProtocol::readCommand + decode on a TcpConnection, which is the
//     body of NodeServer::connectionHandler / invokeAdaptor for
//     COMMAND_HANDSHAKE (1001), COMMAND_TIMED_SYNC (1002), COMMAND_PING (1003),
//     and CryptoNoteProtocolHandler::notifyAdaptor (NOTIFY_* from 2001 up)
//   - loadFromBinaryKeyValue, used by RpcServer binary handlers
//
// Not covered here: JSON RPC (JsonInputStreamSerializer is a different parser).
// Wallet file loads call the same KVBinaryInputStreamSerializer; the
// loadFromBinaryKeyValue case exercises that function. The bytes come from the
// test, not from an operator-supplied wallet file.

#include "gtest/gtest.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <signal.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include <Common/MemoryInputStream.h>
#include <Common/StringOutputStream.h>
#include <P2p/LevinProtocol.h>
#include <Serialization/KVBinaryCommon.h>
#include <Serialization/KVBinaryOutputStreamSerializer.h>
#include <Serialization/SerializationTools.h>
#include <System/Context.h>
#include <System/Dispatcher.h>
#include <System/Ipv4Address.h>
#include <System/TcpConnection.h>
#include <System/TcpListener.h>

namespace {

constexpr size_t kAcceptedNesting = 8;
// Three frames per object level on a 512 KiB stack is enough to leave the
// mapping. The body stays well under the 100 MB Levin cap.
constexpr size_t kOverflowNesting = 20000;

constexpr uint64_t kLevinSignature = 0x0101010101012101ULL;
constexpr uint32_t kLevinPacketRequest = 0x00000001;
constexpr uint32_t kLevinProtocolVer1 = 1;
constexpr uint32_t kHandshakeCommand = 1001;
constexpr uint32_t kTimedSyncCommand = 1002;
constexpr uint32_t kPingCommand = 1003;
constexpr uint32_t kNotifyNewBlockCommand = 2001;

#pragma pack(push, 1)
struct LevinHeader {
  uint64_t signature;
  uint64_t cb;
  uint8_t have_to_return_data;
  uint32_t command;
  int32_t return_code;
  uint32_t flags;
  uint32_t protocol_version;
};
#pragma pack(pop)

static_assert(sizeof(LevinHeader) == 33, "packed Levin header must match LevinProtocol.cpp bucket_head2");

// Same shape as COMMAND_PING::request: a successful parse has nothing to reject
// after the tree is built, so decode returns true unless the constructor throws.
struct EmptyRequest {
  void serialize(cn::ISerializer&) {}
};

struct FlatValue {
  uint32_t value;

  void serialize(cn::ISerializer& serializer) {
    serializer(value, "value");
  }
};

void appendByte(std::string& out, uint8_t value) {
  out.push_back(static_cast<char>(value));
}

std::string portableHeader() {
  cn::KVBinaryStorageBlockHeader header;
  header.m_signature_a = cn::PORTABLE_STORAGE_SIGNATUREA;
  header.m_signature_b = cn::PORTABLE_STORAGE_SIGNATUREB;
  header.m_ver = cn::PORTABLE_STORAGE_FORMAT_VER;
  std::string out(sizeof(header), '\0');
  std::memcpy(&out[0], &header, sizeof(header));
  return out;
}

// count=1 varint, empty name, object type, repeated, then an empty section.
std::string nestedObjects(size_t depth) {
  std::string out = portableHeader();
  for (size_t i = 0; i < depth; ++i) {
    appendByte(out, 0x04);
    appendByte(out, 0x00);
    appendByte(out, cn::BIN_KV_SERIALIZE_TYPE_OBJECT);
  }
  appendByte(out, 0x00);
  return out;
}

// One section field whose value is an array of arrays.
std::string nestedArrays(size_t depth) {
  std::string out = portableHeader();
  appendByte(out, 0x04);
  appendByte(out, 0x00);
  appendByte(out, static_cast<uint8_t>(cn::BIN_KV_SERIALIZE_FLAG_ARRAY | cn::BIN_KV_SERIALIZE_TYPE_ARRAY));
  for (size_t i = 1; i < depth; ++i) {
    appendByte(out, 0x04);
  }
  appendByte(out, 0x00);
  return out;
}

// One section field whose value is an array of objects, each holding another.
std::string nestedArraysOfObjects(size_t depth) {
  std::string out = portableHeader();
  appendByte(out, 0x04);
  appendByte(out, 0x00);
  appendByte(out, static_cast<uint8_t>(cn::BIN_KV_SERIALIZE_FLAG_ARRAY | cn::BIN_KV_SERIALIZE_TYPE_OBJECT));
  for (size_t i = 0; i < depth; ++i) {
    appendByte(out, 0x04);
    appendByte(out, 0x04);
    appendByte(out, 0x00);
    appendByte(out, static_cast<uint8_t>(cn::BIN_KV_SERIALIZE_FLAG_ARRAY | cn::BIN_KV_SERIALIZE_TYPE_OBJECT));
  }
  appendByte(out, 0x00);
  return out;
}

std::string flatDocument(uint32_t value) {
  FlatValue input;
  input.value = value;
  cn::KVBinaryOutputStreamSerializer serializer;
  cn::serialize(input, serializer);
  std::string out;
  common::StringOutputStream stream(out);
  serializer.dump(stream);
  return out;
}

std::string levinPacket(uint32_t command, const std::string& body) {
  LevinHeader header;
  std::memset(&header, 0, sizeof(header));
  header.signature = kLevinSignature;
  header.cb = body.size();
  header.have_to_return_data = 1;
  header.command = command;
  header.return_code = 0;
  header.flags = kLevinPacketRequest;
  header.protocol_version = kLevinProtocolVer1;
  std::string packet(sizeof(header), '\0');
  std::memcpy(&packet[0], &header, sizeof(header));
  packet.append(body);
  return packet;
}

// Runs fn on a platform_system::Context, the same 512 KiB stack
// NodeServer::connectionHandler parses on. Returns false when the payload is
// rejected (decode returns false, or std::exception escapes into the handler
// catch). Returns true when the payload is accepted.
template <typename Fn>
bool acceptOnConnectionStack(Fn fn) {
  platform_system::Dispatcher dispatcher;
  bool accepted = false;
  platform_system::Context<> context(dispatcher, [&] {
    try {
      accepted = fn();
    } catch (const std::exception&) {
      accepted = false;
    }
  });
  context.get();
  return accepted;
}

bool decodeAccepted(const std::string& body) {
  return acceptOnConnectionStack([&] {
    common::MemoryInputStream stream(body.data(), body.size());
    // Same sequence as LevinProtocol::decode, including its exception catch.
    cn::BinaryArray bytes(body.begin(), body.end());
    EmptyRequest request;
    return cn::LevinProtocol::decode(bytes, request);
  });
}

bool loadFromBinaryAccepted(const std::string& body) {
  return acceptOnConnectionStack([&] {
    EmptyRequest request;
    return cn::loadFromBinaryKeyValue(request, body);
  });
}

uint16_t reserveLoopbackPort() {
  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    return 0;
  }
  sockaddr_in address;
  std::memset(&address, 0, sizeof(address));
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = 0;
  if (::bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
    ::close(fd);
    return 0;
  }
  socklen_t length = sizeof(address);
  if (::getsockname(fd, reinterpret_cast<sockaddr*>(&address), &length) != 0) {
    ::close(fd);
    return 0;
  }
  uint16_t port = ntohs(address.sin_port);
  ::close(fd);
  return port;
}

bool sendAll(int fd, const std::string& packet) {
  size_t sent = 0;
  while (sent < packet.size()) {
    ssize_t wrote = ::send(fd, packet.data() + sent, packet.size() - sent, MSG_NOSIGNAL);
    if (wrote <= 0) {
      return false;
    }
    sent += static_cast<size_t>(wrote);
  }
  return true;
}

// Daemon side of the attack: accept one TCP connection and decode the body on
// the connection stack. Mirrors connectionHandler + invokeAdaptor, which throw
// std::runtime_error when decode returns false; that exception is caught and
// only drops the connection.
bool connectionAccepts(uint32_t command, const std::string& body) {
  uint16_t port = reserveLoopbackPort();
  if (port == 0) {
    throw std::runtime_error("no loopback port");
  }

  platform_system::Dispatcher dispatcher;
  platform_system::TcpListener listener(dispatcher, platform_system::Ipv4Address("127.0.0.1"), port);
  std::atomic<bool> clientOk(false);
  std::thread client([&] {
    const std::string packet = levinPacket(command, body);
    for (int attempt = 0; attempt < 50; ++attempt) {
      int fd = ::socket(AF_INET, SOCK_STREAM, 0);
      if (fd < 0) {
        break;
      }
      sockaddr_in address;
      std::memset(&address, 0, sizeof(address));
      address.sin_family = AF_INET;
      address.sin_port = htons(port);
      address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
      if (::connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0 && sendAll(fd, packet)) {
        clientOk.store(true);
        ::shutdown(fd, SHUT_WR);
        ::close(fd);
        return;
      }
      ::close(fd);
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
  });

  platform_system::TcpConnection connection = listener.accept();
  bool accepted = false;
  platform_system::Context<> context(dispatcher, [&] {
    try {
      cn::LevinProtocol protocol(connection);
      cn::LevinProtocol::Command commandSlot;
      if (!protocol.readCommand(commandSlot)) {
        accepted = false;
        return;
      }
      EmptyRequest request;
      if (!cn::LevinProtocol::decode(commandSlot.buf, request)) {
        throw std::runtime_error("Failed to load_from_binary in command");
      }
      accepted = true;
    } catch (const std::exception&) {
      accepted = false;
    }
  });
  context.get();
  client.join();
  if (!clientOk.load()) {
    throw std::runtime_error("client failed to deliver the Levin packet");
  }
  return accepted;
}

// Child exit 0: every deep payload was rejected and the process survived.
// Any other exit, or death by signal, is the bug.
int rejectDeepPayloads() {
  ::alarm(20);
  const uint32_t commands[] = {
    kHandshakeCommand,
    kTimedSyncCommand,
    kPingCommand,
    kNotifyNewBlockCommand
  };
  const std::string objects = nestedObjects(kOverflowNesting);
  const std::string arrays = nestedArrays(kOverflowNesting);
  const std::string arrayObjects = nestedArraysOfObjects(kOverflowNesting);

  if (decodeAccepted(objects) || decodeAccepted(arrays) || decodeAccepted(arrayObjects)) {
    return 1;
  }
  if (loadFromBinaryAccepted(objects) || loadFromBinaryAccepted(arrays) || loadFromBinaryAccepted(arrayObjects)) {
    return 2;
  }
  for (uint32_t command : commands) {
    if (connectionAccepts(command, objects)) {
      return 3;
    }
  }
  if (connectionAccepts(kHandshakeCommand, arrays) || connectionAccepts(kHandshakeCommand, arrayObjects)) {
    return 4;
  }
  return 0;
}

void expectChildRejects(int (*childMain)()) {
  pid_t pid = ::fork();
  ASSERT_GE(pid, 0);
  if (pid == 0) {
    int code = 9;
    try {
      code = childMain();
    } catch (const std::exception&) {
      code = 8;
    } catch (...) {
      code = 7;
    }
    _exit(code);
  }

  int status = 0;
  bool finished = false;
  for (int i = 0; i < 400; ++i) {
    pid_t waited = ::waitpid(pid, &status, WNOHANG);
    if (waited == pid) {
      finished = true;
      break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
  if (!finished) {
    ::kill(pid, SIGKILL);
    ::waitpid(pid, &status, 0);
    FAIL() << "parser did not return; killed child";
  }
  if (WIFSIGNALED(status)) {
    FAIL() << "process died with signal " << WTERMSIG(status)
           << " while parsing a nested peer payload";
  }
  ASSERT_TRUE(WIFEXITED(status));
  EXPECT_EQ(0, WEXITSTATUS(status));
}

} // namespace

TEST(NestedPortableStorage, ModestObjectNestingStillDecodes) {
  EXPECT_TRUE(decodeAccepted(nestedObjects(kAcceptedNesting)));
  EXPECT_TRUE(decodeAccepted(nestedArrays(kAcceptedNesting)));
  EXPECT_TRUE(decodeAccepted(nestedArraysOfObjects(kAcceptedNesting)));
  FlatValue decoded;
  decoded.value = 0;
  std::string document = flatDocument(0x11223344u);
  EXPECT_TRUE(acceptOnConnectionStack([&] {
    return cn::loadFromBinaryKeyValue(decoded, document);
  }));
  EXPECT_EQ(0x11223344u, decoded.value);
  EXPECT_FALSE(connectionAccepts(kHandshakeCommand, std::string()));
}

TEST(NestedPortableStorage, DeepNestingOnConnectionStackIsRejected) {
  expectChildRejects(rejectDeepPayloads);
}
