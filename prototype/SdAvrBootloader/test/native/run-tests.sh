#!/usr/bin/env sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT
c++ -std=c++11 -Wall -Wextra -Werror \
  "$ROOT/SdAvrBootloader/src/IntelHexParser.cpp" \
  "$ROOT/SdAvrBootloader/src/BinaryImage.cpp" \
  "$ROOT/SdAvrBootloader/test/native/test_intel_hex.cpp" \
  "$ROOT/SdAvrBootloader/test/native/test_binary_image.cpp" \
  -o "$OUT"
"$OUT"
