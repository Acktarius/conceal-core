// Failing spec for uncapped HTTP parsing used by the RPC server.
// These limits are the contract a fix must enforce while bytes are read.
// A parser that buffers an entire oversized field and only then rejects it
// does not satisfy the consumed-byte checks below.
//
//   body (Content-Length): 8 MiB
//   header name or value:  8 KiB
//   header block:          64 KiB
//   request-line word:     8 KiB (method, URL, version)
//   response status text:  8 KiB
//
// Run: tests/UnitTests/run_http_parser_limits.sh

#include <cstdint>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "HTTP/HttpParser.h"
#include "HTTP/HttpRequest.h"
#include "HTTP/HttpResponse.h"

namespace {

constexpr std::size_t kMaxBodyBytes = 8 * 1024 * 1024;
constexpr std::size_t kMaxHeaderFieldBytes = 8 * 1024;
constexpr std::size_t kMaxHeaderBlockBytes = 64 * 1024;
constexpr std::size_t kMaxRequestWordBytes = 8 * 1024;
constexpr std::size_t kMaxStatusBytes = 8 * 1024;
constexpr std::size_t kStopSlack = 16;
constexpr std::size_t kOversizedField = 64 * 1024;

int g_failed = 0;

class CountingBuf : public std::streambuf {
public:
  explicit CountingBuf(std::string data) : data_(std::move(data)) {
    char* begin = &data_[0];
    setg(begin, begin, begin + data_.size());
  }

  std::size_t consumed() const {
    return static_cast<std::size_t>(gptr() - eback());
  }

private:
  std::string data_;
};

struct RequestParse {
  bool threw = false;
  std::string what;
  std::size_t consumed = 0;
  cn::HttpRequest request;
};

struct ResponseParse {
  bool threw = false;
  std::string what;
  std::size_t consumed = 0;
  cn::HttpResponse response;
};

RequestParse parseRequest(const std::string& payload) {
  CountingBuf buf(payload);
  std::istream in(&buf);
  cn::HttpParser parser;
  RequestParse result;
  try {
    parser.receiveRequest(in, result.request);
  } catch (const std::exception& ex) {
    result.threw = true;
    result.what = ex.what();
  }
  result.consumed = buf.consumed();
  return result;
}

ResponseParse parseResponse(const std::string& payload) {
  CountingBuf buf(payload);
  std::istream in(&buf);
  cn::HttpParser parser;
  ResponseParse result;
  try {
    parser.receiveResponse(in, result.response);
  } catch (const std::exception& ex) {
    result.threw = true;
    result.what = ex.what();
  }
  result.consumed = buf.consumed();
  return result;
}

void expect(const char* name, bool ok, const std::string& detail) {
  if (ok) {
    std::cout << "PASS " << name << "\n";
    return;
  }
  std::cout << "FAIL " << name << " " << detail << "\n";
  ++g_failed;
}

std::string requestMessage(const std::string& method,
                           const std::string& url,
                           const std::string& version,
                           const std::vector<std::pair<std::string, std::string>>& headers,
                           const std::string& body) {
  std::ostringstream out;
  out << method << ' ' << url << ' ' << version << "\r\n";
  for (const auto& header : headers) {
    out << header.first << ": " << header.second << "\r\n";
  }
  out << "\r\n" << body;
  return out.str();
}

std::string responseMessage(const std::string& version,
                            const std::string& status,
                            const std::vector<std::pair<std::string, std::string>>& headers,
                            const std::string& body) {
  std::ostringstream out;
  out << version << ' ' << status << "\r\n";
  for (const auto& header : headers) {
    out << header.first << ": " << header.second << "\r\n";
  }
  out << "\r\n" << body;
  return out.str();
}

bool requestFieldsBounded(const cn::HttpRequest& request) {
  // One byte past the cap may already have been appended when the limit is noticed.
  if (request.getMethod().size() > kMaxRequestWordBytes + 1 || request.getUrl().size() > kMaxRequestWordBytes + 1) {
    return false;
  }
  if (request.getBody().size() > kMaxBodyBytes) {
    return false;
  }
  for (const auto& header : request.getHeaders()) {
    if (header.first.size() > kMaxHeaderFieldBytes + 1 || header.second.size() > kMaxHeaderFieldBytes + 1) {
      return false;
    }
  }
  return true;
}

bool responseFieldsBounded(const cn::HttpResponse& response) {
  if (response.getBody().size() > kMaxBodyBytes) {
    return false;
  }
  for (const auto& header : response.getHeaders()) {
    if (header.first.size() > kMaxHeaderFieldBytes + 1 || header.second.size() > kMaxHeaderFieldBytes + 1) {
      return false;
    }
  }
  return true;
}

std::string detailRequest(const RequestParse& result) {
  std::ostringstream out;
  out << "threw=" << result.threw << " consumed=" << result.consumed
      << " method=" << result.request.getMethod().size()
      << " url=" << result.request.getUrl().size()
      << " body=" << result.request.getBody().size()
      << " headers=" << result.request.getHeaders().size();
  if (result.threw) {
    out << " what=" << result.what;
  }
  return out.str();
}

std::string detailResponse(const ResponseParse& result) {
  std::ostringstream out;
  out << "threw=" << result.threw << " consumed=" << result.consumed
      << " body=" << result.response.getBody().size()
      << " headers=" << result.response.getHeaders().size();
  if (result.threw) {
    out << " what=" << result.what;
  }
  return out.str();
}

void expectRequestAccepted(const char* name, const std::string& payload, std::size_t bodySize) {
  RequestParse result = parseRequest(payload);
  const bool ok = !result.threw && result.request.getBody().size() == bodySize && requestFieldsBounded(result.request);
  expect(name, ok, detailRequest(result));
}

void expectRequestRejectedEarly(const char* name, const std::string& payload, std::size_t maxConsumed) {
  RequestParse result = parseRequest(payload);
  const bool ok = result.threw && result.consumed <= maxConsumed && requestFieldsBounded(result.request) &&
                  result.request.getBody().empty();
  expect(name, ok, detailRequest(result) + " maxConsumed=" + std::to_string(maxConsumed));
}

void expectResponseAccepted(const char* name, const std::string& payload, std::size_t bodySize) {
  ResponseParse result = parseResponse(payload);
  const bool ok = !result.threw && result.response.getBody().size() == bodySize && responseFieldsBounded(result.response);
  expect(name, ok, detailResponse(result));
}

void expectResponseRejectedEarly(const char* name, const std::string& payload, std::size_t maxConsumed) {
  ResponseParse result = parseResponse(payload);
  const bool ok = result.threw && result.consumed <= maxConsumed && responseFieldsBounded(result.response) &&
                  result.response.getBody().empty();
  expect(name, ok, detailResponse(result) + " maxConsumed=" + std::to_string(maxConsumed));
}

std::size_t headerBlockEnd(const std::string& payload) {
  const std::size_t pos = payload.find("\r\n\r\n");
  if (pos == std::string::npos) {
    throw std::logic_error("test payload is missing the header terminator");
  }
  return pos + 4;
}

void testSmallRequestAccepted() {
  const std::string payload = requestMessage("POST", "/json_rpc", "HTTP/1.1", {{"Content-Length", "2"}}, "{}");
  expectRequestAccepted("SmallRequestAccepted", payload, 2);
}

void testRequestBodyAtLimitAccepted() {
  const std::string body(kMaxBodyBytes, 'B');
  const std::string payload =
      requestMessage("POST", "/json_rpc", "HTTP/1.1", {{"Content-Length", std::to_string(kMaxBodyBytes)}}, body);
  expectRequestAccepted("RequestBodyAtLimitAccepted", payload, kMaxBodyBytes);
}

void testRequestBodyJustOverLimitDoesNotReadBody() {
  const std::string body(kMaxBodyBytes + 1, 'B');
  const std::string payload = requestMessage(
      "POST", "/json_rpc", "HTTP/1.1", {{"Content-Length", std::to_string(kMaxBodyBytes + 1)}}, body);
  expectRequestRejectedEarly("RequestBodyJustOverLimitDoesNotReadBody", payload, headerBlockEnd(payload));
}

void testRequestBodyDeclaredFarAboveLimitDoesNotReadSuppliedBytes() {
  const std::string body(kOversizedField, 'B');
  const std::string payload =
      requestMessage("POST", "/json_rpc", "HTTP/1.1", {{"Content-Length", "1073741824"}}, body);
  expectRequestRejectedEarly(
      "RequestBodyDeclaredFarAboveLimitDoesNotReadSuppliedBytes", payload, headerBlockEnd(payload));
}

void testNegativeContentLengthDoesNotReadBody() {
  const std::string body(kOversizedField, 'B');
  const std::string payload = requestMessage("POST", "/json_rpc", "HTTP/1.1", {{"Content-Length", "-1"}}, body);
  expectRequestRejectedEarly("NegativeContentLengthDoesNotReadBody", payload, headerBlockEnd(payload));
}

void testLeadingZerosContentLengthAboveLimitDoesNotReadBody() {
  const std::string body(32 * 1024, 'B');
  const std::string payload =
      requestMessage("POST", "/json_rpc", "HTTP/1.1", {{"Content-Length", "000000001073741824"}}, body);
  expectRequestRejectedEarly("LeadingZerosContentLengthAboveLimitDoesNotReadBody", payload, headerBlockEnd(payload));
}

void testHeaderValueAtLimitAccepted() {
  const std::string payload = requestMessage(
      "POST", "/json_rpc", "HTTP/1.1", {{"X-Field", std::string(kMaxHeaderFieldBytes, 'v')}, {"Content-Length", "0"}}, "");
  expectRequestAccepted("HeaderValueAtLimitAccepted", payload, 0);
}

void testHeaderValueFarAboveLimitStopsEarly() {
  const std::string requestLine = "POST /json_rpc HTTP/1.1\r\n";
  const std::string name = "X-Field: ";
  const std::string payload = requestLine + name + std::string(kOversizedField, 'v') + "\r\nContent-Length: 0\r\n\r\n";
  const std::size_t valueStart = requestLine.size() + name.size();
  expectRequestRejectedEarly(
      "HeaderValueFarAboveLimitStopsEarly", payload, valueStart + kMaxHeaderFieldBytes + kStopSlack);
}

void testHeaderNameAtLimitAccepted() {
  const std::string payload = requestMessage(
      "POST", "/json_rpc", "HTTP/1.1", {{std::string(kMaxHeaderFieldBytes, 'N'), "v"}, {"Content-Length", "0"}}, "");
  expectRequestAccepted("HeaderNameAtLimitAccepted", payload, 0);
}

void testHeaderNameFarAboveLimitStopsEarly() {
  const std::string requestLine = "POST /json_rpc HTTP/1.1\r\n";
  const std::string payload = requestLine + std::string(kOversizedField, 'N') + ": v\r\nContent-Length: 0\r\n\r\n";
  expectRequestRejectedEarly(
      "HeaderNameFarAboveLimitStopsEarly", payload, requestLine.size() + kMaxHeaderFieldBytes + kStopSlack);
}

void testHeaderBlockUnderLimitAccepted() {
  std::vector<std::pair<std::string, std::string>> headers;
  std::size_t blockBytes = 0;
  for (int i = 0; blockBytes + 32 < kMaxHeaderBlockBytes - 64; ++i) {
    const std::string name = "H" + std::to_string(i);
    const std::string line = name + ": v\r\n";
    blockBytes += line.size();
    headers.emplace_back(name, "v");
  }
  headers.emplace_back("Content-Length", "0");
  const std::string payload = requestMessage("POST", "/json_rpc", "HTTP/1.1", headers, "");
  expectRequestAccepted("HeaderBlockUnderLimitAccepted", payload, 0);
}

void testHeaderBlockFarAboveLimitStopsEarly() {
  const std::string requestLine = "POST /json_rpc HTTP/1.1\r\n";
  std::string headers;
  while (headers.size() < 200 * 1024) {
    headers += "H" + std::to_string(headers.size()) + ": v\r\n";
  }
  const std::string payload = requestLine + headers + "\r\n";
  expectRequestRejectedEarly(
      "HeaderBlockFarAboveLimitStopsEarly", payload, requestLine.size() + kMaxHeaderBlockBytes + kStopSlack);
}

void testMethodAtLimitAccepted() {
  const std::string payload =
      requestMessage(std::string(kMaxRequestWordBytes, 'M'), "/json_rpc", "HTTP/1.1", {{"Content-Length", "0"}}, "");
  expectRequestAccepted("MethodAtLimitAccepted", payload, 0);
}

void testMethodFarAboveLimitStopsEarly() {
  const std::string payload = std::string(kOversizedField, 'M') + " /json_rpc HTTP/1.1\r\nContent-Length: 0\r\n\r\n";
  expectRequestRejectedEarly("MethodFarAboveLimitStopsEarly", payload, kMaxRequestWordBytes + kStopSlack);
}

void testUrlAtLimitAccepted() {
  const std::string payload =
      requestMessage("POST", std::string(kMaxRequestWordBytes, 'U'), "HTTP/1.1", {{"Content-Length", "0"}}, "");
  expectRequestAccepted("UrlAtLimitAccepted", payload, 0);
}

void testUrlFarAboveLimitStopsEarly() {
  const std::string prefix = "POST ";
  const std::string payload = prefix + std::string(kOversizedField, 'U') + " HTTP/1.1\r\nContent-Length: 0\r\n\r\n";
  expectRequestRejectedEarly("UrlFarAboveLimitStopsEarly", payload, prefix.size() + kMaxRequestWordBytes + kStopSlack);
}

void testVersionAtLimitAccepted() {
  const std::string payload =
      requestMessage("POST", "/json_rpc", std::string(kMaxRequestWordBytes, 'V'), {{"Content-Length", "0"}}, "");
  expectRequestAccepted("VersionAtLimitAccepted", payload, 0);
}

void testVersionFarAboveLimitStopsEarly() {
  const std::string prefix = "POST /json_rpc ";
  const std::string payload = prefix + std::string(kOversizedField, 'V') + "\r\nContent-Length: 0\r\n\r\n";
  expectRequestRejectedEarly(
      "VersionFarAboveLimitStopsEarly", payload, prefix.size() + kMaxRequestWordBytes + kStopSlack);
}

void testSmallResponseAccepted() {
  const std::string payload = responseMessage("HTTP/1.1", "200 OK", {{"Content-Length", "2"}}, "{}");
  expectResponseAccepted("SmallResponseAccepted", payload, 2);
}

void testResponseStatusAtLimitAccepted() {
  std::string status(kMaxStatusBytes, 'x');
  status.replace(0, 4, "401 ");
  const std::string payload = responseMessage("HTTP/1.1", status, {{"Content-Length", "0"}}, "");
  expectResponseAccepted("ResponseStatusAtLimitAccepted", payload, 0);
}

void testResponseStatusFarAboveLimitStopsEarly() {
  const std::string prefix = "HTTP/1.1 ";
  std::string status(kOversizedField, 'x');
  status.replace(0, 4, "401 ");
  const std::string payload = prefix + status + "\r\nContent-Length: 0\r\n\r\n";
  expectResponseRejectedEarly(
      "ResponseStatusFarAboveLimitStopsEarly", payload, prefix.size() + kMaxStatusBytes + kStopSlack);
}

void testResponseVersionFarAboveLimitStopsEarly() {
  const std::string payload =
      "HTTP/" + std::string(kOversizedField, 'A') + " 200 OK\r\nContent-Length: 0\r\n\r\n";
  expectResponseRejectedEarly("ResponseVersionFarAboveLimitStopsEarly", payload, kMaxRequestWordBytes + kStopSlack);
}

void testResponseHeaderValueFarAboveLimitStopsEarly() {
  const std::string prefix = "HTTP/1.1 200 OK\r\nX-Field: ";
  const std::string payload = prefix + std::string(kOversizedField, 'v') + "\r\nContent-Length: 0\r\n\r\n";
  expectResponseRejectedEarly(
      "ResponseHeaderValueFarAboveLimitStopsEarly", payload, prefix.size() + kMaxHeaderFieldBytes + kStopSlack);
}

void testResponseBodyJustOverLimitDoesNotReadBody() {
  const std::string body(kMaxBodyBytes + 1, 'B');
  const std::string payload =
      responseMessage("HTTP/1.1", "200 OK", {{"Content-Length", std::to_string(kMaxBodyBytes + 1)}}, body);
  expectResponseRejectedEarly("ResponseBodyJustOverLimitDoesNotReadBody", payload, headerBlockEnd(payload));
}

void testResponseBodyDeclaredFarAboveLimitDoesNotReadSuppliedBytes() {
  const std::string body(kOversizedField, 'B');
  const std::string payload = responseMessage("HTTP/1.1", "200 OK", {{"Content-Length", "1073741824"}}, body);
  expectResponseRejectedEarly(
      "ResponseBodyDeclaredFarAboveLimitDoesNotReadSuppliedBytes", payload, headerBlockEnd(payload));
}

void testResponseNegativeContentLengthDoesNotReadBody() {
  const std::string body(kOversizedField, 'B');
  const std::string payload = responseMessage("HTTP/1.1", "200 OK", {{"Content-Length", "-1"}}, body);
  expectResponseRejectedEarly("ResponseNegativeContentLengthDoesNotReadBody", payload, headerBlockEnd(payload));
}

void testLastContentLengthWinsAndStillRejects() {
  const std::string body(kOversizedField, 'B');
  const std::string payload = requestMessage(
      "POST",
      "/json_rpc",
      "HTTP/1.1",
      {{"Content-Length", "1"}, {"Content-Length", "1073741824"}},
      body);
  expectRequestRejectedEarly("LastContentLengthWinsAndStillRejects", payload, headerBlockEnd(payload));
}

}  // namespace

int main() {
  testSmallRequestAccepted();
  testRequestBodyAtLimitAccepted();
  testRequestBodyJustOverLimitDoesNotReadBody();
  testRequestBodyDeclaredFarAboveLimitDoesNotReadSuppliedBytes();
  testNegativeContentLengthDoesNotReadBody();
  testLeadingZerosContentLengthAboveLimitDoesNotReadBody();
  testHeaderValueAtLimitAccepted();
  testHeaderValueFarAboveLimitStopsEarly();
  testHeaderNameAtLimitAccepted();
  testHeaderNameFarAboveLimitStopsEarly();
  testHeaderBlockUnderLimitAccepted();
  testHeaderBlockFarAboveLimitStopsEarly();
  testMethodAtLimitAccepted();
  testMethodFarAboveLimitStopsEarly();
  testUrlAtLimitAccepted();
  testUrlFarAboveLimitStopsEarly();
  testVersionAtLimitAccepted();
  testVersionFarAboveLimitStopsEarly();
  testSmallResponseAccepted();
  testResponseStatusAtLimitAccepted();
  testResponseStatusFarAboveLimitStopsEarly();
  testResponseVersionFarAboveLimitStopsEarly();
  testResponseHeaderValueFarAboveLimitStopsEarly();
  testResponseBodyJustOverLimitDoesNotReadBody();
  testResponseBodyDeclaredFarAboveLimitDoesNotReadSuppliedBytes();
  testResponseNegativeContentLengthDoesNotReadBody();
  testLastContentLengthWinsAndStillRejects();

  if (g_failed != 0) {
    std::cout << g_failed << " test(s) failed\n";
    return 1;
  }
  std::cout << "all tests passed\n";
  return 0;
}
