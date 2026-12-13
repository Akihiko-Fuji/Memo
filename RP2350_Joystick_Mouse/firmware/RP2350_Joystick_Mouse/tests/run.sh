#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Itests/stubs tests/test_sketch.cpp -o "$out/sketch"
"$out/sketch"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -IRP2350_Joystick_Mouse_v04 tests/test_drift.cpp -o "$out/drift"
"$out/drift"
