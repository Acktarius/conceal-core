// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license.

#include "gtest/gtest.h"

#include <cstdint>
#include <memory>

#include <boost/filesystem.hpp>
#include <boost/utility/value_init.hpp>

#include "SecureTempDirectory.h"

#include "Common/StringTools.h"
#include "CryptoNoteCore/Account.h"
#include "CryptoNoteCore/Checkpoints.h"
#include "CryptoNoteCore/Core.h"
#include "CryptoNoteCore/CoreConfig.h"
#include "CryptoNoteCore/CryptoNoteTools.h"
#include "CryptoNoteCore/MinerConfig.h"
#include "crypto/hash.h"
#include "Logging/ConsoleLogger.h"

namespace
{
  const char UNMATCHED_CHECKPOINT_HASH[] =
      "0000000000000000000000000000000000000000000000000000000000000000";

  // Height used to stand in for the next compiled checkpoint (mainnet spacing
  // is 10000). The admission rule depends on the height, not on the spacing.
  const uint32_t LOCK_HEIGHT = 3;

  class CheckpointProofOfWork : public ::testing::Test
  {
  protected:
    CheckpointProofOfWork()
        : currency(cn::CurrencyBuilder(logger).currency())
    {
    }

    void SetUp() override
    {
      ASSERT_NO_THROW(
          dataDir = unit_test::createSecureTempDirectory("ccx-checkpoint-pow-"));

      miner.generate();

      cn::CoreConfig config;
      config.configFolder = dataDir.string();
      config.configFolderDefaulted = false;
      config.testnet = false;

      cn::MinerConfig minerConfig;
      node.reset(new cn::core(currency, nullptr, logger, false, false));
      ASSERT_TRUE(node->init(config, minerConfig, false));
      fixedTimestamp = static_cast<uint64_t>(time(nullptr));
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

    void setFutureCheckpoint(uint32_t height)
    {
      cn::Checkpoints checkpoints(logger);
      ASSERT_TRUE(checkpoints.add_checkpoint(height, UNMATCHED_CHECKPOINT_HASH));
      node->set_checkpoints(std::move(checkpoints));
    }

    bool makeBlockTemplate(cn::Block &block, cn::difficulty_type &difficulty, uint32_t &height)
    {
      difficulty = 0;
      height = 0;
      if (!node->get_block_template(block, miner.getAccountKeys().address, difficulty, height, cn::BinaryArray()))
      {
        return false;
      }
      block.timestamp = fixedTimestamp;
      return true;
    }

    bool meetsProofOfWork(const cn::Block &block, cn::difficulty_type difficulty) const
    {
      crypto::cn_context context;
      crypto::Hash proof = cn::NULL_HASH;
      return currency.checkProofOfWork(context, block, difficulty, proof);
    }

    bool submitBlock(const cn::Block &block, cn::block_verification_context &bvc)
    {
      bvc = boost::value_initialized<cn::block_verification_context>();
      return node->handle_incoming_block_blob(cn::toBinaryArray(block), bvc, false, false);
    }

    bool onMainChain(bool handled, const cn::block_verification_context &bvc) const
    {
      return handled && bvc.m_added_to_main_chain && !bvc.m_verification_failed;
    }

    // Blocks at difficulty 1 satisfy proof of work for every nonce. Extend the
    // chain with those, then return the first template whose proof does not
    // meet the next-block difficulty.
    bool extendUntilProofIsRequired(cn::Block &weakBlock, cn::difficulty_type &weakDifficulty)
    {
      for (uint32_t step = 0; step < 8; ++step)
      {
        cn::Block block;
        cn::difficulty_type difficulty = 0;
        uint32_t height = 0;
        if (!makeBlockTemplate(block, difficulty, height))
        {
          return false;
        }

        bool foundMiss = false;
        for (uint32_t nonce = 0; nonce < 64; ++nonce)
        {
          block.nonce = nonce;
          if (difficulty > 1 && !meetsProofOfWork(block, difficulty))
          {
            weakBlock = block;
            weakDifficulty = difficulty;
            foundMiss = true;
            break;
          }
        }

        if (foundMiss)
        {
          return true;
        }

        if (difficulty > 1)
        {
          return false;
        }

        cn::block_verification_context bvc;
        if (!onMainChain(submitBlock(block, bvc), bvc))
        {
          return false;
        }
      }
      return false;
    }

    logging::ConsoleLogger logger;
    cn::Currency currency;
    boost::filesystem::path dataDir;
    cn::AccountBase miner;
    std::unique_ptr<cn::core> node;
    uint64_t fixedTimestamp = 0;
  };
}

// A peer block that misses the next-block difficulty must not become the main
// chain tip while the height is inside the checkpoint zone but is not itself
// a checkpoint. P2P (new block, lite block, sync response) and RPC submitblock
// all enter through handle_incoming_block_blob.
TEST_F(CheckpointProofOfWork, RejectsMainChainBlockThatMissesProofOfWorkBetweenCheckpoints)
{
  setFutureCheckpoint(100);

  cn::Block weakBlock;
  cn::difficulty_type difficulty = 0;
  ASSERT_TRUE(extendUntilProofIsRequired(weakBlock, difficulty));
  ASSERT_GT(difficulty, 1u);
  ASSERT_FALSE(meetsProofOfWork(weakBlock, difficulty));

  const uint32_t heightBefore = node->get_current_blockchain_height();
  ASSERT_LT(heightBefore, 100u);
  ASSERT_NE(heightBefore, 100u);
  const crypto::Hash weakId = cn::get_block_hash(weakBlock);
  ASSERT_EQ(node->get_tail_id(), weakBlock.previousBlockHash);

  cn::block_verification_context bvc;
  const bool handled = submitBlock(weakBlock, bvc);

  EXPECT_FALSE(onMainChain(handled, bvc))
      << "main chain accepted a block whose proof of work misses difficulty " << difficulty;
  EXPECT_TRUE(bvc.m_verification_failed);
  EXPECT_FALSE(node->have_block(weakId));
  EXPECT_EQ(heightBefore, node->get_current_blockchain_height());
  EXPECT_NE(weakId, node->getBlockIdByHeight(heightBefore - 1));

  // The miner's coinbase must not be confirmed on this node.
  cn::Block stored;
  EXPECT_FALSE(node->getBlockByHash(weakId, stored));
}

// Once the chain length reaches an unmatched checkpoint, a sibling that forks
// from the last matched block (genesis) must still be admissible. Otherwise a
// tip built under the checkpoint can no longer be replaced by the public chain.
TEST_F(CheckpointProofOfWork, AllowsHonestForkAtOrBelowUnmatchedCheckpoint)
{
  setFutureCheckpoint(LOCK_HEIGHT);
  ASSERT_EQ(1u, node->get_current_blockchain_height());

  cn::Block honest;
  cn::difficulty_type firstDifficulty = 0;
  uint32_t firstHeight = 0;
  ASSERT_TRUE(makeBlockTemplate(honest, firstDifficulty, firstHeight));
  ASSERT_EQ(1u, firstHeight);
  ASSERT_EQ(1u, firstDifficulty);
  honest.nonce = 7;
  ASSERT_TRUE(meetsProofOfWork(honest, firstDifficulty));
  const crypto::Hash honestId = cn::get_block_hash(honest);
  const crypto::Hash genesisId = honest.previousBlockHash;

  cn::Block first;
  cn::difficulty_type difficulty = 0;
  uint32_t height = 0;
  ASSERT_TRUE(makeBlockTemplate(first, difficulty, height));
  first.timestamp = fixedTimestamp;
  first.nonce = 1;
  ASSERT_TRUE(meetsProofOfWork(first, difficulty));

  cn::block_verification_context bvc;
  ASSERT_TRUE(onMainChain(submitBlock(first, bvc), bvc));

  cn::Block second;
  ASSERT_TRUE(makeBlockTemplate(second, difficulty, height));
  second.timestamp = fixedTimestamp;
  second.nonce = 2;
  ASSERT_EQ(1u, difficulty);
  ASSERT_TRUE(meetsProofOfWork(second, difficulty));
  ASSERT_TRUE(onMainChain(submitBlock(second, bvc), bvc));

  // Next block would be the checkpoint, but that hash was never matched.
  ASSERT_EQ(LOCK_HEIGHT, node->get_current_blockchain_height());
  ASSERT_NE(UNMATCHED_CHECKPOINT_HASH, common::podToHex(node->get_tail_id()));

  const uint32_t tipHeight = node->get_current_blockchain_height() - 1;
  const crypto::Hash poisonedTip = node->getBlockIdByHeight(tipHeight);
  const size_t alternativesBefore = node->get_alternative_blocks_count();

  const bool handled = submitBlock(honest, bvc);

  EXPECT_TRUE(handled);
  EXPECT_FALSE(bvc.m_verification_failed);
  EXPECT_FALSE(bvc.m_marked_as_orphaned);
  EXPECT_TRUE(node->have_block(honestId));
  EXPECT_TRUE(bvc.m_added_to_main_chain || node->get_alternative_blocks_count() > alternativesBefore);

  // The fork parent is still the genesis block, which is the last matched height.
  EXPECT_EQ(genesisId, honest.previousBlockHash);
  if (!bvc.m_switched_to_alt_chain)
  {
    EXPECT_EQ(poisonedTip, node->getBlockIdByHeight(tipHeight));
  }
}
