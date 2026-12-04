#!/usr/bin/env bash
# Compare CPU (OpenMP/MPI) and CUDA (GPU/MPI) WW3 Kokkos runs on one case.
#
# Usage:
#   just compare-ww3-gpu [smoke|coast|full|--case DIR]
#   bash scripts/ww3-gpu-compare.sh --self-test
#
# Environment:
#   WW3GPU_COMPARE_PARTS     Kokkos parts list or preset (default: resident)
#   WW3GPU_SWITCH            switch for both runs (default: switch_lab_ompg)
#   WW3GPU_CPU_SWITCH        override switch for the CPU run
#   WW3GPU_GPU_SWITCH        override switch for the CUDA run
#   WW3GPU_MPI_RANKS         MPI rank count for both runs (default: 1)
#   WW3GPU_CPU_MPI_RANKS     override MPI rank count for the CPU run (e.g. 8)
#   WW3GPU_GPU_MPI_RANKS     override MPI rank count for the CUDA run (e.g. 1 or 2)
#   WW3GPU_COMPARE_VA_COUNT  set to 0 to disable WW_KOKKOS_VA_COUNT=1 on GPU (default: 1)
#
# SPDX-License-Identifier: MIT
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
usage() {
  echo "Usage: just compare-ww3-gpu [smoke|coast|full|--case DIR|--self-test]" >&2
}

is_pos_int() { [[ "$1" =~ ^[1-9][0-9]*$ ]]; }

if [ "${1:-}" = "--self-test" ]; then
  is_pos_int 1 && is_pos_int 16 && ! is_pos_int 0 && ! is_pos_int abc
  ratio="$(awk 'BEGIN { printf "%.2fx", 12.0 / 3.0 }')"
  [ "$ratio" = "4.00x" ]
  echo "ww3-gpu-compare.sh --self-test: ok"
  exit 0
fi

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

cpu_switch="${WW3GPU_CPU_SWITCH:-${WW3GPU_SWITCH:-switch_lab_ompg}}"
gpu_switch="${WW3GPU_GPU_SWITCH:-${WW3GPU_SWITCH:-switch_lab_ompg}}"
cpu_ranks="${WW3GPU_CPU_MPI_RANKS:-${WW3GPU_MPI_RANKS:-1}}"
gpu_ranks="${WW3GPU_GPU_MPI_RANKS:-${WW3GPU_MPI_RANKS:-1}}"
va_count="${WW3GPU_COMPARE_VA_COUNT:-1}"

if ! is_pos_int "$cpu_ranks" || ! is_pos_int "$gpu_ranks"; then
  echo "compare-ww3-gpu: rank counts must be positive integers (cpu=$cpu_ranks gpu=$gpu_ranks)" >&2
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
  local backend="$1"
  local -a env_args=("WW3GPU_RUNS=$runs")
  if [ "$backend" = cpu ]; then
    env_args=(-u WW_KOKKOS_XYP3_DEVICE_MPI "${env_args[@]}"
              "WW3GPU_SWITCH=$cpu_switch" "WW3GPU_MPI_RANKS=$cpu_ranks")
  else
    env_args+=("WW3GPU_SWITCH=$gpu_switch" "WW3GPU_MPI_RANKS=$gpu_ranks")
    if [ "$va_count" = "1" ]; then
      env_args+=("WW_KOKKOS_VA_COUNT=1")
    fi
  fi
  env "${env_args[@]}" bash "$runner" --ww3-gpu "${case_args[@]}" "--$backend" --kokkos "$parts" 2>&1 |
    tee "$runs/$backend.log"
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

cpu_wall="$(cat "$cpu/ww3_shel.wall")"
gpu_wall="$(cat "$gpu/ww3_shel.wall")"
speedup="$(awk -v c="$cpu_wall" -v g="$gpu_wall" 'BEGIN { if (g > 0) printf "%.2fx", c / g; else print "n/a" }')"

printf '\nCase %s | Kokkos parts %s\n' "$case_name" "$parts"
printf 'CPU:  switch=%s ranks=%s\n' "$cpu_switch" "$cpu_ranks"
printf 'CUDA: switch=%s ranks=%s\n' "$gpu_switch" "$gpu_ranks"
printf '%-12s %12s %12s %12s\n' 'ww3_shel' 'CPU (s)' 'CUDA (s)' 'CPU/CUDA'
printf '%-12s %12s %12s %12s\n' 'Elapsed' "$cpu_wall" "$gpu_wall" "$speedup"
echo "CPU results:  $cpu"
echo "CUDA results: $gpu"

if grep -q 'ww_kokkos: VA ' "$runs/gpu.log"; then
  echo "CUDA resident VA transfers:"
  grep 'ww_kokkos: VA ' "$runs/gpu.log" | sed 's/^/  /'
fi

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
