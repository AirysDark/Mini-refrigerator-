#!/usr/bin/env sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)"
HEX_OUT="$(mktemp)"
BIN_OUT="$(mktemp)"
trap 'rm -f "$HEX_OUT" "$BIN_OUT"' EXIT
c++ -std=c++11 -Wall -Wextra -Werror \
  "$ROOT/SdAvrBootloader/src/IntelHexParser.cpp" \
  "$ROOT/SdAvrBootloader/test/native/test_intel_hex.cpp" \
  -o "$HEX_OUT"
"$HEX_OUT"
c++ -std=c++11 -Wall -Wextra -Werror \
  "$ROOT/SdAvrBootloader/src/BinaryImage.cpp" \
  "$ROOT/SdAvrBootloader/test/native/test_binary_image.cpp" \
  -o "$BIN_OUT"
"$BIN_OUT"
