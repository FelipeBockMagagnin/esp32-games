#!/bin/sh
# Builds the logic (src/grid/) and the save store for the PC against tools/stub/, and runs
# tools/test.cpp
set -e
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/dobra-test"
g++ -std=c++17 -O1 -Wall -Wextra -I tools/stub -I ../../lib/dotcore/src -o "$out" tools/test.cpp src/grid/*.cpp ../../lib/dotcore/src/SlotStore.cpp
"$out"
