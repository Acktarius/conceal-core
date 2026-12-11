// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license.

// Spec for the peer-triggered crash in crypto_ops::check_ring_signature.
// These tests fail while that crash is reachable and pass once a transaction
// with a non-increasing ring is rejected before the per-member stack allocation.
//
// Not covered here: crypto_ops::generate_ring_signature uses the same alloca,
// but only the local wallet calls it while building a signature. The RPC
// key-image proof calls check_ring_signature with a fixed ring of one.

#include "gtest/gtest.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include <pthread.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <boost/filesystem.hpp>
#include <boost/utility/value_init.hpp>

#include "SecureTempDirectory.h"

#include "Common/StringTools.h"
#include "CryptoNoteConfig.h"
#include "CryptoNoteCore/Account.h"
#include "CryptoNoteCore/Checkpoints.h"
#include "CryptoNoteCore/Core.h"
#include "CryptoNoteCore/CoreConfig.h"
#include "CryptoNoteCore/CryptoNoteBasic.h"
#include "CryptoNoteCore/CryptoNoteTools.h"
#include "CryptoNoteCore/IBlock.h"
#include "CryptoNoteCore/MinerConfig.h"
#include "Logging/ConsoleLogger.h"
#include "crypto/crypto.h"

namespace
{
  // P2P connection handlers run on this stack. See
  // src/Platform/Linux/System/Dispatcher.cpp (STACK_SIZE).
  const size_t kProtocolStackSize = 512 * 1024;

  // Two 32-byte points per ring member inside check_ring_signature's alloca.
  // 150000 members are about 9.6 MiB: under the 50 MiB packet cap and the
  // 1 GiB transaction cap, and over both this protocol stack and an 8 MiB
  // default thread stack.
  const size_t kOversizedRingMembers = 150000;

  // Same constants as Blockchain::check_tx_input. A key image must satisfy
  // scalarmultKey(image, kOrder) == kIdentity or verification returns first.
  const crypto::KeyImage kIdentity = {
      {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}};
  const crypto::KeyImage kOrder = {
      {0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2,
       0xde, 0xf9, 0xde, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10}};

  const int kRejected = 0;
  const int kNotRejected = 1;
  const int kThrew = 2;
  const int kThreadFailed = 3;

  struct AdmissionRequest
  {
    cn::core *node;
    const cn::BinaryArray *blob;
    bool keptByBlock;
    int code;
  };

  void *admitOnProtocolStack(void *arg)
  {
    AdmissionRequest *request = static_cast<AdmissionRequest *>(arg);
    try
    {
      const size_t poolBefore = request->node->get_pool_transactions_count();
      cn::tx_verification_context tvc =
          boost::value_initialized<cn::tx_verification_context>();
      const bool handled =
          request->node->handle_incoming_tx(*request->blob, tvc, request->keptByBlock);
      const size_t poolAfter = request->node->get_pool_transactions_count();

      const bool stayedOut = !tvc.m_added_to_pool && poolAfter == poolBefore &&
                             !tvc.m_should_be_relayed;
      // Relayed transactions must be failed closed. Block-carried transactions
      // skip the mempool size check, so survival plus "not relayed and not
      // pooled" is the same requirement: the ring was refused.
      const bool failed = request->keptByBlock ? stayedOut
                                               : (stayedOut && tvc.m_verification_failed && !handled);
      request->code = failed ? kRejected : kNotRejected;
    }
    catch (const std::exception &)
    {
      request->code = kThrew;
    }
    catch (...)
    {
      request->code = kThrew;
    }
    return nullptr;
  }

  int admitInForkedProtocolStack(cn::core &node, const cn::BinaryArray &blob, bool keptByBlock)
  {
    const pid_t child = fork();
    if (child < 0)
    {
      return kThreadFailed;
    }
    if (child == 0)
    {
      AdmissionRequest request;
      request.node = &node;
      request.blob = &blob;
      request.keptByBlock = keptByBlock;
      request.code = kThreadFailed;

      pthread_attr_t attr;
      if (pthread_attr_init(&attr) != 0 ||
          pthread_attr_setstacksize(&attr, kProtocolStackSize) != 0)
      {
        _exit(kThreadFailed);
      }

      pthread_t thread;
      if (pthread_create(&thread, &attr, admitOnProtocolStack, &request) != 0)
      {
        pthread_attr_destroy(&attr);
        _exit(kThreadFailed);
      }
      pthread_attr_destroy(&attr);
      pthread_join(thread, nullptr);
      _exit(request.code);
    }

    int status = 0;
    if (waitpid(child, &status, 0) < 0)
    {
      return kThreadFailed;
    }
    if (WIFSIGNALED(status))
    {
      return 128 + WTERMSIG(status);
    }
    if (!WIFEXITED(status))
    {
      return kThreadFailed;
    }
    return WEXITSTATUS(status);
  }

  std::string admissionFailure(int status)
  {
    if (status > 128)
    {
      return std::string("admission crashed with signal ") + strsignal(status - 128);
    }
    if (status == kNotRejected)
    {
      return "oversized duplicate ring was accepted or left relayable";
    }
    if (status == kThrew)
    {
      return "admission threw instead of rejecting the ring";
    }
    if (status == kThreadFailed)
    {
      return "failed to run admission on the protocol stack";
    }
    return "admission returned status " + std::to_string(status);
  }

  class OversizedRingSignature : public ::testing::Test
  {
  protected:
    OversizedRingSignature()
        : currency(cn::CurrencyBuilder(logger)
                       .lockedTxAllowedDeltaBlocks(100)
                       .currency())
    {
    }

    void SetUp() override
    {
      ASSERT_NO_THROW(dataDir = unit_test::createSecureTempDirectory("ccx-ring-crash-"));

      cn::CoreConfig config;
      config.configFolder = dataDir.string();
      config.configFolderDefaulted = false;
      config.testnet = false;

      cn::MinerConfig minerConfig;
      node.reset(new cn::core(currency, nullptr, logger, false, false));
      ASSERT_TRUE(node->init(config, minerConfig, false));

      // A synced mainnet node whose height is above the last checkpoint in
      // CryptoNoteConfig.h takes the signature-verification branch. Pin a
      // checkpoint below this chain so the same branch is taken here.
      cn::Checkpoints checkpoints(logger);
      ASSERT_TRUE(checkpoints.add_checkpoint(0, common::podToHex(node->getBlockIdByHeight(0))));
      node->set_checkpoints(std::move(checkpoints));

      std::unique_ptr<cn::IBlock> genesis = node->getBlock(node->getBlockIdByHeight(0));
      ASSERT_TRUE(genesis != nullptr);
      ASSERT_FALSE(genesis->getBlock().baseTransaction.outputs.empty());
      const cn::TransactionOutput &output = genesis->getBlock().baseTransaction.outputs.front();
      ASSERT_EQ(typeid(cn::KeyOutput), output.target.type());
      genesisAmount = output.amount;
      ASSERT_GT(genesisAmount, 1u);

      cn::KeyPair spend = cn::generateKeyPair();
      crypto::generate_key_image(spend.publicKey, spend.secretKey, keyImage);
      ASSERT_EQ(kIdentity, crypto::scalarmultKey(keyImage, kOrder));
      outputKey = spend.publicKey;
    }

    void TearDown() override
    {
      if (node)
      {
        EXPECT_TRUE(node->deinit());
        node.reset();
      }
      boost::system::error_code ec;
      boost::filesystem::remove_all(dataDir, ec);
    }

    cn::BinaryArray duplicateRingTransaction(size_t ringMembers) const
    {
      cn::KeyInput input;
      input.amount = genesisAmount;
      input.keyImage = keyImage;
      input.outputIndexes.assign(ringMembers, 0);

      cn::KeyOutput key;
      key.key = outputKey;

      cn::Transaction tx;
      tx.version = cn::TRANSACTION_VERSION_1;
      tx.unlockTime = 0;
      tx.inputs.push_back(input);
      tx.outputs.push_back(cn::TransactionOutput{1, key});
      tx.signatures.resize(1);
      tx.signatures[0].assign(ringMembers, boost::value_initialized<crypto::Signature>());
      return cn::toBinaryArray(tx);
    }

    logging::ConsoleLogger logger;
    cn::Currency currency;
    boost::filesystem::path dataDir;
    std::unique_ptr<cn::core> node;
    uint64_t genesisAmount = 0;
    crypto::KeyImage keyImage;
    crypto::PublicKey outputKey;
  };
}

TEST_F(OversizedRingSignature, RelayedDuplicateRingIsRejectedWithoutCrashing)
{
  const cn::BinaryArray blob = duplicateRingTransaction(kOversizedRingMembers);
  ASSERT_LT(blob.size(), static_cast<size_t>(cn::P2P_DEFAULT_PACKET_MAX_SIZE));
  ASSERT_LT(blob.size(), currency.maxTxSize());
  ASSERT_GT(blob.size(), currency.blockGrantedFullRewardZone() * 2);

  const int status = admitInForkedProtocolStack(*node, blob, false);
  EXPECT_EQ(kRejected, status) << admissionFailure(status);
}

TEST_F(OversizedRingSignature, BlockCarriedDuplicateRingIsRejectedWithoutCrashing)
{
  const cn::BinaryArray blob = duplicateRingTransaction(kOversizedRingMembers);
  ASSERT_LT(blob.size(), static_cast<size_t>(cn::P2P_DEFAULT_PACKET_MAX_SIZE));
  ASSERT_LT(blob.size(), currency.maxTxSize());

  // keptByBlock skips tx_memory_pool's size check, which is the path used for
  // NOTIFY_NEW_BLOCK, sync objects, and lite blocks.
  const int status = admitInForkedProtocolStack(*node, blob, true);
  EXPECT_EQ(kRejected, status) << admissionFailure(status);
}

TEST_F(OversizedRingSignature, SingleMemberInvalidRingIsRejectedOnProtocolStack)
{
  const cn::BinaryArray blob = duplicateRingTransaction(1);
  const int status = admitInForkedProtocolStack(*node, blob, false);
  EXPECT_EQ(kRejected, status) << admissionFailure(status);
}
