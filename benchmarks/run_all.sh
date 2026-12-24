#!/usr/bin/env bash
# run_all.sh - Linux / macOS / WSL. Runs every (structure, N) combination 3 times.
# Build first:  g++ -std=c++17 -O2 -o benchmark benchmarks/benchmark.cpp
set -e
exe=./benchmark; data=data/variants_100k.csv; out=benchmarks/results/results.csv
[ -x "$exe" ]  || { echo "build ./benchmark first (see header of this script)"; exit 1; }
[ -f "$data" ] || { echo "missing $data - run: ./gen 100000 42 $data"; exit 1; }
mkdir -p benchmarks/results
$exe --header-only > "$out"
for rep in 1 2 3; do for n in 10000 25000 50000 100000; do for s in list avl hash; do
  echo "rep $rep  N=$n  $s"; $exe $s $n $data 42 >> "$out"
done; done; done
echo "done -> $out"
