#!/usr/bin/env bash
# Build the supported MPI switch variants on CPU and CUDA, without running WW3.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
usage() {
  cat <<'USAGE'
Usage: bash scripts/mpi-build-sweep.sh [--backend all|cpu|cuda] [--output DIR] [--self-test]

Build-only sweep of the MPI switch variants for both Kokkos backends. Results and
per-build logs are written below build/mpi-build-sweep/<UTC timestamp>/ by default.
USAGE
}

# Rows correspond to the base, REF1, TR1, IC4, BT4, IC1/IS1 and PDLIB builds
# requested in the MPI switch-variant build queue. PDLIB uses switch_lab_pdlib.
variants=(
  base:switch_lab_mpi
  ref1:switch_lab_mpi_ref1
  tr1:switch_lab_mpi_tr1
  ic4:switch_lab_mpi_ic4
  bt4:switch_lab_mpi_bt4
  ic1_is1:switch_lab_mpi_ic1_is1
  pdlib:switch_lab_pdlib
)

is_backend() { [[ "$1" == all || "$1" == cpu || "$1" == cuda ]]; }

run_sweep() {
  local backend_selection="$1" out="$2" build_root="$3" runner="$4" ldd_cmd="$5"
  local main_pin ww3_pin ww3_checkout status=0
  main_pin="$(git -C "$root" rev-parse HEAD)"
  ww3_pin="$(git -C "$root" ls-tree HEAD WW3 | awk '{print $3}')"
  ww3_checkout="$(git -C "$root/WW3" rev-parse HEAD 2>/dev/null || true)"
  if [[ -z "$ww3_pin" ]]; then
    echo "mpi-build-sweep: could not read the WW3 gitlink at $main_pin" >&2
    return 3
  fi
  mkdir -p "$out"
  {
    printf 'main_commit\t%s\n' "$main_pin"
    printf 'ww3_gitlink\t%s\n' "$ww3_pin"
    printf 'ww3_checkout_commit\t%s\n' "${ww3_checkout:-not-initialized}"
    printf 'started_utc\t%s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    printf 'build_only\tyes\n'
    printf 'ww3_execution\tno\n'
  } > "$out/meta.tsv"
  printf 'backend\tvariant\tswitch\tcommand\texit_code\tbuild_directory\texecutable\texecutable_sha256\tlink_evidence\n' > "$out/summary.tsv"

  local backends=(cpu cuda) variant switch label device build_dir exe log rc hash link_file link_evidence
  for backend in "${backends[@]}"; do
    [[ "$backend_selection" == all || "$backend_selection" == "$backend" ]] || continue
    if [[ "$backend" == cpu ]]; then
      label=openmp
      device=--cpu
    else
      label=cuda
      device=--gpu
    fi
    build_dir="$build_root/ww3-gpu-$label"
    mkdir -p "$build_dir"
    for entry in "${variants[@]}"; do
      variant="${entry%%:*}"
      switch="${entry#*:}"
      exe="$build_dir/ww3/bin/ww3_shel"
      log="$out/$backend/$variant/build.log"
      link_file="$out/$backend/$variant/ldd.txt"
      mkdir -p "$(dirname "$log")"
      # A prior variant may have left a working executable in this shared build tree.
      rm -f -- "$exe"
      local command="WW3GPU_SWITCH=$switch WW3GPU_MPI_RANKS=1 bash scripts/ww3-gpu.sh --ww3-gpu full $device --build-only"
      printf '>> %s / %s: %s\n' "$backend" "$variant" "$command"
      if WW3GPU_SWITCH="$switch" WW3GPU_MPI_RANKS=1 WW3GPU_RUNS="$out/$backend/$variant/runs" \
        WW3GPU_MPI_BUILD_DIR="$build_dir" bash "$runner" --ww3-gpu full "$device" --build-only > "$log" 2>&1; then
        rc=0
      else
        rc=$?
      fi
      hash=missing
      link_evidence=missing
      if [[ -x "$exe" ]]; then
        hash="$(sha256sum "$exe" | awk '{print $1}')"
        if "$ldd_cmd" "$exe" > "$link_file" 2>&1; then
          link_evidence="$(awk '/^[[:space:]]*lib(mpi|cuda|cudart)[^[:space:]]*[[:space:]]*=>/ {gsub(/[[:space:]]+/, " "); printf "%s;", $0} END {sub(/;$/, ""); print}' "$link_file")"
          [[ -n "$link_evidence" ]] || link_evidence=none-of-libmpi-libcuda-libcudart
        else
          link_evidence=ldd-failed
          rc=1
        fi
      elif [[ "$rc" == 0 ]]; then
        echo "mpi-build-sweep: runner succeeded but did not leave executable $exe" >> "$log"
        rc=1
      fi
      printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
        "$backend" "$variant" "$switch" "$command" "$rc" "$build_dir" "$exe" "$hash" "$link_evidence" >> "$out/summary.tsv"
      printf '   exit=%s executable_sha256=%s link=%s\n' "$rc" "$hash" "$link_evidence"
      if [[ "$rc" != 0 ]]; then status=1; fi
    done
  done
  printf 'Results: %s/summary.tsv\n' "$out"
  return "$status"
}

self_test() {
  local tmp out fake_runner fake_ldd root_build status calls rows failures
  tmp="$(mktemp -d "${TMPDIR:-/tmp}/mpi-build-sweep-selftest.XXXXXXXX")"
  root_build="$tmp/build"
  out="$tmp/results"
  fake_runner="$tmp/fake-runner"
  fake_ldd="$tmp/fake-ldd"
  cat > "$fake_runner" <<'FAKE_RUNNER'
#!/usr/bin/env bash
set -euo pipefail
case "$*" in *--build-only) ;; *) echo 'fake runner received a non-build-only command' >&2; exit 64;; esac
[[ "$*" == *--ww3-gpu* ]] || exit 64
[[ "$*" == *--cpu* || "$*" == *--gpu* ]] || exit 64
printf '%s\t%s\n' "$WW3GPU_SWITCH" "$*" >> "$WW3GPU_MPI_BUILD_DIR/fake-calls.tsv"
# Fail one middle CPU variant to prove later variants and the CUDA half still run.
if [[ "$WW3GPU_SWITCH" == switch_lab_mpi_tr1 && "$*" == *--cpu* ]]; then exit 23; fi
mkdir -p "$WW3GPU_MPI_BUILD_DIR/ww3/bin"
printf '#!/bin/sh\nexit 0\n' > "$WW3GPU_MPI_BUILD_DIR/ww3/bin/ww3_shel"
chmod +x "$WW3GPU_MPI_BUILD_DIR/ww3/bin/ww3_shel"
FAKE_RUNNER
  cat > "$fake_ldd" <<'FAKE_LDD'
#!/usr/bin/env bash
printf 'libmpi.so.40 => /fake/libmpi.so.40\n'
if [[ "$1" == *cuda* ]]; then printf 'libcudart.so.12 => /fake/libcudart.so.12\n'; fi
FAKE_LDD
  chmod +x "$fake_runner" "$fake_ldd"
  if run_sweep all "$out" "$root_build" "$fake_runner" "$fake_ldd" > "$tmp/output.txt" 2>&1; then
    status=0
  else
    status=$?
  fi
  rows="$(($(wc -l < "$out/summary.tsv") - 1))"
  failures="$(awk -F '\t' 'NR>1 && $5 != 0 {n++} END {print n+0}' "$out/summary.tsv")"
  calls="$(wc -l < "$root_build/ww3-gpu-openmp/fake-calls.tsv") $(wc -l < "$root_build/ww3-gpu-cuda/fake-calls.tsv")"
  if [[ "$status" != 1 || "$rows" != 14 || "$failures" != 1 || "$calls" != '7 7' ]]; then
    cat "$tmp/output.txt" >&2
    echo "mpi-build-sweep self-test failed (status=$status rows=$rows failures=$failures calls=$calls)" >&2
    rm -rf "$tmp"
    return 1
  fi
  if awk -F '\t' 'NR>1 && $2 == "tr1" && $1 == "cpu" {if ($5 != 23 || $8 != "missing") exit 1; found=1} END {exit !found}' "$out/summary.tsv"; then
    :
  else
    echo 'mpi-build-sweep self-test failed to record the injected build failure without stale executable evidence' >&2
    rm -rf "$tmp"
    return 1
  fi
  if ! grep -q 'libmpi.so.40' "$out/summary.tsv" || ! grep -q 'libcudart.so.12' "$out/summary.tsv"; then
    echo 'mpi-build-sweep self-test failed to record link evidence' >&2
    rm -rf "$tmp"
    return 1
  fi
  rm -rf "$tmp"
  echo 'mpi-build-sweep.sh --self-test: ok (14 builds recorded; later variants continued after injected failure)'
}

main() {
  local backend=all output= arg timestamp main_pin ww3_pin checkout_pin
  while (($#)); do
    case "$1" in
      --help|-h) usage; return 0 ;;
      --self-test) self_test; return $? ;;
      --backend)
        [[ $# -ge 2 ]] || { usage >&2; return 64; }
        backend="$2"; shift 2 ;;
      --output)
        [[ $# -ge 2 ]] || { usage >&2; return 64; }
        output="$2"; shift 2 ;;
      *) usage >&2; return 64 ;;
    esac
  done
  is_backend "$backend" || { echo "mpi-build-sweep: backend must be all, cpu, or cuda" >&2; return 64; }
  if [[ -z "$output" ]]; then
    timestamp="$(date -u +%Y%m%dT%H%M%SZ)"
    output="$root/build/mpi-build-sweep/$timestamp"
  elif [[ "$output" != /* ]]; then
    output="$root/$output"
  fi
  main_pin="$(git -C "$root" rev-parse HEAD)"
  ww3_pin="$(git -C "$root" ls-tree HEAD WW3 | awk '{print $3}')"
  checkout_pin="$(git -C "$root/WW3" rev-parse HEAD 2>/dev/null || true)"
  if [[ -z "$ww3_pin" || -z "$checkout_pin" || "$checkout_pin" != "$ww3_pin" ]]; then
    echo "mpi-build-sweep: WW3 checkout must match this tree's gitlink (expected ${ww3_pin:-missing}, found ${checkout_pin:-missing}); initialize WW3 at the pinned commit before building" >&2
    return 3
  fi
  run_sweep "$backend" "$output" "$root/build" "$root/scripts/ww3-gpu.sh" ldd
}

main "$@"
