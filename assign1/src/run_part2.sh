#!/bin/bash
set -e

SOURCE="labcodeParallel.cpp"
BIN="matrixproduct_omp"
RESULTS_DIR="results_part2"

SMALL_SIZES=(1024 1536 2048 2560 3072)
BIG_SIZE=8192
THREADS_PART2=(4 8 12 16 20 24)

mkdir -p "$RESULTS_DIR"
rm -f "$RESULTS_DIR"/*.txt
rm -f output.txt

echo "Compiling..."
g++ -O2 -fopenmp -std=c++17 "$SOURCE" -o "$BIN"

# helps keep runs consistent
export OMP_PROC_BIND=true
export OMP_PLACES=cores

echo "========================================"
echo "Part 2.1 - 4 threads, sizes 1024..3072"
echo "========================================"

echo "Running Version 1 parallel (4 threads)..."
./"$BIN" v1_omp 4 "${SMALL_SIZES[@]}" \
  >> "$RESULTS_DIR/v1_omp_4_small.txt"

echo "Running Version 1 collapse(2) (4 threads)..."
./"$BIN" v1_collapse 4 "${SMALL_SIZES[@]}" \
  >> "$RESULTS_DIR/v1_collapse_4_small.txt"

echo "Running Version 2 parallel (4 threads)..."
./"$BIN" v2_omp 4 "${SMALL_SIZES[@]}" \
  >> "$RESULTS_DIR/v2_omp_4_small.txt"

echo "Running Version 2 simd (4 threads)..."
./"$BIN" v2_simd 4 "${SMALL_SIZES[@]}" \
  >> "$RESULTS_DIR/v2_simd_4_small.txt"

echo "========================================"
echo "Part 2.2 - size 8192, threads 4..24"
echo "========================================"

for t in "${THREADS_PART2[@]}"; do
  echo "Running Version 2 parallel with $t threads..."
  ./"$BIN" v2_omp "$t" "$BIG_SIZE" \
    >> "$RESULTS_DIR/v2_omp_${t}_8192.txt"

  echo "Running Version 2 simd with $t threads..."
  ./"$BIN" v2_simd "$t" "$BIG_SIZE" \
    >> "$RESULTS_DIR/v2_simd_${t}_8192.txt"

  echo "Running Version 2 collapse(2) with $t threads..."
  ./"$BIN" v2_collapse "$t" "$BIG_SIZE" \
    >> "$RESULTS_DIR/v2_collapse_${t}_8192.txt"
done

echo "Done. Results saved in $RESULTS_DIR/"