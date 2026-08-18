#!/usr/bin/env bash
# ALLEY CAT -- build + full verification.
#
# Compiles the engine-agnostic gameplay core with the standalone toolchain,
# runs the unit-level falsification suite (GDD section O), then boots the
# playable harness and runs the end-to-end playtest against it.
#
# This is the gate. A non-zero exit means a design claim failed its test, and
# per GDD O the system gets changed -- not the test.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC="$ROOT/Game/Source/AlleyCat"
OUT="${TMPDIR:-/tmp}/alleycat"
PORT="${PORT:-8080}"

mkdir -p "$OUT"

echo "==> Building gameplay core + verification suite"
g++ -std=c++17 -O1 -Wall -Wextra -Werror \
    -o "$OUT/actests" "$SRC"/Core/*.cpp "$SRC"/Tests/ACTests.cpp

echo "==> Building playable harness"
g++ -std=c++17 -O2 -Wall -Wextra \
    -o "$OUT/acserver" "$SRC"/Core/*.cpp "$SRC"/Playable/server.cpp -pthread

echo
echo "==> Unit / systemic verification (GDD O)"
"$OUT/actests"

echo
echo "==> End-to-end playtest"
"$OUT/acserver" "$PORT" "$SRC/Playable" >"$OUT/server.log" 2>&1 &
SERVER_PID=$!
trap 'kill $SERVER_PID 2>/dev/null || true' EXIT
sleep 1
PORT="$PORT" python3 "$ROOT/Game/Scripts/playtest.py"

echo
echo "==> ALL GATES PASSED"
