#!/usr/bin/env bash
set -euo pipefail

# TODO(Teammate 3): Complete E1-E5 automation (at least 5 repeats per configuration,
# with -verbose OFF). Ensure ./registration is built first.

mkdir -p results
rm -f results/E1.csv results/E2.csv results/E3.csv results/E4.csv results/E5.csv

echo "Running Experiment E1 (nosync vs global)..."
# Example template:
# for mode in nosync global; do
#   for s in 2 4 8 16 32; do
#     for db in 0 10; do
#       for run in 1 2 3 4 5; do
#         ./registration -mode="$mode" -students="$s" -db-us="$db" -seconds=2 \
#           -seed=$((325 + run)) -experiment=E1 -param-name="S_db" \
#           -param-value="${s}_${db}" -run="$run" -csv=results/E1.csv >/dev/null
#       done
#     done
#   done
# done

echo "TODO(Teammate 3): Add loops for E2, E3, E4, and E5 writing results/E2.csv..E5.csv."
