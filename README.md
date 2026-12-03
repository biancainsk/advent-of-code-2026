# Advent of Code 2026 — C++20

## Layout
```
common/aoc.hpp        shared helpers (read_lines, split, ints, run timer)
days/template/        starting point for a new day
days/dayNN/main.cpp   one solution per day
inputs/dayNN.txt      your puzzle input (git-ignored)
scripts/new_day.sh    scaffold a new day
```

## Usage
```bash
scripts/new_day.sh 1                 # creates days/day01 + empty input files
cmake -S . -B build && cmake --build build -j
./build/day01                        # reads inputs/day01.txt
./build/day01 inputs/day01_example.txt
```

Re-run the `cmake -S . -B build` step after adding a new day so it gets picked up.

Puzzle text and inputs are not committed, per the Advent of Code guidelines.
