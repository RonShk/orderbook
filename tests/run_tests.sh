#!/usr/bin/env bash
# Converts every tests/cases/<name>.txt to binary, runs it through the order book and diffs the output
# against tests/cases/<name>.expected. Exits non-zero if any case differs.
#
# usage: tests/run_tests.sh [path-to-orderbook-binary]
#        (default: cmake-build-release/orderbook; convert is expected next to it)
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$ROOT/cmake-build-release/orderbook}"
CONVERT="$(dirname "$BIN")/convert"

if [[ ! -x "$BIN" ]]; then
    echo "binary not found: $BIN (build first, see README in tests/)" >&2
    exit 1
fi

if [[ ! -x "$CONVERT" ]]; then
    echo "convert not found: $CONVERT (build first, see README in tests/)" >&2
    exit 1
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

pass=0
fail=0
for input in "$ROOT"/tests/cases/*.txt; do
    name="$(basename "$input" .txt)"
    expected="${input%.txt}.expected"
    if [[ ! -f "$expected" ]]; then
        echo "SKIP $name (no .expected file)"
        continue
    fi

    bin_file="$TMP/$name.bin"
    if ! "$CONVERT" "$input" "$bin_file" > /dev/null; then
        echo "FAIL $name (convert failed)"
        fail=$((fail + 1))
        continue
    fi

    if diff -u "$expected" <("$BIN" "$bin_file" --print-trades --print-book 2>/dev/null) > "$TMP/diff"; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        sed 's/^/    /' "$TMP/diff"
        fail=$((fail + 1))
    fi
done

echo "$pass passed, $fail failed"
[[ $fail -eq 0 ]]
