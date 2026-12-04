#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
usage() {
  echo "Usage: just compare-ww3-gpu [smoke|coast|full|--case DIR]" >&2
}
case "${1:-smoke}" in
  -h|--help) usage; exit 0 ;;
  smoke|coast|full) [ "$#" -le 1 ] || { usage; exit 64; }; case_name="${1:-smoke}" ;;
  --case)
    if [ "$#" -ne 2 ] || [ ! -f "$2/ww3_grid.nml" ] || [ ! -f "$2/ww3_shel.nml" ]; then
      usage
      exit 64
    fi
    input="$(cd "$2" && pwd -P)"
    case_name=staged-case
    ;;
  *) usage; exit 64 ;;
esac

if [ -n "${WW3GPU_CASE_HOOK:-}${WW3GPU_PREBUILT:-}${WW3GPU_KOKKOS_PREFIX:-}" ]; then
  echo "compare-ww3-gpu: use source builds and put all case inputs in the case directory" >&2
  exit 64
fi

runs="$(mktemp -d "${TMPDIR:-/tmp}/ww3-gpu-compare.XXXXXXXX")"
runs="$(cd "$runs" && pwd -P)"
echo "CPU and CUDA results will be saved in $runs"
case_args=("$case_name")
if [ -n "${input:-}" ]; then
  # Take one snapshot, including any forcing files reached through symlinks.
  if [[ "$runs/" == "${input%/}/"* ]]; then
    echo "compare-ww3-gpu: set TMPDIR outside the input directory" >&2
    exit 64
  fi
  cp -aL -- "$input" "$runs/$case_name"
  case_args=(--case "$runs/$case_name")
fi

parts="${WW3GPU_COMPARE_PARTS:-resident}"
runner="$root/scripts/ww3-gpu.sh"
run() {
  local -a env_args=("WW3GPU_RUNS=$runs")
  if [ "$1" = cpu ]; then
    env_args=(-u WW_KOKKOS_XYP3_DEVICE_MPI "${env_args[@]}")
  fi
  env "${env_args[@]}" bash "$runner" --ww3-gpu "${case_args[@]}" "--$1" --kokkos "$parts" 2>&1 |
    tee "$runs/$1.log"
}
run cpu
gpu_status=0
run gpu || gpu_status=$?

cpu="$runs/ww3-gpu-$case_name-openmp/kokkos"
gpu="$runs/ww3-gpu-$case_name-cuda/kokkos"
if [ ! -s "$cpu/ww3_shel.wall" ] || [ ! -s "$gpu/ww3_shel.wall" ]; then
  echo "compare-ww3-gpu: both Kokkos runs must finish before comparison" >&2
  if [ "$gpu_status" -ne 0 ]; then exit "$gpu_status"; fi
  exit 1
fi

printf '\nCase %s | switch %s | MPI ranks %s | Kokkos parts %s\n' \
  "$case_name" "${WW3GPU_SWITCH:-switch_lab_ompg}" "${WW3GPU_MPI_RANKS:-1}" "$parts"
printf '%-12s %12s %12s\n' 'ww3_shel' 'CPU (s)' 'CUDA (s)'
printf '%-12s %12s %12s\n' 'Elapsed' "$(cat "$cpu/ww3_shel.wall")" "$(cat "$gpu/ww3_shel.wall")"
echo "CPU results:  $cpu"
echo "CUDA results: $gpu"

nccmp="$root/kokkos/build/openmp-release/tools/nccmp-tol/nccmp-tol"
tolerances="$root/kokkos/tools/nccmp-tol/tolerances.txt"
shopt -s nullglob
cpu_outputs=("$cpu"/ww3.*nc)
gpu_outputs=("$gpu"/ww3.*nc)
if [ "${#cpu_outputs[@]}" -eq 0 ] || [ "${#gpu_outputs[@]}" -eq 0 ]; then
  echo "compare-ww3-gpu: a run produced no NetCDF results" >&2
  exit 1
fi
status=0
for file in "${cpu_outputs[@]}"; do
  name="${file##*/}"
  echo "CPU vs CUDA: $name"
  if [ ! -f "$gpu/$name" ]; then
    echo "  missing in CUDA results"
    status=1
  elif cmp -s "$file" "$gpu/$name"; then
    echo "  byte-identical"
  elif ! "$nccmp" "$file" "$gpu/$name" "$tolerances"; then
    status=1
  fi
done
for file in "${gpu_outputs[@]}"; do
  name="${file##*/}"
  if [ ! -f "$cpu/$name" ]; then
    echo "$name is missing in CPU results"
    status=1
  fi
done
if [ "$gpu_status" -ne 0 ]; then exit "$gpu_status"; fi
exit "$status"
