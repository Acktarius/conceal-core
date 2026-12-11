// Copyright (c) 2012-2017 The Cryptonote developers
// Copyright (c) 2018-2023 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

// Spec for a nesting cap in the JSON parser used by daemon RPC, wallet RPC,
// and the payment-service JSON-RPC server.
//
// Depth is the number of nested arrays and objects. A value nested 32 levels
// deep must parse. Depth 33 and above must be rejected with a std::exception
// (JsonRpcRequest::parseRequest and JsonRpcResponse::parse must throw
// JsonRpcError, which derives from std::exception; loadFromJson must return
// false). The process must stay alive for an attack-sized document as well.
//
// These tests fail while readArray/readObject recurse without a limit.

#include "gtest/gtest.h"

#include <algorithm>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include <Common/JsonValue.h>
#include <HTTP/HttpParser.h>
#include <Rpc/JsonRpc.h>
#include <Serialization/SerializationTools.h>

#if !defined(_WIN32)
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

const int kMaxJsonNesting = 32;
const int kAttackNesting = 100000;

struct StatusProbe {
  std::string status;

  void serialize(cn::ISerializer& serializer) {
    serializer(status, "status");
  }
};

std::string nestedArrays(int depth) {
  std::string json;
  json.reserve(static_cast<size_t>(depth) * 2 + 1);
  json.append(static_cast<size_t>(depth), '[');
  json.push_back('1');
  json.append(static_cast<size_t>(depth), ']');
  return json;
}

std::string nestedObjects(int depth) {
  std::string json;
  json.reserve(static_cast<size_t>(depth) * 6 + 1);
  for (int i = 0; i < depth; ++i) {
    json += "{\"k\":";
  }
  json.push_back('1');
  json.append(static_cast<size_t>(depth), '}');
  return json;
}

std::string nestedMixed(int depth) {
  std::string open;
  std::string close;
  open.reserve(static_cast<size_t>(depth) * 6);
  close.reserve(static_cast<size_t>(depth));
  for (int i = 0; i < depth; ++i) {
    if ((i % 2) == 0) {
      open.push_back('[');
      close.push_back(']');
    } else {
      open += "{\"k\":";
      close.push_back('}');
    }
  }
  std::reverse(close.begin(), close.end());
  return open + "1" + close;
}

std::string jsonRpcWithArrayParams(int arrayDepth) {
  return std::string("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"getblockcount\",\"params\":") + nestedArrays(arrayDepth) + "}";
}

std::string httpPost(const std::string& url, const std::string& body) {
  std::ostringstream raw;
  raw << "POST " << url << " HTTP/1.1\r\n"
      << "Host: 127.0.0.1:16000\r\n"
      << "Content-Type: text/plain\r\n"
      << "Content-Length: " << body.size() << "\r\n"
      << "\r\n"
      << body;
  return raw.str();
}

cn::HttpRequest receivePost(const std::string& url, const std::string& body) {
  std::istringstream stream(httpPost(url, body));
  cn::HttpParser parser;
  cn::HttpRequest request;
  parser.receiveRequest(stream, request);
  return request;
}

void expectParseAccepted(const std::string& json) {
  ASSERT_NO_THROW(common::JsonValue::fromString(json));
  ASSERT_NO_THROW(common::JsonValue::fromStringWithWhiteSpaces(json));
  std::istringstream input(json);
  common::JsonValue value;
  ASSERT_NO_THROW(input >> value);
}

void expectParseRejected(const std::string& json) {
  EXPECT_THROW(common::JsonValue::fromString(json), std::exception);
  EXPECT_THROW(common::JsonValue::fromStringWithWhiteSpaces(json), std::exception);
  std::istringstream input(json);
  common::JsonValue value;
  EXPECT_THROW(input >> value, std::exception);
}

#if !defined(_WIN32)
int attackMustReject() {
  const std::string open(static_cast<size_t>(kAttackNesting), '[');
  const std::string arrays = nestedArrays(kAttackNesting);
  const std::string objects = nestedObjects(kAttackNesting);

  auto requireThrow = [](const std::string& json, int acceptedCode) -> int {
    try {
      common::JsonValue::fromString(json);
      return acceptedCode;
    } catch (const std::exception&) {
    } catch (...) {
      return acceptedCode + 1;
    }
    try {
      common::JsonValue::fromStringWithWhiteSpaces(json);
      return acceptedCode + 2;
    } catch (const std::exception&) {
    } catch (...) {
      return acceptedCode + 3;
    }
    try {
      std::istringstream input(json);
      common::JsonValue value;
      input >> value;
      return acceptedCode + 4;
    } catch (const std::exception&) {
    } catch (...) {
      return acceptedCode + 5;
    }
    try {
      cn::JsonRpc::JsonRpcRequest request;
      if (request.parseRequest(json)) {
        return acceptedCode + 6;
      }
    } catch (const cn::JsonRpc::JsonRpcError&) {
    } catch (...) {
      return acceptedCode + 7;
    }
    try {
      cn::JsonRpc::JsonRpcResponse response;
      response.parse(json);
      return acceptedCode + 8;
    } catch (const cn::JsonRpc::JsonRpcError&) {
    } catch (...) {
      return acceptedCode + 9;
    }
    std::vector<common::JsonValue> values;
    if (cn::loadFromJson(values, json)) {
      return acceptedCode + 10;
    }
    StatusProbe probe;
    if (cn::loadFromJson(probe, json)) {
      return acceptedCode + 11;
    }
    return 0;
  };

  const std::string payloads[] = {open, arrays, objects};
  const char* urls[] = {"/json_rpc", "/getinfo"};
  for (const std::string& body : payloads) {
    for (const char* url : urls) {
      cn::HttpRequest http;
      try {
        http = receivePost(url, body);
      } catch (const std::exception&) {
        return 80;
      } catch (...) {
        return 81;
      }
      if (http.getUrl() != url || http.getBody() != body) {
        return 82;
      }
      const auto type = http.getHeaders().find("content-type");
      if (type == http.getHeaders().end() || type->second != "text/plain") {
        return 83;
      }
      const int code = requireThrow(http.getBody(), 90);
      if (code != 0) {
        return code;
      }
    }
  }

  int code = requireThrow(open, 20);
  if (code != 0) {
    return code;
  }
  code = requireThrow(arrays, 40);
  if (code != 0) {
    return code;
  }
  return requireThrow(objects, 60);
}

void expectChildRejectsAttackPayload() {
  const pid_t pid = fork();
  ASSERT_GE(pid, 0);
  if (pid == 0) {
    _exit(attackMustReject());
  }
  int status = 0;
  ASSERT_EQ(waitpid(pid, &status, 0), pid);
  if (WIFSIGNALED(status)) {
    FAIL() << "JSON nesting killed the process with signal " << WTERMSIG(status);
  }
  ASSERT_TRUE(WIFEXITED(status));
  EXPECT_EQ(0, WEXITSTATUS(status)) << "over-deep JSON was accepted (child status " << WEXITSTATUS(status) << ")";
}
#endif

} // namespace

TEST(JsonNestingLimit, AcceptsArraysObjectsAndMixedAtCap) {
  expectParseAccepted(nestedArrays(kMaxJsonNesting));
  expectParseAccepted(nestedObjects(kMaxJsonNesting));
  expectParseAccepted(nestedMixed(kMaxJsonNesting));
  expectParseAccepted("[1,2,3]");
  expectParseAccepted("{\"k\":1}");
}

TEST(JsonNestingLimit, RejectsArraysObjectsAndMixedBeyondCap) {
  expectParseRejected(nestedArrays(kMaxJsonNesting + 1));
  expectParseRejected(nestedObjects(kMaxJsonNesting + 1));
  expectParseRejected(nestedMixed(kMaxJsonNesting + 1));
}

TEST(JsonNestingLimit, LoadFromJsonRespectsCap) {
  std::vector<common::JsonValue> atCap;
  ASSERT_TRUE(cn::loadFromJson(atCap, nestedArrays(kMaxJsonNesting)));
  ASSERT_EQ(1u, atCap.size());

  std::vector<common::JsonValue> overCap;
  EXPECT_FALSE(cn::loadFromJson(overCap, nestedArrays(kMaxJsonNesting + 1)));

  StatusProbe probe;
  ASSERT_TRUE(cn::loadFromJson(probe, "{\"status\":\"OK\"}"));
  EXPECT_EQ("OK", probe.status);

  StatusProbe nestedProbe;
  const std::string nestedStatus = std::string(static_cast<size_t>(kMaxJsonNesting + 1), '[') + "{\"status\":\"OK\"}" +
                                   std::string(static_cast<size_t>(kMaxJsonNesting + 1), ']');
  EXPECT_FALSE(cn::loadFromJson(nestedProbe, nestedStatus));
}

TEST(JsonNestingLimit, JsonRpcRequestAndResponseRespectCap) {
  cn::JsonRpc::JsonRpcRequest shallow;
  ASSERT_TRUE(shallow.parseRequest("{\"method\":\"getblockcount\",\"id\":1}"));
  EXPECT_EQ("getblockcount", shallow.getMethod());

  // Root object plus 31 arrays is depth 32 and must be accepted.
  cn::JsonRpc::JsonRpcRequest atCap;
  ASSERT_TRUE(atCap.parseRequest(jsonRpcWithArrayParams(kMaxJsonNesting - 1)));
  EXPECT_EQ("getblockcount", atCap.getMethod());

  cn::JsonRpc::JsonRpcRequest overCap;
  EXPECT_THROW(overCap.parseRequest(jsonRpcWithArrayParams(kMaxJsonNesting)), cn::JsonRpc::JsonRpcError);

  cn::JsonRpc::JsonRpcRequest openBrackets;
  EXPECT_THROW(openBrackets.parseRequest(std::string(static_cast<size_t>(kMaxJsonNesting + 1), '[')), cn::JsonRpc::JsonRpcError);

  cn::JsonRpc::JsonRpcResponse response;
  ASSERT_NO_THROW(response.parse("{\"result\":1}"));
  EXPECT_THROW(response.parse(nestedObjects(kMaxJsonNesting + 1)), cn::JsonRpc::JsonRpcError);
  EXPECT_THROW(response.parse(nestedArrays(kMaxJsonNesting + 1)), cn::JsonRpc::JsonRpcError);
}

TEST(JsonNestingLimit, TextPlainHttpPostReachesRpcParsers) {
  const std::string atCap = jsonRpcWithArrayParams(kMaxJsonNesting - 1);
  cn::HttpRequest accepted = receivePost("/json_rpc", atCap);
  EXPECT_EQ("/json_rpc", accepted.getUrl());
  EXPECT_EQ(atCap, accepted.getBody());
  EXPECT_EQ("text/plain", accepted.getHeaders().at("content-type"));
  cn::JsonRpc::JsonRpcRequest request;
  ASSERT_TRUE(request.parseRequest(accepted.getBody()));

  const std::string overCap = jsonRpcWithArrayParams(kMaxJsonNesting);
  cn::HttpRequest rejected = receivePost("/json_rpc", overCap);
  EXPECT_EQ(overCap, rejected.getBody());
  cn::JsonRpc::JsonRpcRequest overRequest;
  EXPECT_THROW(overRequest.parseRequest(rejected.getBody()), cn::JsonRpc::JsonRpcError);

  const std::string infoBody = nestedArrays(kMaxJsonNesting + 1);
  cn::HttpRequest info = receivePost("/getinfo", infoBody);
  EXPECT_EQ("/getinfo", info.getUrl());
  EXPECT_EQ(infoBody, info.getBody());
  std::vector<common::JsonValue> values;
  EXPECT_FALSE(cn::loadFromJson(values, info.getBody()));

  cn::HttpRequest objectPost = receivePost("/json_rpc", nestedObjects(kMaxJsonNesting + 1));
  EXPECT_THROW(common::JsonValue::fromString(objectPost.getBody()), std::exception);
}

#if !defined(_WIN32)
TEST(JsonNestingLimit, AttackSizedDocumentDoesNotKillProcess) {
  expectChildRejectsAttackPayload();
}
#endif
