// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

// These tests describe the RPC CORS boundary. They fail while the daemon
// answers every response with Access-Control-Allow-Origin: * and while a
// browser-origin state-changing call is executed without credentials.
//
// Not exercised here:
// - wallet_rpc_server and JsonRpcServer (conceal-walletd) method bodies.
//   Both inherit HttpServer and receive the same accept-loop header; the
//   EchoServer cases below call that accept loop. Their wallet methods are
//   not invoked.
// - start_mining, stop_mining, and stop_daemon are not registered on the
//   HTTP or JSON-RPC maps, so a request cannot reach them.
// - multipart/form-data bodies. A text/plain JSON body is the simple
//   cross-origin request that still parses as a transaction submission.
// - OPTIONS preflight. A text/plain POST does not send one.

#include <cstdint>
#include <ctime>
#include <functional>
#include <future>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <boost/program_options.hpp>
#include <boost/utility/value_init.hpp>

#include <Common/CommandLine.h>
#include <Common/StringTools.h>
#include <CryptoNoteCore/Core.h>
#include <CryptoNoteCore/CoreConfig.h>
#include <CryptoNoteCore/Currency.h>
#include <CryptoNoteCore/MinerConfig.h>
#include <CryptoNoteProtocol/CryptoNoteProtocolHandler.h>
#include <Logging/ConsoleLogger.h>
#include <P2p/NetNode.h>
#include <Rpc/HttpServer.h>
#include <Rpc/RpcServer.h>
#include <Rpc/RpcServerConfig.h>
#include <System/Dispatcher.h>
#include <System/Event.h>

namespace {

const char kFeeMarker[] = "fee-address-marker";
const char kPeerLiteral[] = "203.0.113.10:16001";
const char kUntrustedOrigin[] = "https://untrusted.example";
const char kConfiguredOrigin[] = "https://wallet.example";
const char kPlaceholderUser[] = "placeholder-user";
const char kPlaceholderPassword[] = "placeholder-password";

int g_failed = 0;

void expect(bool condition, const std::string& name, const std::string& detail) {
  if (condition) {
    std::cout << "PASS " << name << std::endl;
    return;
  }
  ++g_failed;
  std::cout << "FAIL " << name << "\n" << detail << std::endl;
}

struct RawResponse {
  std::string statusLine;
  int statusCode = 0;
  std::map<std::string, std::string> headers;
  std::string body;
  std::string raw;
};

std::string lower(std::string value) {
  for (char& ch : value) {
    if (ch >= 'A' && ch <= 'Z') {
      ch = static_cast<char>(ch - 'A' + 'a');
    }
  }
  return value;
}

uint16_t reserveLoopbackPort() {
  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    throw std::runtime_error("socket failed");
  }
  sockaddr_in address = {};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = 0;
  if (bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
    ::close(fd);
    throw std::runtime_error("bind failed");
  }
  socklen_t length = sizeof(address);
  if (getsockname(fd, reinterpret_cast<sockaddr*>(&address), &length) != 0) {
    ::close(fd);
    throw std::runtime_error("getsockname failed");
  }
  uint16_t port = ntohs(address.sin_port);
  ::close(fd);
  return port;
}

RawResponse httpExchange(uint16_t port, const std::string& request) {
  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    throw std::runtime_error("socket failed");
  }
  timeval timeout = {};
  timeout.tv_sec = 20;
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

  sockaddr_in address = {};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = htons(port);
  if (connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
    ::close(fd);
    throw std::runtime_error("connect failed");
  }

  size_t sent = 0;
  while (sent < request.size()) {
    ssize_t n = ::send(fd, request.data() + sent, request.size() - sent, 0);
    if (n <= 0) {
      ::close(fd);
      throw std::runtime_error("send failed");
    }
    sent += static_cast<size_t>(n);
  }

  std::string raw;
  char buffer[4096];
  for (;;) {
    ssize_t n = ::recv(fd, buffer, sizeof(buffer), 0);
    if (n == 0) {
      break;
    }
    if (n < 0) {
      break;
    }
    raw.append(buffer, buffer + n);
    std::string::size_type headerEnd = raw.find("\r\n\r\n");
    if (headerEnd == std::string::npos) {
      continue;
    }
    std::string headerText = raw.substr(0, headerEnd);
    std::string::size_type lineEnd = headerText.find("\r\n");
    std::string fields = lineEnd == std::string::npos ? std::string() : headerText.substr(lineEnd + 2);
    size_t contentLength = 0;
    bool haveLength = false;
    std::string::size_type cursor = 0;
    while (cursor < fields.size()) {
      std::string::size_type next = fields.find("\r\n", cursor);
      std::string line = fields.substr(cursor, next == std::string::npos ? std::string::npos : next - cursor);
      std::string::size_type colon = line.find(':');
      if (colon != std::string::npos && lower(line.substr(0, colon)) == "content-length") {
        contentLength = static_cast<size_t>(std::stoul(line.substr(colon + 1)));
        haveLength = true;
      }
      if (next == std::string::npos) {
        break;
      }
      cursor = next + 2;
    }
    if (!haveLength || raw.size() >= headerEnd + 4 + contentLength) {
      break;
    }
  }
  ::close(fd);

  RawResponse response;
  response.raw = raw;
  std::string::size_type headerEnd = raw.find("\r\n\r\n");
  if (headerEnd == std::string::npos) {
    throw std::runtime_error("response had no header terminator:\n" + raw);
  }
  std::string headerText = raw.substr(0, headerEnd);
  response.body = raw.substr(headerEnd + 4);
  std::string::size_type lineEnd = headerText.find("\r\n");
  response.statusLine = lineEnd == std::string::npos ? headerText : headerText.substr(0, lineEnd);
  if (response.statusLine.size() >= 12) {
    response.statusCode = std::stoi(response.statusLine.substr(9, 3));
  }
  std::string fields = lineEnd == std::string::npos ? std::string() : headerText.substr(lineEnd + 2);
  std::string::size_type cursor = 0;
  while (cursor < fields.size()) {
    std::string::size_type next = fields.find("\r\n", cursor);
    std::string line = fields.substr(cursor, next == std::string::npos ? std::string::npos : next - cursor);
    std::string::size_type colon = line.find(':');
    if (colon != std::string::npos) {
      std::string name = lower(line.substr(0, colon));
      std::string value = line.substr(colon + 1);
      if (!value.empty() && value[0] == ' ') {
        value.erase(0, 1);
      }
      response.headers[name] = value;
    }
    if (next == std::string::npos) {
      break;
    }
    cursor = next + 2;
  }
  return response;
}

std::string requestLine(const std::string& method, const std::string& path, uint16_t port,
                         const std::string& extraHeaders, const std::string& body) {
  std::string message = method + " " + path + " HTTP/1.1\r\nHost: 127.0.0.1:" + std::to_string(port) + "\r\n";
  message += extraHeaders;
  if (!body.empty()) {
    message += "Content-Length: " + std::to_string(body.size()) + "\r\n";
  }
  message += "\r\n";
  message += body;
  return message;
}

struct Control {
  platform_system::Dispatcher* dispatcher = nullptr;
  platform_system::Event* stop = nullptr;
  uint16_t port = 0;
};

// `serve` starts the listener and blocks in stop.wait() until the client finishes.
void runOnDispatcher(const std::function<void(platform_system::Dispatcher&, platform_system::Event&, uint16_t, const std::function<void()>&)>& serve,
                     const std::function<void(uint16_t)>& client) {
  std::promise<Control> ready;
  std::thread thread([&] {
    try {
      platform_system::Dispatcher dispatcher;
      platform_system::Event stop(dispatcher);
      uint16_t port = reserveLoopbackPort();
      serve(dispatcher, stop, port, [&] {
        Control control;
        control.dispatcher = &dispatcher;
        control.stop = &stop;
        control.port = port;
        ready.set_value(control);
      });
    } catch (...) {
      try {
        ready.set_exception(std::current_exception());
      } catch (const std::future_error&) {
      }
    }
  });

  Control control;
  try {
    control = ready.get_future().get();
  } catch (...) {
    thread.join();
    throw;
  }
  try {
    client(control.port);
  } catch (...) {
    control.dispatcher->remoteSpawn([&] { control.stop->set(); });
    thread.join();
    throw;
  }
  control.dispatcher->remoteSpawn([&] { control.stop->set(); });
  thread.join();
}

void expectNoAllowOrigin(const std::string& name, const RawResponse& response) {
  auto it = response.headers.find("access-control-allow-origin");
  bool absent = it == response.headers.end();
  expect(absent, name, response.raw);
}

void expectConfiguredOrigin(const std::string& name, const RawResponse& response) {
  auto it = response.headers.find("access-control-allow-origin");
  bool ok = it != response.headers.end() && it->second == kConfiguredOrigin && it->second != "*";
  expect(ok, name, response.raw);
}

class EchoServer : public cn::HttpServer {
public:
  EchoServer(platform_system::Dispatcher& dispatcher, logging::ILogger& logger)
    : cn::HttpServer(dispatcher, logger) {}

  void processRequest(const cn::HttpRequest& request, cn::HttpResponse& response) override {
    response.setStatus(cn::HttpResponse::STATUS_200);
    response.setBody(std::string("{\"url\":\"") + request.getUrl() + "\"}");
  }
};

void testDefaultConfig() {
  boost::program_options::options_description description("options");
  command_line::add_arg(description, command_line::arg_testnet_on);
  cn::RpcServerConfig::initOptions(description);
  const char* argv[] = {"conceal-daemon"};
  boost::program_options::variables_map vm;
  boost::program_options::store(boost::program_options::parse_command_line(1, argv, description), vm);
  boost::program_options::notify(vm);

  cn::RpcServerConfig config;
  config.init(vm);
  expect(config.bindIp == "127.0.0.1" && config.bindPort == static_cast<uint16_t>(cn::RPC_DEFAULT_PORT) &&
             config.enableCors.empty() && cn::RPC_DEFAULT_PORT == 16000,
         "default_rpc_bind_is_loopback_without_cors",
         "bind=" + config.getBindAddress() + " cors='" + config.enableCors + "'");
}

void testEchoServerOmitsWildcard() {
  runOnDispatcher([&](platform_system::Dispatcher& dispatcher, platform_system::Event& stop, uint16_t port, const std::function<void()>& publish) {
    logging::ConsoleLogger logger(logging::ERROR);
    EchoServer server(dispatcher, logger);
    server.start("127.0.0.1", port);
    publish();
    stop.wait();
    server.stop();
  }, [&](uint16_t port) {
    RawResponse response = httpExchange(port, requestLine("GET", "/getinfo", port, "Accept: */*\r\n", ""));
    expectNoAllowOrigin("echo_get_has_no_allow_origin", response);
    expect(response.statusCode == 200 && response.body.find("getinfo") != std::string::npos,
           "echo_get_returns_body", response.raw);
  });
}

void testEchoServerUnauthorizedOmitsWildcard() {
  runOnDispatcher([&](platform_system::Dispatcher& dispatcher, platform_system::Event& stop, uint16_t port, const std::function<void()>& publish) {
    logging::ConsoleLogger logger(logging::ERROR);
    EchoServer server(dispatcher, logger);
    server.start("127.0.0.1", port, kPlaceholderUser, kPlaceholderPassword);
    publish();
    stop.wait();
    server.stop();
  }, [&](uint16_t port) {
    RawResponse response = httpExchange(port, requestLine("GET", "/getinfo", port, "Accept: */*\r\n", ""));
    expect(response.statusCode == 401, "echo_missing_credentials_is_401", response.raw);
    expectNoAllowOrigin("echo_401_has_no_allow_origin", response);
  });
}

struct DaemonNode {
  logging::ConsoleLogger logger;
  cn::Currency currency;
  cn::core core;
  cn::CryptoNoteProtocolHandler protocol;
  cn::NodeServer p2p;
  cn::RpcServer rpc;
  std::string dataDir;

  DaemonNode(platform_system::Dispatcher& dispatcher, const std::string& dir, const std::string& cors,
             const std::string& user, const std::string& password, uint16_t port)
    : logger(logging::ERROR),
      currency(cn::CurrencyBuilder(logger).testnet(true).currency()),
      core(currency, nullptr, logger, false, false),
      protocol(currency, dispatcher, core, nullptr, logger),
      p2p(dispatcher, protocol, logger),
      rpc(dispatcher, logger, core, p2p, protocol),
      dataDir(dir) {
    protocol.set_p2p_endpoint(&p2p);
    core.set_cryptonote_protocol(&protocol);

    cn::CoreConfig coreConfig;
    coreConfig.configFolder = dataDir;
    // isCoreReady() is true for a testnet currency or for a synchronized mainnet node.
    // Testnet takes the same branch a synchronized node uses, without a peer connection.
    coreConfig.testnet = true;
    cn::MinerConfig minerConfig;
    if (!core.init(coreConfig, minerConfig, false)) {
      throw std::runtime_error("core init failed");
    }

    if (!p2p.getPeerlistManager().init(false)) {
      throw std::runtime_error("peerlist init failed");
    }
    cn::PeerlistEntry peer = boost::value_initialized<cn::PeerlistEntry>();
    if (!common::parseIpAddressAndPort(peer.adr.ip, peer.adr.port, kPeerLiteral)) {
      throw std::runtime_error("peer literal failed to parse");
    }
    peer.id = 1;
    peer.last_seen = time(nullptr);
    if (!p2p.getPeerlistManager().append_with_peer_white(peer) ||
        p2p.getPeerlistManager().get_white_peers_count() != 1) {
      throw std::runtime_error("failed to store peer");
    }

    cn::AccountPublicAddress fee = boost::value_initialized<cn::AccountPublicAddress>();
    rpc.setFeeAddress(kFeeMarker, fee);
    rpc.start("127.0.0.1", port, user, password);
    rpc.enableCors(cors);
  }

  ~DaemonNode() {
    rpc.stop();
    core.deinit();
  }
};

void runDaemon(const std::string& cors, const std::string& user, const std::string& password,
               const std::function<void(uint16_t)>& body) {
  std::string dataDir = "/tmp/conceal-rpc-cors-" + std::to_string(::getpid()) + "-" + std::to_string(::time(nullptr));
  runOnDispatcher([&](platform_system::Dispatcher& dispatcher, platform_system::Event& stop, uint16_t port, const std::function<void()>& publish) {
    DaemonNode node(dispatcher, dataDir, cors, user, password, port);
    publish();
    stop.wait();
  }, body);
}

void testDaemonReads() {
  runDaemon("", "", "", [](uint16_t port) {
    const char* gets[] = {"/getinfo", "/getheight", "/feeaddress", "/peers", "/getpeers"};
    for (const char* path : gets) {
      RawResponse response = httpExchange(port, requestLine("GET", path, port, "Accept: */*\r\n", ""));
      expectNoAllowOrigin(std::string("get_") + path + "_has_no_allow_origin", response);
    }

    RawResponse info = httpExchange(port, requestLine("GET", "/getinfo", port,
                                                      std::string("Accept: */*\r\nOrigin: ") + kUntrustedOrigin + "\r\n", ""));
    expectNoAllowOrigin("getinfo_browser_origin_has_no_allow_origin", info);
    expect(info.statusCode == 200 && info.body.find(kFeeMarker) != std::string::npos &&
               info.body.find("\"connections\"") != std::string::npos &&
               info.body.find("\"status\"") != std::string::npos,
           "getinfo_exposes_fee_and_connections", info.raw);

    RawResponse peers = httpExchange(port, requestLine("GET", "/peers", port, "Accept: */*\r\n", ""));
    expect(peers.statusCode == 200 && peers.body.find("203.0.113.10") != std::string::npos,
           "peers_exposes_peer_address", peers.raw);

    RawResponse fee = httpExchange(port, requestLine("GET", "/feeaddress", port, "Accept: */*\r\n", ""));
    expect(fee.statusCode == 200 && fee.body.find(kFeeMarker) != std::string::npos,
           "feeaddress_exposes_fee_address", fee.raw);

    const char* posts[] = {"/gettransactions", "/getrandom_outs", "/getrawtransactionspool",
                           "/get_raw_transactions_by_heights"};
    for (const char* path : posts) {
      RawResponse response = httpExchange(
          port, requestLine("POST", path, port, "Content-Type: text/plain\r\n", "{}"));
      expectNoAllowOrigin(std::string("post_") + path + "_has_no_allow_origin", response);
    }

    const char* bins[] = {"/getblocks.bin", "/queryblocks.bin", "/queryblockslite.bin", "/get_o_indexes.bin",
                          "/getrandom_outs.bin", "/get_pool_changes.bin", "/get_pool_changes_lite.bin"};
    for (const char* path : bins) {
      RawResponse response = httpExchange(port, requestLine("POST", path, port, "Content-Type: text/plain\r\n", ""));
      expectNoAllowOrigin(std::string("bin_") + path + "_has_no_allow_origin", response);
    }

    RawResponse blockCount = httpExchange(
        port, requestLine("POST", "/json_rpc", port, "Content-Type: text/plain\r\n",
                          "{\"jsonrpc\":\"2.0\",\"id\":\"1\",\"method\":\"getblockcount\"}"));
    expectNoAllowOrigin("json_rpc_getblockcount_has_no_allow_origin", blockCount);
    expect(blockCount.statusCode == 200 && blockCount.body.find("jsonrpc") != std::string::npos,
           "json_rpc_getblockcount_returns_body", blockCount.raw);
  });
}

void testStateChangingBrowserOriginRejected() {
  runDaemon("", "", "", [](uint16_t port) {
    std::string originHeader = std::string("Origin: ") + kUntrustedOrigin + "\r\nContent-Type: text/plain\r\n";
    RawResponse tx = httpExchange(
        port, requestLine("POST", "/sendrawtransaction", port, originHeader, "{\"tx_as_hex\":\"00\"}"));
    expect(tx.statusCode == 401, "sendrawtransaction_browser_origin_is_401", tx.raw);
    expect(tx.body.find("\"status\"") == std::string::npos, "sendrawtransaction_handler_body_absent", tx.raw);

    RawResponse block = httpExchange(
        port, requestLine("POST", "/json_rpc", port, originHeader,
                          "{\"jsonrpc\":\"2.0\",\"id\":\"1\",\"method\":\"submitblock\",\"params\":[\"00\"]}"));
    expect(block.statusCode == 401, "submitblock_browser_origin_is_401", block.raw);
    expect(block.body.find("Block not accepted") == std::string::npos && block.body.find("\"error\"") == std::string::npos,
           "submitblock_handler_body_absent", block.raw);
  });
}

void testConfiguredOrigin() {
  runDaemon(kConfiguredOrigin, "", "", [](uint16_t port) {
    RawResponse info = httpExchange(port, requestLine("GET", "/getinfo", port, "Accept: */*\r\n", ""));
    expectConfiguredOrigin("getinfo_uses_configured_origin", info);
    std::string originHeader = std::string("Origin: ") + kUntrustedOrigin + "\r\nContent-Type: text/plain\r\n";
    RawResponse tx = httpExchange(
        port, requestLine("POST", "/sendrawtransaction", port, originHeader, "{\"tx_as_hex\":\"00\"}"));
    expect(tx.statusCode == 401, "configured_cors_still_rejects_other_browser_origin", tx.raw);
    auto allow = tx.headers.find("access-control-allow-origin");
    expect(allow == tx.headers.end() || (allow->second == kConfiguredOrigin && allow->second != "*"),
           "configured_cors_rejection_is_not_wildcard", tx.raw);
    RawResponse rpc = httpExchange(
        port, requestLine("POST", "/json_rpc", port, "Content-Type: text/plain\r\n",
                          "{\"jsonrpc\":\"2.0\",\"id\":\"1\",\"method\":\"getblockcount\"}"));
    expectConfiguredOrigin("json_rpc_uses_configured_origin", rpc);
  });
}

}  // namespace

int main() {
  try {
    testDefaultConfig();
    testEchoServerOmitsWildcard();
    testEchoServerUnauthorizedOmitsWildcard();
    testDaemonReads();
    testStateChangingBrowserOriginRejected();
    testConfiguredOrigin();
  } catch (const std::exception& ex) {
    ++g_failed;
    std::cout << "FAIL uncaught " << ex.what() << std::endl;
  }
  std::cout << (g_failed == 0 ? "ALL PASSED" : "FAILURES ") << (g_failed == 0 ? "" : std::to_string(g_failed)) << std::endl;
  return g_failed == 0 ? 0 : 1;
}
