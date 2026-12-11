// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
//
// Spec for the payment-service default listener. These tests fail while the
// service still binds every interface and treats an empty RPC password as
// "no authentication". They pass once startup refuses an empty RPC password,
// the default bind address is loopback unless the operator set one, and every
// payment-service JSON-RPC method is rejected before the wallet is touched
// when HTTP basic authentication is missing or does not match.

#include "gtest/gtest.h"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <Common/Base64.h>
#include <CryptoNoteConfig.h>
#include <CryptoNoteCore/Account.h>
#include <CryptoNoteCore/Currency.h>
#include <HTTP/HttpParser.h>
#include <HTTP/HttpResponse.h>
#include <Logging/ConsoleLogger.h>
#include <PaymentGate/PaymentServiceJsonRpcServer.h>
#include <PaymentGate/WalletService.h>
#include <PaymentGateService/PaymentGateService.h>
#include <Rpc/HttpServer.h>
#include <System/ContextGroup.h>
#include <System/Dispatcher.h>
#include <System/Event.h>
#include <System/Ipv4Address.h>
#include <System/TcpConnector.h>
#include <System/TcpStream.h>
#include <System/Timer.h>
#include <Wallet/WalletGreen.h>

#include "INodeStubs.h"
#include "TestBlockchainGenerator.h"

namespace {

const char kContainerPassword[] = "placeholder-container-password";
const char kRpcUser[] = "placeholder-rpc-user";
const char kRpcPassword[] = "placeholder-rpc-password";
const char kWrongRpcPassword[] = "placeholder-wrong-rpc-password";
const uint16_t kWalletRpcPort = 18070;
const uint16_t kAuthProbePort = 18071;

class Argv {
public:
  explicit Argv(std::vector<std::string> args) : storage(std::move(args)) {
    ptrs.reserve(storage.size());
    for (std::size_t i = 0; i < storage.size(); ++i) {
      ptrs.push_back(&storage[i][0]);
    }
  }

  int argc() const { return static_cast<int>(ptrs.size()); }
  char** argv() { return ptrs.data(); }

private:
  std::vector<std::string> storage;
  std::vector<char*> ptrs;
};

std::string makeTempDir() {
  std::string tmpl = "/tmp/ccx-pay-auth-XXXXXX";
  std::vector<char> buf(tmpl.begin(), tmpl.end());
  buf.push_back('\0');
  if (mkdtemp(buf.data()) == NULL) {
    throw std::runtime_error("mkdtemp failed");
  }
  return std::string(buf.data());
}

std::vector<std::string> startupArgs(const std::string& dataDir, const std::string& containerFile) {
  std::vector<std::string> args;
  args.push_back("conceal-walletd");
  args.push_back("--data-dir");
  args.push_back(dataDir);
  args.push_back("--container-file");
  args.push_back(containerFile);
  args.push_back("--container-password");
  args.push_back(kContainerPassword);
  return args;
}

// True when conceal-walletd's startup path refuses to continue.
// PaymentGateService::init is what main() calls before run().
bool startupRefused(std::vector<std::string> args) {
  Argv argv(std::move(args));
  PaymentGateService service;
  try {
    return !service.init(argv.argc(), argv.argv());
  } catch (const payment_service::ConfigurationError&) {
    return true;
  }
}

payment_service::Configuration startedConfiguration(std::vector<std::string> args) {
  Argv argv(std::move(args));
  PaymentGateService service;
  if (!service.init(argv.argc(), argv.argv())) {
    throw std::runtime_error("payment service init returned false");
  }
  return service.getConfig().gateConfiguration;
}

std::string firstNonLoopbackIpv4() {
  struct ifaddrs* interfaces = NULL;
  if (getifaddrs(&interfaces) != 0) {
    return std::string();
  }
  std::string found;
  for (struct ifaddrs* it = interfaces; it != NULL; it = it->ifa_next) {
    if (it->ifa_addr == NULL || it->ifa_addr->sa_family != AF_INET) {
      continue;
    }
    struct sockaddr_in* address = reinterpret_cast<struct sockaddr_in*>(it->ifa_addr);
    const uint32_t host = ntohl(address->sin_addr.s_addr);
    if (((host >> 24) & 0xff) == 127) {
      continue;
    }
    char text[INET_ADDRSTRLEN];
    if (inet_ntop(AF_INET, &address->sin_addr, text, sizeof(text)) == NULL) {
      continue;
    }
    found = text;
    break;
  }
  freeifaddrs(interfaces);
  return found;
}

bool tcpConnect(platform_system::Dispatcher& dispatcher, const std::string& ip, uint16_t port) {
  try {
    platform_system::TcpConnector connector(dispatcher);
    platform_system::TcpConnection connection = connector.connect(platform_system::Ipv4Address(ip), port);
    (void)connection;
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

class ProbeServer : public cn::HttpServer {
public:
  ProbeServer(platform_system::Dispatcher& dispatcher, logging::ILogger& logger)
    : cn::HttpServer(dispatcher, logger) {}

  void processRequest(const cn::HttpRequest& request, cn::HttpResponse& response) override {
    invoked = true;
    seenBody = request.getBody();
    response.setStatus(cn::HttpResponse::STATUS_200);
    response.addHeader("Content-Length", "2");
    response.setBody("{}");
  }

  bool invoked = false;
  std::string seenBody;
};

std::string basicHeader(const std::string& user, const std::string& password) {
  return "Basic " + tools::base_64::encode(user + ":" + password);
}

cn::HttpResponse postJsonResponse(
  platform_system::Dispatcher& dispatcher,
  const std::string& ip,
  uint16_t port,
  const std::string& body,
  const std::string& authorization) {
  platform_system::TcpConnector connector(dispatcher);
  platform_system::TcpConnection connection = connector.connect(platform_system::Ipv4Address(ip), port);
  platform_system::TcpStreambuf streambuf(connection);
  std::iostream stream(&streambuf);

  std::ostringstream request;
  request << "POST /json_rpc HTTP/1.1\r\n";
  request << "Host: " << ip << "\r\n";
  request << "Content-Type: application/json\r\n";
  request << "Content-Length: " << body.size() << "\r\n";
  if (!authorization.empty()) {
    request << "Authorization: " << authorization << "\r\n";
  }
  request << "\r\n";
  request << body;
  stream << request.str();
  stream.flush();

  cn::HttpParser parser;
  cn::HttpResponse response;
  parser.receiveResponse(stream, response);
  std::string extra;
  while (stream.rdbuf()->in_avail() > 0) {
    const int ch = stream.get();
    if (ch == std::char_traits<char>::eof()) {
      break;
    }
    extra.push_back(static_cast<char>(ch));
  }
  if (!extra.empty() && response.getBody().empty()) {
    response.setBody(extra);
  }
  return response;
}

cn::HttpResponse::HTTP_STATUS postJson(
  platform_system::Dispatcher& dispatcher,
  const std::string& ip,
  uint16_t port,
  const std::string& body,
  const std::string& authorization) {
  return postJsonResponse(dispatcher, ip, port, body, authorization).getStatus();
}

class CountingNode : public INodeTrivialRefreshStub {
public:
  explicit CountingNode(TestBlockchainGenerator& generator) : INodeTrivialRefreshStub(generator) {}

  void relayTransaction(const cn::Transaction& transaction, const Callback& callback) override {
    ++relays;
    INodeTrivialRefreshStub::relayTransaction(transaction, callback);
  }

  int relays = 0;
};

std::string rpcBody(const std::string& method, const std::string& params) {
  return std::string("{\"jsonrpc\":\"2.0\",\"id\":\"1\",\"method\":\"") + method + "\",\"params\":" + params + "}";
}

} // namespace

TEST(PaymentServiceDefaultAuth, empty_rpc_password_refuses_startup) {
  const std::string dataDir = makeTempDir();
  const std::string container = dataDir + "/container.bin";
  std::vector<std::string> args = startupArgs(dataDir, container);

  EXPECT_TRUE(startupRefused(args))
    << "conceal-walletd must refuse to start when rpc-password is omitted";

  args.push_back("--rpc-user");
  args.push_back(kRpcUser);
  EXPECT_TRUE(startupRefused(args))
    << "conceal-walletd must refuse to start when rpc-password is omitted even if rpc-user is set";

  std::vector<std::string> explicitEmpty = startupArgs(dataDir, container);
  explicitEmpty.push_back("--rpc-password");
  explicitEmpty.push_back("");
  EXPECT_TRUE(startupRefused(explicitEmpty))
    << "an explicit empty rpc-password must be refused";

  std::vector<std::string> testnet = startupArgs(dataDir, container);
  testnet.push_back("--testnet");
  EXPECT_TRUE(startupRefused(testnet));

  const std::string configPath = dataDir + "/walletd.conf";
  {
    std::ofstream config(configPath.c_str());
    config << "container-file=" << container << "\n";
    config << "container-password=" << kContainerPassword << "\n";
  }
  std::vector<std::string> fromFile;
  fromFile.push_back("conceal-walletd");
  fromFile.push_back("--data-dir");
  fromFile.push_back(dataDir);
  fromFile.push_back("--config");
  fromFile.push_back(configPath);
  EXPECT_TRUE(startupRefused(fromFile))
    << "a configuration file that omits rpc-password must be refused";
}

TEST(PaymentServiceDefaultAuth, default_bind_is_loopback_unless_operator_sets_it) {
  const std::string dataDir = makeTempDir();
  const std::string container = dataDir + "/container.bin";
  std::vector<std::string> args = startupArgs(dataDir, container);
  args.push_back("--rpc-user");
  args.push_back(kRpcUser);
  args.push_back("--rpc-password");
  args.push_back(kRpcPassword);

  payment_service::Configuration config = startedConfiguration(args);
  EXPECT_EQ(std::string("127.0.0.1"), config.bindAddress);
  EXPECT_EQ(static_cast<uint16_t>(cn::PAYMENT_GATE_DEFAULT_PORT), config.bindPort);
  EXPECT_EQ(std::string(kRpcUser), config.rpcUser);
  EXPECT_FALSE(config.rpcPassword.empty());

  logging::ConsoleLogger logger;
  logger.setMaxLevel(logging::FATAL);
  platform_system::Dispatcher dispatcher;
  ProbeServer server(dispatcher, logger);
  server.start(config.bindAddress, config.bindPort, config.rpcUser, config.rpcPassword);

  EXPECT_TRUE(tcpConnect(dispatcher, "127.0.0.1", config.bindPort))
    << "loopback clients must still reach the default payment port";

  const std::string remote = firstNonLoopbackIpv4();
  ASSERT_FALSE(remote.empty()) << "this environment has no non-loopback IPv4 address to probe";
  EXPECT_FALSE(tcpConnect(dispatcher, remote, config.bindPort))
    << "default payment service accepted a TCP connection on " << remote
    << ":" << config.bindPort;

  server.stop();

  std::vector<std::string> testnet = args;
  testnet.push_back("--testnet");
  payment_service::Configuration testnetConfig = startedConfiguration(testnet);
  EXPECT_EQ(std::string("127.0.0.1"), testnetConfig.bindAddress);
  EXPECT_EQ(static_cast<uint16_t>(cn::TESTNET_PAYMENT_GATE_DEFAULT_PORT), testnetConfig.bindPort);

  std::vector<std::string> chosen = startupArgs(dataDir + "-chosen", container);
  mkdir((dataDir + "-chosen").c_str(), 0700);
  chosen.push_back("--rpc-password");
  chosen.push_back(kRpcPassword);
  chosen.push_back("--bind-address");
  chosen.push_back("203.0.113.10");
  chosen.push_back("--bind-port");
  chosen.push_back("18072");
  payment_service::Configuration chosenConfig = startedConfiguration(chosen);
  EXPECT_EQ(std::string("203.0.113.10"), chosenConfig.bindAddress);
  EXPECT_EQ(static_cast<uint16_t>(18072), chosenConfig.bindPort);

  const std::string configPath = dataDir + "/bind.conf";
  {
    std::ofstream file(configPath.c_str());
    file << "container-file=" << container << "\n";
    file << "container-password=" << kContainerPassword << "\n";
    file << "rpc-password=" << kRpcPassword << "\n";
    file << "bind-address=203.0.113.11\n";
    file << "bind-port=18073\n";
  }
  std::vector<std::string> fromFile;
  fromFile.push_back("conceal-walletd");
  fromFile.push_back("--data-dir");
  fromFile.push_back(dataDir);
  fromFile.push_back("--config");
  fromFile.push_back(configPath);
  payment_service::Configuration fileConfig = startedConfiguration(fromFile);
  EXPECT_EQ(std::string("203.0.113.11"), fileConfig.bindAddress);
  EXPECT_EQ(static_cast<uint16_t>(18073), fileConfig.bindPort);
}

TEST(PaymentServiceDefaultAuth, authorized_request_is_the_request_that_is_processed) {
  logging::ConsoleLogger logger;
  logger.setMaxLevel(logging::FATAL);
  platform_system::Dispatcher dispatcher;
  ProbeServer server(dispatcher, logger);
  server.start("127.0.0.1", kAuthProbePort, kRpcUser, kRpcPassword);

  const cn::HttpResponse::HTTP_STATUS missing = postJson(
    dispatcher, "127.0.0.1", kAuthProbePort, rpcBody("sendTransaction", "{\"marker\":\"missing-auth\"}"), "");
  EXPECT_EQ(cn::HttpResponse::STATUS_401, missing);
  EXPECT_FALSE(server.invoked);

  const cn::HttpResponse::HTTP_STATUS wrong = postJson(
    dispatcher,
    "127.0.0.1",
    kAuthProbePort,
    rpcBody("deleteAddress", "{\"marker\":\"wrong-auth\"}"),
    basicHeader(kRpcUser, kWrongRpcPassword));
  EXPECT_EQ(cn::HttpResponse::STATUS_401, wrong);
  EXPECT_FALSE(server.invoked);

  const std::string authorizedBody = rpcBody("getBalance", "{\"marker\":\"authorized-body\"}");
  const cn::HttpResponse::HTTP_STATUS ok = postJson(
    dispatcher, "127.0.0.1", kAuthProbePort, authorizedBody, basicHeader(kRpcUser, kRpcPassword));
  EXPECT_EQ(cn::HttpResponse::STATUS_200, ok);
  EXPECT_TRUE(server.invoked);
  EXPECT_EQ(authorizedBody, server.seenBody);

  server.stop();
}

TEST(PaymentServiceDefaultAuth, anonymous_requests_do_not_reach_wallet_methods) {
  const std::string dataDir = makeTempDir();
  const std::string container = dataDir + "/container.bin";
  const std::string exportWalletPath = dataDir + "/export-wallet";
  const std::string exportKeysPath = dataDir + "/export-keys";
  unlink(container.c_str());
  unlink(exportWalletPath.c_str());
  unlink(exportKeysPath.c_str());

  logging::ConsoleLogger logger;
  logger.setMaxLevel(logging::FATAL);
  cn::Currency currency = cn::CurrencyBuilder(logger).currency();
  TestBlockchainGenerator generator(currency);
  CountingNode node(generator);
  platform_system::Dispatcher dispatcher;

  payment_service::WalletConfiguration walletConfig;
  walletConfig.walletFile = container;
  walletConfig.walletPassword = kContainerPassword;
  generateNewWallet(currency, walletConfig, logger, dispatcher);

  std::unique_ptr<cn::WalletGreen> wallet(new cn::WalletGreen(dispatcher, currency, node, logger));
  std::unique_ptr<payment_service::WalletService> service(new payment_service::WalletService(
    currency, dispatcher, node, *wallet, *wallet, walletConfig, logger, false));
  service->init();

  std::string ownAddress;
  ASSERT_FALSE(service->createAddress(ownAddress));

  cn::AccountPublicAddress rewardAddress;
  ASSERT_TRUE(currency.parseAccountAddressString(ownAddress, rewardAddress));
  generator.getBlockRewardForAddress(rewardAddress);
  generator.getBlockRewardForAddress(rewardAddress);
  generator.generateEmptyBlocks(11);
  generator.getBlockRewardForAddress(rewardAddress);
  node.updateObservers();

  uint64_t available = 0;
  uint64_t locked = 0;
  uint64_t lockedDeposit = 0;
  uint64_t unlockedDeposit = 0;
  for (int attempt = 0; attempt < 50; ++attempt) {
    service->getBalance(available, locked, lockedDeposit, unlockedDeposit);
    if (available > 1000) {
      break;
    }
    platform_system::Timer(dispatcher).sleep(std::chrono::milliseconds(100));
  }
  ASSERT_GT(available, static_cast<uint64_t>(1000))
    << "wallet fixture did not unlock a spendable balance";

  cn::AccountBase destination;
  destination.generate();
  const std::string destinationAddress = currency.accountAddressAsString(destination);
  const uint64_t spendAmount = available - 1000;

  std::ostringstream sendParams;
  sendParams << "{\"transfers\":[{\"address\":\"" << destinationAddress << "\",\"amount\":" << spendAmount
             << "}],\"fee\":1000,\"anonymity\":" << cn::parameters::MINIMUM_MIXIN
             << ",\"changeAddress\":\"" << ownAddress << "\"}";
  std::ostringstream delayedParams;
  delayedParams << "{\"transfers\":[{\"address\":\"" << destinationAddress << "\",\"amount\":" << spendAmount
                << "}],\"fee\":1000,\"anonymity\":" << cn::parameters::MINIMUM_MIXIN
                << ",\"changeAddress\":\"" << ownAddress << "\"}";
  std::ostringstream deleteParams;
  deleteParams << "{\"address\":\"" << ownAddress << "\"}";
  std::ostringstream spendKeyParams;
  spendKeyParams << "{\"address\":\"" << ownAddress << "\"}";
  std::ostringstream exportWalletParams;
  exportWalletParams << "{\"exportFilename\":\"" << exportWalletPath << "\"}";
  std::ostringstream exportKeysParams;
  exportKeysParams << "{\"exportFilename\":\"" << exportKeysPath << "\"}";
  std::ostringstream depositParams;
  depositParams << "{\"amount\":" << spendAmount << ",\"term\":100,\"sourceAddress\":\"" << ownAddress << "\"}";
  std::ostringstream sendDepositParams;
  sendDepositParams << "{\"amount\":" << spendAmount << ",\"term\":100,\"sourceAddress\":\"" << ownAddress
                    << "\",\"destinationAddress\":\"" << destinationAddress << "\"}";

  // Every handler registered by PaymentServiceJsonRpcServer. Each request is
  // shaped so that a handler which runs would mutate the wallet, export a file,
  // or read secret material. Authentication has to fail before that work.
  const std::string calls[][2] = {
    {"sendTransaction", sendParams.str()},
    {"createDelayedTransaction", delayedParams.str()},
    {"createDeposit", depositParams.str()},
    {"sendDeposit", sendDepositParams.str()},
    {"withdrawDeposit", "{\"depositId\":0}"},
    {"sendFusionTransaction", std::string("{\"threshold\":1,\"anonymity\":0,\"addresses\":[],\"destinationAddress\":\"") + ownAddress + "\"}"},
    {"save", "{}"},
    {"createIntegrated", std::string("{\"address\":\"") + ownAddress + "\",\"payment_id\":\"00112233445566778899aabbccddeeff\"}"},
    {"splitIntegrated", "{\"integrated_address\":\"ccx\"}"},
    {"exportWallet", exportWalletParams.str()},
    {"exportWalletKeys", exportKeysParams.str()},
    {"createAddress", "{}"},
    {"createAddressList", "{\"privateSpendKeys\":[]}"},
    {"deleteAddress", deleteParams.str()},
    {"getSpendKeys", spendKeyParams.str()},
    {"getBalance", "{}"},
    {"getBlockHashes", "{\"firstBlockIndex\":0,\"blockCount\":1}"},
    {"getTransactionHashes", "{\"blockCount\":1,\"firstBlockIndex\":0}"},
    {"getTransactions", "{\"blockCount\":1,\"firstBlockIndex\":0}"},
    {"getUnconfirmedTransactionHashes", "{}"},
    {"getTransaction", "{\"transactionHash\":\"00\"}"},
    {"getDelayedTransactionHashes", "{}"},
    {"deleteDelayedTransaction", "{\"transactionHash\":\"00\"}"},
    {"sendDelayedTransaction", "{\"transactionHash\":\"00\"}"},
    {"getViewKey", "{}"},
    {"getStatus", "{}"},
    {"getAddresses", "{}"},
    {"getMessagesFromExtra", "{\"extra\":\"\"}"},
    {"getDeposit", "{\"depositId\":0}"},
    {"estimateFusion", "{\"threshold\":1,\"addresses\":[]}"},
    {"reset", "{}"},
  };

  platform_system::Event stopEvent(dispatcher);
  payment_service::PaymentServiceJsonRpcServer rpc(dispatcher, stopEvent, *service, logger);
  platform_system::ContextGroup group(dispatcher);
  std::string startError;
  group.spawn([&] {
    try {
      // Same arguments PaymentGateService::runWalletService passes through when
      // the operator does not set bind-address, rpc-user, or rpc-password:
      // the configured bind, and the (empty) credential pair.
      rpc.start("0.0.0.0", kWalletRpcPort, "", "");
    } catch (const std::exception& ex) {
      startError = ex.what();
    }
  });

  bool listening = false;
  for (int attempt = 0; attempt < 20 && !listening && startError.empty(); ++attempt) {
    listening = tcpConnect(dispatcher, "127.0.0.1", kWalletRpcPort);
    if (!listening && startError.empty()) {
      platform_system::Timer(dispatcher).sleep(std::chrono::milliseconds(20));
    }
  }

  const std::size_t addressCount = wallet->getAddressCount();
  const std::size_t transactionCount = wallet->getTransactionCount();
  const int relays = node.relays;

  if (!listening) {
    // Refusing to listen with an empty RPC password closes the attack.
    // The wallet must be unchanged either way: a refusal that first creates
    // an address, exports a file, or relays a transfer is still a failure.
    EXPECT_EQ(addressCount, wallet->getAddressCount());
    EXPECT_EQ(transactionCount, wallet->getTransactionCount());
    EXPECT_EQ(relays, node.relays);
    EXPECT_NE(0, access(exportWalletPath.c_str(), F_OK));
    EXPECT_NE(0, access(exportKeysPath.c_str(), F_OK));
  } else {
    const std::string remote = firstNonLoopbackIpv4();
    ASSERT_FALSE(remote.empty());
    const std::string clientIp = tcpConnect(dispatcher, remote, kWalletRpcPort) ? remote : std::string("127.0.0.1");

    for (std::size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); ++i) {
      const std::string& method = calls[i][0];
      const std::string body = rpcBody(method, calls[i][1]);
      const std::size_t addressCount = wallet->getAddressCount();
      const std::size_t transactionCount = wallet->getTransactionCount();
      const int relays = node.relays;
      const cn::HttpResponse::HTTP_STATUS status = postJson(dispatcher, clientIp, kWalletRpcPort, body, "");
      EXPECT_EQ(cn::HttpResponse::STATUS_401, status) << method;
      EXPECT_EQ(addressCount, wallet->getAddressCount()) << method;
      EXPECT_EQ(transactionCount, wallet->getTransactionCount()) << method;
      EXPECT_EQ(relays, node.relays) << method;
      EXPECT_NE(0, access(exportWalletPath.c_str(), F_OK)) << method;
      EXPECT_NE(0, access(exportKeysPath.c_str(), F_OK)) << method;
    }
  }

  stopEvent.set();
  group.wait();
}
