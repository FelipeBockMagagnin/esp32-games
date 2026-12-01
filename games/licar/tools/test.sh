#!/bin/sh
# Builds the game and the data file for the PC with the firmware's settings, and runs tools/test.cpp
set -e
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/licar-test"
g++ -std=c++17 -O1 -w -I src -o "$out" tools/test.cpp
"$out"
