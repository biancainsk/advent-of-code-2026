#!/usr/bin/env bash
# Usage: scripts/new_day.sh 3   -> creates days/day03 from the template
set -euo pipefail
cd "$(dirname "$0")/.."
n=$(printf "%02d" "$1")
dir="days/day$n"
if [[ -e "$dir" ]]; then echo "$dir already exists"; exit 1; fi
mkdir -p "$dir"
sed "s/Day NN/Day $n/" days/template/main.cpp > "$dir/main.cpp"
touch "inputs/day$n.txt" "inputs/day${n}_example.txt"
echo "Created $dir (paste your input into inputs/day$n.txt), then re-run cmake."
