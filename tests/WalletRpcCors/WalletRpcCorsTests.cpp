// Wallet RPC cross-origin tests.
//
// These tests are the spec for the wallet HTTP gate. They fail while every
// HttpServer response carries Access-Control-Allow-Origin: * and while a
// password-less simple POST (Content-Type text/plain or
// application/x-www-form-urlencoded, or application/json with only browser
// simple headers) is executed.
//
// A fixed server must:
//   * never emit Access-Control-Allow-Origin (wildcard or echoed Origin)
//   * reject a body whose Content-Type is not application/json
//   * run a wallet method only when a password is configured and the
//     Authorization header matches, or when no password is configured and
//     the request carries X-Requested-With
// Host, Content-Length, Connection, Content-Type, and Origin are sent on the
// blocked requests and must not by themselves authorize a call.
//
// Build and run (expected to fail until the gate is fixed):
//   cmake -S . -B build
//   cmake --build build --target WalletRpcCorsTests
//   ./build/src/WalletRpcCorsTests
//
// Not exercised here, same accept loop, no wallet spend-key result:
//   src/Rpc/RpcServer.cpp daemon routes (getinfo, getblocktemplate,
//   sendrawtransaction, and the other daemon handlers).
// Not given their own request, but behind the same payment-service gate:
//   save, createIntegrated, splitIntegrated, createAddressList,
//   getBlockHashes, getTransactionHashes, getTransactions,
//   getUnconfirmedTransactionHashes, getTransaction,
//   getDelayedTransactionHashes, getAddresses, getMessagesFromExtra,
//   getDeposit.
// Not given their own request, but behind the same simple-wallet gate:
//   create_integrated, get_payments, get_transfers, get_tx_proof,
//   get_reserve_proof, get_height, get_outputs, estimate_fusion.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include <boost/program_options.hpp>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "Common/Base64.h"
#include "Common/StringTools.h"
#include "CryptoNoteCore/Account.h"
#include "CryptoNoteCore/Currency.h"
#include "INode.h"
#include "IWallet.h"
#include "IWalletLegacy.h"
#include "Logging/LoggerManager.h"
#include "PaymentGate/PaymentServiceJsonRpcServer.h"
#include "PaymentGate/WalletService.h"
#include "System/Dispatcher.h"
#include "System/Event.h"
#include "Wallet/IFusionManager.h"
#include "Wallet/WalletRpcServer.h"
#include "WalletLegacy/WalletHelper.h"

namespace {

const char* kRpcUser = "placeholder-user";
const char* kRpcPassword = "placeholder-password";
const char* kMessageMarker = "wallet-message-marker";
const char* kStorePath = "/tmp/conceal-wallet-rpc-cors-store";

int g_failures = 0;

void fail(const std::string& name, const std::string& detail) {
  std::cerr << "FAIL " << name << " " << detail << "\n";
  ++g_failures;
}

void pass(const std::string& name) {
  std::cout << "PASS " << name << "\n";
}

struct Counts {
  std::atomic<int> spendKeyReads{0};
  std::atomic<int> viewKeyReads{0};
  std::atomic<int> transfers{0};
  std::atomic<int> delayedCreates{0};
  std::atomic<int> commits{0};
  std::atomic<int> rollbacks{0};
  std::atomic<int> deposits{0};
  std::atomic<int> withdraws{0};
  std::atomic<int> fusions{0};
  std::atomic<int> fusionEstimates{0};
  std::atomic<int> exports{0};
  std::atomic<int> saves{0};
  std::atomic<int> resets{0};
  std::atomic<int> addressCreates{0};
  std::atomic<int> addressDeletes{0};
  std::atomic<int> balanceReads{0};
  std::atomic<int> statusReads{0};
  std::atomic<int> legacyTransfers{0};
  std::atomic<int> legacyFusionSends{0};
  std::atomic<int> legacyFusionSelects{0};
  std::atomic<int> legacyMessages{0};
  std::atomic<int> legacyResets{0};
  std::atomic<int> legacySaves{0};
  std::atomic<int> legacyBalanceReads{0};

  struct View {
    int spendKeyReads = 0;
    int viewKeyReads = 0;
    int transfers = 0;
    int delayedCreates = 0;
    int commits = 0;
    int rollbacks = 0;
    int deposits = 0;
    int withdraws = 0;
    int fusions = 0;
    int fusionEstimates = 0;
    int exports = 0;
    int saves = 0;
    int resets = 0;
    int addressCreates = 0;
    int addressDeletes = 0;
    int balanceReads = 0;
    int statusReads = 0;
    int legacyTransfers = 0;
    int legacyFusionSends = 0;
    int legacyFusionSelects = 0;
    int legacyMessages = 0;
    int legacyResets = 0;
    int legacySaves = 0;
    int legacyBalanceReads = 0;

    bool operator==(const View& o) const { return std::memcmp(this, &o, sizeof(View)) == 0; }
    bool operator!=(const View& o) const { return !(*this == o); }
  };

  View view() const {
    View out;
    out.spendKeyReads = spendKeyReads.load();
    out.viewKeyReads = viewKeyReads.load();
    out.transfers = transfers.load();
    out.delayedCreates = delayedCreates.load();
    out.commits = commits.load();
    out.rollbacks = rollbacks.load();
    out.deposits = deposits.load();
    out.withdraws = withdraws.load();
    out.fusions = fusions.load();
    out.fusionEstimates = fusionEstimates.load();
    out.exports = exports.load();
    out.saves = saves.load();
    out.resets = resets.load();
    out.addressCreates = addressCreates.load();
    out.addressDeletes = addressDeletes.load();
    out.balanceReads = balanceReads.load();
    out.statusReads = statusReads.load();
    out.legacyTransfers = legacyTransfers.load();
    out.legacyFusionSends = legacyFusionSends.load();
    out.legacyFusionSelects = legacyFusionSelects.load();
    out.legacyMessages = legacyMessages.load();
    out.legacyResets = legacyResets.load();
    out.legacySaves = legacySaves.load();
    out.legacyBalanceReads = legacyBalanceReads.load();
    return out;
  }
};

std::string countsDiff(const Counts::View& before, const Counts::View& after) {
  const int* b = reinterpret_cast<const int*>(&before);
  const int* a = reinterpret_cast<const int*>(&after);
  static const char* names[] = {
      "spendKeyReads", "viewKeyReads", "transfers", "delayedCreates", "commits", "rollbacks",
      "deposits", "withdraws", "fusions", "fusionEstimates", "exports", "saves", "resets",
      "addressCreates", "addressDeletes", "balanceReads", "statusReads", "legacyTransfers",
      "legacyFusionSends", "legacyFusionSelects", "legacyMessages", "legacyResets", "legacySaves",
      "legacyBalanceReads"};
  std::string out;
  for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
    if (a[i] != b[i]) {
      if (!out.empty()) out += ",";
      out += names[i];
      out += " ";
      out += std::to_string(b[i]);
      out += "->";
      out += std::to_string(a[i]);
    }
  }
  return out.empty() ? "unchanged" : out;
}

bool containsField(const std::string& raw, const char* field) {
  return raw.find(field) != std::string::npos;
}

bool hasAllowOrigin(const std::string& raw) {
  std::string lower = raw;
  for (char& c : lower) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return lower.find("access-control-allow-origin:") != std::string::npos;
}

crypto::Hash seededHash() {
  crypto::Hash hash;
  std::memset(&hash, 0x22, sizeof(hash));
  return hash;
}

cn::KeyPair placeholderKeyPair() {
  cn::KeyPair pair;
  std::memset(&pair, 0x11, sizeof(pair));
  return pair;
}

class RecordingNode : public cn::INode {
public:
  bool addObserver(cn::INodeObserver*) override { return true; }
  bool removeObserver(cn::INodeObserver*) override { return true; }
  void init(const Callback& callback) override { callback(std::error_code()); }
  bool shutdown() override { return true; }
  size_t getPeerCount() const override { return 1; }
  uint32_t getLastLocalBlockHeight() const override { return 10; }
  uint32_t getLastKnownBlockHeight() const override { return 10; }
  uint32_t getLocalBlockCount() const override { return 10; }
  uint32_t getKnownBlockCount() const override { return 10; }
  uint64_t getLastLocalBlockTimestamp() const override { return 0; }
  void relayTransaction(const cn::Transaction&, const Callback& callback) override { callback(std::error_code()); }
  void getRandomOutsByAmounts(std::vector<uint64_t>&&, uint64_t, std::vector<cn::COMMAND_RPC_GET_RANDOM_OUTPUTS_FOR_AMOUNTS::outs_for_amount>&, const Callback& callback) override { callback(std::error_code()); }
  void getNewBlocks(std::vector<crypto::Hash>&&, std::vector<cn::block_complete_entry>&, uint32_t&, const Callback& callback) override { callback(std::error_code()); }
  void getTransactionOutsGlobalIndices(const crypto::Hash&, std::vector<uint32_t>&, const Callback& callback) override { callback(std::error_code()); }
  void queryBlocks(std::vector<crypto::Hash>&&, uint64_t, std::vector<cn::BlockShortEntry>&, uint32_t&, const Callback& callback) override { callback(std::error_code()); }
  void getPoolSymmetricDifference(std::vector<crypto::Hash>&&, crypto::Hash, bool& isBcActual, std::vector<std::unique_ptr<cn::ITransactionReader>>&, std::vector<crypto::Hash>&, const Callback& callback) override {
    isBcActual = true;
    callback(std::error_code());
  }
  void getMultisignatureOutputByGlobalIndex(uint64_t, uint32_t, cn::MultisignatureOutput&, const Callback& callback) override { callback(std::error_code()); }
  void getTransaction(const crypto::Hash&, cn::Transaction&, const Callback& callback) override { callback(std::error_code()); }
  void getBlocks(const std::vector<uint32_t>&, std::vector<std::vector<cn::BlockDetails>>&, const Callback& callback) override { callback(std::error_code()); }
  void getBlocks(const std::vector<crypto::Hash>&, std::vector<cn::BlockDetails>&, const Callback& callback) override { callback(std::error_code()); }
  void getBlocks(uint64_t, uint64_t, uint32_t, std::vector<cn::BlockDetails>&, uint32_t& blocksNumberWithinTimestamps, const Callback& callback) override {
    blocksNumberWithinTimestamps = 0;
    callback(std::error_code());
  }
  void getTransactions(const std::vector<crypto::Hash>&, std::vector<cn::TransactionDetails>&, const Callback& callback) override { callback(std::error_code()); }
  void getTransactionsByPaymentId(const crypto::Hash&, std::vector<cn::TransactionDetails>&, const Callback& callback) override { callback(std::error_code()); }
  void getPoolTransactions(uint64_t, uint64_t, uint32_t, std::vector<cn::TransactionDetails>&, uint64_t& transactionsNumberWithinTimestamps, const Callback& callback) override {
    transactionsNumberWithinTimestamps = 0;
    callback(std::error_code());
  }
  void isSynchronized(bool& syncStatus, const Callback& callback) override {
    syncStatus = true;
    callback(std::error_code());
  }
};

class RecordingFusion : public cn::IFusionManager {
public:
  Counts* counts = nullptr;
  size_t createFusionTransaction(uint64_t, uint64_t, const std::vector<std::string>&, const std::string&) override {
    counts->fusions++;
    return 1;
  }
  bool isFusionTransaction(size_t) const override { return false; }
  EstimateResult estimate(uint64_t, const std::vector<std::string>&) const override {
    counts->fusionEstimates++;
    return EstimateResult{0, 0};
  }
};

class RecordingWallet : public cn::IWallet {
public:
  RecordingWallet(platform_system::Dispatcher& dispatcher, Counts& countsRef)
      : refreshGate(dispatcher), counts(&countsRef) {}

  Counts* counts;
  std::string lastDestination;
  std::atomic<bool> stopped{false};
  platform_system::Event refreshGate;
  std::vector<cn::IWalletObserver*> observers;

  void addObserver(cn::IWalletObserver* observer) override { observers.push_back(observer); }
  void removeObserver(cn::IWalletObserver* observer) override {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
  }

  void initialize(const std::string&, const std::string&) override {}
  void createDeposit(uint64_t, uint32_t, std::string, std::string, std::string& transactionHash) override {
    counts->deposits++;
    transactionHash = "deposit";
  }
  void withdrawDeposit(cn::DepositId, std::string& transactionHash) override {
    counts->withdraws++;
    transactionHash = "withdraw";
  }
  cn::Deposit getDeposit(size_t) const override { return cn::Deposit(); }
  void initializeWithViewKey(const std::string&, const std::string&, const crypto::SecretKey&) override {}
  void generateNewWallet(const std::string&, const std::string&) override {}
  void load(const std::string&, const std::string&, std::string&) override {}
  void load(const std::string&, const std::string&) override {}
  void shutdown() override {}
  void reset(const uint64_t) override { counts->resets++; }
  void exportWallet(const std::string&, cn::WalletSaveLevel, bool, const std::string&) override { counts->exports++; }
  void changePassword(const std::string&, const std::string&) override {}
  void save(cn::WalletSaveLevel, const std::string&) override { counts->saves++; }
  size_t getAddressCount() const override { return 1; }
  size_t getWalletDepositCount() const override { return 0; }
  std::vector<cn::DepositsInBlockInfo> getDeposits(const crypto::Hash&, size_t) const override { return {}; }
  std::vector<cn::DepositsInBlockInfo> getDeposits(uint32_t, size_t) const override { return {}; }
  std::string getAddress(size_t) const override { return std::string(); }
  cn::KeyPair getAddressSpendKey(size_t) const override {
    counts->spendKeyReads++;
    return placeholderKeyPair();
  }
  cn::KeyPair getAddressSpendKey(const std::string&) const override {
    counts->spendKeyReads++;
    return placeholderKeyPair();
  }
  cn::KeyPair getViewKey() const override {
    counts->viewKeyReads++;
    return placeholderKeyPair();
  }
  std::string createAddress() override {
    counts->addressCreates++;
    return std::string();
  }
  std::string createAddress(const crypto::SecretKey&) override {
    counts->addressCreates++;
    return std::string();
  }
  std::string createAddress(const crypto::PublicKey&) override {
    counts->addressCreates++;
    return std::string();
  }
  std::vector<std::string> createAddressList(const std::vector<crypto::SecretKey>&, bool) override { return {}; }
  void deleteAddress(const std::string&) override { counts->addressDeletes++; }
  uint64_t getActualBalance() const override {
    counts->balanceReads++;
    return 0;
  }
  uint64_t getActualBalance(const std::string&) const override {
    counts->balanceReads++;
    return 0;
  }
  uint64_t getPendingBalance() const override { return 0; }
  uint64_t getPendingBalance(const std::string&) const override { return 0; }
  uint64_t getDustBalance() const override { return 0; }
  uint64_t getDustBalance(const std::string&) const override { return 0; }
  uint64_t getLockedDepositBalance() const override { return 0; }
  uint64_t getLockedDepositBalance(const std::string&) const override { return 0; }
  uint64_t getUnlockedDepositBalance() const override { return 0; }
  uint64_t getUnlockedDepositBalance(const std::string&) const override { return 0; }
  size_t getTransactionCount() const override { return 1; }
  cn::WalletTransaction getTransaction(size_t) const override {
    cn::WalletTransaction tx{};
    tx.hash = seededHash();
    return tx;
  }
  size_t getTransactionTransferCount(size_t) const override { return 0; }
  cn::WalletTransfer getTransactionTransfer(size_t, size_t) const override { return cn::WalletTransfer(); }
  cn::WalletTransactionWithTransfers getTransaction(const crypto::Hash&) const override {
    cn::WalletTransactionWithTransfers item;
    item.transaction.hash = seededHash();
    return item;
  }
  std::vector<cn::TransactionsInBlockInfo> getTransactions(const crypto::Hash&, size_t) const override { return {}; }
  std::vector<cn::TransactionsInBlockInfo> getTransactions(uint32_t, size_t) const override { return {}; }
  std::vector<crypto::Hash> getBlockHashes(uint32_t, size_t) const override { return {seededHash()}; }
  uint32_t getBlockCount() const override {
    counts->statusReads++;
    return 1;
  }
  std::vector<cn::WalletTransactionWithTransfers> getUnconfirmedTransactions() const override { return {}; }
  std::vector<size_t> getDelayedTransactionIds() const override { return {}; }
  size_t transfer(const cn::TransactionParameters& sending, crypto::SecretKey& transactionSK) override {
    counts->transfers++;
    if (!sending.destinations.empty()) {
      lastDestination = sending.destinations[0].address;
    }
    std::memset(&transactionSK, 0x55, sizeof(transactionSK));
    return 1;
  }
  size_t makeTransaction(const cn::TransactionParameters& sending) override {
    counts->delayedCreates++;
    if (!sending.destinations.empty()) {
      lastDestination = sending.destinations[0].address;
    }
    return 1;
  }
  void commitTransaction(size_t) override { counts->commits++; }
  void rollbackUncommitedTransaction(size_t) override { counts->rollbacks++; }
  std::vector<cn::TransactionOutputInformation> getUnspentOutputs() override { return {}; }
  size_t getUnspentOutputsCount() override { return 0; }
  std::string getReserveProof(const std::string&, const uint64_t&, const std::string&) override { return std::string(); }
  bool getTxProof(const crypto::Hash&, const cn::AccountPublicAddress&, const crypto::SecretKey&, std::string&) override { return false; }
  crypto::SecretKey getTransactionDeterministicSecretKey(crypto::Hash&) const override { return crypto::SecretKey(); }
  size_t createOptimizationTransaction(const std::string&) override { return 0; }
  std::vector<cn::PaymentIdTransactions> getTransactionsByPaymentIds(const std::vector<crypto::Hash>&) override { return {}; }
  void start() override { stopped.store(false); }
  void stop() override {
    stopped.store(true);
    refreshGate.set();
  }
  cn::WalletEvent getEvent() override {
    refreshGate.wait();
    refreshGate.clear();
    throw std::system_error(std::make_error_code(std::errc::interrupted), "refresh stopped");
  }
};

class RecordingLegacyWallet : public cn::IWalletLegacy {
public:
  explicit RecordingLegacyWallet(Counts& countsRef) : counts(&countsRef) {}
  Counts* counts;
  std::string lastDestination;
  std::vector<cn::IWalletLegacyObserver*> observers;

  void addObserver(cn::IWalletLegacyObserver* observer) override { observers.push_back(observer); }
  void removeObserver(cn::IWalletLegacyObserver* observer) override {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
  }
  void initAndGenerate(const std::string&) override {}
  void initAndLoad(std::istream&, const std::string&) override {}
  void initWithKeys(const cn::AccountKeys&, const std::string&) override {}
  void shutdown() override {}
  void reset() override { counts->legacyResets++; }
  bool checkWalletPassword(std::istream&, const std::string&) override { return true; }
  void save(std::ostream&, bool, bool) override {
    counts->legacySaves++;
    auto copy = observers;
    for (auto* observer : copy) {
      observer->saveCompleted(std::error_code());
    }
  }
  std::error_code changePassword(const std::string&, const std::string&) override { return std::error_code(); }
  std::string getAddress() override { return std::string(); }
  uint64_t actualBalance() override {
    counts->legacyBalanceReads++;
    return 5;
  }
  uint64_t dustBalance() override { return 0; }
  uint64_t pendingBalance() override { return 0; }
  uint64_t actualDepositBalance() override { return 0; }
  uint64_t actualInvestmentBalance() override { return 0; }
  uint64_t getWalletMaximum() override { return 0; }
  uint64_t pendingDepositBalance() override { return 0; }
  uint64_t pendingInvestmentBalance() override { return 0; }
  size_t getTransactionCount() override {
    counts->legacyMessages++;
    return 1;
  }
  size_t getTransferCount() override { return 0; }
  size_t getDepositCount() override { return 0; }
  size_t getNumUnlockedOutputs() override { return 0; }
  std::vector<cn::TransactionOutputInformation> getUnspentOutputs() override { return {}; }
  cn::TransactionId findTransactionByTransferId(cn::TransferId) override { return 0; }
  void getAccountKeys(cn::AccountKeys& keys) override { keys = cn::AccountKeys(); }
  bool getTransaction(cn::TransactionId, cn::WalletLegacyTransaction& transaction) override {
    transaction = cn::WalletLegacyTransaction();
    transaction.hash = seededHash();
    transaction.messages.push_back(kMessageMarker);
    return true;
  }
  bool getTransfer(cn::TransferId, cn::WalletLegacyTransfer&) override { return false; }
  bool getDeposit(cn::DepositId, cn::Deposit&) override { return false; }
  std::vector<cn::Payments> getTransactionsByPaymentIds(const std::vector<cn::PaymentId>&) const override { return {}; }
  bool getTxProof(crypto::Hash&, cn::AccountPublicAddress&, crypto::SecretKey&, std::string&) override { return false; }
  std::string getReserveProof(const uint64_t&, const std::string&) override { return std::string(); }
  crypto::SecretKey getTxKey(crypto::Hash&) override { return crypto::SecretKey(); }
  bool get_tx_key(crypto::Hash&, crypto::SecretKey&) override { return false; }
  cn::TransactionId sendTransaction(crypto::SecretKey& transactionSK, const cn::WalletLegacyTransfer& transfer, uint64_t, const std::string&, uint64_t, uint64_t, const std::vector<cn::TransactionMessage>&, uint64_t) override {
    std::vector<cn::WalletLegacyTransfer> transfers{transfer};
    return sendTransaction(transactionSK, transfers, 0, std::string(), 0, 0, {}, 0);
  }
  cn::TransactionId sendTransaction(crypto::SecretKey& transactionSK, std::vector<cn::WalletLegacyTransfer>& transfers, uint64_t, const std::string&, uint64_t, uint64_t, const std::vector<cn::TransactionMessage>&, uint64_t) override {
    counts->legacyTransfers++;
    if (!transfers.empty()) {
      lastDestination = transfers[0].address;
    }
    std::memset(&transactionSK, 0x55, sizeof(transactionSK));
    const cn::TransactionId id = 1;
    auto copy = observers;
    for (auto* observer : copy) {
      observer->sendTransactionCompleted(id, std::error_code());
    }
    return id;
  }
  size_t estimateFusion(const uint64_t&) override { return 0; }
  std::list<cn::TransactionOutputInformation> selectFusionTransfersToSend(uint64_t, size_t, size_t maxInputCount) override {
    counts->legacyFusionSelects++;
    std::list<cn::TransactionOutputInformation> inputs;
    cn::TransactionOutputInformation info{};
    for (size_t i = 0; i < maxInputCount; ++i) {
      inputs.push_back(info);
    }
    return inputs;
  }
  cn::TransactionId sendFusionTransaction(const std::list<cn::TransactionOutputInformation>&, uint64_t, const std::string&, uint64_t, uint64_t) override {
    counts->legacyFusionSends++;
    const cn::TransactionId id = 2;
    auto copy = observers;
    for (auto* observer : copy) {
      observer->sendTransactionCompleted(id, std::error_code());
    }
    return id;
  }
  cn::TransactionId deposit(uint32_t, uint64_t, uint64_t, uint64_t) override { return 0; }
  cn::TransactionId withdrawDeposit(const cn::DepositId&, uint64_t) override { return 0; }
  cn::TransactionId withdrawDeposits(const std::vector<cn::DepositId>&, uint64_t) override { return 0; }
  std::error_code cancelTransaction(size_t) override { return std::error_code(); }
  cn::Deposit get_deposit(cn::DepositId) override { return cn::Deposit(); }
};

struct HttpResult {
  bool ok = false;
  int status = 0;
  std::string raw;
  std::string error;
};

HttpResult httpPost(uint16_t port, const std::string& contentType, const std::string& body, const std::map<std::string, std::string>& extraHeaders) {
  HttpResult result;
  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    result.error = "socket";
    return result;
  }
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
    result.error = "connect";
    ::close(fd);
    return result;
  }

  std::string request = "POST /json_rpc HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: " + contentType +
                        "\r\nContent-Length: " + std::to_string(body.size()) +
                        "\r\nConnection: close\r\nOrigin: https://evil.example\r\n";
  for (const auto& header : extraHeaders) {
    request += header.first;
    request += ": ";
    request += header.second;
    request += "\r\n";
  }
  request += "\r\n";
  request += body;

  size_t sent = 0;
  while (sent < request.size()) {
    ssize_t n = ::send(fd, request.data() + sent, request.size() - sent, MSG_NOSIGNAL);
    if (n <= 0) {
      result.error = "send";
      ::close(fd);
      return result;
    }
    sent += static_cast<size_t>(n);
  }
  ::shutdown(fd, SHUT_WR);

  std::string raw;
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
  while (std::chrono::steady_clock::now() < deadline) {
    pollfd pfd{};
    pfd.fd = fd;
    pfd.events = POLLIN;
    int pr = ::poll(&pfd, 1, 200);
    if (pr < 0) {
      break;
    }
    if (pr == 0) {
      continue;
    }
    char buf[4096];
    ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
    if (n <= 0) {
      break;
    }
    raw.append(buf, buf + n);
    auto headerEnd = raw.find("\r\n\r\n");
    if (headerEnd != std::string::npos) {
      auto lenPos = raw.find("Content-Length:");
      if (lenPos == std::string::npos) {
        lenPos = raw.find("content-length:");
      }
      if (lenPos != std::string::npos && lenPos < headerEnd) {
        size_t len = static_cast<size_t>(std::strtoul(raw.c_str() + lenPos + 15, nullptr, 10));
        if (raw.size() >= headerEnd + 4 + len) {
          break;
        }
      }
    }
  }
  ::close(fd);
  if (raw.empty()) {
    result.error = "empty response";
    return result;
  }
  result.ok = true;
  result.raw = raw;
  if (raw.size() >= 12 && raw.compare(0, 9, "HTTP/1.1 ") == 0) {
    result.status = std::atoi(raw.c_str() + 9);
  }
  return result;
}

std::string rpcBody(const std::string& method, const std::string& paramsJson) {
  return std::string("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"") + method + "\",\"params\":" + paramsJson + "}";
}

std::map<std::string, std::string> requestedWith() {
  return {{"X-Requested-With", "XMLHttpRequest"}};
}

std::map<std::string, std::string> basicAuth() {
  std::string token = tools::base_64::encode(std::string(kRpcUser) + ":" + kRpcPassword);
  return {{"Authorization", std::string("Basic ") + token}};
}

struct PaymentControl {
  platform_system::Dispatcher* dispatcher = nullptr;
  platform_system::Event* stop = nullptr;
  Counts* counts = nullptr;
  std::string* lastDestination = nullptr;
  std::atomic<bool> failed{false};
  std::string error;
  uint16_t port = 0;
};

void paymentThread(PaymentControl* control, std::string user, std::string password, const cn::Currency* currency, std::string address, bool initService) {
  try {
    platform_system::Dispatcher dispatcher;
    platform_system::Event stop(dispatcher);
    Counts counts;
    RecordingNode node;
    RecordingWallet wallet(dispatcher, counts);
    RecordingFusion fusion;
    fusion.counts = &counts;
    control->dispatcher = &dispatcher;
    control->stop = &stop;
    control->counts = &counts;
    control->lastDestination = &wallet.lastDestination;

    payment_service::WalletConfiguration conf;
    conf.walletFile = "/tmp/conceal-wallet-rpc-cors-container";
    conf.walletPassword = "placeholder-container";
    logging::LoggerManager log;
    payment_service::WalletService service(*currency, dispatcher, node, wallet, fusion, conf, log, false);
    if (initService) {
      service.init();
    }
    payment_service::PaymentServiceJsonRpcServer rpc(dispatcher, stop, service, log);
    rpc.start("127.0.0.1", control->port, user, password);
    control->dispatcher = nullptr;
    control->stop = nullptr;
  } catch (const std::exception& ex) {
    control->error = ex.what();
    control->failed.store(true);
  }
}

struct LegacyControl {
  tools::wallet_rpc_server* rpc = nullptr;
  Counts* counts = nullptr;
  std::string* lastDestination = nullptr;
  std::atomic<bool> failed{false};
  std::string error;
  uint16_t port = 0;
  std::string walletFile;
};

void legacyThread(LegacyControl* control, std::string user, std::string password, const cn::Currency* currency) {
  try {
    platform_system::Dispatcher dispatcher;
    Counts counts;
    RecordingNode node;
    RecordingLegacyWallet wallet(counts);
    control->counts = &counts;
    control->lastDestination = &wallet.lastDestination;
    logging::LoggerManager log;
    tools::wallet_rpc_server rpc(dispatcher, log, wallet, node, const_cast<cn::Currency&>(*currency), control->walletFile);
    boost::program_options::options_description desc;
    tools::wallet_rpc_server::init_options(desc);
    std::vector<std::string> argv = {
        "--rpc-bind-ip", "127.0.0.1",
        "--rpc-bind-port", std::to_string(control->port),
        "--rpc-user", user,
        "--rpc-password", password};
    boost::program_options::variables_map vm;
    boost::program_options::store(boost::program_options::command_line_parser(argv).options(desc).run(), vm);
    boost::program_options::notify(vm);
    if (!rpc.init(vm)) {
      throw std::runtime_error("wallet rpc init failed");
    }
    control->rpc = &rpc;
    rpc.run();
    control->rpc = nullptr;
  } catch (const std::exception& ex) {
    control->error = ex.what();
    control->failed.store(true);
  }
}

bool waitUntilReady(std::atomic<bool>& failed, uint16_t port) {
  for (int i = 0; i < 50; ++i) {
    if (failed.load()) {
      return false;
    }
    HttpResult probe = httpPost(port, "text/plain", rpcBody("getStatus", "{}"), {});
    if (probe.ok || probe.error != "connect") {
      return probe.ok || probe.error != "connect";
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  return !failed.load();
}

class PaymentServer {
public:
  PaymentServer(const cn::Currency& currency, uint16_t port, const std::string& user, const std::string& password)
      : currency(currency) {
    control.port = port;
    worker = std::thread(paymentThread, &control, user, password, &currency, std::string(), true);
    if (!waitUntilReady(control.failed, port)) {
      std::cerr << "payment server did not accept connections: " << control.error << "\n";
    }
  }
  ~PaymentServer() { stop(); }
  Counts* counts() { return control.counts; }
  std::string* destination() { return control.lastDestination; }
  uint16_t port() const { return control.port; }
  void stop() {
    if (!worker.joinable()) {
      return;
    }
    if (control.dispatcher != nullptr && control.stop != nullptr) {
      platform_system::Dispatcher* dispatcher = control.dispatcher;
      platform_system::Event* event = control.stop;
      dispatcher->remoteSpawn([event] { event->set(); });
    }
    worker.join();
  }

private:
  const cn::Currency& currency;
  PaymentControl control;
  std::thread worker;
};

class LegacyServer {
public:
  LegacyServer(const cn::Currency& currency, uint16_t port, const std::string& user, const std::string& password, const std::string& walletFile)
      : currency(currency) {
    control.port = port;
    control.walletFile = walletFile;
    worker = std::thread(legacyThread, &control, user, password, &currency);
    if (!waitUntilReady(control.failed, port)) {
      std::cerr << "legacy wallet rpc did not accept connections: " << control.error << "\n";
    }
  }
  ~LegacyServer() { stop(); }
  Counts* counts() { return control.counts; }
  std::string* destination() { return control.lastDestination; }
  uint16_t port() const { return control.port; }
  void stop() {
    if (!worker.joinable()) {
      return;
    }
    if (control.rpc != nullptr) {
      control.rpc->send_stop_signal();
    }
    worker.join();
  }

private:
  const cn::Currency& currency;
  LegacyControl control;
  std::thread worker;
};

std::string detail(const HttpResult& result, const Counts::View& before, const Counts::View& after) {
  std::string text = "status=" + std::to_string(result.status);
  text += " cors=";
  text += hasAllowOrigin(result.raw) ? "1" : "0";
  text += " connected=";
  text += result.ok ? "1" : "0";
  if (!result.ok) {
    text += " error=";
    text += result.error;
  }
  text += " counts=";
  text += countsDiff(before, after);
  text += " privateSpendKeyField=";
  text += containsField(result.raw, "privateSpendKey") ? "1" : "0";
  text += " privateViewKeyField=";
  text += containsField(result.raw, "privateViewKey") ? "1" : "0";
  text += " transactionSecretKeyField=";
  text += containsField(result.raw, "transactionSecretKey") ? "1" : "0";
  text += " txSecretKeyField=";
  text += containsField(result.raw, "tx_secret_key") ? "1" : "0";
  text += " messageMarker=";
  text += containsField(result.raw, kMessageMarker) ? "1" : "0";
  return text;
}

void expectBlocked(const std::string& name, const HttpResult& result, const Counts::View& before, const Counts::View& after) {
  bool secretField = containsField(result.raw, "privateSpendKey") || containsField(result.raw, "privateViewKey") ||
                     containsField(result.raw, "transactionSecretKey") || containsField(result.raw, "tx_secret_key") ||
                     containsField(result.raw, kMessageMarker);
  if (!result.ok || hasAllowOrigin(result.raw) || before != after || secretField) {
    fail(name, detail(result, before, after));
  } else {
    pass(name);
  }
}

void expectAllowed(const std::string& name, const HttpResult& result, const Counts::View& before, const Counts::View& after, int beforeValue, int afterValue, const char* field) {
  if (!result.ok || result.status != 200 || hasAllowOrigin(result.raw) || afterValue != beforeValue + 1 || !containsField(result.raw, field)) {
    fail(name, detail(result, before, after));
  } else {
    pass(name);
  }
}

}  // namespace

int main() {
  logging::LoggerManager log;
  cn::Currency currency = cn::CurrencyBuilder(log).currency();
  cn::AccountBase walletAccount;
  cn::AccountBase attackerAccount;
  walletAccount.generate();
  attackerAccount.generate();
  const std::string walletAddress = currency.accountAddressAsString(walletAccount);
  const std::string attackerAddress = currency.accountAddressAsString(attackerAccount);
  const std::string spendParams = std::string("{\"address\":\"") + walletAddress + "\"}";
  const std::string transferParams = std::string("{\"transfers\":[{\"address\":\"") + attackerAddress +
                                     "\",\"amount\":1,\"message\":\"\"}],\"fee\":1000,\"anonymity\":0,\"extra\":\"\"}";
  const std::string delayedParams = transferParams;
  const std::string hashHex = common::podToHex(seededHash());
  const std::string hashParams = std::string("{\"transactionHash\":\"") + hashHex + "\"}";
  const uint64_t depositAmount = currency.depositMinAmount();
  const uint64_t depositTerm = currency.depositMinTermV3();
  const std::string depositParams = std::string("{\"amount\":") + std::to_string(depositAmount) + ",\"term\":" +
                                    std::to_string(depositTerm) + ",\"sourceAddress\":\"" + walletAddress + "\"}";
  const std::string sendDepositParams = std::string("{\"amount\":") + std::to_string(depositAmount) + ",\"term\":" +
                                        std::to_string(depositTerm) + ",\"sourceAddress\":\"" + walletAddress +
                                        "\",\"destinationAddress\":\"" + attackerAddress + "\"}";
  const uint64_t fusionThreshold = currency.defaultDustThreshold() + 1;
  const std::string legacyTransferParams = std::string("{\"destinations\":[{\"amount\":1,\"address\":\"") + attackerAddress +
                                           "\",\"message\":\"\"}],\"fee\":1000,\"mixin\":0,\"unlock_time\":0,\"payment_id\":\"\",\"messages\":[],\"ttl\":0}";
  const std::string legacyFusionParams = std::string("{\"mixin\":0,\"threshold\":") + std::to_string(fusionThreshold) + ",\"unlock_time\":0}";

  ::unlink(kStorePath);
  const uint16_t basePort = static_cast<uint16_t>(25000 + (::getpid() % 15000));

  {
    PaymentServer server(currency, basePort, "", "");
    auto post = [&](const std::string& type, const std::string& method, const std::string& params, const std::map<std::string, std::string>& headers) {
      return httpPost(server.port(), type, rpcBody(method, params), headers);
    };
    auto blocked = [&](const std::string& name, const std::string& type, const std::string& method, const std::string& params) {
      auto before = server.counts()->view();
      HttpResult result = post(type, method, params, {});
      expectBlocked(name, result, before, server.counts()->view());
    };

    blocked("payment_text_plain_getSpendKeys_blocked", "text/plain", "getSpendKeys", spendParams);
    blocked("payment_text_plain_getViewKey_blocked", "text/plain", "getViewKey", "{}");
    blocked("payment_text_plain_sendTransaction_blocked", "text/plain", "sendTransaction", transferParams);
    blocked("payment_form_sendTransaction_blocked", "application/x-www-form-urlencoded", "sendTransaction", transferParams);
    blocked("payment_json_without_nonsimple_header_sendTransaction_blocked", "application/json", "sendTransaction", transferParams);
    blocked("payment_text_plain_createDelayedTransaction_blocked", "text/plain", "createDelayedTransaction", delayedParams);
    blocked("payment_text_plain_sendDelayedTransaction_blocked", "text/plain", "sendDelayedTransaction", hashParams);
    blocked("payment_text_plain_deleteDelayedTransaction_blocked", "text/plain", "deleteDelayedTransaction", hashParams);
    blocked("payment_text_plain_createDeposit_blocked", "text/plain", "createDeposit", depositParams);
    blocked("payment_text_plain_sendDeposit_blocked", "text/plain", "sendDeposit", sendDepositParams);
    blocked("payment_text_plain_withdrawDeposit_blocked", "text/plain", "withdrawDeposit", "{\"depositId\":1}");
    blocked("payment_text_plain_sendFusionTransaction_blocked", "text/plain", "sendFusionTransaction", "{\"threshold\":1,\"anonymity\":0}");
    blocked("payment_text_plain_exportWallet_blocked", "text/plain", "exportWallet", "{\"exportFilename\":\"export-marker.wallet\"}");
    blocked("payment_text_plain_exportWalletKeys_blocked", "text/plain", "exportWalletKeys", "{\"exportFilename\":\"export-keys-marker.wallet\"}");
    blocked("payment_text_plain_createAddress_blocked", "text/plain", "createAddress", "{}");
    blocked("payment_text_plain_deleteAddress_blocked", "text/plain", "deleteAddress", spendParams);
    blocked("payment_text_plain_getBalance_blocked", "text/plain", "getBalance", spendParams);
    blocked("payment_text_plain_getStatus_blocked", "text/plain", "getStatus", "{}");
    blocked("payment_text_plain_estimateFusion_blocked", "text/plain", "estimateFusion", "{\"threshold\":1}");
    blocked("payment_text_plain_reset_blocked", "text/plain", "reset", "{\"scanHeight\":1}");

    {
      auto before = server.counts()->view();
      HttpResult result = post("application/json", "getSpendKeys", spendParams, requestedWith());
      expectAllowed("payment_json_with_nonsimple_header_getSpendKeys_allowed", result, before, server.counts()->view(), before.spendKeyReads, server.counts()->spendKeyReads, "privateSpendKey");
    }
    {
      auto before = server.counts()->view();
      HttpResult result = post("application/json", "sendTransaction", transferParams, requestedWith());
      bool destinationOk = server.destination() != nullptr && *server.destination() == attackerAddress;
      expectAllowed("payment_json_with_nonsimple_header_sendTransaction_allowed", result, before, server.counts()->view(), before.transfers, server.counts()->transfers, "transactionHash");
      if (!destinationOk) {
        fail("payment_json_with_nonsimple_header_sendTransaction_allowed", "spend destination was not the requested address");
      }
    }
    {
      auto before = server.counts()->view();
      HttpResult result = post("text/plain", "getSpendKeys", spendParams, requestedWith());
      expectBlocked("payment_text_plain_with_nonsimple_header_still_blocked", result, before, server.counts()->view());
    }
  }

  {
    PaymentServer server(currency, static_cast<uint16_t>(basePort + 1), kRpcUser, kRpcPassword);
    auto post = [&](const std::string& type, const std::string& method, const std::string& params, const std::map<std::string, std::string>& headers) {
      return httpPost(server.port(), type, rpcBody(method, params), headers);
    };
    {
      auto before = server.counts()->view();
      HttpResult result = post("text/plain", "getSpendKeys", spendParams, {});
      expectBlocked("payment_password_text_plain_blocked", result, before, server.counts()->view());
    }
    {
      auto before = server.counts()->view();
      auto headers = basicAuth();
      HttpResult result = post("text/plain", "getSpendKeys", spendParams, headers);
      expectBlocked("payment_password_text_plain_with_auth_blocked", result, before, server.counts()->view());
    }
    {
      auto before = server.counts()->view();
      auto headers = basicAuth();
      headers["Authorization"] = "Basic placeholder-wrong";
      HttpResult result = post("application/json", "getSpendKeys", spendParams, headers);
      expectBlocked("payment_password_wrong_blocked", result, before, server.counts()->view());
    }
    {
      auto before = server.counts()->view();
      HttpResult result = post("application/json", "getViewKey", "{}", basicAuth());
      expectAllowed("payment_password_json_getViewKey_allowed", result, before, server.counts()->view(), before.viewKeyReads, server.counts()->viewKeyReads, "privateViewKey");
    }
  }

  {
    LegacyServer server(currency, static_cast<uint16_t>(basePort + 2), "", "", kStorePath);
    auto post = [&](const std::string& type, const std::string& method, const std::string& params, const std::map<std::string, std::string>& headers) {
      return httpPost(server.port(), type, rpcBody(method, params), headers);
    };
    auto blocked = [&](const std::string& name, const std::string& type, const std::string& method, const std::string& params) {
      auto before = server.counts()->view();
      HttpResult result = post(type, method, params, {});
      expectBlocked(name, result, before, server.counts()->view());
    };
    blocked("legacy_text_plain_transfer_blocked", "text/plain", "transfer", legacyTransferParams);
    blocked("legacy_text_plain_optimize_blocked", "text/plain", "optimize", "{}");
    blocked("legacy_text_plain_send_fusion_blocked", "text/plain", "send_fusion", legacyFusionParams);
    blocked("legacy_text_plain_reset_blocked", "text/plain", "reset", "{}");
    blocked("legacy_text_plain_get_messages_blocked", "text/plain", "get_messages", "{\"first_tx_id\":0,\"tx_limit\":1}");
    blocked("legacy_text_plain_getbalance_blocked", "text/plain", "getbalance", "{}");
    blocked("legacy_json_without_nonsimple_header_transfer_blocked", "application/json", "transfer", legacyTransferParams);
    {
      auto before = server.counts()->view();
      bool existed = ::access(kStorePath, F_OK) == 0;
      HttpResult result = post("text/plain", "store", "{}", {});
      bool created = !existed && ::access(kStorePath, F_OK) == 0;
      expectBlocked("legacy_text_plain_store_blocked", result, before, server.counts()->view());
      if (created) {
        fail("legacy_text_plain_store_blocked", "store created a wallet file before refusal");
      }
      ::unlink(kStorePath);
    }
    {
      auto before = server.counts()->view();
      HttpResult result = post("application/json", "getbalance", "{}", requestedWith());
      expectAllowed("legacy_json_with_nonsimple_header_getbalance_allowed", result, before, server.counts()->view(), before.legacyBalanceReads, server.counts()->legacyBalanceReads, "available_balance");
    }
    {
      auto before = server.counts()->view();
      HttpResult result = post("application/json", "transfer", legacyTransferParams, requestedWith());
      bool destinationOk = server.destination() != nullptr && *server.destination() == attackerAddress;
      expectAllowed("legacy_json_with_nonsimple_header_transfer_allowed", result, before, server.counts()->view(), before.legacyTransfers, server.counts()->legacyTransfers, "tx_hash");
      if (!destinationOk) {
        fail("legacy_json_with_nonsimple_header_transfer_allowed", "transfer destination was not the requested address");
      }
    }
  }

  {
    LegacyServer server(currency, static_cast<uint16_t>(basePort + 3), kRpcUser, kRpcPassword, kStorePath);
    auto before = server.counts()->view();
    HttpResult blockedResult = httpPost(server.port(), "text/plain", rpcBody("transfer", legacyTransferParams), {});
    expectBlocked("legacy_password_text_plain_transfer_blocked", blockedResult, before, server.counts()->view());
    before = server.counts()->view();
    HttpResult allowedResult = httpPost(server.port(), "application/json", rpcBody("transfer", legacyTransferParams), basicAuth());
    bool destinationOk = server.destination() != nullptr && *server.destination() == attackerAddress;
    expectAllowed("legacy_password_json_transfer_allowed", allowedResult, before, server.counts()->view(), before.legacyTransfers, server.counts()->legacyTransfers, "tx_hash");
    if (!destinationOk) {
      fail("legacy_password_json_transfer_allowed", "transfer destination was not the requested address");
    }
  }

  ::unlink(kStorePath);
  if (g_failures != 0) {
    std::cerr << g_failures << " failure(s)\n";
    return 1;
  }
  std::cout << "all wallet rpc cors tests passed\n";
  return 0;
}
