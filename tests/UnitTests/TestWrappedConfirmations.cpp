// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license.

#include "gtest/gtest.h"

#include <cstdint>
#include <cstring>
#include <string>

#include <boost/utility/value_init.hpp>
#include <boost/filesystem.hpp>

#include "SecureTempDirectory.h"
#include "TestGenerator/TestGenerator.h"

#include "Common/Base58.h"
#include "Common/StringTools.h"
#include "CryptoNoteCore/Account.h"
#include "CryptoNoteCore/Core.h"
#include "CryptoNoteCore/CoreConfig.h"
#include "CryptoNoteCore/CryptoNoteTools.h"
#include "CryptoNoteCore/Miner.h"
#include "CryptoNoteCore/MinerConfig.h"
#include "CryptoNoteCore/TransactionExtra.h"
#include "CryptoNoteProtocol/CryptoNoteProtocolHandler.h"
#include "InProcessNode/InProcessNode.h"
#include "Logging/ConsoleLogger.h"
#include "HTTP/HttpRequest.h"
#include "HTTP/HttpResponse.h"
#include "P2p/NetNode.h"
#include "Rpc/CoreRpcServerCommandsDefinitions.h"
#include "Rpc/CoreRpcServerErrorCodes.h"
#include "Rpc/JsonRpc.h"
#include "Rpc/RpcServer.h"
#include "crypto/crypto.h"

namespace {

struct MinedPayment {
  crypto::Hash txHash;
  cn::KeyPair txKey;
  cn::AccountPublicAddress address;
  std::string addressString;
  uint32_t blockHeight = 0;
};

class WrappedConfirmationFixture : public ::testing::Test {
protected:
  WrappedConfirmationFixture()
      : currency(cn::CurrencyBuilder(logger).currency()) {}

  void SetUp() override {
    logger.setMaxLevel(logging::ERROR);
    dataDir = unit_test::createSecureTempDirectory("ccx-wrapped-confirmations-");

    miner.generate();
    payee.generate();

    cn::CoreConfig config;
    config.configFolder = dataDir.string();
    config.configFolderDefaulted = false;
    config.testnet = false;

    cn::MinerConfig minerConfig;
    core.reset(new cn::core(currency, nullptr, logger, false, false));
    ASSERT_TRUE(core->init(config, minerConfig, false));

    ASSERT_TRUE(minePayment(payee, olderPayment));
    ASSERT_TRUE(minePayment(payee, tipPayment));
    ASSERT_GT(tipPayment.blockHeight, olderPayment.blockHeight);
    ASSERT_GT(tipPayment.blockHeight, 0u);

    uint32_t topIndex = 0;
    crypto::Hash topId;
    core->get_blockchain_top(topIndex, topId);
    localTopIndex = topIndex;
    localTopId = topId;
    core->getBlockIdByHeight(0);
    genesisId = core->getBlockIdByHeight(0);
  }

  void TearDown() override {
    if (inProcess) {
      inProcess->shutdown();
      inProcess.reset();
    }
    protocol.reset();
    p2p.reset();
    rpc.reset();
    if (core) {
      core->deinit();
      core.reset();
    }
    boost::system::error_code ec;
    boost::filesystem::remove_all(dataDir, ec);
  }

  bool minePayment(cn::AccountBase& account, MinedPayment& payment) {
    cn::Block block;
    cn::difficulty_type difficulty = 0;
    uint32_t height = 0;
    if (!core->get_block_template(block, account.getAccountKeys().address, difficulty, height, cn::BinaryArray())) {
      return false;
    }

    uint32_t topIndex = 0;
    crypto::Hash topId;
    core->get_blockchain_top(topIndex, topId);
    uint64_t alreadyGenerated = 0;
    if (!core->getAlreadyGeneratedCoins(topId, alreadyGenerated)) {
      return false;
    }

    cn::Transaction minerTx = boost::value_initialized<cn::Transaction>();
    cn::KeyPair txKey;
    if (!constructMinerTxManually(currency, height, alreadyGenerated, account.getAccountKeys().address, minerTx, 0, &txKey)) {
      return false;
    }

    block.baseTransaction = minerTx;
    block.transactionHashes.clear();
    fillNonce(block, difficulty);

    cn::block_verification_context bvc = boost::value_initialized<cn::block_verification_context>();
    if (!core->handle_incoming_block_blob(cn::toBinaryArray(block), bvc, false, false)) {
      return false;
    }
    if (!bvc.m_added_to_main_chain || bvc.m_verification_failed) {
      return false;
    }

    crypto::Hash blockId;
    uint32_t storedHeight = 0;
    crypto::Hash txHash = cn::getObjectHash(minerTx);
    if (!core->getBlockContainingTx(txHash, blockId, storedHeight)) {
      return false;
    }

    payment.txHash = txHash;
    payment.txKey = txKey;
    payment.address = account.getAccountKeys().address;
    payment.addressString = currency.accountAddressAsString(payment.address);
    payment.blockHeight = storedHeight;
    return true;
  }

  void bindProtocol() {
    if (inProcess) {
      inProcess->shutdown();
      inProcess.reset();
    }
    protocol.reset(new cn::CryptoNoteProtocolHandler(currency, dispatcher, *core, nullptr, logger));
    p2p.reset(new cn::NodeServer(dispatcher, *protocol, logger));
    protocol->set_p2p_endpoint(p2p.get());
    core->set_cryptonote_protocol(protocol.get());
    rpc.reset(new cn::RpcServer(dispatcher, logger, *core, *p2p, *protocol));
  }

  struct ProofCall {
    bool ok = false;
    bool hasError = false;
    int errorCode = 0;
    std::string error;
    std::string body;
    cn::K_COMMAND_RPC_CHECK_TX_PROOF::response response;
  };

  // RpcServer::processRequest is the handler HttpServer invokes after accept.
  // check_tx_proof is registered with allowBusyCore false, so this runs the
  // same isCoreReady gate as a live JSON-RPC call.
  ProofCall callCheckTxProof(const MinedPayment& payment) {
    cn::K_COMMAND_RPC_CHECK_TX_PROOF::request req;
    req.tx_id = common::podToHex(payment.txHash);
    req.dest_address = payment.addressString;
    req.signature = makeProof(payment);

    cn::JsonRpc::JsonRpcRequest jsReq;
    jsReq.setMethod("check_tx_proof");
    jsReq.setParams(req);

    cn::HttpRequest httpReq;
    httpReq.setUrl("/json_rpc");
    httpReq.setBody(jsReq.getBody());
    cn::HttpResponse httpRes;
    cn::HttpServer& http = *rpc;
    http.processRequest(httpReq, httpRes);

    ProofCall call;
    call.body = httpRes.getBody();
    cn::JsonRpc::JsonRpcResponse jsRes;
    jsRes.parse(call.body);
    cn::JsonRpc::JsonRpcError err;
    if (jsRes.getError(err)) {
      call.hasError = true;
      call.errorCode = err.code;
      call.error = err.message;
      return call;
    }
    call.ok = jsRes.getResult(call.response);
    return call;
  }

  std::string makeProof(const MinedPayment& payment) const {
    const crypto::KeyImage viewPoint = *reinterpret_cast<const crypto::KeyImage*>(&payment.address.viewPublicKey);
    const crypto::KeyImage scalar = *reinterpret_cast<const crypto::KeyImage*>(&payment.txKey.secretKey);
    const crypto::KeyImage shared = crypto::scalarmultKey(viewPoint, scalar);
    const crypto::PublicKey rA = reinterpret_cast<const crypto::PublicKey&>(shared);

    crypto::PublicKey txPublic;
    EXPECT_TRUE(crypto::secret_key_to_public_key(payment.txKey.secretKey, txPublic));
    const crypto::PublicKey storedPublic = cn::getTransactionPublicKeyFromExtra(paymentExtra(payment));
    EXPECT_EQ(txPublic, storedPublic);

    crypto::Signature sig;
    crypto::generate_tx_proof(payment.txHash, txPublic, payment.address.viewPublicKey, rA, payment.txKey.secretKey, sig);

    return std::string("ProofV1") +
           tools::base_58::encode(std::string(reinterpret_cast<const char*>(&rA), sizeof(rA))) +
           tools::base_58::encode(std::string(reinterpret_cast<const char*>(&sig), sizeof(sig)));
  }

  std::vector<uint8_t> paymentExtra(const MinedPayment& payment) const {
    cn::Transaction tx;
    EXPECT_TRUE(core->getTransaction(payment.txHash, tx, false));
    return tx.extra;
  }

  void handshake(uint32_t advertisedHeight, const crypto::Hash& topId) {
    cn::CORE_SYNC_DATA sync = boost::value_initialized<cn::CORE_SYNC_DATA>();
    sync.current_height = advertisedHeight;
    sync.top_id = topId;
    cn::CryptoNoteConnectionContext context;
    ASSERT_TRUE(protocol->process_payload_sync_data(sync, context, true));
  }

  uint32_t localDepth(uint32_t blockHeight) const {
    if (localTopIndex < blockHeight) {
      return 0;
    }
    return localTopIndex - blockHeight + 1;
  }

  logging::ConsoleLogger logger;
  cn::Currency currency;
  boost::filesystem::path dataDir;
  cn::AccountBase miner;
  cn::AccountBase payee;
  std::unique_ptr<cn::core> core;
  platform_system::Dispatcher dispatcher;
  std::unique_ptr<cn::CryptoNoteProtocolHandler> protocol;
  std::unique_ptr<cn::NodeServer> p2p;
  std::unique_ptr<cn::RpcServer> rpc;
  std::unique_ptr<cn::InProcessNode> inProcess;
  MinedPayment olderPayment;
  MinedPayment tipPayment;
  uint32_t localTopIndex = 0;
  crypto::Hash localTopId;
  crypto::Hash genesisId;
};

TEST_F(WrappedConfirmationFixture, unsynchronizedMainnetRpcDoesNotReportConfirmations) {
  bindProtocol();
  ASSERT_FALSE(protocol->isSynchronized());
  ASSERT_EQ(0u, protocol->getObservedHeight());

  ProofCall call = callCheckTxProof(tipPayment);
  ASSERT_TRUE(call.hasError) << "check_tx_proof returned confirmations=" << call.response.confirmations;
  ASSERT_EQ(CORE_RPC_ERROR_CODE_CORE_BUSY, call.errorCode);
  ASSERT_EQ(std::string::npos, call.error.find("confirmations"));
}

TEST_F(WrappedConfirmationFixture, peerAdvertisingGenesisHeightDoesNotInflateTipConfirmations) {
  bindProtocol();
  // An incoming peer whose top block we already have marks the node synchronized
  // before observed height is raised. current_height 1 is what a peer sitting on
  // genesis sends (top index 0 plus one).
  handshake(1, genesisId);
  ASSERT_TRUE(protocol->isSynchronized());
  ASSERT_LT(protocol->getObservedHeight(), tipPayment.blockHeight);

  ProofCall call = callCheckTxProof(tipPayment);
  ASSERT_FALSE(call.hasError) << call.error;
  ASSERT_TRUE(call.ok);
  ASSERT_TRUE(call.response.signature_valid);
  ASSERT_EQ(std::string("OK"), call.response.status);
  ASSERT_LE(call.response.confirmations, localDepth(tipPayment.blockHeight));
}

TEST_F(WrappedConfirmationFixture, peerAdvertisingZeroHeightDoesNotInflateConfirmations) {
  bindProtocol();
  handshake(0, genesisId);
  ASSERT_TRUE(protocol->isSynchronized());
  ASSERT_EQ(0u, protocol->getObservedHeight());

  ProofCall call = callCheckTxProof(tipPayment);
  ASSERT_FALSE(call.hasError) << call.error;
  ASSERT_TRUE(call.ok);
  ASSERT_TRUE(call.response.signature_valid);
  ASSERT_LE(call.response.confirmations, localDepth(tipPayment.blockHeight));

  ProofCall older = callCheckTxProof(olderPayment);
  ASSERT_FALSE(older.hasError) << older.error;
  ASSERT_TRUE(older.response.signature_valid);
  ASSERT_LE(older.response.confirmations, localDepth(olderPayment.blockHeight));
}

TEST_F(WrappedConfirmationFixture, observedHeightMatchingLocalChainReportsRealDepth) {
  bindProtocol();
  const uint32_t advertised = localTopIndex + 1;
  handshake(advertised, localTopId);
  ASSERT_TRUE(protocol->isSynchronized());
  ASSERT_GE(protocol->getObservedHeight(), tipPayment.blockHeight);

  ProofCall call = callCheckTxProof(tipPayment);
  ASSERT_FALSE(call.hasError) << call.error;
  ASSERT_TRUE(call.response.signature_valid);
  // Caught-up observed height and the local chain describe the same depth.
  // A fix may report that depth or saturate; it must not exceed it.
  ASSERT_LE(call.response.confirmations, localDepth(tipPayment.blockHeight));
}

TEST_F(WrappedConfirmationFixture, inProcessNodeZeroObservedHeightDoesNotWrap) {
  bindProtocol();
  ASSERT_EQ(0u, protocol->getObservedHeight());

  inProcess.reset(new cn::InProcessNode(*core, *protocol));
  inProcess->init([](std::error_code) {});

  ASSERT_EQ(0u, inProcess->getKnownBlockCount());
  // getLastKnownBlockHeight is observedHeight - 1. Height 0 must saturate.
  ASSERT_EQ(0u, inProcess->getLastKnownBlockHeight());
}

}  // namespace
