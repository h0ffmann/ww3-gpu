#!/usr/bin/env bash
# Compare CPU (OpenMP/MPI) and CUDA (GPU/MPI) WW3 Kokkos runs on one case.
#
# Usage:
#   just compare-ww3-gpu [smoke|coast|full|--case DIR] [--build-only]
#   bash scripts/ww3-gpu-compare.sh --self-test
#
# Environment:
#   WW3GPU_COMPARE_PARTS     Kokkos parts list or preset (default: resident)
#   WW3GPU_SWITCH            switch for both runs (default: switch_lab_ompg)
#   WW3GPU_CPU_MODE          CPU baseline: ww3-gpu (Kokkos OpenMP/MPI) or ww3-noaa (Fortran, default: ww3-gpu)
#   WW3GPU_CPU_SWITCH        override switch for the CPU run
#   WW3GPU_GPU_SWITCH        override switch for the CUDA run
#   WW3GPU_MPI_RANKS         MPI rank count for MPI switches (default: 1; unset for shared-memory switches)
#   WW3GPU_CPU_MPI_RANKS     override MPI rank count for the CPU run (e.g. 8)
#   WW3GPU_GPU_MPI_RANKS     override MPI rank count for the CUDA run (e.g. 1 or 2)
#   WW3GPU_CPU_OMP_THREADS   override OMP_NUM_THREADS for the CPU run (optional)
#   WW3GPU_GPU_OMP_THREADS   override OMP_NUM_THREADS for the CUDA run (optional)
#   WW3GPU_COMPARE_VA_COUNT  set to 0 to disable WW_KOKKOS_VA_COUNT=1 on GPU (default: 1)
#
# SPDX-License-Identifier: MIT
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
usage() {
  echo "Usage: just compare-ww3-gpu [smoke|coast|full|--case DIR] [--build-only] | --self-test" >&2
}

is_pos_int() { [[ "$1" =~ ^[1-9][0-9]*$ ]]; }
is_valid_mode() { [[ "$1" = "ww3-gpu" || "$1" = "ww3-noaa" ]]; }
is_valid_switch() {
  [[ "$1" =~ ^switch_lab_[a-z0-9]+(_[a-z0-9]+)*$ ]] && [ -f "$root/switches/$1" ]
}
is_mpi_switch() { grep -qw MPI "$root/switches/$1"; }

resolve_side_ranks() {
  local side="$1" sw="$2" side_req="$3" common_req="$4"
  local req="${side_req:-$common_req}"
  if is_mpi_switch "$sw"; then
    local ranks="${req:-1}"
    if ! is_pos_int "$ranks"; then
      echo "compare-ww3-gpu: $side rank count must be a positive integer (got '$ranks')" >&2
      return 64
    fi
    printf '%s\n' "$ranks"
  else
    if [ -n "$req" ]; then
      echo "compare-ww3-gpu: $side switch '$sw' is not an MPI switch; cannot set rank count ($req)" >&2
      return 64
    fi
    printf '\n'
  fi
}

compare_outputs() {
  local cpu_dir="$1" gpu_dir="$2" nccmp="$3" tolerances="$4" config_asymmetric="$5"
  shopt -s nullglob
  local -a cpu_outputs=() gpu_outputs=()
  if [ -d "$cpu_dir" ]; then cpu_outputs=("$cpu_dir"/ww3.*nc); fi
  if [ -d "$gpu_dir" ]; then gpu_outputs=("$gpu_dir"/ww3.*nc); fi

  if [ "${#cpu_outputs[@]}" -eq 0 ] && [ "${#gpu_outputs[@]}" -eq 0 ]; then
    echo "CPU result files: none"
    echo "CUDA result files: none"
    echo "Result classification: missing"
    return 1
  fi

  local asymmetric=0 file name different=0 tolerance_result
  for file in "${cpu_outputs[@]}"; do
    name="${file##*/}"
    if [ ! -f "$gpu_dir/$name" ]; then
      echo "  $name: missing in CUDA results"
      asymmetric=1
    fi
  done
  for file in "${gpu_outputs[@]}"; do
    name="${file##*/}"
    if [ ! -f "$cpu_dir/$name" ]; then
      echo "  $name: missing in CPU results"
      asymmetric=1
    fi
  done
  if [ "$asymmetric" -eq 1 ]; then
    echo "Result classification: asymmetric (result file sets differ)"
    return 1
  fi

  for file in "${cpu_outputs[@]}"; do
    name="${file##*/}"
    if cmp -s "$file" "$gpu_dir/$name"; then
      echo "  $name: byte-identical"
      continue
    fi
    different=1
    if [ -x "$nccmp" ]; then
      if "$nccmp" "$file" "$gpu_dir/$name" "$tolerances"; then
        tolerance_result=pass
      else
        tolerance_result=fail
      fi
      echo "  $name: byte-different; nccmp-tol=$tolerance_result (diagnostic only)"
    else
      echo "  $name: byte-different; nccmp-tol=unavailable (diagnostic only)"
    fi
  done

  if [ "$config_asymmetric" = 1 ]; then
    echo "Result classification: asymmetric (CPU/CUDA settings differ)"
    return 1
  fi
  if [ "$different" -eq 1 ]; then
    echo "Result classification: differing (bytewise mismatch)"
    return 1
  fi
  echo "Result classification: identical"
  return 0
}

compare_main() {
  local runner_script="$1"
  shift

  local case_name="" input="" build_only=""
  while [ $# -gt 0 ]; do
    case "$1" in
      -h|--help) usage; exit 0 ;;
      --build-only) build_only=--build-only ;;
      smoke|coast|full)
        if [ -n "$case_name" ]; then usage; exit 64; fi
        case_name="$1"
        ;;
      --case)
        if [ -n "$case_name" ] || [ $# -lt 2 ] || [ ! -f "$2/ww3_grid.nml" ] || [ ! -f "$2/ww3_shel.nml" ]; then
          usage
          exit 64
        fi
        input="$(cd "$2" && pwd -P)"
        case_name=staged-case
        shift
        ;;
      *) usage; exit 64 ;;
    esac
    shift
  done
  case_name="${case_name:-smoke}"

  if [ -n "${WW3GPU_CASE_HOOK:-}${WW3GPU_PREBUILT:-}${WW3GPU_KOKKOS_PREFIX:-}" ]; then
    echo "compare-ww3-gpu: use source builds and put all case inputs in the case directory" >&2
    exit 64
  fi

  local cpu_mode="${WW3GPU_CPU_MODE:-ww3-gpu}"
  local cpu_switch="${WW3GPU_CPU_SWITCH:-${WW3GPU_SWITCH:-switch_lab_ompg}}"
  local gpu_switch="${WW3GPU_GPU_SWITCH:-${WW3GPU_SWITCH:-switch_lab_ompg}}"
  local cpu_omp="${WW3GPU_CPU_OMP_THREADS:-}"
  local gpu_omp="${WW3GPU_GPU_OMP_THREADS:-}"
  local va_count="${WW3GPU_COMPARE_VA_COUNT:-1}"

  if ! is_valid_mode "$cpu_mode"; then
    echo "compare-ww3-gpu: WW3GPU_CPU_MODE must be ww3-gpu or ww3-noaa (got '$cpu_mode')" >&2
    exit 64
  fi
  if ! is_valid_switch "$cpu_switch"; then
    echo "compare-ww3-gpu: CPU switch must be a switches/switch_lab_* file (got '$cpu_switch')" >&2
    exit 64
  fi
  if ! is_valid_switch "$gpu_switch"; then
    echo "compare-ww3-gpu: CUDA switch must be a switches/switch_lab_* file (got '$gpu_switch')" >&2
    exit 64
  fi
  local cpu_ranks gpu_ranks
  cpu_ranks="$(resolve_side_ranks CPU "$cpu_switch" "${WW3GPU_CPU_MPI_RANKS:-}" "${WW3GPU_MPI_RANKS:-}")" || exit $?
  gpu_ranks="$(resolve_side_ranks CUDA "$gpu_switch" "${WW3GPU_GPU_MPI_RANKS:-}" "${WW3GPU_MPI_RANKS:-}")" || exit $?
  if [ -n "$cpu_omp" ] && ! is_pos_int "$cpu_omp"; then
    echo "compare-ww3-gpu: WW3GPU_CPU_OMP_THREADS must be a positive integer (got '$cpu_omp')" >&2
    exit 64
  fi
  if [ -n "$gpu_omp" ] && ! is_pos_int "$gpu_omp"; then
    echo "compare-ww3-gpu: WW3GPU_GPU_OMP_THREADS must be a positive integer (got '$gpu_omp')" >&2
    exit 64
  fi

  local config_asymmetric=0
  if [ "$cpu_mode" != ww3-gpu ] || [ "$cpu_switch" != "$gpu_switch" ] ||
     [ "$cpu_ranks" != "$gpu_ranks" ] || [ "$cpu_omp" != "$gpu_omp" ]; then
    config_asymmetric=1
  fi
  printf 'Comparison setup: case=%s parts=%s\n' "$case_name" "${WW3GPU_COMPARE_PARTS:-resident}"
  printf 'CPU:  mode=%s switch=%s ranks=%s omp=%s\n' "$cpu_mode" "$cpu_switch" "${cpu_ranks:-none}" "${cpu_omp:-default}"
  printf 'CUDA: mode=ww3-gpu switch=%s ranks=%s omp=%s\n' "$gpu_switch" "${gpu_ranks:-none}" "${gpu_omp:-default}"
  if [ "$config_asymmetric" = 1 ]; then
    echo "Configuration classification: asymmetric"
  else
    echo "Configuration classification: matched"
  fi

  local runs
  runs="$(mktemp -d "${TMPDIR:-/tmp}/ww3-gpu-compare.XXXXXXXX")"
  runs="$(cd "$runs" && pwd -P)"
  if [ -n "$build_only" ]; then
    echo "CPU and CUDA build logs will be saved in $runs"
  else
    echo "CPU and CUDA results will be saved in $runs"
  fi
  local -a case_args=("$case_name")
  if [ -n "$input" ]; then
    # Take one snapshot, including any forcing files reached through symlinks.
    if [[ "$runs/" == "${input%/}/"* ]]; then
      echo "compare-ww3-gpu: set TMPDIR outside the input directory" >&2
      exit 64
    fi
    cp -aL -- "$input" "$runs/$case_name"
    case_args=(--case "$runs/$case_name")
  fi

  local parts="${WW3GPU_COMPARE_PARTS:-resident}"
  run() {
    local backend="$1"
    local -a env_args=()
    local -a cmd_args=()
    if [ "$backend" = cpu ]; then
      env_args=(-u WW_KOKKOS_XYP3_DEVICE_MPI)
      if [ -z "$cpu_ranks" ]; then
        env_args+=(-u WW3GPU_MPI_RANKS)
      fi
      env_args+=("WW3GPU_RUNS=$runs" "WW3GPU_SWITCH=$cpu_switch")
      if [ -n "$cpu_ranks" ]; then
        env_args+=("WW3GPU_MPI_RANKS=$cpu_ranks")
      fi
      if [ -n "$cpu_omp" ]; then
        env_args+=("OMP_NUM_THREADS=$cpu_omp")
      fi
      if [ "$cpu_mode" = ww3-noaa ]; then
        cmd_args=(--ww3-noaa "${case_args[@]}")
      else
        cmd_args=(--ww3-gpu "${case_args[@]}" --cpu --kokkos "$parts")
      fi
    else
      if [ -z "$gpu_ranks" ]; then
        env_args+=(-u WW3GPU_MPI_RANKS)
      fi
      env_args+=("WW3GPU_RUNS=$runs" "WW3GPU_SWITCH=$gpu_switch")
      if [ -n "$gpu_ranks" ]; then
        env_args+=("WW3GPU_MPI_RANKS=$gpu_ranks")
      fi
      if [ -n "$gpu_omp" ]; then
        env_args+=("OMP_NUM_THREADS=$gpu_omp")
      fi
      if [ "$va_count" = "1" ]; then
        env_args+=("WW_KOKKOS_VA_COUNT=1")
      fi
      cmd_args=(--ww3-gpu "${case_args[@]}" --gpu --kokkos "$parts")
    fi
    if [ -n "$build_only" ]; then
      cmd_args+=(--build-only)
    fi
    env "${env_args[@]}" bash "$runner_script" "${cmd_args[@]}" 2>&1 |
      tee "$runs/$backend.log"
  }

  local cpu_status=0 gpu_status=0
  run cpu || cpu_status=$?
  if [ "$cpu_status" -ne 0 ]; then
    echo "Result classification: child-failure (CPU exit $cpu_status; CUDA not started)"
    if [ -n "$build_only" ]; then
      echo "CPU build log:  $runs/cpu.log"
    fi
    exit "$cpu_status"
  fi
  run gpu || gpu_status=$?

  if [ -n "$build_only" ]; then
    echo "CPU build log:  $runs/cpu.log"
    echo "CUDA build log: $runs/gpu.log"
    if [ "$gpu_status" -ne 0 ]; then
      echo "Result classification: child-failure (CUDA exit $gpu_status)"
      exit "$gpu_status"
    fi
    echo "Result classification: build-only"
    exit 0
  fi

  if [ "$gpu_status" -ne 0 ]; then
    echo "Result classification: child-failure (CUDA exit $gpu_status)"
    exit "$gpu_status"
  fi

  local cpu gpu
  if [ "$cpu_mode" = ww3-noaa ]; then
    cpu="$runs/ww3-noaa-$case_name"
  else
    cpu="$runs/ww3-gpu-$case_name-openmp/kokkos"
  fi
  gpu="$runs/ww3-gpu-$case_name-cuda/kokkos"
  local cpu_wall=n/a gpu_wall=n/a speedup=n/a
  if [ -s "$cpu/ww3_shel.wall" ]; then cpu_wall="$(cat "$cpu/ww3_shel.wall")"; fi
  if [ -s "$gpu/ww3_shel.wall" ]; then gpu_wall="$(cat "$gpu/ww3_shel.wall")"; fi
  if [[ "$cpu_wall" =~ ^[0-9]+([.][0-9]+)?$ && "$gpu_wall" =~ ^[0-9]+([.][0-9]+)?$ ]]; then
    speedup="$(awk -v c="$cpu_wall" -v g="$gpu_wall" 'BEGIN { if (g > 0) printf "%.2fx", c / g; else print "n/a" }')"
  fi

  printf '\nCase %s | Kokkos parts %s\n' "$case_name" "$parts"
  printf '%-12s %12s %12s %12s\n' 'ww3_shel' 'CPU (s)' 'CUDA (s)' 'CPU/CUDA'
  printf '%-12s %12s %12s %12s\n' 'Elapsed' "$cpu_wall" "$gpu_wall" "$speedup"
  echo "CPU results:  $cpu"
  echo "CUDA results: $gpu"

  if grep -q 'ww_kokkos: VA ' "$runs/gpu.log"; then
    echo "CUDA resident VA transfers:"
    grep 'ww_kokkos: VA ' "$runs/gpu.log" | sed 's/^/  /'
  fi

  local nccmp="$root/kokkos/build/openmp-release/tools/nccmp-tol/nccmp-tol"
  if [ ! -x "$nccmp" ] && [ -x "$root/kokkos/build/cuda-release/tools/nccmp-tol/nccmp-tol" ]; then
    nccmp="$root/kokkos/build/cuda-release/tools/nccmp-tol/nccmp-tol"
  fi
  local tolerances="$root/kokkos/tools/nccmp-tol/tolerances.txt"
  compare_outputs "$cpu" "$gpu" "$nccmp" "$tolerances" "$config_asymmetric"
}

run_self_test() {
  is_pos_int 1 && is_pos_int 16 && ! is_pos_int 0 && ! is_pos_int abc
  is_valid_mode ww3-gpu && is_valid_mode ww3-noaa && ! is_valid_mode bad
  is_valid_switch switch_lab_ompg && is_valid_switch switch_lab_mpi && ! is_valid_switch bogus
  ! is_mpi_switch switch_lab_ompg && ! is_mpi_switch switch_lab_shrd && is_mpi_switch switch_lab_mpi
  local ratio
  ratio="$(awk 'BEGIN { printf "%.2fx", 12.0 / 3.0 }')"
  [ "$ratio" = "4.00x" ]

  local t
  t="$(mktemp -d)"
  # shellcheck disable=SC2064
  trap "rm -rf '$t'" EXIT
  mkdir -p "$t/tmp" "$t/case" "$t/cpu-results" "$t/cuda-results"
  : > "$t/case/ww3_grid.nml"
  : > "$t/case/ww3_shel.nml"

  local fake_nccmp="$t/nccmp-tol"
  cat > "$fake_nccmp" <<'EOF'
#!/usr/bin/env bash
echo "synthetic nccmp-tol diagnostic"
exit "${WW3GPU_SELFTEST_NCCMP_STATUS:-0}"
EOF
  chmod +x "$fake_nccmp"

  local rc out
  rc=0
  out="$(compare_outputs "$t/cpu-results" "$t/cuda-results" "$fake_nccmp" synthetic-tolerances.txt 0)" || rc=$?
  [ "$rc" -eq 1 ] && grep -q 'Result classification: missing' <<<"$out"

  printf 'same bytes\n' > "$t/cpu-results/ww3.field.nc"
  cp "$t/cpu-results/ww3.field.nc" "$t/cuda-results/ww3.field.nc"
  rc=0
  out="$(compare_outputs "$t/cpu-results" "$t/cuda-results" "$fake_nccmp" synthetic-tolerances.txt 0)" || rc=$?
  [ "$rc" -eq 0 ] && grep -q 'Result classification: identical' <<<"$out"

  printf 'different bytes\n' > "$t/cuda-results/ww3.field.nc"
  rc=0
  out="$(WW3GPU_SELFTEST_NCCMP_STATUS=0 compare_outputs "$t/cpu-results" "$t/cuda-results" "$fake_nccmp" synthetic-tolerances.txt 0)" || rc=$?
  [ "$rc" -eq 1 ] && grep -q 'Result classification: differing' <<<"$out"
  grep -q 'nccmp-tol=pass (diagnostic only)' <<<"$out"

  printf 'second file\n' > "$t/cuda-results/ww3.grd.nc"
  rc=0
  out="$(compare_outputs "$t/cpu-results" "$t/cuda-results" "$fake_nccmp" synthetic-tolerances.txt 0)" || rc=$?
  [ "$rc" -eq 1 ] && grep -q 'Result classification: asymmetric' <<<"$out"

  rm -f "$t/cuda-results/ww3.grd.nc"
  cp "$t/cpu-results/ww3.field.nc" "$t/cuda-results/ww3.field.nc"
  rc=0
  out="$(compare_outputs "$t/cpu-results" "$t/cuda-results" "$fake_nccmp" synthetic-tolerances.txt 1)" || rc=$?
  [ "$rc" -eq 1 ] && grep -q 'Result classification: asymmetric' <<<"$out"

  local fake_runner="$t/fake-runner.sh"
  local call_log="$t/calls.log"
  cat > "$fake_runner" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
printf 'switch=%s ranks=%s args=%s\n' \
  "${WW3GPU_SWITCH-<unset>}" "${WW3GPU_MPI_RANKS-<unset>}" "$*" >> "$WW3GPU_SELFTEST_LOG"
if [ -n "${WW3GPU_SELFTEST_FAIL_ON:-}" ]; then
  for arg in "$@"; do
    if [ "$arg" = "$WW3GPU_SELFTEST_FAIL_ON" ]; then
      exit "${WW3GPU_SELFTEST_FAIL_CODE:-13}"
    fi
  done
fi
EOF
  chmod +x "$fake_runner"

  invoke_fake() {
    : > "$call_log"
    rc=0
    out="$(
      unset WW3GPU_COMPARE_PARTS WW3GPU_SWITCH WW3GPU_CPU_MODE WW3GPU_CPU_SWITCH WW3GPU_GPU_SWITCH \
            WW3GPU_MPI_RANKS WW3GPU_CPU_MPI_RANKS WW3GPU_GPU_MPI_RANKS \
            WW3GPU_CPU_OMP_THREADS WW3GPU_GPU_OMP_THREADS WW3GPU_COMPARE_VA_COUNT \
            WW3GPU_CASE_HOOK WW3GPU_PREBUILT WW3GPU_KOKKOS_PREFIX \
            WW3GPU_SELFTEST_FAIL_ON WW3GPU_SELFTEST_FAIL_CODE
      export TMPDIR="$t/tmp"
      export WW3GPU_SELFTEST_LOG="$call_log"
      while [ $# -gt 0 ] && [ "$1" != "--" ]; do
        export "${1?}"
        shift
      done
      shift
      compare_main "$fake_runner" "$@" 2>&1
    )" || rc=$?
  }

  local line1 line2 count

  # 1. Generic defaults: shared-memory switch omits WW3GPU_MPI_RANKS.
  invoke_fake -- --build-only
  [ "$rc" -eq 0 ]
  count="$(wc -l < "$call_log")"
  [ "$count" -eq 2 ]
  line1="$(sed -n '1p' "$call_log")"
  line2="$(sed -n '2p' "$call_log")"
  [ "$line1" = "switch=switch_lab_ompg ranks=<unset> args=--ww3-gpu smoke --cpu --kokkos resident --build-only" ]
  [ "$line2" = "switch=switch_lab_ompg ranks=<unset> args=--ww3-gpu smoke --gpu --kokkos resident --build-only" ]
  grep -q 'CPU build log:' <<<"$out"
  grep -q 'CUDA build log:' <<<"$out"
  grep -q 'Result classification: build-only' <<<"$out"
  grep -q 'parts=resident' <<<"$out"
  grep -q 'mode=ww3-gpu switch=switch_lab_ompg ranks=none omp=default' <<<"$out"
  if grep -q 'Elapsed' <<<"$out"; then exit 1; fi

  # 2. OpenMP recipe defaults: omits WW3GPU_MPI_RANKS on both sides.
  invoke_fake WW3GPU_CPU_SWITCH=switch_lab_ompg WW3GPU_GPU_SWITCH=switch_lab_ompg -- smoke --build-only
  [ "$rc" -eq 0 ]
  line1="$(sed -n '1p' "$call_log")"
  line2="$(sed -n '2p' "$call_log")"
  [ "$line1" = "switch=switch_lab_ompg ranks=<unset> args=--ww3-gpu smoke --cpu --kokkos resident --build-only" ]
  [ "$line2" = "switch=switch_lab_ompg ranks=<unset> args=--ww3-gpu smoke --gpu --kokkos resident --build-only" ]

  # 3. MPI switch with no rank request defaults to one rank on both sides.
  invoke_fake WW3GPU_SWITCH=switch_lab_mpi -- smoke --build-only
  [ "$rc" -eq 0 ]
  line1="$(sed -n '1p' "$call_log")"
  line2="$(sed -n '2p' "$call_log")"
  [ "$line1" = "switch=switch_lab_mpi ranks=1 args=--ww3-gpu smoke --cpu --kokkos resident --build-only" ]
  [ "$line2" = "switch=switch_lab_mpi ranks=1 args=--ww3-gpu smoke --gpu --kokkos resident --build-only" ]

  # 4. MPI overrides: common rank, then side-specific overrides.
  invoke_fake WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 -- full --build-only
  [ "$rc" -eq 0 ]
  line1="$(sed -n '1p' "$call_log")"
  line2="$(sed -n '2p' "$call_log")"
  [ "$line1" = "switch=switch_lab_mpi ranks=2 args=--ww3-gpu full --cpu --kokkos resident --build-only" ]
  [ "$line2" = "switch=switch_lab_mpi ranks=2 args=--ww3-gpu full --gpu --kokkos resident --build-only" ]

  invoke_fake WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 WW3GPU_CPU_MPI_RANKS=8 WW3GPU_GPU_MPI_RANKS=1 -- full --build-only
  [ "$rc" -eq 0 ]
  line1="$(sed -n '1p' "$call_log")"
  line2="$(sed -n '2p' "$call_log")"
  [ "$line1" = "switch=switch_lab_mpi ranks=8 args=--ww3-gpu full --cpu --kokkos resident --build-only" ]
  [ "$line2" = "switch=switch_lab_mpi ranks=1 args=--ww3-gpu full --gpu --kokkos resident --build-only" ]

  # 5. Asymmetric ranks and switches: MPI on CPU, shared-memory on CUDA.
  invoke_fake WW3GPU_CPU_SWITCH=switch_lab_mpi WW3GPU_CPU_MPI_RANKS=4 WW3GPU_GPU_SWITCH=switch_lab_ompg -- smoke --build-only
  [ "$rc" -eq 0 ]
  line1="$(sed -n '1p' "$call_log")"
  line2="$(sed -n '2p' "$call_log")"
  [ "$line1" = "switch=switch_lab_mpi ranks=4 args=--ww3-gpu smoke --cpu --kokkos resident --build-only" ]
  [ "$line2" = "switch=switch_lab_ompg ranks=<unset> args=--ww3-gpu smoke --gpu --kokkos resident --build-only" ]
  grep -q 'Configuration classification: asymmetric' <<<"$out"

  # 6. Rejected mixed configurations fail with 64 before either child starts.
  invoke_fake WW3GPU_CPU_SWITCH=switch_lab_mpi WW3GPU_GPU_SWITCH=switch_lab_ompg WW3GPU_MPI_RANKS=2 -- smoke --build-only
  [ "$rc" -eq 64 ]
  [ ! -s "$call_log" ]

  invoke_fake WW3GPU_SWITCH=switch_lab_ompg WW3GPU_CPU_MPI_RANKS=4 -- smoke --build-only
  [ "$rc" -eq 64 ]
  [ ! -s "$call_log" ]

  # 7. Flag forwarding: --case DIR with --build-only, and ww3-noaa baseline.
  invoke_fake WW3GPU_SWITCH=switch_lab_mpi WW3GPU_CPU_MPI_RANKS=4 WW3GPU_GPU_MPI_RANKS=1 -- --case "$t/case" --build-only
  [ "$rc" -eq 0 ]
  line1="$(sed -n '1p' "$call_log")"
  line2="$(sed -n '2p' "$call_log")"
  [[ "$line1" == "switch=switch_lab_mpi ranks=4 args=--ww3-gpu --case "*staged-case" --cpu --kokkos resident --build-only" ]]
  [[ "$line2" == "switch=switch_lab_mpi ranks=1 args=--ww3-gpu --case "*staged-case" --gpu --kokkos resident --build-only" ]]

  invoke_fake WW3GPU_CPU_MODE=ww3-noaa -- --build-only coast
  [ "$rc" -eq 0 ]
  line1="$(sed -n '1p' "$call_log")"
  line2="$(sed -n '2p' "$call_log")"
  [ "$line1" = "switch=switch_lab_ompg ranks=<unset> args=--ww3-noaa coast --build-only" ]
  [ "$line2" = "switch=switch_lab_ompg ranks=<unset> args=--ww3-gpu coast --gpu --kokkos resident --build-only" ]

  # 8. Early child failure: CPU failure stops before CUDA starts; GPU failure returns failure.
  invoke_fake WW3GPU_SELFTEST_FAIL_ON=--cpu WW3GPU_SELFTEST_FAIL_CODE=13 -- smoke --build-only
  [ "$rc" -eq 13 ]
  grep -q 'Result classification: child-failure' <<<"$out"
  count="$(wc -l < "$call_log")"
  [ "$count" -eq 1 ]

  invoke_fake WW3GPU_SELFTEST_FAIL_ON=--gpu WW3GPU_SELFTEST_FAIL_CODE=17 -- smoke --build-only
  [ "$rc" -eq 17 ]
  grep -q 'Result classification: child-failure' <<<"$out"
  count="$(wc -l < "$call_log")"
  [ "$count" -eq 2 ]

  echo "ww3-gpu-compare.sh --self-test: ok"
}

if [ "${1:-}" = "--self-test" ]; then
  run_self_test
  exit 0
fi

compare_main "$root/scripts/ww3-gpu.sh" "$@"
