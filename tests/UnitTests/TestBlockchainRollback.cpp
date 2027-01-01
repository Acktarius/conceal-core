// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <algorithm>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <boost/filesystem.hpp>

#include "gtest/gtest.h"

#include "Common/StringTools.h"
#include "CryptoNoteCore/Account.h"
#include "CryptoNoteCore/Blockchain.h"
#include "CryptoNoteCore/Checkpoints.h"
#include "CryptoNoteCore/CryptoNoteBasic.h"
#include "CryptoNoteCore/CryptoNoteFormatUtils.h"
#include "CryptoNoteCore/CryptoNoteTools.h"
#include "CryptoNoteCore/Currency.h"
#include "CryptoNoteCore/TransactionPool.h"
#include "Logging/ILogger.h"
#include "SecureTempDirectory.h"

using namespace cn;

namespace {
const uint64_t SPEND_FEE = 1000;
const uint64_t WITHDRAWAL_FEE = parameters::MINIMUM_FEE;
const uint32_t DEPOSIT_TERM = 4;

// Block 1 pays the funding outputs. They unlock for the block at FUNDED_SIZE.
const size_t FUNDING_COUNT = 5;
const uint32_t FUNDED_SIZE = 12;

// The chain of every test. A rollback to KEPT_HEIGHT removes the second deposit and the withdrawal
// of the first one, so both the deposit amount and the interest change above KEPT_HEIGHT.
const uint32_t KEPT_DEPOSIT_HEIGHT = FUNDED_SIZE;
const uint32_t KEPT_SPEND_HEIGHT = KEPT_DEPOSIT_HEIGHT + 1;
const uint32_t KEPT_HEIGHT = KEPT_SPEND_HEIGHT + 1;
const uint32_t REMOVED_DEPOSIT_HEIGHT = KEPT_HEIGHT + 1;
const uint32_t WITHDRAWAL_HEIGHT = KEPT_DEPOSIT_HEIGHT + DEPOSIT_TERM + 1;
const uint32_t TOP_HEIGHT = WITHDRAWAL_HEIGHT + 1;
static_assert(REMOVED_DEPOSIT_HEIGHT < WITHDRAWAL_HEIGHT, "The withdrawal needs its own block");

// Every block has difficulty 1, so one block more than the displaced segment makes a branch
// heavier.
const uint32_t BRANCH_TOP_HEIGHT = TOP_HEIGHT + 1;
// Queries go past every chain top, where a stale index would still answer.
const uint32_t QUERY_END = BRANCH_TOP_HEIGHT + 4;

const char REBUILD_MESSAGE[] = "rebuilding internal structures";

class RecordingLogger : public logging::ILogger {
public:
  void operator()(const std::string& category, logging::Level level, boost::posix_time::ptime time,
                  const std::string& body) override {
    m_text += body;
  }

  bool contains(const std::string& text) const { return m_text.find(text) != std::string::npos; }
  void clear() { m_text.clear(); }

private:
  std::string m_text;
};

class ChainValidator : public ITransactionValidator {
public:
  Blockchain* m_blockchain = nullptr;

  bool checkTransactionInputs(const Transaction& tx, BlockInfo& maxUsedBlock) override {
    return m_blockchain->checkTransactionInputs(tx, maxUsedBlock);
  }

  bool checkTransactionInputs(const Transaction& tx, BlockInfo& maxUsedBlock,
                              BlockInfo& lastFailed) override {
    return m_blockchain->checkTransactionInputs(tx, maxUsedBlock, lastFailed);
  }

  bool haveSpentKeyImages(const Transaction& tx) override {
    return m_blockchain->haveSpentKeyImages(tx);
  }

  bool checkTransactionSize(size_t blobSize) override {
    return m_blockchain->checkTransactionSize(blobSize);
  }

  bool getDepositCreationHeight(const MultisignatureInput& input, uint32_t& height) override {
    return m_blockchain->getDepositCreationHeight(input, height);
  }
};

class WallClock : public ITimeProvider {
public:
  time_t now() override { return time(nullptr); }
};

struct MinedBlock {
  Block block;
  std::vector<Transaction> transactions;
};

// A real blockchain and pool in a private data directory, which is removed at the end.
class TestChain {
public:
  TestChain(const Currency& currency, logging::ILogger& logger)
      : m_currency(currency), m_logger(logger),
        m_dataDir(unit_test::createSecureTempDirectory("ccx-rollback-")) {}

  TestChain(const TestChain&) = delete;
  TestChain& operator=(const TestChain&) = delete;

  ~TestChain() {
    close();
    boost::system::error_code ec;
    boost::filesystem::remove_all(m_dataDir, ec);
  }

  bool open(bool loadExisting) { return open(loadExisting, Checkpoints(m_logger)); }

  bool open(bool loadExisting, Checkpoints checkpoints) {
    m_pool.reset(new tx_memory_pool(m_currency, m_validator, m_clock, m_logger));
    // The indexes are enabled, so that a reopened chain answers the explorer queries too.
    m_blockchain.reset(new Blockchain(m_currency, *m_pool, m_logger, true, false));
    m_validator.m_blockchain = m_blockchain.get();
    m_blockchain->setCheckpoints(std::move(checkpoints));
    return m_pool->init(m_dataDir.string()) &&
           m_blockchain->init(m_dataDir.string(), loadExisting, m_currency.isTestnet());
  }

  // Saves the cache through deinit, as the daemon does at exit.
  bool close() {
    if (!m_blockchain) {
      return true;
    }
    const bool isChainSaved = m_blockchain->deinit();
    const bool isPoolSaved = m_pool->deinit();
    m_blockchain.reset();
    m_pool.reset();
    return isChainSaved && isPoolSaved;
  }

  // Hands over the transactions first, as a relayed block does.
  block_verification_context addBlock(const MinedBlock& mined) {
    block_verification_context bvc = boost::value_initialized<block_verification_context>();
    for (const Transaction& tx : mined.transactions) {
      tx_verification_context tvc = boost::value_initialized<tx_verification_context>();
      if (!m_pool->add_tx(tx, tvc, true, m_blockchain->getCurrentBlockchainHeight())) {
        bvc.m_verification_failed = true;
        return bvc;
      }
    }
    m_blockchain->addNewBlock(mined.block, bvc);
    return bvc;
  }

  bool extend(const MinedBlock& mined) {
    const block_verification_context bvc = addBlock(mined);
    return bvc.m_added_to_main_chain && !bvc.m_switched_to_alt_chain && !bvc.m_verification_failed;
  }

  // The key output index: for each amount, its outputs in global index order.
  std::vector<std::string> keyOutputs() {
    const std::string path = (m_dataDir / "outputs.txt").string();
    m_blockchain->print_blockchain_outs(path);
    std::ifstream file(path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());

    const std::string separator = "amount: ";
    std::vector<std::string> amounts;
    size_t start = text.find(separator);
    while (start != std::string::npos) {
      const size_t end = text.find(separator, start + separator.size());
      amounts.push_back(text.substr(start, end == std::string::npos ? end : end - start));
      start = end;
    }
    std::sort(amounts.begin(), amounts.end());
    return amounts;
  }

  // The multisignature outputs of an amount, in global index order.
  std::vector<std::pair<crypto::Hash, size_t>> multisignatureOutputs(uint64_t amount) {
    std::vector<std::pair<crypto::Hash, size_t>> outputs;
    std::pair<crypto::Hash, size_t> output;
    while (m_blockchain->getMultisigOutputReference(
        MultisignatureInput{amount, 1, static_cast<uint32_t>(outputs.size()), DEPOSIT_TERM},
        output)) {
      outputs.push_back(output);
    }
    return outputs;
  }

  std::vector<crypto::Hash> blocksByTimestamp(uint64_t begin, uint64_t end) {
    std::vector<crypto::Hash> hashes;
    uint32_t count = 0;
    m_blockchain->getBlockIdsByTimestamp(begin, end, std::numeric_limits<uint32_t>::max(), hashes,
                                         count);
    EXPECT_EQ(hashes.size(), count);
    return hashes;
  }

  bool isFoundByTimestamp(const Block& block) {
    const std::vector<crypto::Hash> hashes = blocksByTimestamp(block.timestamp, block.timestamp);
    return std::find(hashes.begin(), hashes.end(), get_block_hash(block)) != hashes.end();
  }

  Blockchain& blockchain() { return *m_blockchain; }
  tx_memory_pool& pool() { return *m_pool; }

private:
  const Currency& m_currency;
  logging::ILogger& m_logger;
  WallClock m_clock;
  ChainValidator m_validator;
  std::unique_ptr<tx_memory_pool> m_pool;
  std::unique_ptr<Blockchain> m_blockchain;
  boost::filesystem::path m_dataDir;
};

class BlockchainRollback : public ::testing::Test {
protected:
  void SetUp() override {
    useCurrency(parameters::UPGRADE_HEIGHT_V3);
    m_miner.generate();
    m_depositKeys = generateKeyPair();
    m_baseTimestamp = static_cast<uint64_t>(time(nullptr)) - 1000 * m_currency->difficultyTarget();
  }

  // Call before creating a chain.
  void useCurrency(uint64_t upgradeHeightV3) {
    m_currency.reset(new Currency(CurrencyBuilder(m_logger)
                                      .upgradeHeightV3(upgradeHeightV3)
                                      .depositMinTerm(1)
                                      .depositMinTermV3(DEPOSIT_TERM)
                                      .depositHeightV3(KEPT_DEPOSIT_HEIGHT)
                                      .currency()));
  }

  // Mines the chain up to TOP_HEIGHT and records it in m_blocks, indexed by height.
  void buildChain(TestChain& chain) {
    ASSERT_TRUE(chain.open(false));
    m_blocks.push_back(MinedBlock{m_currency->genesisBlock(), {}});
    m_transactionHashes.push_back(getObjectHash(m_currency->genesisBlock().baseTransaction));
    ASSERT_NO_FATAL_FAILURE(mineFundingBlock(chain));
    ASSERT_NO_FATAL_FAILURE(mineEmptyBlocks(chain, KEPT_DEPOSIT_HEIGHT));

    const Transaction keptDeposit = makeDeposit(0);
    ASSERT_NO_FATAL_FAILURE(mineBlock(chain, {keptDeposit}, m_blocks));
    ASSERT_NO_FATAL_FAILURE(mineBlock(chain, {makeSpend(1)}, m_blocks));
    ASSERT_NO_FATAL_FAILURE(mineEmptyBlocks(chain, REMOVED_DEPOSIT_HEIGHT));

    ASSERT_NO_FATAL_FAILURE(mineBlock(chain, {makeDeposit(2), makeSpend(3)}, m_blocks));
    ASSERT_NO_FATAL_FAILURE(mineEmptyBlocks(chain, WITHDRAWAL_HEIGHT));
    ASSERT_NO_FATAL_FAILURE(mineBlock(chain, {makeWithdrawal()}, m_blocks));
    ASSERT_NO_FATAL_FAILURE(mineEmptyBlocks(chain, TOP_HEIGHT + 1));

    // The tests depend on both totals being different above KEPT_HEIGHT.
    Blockchain& blockchain = chain.blockchain();
    ASSERT_EQ(TOP_HEIGHT + 1, blockchain.getCurrentBlockchainHeight());
    ASSERT_EQ(depositAmount(0), blockchain.depositAmountAtHeight(KEPT_HEIGHT));
    ASSERT_EQ(depositAmount(0) + depositAmount(2),
              blockchain.depositAmountAtHeight(REMOVED_DEPOSIT_HEIGHT));
    ASSERT_EQ(depositAmount(2), blockchain.fullDepositAmount());
    ASSERT_EQ(0u, blockchain.depositInterestAtHeight(KEPT_HEIGHT));
    ASSERT_EQ(withdrawalInterest(), blockchain.depositInterestAtHeight(TOP_HEIGHT));
    ASSERT_GT(withdrawalInterest(), 0u);
  }

  // Creates the reference chain: the same blocks, pushed straight to KEPT_HEIGHT.
  void buildKeptPrefix(TestChain& chain) {
    ASSERT_TRUE(chain.open(false));
    ASSERT_NO_FATAL_FAILURE(replayBlocks(chain, 1, KEPT_HEIGHT));
  }

  void replayBlocks(TestChain& chain, uint32_t firstHeight, uint32_t lastHeight) {
    for (uint32_t height = firstHeight; height <= lastHeight; ++height) {
      ASSERT_EQ(height, chain.blockchain().getCurrentBlockchainHeight());
      ASSERT_TRUE(chain.extend(m_blocks[height])) << height;
    }
  }

  void mineFundingBlock(TestChain& chain) {
    Block block = makeBlock(chain, {});
    uint64_t change = get_outs_money_amount(block.baseTransaction);
    block.baseTransaction.outputs.clear();
    for (size_t i = 0; i < FUNDING_COUNT; ++i) {
      m_funding.push_back(generateKeyPair());
      ASSERT_GT(change, fundingAmount(i));
      change -= fundingAmount(i);
      block.baseTransaction.outputs.push_back(
          TransactionOutput{fundingAmount(i), KeyOutput{m_funding[i].publicKey}});
    }
    block.baseTransaction.outputs.push_back(
        TransactionOutput{change, KeyOutput{generateKeyPair().publicKey}});
    ASSERT_NO_FATAL_FAILURE(connectBlock(chain, MinedBlock{block, {}}, m_blocks));
  }

  void mineEmptyBlocks(TestChain& chain, uint32_t chainSize) {
    while (chain.blockchain().getCurrentBlockchainHeight() < chainSize) {
      ASSERT_NO_FATAL_FAILURE(mineBlock(chain, {}, m_blocks));
    }
  }

  void mineBlock(TestChain& chain, const std::vector<Transaction>& transactions,
                 std::vector<MinedBlock>& blocks) {
    ASSERT_NO_FATAL_FAILURE(
        connectBlock(chain, MinedBlock{makeBlock(chain, transactions), transactions}, blocks));
  }

  void connectBlock(TestChain& chain, const MinedBlock& mined, std::vector<MinedBlock>& blocks) {
    ASSERT_TRUE(chain.extend(mined)) << chain.blockchain().getCurrentBlockchainHeight();
    blocks.push_back(mined);
    m_transactionHashes.push_back(getObjectHash(mined.block.baseTransaction));
    for (const Transaction& tx : mined.transactions) {
      m_transactionHashes.push_back(getObjectHash(tx));
      m_transactions.push_back(tx);
    }
  }

  // The next block of the chain. Each height has its own timestamp.
  Block makeBlock(TestChain& chain, const std::vector<Transaction>& transactions) {
    Blockchain& blockchain = chain.blockchain();
    const uint32_t height = blockchain.getCurrentBlockchainHeight();
    Block block = boost::value_initialized<Block>();
    block.majorVersion = blockchain.get_block_major_version_for_height(height);
    block.minorVersion = BLOCK_MINOR_VERSION_0;
    block.previousBlockHash = blockchain.getTailId();
    block.timestamp = m_baseTimestamp + height * m_currency->difficultyTarget();

    uint64_t fee = 0;
    size_t transactionsSize = 0;
    for (const Transaction& tx : transactions) {
      fee += m_currency->getTransactionFee(tx, height, Currency::DepositHeightLookup());
      transactionsSize += getObjectBinarySize(tx);
      block.transactionHashes.push_back(getObjectHash(tx));
    }
    EXPECT_TRUE(m_currency->constructMinerTx(
        height, 0, blockchain.getCoinsInCirculation(), transactionsSize, fee,
        m_miner.getAccountKeys().address, block.baseTransaction, BinaryArray(), 64));
    return block;
  }

  static uint64_t depositAmount(size_t fundingIndex) {
    return static_cast<uint64_t>(fundingIndex + 1) * parameters::DEPOSIT_MIN_AMOUNT;
  }

  static uint64_t fundingAmount(size_t fundingIndex) {
    return depositAmount(fundingIndex) + SPEND_FEE;
  }

  // The deposit starts to earn V3 interest above KEPT_DEPOSIT_HEIGHT.
  uint64_t withdrawalInterest() const {
    return m_currency->calculateInterest(depositAmount(0), DEPOSIT_TERM,
                                         WITHDRAWAL_HEIGHT - DEPOSIT_TERM);
  }

  Transaction makeDeposit(size_t fundingIndex) const {
    return spendFunding(fundingIndex, TRANSACTION_VERSION_2,
                        MultisignatureOutput{{m_depositKeys.publicKey}, 1, DEPOSIT_TERM});
  }

  Transaction makeSpend(size_t fundingIndex) const {
    return spendFunding(fundingIndex, TRANSACTION_VERSION_1,
                        KeyOutput{generateKeyPair().publicKey});
  }

  Transaction spendFunding(size_t fundingIndex, uint8_t version,
                           const TransactionOutputTarget& target) const {
    const KeyPair& keys = m_funding[fundingIndex];
    Transaction tx = boost::value_initialized<Transaction>();
    tx.version = version;

    KeyInput input = boost::value_initialized<KeyInput>();
    input.amount = fundingAmount(fundingIndex);
    input.outputIndexes = {0};
    crypto::generate_key_image(keys.publicKey, keys.secretKey, input.keyImage);
    tx.inputs.push_back(input);
    tx.outputs.push_back(TransactionOutput{depositAmount(fundingIndex), target});

    const crypto::Hash prefixHash = getObjectHash(static_cast<const TransactionPrefix&>(tx));
    const std::vector<const crypto::PublicKey*> ring = {&keys.publicKey};
    std::vector<crypto::Signature> signatures(1);
    crypto::generate_ring_signature(prefixHash, input.keyImage, ring, keys.secretKey, 0,
                                    signatures.data());
    tx.signatures.push_back(signatures);
    return tx;
  }

  // Withdraws the deposit at KEPT_DEPOSIT_HEIGHT with its interest.
  Transaction makeWithdrawal() const {
    Transaction tx = boost::value_initialized<Transaction>();
    tx.version = TRANSACTION_VERSION_2;
    tx.inputs.push_back(MultisignatureInput{depositAmount(0), 1, 0, DEPOSIT_TERM});
    tx.outputs.push_back(TransactionOutput{depositAmount(0) + withdrawalInterest() - WITHDRAWAL_FEE,
                                           KeyOutput{generateKeyPair().publicKey}});

    const crypto::Hash prefixHash = getObjectHash(static_cast<const TransactionPrefix&>(tx));
    std::vector<crypto::Signature> signatures(1);
    crypto::generate_signature(prefixHash, m_depositKeys.publicKey, m_depositKeys.secretKey,
                               signatures[0]);
    tx.signatures.push_back(signatures);
    return tx;
  }

  void expectTop(TestChain& chain, uint32_t height, const Block& block) const {
    EXPECT_EQ(height + 1, chain.blockchain().getCurrentBlockchainHeight());
    EXPECT_EQ(get_block_hash(block), chain.blockchain().getTailId());
  }

  static void expectSameDeposits(TestChain& actual, TestChain& expected) {
    EXPECT_EQ(expected.blockchain().fullDepositAmount(), actual.blockchain().fullDepositAmount());
    for (uint32_t height = 0; height < QUERY_END; ++height) {
      EXPECT_EQ(expected.blockchain().depositAmountAtHeight(height),
                actual.blockchain().depositAmountAtHeight(height))
          << "deposit amount at height " << height;
      EXPECT_EQ(expected.blockchain().depositInterestAtHeight(height),
                actual.blockchain().depositInterestAtHeight(height))
          << "deposit interest at height " << height;
    }
  }

  static void expectSameVersions(TestChain& actual, TestChain& expected) {
    for (uint32_t height = 0; height < QUERY_END; ++height) {
      EXPECT_EQ(static_cast<int>(expected.blockchain().get_block_major_version_for_height(height)),
                static_cast<int>(actual.blockchain().get_block_major_version_for_height(height)))
          << "block version at height " << height;
    }
  }

  // Compares the transaction map, spent keys and used multisignature outputs for every transaction
  // that the test created, whether it is on the chain or not.
  void expectSameTransactions(TestChain& actual, TestChain& expected) const {
    EXPECT_EQ(expected.blockchain().getTotalTransactions(),
              actual.blockchain().getTotalTransactions());
    for (const crypto::Hash& hash : m_transactionHashes) {
      crypto::Hash expectedBlock = NULL_HASH;
      crypto::Hash actualBlock = NULL_HASH;
      uint32_t expectedHeight = 0;
      uint32_t actualHeight = 0;
      EXPECT_EQ(expected.blockchain().haveTransaction(hash),
                actual.blockchain().haveTransaction(hash));
      EXPECT_EQ(
          expected.blockchain().getBlockContainingTransaction(hash, expectedBlock, expectedHeight),
          actual.blockchain().getBlockContainingTransaction(hash, actualBlock, actualHeight));
      EXPECT_EQ(expectedBlock, actualBlock);
      EXPECT_EQ(expectedHeight, actualHeight);
    }

    for (const Transaction& tx : m_transactions) {
      if (tx.inputs[0].type() == typeid(KeyInput)) {
        const crypto::KeyImage& keyImage = boost::get<KeyInput>(tx.inputs[0]).keyImage;
        EXPECT_EQ(expected.blockchain().have_tx_keyimg_as_spent(keyImage),
                  actual.blockchain().have_tx_keyimg_as_spent(keyImage))
            << "spent key of " << getObjectHash(tx);
      }
      BlockInfo expectedInfo;
      BlockInfo actualInfo;
      EXPECT_EQ(expected.blockchain().checkTransactionInputs(tx, expectedInfo),
                actual.blockchain().checkTransactionInputs(tx, actualInfo))
          << "inputs of " << getObjectHash(tx);
    }
  }

  void expectSameOutputs(TestChain& actual, TestChain& expected) const {
    const std::vector<std::string> expectedOutputs = expected.keyOutputs();
    EXPECT_FALSE(expectedOutputs.empty());
    EXPECT_EQ(expectedOutputs, actual.keyOutputs());

    std::set<uint64_t> amounts;
    for (const Transaction& tx : m_transactions) {
      amounts.insert(tx.outputs[0].amount);
    }
    for (const uint64_t amount : amounts) {
      EXPECT_TRUE(expected.multisignatureOutputs(amount) == actual.multisignatureOutputs(amount))
          << "multisignature outputs of amount " << amount;
    }
  }

  static void expectSameExplorerIndexes(TestChain& actual, TestChain& expected) {
    const uint64_t lastTimestamp = std::numeric_limits<uint64_t>::max();
    EXPECT_EQ(expected.blocksByTimestamp(0, lastTimestamp),
              actual.blocksByTimestamp(0, lastTimestamp));
    for (uint32_t height = 0; height < QUERY_END; ++height) {
      uint64_t expectedCount = 0;
      uint64_t actualCount = 0;
      EXPECT_EQ(expected.blockchain().getGeneratedTransactionsNumber(height, expectedCount),
                actual.blockchain().getGeneratedTransactionsNumber(height, actualCount))
          << "generated transactions at height " << height;
      EXPECT_EQ(expectedCount, actualCount) << "generated transactions at height " << height;
    }
  }

  void expectSameState(TestChain& actual, TestChain& expected) const {
    EXPECT_EQ(expected.blockchain().getCurrentBlockchainHeight(),
              actual.blockchain().getCurrentBlockchainHeight());
    EXPECT_EQ(expected.blockchain().getTailId(), actual.blockchain().getTailId());
    expectSameTransactions(actual, expected);
    expectSameOutputs(actual, expected);
    expectSameExplorerIndexes(actual, expected);
    expectSameDeposits(actual, expected);
    expectSameVersions(actual, expected);
  }

  // No block above KEPT_HEIGHT may be found by its timestamp. A pop that removes the entry under
  // another hash than get_block_hash leaves it behind.
  void expectRemovedBlocksNotFoundByTimestamp(TestChain& chain) const {
    for (uint32_t height = KEPT_HEIGHT + 1; height <= TOP_HEIGHT; ++height) {
      EXPECT_FALSE(chain.isFoundByTimestamp(m_blocks[height].block)) << height;
    }
  }

  RecordingLogger m_logger;
  std::unique_ptr<Currency> m_currency;
  AccountBase m_miner;
  KeyPair m_depositKeys;
  uint64_t m_baseTimestamp = 0;
  std::vector<KeyPair> m_funding;
  std::vector<MinedBlock> m_blocks;
  // Everything mined in the test, on any branch. m_transactions has no coinbase.
  std::vector<crypto::Hash> m_transactionHashes;
  std::vector<Transaction> m_transactions;
};
} // namespace

// Test 1.
TEST_F(BlockchainRollback, RollbackRemovesDepositsAboveTheKeptHeight) {
  TestChain rolledBack(*m_currency, m_logger);
  TestChain straight(*m_currency, m_logger);
  ASSERT_NO_FATAL_FAILURE(buildChain(rolledBack));
  ASSERT_NO_FATAL_FAILURE(buildKeptPrefix(straight));

  ASSERT_TRUE(rolledBack.blockchain().rollbackBlockchainTo(KEPT_HEIGHT));

  expectTop(rolledBack, KEPT_HEIGHT, m_blocks[KEPT_HEIGHT].block);
  EXPECT_EQ(depositAmount(0), rolledBack.blockchain().fullDepositAmount());
  EXPECT_EQ(0u, rolledBack.blockchain().depositInterestAtHeight(TOP_HEIGHT));
  expectSameDeposits(rolledBack, straight);
}

// Test 2. The reorganized chain displaces the same blocks that the other chain rolls back, and all
// three chains end on the same branch.
TEST_F(BlockchainRollback, RollbackAndReorgLeaveTheSameIndexesAsAStraightChain) {
  TestChain rolledBack(*m_currency, m_logger);
  TestChain reorganized(*m_currency, m_logger);
  TestChain straight(*m_currency, m_logger);
  ASSERT_NO_FATAL_FAILURE(buildChain(rolledBack));
  ASSERT_TRUE(reorganized.open(false));
  ASSERT_NO_FATAL_FAILURE(replayBlocks(reorganized, 1, TOP_HEIGHT));
  ASSERT_NO_FATAL_FAILURE(buildKeptPrefix(straight));
  for (uint32_t height = KEPT_HEIGHT + 1; height <= TOP_HEIGHT; ++height) {
    ASSERT_TRUE(rolledBack.isFoundByTimestamp(m_blocks[height].block)) << height;
  }

  ASSERT_TRUE(rolledBack.blockchain().rollbackBlockchainTo(KEPT_HEIGHT));
  {
    SCOPED_TRACE("rolled back to the kept height");
    expectRemovedBlocksNotFoundByTimestamp(rolledBack);
    expectSameState(rolledBack, straight);
  }

  // The branch has a deposit of its own, one height above the removed one.
  std::vector<MinedBlock> branch;
  ASSERT_NO_FATAL_FAILURE(mineBlock(straight, {}, branch));
  ASSERT_NO_FATAL_FAILURE(mineBlock(straight, {makeDeposit(4)}, branch));
  while (straight.blockchain().getCurrentBlockchainHeight() <= BRANCH_TOP_HEIGHT) {
    ASSERT_NO_FATAL_FAILURE(mineBlock(straight, {}, branch));
  }

  for (size_t i = 0; i < branch.size(); ++i) {
    ASSERT_TRUE(rolledBack.extend(branch[i])) << i;

    const block_verification_context bvc = reorganized.addBlock(branch[i]);
    ASSERT_FALSE(bvc.m_verification_failed) << i;
    ASSERT_EQ(i + 1 == branch.size(), bvc.m_switched_to_alt_chain) << i;
  }

  {
    SCOPED_TRACE("rolled back, then extended with the branch");
    expectTop(rolledBack, BRANCH_TOP_HEIGHT, branch.back().block);
    expectRemovedBlocksNotFoundByTimestamp(rolledBack);
    expectSameState(rolledBack, straight);
  }
  {
    SCOPED_TRACE("reorganized to the branch");
    expectTop(reorganized, BRANCH_TOP_HEIGHT, branch.back().block);
    expectRemovedBlocksNotFoundByTimestamp(reorganized);
    expectSameState(reorganized, straight);
  }

  // Only a reorg returns the removed transactions to the pool.
  for (uint32_t height = KEPT_HEIGHT + 1; height <= TOP_HEIGHT; ++height) {
    for (const crypto::Hash& hash : m_blocks[height].block.transactionHashes) {
      EXPECT_FALSE(rolledBack.pool().have_tx(hash));
      EXPECT_TRUE(reorganized.pool().have_tx(hash));
    }
  }
}

// Test 3.
TEST_F(BlockchainRollback, RollbackAcrossAnUpgradeHeightKeepsBlockVersions) {
  const uint32_t upgradeHeight = KEPT_HEIGHT + 2;
  useCurrency(upgradeHeight);
  TestChain rolledBack(*m_currency, m_logger);
  TestChain straight(*m_currency, m_logger);
  ASSERT_NO_FATAL_FAILURE(buildChain(rolledBack));
  ASSERT_NO_FATAL_FAILURE(buildKeptPrefix(straight));
  ASSERT_EQ(BLOCK_MAJOR_VERSION_2, m_blocks[upgradeHeight].block.majorVersion);
  ASSERT_EQ(BLOCK_MAJOR_VERSION_3, m_blocks[upgradeHeight + 1].block.majorVersion);

  ASSERT_TRUE(rolledBack.blockchain().rollbackBlockchainTo(KEPT_HEIGHT));
  expectTop(rolledBack, KEPT_HEIGHT, m_blocks[KEPT_HEIGHT].block);
  expectSameVersions(rolledBack, straight);

  // Both chains accept the blocks on each side of the upgrade height.
  ASSERT_NO_FATAL_FAILURE(replayBlocks(rolledBack, KEPT_HEIGHT + 1, TOP_HEIGHT));
  ASSERT_NO_FATAL_FAILURE(replayBlocks(straight, KEPT_HEIGHT + 1, TOP_HEIGHT));
  expectTop(rolledBack, TOP_HEIGHT, m_blocks[TOP_HEIGHT].block);
  expectSameVersions(rolledBack, straight);
}

// Test 4.
TEST_F(BlockchainRollback, RolledBackDepositsStayRemovedAfterReload) {
  TestChain rolledBack(*m_currency, m_logger);
  TestChain straight(*m_currency, m_logger);
  ASSERT_NO_FATAL_FAILURE(buildChain(rolledBack));
  ASSERT_NO_FATAL_FAILURE(buildKeptPrefix(straight));

  ASSERT_TRUE(rolledBack.blockchain().rollbackBlockchainTo(KEPT_HEIGHT));
  ASSERT_TRUE(rolledBack.close());
  m_logger.clear();
  ASSERT_TRUE(rolledBack.open(true));
  // A rebuilt cache would hide what the rollback saved.
  ASSERT_FALSE(m_logger.contains(REBUILD_MESSAGE));

  expectTop(rolledBack, KEPT_HEIGHT, m_blocks[KEPT_HEIGHT].block);
  {
    SCOPED_TRACE("reloaded at the kept height");
    expectSameState(rolledBack, straight);
  }

  // A deposit index with a wrong block count would record these deposits at wrong heights.
  ASSERT_NO_FATAL_FAILURE(replayBlocks(rolledBack, KEPT_HEIGHT + 1, TOP_HEIGHT));
  ASSERT_NO_FATAL_FAILURE(replayBlocks(straight, KEPT_HEIGHT + 1, TOP_HEIGHT));
  {
    SCOPED_TRACE("synced again after the reload");
    expectSameState(rolledBack, straight);
  }
}

// Test 5. Init loads the cache of the full chain, then rolls back before it starts the upgrade
// detectors.
TEST_F(BlockchainRollback, InitRollsBackToTheLastValidCheckpoint) {
  TestChain chain(*m_currency, m_logger);
  TestChain straight(*m_currency, m_logger);
  ASSERT_NO_FATAL_FAILURE(buildChain(chain));
  ASSERT_NO_FATAL_FAILURE(buildKeptPrefix(straight));
  ASSERT_TRUE(chain.close());

  Checkpoints checkpoints(m_logger);
  ASSERT_TRUE(checkpoints.add_checkpoint(
      KEPT_HEIGHT, common::podToHex(get_block_hash(m_blocks[KEPT_HEIGHT].block))));
  ASSERT_TRUE(
      checkpoints.add_checkpoint(TOP_HEIGHT, common::podToHex(m_currency->genesisBlockHash())));
  m_logger.clear();
  ASSERT_TRUE(chain.open(true, checkpoints));
  ASSERT_FALSE(m_logger.contains(REBUILD_MESSAGE));

  // Signatures are not checked below the last checkpoint, so compare without checkpoints.
  chain.blockchain().setCheckpoints(Checkpoints(m_logger));
  expectTop(chain, KEPT_HEIGHT, m_blocks[KEPT_HEIGHT].block);
  expectSameState(chain, straight);
}
