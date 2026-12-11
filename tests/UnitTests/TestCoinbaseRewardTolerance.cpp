// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license.
//
// Spec for coinbase reward equality. These tests fail while block validation
// accepts a coinbase up to 10 atomic units above the calculated reward.

#include "gtest/gtest.h"

#include <cstdint>
#include <memory>
#include <vector>

#include <boost/filesystem.hpp>
#include <boost/utility/value_init.hpp>

#include "SecureTempDirectory.h"

#include "Common/Math.h"
#include "CryptoNoteCore/Account.h"
#include "CryptoNoteCore/Core.h"
#include "CryptoNoteCore/CoreConfig.h"
#include "CryptoNoteCore/CryptoNoteFormatUtils.h"
#include "CryptoNoteCore/CryptoNoteTools.h"
#include "CryptoNoteCore/MinerConfig.h"
#include "Logging/ConsoleLogger.h"

namespace
{
  uint64_t outputSum(const cn::Transaction &tx)
  {
    uint64_t sum = 0;
    for (const cn::TransactionOutput &out : tx.outputs)
    {
      sum += out.amount;
    }
    return sum;
  }

  class CoinbaseRewardTolerance : public ::testing::Test
  {
  protected:
    CoinbaseRewardTolerance()
        : currency(cn::CurrencyBuilder(logger).currency())
    {
    }

    void SetUp() override
    {
      ASSERT_NO_THROW(
          dataDir = unit_test::createSecureTempDirectory("ccx-coinbase-reward-"));

      miner.generate();

      cn::CoreConfig config;
      config.configFolder = dataDir.string();
      config.configFolderDefaulted = false;
      config.testnet = false;

      cn::MinerConfig minerConfig;
      node.reset(new cn::core(currency, nullptr, logger, false, false));
      ASSERT_TRUE(node->init(config, minerConfig, false));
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

    size_t blockSizeMedian() const
    {
      const uint32_t height = node->get_current_blockchain_height();
      const size_t window = currency.rewardBlocksWindow();
      const uint32_t start = height > window ? height - static_cast<uint32_t>(window) : 0;

      std::vector<size_t> sizes;
      sizes.reserve(height - start);
      for (uint32_t i = start; i < height; ++i)
      {
        size_t size = 0;
        EXPECT_TRUE(node->getBlockSize(node->getBlockIdByHeight(i), size));
        sizes.push_back(size);
      }
      return common::medianValue(sizes);
    }

    bool rewardFor(const cn::Block &block, uint64_t &reward, int64_t &emissionChange) const
    {
      uint64_t alreadyGenerated = 0;
      if (!node->getAlreadyGeneratedCoins(node->get_tail_id(), alreadyGenerated))
      {
        return false;
      }

      const size_t cumulative = cn::getObjectBinarySize(block.baseTransaction);
      return currency.getBlockReward(
          blockSizeMedian(), cumulative, alreadyGenerated, 0,
          cn::get_block_height(block), reward, emissionChange);
    }

    bool makeTemplate(cn::Block &block, cn::difficulty_type &difficulty)
    {
      uint32_t height = 0;
      return node->get_block_template(
          block, miner.getAccountKeys().address, difficulty, height, cn::BinaryArray());
    }

    bool setCoinbaseSum(cn::Block &block, uint64_t targetSum) const
    {
      if (block.baseTransaction.outputs.empty() || targetSum == 0)
      {
        return false;
      }

      size_t largest = 0;
      for (size_t i = 1; i < block.baseTransaction.outputs.size(); ++i)
      {
        if (block.baseTransaction.outputs[i].amount > block.baseTransaction.outputs[largest].amount)
        {
          largest = i;
        }
      }

      uint64_t others = 0;
      for (size_t i = 0; i < block.baseTransaction.outputs.size(); ++i)
      {
        if (i != largest)
        {
          others += block.baseTransaction.outputs[i].amount;
        }
      }
      if (targetSum <= others)
      {
        return false;
      }

      block.baseTransaction.outputs[largest].amount = targetSum - others;
      return block.baseTransaction.outputs[largest].amount != 0;
    }

    bool submit(const cn::Block &block, cn::block_verification_context &bvc)
    {
      bvc = boost::value_initialized<cn::block_verification_context>();
      return node->handle_incoming_block_blob(cn::toBinaryArray(block), bvc, false, false);
    }

    static bool accepted(bool handled, const cn::block_verification_context &bvc)
    {
      return handled && bvc.m_added_to_main_chain && !bvc.m_verification_failed;
    }

    // The block must not be admitted, and rejecting it must not leave the
    // coinbase outputs indexed. If it is admitted, record that the extra units
    // were stored while emission advanced only by the formula.
    void expectExactCoinbaseOnly(cn::Block block, uint64_t reward, int64_t emissionChange, uint64_t delta)
    {
      const uint32_t heightBefore = node->get_current_blockchain_height();
      const uint64_t coinsBefore = node->coinsEmittedAtHeight(heightBefore - 1);
      const uint64_t claimed = outputSum(block.baseTransaction);
      ASSERT_EQ(reward + delta, claimed);

      cn::block_verification_context bvc;
      const bool handled = submit(block, bvc);
      const bool tookBlock = accepted(handled, bvc);

      EXPECT_FALSE(tookBlock)
          << "coinbase paying " << delta
          << " atomic units above the calculated reward was added to the main chain";

      if (tookBlock)
      {
        cn::Block stored;
        ASSERT_TRUE(node->getBlockByHash(cn::get_block_hash(block), stored));
        EXPECT_EQ(reward + delta, outputSum(stored.baseTransaction));

        const uint64_t coinsAfter = node->coinsEmittedAtHeight(cn::get_block_height(stored));
        ASSERT_GE(emissionChange, 0);
        EXPECT_EQ(coinsBefore + static_cast<uint64_t>(emissionChange), coinsAfter);
        EXPECT_EQ(delta, outputSum(stored.baseTransaction) - (coinsAfter - coinsBefore));

        std::vector<uint32_t> indexes;
        EXPECT_TRUE(node->get_tx_outputs_gindexs(cn::getObjectHash(stored.baseTransaction), indexes));
        EXPECT_EQ(stored.baseTransaction.outputs.size(), indexes.size());
        return;
      }

      EXPECT_TRUE(bvc.m_verification_failed);
      EXPECT_EQ(heightBefore, node->get_current_blockchain_height());
      EXPECT_FALSE(node->have_block(cn::get_block_hash(block)));

      std::vector<uint32_t> indexes;
      EXPECT_FALSE(node->get_tx_outputs_gindexs(cn::getObjectHash(block.baseTransaction), indexes))
          << "coinbase outputs stayed indexed after the block was refused";
      EXPECT_TRUE(indexes.empty());
    }

    logging::ConsoleLogger logger;
    cn::Currency currency;
    boost::filesystem::path dataDir;
    cn::AccountBase miner;
    std::unique_ptr<cn::core> node;
  };
}

TEST_F(CoinbaseRewardTolerance, AcceptsCoinbaseThatMatchesCalculatedReward)
{
  cn::Block block;
  cn::difficulty_type difficulty = 0;
  ASSERT_TRUE(makeTemplate(block, difficulty));
  ASSERT_EQ(1u, difficulty);
  ASSERT_EQ(1u, cn::get_block_height(block));

  uint64_t reward = 0;
  int64_t emissionChange = 0;
  ASSERT_TRUE(rewardFor(block, reward, emissionChange));
  ASSERT_EQ(reward, outputSum(block.baseTransaction));
  ASSERT_GT(reward, 10u);

  const uint64_t coinsBefore = node->coinsEmittedAtHeight(0);
  cn::block_verification_context bvc;
  const bool handled = submit(block, bvc);

  EXPECT_TRUE(accepted(handled, bvc));
  EXPECT_EQ(2u, node->get_current_blockchain_height());

  cn::Block stored;
  ASSERT_TRUE(node->getBlockByHash(cn::get_block_hash(block), stored));
  EXPECT_EQ(reward, outputSum(stored.baseTransaction));
  ASSERT_GE(emissionChange, 0);
  EXPECT_EQ(coinsBefore + static_cast<uint64_t>(emissionChange), node->coinsEmittedAtHeight(1));
}

TEST_F(CoinbaseRewardTolerance, RejectsCoinbaseOneAtomicUnitAboveReward)
{
  cn::Block block;
  cn::difficulty_type difficulty = 0;
  ASSERT_TRUE(makeTemplate(block, difficulty));
  ASSERT_EQ(1u, difficulty);

  uint64_t reward = 0;
  int64_t emissionChange = 0;
  ASSERT_TRUE(rewardFor(block, reward, emissionChange));
  ASSERT_TRUE(setCoinbaseSum(block, reward + 1));

  uint64_t rewardAfter = 0;
  int64_t emissionAfter = 0;
  ASSERT_TRUE(rewardFor(block, rewardAfter, emissionAfter));
  ASSERT_EQ(reward, rewardAfter);

  expectExactCoinbaseOnly(block, reward, emissionChange, 1);
}

TEST_F(CoinbaseRewardTolerance, RejectsCoinbaseTenAtomicUnitsAboveReward)
{
  cn::Block block;
  cn::difficulty_type difficulty = 0;
  ASSERT_TRUE(makeTemplate(block, difficulty));
  ASSERT_EQ(1u, difficulty);

  uint64_t reward = 0;
  int64_t emissionChange = 0;
  ASSERT_TRUE(rewardFor(block, reward, emissionChange));
  ASSERT_TRUE(setCoinbaseSum(block, reward + 10));

  uint64_t rewardAfter = 0;
  int64_t emissionAfter = 0;
  ASSERT_TRUE(rewardFor(block, rewardAfter, emissionAfter));
  ASSERT_EQ(reward, rewardAfter);

  expectExactCoinbaseOnly(block, reward, emissionChange, 10);
}

TEST_F(CoinbaseRewardTolerance, RejectsSeparateOutputOfTenAtomicUnits)
{
  cn::Block block;
  cn::difficulty_type difficulty = 0;
  ASSERT_TRUE(makeTemplate(block, difficulty));
  ASSERT_EQ(1u, difficulty);
  ASSERT_FALSE(block.baseTransaction.outputs.empty());
  ASSERT_EQ(typeid(cn::KeyOutput), block.baseTransaction.outputs.front().target.type());

  uint64_t reward = 0;
  int64_t emissionChange = 0;
  ASSERT_TRUE(rewardFor(block, reward, emissionChange));

  cn::TransactionOutput extra = block.baseTransaction.outputs.front();
  extra.amount = 10;
  block.baseTransaction.outputs.push_back(extra);

  uint64_t rewardAfter = 0;
  int64_t emissionAfter = 0;
  ASSERT_TRUE(rewardFor(block, rewardAfter, emissionAfter));
  ASSERT_EQ(reward, rewardAfter);

  expectExactCoinbaseOnly(block, reward, emissionChange, 10);
}

TEST_F(CoinbaseRewardTolerance, RejectsCoinbaseElevenAtomicUnitsAboveReward)
{
  cn::Block block;
  cn::difficulty_type difficulty = 0;
  ASSERT_TRUE(makeTemplate(block, difficulty));
  ASSERT_EQ(1u, difficulty);

  uint64_t reward = 0;
  int64_t emissionChange = 0;
  ASSERT_TRUE(rewardFor(block, reward, emissionChange));
  ASSERT_TRUE(setCoinbaseSum(block, reward + 11));

  uint64_t rewardAfter = 0;
  int64_t emissionAfter = 0;
  ASSERT_TRUE(rewardFor(block, rewardAfter, emissionAfter));
  ASSERT_EQ(reward, rewardAfter);

  expectExactCoinbaseOnly(block, reward, emissionChange, 11);
}

TEST_F(CoinbaseRewardTolerance, RejectsCoinbaseBelowCalculatedReward)
{
  cn::Block block;
  cn::difficulty_type difficulty = 0;
  ASSERT_TRUE(makeTemplate(block, difficulty));
  ASSERT_EQ(1u, difficulty);

  uint64_t reward = 0;
  int64_t emissionChange = 0;
  ASSERT_TRUE(rewardFor(block, reward, emissionChange));
  ASSERT_GT(reward, 1u);
  ASSERT_TRUE(setCoinbaseSum(block, reward - 1));

  const uint32_t heightBefore = node->get_current_blockchain_height();
  cn::block_verification_context bvc;
  const bool handled = submit(block, bvc);

  EXPECT_FALSE(accepted(handled, bvc));
  EXPECT_TRUE(bvc.m_verification_failed);
  EXPECT_EQ(heightBefore, node->get_current_blockchain_height());
  EXPECT_FALSE(node->have_block(cn::get_block_hash(block)));
}

TEST_F(CoinbaseRewardTolerance, RejectsTenAtomicUnitExcessOnNormalEmissionBlock)
{
  cn::Block first;
  cn::difficulty_type firstDifficulty = 0;
  ASSERT_TRUE(makeTemplate(first, firstDifficulty));
  ASSERT_EQ(1u, firstDifficulty);
  cn::block_verification_context firstResult;
  ASSERT_TRUE(accepted(submit(first, firstResult), firstResult));

  cn::Block block;
  cn::difficulty_type difficulty = 0;
  ASSERT_TRUE(makeTemplate(block, difficulty));
  ASSERT_EQ(1u, difficulty);
  ASSERT_EQ(2u, cn::get_block_height(block));

  uint64_t reward = 0;
  int64_t emissionChange = 0;
  ASSERT_TRUE(rewardFor(block, reward, emissionChange));
  ASSERT_EQ(reward, outputSum(block.baseTransaction));
  ASSERT_LT(reward, currency.moneySupply());
  ASSERT_TRUE(setCoinbaseSum(block, reward + 10));

  uint64_t rewardAfter = 0;
  int64_t emissionAfter = 0;
  ASSERT_TRUE(rewardFor(block, rewardAfter, emissionAfter));
  ASSERT_EQ(reward, rewardAfter);

  expectExactCoinbaseOnly(block, reward, emissionChange, 10);
}
