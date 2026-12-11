// Copyright (c) 2018-2023 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

// Spec for the peer-controlled binary array length bug.
// These tests fail while a short payload can declare a container length that
// is allocated and constructed before the missing elements are read.
//
// Production callers that feed peer bytes into this parser:
//   CryptoNoteProtocolHandler::handle_response_get_objects
//   core::handle_incoming_tx / handle_incoming_block_blob
// via cn::fromBinaryArray (CryptoNoteTools.h).
//
// Covered resize-before-read sites:
//   serializeContainer (vin, vout, tx_hashes, multisignature keys)
//   serializeVarintVector (key input output indexes)
//   BinaryInputStreamSerializer::operator()(std::string) (transaction extra)
//   KVBinaryInputStreamSerializer readString (P2P portable-storage strings)
//
// Not covered here, and why:
//   std::list uses the same serializeContainer template; no peer message in
//   CryptoNoteProtocolDefinitions deserializes a std::list with the binary
//   serializer. A fix in beginArray or serializeContainer covers it.
//   serializeMap reserves buckets before reading elements, but peer KV
//   messages are parsed into JsonValue one element at a time
//   (KVBinaryInputStreamSerializer::loadArray) before JsonInputValueSerializer
//   reports that actual length. No BinaryInputStreamSerializer path from the
//   network into unordered_map was found.
//   readSequence constructs one element per successful read. It does not
//   resize to the declared length first. Callers are on-disk indexes and the
//   transaction pool, not the P2P payload parser.

#include "gtest/gtest.h"

#include <cstdint>
#include <fstream>
#include <new>
#include <stdexcept>
#include <string>
#include <sys/resource.h>
#include <vector>

#include "Common/MemoryInputStream.h"
#include "Common/StreamTools.h"
#include "Common/VectorOutputStream.h"
#include "CryptoNoteConfig.h"
#include "CryptoNoteCore/CryptoNoteSerialization.h"
#include "CryptoNoteCore/CryptoNoteTools.h"
#include "Serialization/BinaryInputStreamSerializer.h"
#include "Serialization/BinaryOutputStreamSerializer.h"
#include "Serialization/KVBinaryCommon.h"
#include "Serialization/KVBinaryInputStreamSerializer.h"

namespace {

constexpr size_t kHeadroom = 32 * 1024 * 1024;
constexpr size_t kProbeElements = 200000;
constexpr size_t kSmallContainerBound = 1024;
// LevinProtocol::readCommand rejects packets above this (LevinProtocol.cpp).
constexpr size_t kLevinMaxPacket = 100000000;

size_t procStatusKb(const char* key) {
  std::ifstream in("/proc/self/status");
  std::string line;
  const std::string prefix = std::string(key) + ":";
  while (std::getline(in, line)) {
    if (line.compare(0, prefix.size(), prefix) == 0) {
      return static_cast<size_t>(std::strtoull(line.c_str() + prefix.size(), nullptr, 10));
    }
  }
  return 0;
}

size_t rssBytes() {
  return procStatusKb("VmRSS") * 1024;
}

class AddressSpaceLimit {
public:
  explicit AddressSpaceLimit(size_t headroom) {
    if (getrlimit(RLIMIT_AS, &previous_) != 0) {
      throw std::runtime_error("getrlimit(RLIMIT_AS) failed");
    }
    rlimit next = previous_;
    const size_t used = procStatusKb("VmSize") * 1024;
    next.rlim_cur = static_cast<rlim_t>(used + headroom);
    if (setrlimit(RLIMIT_AS, &next) != 0) {
      throw std::runtime_error("setrlimit(RLIMIT_AS) failed");
    }
    active_ = true;
  }

  AddressSpaceLimit(const AddressSpaceLimit&) = delete;
  AddressSpaceLimit& operator=(const AddressSpaceLimit&) = delete;

  ~AddressSpaceLimit() {
    if (active_) {
      setrlimit(RLIMIT_AS, &previous_);
    }
  }

private:
  rlimit previous_{};
  bool active_{false};
};

enum class Attempt { Rejected, Accepted, Allocated };

template <typename Fn>
Attempt attemptUnderLimit(Fn&& fn) {
  AddressSpaceLimit limit(kHeadroom);
  try {
    fn();
    return Attempt::Accepted;
  } catch (const std::bad_alloc&) {
    return Attempt::Allocated;
  } catch (const std::exception&) {
    return Attempt::Rejected;
  }
}

void expectRejectedWithoutAllocation(Attempt attempt) {
  switch (attempt) {
  case Attempt::Rejected:
    break;
  case Attempt::Allocated:
    FAIL() << "declared length was allocated before the short payload was refused";
    break;
  case Attempt::Accepted:
    FAIL() << "truncated payload was accepted";
    break;
  }
}

size_t countPastHeadroom(size_t elementSize) {
  return (kHeadroom * 3) / elementSize + 1;
}

cn::BinaryArray transactionWithInputCount(size_t count) {
  cn::BinaryArray buf;
  common::VectorOutputStream stream(buf);
  cn::BinaryOutputStreamSerializer serializer(stream);
  uint8_t version = 1;
  uint64_t unlockTime = 0;
  serializer(version, "version");
  serializer(unlockTime, "unlock_time");
  serializer.beginArray(count, "vin");
  return buf;
}

cn::BinaryArray transactionWithOutputCount(size_t count) {
  cn::BinaryArray buf;
  common::VectorOutputStream stream(buf);
  cn::BinaryOutputStreamSerializer serializer(stream);
  uint8_t version = 1;
  uint64_t unlockTime = 0;
  serializer(version, "version");
  serializer(unlockTime, "unlock_time");
  size_t inputs = 0;
  serializer.beginArray(inputs, "vin");
  serializer.endArray();
  serializer.beginArray(count, "vout");
  return buf;
}

cn::BinaryArray transactionWithExtraSize(size_t extraBytes) {
  cn::BinaryArray buf;
  common::VectorOutputStream stream(buf);
  cn::BinaryOutputStreamSerializer serializer(stream);
  uint8_t version = 1;
  uint64_t unlockTime = 0;
  serializer(version, "version");
  serializer(unlockTime, "unlock_time");
  size_t none = 0;
  serializer.beginArray(none, "vin");
  serializer.endArray();
  serializer.beginArray(none, "vout");
  serializer.endArray();
  common::writeVarint(stream, static_cast<uint64_t>(extraBytes));
  return buf;
}

cn::BinaryArray transactionWithKeyOffsets(size_t offsetCount) {
  cn::BinaryArray buf;
  common::VectorOutputStream stream(buf);
  cn::BinaryOutputStreamSerializer serializer(stream);
  uint8_t version = 1;
  uint64_t unlockTime = 0;
  serializer(version, "version");
  serializer(unlockTime, "unlock_time");
  size_t inputs = 1;
  serializer.beginArray(inputs, "vin");
  uint8_t tag = 0x2;
  serializer.binary(&tag, sizeof(tag), "type");
  uint64_t amount = 0;
  serializer(amount, "amount");
  serializer.beginArray(offsetCount, "key_offsets");
  return buf;
}

cn::BinaryArray transactionWithMultisigKeys(size_t keyCount) {
  cn::BinaryArray buf;
  common::VectorOutputStream stream(buf);
  cn::BinaryOutputStreamSerializer serializer(stream);
  uint8_t version = 1;
  uint64_t unlockTime = 0;
  serializer(version, "version");
  serializer(unlockTime, "unlock_time");
  size_t inputs = 0;
  serializer.beginArray(inputs, "vin");
  serializer.endArray();
  size_t outputs = 1;
  serializer.beginArray(outputs, "vout");
  uint64_t amount = 0;
  serializer(amount, "amount");
  uint8_t tag = 0x3;
  serializer.binary(&tag, sizeof(tag), "type");
  serializer.beginArray(keyCount, "keys");
  return buf;
}

cn::BinaryArray blockWithHashCount(size_t hashCount) {
  cn::Block block;
  block.majorVersion = 1;
  block.minorVersion = 0;
  block.timestamp = 1;
  block.baseTransaction.version = 1;
  cn::BaseInput coinbase;
  coinbase.blockIndex = 0;
  block.baseTransaction.inputs.push_back(coinbase);

  cn::BinaryArray buf = cn::toBinaryArray(block);
  if (buf.empty() || buf.back() != 0) {
    throw std::runtime_error("coinbase block did not end in a zero tx_hashes varint");
  }
  buf.pop_back();
  common::VectorOutputStream stream(buf);
  common::writeVarint(stream, static_cast<uint64_t>(hashCount));
  return buf;
}

void parseTransaction(const cn::BinaryArray& blob) {
  common::MemoryInputStream stream(blob.data(), blob.size());
  cn::BinaryInputStreamSerializer serializer(stream);
  cn::Transaction tx;
  cn::serialize(tx, serializer);
}

void parseBlock(const cn::BinaryArray& blob) {
  common::MemoryInputStream stream(blob.data(), blob.size());
  cn::BinaryInputStreamSerializer serializer(stream);
  cn::Block block;
  cn::serialize(block, serializer);
}

void appendBytes(cn::BinaryArray& buf, const void* data, size_t size) {
  const auto* bytes = static_cast<const uint8_t*>(data);
  buf.insert(buf.end(), bytes, bytes + size);
}

void appendPortableSize(cn::BinaryArray& buf, size_t value) {
  if (value <= 63) {
    const uint8_t packed = static_cast<uint8_t>((value << 2) | cn::PORTABLE_RAW_SIZE_MARK_BYTE);
    appendBytes(buf, &packed, sizeof(packed));
  } else if (value <= 16383) {
    const uint16_t packed = static_cast<uint16_t>((value << 2) | cn::PORTABLE_RAW_SIZE_MARK_WORD);
    appendBytes(buf, &packed, sizeof(packed));
  } else if (value <= 1073741823u) {
    const uint32_t packed = static_cast<uint32_t>((value << 2) | cn::PORTABLE_RAW_SIZE_MARK_DWORD);
    appendBytes(buf, &packed, sizeof(packed));
  } else {
    const uint64_t packed = (static_cast<uint64_t>(value) << 2) | cn::PORTABLE_RAW_SIZE_MARK_INT64;
    appendBytes(buf, &packed, sizeof(packed));
  }
}

cn::BinaryArray kvStringPayload(size_t declared) {
  cn::BinaryArray buf;
  cn::KVBinaryStorageBlockHeader header{};
  header.m_signature_a = cn::PORTABLE_STORAGE_SIGNATUREA;
  header.m_signature_b = cn::PORTABLE_STORAGE_SIGNATUREB;
  header.m_ver = cn::PORTABLE_STORAGE_FORMAT_VER;
  appendBytes(buf, &header, sizeof(header));
  appendPortableSize(buf, 1);
  const uint8_t nameLength = 1;
  appendBytes(buf, &nameLength, sizeof(nameLength));
  buf.push_back(static_cast<uint8_t>('x'));
  const uint8_t type = cn::BIN_KV_SERIALIZE_TYPE_STRING;
  appendBytes(buf, &type, sizeof(type));
  appendPortableSize(buf, declared);
  return buf;
}

void parseKv(const cn::BinaryArray& blob) {
  common::MemoryInputStream stream(blob.data(), blob.size());
  cn::KVBinaryInputStreamSerializer serializer(stream);
}

} // namespace

TEST(DeclaredArraySize, BeginArrayStillAcceptsASmallCount) {
  cn::BinaryArray buf;
  common::VectorOutputStream stream(buf);
  common::writeVarint(stream, static_cast<uint64_t>(2));
  common::MemoryInputStream in(buf.data(), buf.size());
  cn::BinaryInputStreamSerializer serializer(in);
  size_t reported = 0;
  ASSERT_TRUE(serializer.beginArray(reported, "vin"));
  EXPECT_EQ(2u, reported);
}

TEST(DeclaredArraySize, BeginArrayRejectsACountWhoseObjectsWouldBeMultiGigabyte) {
  constexpr uint64_t count = 100000000ull;
  EXPECT_LT(count, 128ull * 1024 * 1024);
  EXPECT_GT(count * sizeof(cn::TransactionInput), 2ull * 1024 * 1024 * 1024);

  cn::BinaryArray buf;
  common::VectorOutputStream stream(buf);
  common::writeVarint(stream, count);
  common::MemoryInputStream in(buf.data(), buf.size());
  cn::BinaryInputStreamSerializer serializer(in);
  size_t reported = 0;
  bool accepted = false;
  bool rejected = false;
  try {
    accepted = serializer.beginArray(reported, "vin");
  } catch (const std::bad_alloc&) {
    FAIL() << "beginArray tried to allocate the declared array";
  } catch (const std::exception&) {
    rejected = true;
  }
  if (!accepted) {
    rejected = true;
  }
  EXPECT_TRUE(rejected) << "beginArray accepted " << count
                        << ", which is below 128*1024*1024 and would construct "
                        << (count * sizeof(cn::TransactionInput)) << " bytes of TransactionInput";
}

TEST(DeclaredArraySize, LegitimateSmallTransactionStillParses) {
  cn::Transaction tx;
  tx.version = 1;
  tx.unlockTime = 0;
  cn::BaseInput coinbase;
  coinbase.blockIndex = 1;
  tx.inputs.push_back(coinbase);

  const cn::BinaryArray blob = cn::toBinaryArray(tx);
  ASSERT_LT(blob.size(), kLevinMaxPacket);
  ASSERT_LT(blob.size(), cn::parameters::CRYPTONOTE_MAX_TX_SIZE);

  const Attempt attempt = attemptUnderLimit([&blob] {
    cn::Transaction parsed;
    if (!cn::fromBinaryArray(parsed, blob)) {
      throw std::runtime_error("legitimate transaction was rejected");
    }
    if (parsed.inputs.size() != 1) {
      throw std::runtime_error("legitimate transaction lost its input");
    }
  });
  EXPECT_EQ(static_cast<int>(Attempt::Accepted), static_cast<int>(attempt));
}

TEST(DeclaredArraySize, TruncatedTransactionInputsStayUnallocated) {
  const cn::BinaryArray blob = transactionWithInputCount(kProbeElements);
  ASSERT_LT(blob.size(), 64u);
  ASSERT_LT(blob.size(), kLevinMaxPacket);
  ASSERT_LT(blob.size(), cn::parameters::CRYPTONOTE_MAX_TX_SIZE);

  const size_t before = rssBytes();
  cn::Transaction tx;
  const bool parsed = cn::fromBinaryArray(tx, blob);
  const size_t after = rssBytes();
  const size_t delta = after > before ? after - before : 0;

  EXPECT_FALSE(parsed);
  EXPECT_LT(tx.inputs.size(), kSmallContainerBound)
      << "fromBinaryArray resized vin to " << tx.inputs.size()
      << " from a " << blob.size() << "-byte payload (RSS delta " << delta << ")";
  EXPECT_LT(delta, 4u * 1024 * 1024)
      << "constructing the declared inputs touched " << delta << " bytes of RSS";
}

TEST(DeclaredArraySize, TruncatedTransactionInputsDoNotRequestAHugeAllocation) {
  const size_t count = countPastHeadroom(sizeof(cn::TransactionInput));
  const cn::BinaryArray blob = transactionWithInputCount(count);
  ASSERT_LT(blob.size(), 64u);
  expectRejectedWithoutAllocation(attemptUnderLimit([&blob] { parseTransaction(blob); }));
}

TEST(DeclaredArraySize, TruncatedTransactionOutputsStayUnallocated) {
  const cn::BinaryArray blob = transactionWithOutputCount(kProbeElements);
  ASSERT_LT(blob.size(), 64u);
  cn::Transaction tx;
  EXPECT_FALSE(cn::fromBinaryArray(tx, blob));
  EXPECT_LT(tx.outputs.size(), kSmallContainerBound)
      << "fromBinaryArray resized vout to " << tx.outputs.size();
}

TEST(DeclaredArraySize, TruncatedTransactionOutputsDoNotRequestAHugeAllocation) {
  const size_t count = countPastHeadroom(sizeof(cn::TransactionOutput));
  const cn::BinaryArray blob = transactionWithOutputCount(count);
  expectRejectedWithoutAllocation(attemptUnderLimit([&blob] { parseTransaction(blob); }));
}

TEST(DeclaredArraySize, TruncatedBlockHashesStayUnallocated) {
  const cn::BinaryArray blob = blockWithHashCount(kProbeElements);
  ASSERT_LT(blob.size(), kLevinMaxPacket);
  ASSERT_LT(blob.size(), cn::parameters::CRYPTONOTE_MAX_BLOCK_BLOB_SIZE);
  cn::Block block;
  EXPECT_FALSE(cn::fromBinaryArray(block, blob));
  EXPECT_LT(block.transactionHashes.size(), kSmallContainerBound)
      << "fromBinaryArray resized tx_hashes to " << block.transactionHashes.size();
}

TEST(DeclaredArraySize, TruncatedBlockHashesDoNotRequestAHugeAllocation) {
  const size_t count = countPastHeadroom(sizeof(crypto::Hash));
  const cn::BinaryArray blob = blockWithHashCount(count);
  expectRejectedWithoutAllocation(attemptUnderLimit([&blob] { parseBlock(blob); }));
}

TEST(DeclaredArraySize, TruncatedKeyOffsetsDoNotRequestAHugeAllocation) {
  const size_t count = countPastHeadroom(sizeof(uint32_t));
  const cn::BinaryArray blob = transactionWithKeyOffsets(count);
  ASSERT_LT(blob.size(), 64u);
  expectRejectedWithoutAllocation(attemptUnderLimit([&blob] { parseTransaction(blob); }));
}

TEST(DeclaredArraySize, TruncatedMultisigKeysDoNotRequestAHugeAllocation) {
  const size_t count = countPastHeadroom(sizeof(crypto::PublicKey));
  const cn::BinaryArray blob = transactionWithMultisigKeys(count);
  ASSERT_LT(blob.size(), 64u);
  expectRejectedWithoutAllocation(attemptUnderLimit([&blob] { parseTransaction(blob); }));
}

TEST(DeclaredArraySize, TruncatedExtraStringDoesNotRequestAHugeAllocation) {
  constexpr size_t declared = 64 * 1024 * 1024;
  ASSERT_LE(declared, 128u * 1024 * 1024);
  ASSERT_GT(declared, kHeadroom);
  const cn::BinaryArray blob = transactionWithExtraSize(declared);
  ASSERT_LT(blob.size(), 64u);
  expectRejectedWithoutAllocation(attemptUnderLimit([&blob] { parseTransaction(blob); }));
}

TEST(DeclaredArraySize, TruncatedKvStringDoesNotRequestAHugeAllocation) {
  constexpr size_t declared = 64 * 1024 * 1024;
  ASSERT_LE(declared, 128u * 1024 * 1024);
  ASSERT_GT(declared, kHeadroom);
  const cn::BinaryArray blob = kvStringPayload(declared);
  ASSERT_LT(blob.size(), 64u);
  expectRejectedWithoutAllocation(attemptUnderLimit([&blob] { parseKv(blob); }));
}
