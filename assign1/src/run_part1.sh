#!/bin/bash
set -e

SOURCE="labcode.cpp"
BIN="matrixproduct"
RESULTS_DIR="results"

SMALL_SIZES=(1024 1536 2048 2560 3072)
LARGE_SIZES=(4096 6144 8192 10240)
BLOCK_SIZES=(128 256 512)

PERF_EVENTS="cycles,instructions,cache-references,cache-misses,branches,branch-misses"

mkdir -p "$RESULTS_DIR"
rm -f "$RESULTS_DIR"/*.txt
rm -f output.txt

echo "Compiling..."
g++ -O2 -std=c++17 "$SOURCE" -o "$BIN"

echo "Running normal version (1024..3072)..."
perf stat -e "$PERF_EVENTS" ./"$BIN" normal "${SMALL_SIZES[@]}" \
  >> "$RESULTS_DIR/onmult_small.txt" 2>&1

echo "Running line version (1024..3072)..."
perf stat -e "$PERF_EVENTS" ./"$BIN" line "${SMALL_SIZES[@]}" \
  >> "$RESULTS_DIR/onmultline_small.txt" 2>&1

echo "Running line version (4096..10240)..."
perf stat -e "$PERF_EVENTS" ./"$BIN" line "${LARGE_SIZES[@]}" \
  >> "$RESULTS_DIR/onmultline_large.txt" 2>&1

for block in "${BLOCK_SIZES[@]}"; do
  echo "Running block version with block size $block..."
  perf stat -e "$PERF_EVENTS" ./"$BIN" block "$block" "${LARGE_SIZES[@]}" \
    >> "$RESULTS_DIR/onmultblock_${block}.txt" 2>&1
done

echo "Done. Results saved in $RESULTS_DIR/"