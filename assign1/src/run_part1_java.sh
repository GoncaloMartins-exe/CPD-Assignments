#!/bin/bash
set -e

JAVA_SOURCE="LabCode.java"
JAVA_CLASS="LabCode"

RESULTS_DIR="results_java"
SIZES=(1024 1536 2048 2560 3072)

mkdir -p "$RESULTS_DIR"
rm -f "$RESULTS_DIR"/*.txt

echo "Compiling Java program..."
javac "$JAVA_SOURCE"

echo "Running Java OnMult tests..."

for n in "${SIZES[@]}"
do
    echo "OnMult size $n"
    java -cp . "$JAVA_CLASS" normal "$n" \
        >> "$RESULTS_DIR/java_onmult.txt"
done


echo "Running Java OnMultLine tests..."

for n in "${SIZES[@]}"
do
    echo "OnMultLine size $n"
    java -cp . "$JAVA_CLASS" line "$n" \
        >> "$RESULTS_DIR/java_onmultline.txt"
done

echo "Java experiments finished."
echo "Results saved in $RESULTS_DIR"