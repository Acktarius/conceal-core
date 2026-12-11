// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "gtest/gtest.h"

#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <boost/filesystem.hpp>

#include "Common/StringTools.h"
#include "Logging/ILogger.h"
#include "PaymentGate/WalletService.h"
#include "PaymentGateService/PaymentGateService.h"
#include "Wallet/WalletGreen.h"

#include "INodeStubs.h"
#include "TestBlockchainGenerator.h"

namespace {

class DiscardingLogger : public logging::ILogger {
public:
  void operator()(const std::string&, logging::Level, boost::posix_time::ptime, const std::string&) override {}
};

class UmaskGuard {
public:
  explicit UmaskGuard(mode_t next) : previous_(umask(next)) {}
  ~UmaskGuard() { umask(previous_); }

private:
  mode_t previous_;
};

class StdioSilence {
public:
  StdioSilence() {
    fflush(stdout);
    fflush(stderr);
    savedOut_ = dup(STDOUT_FILENO);
    savedErr_ = dup(STDERR_FILENO);
    devnull_ = open("/dev/null", O_WRONLY);
    if (savedOut_ >= 0 && devnull_ >= 0) {
      dup2(devnull_, STDOUT_FILENO);
    }
    if (savedErr_ >= 0 && devnull_ >= 0) {
      dup2(devnull_, STDERR_FILENO);
    }
  }

  ~StdioSilence() {
    fflush(stdout);
    fflush(stderr);
    if (savedOut_ >= 0) {
      dup2(savedOut_, STDOUT_FILENO);
      close(savedOut_);
    }
    if (savedErr_ >= 0) {
      dup2(savedErr_, STDERR_FILENO);
      close(savedErr_);
    }
    if (devnull_ >= 0) {
      close(devnull_);
    }
  }

private:
  int savedOut_ = -1;
  int savedErr_ = -1;
  int devnull_ = -1;
};

class TempDir {
public:
  TempDir() {
    std::string pattern = "/tmp/ccx-walletd-log-XXXXXX";
    if (mkdtemp(&pattern[0]) == nullptr) {
      throw std::runtime_error("mkdtemp failed");
    }
    path_ = pattern;
  }

  ~TempDir() {
    boost::system::error_code ec;
    boost::filesystem::remove_all(path_, ec);
  }

  const std::string& path() const { return path_; }

private:
  std::string path_;
};

struct Argv {
  std::vector<std::string> storage;
  std::vector<char*> pointers;

  explicit Argv(std::vector<std::string> args) : storage(std::move(args)) {
    pointers.reserve(storage.size() + 1);
    for (std::string& arg : storage) {
      pointers.push_back(&arg[0]);
    }
    pointers.push_back(nullptr);
  }

  int argc() const { return static_cast<int>(storage.size()); }
  char** argv() { return pointers.data(); }
};

std::string readFile(const std::string& path) {
  std::ifstream in(path, std::ios::in | std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

mode_t fileMode(const std::string& path) {
  struct stat st;
  if (stat(path.c_str(), &st) != 0) {
    throw std::runtime_error("stat failed for log file");
  }
  return st.st_mode & 0777;
}

struct GeneratedSecrets {
  std::string spendHex;
  std::string viewHex;
};

GeneratedSecrets loadGeneratedSecrets(const std::string& walletFile, const std::string& password) {
  DiscardingLogger logger;
  cn::Currency currency = cn::CurrencyBuilder(logger).currency();
  TestBlockchainGenerator generator(currency);
  INodeTrivialRefreshStub node(generator);
  platform_system::Dispatcher dispatcher;
  cn::WalletGreen wallet(dispatcher, currency, node, logger);
  std::string extra;
  wallet.load(walletFile, password, extra);

  cn::KeyPair spend = wallet.getAddressSpendKey(static_cast<size_t>(0));
  cn::KeyPair view = wallet.getViewKey();
  GeneratedSecrets secrets;
  secrets.spendHex = common::podToHex(spend.secretKey);
  secrets.viewHex = common::podToHex(view.secretKey);
  return secrets;
}

void generateThroughPaymentService(const std::string& dataDir, const std::string& walletFile, const std::string& logFile, const char* logLevel) {
  std::vector<std::string> args = {
      "conceal-walletd",
      "--container-file",
      walletFile,
      "--container-password",
      "placeholder-password",
      "--generate-container",
      "--data-dir",
      dataDir,
      "--log-file",
      logFile,
  };
  if (logLevel != nullptr) {
    args.push_back("--log-level");
    args.push_back(logLevel);
  }

  Argv argv(std::move(args));
  PaymentGateService service;
  bool started = false;
  {
    StdioSilence silence;
    started = service.init(argv.argc(), argv.argv());
    if (started) {
      platform_system::Dispatcher dispatcher;
      generateNewWallet(service.getCurrency(), service.getWalletConfig(), service.getLogger(), dispatcher);
    }
  }
  ASSERT_TRUE(started);
}

void expectSecretsAbsent(const std::string& logText, const GeneratedSecrets& secrets) {
  ASSERT_EQ(64u, secrets.spendHex.size());
  ASSERT_EQ(64u, secrets.viewHex.size());
  ASSERT_NE(secrets.spendHex, secrets.viewHex);

  EXPECT_EQ(std::string::npos, logText.find(secrets.spendHex))
      << "generated secret spend key was written to the payment service log";
  EXPECT_EQ(std::string::npos, logText.find(secrets.viewHex))
      << "generated secret view key was written to the payment service log";
  EXPECT_EQ(std::string::npos, logText.find("Secret spend key:"))
      << "payment service log names the secret spend key";
  EXPECT_EQ(std::string::npos, logText.find("Secret view key:"))
      << "payment service log names the secret view key";
}

}  // namespace

// The payment service opens conceal-walletd.log before generate-container runs.
// Newly generated secret keys must not be written there, and the log file must
// be created owner-read/owner-write only, including when the process umask
// leaves group and other read bits set (the historical login default is 022).
TEST(WalletGenerationLogDisclosure, defaultLogLevelOmitsSecretKeysAndLogIsOwnerOnly) {
  UmaskGuard umaskGuard(0022);
  TempDir dir;
  const std::string walletFile = dir.path() + "/container.bin";
  const std::string logFile = dir.path() + "/conceal-walletd.log";

  generateThroughPaymentService(dir.path(), walletFile, logFile, nullptr);

  const mode_t mode = fileMode(logFile);
  EXPECT_EQ(static_cast<mode_t>(0600), mode)
      << "log file mode is " << std::oct << mode << std::dec
      << "; group or other access exposes a generated wallet log";

  const GeneratedSecrets secrets = loadGeneratedSecrets(walletFile, "placeholder-password");
  expectSecretsAbsent(readFile(logFile), secrets);
}

// Raising the log level must not reveal the keys either. The keys are not
// log records at any level.
TEST(WalletGenerationLogDisclosure, traceLogLevelOmitsSecretKeys) {
  UmaskGuard umaskGuard(0022);
  TempDir dir;
  const std::string walletFile = dir.path() + "/container.bin";
  const std::string logFile = dir.path() + "/conceal-walletd.log";

  generateThroughPaymentService(dir.path(), walletFile, logFile, "5");

  const GeneratedSecrets secrets = loadGeneratedSecrets(walletFile, "placeholder-password");
  expectSecretsAbsent(readFile(logFile), secrets);
}
