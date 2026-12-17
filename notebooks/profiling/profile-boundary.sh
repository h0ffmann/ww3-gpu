#!/usr/bin/env bash
# Run from a fresh output directory with runF and runK built there.
set -euo pipefail
mask=${1:?Pass the path to mask.inp}
(( $# >= 2 )) || { echo "Specify F or K after the mask" >&2; exit 2; }
for x in "${@:2}"; do
  [[ $x == F || $x == K ]] || exit 2
  for r in 1 2 3; do
    "./run$x" "$mask" > "$x-$r.us"
    nsys profile --trace=cuda,nvtx --sample=none --cpuctxsw=none \
      --export=sqlite -o "$x-$r" "./run$x" "$mask" > "$x-$r.log" 2>&1
  done
  opts=(--clock-control none --cache-control none --launch-skip 20 --launch-count 5)
  if ! ncu "${opts[@]}" --set basic -o "$x-basic" "./run$x" "$mask" > "$x-basic.log" 2>&1 || grep -q ERR_NVGPUCTRPERM "$x-basic.log"; then
    grep -q ERR_NVGPUCTRPERM "$x-basic.log" || exit 1
    ncu "${opts[@]}" --section LaunchStats -o "$x-launch" "./run$x" "$mask" > "$x-launch.log" 2>&1 || grep -q ERR_NVGPUCTRPERM "$x-launch.log"
  fi
done
