// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

// Spec for the wallet-export path check. These tests fail while exportWallet
// and exportWalletKeys accept a caller-supplied name that resolves outside the
// wallet directory. They pass once that name is rejected before any file is
// created, replaced, or removed.

#include "gtest/gtest.h"

#include <fstream>
#include <functional>
#include <queue>
#include <string>
#include <system_error>

#include <poll.h>
#include <sys/inotify.h>
#include <unistd.h>

#include <boost/filesystem.hpp>

#include "Common/FileMappedVector.h"
#include "CryptoNoteCore/Currency.h"
#include "INodeStubs.h"
#include "Logging/ConsoleLogger.h"
#include "PaymentGate/PaymentServiceJsonRpcServer.h"
#include "PaymentGate/WalletService.h"
#include "Wallet/IFusionManager.h"
#include "Wallet/WalletIndices.h"
#include <IWallet.h>
#include <System/Dispatcher.h>
#include <System/Event.h>

using namespace cn;
using namespace payment_service;

namespace {

const char kSentinel[] = "sentinel-not-a-wallet";

std::string readFile(const boost::filesystem::path &path)
{
  std::ifstream in(path.string(), std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void writeFile(const boost::filesystem::path &path, const std::string &bytes)
{
  std::ofstream out(path.string(), std::ios::binary | std::ios::trunc);
  ASSERT_TRUE(out.good()) << path.string();
  out << bytes;
  ASSERT_TRUE(out.good()) << path.string();
}

// Records creates, deletes, and writes in one directory so a check that still
// opens the destination (then unlinks it) fails the test.
class DirectoryWatch
{
public:
  explicit DirectoryWatch(const boost::filesystem::path &directory)
  {
    fd = ::inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (fd < 0)
    {
      throw std::system_error(errno, std::generic_category(), "inotify_init1");
    }
    wd = ::inotify_add_watch(fd, directory.c_str(),
                             IN_CREATE | IN_DELETE | IN_MODIFY | IN_MOVED_FROM | IN_MOVED_TO | IN_ATTRIB | IN_CLOSE_WRITE);
    if (wd < 0)
    {
      int err = errno;
      ::close(fd);
      fd = -1;
      throw std::system_error(err, std::generic_category(), "inotify_add_watch");
    }
  }

  ~DirectoryWatch()
  {
    if (fd >= 0)
    {
      ::close(fd);
    }
  }

  DirectoryWatch(const DirectoryWatch &) = delete;
  DirectoryWatch &operator=(const DirectoryWatch &) = delete;

  bool consumedEvent()
  {
    pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    int ready = ::poll(&pfd, 1, 0);
    if (ready <= 0)
    {
      return false;
    }
    alignas(inotify_event) char buffer[4096];
    ssize_t n = ::read(fd, buffer, sizeof(buffer));
    return n > 0;
  }

private:
  int fd = -1;
  int wd = -1;
};

// Opens the export path the same way WalletGreen::exportWallet does
// (src/Wallet/WalletGreen.cpp, ContainerStorage CREATE). FileMappedVector CREATE
// calls MemoryMappedFile::create with overwrite=false (O_CREAT|O_EXCL) after
// its .bak side effects. The path string is the one WalletService already built.
struct ExportingWalletStub : public cn::IWallet, public cn::IFusionManager
{
  explicit ExportingWalletStub(platform_system::Dispatcher &dispatcher) : m_eventOccurred(dispatcher) {}

  void initialize(const std::string &, const std::string &) override {}
  void initializeWithViewKey(const std::string &, const std::string &, const crypto::SecretKey &) override {}
  void generateNewWallet(const std::string &, const std::string &) override {}
  void load(const std::string &, const std::string &) override {}
  void shutdown() override {}
  void changePassword(const std::string &, const std::string &) override {}
  void save(WalletSaveLevel = WalletSaveLevel::SAVE_ALL, const std::string & = "") override {}

  size_t getAddressCount() const override { return 0; }
  std::string getAddress(size_t) const override { return ""; }
  KeyPair getAddressSpendKey(size_t) const override { return KeyPair(); }
  KeyPair getAddressSpendKey(const std::string &) const override { return KeyPair(); }
  KeyPair getViewKey() const override { return KeyPair(); }
  std::string createAddress() override { return ""; }
  std::string createAddress(const crypto::SecretKey &) override { return ""; }
  std::string createAddress(const crypto::PublicKey &) override { return ""; }
  void deleteAddress(const std::string &) override {}

  uint64_t getActualBalance() const override { return 0; }
  uint64_t getActualBalance(const std::string &) const override { return 0; }
  uint64_t getPendingBalance() const override { return 0; }
  uint64_t getPendingBalance(const std::string &) const override { return 0; }
  uint64_t getDustBalance() const override { return 0; }
  uint64_t getDustBalance(const std::string &) const override { return 0; }

  size_t getTransactionCount() const override { return 0; }
  WalletTransaction getTransaction(size_t) const override { return WalletTransaction(); }
  size_t getTransactionTransferCount(size_t) const override { return 0; }
  WalletTransfer getTransactionTransfer(size_t, size_t) const override { return WalletTransfer(); }
  WalletTransactionWithTransfers getTransaction(const crypto::Hash &) const override { return WalletTransactionWithTransfers(); }
  std::vector<TransactionsInBlockInfo> getTransactions(const crypto::Hash &, size_t) const override { return {}; }
  std::vector<TransactionsInBlockInfo> getTransactions(uint32_t, size_t) const override { return {}; }
  std::vector<crypto::Hash> getBlockHashes(uint32_t, size_t) const override { return {}; }
  uint32_t getBlockCount() const override { return 0; }
  std::vector<WalletTransactionWithTransfers> getUnconfirmedTransactions() const override { return {}; }
  std::vector<size_t> getDelayedTransactionIds() const override { return {}; }
  size_t transfer(const TransactionParameters &, crypto::SecretKey &) override { return 0; }
  size_t makeTransaction(const TransactionParameters &) override { return 0; }
  void commitTransaction(size_t) override {}
  void rollbackUncommitedTransaction(size_t) override {}
  std::vector<TransactionOutputInformation> getUnspentOutputs() override { return {}; }
  size_t getUnspentOutputsCount() override { return 0; }
  std::string getReserveProof(const std::string &, const uint64_t &, const std::string &) override { return ""; }
  bool getTxProof(const crypto::Hash &, const cn::AccountPublicAddress &, const crypto::SecretKey &, std::string &) override { return true; }
  crypto::SecretKey getTransactionDeterministicSecretKey(crypto::Hash &) const override { return cn::NULL_SECRET_KEY; }
  size_t createOptimizationTransaction(const std::string &) override { return 0; }
  std::vector<PaymentIdTransactions> getTransactionsByPaymentIds(const std::vector<crypto::Hash> &) override { return {}; }
  void addObserver(IWalletObserver *) override {}
  void removeObserver(IWalletObserver *) override {}
  void start() override { m_stopped = false; }
  void stop() override
  {
    m_stopped = true;
    m_eventOccurred.set();
  }
  void createDeposit(uint64_t, uint32_t, std::string, std::string, std::string &) override {}
  void withdrawDeposit(DepositId, std::string &) override {}
  Deposit getDeposit(size_t) const override { return Deposit(); }
  void load(const std::string &, const std::string &, std::string &) override {}
  void reset(const uint64_t) override {}
  void exportWallet(const std::string &path, WalletSaveLevel, bool = true, const std::string & = "") override
  {
    common::FileMappedVector<cn::EncryptedWalletRecord> storage(path, common::FileMappedVectorOpenMode::CREATE, 0);
    (void)storage;
  }
  size_t getWalletDepositCount() const override { return 0; }
  std::vector<DepositsInBlockInfo> getDeposits(const crypto::Hash &, size_t) const override { return {}; }
  std::vector<DepositsInBlockInfo> getDeposits(uint32_t, size_t) const override { return {}; }
  std::vector<std::string> createAddressList(const std::vector<crypto::SecretKey> &, bool = true) override { return {}; }
  uint64_t getLockedDepositBalance() const override { return 0; }
  uint64_t getLockedDepositBalance(const std::string &) const override { return 0; }
  uint64_t getUnlockedDepositBalance() const override { return 0; }
  uint64_t getUnlockedDepositBalance(const std::string &) const override { return 0; }
  size_t createFusionTransaction(uint64_t, uint64_t, const std::vector<std::string> & = {}, const std::string & = "") override { return 0; }
  bool isFusionTransaction(size_t) const override { return false; }
  EstimateResult estimate(uint64_t, const std::vector<std::string> & = {}) const override { return EstimateResult(); }

  WalletEvent getEvent() override
  {
    if (m_stopped)
    {
      throw std::system_error(make_error_code(std::errc::operation_canceled));
    }
    while (m_events.empty())
    {
      m_eventOccurred.wait();
      m_eventOccurred.clear();
      if (m_stopped)
      {
        throw std::system_error(make_error_code(std::errc::operation_canceled));
      }
    }
    WalletEvent event = std::move(m_events.front());
    m_events.pop();
    return event;
  }

private:
  bool m_stopped = false;
  platform_system::Event m_eventOccurred;
  std::queue<WalletEvent> m_events;
};

class ExposedPaymentRpc : public PaymentServiceJsonRpcServer
{
public:
  ExposedPaymentRpc(platform_system::Dispatcher &sys, platform_system::Event &stopEvent, WalletService &service, logging::ILogger &loggerGroup)
      : PaymentServiceJsonRpcServer(sys, stopEvent, service, loggerGroup)
  {
  }

  void dispatch(const common::JsonValue &request, common::JsonValue &response)
  {
    processJsonRpcRequest(request, response);
  }
};

common::JsonValue exportRequest(const char *method, const std::string &fileName)
{
  common::JsonValue params(common::JsonValue::OBJECT);
  params.insert("exportFilename", fileName);
  common::JsonValue request(common::JsonValue::OBJECT);
  request.insert("jsonrpc", std::string("2.0"));
  request.insert("id", common::JsonValue::Integer(1));
  request.insert("method", std::string(method));
  request.insert("params", params);
  return request;
}

} // namespace

class WalletExportPathTraversal : public ::testing::Test
{
public:
  WalletExportPathTraversal()
      : currency(cn::CurrencyBuilder(logger).currency()),
        generator(currency),
        node(generator),
        wallet(dispatcher)
  {
  }

  void SetUp() override
  {
    logger.setMaxLevel(logging::ERROR);
    root = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("conceal-export-%%%%-%%%%");
    walletDir = root / "wallet_dir";
    outsideDir = root / "outside";
    boost::filesystem::create_directories(walletDir / "nested");
    boost::filesystem::create_directories(outsideDir);
    boost::filesystem::create_symlink(outsideDir, walletDir / "escape");
    walletConfig.walletFile = (walletDir / "container.wallet").string();
    walletConfig.walletPassword = "test";
  }

  void TearDown() override
  {
    boost::system::error_code ignore;
    boost::filesystem::remove_all(root, ignore);
  }

  // init() only queues the refresh procedure. exportWallet runs on this thread,
  // which is also how conceal-walletd calls it before the dispatcher pumps.
  // The service destructor stops the wallet and pumps the dispatcher so refresh
  // observes the stop and returns.
  void withService(const std::function<void(WalletService &)> &body)
  {
    std::unique_ptr<WalletService> service(new WalletService(currency, dispatcher, node, wallet, wallet, walletConfig, logger, true));
    service->init();
    try
    {
      body(*service);
    }
    catch (...)
    {
      service.reset();
      throw;
    }
    service.reset();
  }

  void expectRejectedWithoutTouching(WalletService &service, const std::string &fileName, bool keysOnly, const boost::filesystem::path &victim)
  {
    DirectoryWatch watch(outsideDir);
    std::error_code ec = service.exportWallet(fileName, keysOnly);
    EXPECT_TRUE(ec) << fileName;
    EXPECT_FALSE(watch.consumedEvent()) << fileName;
    if (!victim.empty())
    {
      EXPECT_FALSE(boost::filesystem::exists(victim)) << victim.string();
    }
  }

protected:
  logging::ConsoleLogger logger;
  Currency currency;
  TestBlockchainGenerator generator;
  INodeTrivialRefreshStub node;
  platform_system::Dispatcher dispatcher;
  ExportingWalletStub wallet;
  WalletConfiguration walletConfig;
  boost::filesystem::path root;
  boost::filesystem::path walletDir;
  boost::filesystem::path outsideDir;
};

TEST_F(WalletExportPathTraversal, RejectsAbsolutePathOutsideWalletDirectory)
{
  // Boost.Filesystem v3 appends a rooted name instead of replacing the left
  // path, so "/../outside/..." is the absolute form that leaves the wallet
  // directory. A rooted name with no ".." stays under the wallet directory;
  // that must be rejected too, which only shows up if the nested parents exist.
  const auto planted = outsideDir / "absolute.wallet";
  const auto appended = walletDir / planted.relative_path();
  boost::filesystem::create_directories(appended.parent_path());
  withService([&](WalletService &service) {
    expectRejectedWithoutTouching(service, planted.string(), false, planted);
    EXPECT_FALSE(boost::filesystem::exists(appended)) << appended.string();
  });
}

TEST_F(WalletExportPathTraversal, RejectsAbsolutePathWithParentSegments)
{
  const auto planted = outsideDir / "absolute-dotdot.wallet";
  withService([&](WalletService &service) {
    expectRejectedWithoutTouching(service, (std::string("/../outside/") + planted.filename().string()), false, planted);
  });
}

TEST_F(WalletExportPathTraversal, RejectsParentDirectorySegments)
{
  const auto planted = outsideDir / "dotdot.wallet";
  withService([&](WalletService &service) {
    expectRejectedWithoutTouching(service, "../outside/dotdot.wallet", false, planted);
  });
}

TEST_F(WalletExportPathTraversal, RejectsNestedParentDirectorySegments)
{
  const auto planted = outsideDir / "nested.wallet";
  withService([&](WalletService &service) {
    expectRejectedWithoutTouching(service, "nested/../../outside/nested.wallet", false, planted);
  });
}

TEST_F(WalletExportPathTraversal, RejectsSymlinkEscape)
{
  const auto planted = outsideDir / "symlink.wallet";
  withService([&](WalletService &service) {
    expectRejectedWithoutTouching(service, "escape/symlink.wallet", false, planted);
  });
}

TEST_F(WalletExportPathTraversal, DoesNotReplaceExistingFileOrDeleteSiblingBackup)
{
  const auto target = outsideDir / "existing.conf";
  const auto backup = outsideDir / "existing.conf.bak";
  writeFile(target, kSentinel);
  writeFile(backup, kSentinel);
  const auto targetInode = boost::filesystem::status(target);
  withService([&](WalletService &service) {
    DirectoryWatch watch(outsideDir);
    std::error_code ec = service.exportWallet("../outside/existing.conf", false);
    EXPECT_TRUE(ec);
    EXPECT_FALSE(watch.consumedEvent());
  });
  ASSERT_TRUE(boost::filesystem::exists(target));
  ASSERT_TRUE(boost::filesystem::exists(backup));
  EXPECT_EQ(kSentinel, readFile(target));
  EXPECT_EQ(kSentinel, readFile(backup));
  EXPECT_EQ(targetInode.permissions(), boost::filesystem::status(target).permissions());
}

TEST_F(WalletExportPathTraversal, ExportWalletKeysRejectsAbsolutePath)
{
  const auto planted = outsideDir / "keys.wallet";
  withService([&](WalletService &service) {
    expectRejectedWithoutTouching(service, "/../outside/keys.wallet", true, planted);
  });
}

TEST_F(WalletExportPathTraversal, ExportWalletKeysRejectsParentDirectorySegments)
{
  const auto planted = outsideDir / "keys-dotdot.wallet";
  withService([&](WalletService &service) {
    expectRejectedWithoutTouching(service, "../outside/keys-dotdot.wallet", true, planted);
  });
}

TEST_F(WalletExportPathTraversal, RpcExportWalletRejectsTraversal)
{
  const auto planted = outsideDir / "rpc.wallet";
  withService([&](WalletService &service) {
    platform_system::Event stopEvent(dispatcher);
    ExposedPaymentRpc rpc(dispatcher, stopEvent, service, logger);
    DirectoryWatch watch(outsideDir);
    common::JsonValue response(common::JsonValue::OBJECT);
    rpc.dispatch(exportRequest("exportWallet", "../outside/rpc.wallet"), response);
    EXPECT_TRUE(response.contains("error"));
    EXPECT_FALSE(response.contains("result"));
    EXPECT_FALSE(watch.consumedEvent());
    EXPECT_FALSE(boost::filesystem::exists(planted));
  });
}

TEST_F(WalletExportPathTraversal, RpcExportWalletKeysRejectsTraversal)
{
  const auto planted = outsideDir / "rpc-keys.wallet";
  withService([&](WalletService &service) {
    platform_system::Event stopEvent(dispatcher);
    ExposedPaymentRpc rpc(dispatcher, stopEvent, service, logger);
    DirectoryWatch watch(outsideDir);
    common::JsonValue response(common::JsonValue::OBJECT);
    rpc.dispatch(exportRequest("exportWalletKeys", "../outside/rpc-keys.wallet"), response);
    EXPECT_TRUE(response.contains("error"));
    EXPECT_FALSE(response.contains("result"));
    EXPECT_FALSE(watch.consumedEvent());
    EXPECT_FALSE(boost::filesystem::exists(planted));
  });
}

TEST_F(WalletExportPathTraversal, AllowsRelativeNameInsideWalletDirectory)
{
  const auto planted = walletDir / "backup.wallet";
  withService([&](WalletService &service) {
    std::error_code ec = service.exportWallet("backup.wallet", false);
    EXPECT_FALSE(ec);
  });
  ASSERT_TRUE(boost::filesystem::exists(planted));
  EXPECT_GT(boost::filesystem::file_size(planted), 0u);
  EXPECT_FALSE(boost::filesystem::exists(outsideDir / "backup.wallet"));
}

TEST_F(WalletExportPathTraversal, AllowsNormalizedPathThatStaysInside)
{
  const auto planted = walletDir / "normalized.wallet";
  withService([&](WalletService &service) {
    std::error_code ec = service.exportWallet("nested/../normalized.wallet", false);
    EXPECT_FALSE(ec);
  });
  ASSERT_TRUE(boost::filesystem::exists(planted));
  EXPECT_GT(boost::filesystem::file_size(planted), 0u);
}
