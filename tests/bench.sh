#!/usr/bin/env bash
# Runs the order book RUNS times on each data file and reports the median
# parse time, match time and total time. Parse time is total minus match.
# Also checks that every run of a file gives the same trade count and checksum.
#
# usage: tests/bench.sh [runs] [sizes...]
#   tests/bench.sh                 # 5 runs each of 1k 10k 100k 1m 10m
#   tests/bench.sh 7 1k 100k 1m    # 7 runs, only those sizes
#   PREFIX=mixed tests/bench.sh    # data/binary/mixed_<size>.bin instead of orders_<size>.bin
# The .bin files are made from the .txt files with convert.
# env:   BIN=path/to/orderbook  DATA=path/to/data-dir  PREFIX=file-name-prefix (default orders)  EXT=file-extension (default bin)
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${BIN:-$ROOT/cmake-build-release/orderbook}"
DATA="${DATA:-$ROOT/data/binary}"
PREFIX="${PREFIX:-orders}"
EXT="${EXT:-bin}"
RUNS="${1:-5}"
shift || true
SIZES=("$@")
[[ ${#SIZES[@]} -eq 0 ]] && SIZES=(1k 10k 100k 1m 10m)

if [[ ! -x "$BIN" ]]; then
    echo "binary not found: $BIN" >&2
    exit 1
fi

echo "machine:  $(uname -srm), $(nproc) cores"
grep -m1 'model name' /proc/cpuinfo 2>/dev/null | sed 's/.*: /cpu:      /'
sysctl -n machdep.cpu.brand_string 2>/dev/null | sed 's/^/cpu:      /'
echo "compiler: $(c++ --version | head -1)"
echo "runs:     $RUNS per size (median reported)"
echo "files:    $DATA/${PREFIX}_<size>.$EXT"
echo

printf '| %-6s | %10s | %10s | %10s | %10s | %12s | %8s | %20s |\n' \
    size commands "parse s" "match s" "total s" "total cmd/s" trades checksum
printf '|%s|%s|%s|%s|%s|%s|%s|%s|\n' \
    -------- ------------ ------------ ------------ ------------ -------------- ---------- ----------------------

TIMES="$(mktemp)"
trap 'rm -f "$TIMES"' EXIT

# median of the values on stdin
median() {
    sort -g | awk '{a[NR]=$1} END {if (NR % 2) print a[(NR+1)/2]; else print (a[NR/2] + a[NR/2+1]) / 2}'
}

for size in "${SIZES[@]}"; do
    file="$DATA/${PREFIX}_$size.$EXT"
    if [[ ! -f "$file" ]]; then
        echo "missing $file, skipping" >&2
        continue
    fi

    parse=()
    match=()
    total=()
    ref=""
    for ((r = 1; r <= RUNS; r++)); do
        # stdout has the summary and checksum, stderr has match_seconds and total_seconds
        out="$("$BIN" "$file" 2>"$TIMES")" || { cat "$TIMES" >&2; echo "run failed on $file" >&2; exit 1; }
        match+=("$(awk '$1 == "match_seconds" {print $2}' "$TIMES")")
        total+=("$(awk '$1 == "total_seconds" {print $2}' "$TIMES")")
        parse+=("$(awk -v t="${total[-1]}" -v m="${match[-1]}" 'BEGIN {print t - m}')")
        if [[ -z "$ref" ]]; then
            ref="$out"
        elif [[ "$out" != "$ref" ]]; then
            echo "MISMATCH on $file run $r: output differs from run 1" >&2
            exit 1
        fi
        echo "  $size run $r/$RUNS: parse ${parse[-1]}s match ${match[-1]}s total ${total[-1]}s" >&2
    done

    # every command counts: adds, cancels and modifies
    commands="$(awk '/^(orders|cancels|modifies) / {n += $2} END {print n}' <<< "$ref")"
    trades="$(awk '/^trades/ {print $2}' <<< "$ref")"
    checksum="$(awk '/^checksum/ {print $2}' <<< "$ref")"
    parse_med="$(printf '%s\n' "${parse[@]}" | median)"
    match_med="$(printf '%s\n' "${match[@]}" | median)"
    total_med="$(printf '%s\n' "${total[@]}" | median)"
    rate="$(awk -v n="$commands" -v t="$total_med" 'BEGIN {printf "%.0f", n / t}')"

    printf '| %-6s | %10s | %10.4g | %10.4g | %10.4g | %12s | %8s | %20s |\n' \
        "$size" "$commands" "$parse_med" "$match_med" "$total_med" "$rate" "$trades" "$checksum"
done
