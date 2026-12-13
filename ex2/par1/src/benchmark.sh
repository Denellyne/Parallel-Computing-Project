#!/bin/bash

inputs=(../tests/input*)
results="./data.txt"
echo "" >"$results"

make clean && make BFLAGS="-DBENCHMARK" build
clear
for cores in {1,2,4,8,16}; do
  echo "Running with $cores cores" >> "$results"
  for ((i = 0; i < ${#inputs[@]}; i++)); do
    inputFile=$(basename "${inputs[$i]}")
    output="./out:$inputFile"
    totalTime=0
    for ((it = 0; it < 10; it++)); do
      OMP_NUM_THREADS="$cores" ../bin/main <"${inputs[$i]}" >"$output" 2>&1
      currentTime=$(tail -n 1 "$output" | grep -Eo "[[:digit:]]*[.][[:digit:]]*")
      totalTime=$(echo "scale=9;  $totalTime + $currentTime" | bc -l)
    done
    totalTime=$(echo "scale=9; $totalTime / 10.0" | bc -l)

    echo "$inputFile took an average of $totalTime seconds in 10 tests" >>"$results"
  done

done


cat "$results"
rm ./out*
