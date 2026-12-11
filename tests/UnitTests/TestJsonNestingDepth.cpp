// Copyright (c) 2018-2026 Conceal Network & Conceal Devs
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

// Spec for the payment JSON parser depth bug.
// These tests fail while readObject/readArray recurse without a depth limit:
// the HTTP worker fiber stack is a 512 KB heap block with no guard page, and a
// small deeply nested body overruns it (SIGSEGV) instead of being rejected.
// They pass once every entry below rejects that body with a C++ exception
// before the fiber is overrun, while ordinary documents still parse.
//
// Entry points that share the recursive parser (all run on an HttpServer fiber
// when a client sends the body):
//   - JsonRpcServer::processRequest          payment RPC  (operator>>)
//   - JsonRpcRequest::parseRequest           daemon /json_rpc and wallet RPC
//   - loadFromJson                           daemon JSON handlers such as /getinfo
//   - JsonInputStreamSerializer              stream >> JsonValue
//   - JsonValue::fromString                  shared implementation of the three above

#include "gtest/gtest.h"

#include <Common/JsonValue.h>
#include <HTTP/HttpParser.h>
#include <Serialization/JsonInputStreamSerializer.h>
#include <System/ContextGroup.h>
#include <System/Dispatcher.h>

#include <cstdint>
#include <sstream>
#include <string>
#include <unistd.h>

namespace {

// Depths measured on the 512 KB Linux fiber at -O0:
// nested objects crash at 1650 (9901 bytes) and still parse on the main thread at 4000;
// nested arrays crash at 2400 (4801 bytes).
// The rejecting cases sit above that crash line and under an 8 KB flat document
// that must keep parsing, so a body-size cap large enough for normal requests
// does not satisfy them.
constexpr int kSafeDepth = 32;
constexpr int kDeepObjects = 2000;
constexpr int kDeepArrays = 3000;
// One-level array larger than both deep payloads (objects ~12 KB, arrays ~6 KB).
constexpr int kFlatArrayValues = 7000;

std::string nestedObjects(int depth) {
  std::string body;
  body.reserve(static_cast<size_t>(depth) * 6 + 1);
  for (int i = 0; i < depth; ++i) {
    body += "{\"a\":";
  }
  body += "1";
  for (int i = 0; i < depth; ++i) {
    body += '}';
  }
  return body;
}

std::string nestedArrays(int depth) {
  std::string body;
  body.reserve(static_cast<size_t>(depth) * 2 + 1);
  for (int i = 0; i < depth; ++i) {
    body += '[';
  }
  body += "1";
  for (int i = 0; i < depth; ++i) {
    body += ']';
  }
  return body;
}

std::string mixedObjectsAndArrays(int depth) {
  std::string body;
  body.reserve(static_cast<size_t>(depth) * 7 + 1);
  for (int i = 0; i < depth; ++i) {
    body += "{\"a\":[";
  }
  body += "1";
  for (int i = 0; i < depth; ++i) {
    body += "]}";
  }
  return body;
}

std::string flatArray(int count) {
  std::string body;
  body.reserve(static_cast<size_t>(count) * 2 + 2);
  body += '[';
  for (int i = 0; i < count; ++i) {
    if (i != 0) {
      body += ',';
    }
    body += '1';
  }
  body += ']';
  return body;
}

// Same steps as HttpServer::acceptLoop -> JsonRpcServer::processRequest:
// read the POST body, then operator>> on that body. Runs on a ContextGroup
// fiber, which is the stack HttpServer::acceptLoop is spawned on.
enum class ParseResult {
  Parsed,
  Rejected
};

ParseResult parsePaymentBodyOnFiber(const std::string& body) {
  platform_system::Dispatcher dispatcher;
  platform_system::ContextGroup group(dispatcher);
  ParseResult result = ParseResult::Parsed;
  group.spawn([&] {
    try {
      const std::string http =
          "POST /json_rpc HTTP/1.1\r\nHost: payment\r\nContent-Length: " +
          std::to_string(body.size()) + "\r\n\r\n" + body;
      std::istringstream stream(http);
      cn::HttpRequest request;
      cn::HttpParser parser;
      parser.receiveRequest(stream, request);

      // JsonRpcServer::processRequest only treats a thrown exception as a
      // parse failure. Setting the stream failbit and returning still accepts
      // the body.
      std::istringstream jsonInputStream(request.getBody());
      common::JsonValue jsonRpcRequest;
      jsonInputStream >> jsonRpcRequest;
    } catch (const std::exception&) {
      result = ParseResult::Rejected;
    }
  });
  group.wait();
  return result;
}

ParseResult parseFromStringOnFiber(const std::string& body) {
  platform_system::Dispatcher dispatcher;
  platform_system::ContextGroup group(dispatcher);
  ParseResult result = ParseResult::Parsed;
  group.spawn([&] {
    try {
      (void)common::JsonValue::fromString(body);
    } catch (const std::exception&) {
      result = ParseResult::Rejected;
    }
  });
  group.wait();
  return result;
}

ParseResult parseStreamSerializerOnFiber(const std::string& body) {
  platform_system::Dispatcher dispatcher;
  platform_system::ContextGroup group(dispatcher);
  ParseResult result = ParseResult::Parsed;
  group.spawn([&] {
    try {
      std::istringstream stream(body);
      cn::JsonInputStreamSerializer serializer(stream);
      (void)serializer;
    } catch (const std::exception&) {
      result = ParseResult::Rejected;
    }
  });
  group.wait();
  return result;
}

// Child exits 0 only when the parse is rejected and the process is still alive.
// A fiber overrun kills the child with a signal, which fails the expectation.
void expectRejectedOnFiber(ParseResult (*parse)(const std::string&), const std::string& body) {
  EXPECT_EXIT(
      {
        if (parse(body) == ParseResult::Rejected) {
          _exit(0);
        }
        _exit(2);
      },
      ::testing::ExitedWithCode(0), "");
}

common::JsonValue::Integer innermostInteger(const common::JsonValue& value) {
  const common::JsonValue* current = &value;
  for (;;) {
    if (current->isArray()) {
      current = &current->getArray().at(0);
      continue;
    }
    if (current->isObject()) {
      current = &current->getObject().at("a");
      continue;
    }
    break;
  }
  return current->getInteger();
}

}  // namespace

TEST(JsonNestingDepth, shallow_object_parses_on_payment_fiber) {
  const ParseResult result = parsePaymentBodyOnFiber(nestedObjects(kSafeDepth));
  EXPECT_EQ(result, ParseResult::Parsed);
  common::JsonValue parsed = common::JsonValue::fromString(nestedObjects(kSafeDepth));
  EXPECT_EQ(innermostInteger(parsed), 1);
}

TEST(JsonNestingDepth, shallow_array_parses_on_payment_fiber) {
  const ParseResult result = parsePaymentBodyOnFiber(nestedArrays(kSafeDepth));
  EXPECT_EQ(result, ParseResult::Parsed);
}

TEST(JsonNestingDepth, flat_array_larger_than_deep_payload_parses) {
  // A single array, no nested calls. It is larger than the deep object and deep
  // array bodies, so a document-size cap that still accepts this body does not
  // reject those bodies.
  const std::string body = flatArray(kFlatArrayValues);
  ASSERT_GT(body.size(), nestedArrays(kDeepArrays).size());
  const ParseResult result = parseFromStringOnFiber(body);
  EXPECT_EQ(result, ParseResult::Parsed);
  EXPECT_EQ(common::JsonValue::fromString(body).getArray().size(), static_cast<size_t>(kFlatArrayValues));
}

TEST(JsonNestingDepth, payment_rpc_rejects_deep_objects_on_fiber) {
  const std::string body = nestedObjects(kDeepObjects);
  ASSERT_LT(body.size(), 32u * 1024u);
  expectRejectedOnFiber(parsePaymentBodyOnFiber, body);
}

TEST(JsonNestingDepth, payment_rpc_rejects_deep_arrays_on_fiber) {
  const std::string body = nestedArrays(kDeepArrays);
  ASSERT_LT(body.size(), flatArray(kFlatArrayValues).size());
  expectRejectedOnFiber(parsePaymentBodyOnFiber, body);
}

TEST(JsonNestingDepth, payment_rpc_rejects_mixed_object_array_nesting_on_fiber) {
  expectRejectedOnFiber(parsePaymentBodyOnFiber, mixedObjectsAndArrays(kDeepObjects));
}

TEST(JsonNestingDepth, fromString_rejects_deep_objects_on_fiber) {
  // JsonRpcRequest::parseRequest and loadFromJson both call fromString.
  expectRejectedOnFiber(parseFromStringOnFiber, nestedObjects(kDeepObjects));
}

TEST(JsonNestingDepth, fromString_rejects_deep_arrays_on_fiber) {
  expectRejectedOnFiber(parseFromStringOnFiber, nestedArrays(kDeepArrays));
}

TEST(JsonNestingDepth, stream_serializer_rejects_deep_objects_on_fiber) {
  expectRejectedOnFiber(parseStreamSerializerOnFiber, nestedObjects(kDeepObjects));
}

TEST(JsonNestingDepth, stream_serializer_rejects_deep_arrays_on_fiber) {
  expectRejectedOnFiber(parseStreamSerializerOnFiber, nestedArrays(kDeepArrays));
}
