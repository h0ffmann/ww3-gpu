#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail

mode=$1
threads=$2
output=$3
cd "$(dirname "${BASH_SOURCE[0]}")/.."

# Override source settings so an edited notebook cannot silently enable a live run.
params=(-y '{"RUN_SMOKE": false, "COMPARE_BASELINES": false, "EXISTING_RUN": null}')
case "$mode" in
    archive) params+=(-p RUN_BENCHMARK False -p USE_CUDA False) ;;
    cpu|cuda)
        if ! [[ "$threads" =~ ^[1-9][0-9]*$ ]]; then
            echo "notebook-24h: threads must be a positive integer" >&2
            exit 64
        fi
        params+=(-p RUN_BENCHMARK True -p THREADS "$threads")
        if [[ "$mode" == cuda ]]; then
            params+=(-p USE_CUDA True)
        else
            params+=(-p USE_CUDA False)
        fi
        ;;
    *)
        echo "notebook-24h: select archive, cpu or cuda" >&2
        exit 64
        ;;
esac

output="${output:-build/notebooks/24h-quarter-degree/executed-$mode.ipynb}"
input=notebooks/24h-quarter-degree-benchmark.ipynb
if [[ "$output" -ef "$input" ]]; then
    echo "notebook-24h: choose an output separate from the notebook source" >&2
    exit 64
fi
mkdir -p -- "$(dirname -- "$output")"
exec uv run --locked --project notebooks --python 3.12 python -m papermill "$input" "$output" --kernel python3 "${params[@]}"
