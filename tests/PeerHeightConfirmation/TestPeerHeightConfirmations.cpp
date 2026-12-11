// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT license.

// Spec for confirmation counts after an unauthenticated peer claims a chain
// height that does not belong to the block it names. These tests fail while
// that claim is stored as the node's observed height and payment checks read
// it. They pass once confirmation counts come from the local chain.

#include "gtest/gtest.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <future>
#include <limits>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <boost/utility/value_init.hpp>
#include <boost/variant/get.hpp>

#include "SecureTempDirectory.h"

#include "Common/Base58.h"
#include "Common/StringTools.h"
#include "CryptoNoteCore/Account.h"
#include "CryptoNoteCore/Checkpoints.h"
#include "CryptoNoteCore/Core.h"
#include "CryptoNoteCore/CoreConfig.h"
#include "CryptoNoteCore/CryptoNoteBasic.h"
#include "CryptoNoteCore/CryptoNoteBasicImpl.h"
#include "CryptoNoteCore/CryptoNoteFormatUtils.h"
#include "CryptoNoteCore/CryptoNoteTools.h"
#include "CryptoNoteCore/MinerConfig.h"
#include "CryptoNoteCore/TransactionExtra.h"
#include "CryptoNoteProtocol/CryptoNoteProtocolDefinitions.h"
#include "CryptoNoteProtocol/CryptoNoteProtocolHandler.h"
#include "ITransfersContainer.h"
#include "InProcessNode/InProcessNode.h"
#include "Logging/ConsoleLogger.h"
#include "NodeRpcProxy/NodeRpcProxy.h"
#include "P2p/LevinProtocol.h"
#include "P2p/NetNode.h"
#include "P2p/NetNodeCommon.h"
#include "P2p/P2pProtocolDefinitions.h"
#include "PaymentGate/WalletService.h"
#include "Rpc/HttpClient.h"
#include "Rpc/JsonRpc.h"
#include "Rpc/RpcServer.h"
#include "System/Context.h"
#include "System/Timer.h"
#include "Wallet/IFusionManager.h"
#include "crypto/crypto.h"

namespace
{

const uint32_t kClaimedHeight = 4294967294u;
const uint16_t kRpcPort = 28111;

// Reports the same connection object the protocol just updated, including a
// remote height that failed validation. A later read that walks peers again
// still sees that claim.
class VisiblePeerEndpoint : public cn::IP2pEndpoint
{
public:
  std::vector<cn::CryptoNoteConnectionContext *> peers;

  void relay_notify_to_all(int, const cn::BinaryArray &, const cn::net_connection_id *) override {}
  bool invoke_notify_to_peer(int, const cn::BinaryArray &, const cn::CryptoNoteConnectionContext &) override { return true; }
  void drop_connection(cn::CryptoNoteConnectionContext &, bool) override {}
  uint64_t get_connections_count() override { return peers.size(); }
  void externalRelayNotifyToAll(int, const cn::BinaryArray &, const cn::net_connection_id *) override {}
  void externalRelayNotifyToList(int, const cn::BinaryArray &, const std::list<boost::uuids::uuid> &) override {}

  void for_each_connection(const std::function<void(cn::CryptoNoteConnectionContext &, cn::PeerIdType)> &f) override
  {
    for (cn::CryptoNoteConnectionContext *peer : peers)
    {
      f(*peer, 1);
    }
  }
};

class RecordingWallet : public cn::IWallet, public cn::IFusionManager
{
public:
  cn::WalletTransactionWithTransfers stored;

  void addObserver(cn::IWalletObserver *) override {}
  void removeObserver(cn::IWalletObserver *) override {}
  void initialize(const std::string &, const std::string &) override {}
  void initializeWithViewKey(const std::string &, const std::string &, const crypto::SecretKey &) override {}
  void generateNewWallet(const std::string &, const std::string &) override {}
  void load(const std::string &, const std::string &) override {}
  void load(const std::string &, const std::string &, std::string &) override {}
  void shutdown() override {}
  void reset(const uint64_t) override {}
  void exportWallet(const std::string &, cn::WalletSaveLevel, bool, const std::string &) override {}
  void changePassword(const std::string &, const std::string &) override {}
  void save(cn::WalletSaveLevel, const std::string &) override {}
  size_t getAddressCount() const override { return 0; }
  std::string getAddress(size_t) const override { return std::string(); }
  cn::KeyPair getAddressSpendKey(size_t) const override { return cn::KeyPair(); }
  cn::KeyPair getAddressSpendKey(const std::string &) const override { return cn::KeyPair(); }
  cn::KeyPair getViewKey() const override { return cn::KeyPair(); }
  std::string createAddress() override { return std::string(); }
  std::string createAddress(const crypto::SecretKey &) override { return std::string(); }
  std::string createAddress(const crypto::PublicKey &) override { return std::string(); }
  std::vector<std::string> createAddressList(const std::vector<crypto::SecretKey> &, bool) override { return {}; }
  void deleteAddress(const std::string &) override {}
  uint64_t getActualBalance() const override { return 0; }
  uint64_t getActualBalance(const std::string &) const override { return 0; }
  uint64_t getPendingBalance() const override { return 0; }
  uint64_t getPendingBalance(const std::string &) const override { return 0; }
  uint64_t getDustBalance() const override { return 0; }
  uint64_t getDustBalance(const std::string &) const override { return 0; }
  uint64_t getLockedDepositBalance() const override { return 0; }
  uint64_t getLockedDepositBalance(const std::string &) const override { return 0; }
  uint64_t getUnlockedDepositBalance() const override { return 0; }
  uint64_t getUnlockedDepositBalance(const std::string &) const override { return 0; }
  size_t getTransactionCount() const override { return 1; }
  cn::WalletTransaction getTransaction(size_t) const override { return stored.transaction; }
  size_t getTransactionTransferCount(size_t) const override { return 0; }
  cn::WalletTransfer getTransactionTransfer(size_t, size_t) const override { return cn::WalletTransfer(); }
  cn::WalletTransactionWithTransfers getTransaction(const crypto::Hash &) const override { return stored; }
  std::vector<cn::TransactionsInBlockInfo> getTransactions(const crypto::Hash &, size_t) const override { return {}; }
  std::vector<cn::TransactionsInBlockInfo> getTransactions(uint32_t, size_t) const override { return {}; }
  std::vector<crypto::Hash> getBlockHashes(uint32_t, size_t) const override { return {}; }
  uint32_t getBlockCount() const override { return 0; }
  std::vector<cn::WalletTransactionWithTransfers> getUnconfirmedTransactions() const override { return {}; }
  std::vector<size_t> getDelayedTransactionIds() const override { return {}; }
  size_t transfer(const cn::TransactionParameters &, crypto::SecretKey &) override { return 0; }
  size_t makeTransaction(const cn::TransactionParameters &) override { return 0; }
  void commitTransaction(size_t) override {}
  void rollbackUncommitedTransaction(size_t) override {}
  std::vector<cn::TransactionOutputInformation> getUnspentOutputs() override { return {}; }
  size_t getUnspentOutputsCount() override { return 0; }
  std::string getReserveProof(const std::string &, const uint64_t &, const std::string &) override { return std::string(); }
  bool getTxProof(const crypto::Hash &, const cn::AccountPublicAddress &, const crypto::SecretKey &, std::string &) override { return false; }
  crypto::SecretKey getTransactionDeterministicSecretKey(crypto::Hash &) const override { return cn::NULL_SECRET_KEY; }
  size_t createOptimizationTransaction(const std::string &) override { return 0; }
  std::vector<cn::PaymentIdTransactions> getTransactionsByPaymentIds(const std::vector<crypto::Hash> &) override { return {}; }
  void start() override {}
  void stop() override {}
  cn::WalletEvent getEvent() override { return cn::WalletEvent(); }
  void createDeposit(uint64_t, uint32_t, std::string, std::string, std::string &) override {}
  void withdrawDeposit(cn::DepositId, std::string &) override {}
  cn::Deposit getDeposit(size_t) const override { return cn::Deposit(); }
  size_t getWalletDepositCount() const override { return 0; }
  std::vector<cn::DepositsInBlockInfo> getDeposits(const crypto::Hash &, size_t) const override { return {}; }
  std::vector<cn::DepositsInBlockInfo> getDeposits(uint32_t, size_t) const override { return {}; }
  size_t createFusionTransaction(uint64_t, uint64_t, const std::vector<std::string> &, const std::string &) override { return 0; }
  bool isFusionTransaction(size_t) const override { return false; }
  EstimateResult estimate(uint64_t, const std::vector<std::string> &) const override { return EstimateResult(); }
};

class PeerHeightConfirmationTest : public ::testing::Test
{
protected:
  PeerHeightConfirmationTest()
      : currency(cn::CurrencyBuilder(logger).currency())
  {
  }

  void SetUp() override
  {
    logger.setMaxLevel(logging::ERROR);
    dataDir = unit_test::createSecureTempDirectory("ccx-peer-height-");
    miner.generate();

    cn::CoreConfig config;
    config.configFolder = dataDir.string();
    config.configFolderDefaulted = false;
    config.testnet = false;
    cn::MinerConfig minerConfig;

    core.reset(new cn::core(currency, nullptr, logger, false, false));
    ASSERT_TRUE(core->init(config, minerConfig, false));

    protocolHolder.reset(new cn::CryptoNoteProtocolHandler(currency, dispatcher, *core, &endpoint, logger));
    core->set_cryptonote_protocol(protocolHolder.get());

    ASSERT_TRUE(addPaymentBlock());

    uint32_t topIndex = 0;
    core->get_blockchain_top(topIndex, tipId);
    localCount = core->get_current_blockchain_height();
    ASSERT_EQ(localCount, topIndex + 1);
    ASSERT_GT(blockHeight, 0u);
    ASSERT_LT(blockHeight, localCount);
    expectedConfirmations = localCount - blockHeight;
    ASSERT_GT(expectedConfirmations, 0u);
    ASSERT_LT(expectedConfirmations, localCount);

    wallet.stored.transaction.state = cn::WalletTransactionState::SUCCEEDED;
    wallet.stored.transaction.blockHeight = blockHeight;
    wallet.stored.transaction.hash = txId;
    wallet.stored.transaction.isBase = true;

    std::promise<std::error_code> initPromise;
    inProcessHolder.reset(new cn::InProcessNode(*core, *protocolHolder));
    inProcessHolder->init([&initPromise](std::error_code ec) { initPromise.set_value(ec); });
    ASSERT_FALSE(initPromise.get_future().get());

    serviceHolder.reset(new payment_service::WalletService(
        currency, dispatcher, *inProcessHolder, wallet, wallet, walletConfig, logger, false));

    p2pHolder.reset(new cn::NodeServer(dispatcher, *protocolHolder, logger));
    rpcHolder.reset(new cn::RpcServer(dispatcher, logger, *core, *p2pHolder, *protocolHolder));
  }

  void TearDown() override
  {
    if (inProcessHolder)
    {
      inProcessHolder->shutdown();
      inProcessHolder.reset();
    }
    serviceHolder.reset();
    rpcHolder.reset();
    p2pHolder.reset();
    if (core)
    {
      core->set_cryptonote_protocol(nullptr);
      EXPECT_TRUE(core->deinit());
      core.reset();
    }
    protocolHolder.reset();
    boost::system::error_code ec;
    boost::filesystem::remove_all(dataDir, ec);
  }

  bool addPaymentBlock()
  {
    cn::Block block;
    cn::difficulty_type difficulty = 0;
    uint32_t height = 0;
    if (!core->get_block_template(block, miner.getAccountKeys().address, difficulty, height, cn::BinaryArray()))
    {
      return false;
    }

    txKey = cn::generateKeyPair();
    if (!replaceCoinbaseKeys(block))
    {
      return false;
    }

    const crypto::Hash blockId = cn::get_block_hash(block);
    cn::Checkpoints checkpoints(logger);
    if (!checkpoints.add_checkpoint(cn::get_block_height(block), common::podToHex(blockId)))
    {
      return false;
    }
    core->set_checkpoints(std::move(checkpoints));

    cn::block_verification_context bvc = boost::value_initialized<cn::block_verification_context>();
    const bool handled = core->handle_incoming_block_blob(cn::toBinaryArray(block), bvc, false, false);
    if (!handled || !bvc.m_added_to_main_chain || bvc.m_verification_failed)
    {
      return false;
    }

    txId = cn::getObjectHash(block.baseTransaction);
    return core->getBlockContainingTx(txId, blockIdOfTx, blockHeight);
  }

  bool replaceCoinbaseKeys(cn::Block &block)
  {
    std::vector<uint8_t> &extra = block.baseTransaction.extra;
    bool replaced = false;
    for (size_t i = 0; i + 1 + sizeof(crypto::PublicKey) <= extra.size(); ++i)
    {
      if (extra[i] == TX_EXTRA_TAG_PUBKEY)
      {
        std::memcpy(&extra[i + 1], &txKey.publicKey, sizeof(crypto::PublicKey));
        replaced = true;
        break;
      }
    }
    if (!replaced)
    {
      return false;
    }
    if (cn::getTransactionPublicKeyFromExtra(extra) != txKey.publicKey)
    {
      return false;
    }

    crypto::KeyDerivation derivation;
    if (!crypto::generate_key_derivation(miner.getAccountKeys().address.viewPublicKey, txKey.secretKey, derivation))
    {
      return false;
    }

    const cn::AccountPublicAddress &address = miner.getAccountKeys().address;
    for (size_t index = 0; index < block.baseTransaction.outputs.size(); ++index)
    {
      cn::TransactionOutput &output = block.baseTransaction.outputs[index];
      if (output.target.type() != typeid(cn::KeyOutput))
      {
        return false;
      }
      crypto::PublicKey ephemeral;
      if (!crypto::derive_public_key(derivation, index, address.spendPublicKey, ephemeral))
      {
        return false;
      }
      boost::get<cn::KeyOutput>(output.target).key = ephemeral;
    }
    return true;
  }

  std::string paymentProof() const
  {
    const crypto::KeyImage point = *reinterpret_cast<const crypto::KeyImage *>(&miner.getAccountKeys().address.viewPublicKey);
    const crypto::KeyImage scalar = *reinterpret_cast<const crypto::KeyImage *>(&txKey.secretKey);
    const crypto::KeyImage product = crypto::scalarmultKey(point, scalar);
    const crypto::PublicKey secret = reinterpret_cast<const crypto::PublicKey &>(product);
    crypto::Signature signature;
    crypto::generate_tx_proof(txId, txKey.publicKey, miner.getAccountKeys().address.viewPublicKey, secret, txKey.secretKey, signature);
    return std::string("ProofV1") +
           tools::base_58::encode(std::string(reinterpret_cast<const char *>(&secret), sizeof(secret))) +
           tools::base_58::encode(std::string(reinterpret_cast<const char *>(&signature), sizeof(signature)));
  }

  cn::CryptoNoteConnectionContext &makePeer()
  {
    peers.emplace_back();
    cn::CryptoNoteConnectionContext &context = peers.back();
    context.m_is_income = true;
    context.m_remote_port = 0;
    endpoint.peers.push_back(&context);
    return context;
  }

  // Same bytes NodeServer::handle_handshake decodes, then the call it makes
  // into the payload handler. The handshake checks network id, version, and
  // that the socket is incoming; none of them look at current_height.
  bool deliverHandshake(cn::CryptoNoteConnectionContext &context, const crypto::Hash &topId, uint32_t claimedHeight)
  {
    cn::COMMAND_HANDSHAKE::request request;
    request.node_data.network_id = cn::CRYPTONOTE_NETWORK;
    request.node_data.version = cn::P2P_CURRENT_VERSION;
    request.node_data.my_port = 0;
    request.node_data.peer_id = 0x5151;
    request.payload_data.current_height = claimedHeight;
    request.payload_data.top_id = topId;

    const cn::BinaryArray encoded = cn::LevinProtocol::encode(request);
    cn::COMMAND_HANDSHAKE::request decoded;
    if (!cn::LevinProtocol::decode(encoded, decoded))
    {
      return false;
    }
    if (decoded.payload_data.current_height != claimedHeight || decoded.payload_data.top_id != topId)
    {
      return false;
    }
    return protocolHolder->process_payload_sync_data(decoded.payload_data, context, true);
  }

  bool deliverTimedSync(cn::CryptoNoteConnectionContext &context, const crypto::Hash &topId, uint32_t claimedHeight)
  {
    cn::COMMAND_TIMED_SYNC::request request;
    request.payload_data.current_height = claimedHeight;
    request.payload_data.top_id = topId;
    const cn::BinaryArray encoded = cn::LevinProtocol::encode(request);
    cn::COMMAND_TIMED_SYNC::request decoded;
    if (!cn::LevinProtocol::decode(encoded, decoded))
    {
      return false;
    }
    return protocolHolder->process_payload_sync_data(decoded.payload_data, context, false);
  }

  template <typename Request>
  int deliverNotify(cn::CryptoNoteConnectionContext &context, int command, Request &request)
  {
    const cn::BinaryArray encoded = cn::LevinProtocol::encode(request);
    cn::BinaryArray out;
    bool handled = false;
    return protocolHolder->handleCommand(true, command, encoded, out, context, handled);
  }

  uint32_t proofConfirmations()
  {
    cn::K_COMMAND_RPC_CHECK_TX_PROOF::request request;
    request.tx_id = common::podToHex(txId);
    request.dest_address = currency.accountAddressAsString(miner.getAccountKeys().address);
    request.signature = paymentProof();
    cn::K_COMMAND_RPC_CHECK_TX_PROOF::response response;
    if (!rpcHolder->k_on_check_tx_proof(request, response))
    {
      return std::numeric_limits<uint32_t>::max();
    }
    if (!response.signature_valid || response.status != cn::CORE_RPC_STATUS_OK)
    {
      return std::numeric_limits<uint32_t>::max();
    }
    return response.confirmations;
  }

  uint32_t walletConfirmations()
  {
    payment_service::TransactionRpcInfo info;
    const std::error_code ec = serviceHolder->getTransaction(common::podToHex(txId), info);
    if (ec)
    {
      return std::numeric_limits<uint32_t>::max();
    }
    return info.confirmations;
  }

  void expectLocalDepth(const char *step)
  {
    SCOPED_TRACE(step);
    // The peer is still connected and still advertises kClaimedHeight.
    EXPECT_EQ(expectedConfirmations, proofConfirmations());
    EXPECT_EQ(expectedConfirmations, walletConfirmations());
    EXPECT_EQ(localCount, inProcessHolder->getKnownBlockCount());
    EXPECT_EQ(localCount - 1, inProcessHolder->getLastKnownBlockHeight());
    EXPECT_NE(kClaimedHeight, protocolHolder->getObservedHeight());
    EXPECT_LT(protocolHolder->getObservedHeight(), localCount + cn::parameters::EXPECTED_NUMBER_OF_BLOCKS_PER_DAY);
  }

  logging::ConsoleLogger logger;
  cn::Currency currency;
  boost::filesystem::path dataDir;
  cn::AccountBase miner;
  platform_system::Dispatcher dispatcher;
  std::unique_ptr<cn::core> core;
  std::unique_ptr<cn::CryptoNoteProtocolHandler> protocolHolder;
  VisiblePeerEndpoint endpoint;
  std::list<cn::CryptoNoteConnectionContext> peers;
  payment_service::WalletConfiguration walletConfig;
  RecordingWallet wallet;

  std::unique_ptr<cn::NodeServer> p2pHolder;
  std::unique_ptr<cn::RpcServer> rpcHolder;
  std::unique_ptr<cn::InProcessNode> inProcessHolder;
  std::unique_ptr<payment_service::WalletService> serviceHolder;

  cn::KeyPair txKey;
  crypto::Hash txId;
  crypto::Hash tipId;
  crypto::Hash blockIdOfTx;
  uint32_t blockHeight = 0;
  uint32_t localCount = 0;
  uint32_t expectedConfirmations = 0;
};

} // namespace

TEST_F(PeerHeightConfirmationTest, SpoofedPeerHeightDoesNotDeepenPaymentConfirmations)
{
  cn::CryptoNoteConnectionContext &honest = makePeer();
  ASSERT_TRUE(deliverHandshake(honest, tipId, localCount));
  expectLocalDepth("honest peer at the local tip");

  // Genesis is already on the chain. The claimed height does not belong to it.
  // Port 0 means the node does not open a back-connection. The socket stays up.
  cn::CryptoNoteConnectionContext &attacker = makePeer();
  ASSERT_TRUE(deliverHandshake(attacker, currency.genesisBlockHash(), kClaimedHeight));
  EXPECT_NE(attacker.m_state, cn::CryptoNoteConnectionContext::state_shutdown);
  expectLocalDepth("handshake names genesis and a height near the 32-bit limit");

  ASSERT_TRUE(deliverTimedSync(attacker, currency.genesisBlockHash(), kClaimedHeight));
  expectLocalDepth("timed sync repeats the genesis claim while the socket stays open");

  cn::CryptoNoteConnectionContext &tipLiar = makePeer();
  ASSERT_TRUE(deliverHandshake(tipLiar, tipId, kClaimedHeight));
  expectLocalDepth("handshake names the local tip but claims a different height");

  crypto::Hash unknown;
  std::memset(&unknown, 0x5a, sizeof(unknown));
  cn::CryptoNoteConnectionContext &ahead = makePeer();
  ASSERT_TRUE(deliverHandshake(ahead, unknown, kClaimedHeight));
  expectLocalDepth("handshake names a block the node does not have");

  cn::NOTIFY_NEW_BLOCK::request newBlock = boost::value_initialized<cn::NOTIFY_NEW_BLOCK::request>();
  newBlock.current_blockchain_height = kClaimedHeight;
  newBlock.hop = 0;
  cn::CryptoNoteConnectionContext &blockPeer = makePeer();
  deliverNotify(blockPeer, cn::NOTIFY_NEW_BLOCK::ID, newBlock);
  expectLocalDepth("NOTIFY_NEW_BLOCK carries the claimed height and no verified block");

  cn::NOTIFY_NEW_LITE_BLOCK::request lite = boost::value_initialized<cn::NOTIFY_NEW_LITE_BLOCK::request>();
  lite.current_blockchain_height = kClaimedHeight;
  lite.hop = 0;
  cn::CryptoNoteConnectionContext &litePeer = makePeer();
  deliverNotify(litePeer, cn::NOTIFY_NEW_LITE_BLOCK::ID, lite);
  expectLocalDepth("NOTIFY_NEW_LITE_BLOCK carries the claimed height before the block is parsed");

  cn::NOTIFY_RESPONSE_GET_OBJECTS::request objects = boost::value_initialized<cn::NOTIFY_RESPONSE_GET_OBJECTS::request>();
  objects.current_blockchain_height = kClaimedHeight;
  cn::CryptoNoteConnectionContext &objectPeer = makePeer();
  deliverNotify(objectPeer, cn::NOTIFY_RESPONSE_GET_OBJECTS::ID, objects);
  expectLocalDepth("NOTIFY_RESPONSE_GET_OBJECTS carries the claimed height and no blocks");

  // Wallet service over RPC reads /getinfo last_known_block_index.
  std::atomic<bool> releaseServer(false);
  std::exception_ptr serverError;
  std::promise<cn::COMMAND_RPC_GET_INFO::response> infoPromise;
  std::thread server([&] {
    try
    {
      platform_system::Context<> context(dispatcher, [&] {
        rpcHolder->start("127.0.0.1", kRpcPort);
        cn::COMMAND_RPC_GET_INFO::response info;
        cn::HttpClient client(dispatcher, "127.0.0.1", kRpcPort);
        cn::COMMAND_RPC_GET_INFO::request request;
        cn::invokeJsonCommand(client, "/getinfo", request, info);
        infoPromise.set_value(info);
        while (!releaseServer.load())
        {
          platform_system::Timer(dispatcher).sleep(std::chrono::milliseconds(50));
        }
        rpcHolder->stop();
      });
      context.get();
    }
    catch (...)
    {
      serverError = std::current_exception();
      try
      {
        infoPromise.set_exception(serverError);
      }
      catch (const std::future_error &)
      {
      }
    }
  });

  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  cn::NodeRpcProxy proxy("127.0.0.1", kRpcPort);
  std::promise<std::error_code> proxyInit;
  proxy.init([&proxyInit](std::error_code ec) { proxyInit.set_value(ec); });
  ASSERT_FALSE(proxyInit.get_future().get());

  uint32_t known = proxy.getKnownBlockCount();
  for (int attempt = 0; attempt < 40 && known != expectedConfirmations + blockHeight; ++attempt)
  {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    known = proxy.getKnownBlockCount();
  }

  proxy.shutdown();
  releaseServer.store(true);
  server.join();
  if (serverError)
  {
    std::rethrow_exception(serverError);
  }

  payment_service::WalletConfiguration rpcWalletConfig;
  rpcWalletConfig.walletFile = "rpc-wallet";
  rpcWalletConfig.walletPassword = "rpc-wallet";
  payment_service::WalletService rpcWallet(currency, dispatcher, proxy, wallet, wallet, rpcWalletConfig, logger, false);
  payment_service::TransactionRpcInfo rpcInfo;
  const std::error_code rpcEc = rpcWallet.getTransaction(common::podToHex(txId), rpcInfo);

  EXPECT_FALSE(rpcEc);
  EXPECT_EQ(localCount, known);
  EXPECT_EQ(expectedConfirmations, rpcInfo.confirmations);

  const cn::COMMAND_RPC_GET_INFO::response info = infoPromise.get_future().get();
  EXPECT_EQ(cn::CORE_RPC_STATUS_OK, info.status);
  EXPECT_EQ(localCount, info.height);
  EXPECT_EQ(localCount - 1, info.last_known_block_index);
}
