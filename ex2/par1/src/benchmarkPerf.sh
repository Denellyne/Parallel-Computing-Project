#!/bin/bash

inputs=(../tests/input*)
results="./data.txt"
echo "" >"$results"

make clean && make tracer
clear
for cores in {1,2,4,8,16}; do
  echo "Running with $cores cores" >> "$results"
  for ((i = 0; i < ${#inputs[@]}; i++)); do
    inputFile=$(basename "${inputs[$i]}")
    totalTime=0
    totalSequentialTime=0
    totalParallelTime=0
    for ((it = 0; it < 10; it++)); do
      {
        read -r currentTime
        read -r currentSequentialTime
        read -r currentParallelTime
      }< <(OMP_NUM_THREADS="$cores" ../bin/main <"${inputs[$i]}" 2>&1 | grep -oP '(?:Total|Sequential \([^)]+\)|Parallel \([^)]+\)): \K[0-9.]+')
      totalTime=$(echo "scale=9;  $totalTime + $currentTime" | bc -l)
      totalSequentialTime=$(echo "scale=9;  $totalSequentialTime + $currentSequentialTime" | bc -l)
      totalParallelTime=$(echo "scale=9;  $totalParallelTime + $currentParallelTime" | bc -l)
    done
    totalTime=$(echo "scale=9; $totalTime / 10.0" | bc -l)
    totalSequentialTime=$(echo "scale=9; $totalSequentialTime / 10.0" | bc -l)
    totalParallelTime=$(echo "scale=9; $totalParallelTime / 10.0" | bc -l)

    echo "$inputFile took an average of $totalTime seconds in 10 tests - Sequential $totalSequentialTime seconds - Parallel $totalParallelTime seconds " >>"$results"
  done
  printf "\n\n\n" >> "$results"

done


cat "$results"
