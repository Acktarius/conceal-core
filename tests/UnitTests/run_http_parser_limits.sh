#!/bin/sh
# Compile and run the HTTP parser limit tests against the sources in this tree.
# The suite is expected to fail until the parser enforces the limits named in
# tests/UnitTests/HttpParserLimits.cpp.
set -eu
ROOT="$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)"
OUT="${TMPDIR:-/tmp}/http_parser_limit_tests"
g++ -std=c++11 -O2 -I"$ROOT/src" -o "$OUT" \
  "$ROOT/tests/UnitTests/HttpParserLimits.cpp" \
  "$ROOT/src/HTTP/HttpParser.cpp" \
  "$ROOT/src/HTTP/HttpRequest.cpp" \
  "$ROOT/src/HTTP/HttpResponse.cpp" \
  "$ROOT/src/HTTP/HttpParserErrorCodes.cpp"
set +e
"$OUT"
status=$?
set -e
rm -f "$OUT"
exit "$status"
