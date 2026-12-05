#!/usr/bin/env bash
# regtest_top10_cuda.sh -- run the 10 most expensive serial ST4+NL1 WW3 regtests on CUDA.
#
#   scripts/regtest_top10_cuda.sh [--jobs N] [--list] [--dry-run] [-- ctest-args...]
#   scripts/regtest_top10_cuda.sh --self-test
#
# Selects the 10 slowest serial ST4+NL1 entries of WW3/regtests/bin/matrix.base ranked by
# measured wall_s in docs/data/hoff_matrix_2026-10-15.tsv (at WW3@30cd0999; 2 818 s total CPU
# baseline) and runs them through `just ww3-gpu-matrix-cuda` with:
#   WW3GPU_KOKKOS=all WW3GPU_SWITCH_WORDS="ST4;NL1" WW3GPU_LAB_SWITCH=ON
#
# WW3GPU_LAB_SWITCH=ON gives every entry the lab source-term words (LN1 ST4 NL1 BT1 DB1 MLIM) so
# all 10 run batched CUDA W3SRCE instead of unbatched single-point calls; WW3GPU_KOKKOS=all turns
# on every CUDA Kokkos part each entry's grid and propagation scheme supports (full resident on
# ww3_tp2.15, SRCE+XYPUG+OUTG/IOPE/UPDV/CPRT on unstructured ww3_tp2.6, SRCE+OUTG/IOPE/UPDV/CPRT
# on ww3_ts3 and ww3_ts1). Never sets WW3GPU_GPU_CONFIRMED: `just ww3-gpu-matrix-cuda` asks the
# supervising human for "yes" at the terminal via scripts/gpu_supervised.sh (AGENTS.md hard rule).
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# Top 10 serial ST4+NL1 entries by measured wall_s (docs/data/hoff_matrix_2026-10-15.tsv, i9-14900)
# at WW3@30cd0999. Entry numbers disambiguate ww3_tp2.15 (-g 5km) and ww3_ts1 (-g ST4_T500).
TOP10_ENTRIES=(
  "004:ww3_tp2.15:default|1350|-w work_5km -g 5km"
  "022:ww3_ts3:ST4_PR1_FLD1|248|-s ST4_PR1_FLD1 -w work_ST4_FLD1"
  "008:ww3_ts1:ST4|196|-s ST4 -w work_ST4_T500 -g ST4_T500 -N"
  "001:ww3_tp2.6:ST4|187|-s ST4 -w work_ST4"
  "002:ww3_tp2.6:ST4_ASCII|183|-s ST4_ASCII -w work_ST4_ASCII"
  "025:ww3_ts3:ST4_PR2_UNO|143|-s ST4_PR2_UNO -w work_ST4_PR2_UNO"
  "027:ww3_ts3:ST4_PR3_UNO|142|-s ST4_PR3_UNO -w work_ST4_PR3_UNO"
  "023:ww3_ts3:ST4_PR1_FLD2|130|-s ST4_PR1_FLD2 -w work_ST4_FLD2"
  "021:ww3_ts3:ST4_PR1|124|-s ST4_PR1 -w work_ST4_PR1"
  "024:ww3_ts3:ST4_PR2_UQ|115|-s ST4_PR2_UQ -w work_ST4_PR2_UQ"
)

REGEX='^(001:ww3_tp2\.6:ST4|002:ww3_tp2\.6:ST4_ASCII|004:ww3_tp2\.15:default|008:ww3_ts1:ST4|021:ww3_ts3:ST4_PR1|022:ww3_ts3:ST4_PR1_FLD1|023:ww3_ts3:ST4_PR1_FLD2|024:ww3_ts3:ST4_PR2_UQ|025:ww3_ts3:ST4_PR2_UNO|027:ww3_ts3:ST4_PR3_UNO)$'

usage() { sed -n '2,/^set -euo/{/^set -euo/!p}' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 64; }

valid_jobs() { [[ "$1" =~ ^[1-9][0-9]?$ ]]; }

print_list() {
  local rank=0 name wall opts
  printf '%-4s %-28s %7s  %s\n' '#' 'ctest_entry' 'cpu_s' 'options'
  for row in "${TOP10_ENTRIES[@]}"; do
    rank=$((rank + 1))
    IFS='|' read -r name wall opts <<<"$row"
    printf '%-4d %-28s %6ss  %s\n' "$rank" "$name" "$wall" "$opts"
  done
}

matrix_cmd() {  # jobs [extra ctest args...] -> command, one word per line
  local j="$1"; shift
  printf '%s\n' env WW3GPU_KOKKOS=all 'WW3GPU_SWITCH_WORDS=ST4;NL1' WW3GPU_LAB_SWITCH=ON \
    just ww3-gpu-matrix-cuda "$j" serial -R "$REGEX" "$@"
}

self_test() {
  local f=0 matched=0 row name wall opts
  t() { if [ "$2" = "$3" ]; then echo "  ok   $1"; else echo "  FAIL $1: got '$2', want '$3'" >&2; f=$((f + 1)); fi; }
  t "exactly 10 entries" "${#TOP10_ENTRIES[@]}" 10
  t "jobs 1 is valid" "$(valid_jobs 1 && echo y || echo n)" y
  t "jobs 0 is not" "$(valid_jobs 0 && echo y || echo n)" n
  t "jobs with shell text is not" "$(valid_jobs '1;id' && echo y || echo n)" n
  for row in "${TOP10_ENTRIES[@]}"; do
    IFS='|' read -r name wall opts <<<"$row"
    if grep -qE "$REGEX" <<<"$name"; then matched=$((matched + 1)); fi
  done
  t "regex matches all 10 target entries" "$matched" 10
  t "regex rejects ww3_tp2.15 non-5km entry 003" "$(grep -cE "$REGEX" <<<'003:ww3_tp2.15:default' || true)" 0
  t "regex rejects ww3_ts1 entry 007" "$(grep -cE "$REGEX" <<<'007:ww3_ts1:ST4' || true)" 0
  t "regex rejects ww3_ts3 entry 026" "$(grep -cE "$REGEX" <<<'026:ww3_ts3:ST4_PR3_UQ' || true)" 0
  t "command uses WW3GPU_KOKKOS=all" "$(matrix_cmd 1 | grep -c '^WW3GPU_KOKKOS=all$')" 1
  t "command uses ST4;NL1 switch words" "$(matrix_cmd 1 | grep -c '^WW3GPU_SWITCH_WORDS=ST4;NL1$')" 1
  t "command uses WW3GPU_LAB_SWITCH=ON" "$(matrix_cmd 1 | grep -c '^WW3GPU_LAB_SWITCH=ON$')" 1
  t "command delegates to ww3-gpu-matrix-cuda" "$(matrix_cmd 1 | grep -c '^ww3-gpu-matrix-cuda$')" 1
  t "command never sets WW3GPU_GPU_CONFIRMED" "$(matrix_cmd 1 | grep -ci 'gpu_confirmed' || true)" 0
  echo "regtest_top10_cuda self-test: $([ "$f" -eq 0 ] && echo ok || echo "$f FAILED")"
  [ "$f" -eq 0 ]
}

jobs=1 dry=0 list=0 extra=()
while [ $# -gt 0 ]; do
  case "$1" in
    '') ;;
    --self-test) self_test; exit $? ;;
    --list) list=1 ;;
    --dry-run) dry=1 ;;
    --jobs) [ $# -ge 2 ] || usage; jobs="$2"; shift ;;
    -h|--help) usage ;;
    --) shift; extra+=("$@"); break ;;
    *) if [[ "$1" =~ ^[0-9]+$ ]]; then jobs="$1"
       else extra+=("$1"); fi ;;
  esac
  shift
done

valid_jobs "$jobs" || { echo "regtest_top10_cuda: --jobs is 1 to 99, not '$jobs'" >&2; exit 64; }

if [ "$list" = 1 ]; then
  print_list
  exit 0
fi

mapfile -t cmd < <(matrix_cmd "$jobs" "${extra[@]}")
if [ "$dry" = 1 ]; then
  print_list
  echo ""
  printf 'dry-run:'
  printf ' %q' "${cmd[@]}"
  printf '\n'
  exit 0
fi

cd "$root"
exec "${cmd[@]}"
