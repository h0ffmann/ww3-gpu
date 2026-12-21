# The self-test of the regtest matrix's logic (cmake -P selftest.cmake, `just ww3-gpu-matrix-selftest`),
# on fixtures: the matrix.base selection (serial, omp, mpi, all), the run_cmake_test argument list
# and the expansion of $mpi, $np, $nr, $nth and $(( )), has_ounf and opt_of, the row verdict, the
# nccmp-tol parser, the summary header backend field, the ftp script's version, URL and cp lines,
# data staging, and stage.cmake's switch-word filtering. With WW3-kokkos/
# checked out it also asserts the counts at the pin, 99 serial, 50 omp, 161 mpi and 310 in all, and
# those of the resident preset (WW3GPU_KOKKOS), 7 serial, 0 omp, 0 mpi and 7 in all.
# Runs nothing of WW3.
cmake_minimum_required(VERSION 3.21)
include("${CMAKE_CURRENT_LIST_DIR}/ww3gpu_common.cmake")

if(DEFINED ENV{TMPDIR})
  set(base "$ENV{TMPDIR}")
else()
  set(base /tmp)
endif()
string(RANDOM LENGTH 8 rnd)
set(t "${base}/ww3gpu_selftest_${rnd}")
file(MAKE_DIRECTORY "${t}")

macro(fail what)
  file(REMOVE_RECURSE "${t}")
  message(FATAL_ERROR "ww3gpu_matrix self-test: ${what}")
endmacro()
macro(expect got want what)
  if(NOT "${got}" STREQUAL "${want}")
    file(REMOVE_RECURSE "${t}")
    message(FATAL_ERROR "ww3gpu_matrix self-test: ${what}\n  got:  ${got}\n  want: ${want}")
  endif()
endmacro()

# --- selection -----------------------------------------------------------------------------
file(MAKE_DIRECTORY "${t}/rt/bin" "${t}/rt/a/input" "${t}/rt/a/input2" "${t}/rt/b/input")
file(WRITE "${t}/rt/a/input/switch_K1" "F90 SHRD ST4 NL1 FLX0\n")
file(WRITE "${t}/rt/a/input/switch_N3" "F90 SHRD ST4 NL3 FLX0\n")
file(WRITE "${t}/rt/a/input/switch_MP" "F90 DIST MPI ST4 NL1\n")
file(WRITE "${t}/rt/a/input/switch_OH" "F90 SHRD OMPH ST4 NL1\n")
file(WRITE "${t}/rt/a/input/switch_NX" "F90 SHRD ST4 NL1X\n")
file(WRITE "${t}/rt/a/input/switch_F5" "F90 SHRD ST4 NL1 FLX5\n")
file(WRITE "${t}/rt/a/input2/switch" "F90 SHRD ST4 NL1\n")
file(WRITE "${t}/rt/b/input/switch_K1" "F90 SHRD ST4 NL1\n")
file(WRITE "${t}/rt/b/input/switch_OG" "F90 SHRD OMPG ST4 NL1\n")
file(WRITE "${t}/rt/b/input/switch_O3" "F90 SHRD OMPG ST4 NL3\n")
file(WRITE "${t}/rt/b/input/switch_MH" "F90 DIST MPI OMPH ST4 NL1\n")
file(WRITE "${t}/rt/b/input/switch_PD" "F90 DIST MPI PDLIB ST4 NL1\n")
file(WRITE "${t}/rt/bin/matrix.base" [=[
    echo "$rtst -s K1 -w work_K1 $ww3 a" >> matrix.body
    echo "$rtst -s K1 -w work_K1g -g G2 -N -o both $ww3 a" >> matrix.body
    echo "$rtst -s N3 -w work_N3 $ww3 a" >> matrix.body
    echo "$rtst -s MP -w work_MP $ww3 a" >> matrix.body
    echo "$rtst -s OH -w work_OH $ww3 a" >> matrix.body
    echo "$rtst -s NX -w work_NX $ww3 a" >> matrix.body
    echo "$rtst -s F5 -w work_F5 $ww3 a" >> matrix.body
    echo "$rtst -s K1 -p $mpi -n $np -w work_P $ww3 b" >> matrix.body
    echo "$rtst -s K1 -m grdset -w work_M $ww3 b" >> matrix.body
    echo "$rtst -i input2 -w work_I $ww3 a" >> matrix.body
    echo "$rtst -s MISSING -w work_X $ww3 a" >> matrix.body
#   echo "$rtst -s K1 -w work_C $ww3 b" >> matrix.body
    echo "$rtst -s K1 -w work_B $ww3 b" >> matrix.body
    echo "$rtst -s OG -w work_OG -f -O -n $np $ww3 b" >> matrix.body
    echo "$rtst -s OG -w work_OGm -m grdset_a -f -O -n $np $ww3 b" >> matrix.body
    echo "$rtst -s O3 -w work_O3 -f -O -n $np $ww3 b" >> matrix.body
    echo "$rtst -s MH -w work_MH -f -p $mpi -n $nr -t $nth $ww3 b" >> matrix.body
    echo "$rtst -s NOFILE -s PD -w work_PD -f -p $mpi -n $(( $np -1 )) $ww3 b" >> matrix.body
]=])
ww3gpu_select_entries(S "${t}/rt/bin/matrix.base" "${t}/rt" serial)
expect("${S_TESTS}" "a;a;b;b;a;b" "serial selection, tests")
expect("${S_OPTS}" "-s K1 -w work_K1;-s K1 -w work_K1g -g G2 -N -o both;-s K1 -p $mpi -n $np -w work_P;-s K1 -m grdset -w work_M;-i input2 -w work_I;-s K1 -w work_B"
       "serial selection, options")
ww3gpu_select_entries(O "${t}/rt/bin/matrix.base" "${t}/rt" omp)
expect("${O_TESTS}" "a;b;b" "omp selection, tests")
expect("${O_OPTS}" "-s OH -w work_OH;-s OG -w work_OG -f -O -n $np;-s OG -w work_OGm -m grdset_a -f -O -n $np"
       "omp selection, options")
ww3gpu_select_entries(M "${t}/rt/bin/matrix.base" "${t}/rt" mpi)
expect("${M_TESTS}" "a;b;b" "mpi selection, tests (the last -s names the switch)")
expect("${M_OPTS}" "-s MP -w work_MP;-s MH -w work_MH -f -p $mpi -n $nr -t $nth;-s NOFILE -s PD -w work_PD -f -p $mpi -n $(( $np -1 ))"
       "mpi selection, options")
ww3gpu_select_entries(A "${t}/rt/bin/matrix.base" "${t}/rt" all)
list(LENGTH A_TESTS na)
expect("${na}" "12" "all selection, the three together")
# An entry with no options at all, first in the selection: its options must stay an item of
# <prefix>_OPTS, or every later entry reads the options of the next one (and the last is out of range).
file(MAKE_DIRECTORY "${t}/rt0/c/input" "${t}/rt0/bin")
file(WRITE "${t}/rt0/c/input/switch" "F90 SHRD ST4 NL1\n")
file(WRITE "${t}/rt0/c/input/switch_K1" "F90 SHRD ST4 NL1\n")
file(WRITE "${t}/rt0/bin/matrix.base" [=[
    echo "$rtst $ww3 c" >> matrix.body
    echo "$rtst -s K1 -w work_K1 $ww3 c" >> matrix.body
    echo "$rtst $ww3 c" >> matrix.body
]=])
ww3gpu_select_entries(Z "${t}/rt0/bin/matrix.base" "${t}/rt0" serial)
list(LENGTH Z_TESTS nzt)
list(LENGTH Z_OPTS nzo)
expect("${nzt}|${nzo}" "3|3" "an entry with no options first: one options item per test")
set(zo "")
foreach(i 0 1 2)
  ww3gpu_entry_opts(o "${Z_OPTS}" ${i})
  list(APPEND zo "[${o}]")
endforeach()
expect("${zo}" "[];[-s K1 -w work_K1];[]" "an entry with no options first: the options, read back")
ww3gpu_select_entries(T "${t}/rt/bin/matrix.base" "${t}/rt" serial ST4)
expect("${T_TESTS}" "a;a;a;a;b;b;a;b" "serial selection by ST4, tests (NL3 and NL1X are in)")
ww3gpu_physics(w SDS4 SNL1 SPR4 SIN4)
expect("${w}" "NL1;ST4" "physics of SDS4 SNL1 SPR4 SIN4")
ww3gpu_routine_word(w BOGUS)
expect("${w}" "" "physics of an unknown routine")
ww3gpu_sel_desc(d serial "ST4")
expect("${d}" "switch with ST4, none of MPI, OMPG, OMPH" "selection text for ST4")

# --- the run_cmake_test argument list, $np -> threads, -o netcdf ----------------------------
ww3gpu_entry_args(a 1 K b "-s OG -w work_OG -f -O -n $np" "${t}" 3)
expect("${a}" "-f;-O;-n;3;-s;OG_KOKKOS;-w;work_K_1;${t}/model;b" "entry args, omp entry, $np = 3")
file(WRITE "${t}/rt/a/input/ww3_ounf.nml" "")
file(MAKE_DIRECTORY "${t}/regtests/a/input")
file(WRITE "${t}/regtests/a/input/ww3_ounf.nml" "")
ww3gpu_entry_args(a 2 F a "-s K1 -w work_K1" "${t}" 4)
expect("${a}" "-o;netcdf;-s;K1_KOKKOS;-w;work_F_2;${t}/model;a" "entry args, -o netcdf added")
ww3gpu_entry_args(a 2 F a "-s K1 -w work_K1g -g G2 -N -o both" "${t}" 4)
expect("${a}" "-g;G2;-N;-o;both;-s;K1_KOKKOS;-w;work_F_2;${t}/model;a" "entry args, -o kept")
ww3gpu_entry_args(a 4 K b "-s MH -w work_MH -f -p $mpi -n $nr -t $nth" "${t}" 2 3)
expect("${a}" "-f;-p;mpirun;-n;3;-t;2;-s;MH_KOKKOS;-w;work_K_4;${t}/model;b" "entry args, hybrid MPI entry")
ww3gpu_entry_args(a 6 K u "-s MPI_OMPH -w work_a -m grdset_a -f -p $mpi -n $npl  -t $nth1" "${t}" 2 8)
expect("${a}" "-m;grdset_a;-f;-p;mpirun;-n;8;-t;2;-s;MPI_OMPH_KOKKOS;-w;work_K_6;${t}/model;u" "entry args, the ufs entries' $npl and $nth1")
ww3gpu_entry_args(a 5 F b "-s NOFILE -s PD -w work_PD -f -p $mpi -n $(( $np -1 ))" "${t}" 1 4)
expect("${a}" "-f;-p;mpirun;-n;3;-s;PD_KOKKOS;-w;work_F_5;${t}/model;b" "entry args, $(( $np -1 )) and the last -s")
ww3gpu_entry_args(a 7 K u "-s MPI -w work_c_npl -m grdset_c -f -p $mpi -n $halfnp" "${t}" 1 3)
expect("${a}" "-m;grdset_c;-f;-p;mpirun;-n;1;-s;MPI_KOKKOS;-w;work_K_7;${t}/model;u" "entry args, $halfnp rounds down")
ww3gpu_entry_args(a 3 K a "-i input2 -w work_I" "${t}" 4)
expect("${a}" "-i;input2;-s;KOKKOS;-w;work_K_3;${t}/model;a" "entry args, no -s, no ounf in input2")

# --- ordered per-local-rank CUDA placement plan ----------------------------------------------
ww3gpu_cuda_device_plan(device_plan "2,GPU-12345678-1234-1234-1234-123456789abc" 2 "" "")
expect("${device_plan}" "0=2;1=GPU-12345678-1234-1234-1234-123456789abc"
  "CUDA device plan preserves local-rank order")
ww3gpu_cuda_mpi_wrapper(wrapper_script /usr/bin/mpirun 2 ${device_plan})
if(NOT wrapper_script MATCHES "--host 'localhost:2' -np 1 env CUDA_VISIBLE_DEVICES='2' WW_KOKKOS_DEVICE_ID=0" OR
   NOT wrapper_script MATCHES ": -np 1 env CUDA_VISIBLE_DEVICES='GPU-12345678-1234-1234-1234-123456789abc' WW_KOKKOS_DEVICE_ID=0")
  fail("CUDA MPI launcher plan does not preserve ordered per-rank visibility")
endif()
find_program(bash_executable bash REQUIRED)
file(WRITE "${t}/cuda_mpi_wrapper.sh" "${wrapper_script}")
execute_process(COMMAND "${bash_executable}" -n "${t}/cuda_mpi_wrapper.sh"
  RESULT_VARIABLE wrapper_syntax_rc OUTPUT_QUIET ERROR_QUIET)
if(NOT wrapper_syntax_rc EQUAL 0)
  fail("CUDA MPI launcher wrapper has invalid shell syntax")
endif()
ww3gpu_rank_wrapper_args(wrapped /tmp/cuda-mpi.sh -f -p mpirun -n 2 -s MPI)
expect("${wrapped}" "-f;-p;/tmp/cuda-mpi.sh;-n;2;-s;MPI"
  "CUDA launcher wrapper replaces only the run_cmake_test launcher")
set(device_plan_fixture "${t}/cuda_device_plan.cmake")
file(WRITE "${device_plan_fixture}"
  "include(\"${CMAKE_CURRENT_LIST_DIR}/ww3gpu_common.cmake\")\n"
  "ww3gpu_cuda_device_plan(plan \"\${DEVICES}\" \"\${RANKS}\" \"\${VISIBLE}\" \"\${DEVICE}\")\n")
foreach(args
    "0,,1|2|||"
    "gpu0,1|2|||"
    "0|2|||"
    "0,0|2|||"
    "0,1|2|0,1||"
    "0,1|2||1|")
  string(REPLACE "|" ";" values "${args}")
  list(GET values 0 devices)
  list(GET values 1 ranks)
  list(GET values 2 visible)
  list(GET values 3 device)
  execute_process(COMMAND "${CMAKE_COMMAND}" "-DDEVICES=${devices}" "-DRANKS=${ranks}"
      "-DVISIBLE=${visible}" "-DDEVICE=${device}" -P "${device_plan_fixture}"
    RESULT_VARIABLE plan_rc OUTPUT_QUIET ERROR_QUIET)
  if(plan_rc EQUAL 0)
    fail("CUDA device plan accepted malformed list or conflicting override: ${args}")
  endif()
endforeach()

ww3gpu_has_ounf(y "${t}/rt/a/input")
ww3gpu_has_ounf(n "${t}/rt/b/input")
if(NOT y OR n)
  fail("has_ounf")
endif()
ww3gpu_opt_of(w -w -s K1 -w work_Z -g G)
ww3gpu_opt_of(o -o -s K1)
ww3gpu_opt_of(l -s -s MPI -s PDLIB -w x)
expect("${w}|${o}|${l}" "work_Z||PDLIB" "opt_of")

# --- the row verdict ---------------------------------------------------------------------
set(ok "1\ta\tK1\tyes\tyes\tyes\t0/9\tPASS\ths,fp\t10\t7\t-s K1")
set(diff "1\ta\tK1\tyes\tyes\tyes\t3/9\tPASS\ths,fp\t10\t7\t-s K1")
foreach(c
    "pass|OFF|0|${ok}"
    "neither-ran|OFF|1|2\ta\tK2\tno\tno\tno\tn/a\tn/a\t-\t5\t0\t-s K2"
    "fortran-missing|OFF|1|1\ta\tK1\tyes\tkokkos-only\tyes\tn/a\tn/a\t-\t10\t7\t-s K1"
    "gqm-no-spectra|ON|0|1\ta\tK1\tyes\tyes\tyes\t0/9\tPASS\ths\t10\t0\t-s K1"
    "nccmp-fail|OFF|1|1\ta\tK1\tyes\tyes\tyes\t0/9\tFAIL\ths\t10\t0\t-s K1"
    "nc-missing|OFF|1|1\ta\tK1\tyes\tyes\tyes\t0/9\tMISSING\t-\t10\t0\t-s K1"
    "kokkos-missing|OFF|1|1\ta\tK1\tyes\tfortran-only\tno\tn/a\tn/a\t-\t10\t0\t-s K1"
    "no-kokkos-log|OFF|1|1\ta\tK1\tyes\tyes\tno\t0/9\tPASS\ths\t10\t0\t-s K1"
    "test.comp-diff-lax|OFF|0|${diff}"
    "test.comp-diff-strict|ON|1|${diff}"
    "test.comp-same-strict|ON|0|${ok}")
  string(REPLACE "|" ";" c "${c}")
  list(GET c 0 name)
  list(GET c 1 strict)
  list(GET c 2 want)
  list(GET c 3 row)
  ww3gpu_row_verdict(why "${row}" ${strict})
  if(why STREQUAL "")
    set(got 0)
  else()
    set(got 1)
  endif()
  expect("${got}" "${want}" "verdict '${name}' (${why})")
endforeach()

# --- WW3GPU_KOKKOS: parts.d, the preset, the run environment, the parts line, the words ------
file(MAKE_DIRECTORY "${t}/parts.d")
file(WRITE "${t}/parts.d/a.txt" "# a unit\nPART SRCE\nCOUNT WW_KOKKOS_SRCE_COUNT\n\nFILE model/src/w3srcemd.F90\n")
file(WRITE "${t}/parts.d/b.txt" "PART XYP3\nPART KTP3\nPART OUTG\nPART IOPE\nPART UPDV\nPART CPRT\nCOUNT WW_KOKKOS_PROP3_COUNT\n")
ww3gpu_parts_d(pp pc "${t}/parts.d")
expect("${pp}|${pc}" "SRCE;XYP3;KTP3;OUTG;IOPE;UPDV;CPRT|WW_KOKKOS_SRCE_COUNT;WW_KOKKOS_PROP3_COUNT" "parts.d")
ww3gpu_kokkos_preset(f resident "${pp}")
expect("${f}" "SRCE;XYP3;KTP3;OUTG;IOPE;UPDV;CPRT" "preset resident")
ww3gpu_kokkos_preset(f all "${pp}")
expect("${f}" "ALL" "preset all")
ww3gpu_kokkos_preset(f none "${pp}")
expect("${f}" "" "preset none")
ww3gpu_kokkos_preset(f "SRCE,XYP3" "${pp}")
expect("${f}" "SRCE;XYP3" "preset of a part list")
ww3gpu_kokkos_preset(f "SRCE,BOGUS" "${pp}")
if(NOT f MATCHES "^ERROR:'BOGUS'")
  fail("preset with an unknown part: ${f}")
endif()
# The presets come from presets.txt: a fixture table with another preset, and a name it lacks.
set(_real_presets "${WW3GPU_PRESETS_TXT}")
set(WW3GPU_PRESETS_TXT "${t}/presets.txt")
file(WRITE "${WW3GPU_PRESETS_TXT}" "# a table\nPRESET resident SRCE,XYP3\nPRESET lean SRCE\n")
ww3gpu_kokkos_preset(f resident "${pp}")
expect("${f}" "SRCE;XYP3" "preset resident read from presets.txt")
ww3gpu_kokkos_preset(f lean "${pp}")
expect("${f}" "SRCE" "a second preset of presets.txt")
ww3gpu_kokkos_preset(f bogus "${pp}")
if(NOT f MATCHES "^ERROR:'bogus' is not a preset")
  fail("an unknown preset: ${f}")
endif()
set(WW3GPU_PRESETS_TXT "${_real_presets}")
ww3gpu_kokkos_env(e K "SRCE" "SRCE;XYP3" "WW_KOKKOS_SRCE_COUNT")
expect("${e}" "WW_KOKKOS_ALL=0;WW_KOKKOS_STRICT=1;WW_KOKKOS_VA_POISON=1;WW_KOKKOS_PRESET=;WW_KOKKOS_SRCE=1;WW_KOKKOS_XYP3=;WW_KOKKOS_SRCE_COUNT=1" "env, Kokkos run of a part list: strict, poison on")
set(WW3GPU_VA_POISON 0)
ww3gpu_kokkos_env(e K "SRCE" "SRCE;XYP3" "")
expect("${e}" "WW_KOKKOS_ALL=0;WW_KOKKOS_STRICT=1;WW_KOKKOS_VA_POISON=0;WW_KOKKOS_PRESET=;WW_KOKKOS_SRCE=1;WW_KOKKOS_XYP3=" "env, a caller's WW_KOKKOS_VA_POISON=0 turns the poison off")
unset(WW3GPU_VA_POISON)
ww3gpu_kokkos_env(e F "SRCE" "SRCE;XYP3" "WW_KOKKOS_SRCE_COUNT")
expect("${e}" "WW_KOKKOS_ALL=0;WW_KOKKOS_STRICT=;WW_KOKKOS_VA_POISON=;WW_KOKKOS_PRESET=;WW_KOKKOS_SRCE=;WW_KOKKOS_XYP3=;WW_KOKKOS_SRCE_COUNT=" "env, Fortran run: ALL=0, nothing inherited")
ww3gpu_kokkos_env(e K "ALL" "SRCE" "")
expect("${e}" "WW_KOKKOS_ALL=1;WW_KOKKOS_STRICT=;WW_KOKKOS_VA_POISON=1;WW_KOKKOS_PRESET=;WW_KOKKOS_SRCE=" "env, Kokkos run of all: fallbacks counted, not stopped; poison on")
ww3gpu_kokkos_env(e G "ALL" "SRCE" "")
expect("${e}" "WW_KOKKOS_ALL=0;WW_KOKKOS_STRICT=;WW_KOKKOS_VA_POISON=;WW_KOKKOS_PRESET=;WW_KOKKOS_SRCE=" "env, the repeated Fortran run of all")
set(pl "  Kokkos parts (K Kokkos, F Fortran): SNL1=F SRCE=K GATH=F XYP3=K KTP3=K (3 of 5 on Kokkos)")
ww3gpu_parts_line_check(m "${pl}" "SRCE;XYP3;KTP3")
expect("${m}" "" "parts line, every part on Kokkos")
ww3gpu_parts_line_check(m "${pl}" "SRCE;GATH;OUTG")
expect("${m}" "GATH,OUTG" "parts line, a part on the Fortran and one not printed")
ww3gpu_parts_line_check(m "${pl}" "ALL")
expect("${m}" "" "parts line, all with parts on Kokkos")
ww3gpu_parts_line_check(m "  Kokkos parts (K Kokkos, F Fortran): SRCE=F (0 of 1 on Kokkos)" "ALL")
expect("${m}" "ALL" "parts line, all with none on Kokkos")
ww3gpu_parts_line_check(m "no such line" "SRCE")
expect("${m}" "line" "no parts line")
# Per-part execution evidence uses repeated rank counters as a sum. A part can be built and
# selected but have no calls; absent counters stay `missing`, not zero. The parts line is the
# banner evidence and also shows a built but unselected part.
set(_ev_parts "  Kokkos parts (K Kokkos, F Fortran): SRCE=K XYP3=K GATH=F (2 of 3 on Kokkos)")
set(_ev_counts
  "ww_kokkos: W3SRCE spectra computed: 4"
  "ww_kokkos: W3SRCE spectra computed: 6"
  "ww_kokkos: W3XYP3 spectra: 0")
ww3gpu_part_execution(ev "SRCE;XYP3" "${_ev_parts}" "${_ev_counts}")
expect("${ev}" "SRCE:built=yes,selected=yes,banner=yes,count=10,positive=yes;XYP3:built=yes,selected=yes,banner=yes,count=0,positive=no"
  "part evidence: summed MPI counters and selected no-call routine")
ww3gpu_part_execution(ev "SRCE" "${_ev_parts}" "${_ev_counts}")
expect("${ev}" "SRCE:built=yes,selected=yes,banner=yes,count=10,positive=yes" "part evidence: built but unselected excluded")
ww3gpu_part_execution(ev "SRCE;XYP3" "${_ev_parts}" __MISSING_LOG__)
expect("${ev}" "SRCE:built=yes,selected=yes,banner=yes,count=missing,positive=unknown;XYP3:built=yes,selected=yes,banner=yes,count=missing,positive=unknown"
  "part evidence: missing counters are not zero")
ww3gpu_part_execution(ev "SRCE" "" "__MISSING_LOG__")
expect("${ev}" "SRCE:built=unknown,selected=yes,banner=no,count=missing,positive=unknown" "part evidence: no banner means build state is unknown")
set(_counter_fixture "${t}/part_counters.log")
file(WRITE "${_counter_fixture}"
  "ww_kokkos: W3XYP3 spectra: 8\n"
  "ww_kokkos: W3KTP3 point calls: 3\n"
  "ww_kokkos: W3OUTG Kokkos calls: 2\n"
  "ww_kokkos: W3SIC4 points: 4\n"
  "ww_kokkos: W3OUTG fields copied back D2H: 9\n"
  "ww_kokkos: unrelated diagnostic\n")
ww3gpu_read_part_counters(extracted "${_counter_fixture}")
expect("${extracted}"
  "ww_kokkos: W3XYP3 spectra: 8;ww_kokkos: W3KTP3 point calls: 3;ww_kokkos: W3OUTG Kokkos calls: 2;ww_kokkos: W3SIC4 points: 4"
  "part counter extraction: alternate shapes retained, unrelated lines dropped")
ww3gpu_part_execution(ev "XYP3;KTP3" "${_ev_parts}" "${extracted}")
expect("${ev}" "XYP3:built=yes,selected=yes,banner=yes,count=8,positive=yes;KTP3:built=no,selected=yes,banner=no,count=3,positive=yes"
  "part evidence: alternate counter formats")
ww3gpu_read_part_counters(extracted "${t}/no-such-counter-log")
expect("${extracted}" "__MISSING_LOG__" "part counter extraction: missing log")
ww3gpu_part_execution(ev "OUTG" "${_ev_parts}" "ww_kokkos: unrelated diagnostic")
expect("${ev}" "OUTG:built=no,selected=yes,banner=no,count=missing,positive=unknown" "part evidence: expected zero counter line is missing")
ww3gpu_part_execution(ev "FLX1" "${_ev_parts}" "ww_kokkos: unrelated diagnostic")
expect("${ev}" "FLX1:built=no,selected=yes,banner=no,count=0,positive=no" "part evidence: FLX suppresses its zero counter line")
foreach(part PDLIB IOPE UPDV)
  ww3gpu_part_execution(ev "${part}" "${_ev_parts}" "ww_kokkos: unrelated diagnostic")
  expect("${ev}" "${part}:built=no,selected=yes,banner=no,count=unsupported,positive=unknown" "part evidence: ${part} has no per-part printer")
endforeach()
ww3gpu_part_execution(ev "UNKNOWN" "${_ev_parts}" "ww_kokkos: unrelated diagnostic")
expect("${ev}" "UNKNOWN:built=no,selected=yes,banner=no,count=unreadable,positive=unknown" "part evidence: unrecognized counter format")
ww3gpu_port_banner_only(banner_only "2c2\n<   Kokkos parts (K Kokkos, F Fortran): SRCE=F\n---\n>   Kokkos parts (K Kokkos, F Fortran): SRCE=K")
if(NOT banner_only)
  fail("port_banner fixture: banner-only fort difference was not classified")
endif()
ww3gpu_port_banner_only(banner_only "2c2\n<   Kokkos parts (K Kokkos, F Fortran): SRCE=F\n---\n> model output")
if(banner_only)
  fail("port_banner fixture: a model line was incorrectly classified as a banner")
endif()
ww3gpu_select_entries(W "${t}/rt/bin/matrix.base" "${t}/rt" all ANY "ST4;NL1;!PDLIB")
list(LENGTH W_TESTS nw)
expect("${nw}" "11" "selection by the words ST4 NL1 !PDLIB (NL3, NL1X, FLX5 and PDLIB out)")
ww3gpu_select_entries(W "${t}/rt/bin/matrix.base" "${t}/rt" serial ANY "ST4;NL1;!PDLIB")
expect("${W_TESTS}" "a;a;b;b;a;b" "serial selection by words, tests")
ww3gpu_select_entries(W "${t}/rt/bin/matrix.base" "${t}/rt" all ANY)
list(LENGTH W_TESTS nw)
expect("${nw}" "15" "selection ANY without words: every switch file but ST4 with FLX5")
ww3gpu_sel_desc(d omp ANY "ST4;NL1;!PDLIB")
expect("${d}" "switch with the words ST4 NL1 !PDLIB and OMPG or OMPH, no MPI; $np = WW3GPU_OMP_THREADS" "selection text for words")

ww3gpu_lab_switch(s "NOGRB SHRD OMPG PR3 UQ FLX0 LN0 ST4 NL1 BT0 DB0 TR0 BS0 IC0 IS0 REF0 O0 O1 MGW"
  "F90 NOGRB SHRD PR3 UQ FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0 XX0 O0")
expect("${s}" "NOGRB SHRD OMPG PR3 UQ O0 O1 MGW FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0"
  "lab switch: source terms replaced, the rest kept in order")
ww3gpu_lab_switch(s "DIST MPI PR3 UQ FLX0 SEED FLD2 ST4 NL1 BT1 DB1 TR0 BS0 IC0 IS0 REF0"
  "F90 SHRD PR3 UQ FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0")
expect("${s}" "DIST MPI PR3 UQ FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0"
  "lab switch: SEED (s_ln) and FLD2 (dstress) replaced too")
ww3gpu_lab_switch(s "NOGRB DIST MPI OMPG OMPH PR3 UQ FLX2 LN1 ST2 STAB2 NL1 BT0 DB0 TR0 BS0 IC0 IS0 REF0 WNT1 WNX1 RWND CRT1 CRX1 MGW MGP MGG MGWIND O0 O1"
  "F90 NOGRB NOPA LRB4 NC4 SHRD PR3 UQ FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0 XX0 WNT1 WNX1 RWND CRT1 CRX1 O0 O1 O2 O3 O4 O5 O6 O7 O14")
expect("${s}" "NOGRB DIST MPI OMPG OMPH PR3 UQ WNT1 WNX1 RWND CRT1 CRX1 MGW MGP MGG MGWIND O0 O1 FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0"
  "lab switch: structured hybrid MPI+OpenMP+moving-grid keys kept, source terms replaced")
ww3gpu_lab_switch(s "NOGRB TRKNC DIST MPI SCRIP PR3 UQ PDLIB SCOTCH FLX0 LN1 ST4 STAB0 NL1 BT4 DB1 MLIM TR1 BS0 IC4 IS0 REF1 UOST WNT2 WNX1 RWND CRT1 CRX1 O0 O1"
  "F90 NOGRB NOPA LRB4 NC4 SHRD PR3 UQ FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0 XX0 WNT1 WNX1 RWND CRT1 CRX1 O0 O1 O2 O3 O4 O5 O6 O7 O14")
expect("${s}" "NOGRB TRKNC DIST MPI SCRIP PR3 UQ PDLIB SCOTCH UOST WNT2 WNX1 RWND CRT1 CRX1 O0 O1 FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0"
  "lab switch: unstructured DIST MPI PDLIB SCOTCH and UOST kept, source terms replaced")

# --- the nccmp-tol parser ------------------------------------------------------------------
set(out "variable   n  dropped  max|d|  rms  max rel  verdict\n-----------\nhs 1 0 0 0 0  PASS\nfp 1 0 0 0 0  FAIL\nlat 1 0 0 0 0  unlisted\nnccmp-tol: note: 'dir' is listed but not in both files\nnccmp-tol: FAIL (2 judged, 1 unlisted)\n")
ww3gpu_judged_vars(j "${out}")
expect("${j}" "hs,fp" "judged_vars")

# --- WW3's ftp script: version, URL, cp lines, staging ------------------------------------
file(MAKE_DIRECTORY "${t}/w/model/bin")
file(WRITE "${t}/w/model/bin/ww3_from_ftp.sh" [=[
ww3ver=v1.2.3
  wget --no-check-certificate https://ftp.emc.ncep.noaa.gov/static_files/public/WW3/ww3_from_ftp.${ww3ver}.tar.gz
cp -r data_regtests/a/input/*.nc  regtests/a/input/
cp -r data_regtests/a/input/w.nc regtests/a/input2/r.nc
cp -r data_regtests/z/input/* regtests/z/input/
# cp -r data_regtests/a/x regtests/a/
]=])
set(ftp "${t}/w/model/bin/ww3_from_ftp.sh")
ww3gpu_ftp_version(v u "${ftp}")
expect("${v}|${u}" "v1.2.3|https://ftp.emc.ncep.noaa.gov/static_files/public/WW3/ww3_from_ftp.v1.2.3.tar.gz" "ftp version and URL")
ww3gpu_ftp_copies(cp "${ftp}")
expect("${cp_SRC}|${cp_DST}" "a/input/*.nc;a/input/w.nc;z/input/*|a/input/;a/input2/r.nc;z/input/" "ftp cp lines")
file(MAKE_DIRECTORY "${t}/cache/a/input")
file(WRITE "${t}/cache/a/input/w.nc" "w")
file(WRITE "${t}/cache/a/input/v.nc" "v")
ww3gpu_stage_data(n "${t}/cache" "${t}/st" a "${ftp}")
if(NOT n EQUAL 3 OR NOT EXISTS "${t}/st/a/input/v.nc" OR NOT EXISTS "${t}/st/a/input/w.nc"
   OR NOT EXISTS "${t}/st/a/input2/r.nc" OR IS_DIRECTORY "${t}/st/a/input2/r.nc")
  fail("stage_data copied ${n}")
endif()
ww3gpu_stage_data(n "${t}/nocache" "${t}/st" a "${ftp}")
expect("${n}" "-1" "stage_data with the data needed and no cache")
ww3gpu_stage_data(n "${t}/nocache" "${t}/st" b "${ftp}")
expect("${n}" "0" "stage_data for a test that needs no data")

# --- summary.cmake: backend header, legacy default, synthetic rows (openmp vs cuda) --------
file(MAKE_DIRECTORY "${t}/fake_root" "${t}/fake_ww3")
set(_syn_r1 "1\ta\tK1\tyes\tyes\tyes\t0/9\tPASS\ths,fp\t10\t7\t-\t-\t-s K1\n")
set(_syn_r2 "2\tb\tK2\tyes\tyes\tyes\t3/9\tPASS\ths,fp\t12\t5\t-\t0/9\t-s K2\n")
foreach(case_spec "openmp;openmp;openmp" "cuda;cuda;cuda" "legacy;;openmp")
  list(GET case_spec 0 tag)
  list(GET case_spec 1 cfg_backend)
  list(GET case_spec 2 want_backend)
  set(sout "${t}/sum_${tag}")
  file(MAKE_DIRECTORY "${sout}/rows")
  file(WRITE "${sout}/rows/1.tsv" "${_syn_r1}")
  file(WRITE "${sout}/rows/2.tsv" "${_syn_r2}")
  set(cfg "${sout}/config.cmake")
  set(cfg_body
    "set(WW3GPU_ROOT \"${t}/fake_root\")\n"
    "set(WW3GPU_WW3 \"${t}/fake_ww3\")\n"
    "set(WW3GPU_OUT \"${sout}\")\n"
    "set(WW3GPU_DATA \"${t}/data\")\n"
    "set(WW3GPU_SELECTION \"mpi\")\n"
    "set(WW3GPU_PHYSICS \"NL1\")\n"
    "set(WW3GPU_WORDS \"\")\n"
    "set(WW3GPU_ROUTINES \"SNL1\")\n"
    "set(WW3GPU_FLAGS \"\")\n"
    "set(WW3GPU_KOKKOS \"\")\n"
    "set(WW3GPU_OMP_THREADS \"2\")\n"
    "set(WW3GPU_MPI_RANKS \"2\")\n"
    "set(WW3GPU_OMP_NESTED OFF)\n"
    "set(WW3GPU_STRICT ON)\n"
    "set(WW3GPU_LAB_SWITCH OFF)\n")
  string(CONCAT cfg_text ${cfg_body})
  if(NOT cfg_backend STREQUAL "")
    string(APPEND cfg_text "set(WW3GPU_BACKEND \"${cfg_backend}\")\n")
  endif()
  file(WRITE "${cfg}" "${cfg_text}")
  set(_env_args --unset=WW_KOKKOS_XYP3_DEVICE_MPI --unset=CUDA_VISIBLE_DEVICES --unset=WW_KOKKOS_DEVICE_ID)
  if(tag STREQUAL "openmp")
    list(APPEND _env_args "WW_KOKKOS_XYP3_DEVICE_MPI=0")
  elseif(tag STREQUAL "cuda")
    list(APPEND _env_args "WW_KOKKOS_XYP3_DEVICE_MPI=1" "CUDA_VISIBLE_DEVICES=0,1" "WW_KOKKOS_DEVICE_ID=0")
  endif()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env ${_env_args}
            "${CMAKE_COMMAND}" -DCONFIG=${cfg} -P "${CMAKE_CURRENT_LIST_DIR}/summary.cmake"
    OUTPUT_QUIET ERROR_VARIABLE _serr RESULT_VARIABLE _src)
  if(NOT _src EQUAL 0)
    fail("summary.cmake (${tag}) exited ${_src}:\n${_serr}")
  endif()
  file(READ "${sout}/summary.tsv" _raw)
  string(FIND "${_raw}" "\nn\ttest\t" _sep)
  if(_sep EQUAL -1)
    fail("summary.cmake (${tag}) missing TSV column header")
  endif()
  string(SUBSTRING "${_raw}" 0 ${_sep} _hdr_${tag})
  math(EXPR _boff "${_sep} + 1")
  string(SUBSTRING "${_raw}" ${_boff} -1 _body_${tag})
  string(REGEX MATCH "(^|\n)# backend: ([^\n]*)" _bm "${_hdr_${tag}}")
  expect("${CMAKE_MATCH_2}" "${want_backend}" "summary.cmake (${tag}) backend header")
  string(REGEX MATCH "(^|\n)# transport mode \\(WW_KOKKOS_XYP3_DEVICE_MPI\\): ([^\n]*)" _tm "${_hdr_${tag}}")
  set(_got_transport "${CMAKE_MATCH_2}")
  if(tag STREQUAL "openmp")
    set(_want_transport "0")
  elseif(tag STREQUAL "cuda")
    set(_want_transport "1")
  else()
    set(_want_transport "unset")
  endif()
  expect("${_got_transport}" "${_want_transport}" "summary.cmake (${tag}) transport mode")
  string(REGEX MATCH "(^|\n)# device mapping: ([^\n]*)" _dm "${_hdr_${tag}}")
  set(_got_devices "${CMAKE_MATCH_2}")
  if(tag STREQUAL "cuda")
    set(_want_devices "CUDA_VISIBLE_DEVICES=0,1; WW_KOKKOS_DEVICE_ID=0")
  else()
    set(_want_devices "CUDA_VISIBLE_DEVICES=unset; WW_KOKKOS_DEVICE_ID=unset")
  endif()
  expect("${_got_devices}" "${_want_devices}" "summary.cmake (${tag}) device mapping")
endforeach()
if(_hdr_openmp STREQUAL _hdr_cuda)
  fail("summary.cmake: openmp and cuda headers should differ")
endif()
expect("${_body_openmp}" "${_body_cuda}" "summary.cmake: TSV data identical for openmp and cuda")
expect("${_body_openmp}" "${_body_legacy}" "summary.cmake: TSV data identical for openmp and legacy default")
foreach(tag openmp cuda)
  string(FIND "${_body_${tag}}" "\n" _nl)
  math(EXPR _roff "${_nl} + 1")
  string(SUBSTRING "${_body_${tag}}" ${_roff} -1 _rtxt)
  string(STRIP "${_rtxt}" _rtxt)
  string(REPLACE "\n" ";" _rlist "${_rtxt}")
  set(_verdicts_${tag} "")
  foreach(_r IN LISTS _rlist)
    ww3gpu_row_verdict(_v "${_r}" ON)
    list(APPEND _verdicts_${tag} "[${_v}]")
  endforeach()
endforeach()
expect("${_verdicts_openmp}" "[];[test.comp: 3/9 files differ (WW3GPU_STRICT)]" "summary.cmake: strict verdicts on synthetic openmp rows")
expect("${_verdicts_cuda}" "${_verdicts_openmp}" "summary.cmake: strict verdicts identical for openmp and cuda")

# --- stage.cmake switch-word filter --------------------------------------------------------
set(sww3 "${t}/stage_ww3")
file(MAKE_DIRECTORY
  "${sww3}/model/bin"
  "${sww3}/regtests/bin"
  "${sww3}/regtests/case_keep/input"
  "${sww3}/regtests/case_drop/input")
file(WRITE "${sww3}/model/bin/ww3_from_ftp.sh" "# empty fixture\n")
set(sw_keep "F90 DIST MPI ST4 NL1\n")
set(sw_drop "F90 DIST MPI PDLIB ST4 NL1\n")
file(WRITE "${sww3}/regtests/case_keep/input/switch_KEEP" "${sw_keep}")
file(WRITE "${sww3}/regtests/case_drop/input/switch_DROP" "${sw_drop}")
file(WRITE "${sww3}/regtests/bin/matrix.base" [=[
    echo "$rtst -s KEEP -w work_KEEP -p $mpi -n $np $ww3 case_keep" >> matrix.body
    echo "$rtst -s DROP -w work_DROP -p $mpi -n $np $ww3 case_drop" >> matrix.body
]=])
file(GLOB_RECURSE stage_src_before RELATIVE "${sww3}" "${sww3}/*")
list(SORT stage_src_before)

# Filtered fresh stage: only case_keep matches ST4;NL1;!PDLIB; case_drop is excluded.
set(sout_f "${t}/stage_out_filtered")
set(scfg_f "${t}/stage_cfg_filtered.cmake")
file(WRITE "${scfg_f}"
  "set(WW3GPU_ROOT [==[${sww3}]==])\n"
  "set(WW3GPU_WW3 [==[${sww3}]==])\n"
  "set(WW3GPU_DATA [==[${t}/stage_nodata]==])\n"
  "set(WW3GPU_SELECTION [==[mpi]==])\n"
  "set(WW3GPU_PHYSICS [==[ANY]==])\n"
  "set(WW3GPU_WORDS [==[ST4;NL1;!PDLIB]==])\n"
  "set(WW3GPU_LAB_SWITCH [==[OFF]==])\n"
  "set(WW3GPU_OUT [==[${sout_f}]==])\n"
  "set(WW3GPU_STAGE [==[${sout_f}/regtests]==])\n")
execute_process(
  COMMAND "${CMAKE_COMMAND}" "-DCONFIG=${scfg_f}" -P "${CMAKE_CURRENT_LIST_DIR}/stage.cmake"
  RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  fail("stage.cmake (filtered) failed (${rc}): ${out}${err}")
endif()
if(NOT EXISTS "${sout_f}/regtests/case_keep/input/switch_KEEP_KOKKOS")
  fail("stage.cmake (filtered): expected case_keep/input/switch_KEEP_KOKKOS to be staged")
endif()
file(READ "${sout_f}/regtests/case_keep/input/switch_KEEP_KOKKOS" got_keep)
expect("${got_keep}" "F90 DIST MPI ST4 NL1 KOKKOS\n" "stage.cmake (filtered): KOKKOS switch contents")
if(EXISTS "${sout_f}/regtests/case_drop")
  fail("stage.cmake (filtered): excluded case_drop was staged")
endif()

# Empty filter: current behavior kept (both MPI entries are staged).
set(sout_e "${t}/stage_out_empty")
set(scfg_e "${t}/stage_cfg_empty.cmake")
file(WRITE "${scfg_e}"
  "set(WW3GPU_ROOT [==[${sww3}]==])\n"
  "set(WW3GPU_WW3 [==[${sww3}]==])\n"
  "set(WW3GPU_DATA [==[${t}/stage_nodata]==])\n"
  "set(WW3GPU_SELECTION [==[mpi]==])\n"
  "set(WW3GPU_PHYSICS [==[NL1]==])\n"
  "set(WW3GPU_WORDS [==[]==])\n"
  "set(WW3GPU_LAB_SWITCH [==[OFF]==])\n"
  "set(WW3GPU_OUT [==[${sout_e}]==])\n"
  "set(WW3GPU_STAGE [==[${sout_e}/regtests]==])\n")
execute_process(
  COMMAND "${CMAKE_COMMAND}" "-DCONFIG=${scfg_e}" -P "${CMAKE_CURRENT_LIST_DIR}/stage.cmake"
  RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  fail("stage.cmake (empty filter) failed (${rc}): ${out}${err}")
endif()
if(NOT EXISTS "${sout_e}/regtests/case_keep/input/switch_KEEP_KOKKOS"
   OR NOT EXISTS "${sout_e}/regtests/case_drop/input/switch_DROP_KOKKOS")
  fail("stage.cmake (empty filter): expected both case_keep and case_drop KOKKOS switches to be staged")
endif()
file(READ "${sout_e}/regtests/case_drop/input/switch_DROP_KOKKOS" got_drop)
expect("${got_drop}" "F90 DIST MPI PDLIB ST4 NL1 KOKKOS\n" "stage.cmake (empty filter): case_drop KOKKOS switch contents")

# Fixture sources stayed read-only.
file(GLOB_RECURSE stage_src_after RELATIVE "${sww3}" "${sww3}/*")
list(SORT stage_src_after)
expect("${stage_src_after}" "${stage_src_before}" "stage.cmake: fixture source tree unchanged")
file(READ "${sww3}/regtests/case_keep/input/switch_KEEP" src_keep_after)
file(READ "${sww3}/regtests/case_drop/input/switch_DROP" src_drop_after)
expect("${src_keep_after}|${src_drop_after}" "${sw_keep}|${sw_drop}" "stage.cmake: fixture switch files unchanged")

# --- CPU/CUDA configuration contract: same options select the same synthetic CTest entries --
# These two source templates exercise MPI and OpenMP filters. Configure separately for each
# backend, then compare only normalized entry test names; the distinct build directories ensure
# the CMake caches cannot overwrite each other. No test entry is run.
set(matrix_ww3 "${t}/matrix_ww3")
file(MAKE_DIRECTORY
  "${matrix_ww3}/regtests/bin"
  "${matrix_ww3}/model/src"
  "${matrix_ww3}/model/bin"
  "${matrix_ww3}/regtests/case_mpi/input"
  "${matrix_ww3}/regtests/case_omp/input")
file(WRITE "${matrix_ww3}/model/src/w3kokkosmd.F90" "! synthetic matrix fixture\n")
file(WRITE "${matrix_ww3}/model/bin/ww3_from_ftp.sh" "ww3ver=7.14\n")
file(WRITE "${matrix_ww3}/regtests/case_mpi/input/switch_SYN_MPI" "F90 DIST MPI ST4 NL1 PR3 UQ SHRD\n")
file(WRITE "${matrix_ww3}/regtests/case_omp/input/switch_SYN_OMP" "F90 OMPG ST4 NL1 PR3 UQ SHRD\n")
file(WRITE "${matrix_ww3}/regtests/bin/matrix.base" [=[
    echo "$rtst -s SYN_MPI -p $mpi -n $np $ww3 case_mpi" >> matrix.body
    echo "$rtst -s SYN_OMP -f -O -n $np $ww3 case_omp" >> matrix.body
]=])

function(matrix_contract_list out backend)
  set(build "${t}/matrix_contract_${backend}")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}/.." -B "${build}"
      "-DWW3GPU_WW3=${matrix_ww3}"
      -DWW3GPU_SELECTION=all
      -DWW3GPU_BACKEND=${backend}
      -DWW3GPU_ROUTINES=SPR4
      -DWW3GPU_KOKKOS=resident
      "-DWW3GPU_SWITCH_WORDS=ST4;NL1;PR3;UQ;SHRD;!PDLIB;!MGP;!MGG"
      -DWW3GPU_LAB_SWITCH=ON
      -DWW3GPU_MPI_RANKS=2
      -DWW3GPU_OMP_THREADS=3
      -DWW3GPU_OMP_NESTED=ON
    RESULT_VARIABLE rc OUTPUT_VARIABLE cout ERROR_VARIABLE cerr)
  if(NOT rc EQUAL 0)
    fail("matrix contract configure (${backend}) failed: ${cout}${cerr}")
  endif()
  execute_process(
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${build}" -N -L entry -FA ".*"
    RESULT_VARIABLE rc OUTPUT_VARIABLE listing ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    fail("matrix contract CTest list (${backend}) failed: ${listing}${err}")
  endif()
  string(REGEX MATCHALL "Test #[0-9]+: [^\n]+" rows "${listing}")
  set(names "")
  foreach(row IN LISTS rows)
    string(REGEX REPLACE "^Test #[0-9]+: " "" name "${row}")
    list(APPEND names "${name}")
  endforeach()
  set(${out} "${names}" PARENT_SCOPE)
endfunction()

matrix_contract_list(openmp_entries openmp)
matrix_contract_list(cuda_entries cuda)
expect("${openmp_entries}" "001:case_mpi:SYN_MPI;002:case_omp:SYN_OMP"
  "matrix contract: synthetic filter selects one MPI and one OpenMP entry")
expect("${cuda_entries}" "${openmp_entries}"
  "matrix contract: normalized CPU and CUDA CTest lists match")
if(NOT IS_DIRECTORY "${t}/matrix_contract_openmp" OR NOT IS_DIRECTORY "${t}/matrix_contract_cuda")
  fail("matrix contract: CPU and CUDA configuration directories must be distinct")
endif()

# --- explicit MPI resident profile: switch filter and runtime flags agree -------------------
ww3gpu_matrix_profile(profile_selection profile_flags profile_words profile_lab mpi-resident)
expect("${profile_selection}" mpi "MPI resident profile selects MPI")
expect("${profile_flags}" resident "MPI resident profile reuses the full resident preset")
expect("${profile_words}" "DIST;MPI;PR3;UQ;!PDLIB;!MGP;!MGG;!REFRX;!IG1;!O8;!O9;!T;!SHRD;!S;!T0;!T1;!UOST;!DEBUGSRC;!DEBUGRUN;!NLS;!NNT"
  "MPI resident profile requires its MPI propagation and output guards")
expect("${profile_lab}" ON "MPI resident profile overlays the lab source terms")
ww3gpu_parts_d(profile_parts profile_counts "${CMAKE_CURRENT_LIST_DIR}/../../kokkos/src/fortran_iface/parts.d")
ww3gpu_kokkos_preset(profile_runtime_flags "${profile_flags}" "${profile_parts}")
expect("${profile_runtime_flags}" "SRCE;XYP3;KTP3;OUTG;IOPE;UPDV;CPRT"
  "MPI resident profile resolves the runtime preset without dropping a resident part")
ww3gpu_kokkos_env(profile_env K "${profile_runtime_flags}" "${profile_parts}" "${profile_counts}")
foreach(pair
    "WW_KOKKOS_SRCE=1" "WW_KOKKOS_XYP3=1" "WW_KOKKOS_KTP3=1" "WW_KOKKOS_OUTG=1"
    "WW_KOKKOS_IOPE=1" "WW_KOKKOS_UPDV=1" "WW_KOKKOS_CPRT=1"
    "WW_KOKKOS_STRICT=1" "WW_KOKKOS_VA_POISON=1")
  if(NOT "${pair}" IN_LIST profile_env)
    fail("MPI resident profile runtime flags omit ${pair}: ${profile_env}")
  endif()
endforeach()

file(MAKE_DIRECTORY
  "${matrix_ww3}/regtests/case_profile_dist/input"
  "${matrix_ww3}/regtests/case_profile_nodist/input"
  "${matrix_ww3}/regtests/case_profile_pdlib/input"
  "${matrix_ww3}/regtests/case_profile_shrd/input"
  "${matrix_ww3}/regtests/case_profile_ig1/input"
  "${matrix_ww3}/regtests/case_profile_unst/input"
  "${matrix_ww3}/regtests/case_profile_tripole/input"
  "${matrix_ww3}/regtests/case_profile_multi/input")
file(WRITE "${matrix_ww3}/regtests/case_profile_dist/input/switch_PROFILE_MPI_DIST" "F90 DIST MPI PR3 UQ\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_nodist/input/switch_PROFILE_MPI_NODIST" "F90 MPI PR3 UQ\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_pdlib/input/switch_PROFILE_MPI_PDLIB" "F90 DIST MPI PR3 UQ PDLIB\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_shrd/input/switch_PROFILE_MPI_SHRD" "F90 DIST MPI PR3 UQ SHRD\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_ig1/input/switch_PROFILE_MPI_IG1" "F90 DIST MPI PR3 UQ IG1\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_unst/input/switch_PROFILE_MPI_UNST" "F90 DIST MPI PR3 UQ\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_tripole/input/switch_PROFILE_MPI_TRIPOLE" "F90 DIST MPI PR3 UQ\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_multi/input/switch_PROFILE_MPI_MULTI" "F90 DIST MPI PR3 UQ\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_dist/input/ww3_grid.nml" "&GRID_NML\n GRID%TYPE = 'RECT'\n GRID%CLOS = 'NONE'\n/\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_nodist/input/ww3_grid.nml" "&GRID_NML\n GRID%TYPE = 'RECT'\n GRID%CLOS = 'NONE'\n/\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_pdlib/input/ww3_grid.nml" "&GRID_NML\n GRID%TYPE = 'RECT'\n GRID%CLOS = 'NONE'\n/\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_shrd/input/ww3_grid.nml" "&GRID_NML\n GRID%TYPE = 'RECT'\n GRID%CLOS = 'NONE'\n/\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_ig1/input/ww3_grid.nml" "&GRID_NML\n GRID%TYPE = 'RECT'\n GRID%CLOS = 'NONE'\n/\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_unst/input/ww3_grid.nml" "&GRID_NML\n GRID%TYPE = 'UNST'\n GRID%CLOS = 'NONE'\n/\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_tripole/input/ww3_grid.nml" "&GRID_NML\n GRID%TYPE = 'CURV'\n GRID%CLOS = 'TRPL'\n/\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_multi/input/ww3_multi_grdset_a.nml" "&MODEL_GRID_NML\n MODEL(1)%NAME = 'outer'\n MODEL(2)%NAME = 'inner'\n/\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_multi/input/ww3_grid_outer.nml" "&GRID_NML\n GRID%TYPE = 'RECT'\n GRID%CLOS = 'NONE'\n/\n")
file(WRITE "${matrix_ww3}/regtests/case_profile_multi/input/ww3_grid_inner.nml" "&GRID_NML\n GRID%TYPE = 'CURV'\n GRID%CLOS = 'NONE'\n/\n")
file(APPEND "${matrix_ww3}/regtests/bin/matrix.base" [=[
    echo "$rtst -s PROFILE_MPI_DIST -w profile_dist $ww3 case_profile_dist" >> matrix.body
    echo "$rtst -s PROFILE_MPI_NODIST -w profile_nodist $ww3 case_profile_nodist" >> matrix.body
    echo "$rtst -s PROFILE_MPI_PDLIB -w profile_pdlib $ww3 case_profile_pdlib" >> matrix.body
    echo "$rtst -s PROFILE_MPI_SHRD -w profile_shrd $ww3 case_profile_shrd" >> matrix.body
    echo "$rtst -s PROFILE_MPI_IG1 -w profile_ig1 $ww3 case_profile_ig1" >> matrix.body
    echo "$rtst -s PROFILE_MPI_UNST -w profile_unst $ww3 case_profile_unst" >> matrix.body
    echo "$rtst -s PROFILE_MPI_TRIPOLE -w profile_tripole $ww3 case_profile_tripole" >> matrix.body
    echo "$rtst -s PROFILE_MPI_MULTI -w profile_multi -m grdset_a $ww3 case_profile_multi" >> matrix.body
]=])
ww3gpu_select_entries(profile_entries "${matrix_ww3}/regtests/bin/matrix.base"
  "${matrix_ww3}/regtests" "${profile_selection}" ANY "${profile_words}" mpi-resident)
expect("${profile_entries_TESTS}" "case_profile_dist;case_profile_multi"
  "MPI resident profile selects eligible single- and multi-grid entries and excludes incompatible switches/grids")

# --- the pin -------------------------------------------------------------------------------
get_filename_component(ww3 "${CMAKE_CURRENT_LIST_DIR}/../../WW3-kokkos" ABSOLUTE)
if(EXISTS "${ww3}/regtests/bin/matrix.base")
  execute_process(COMMAND git -C "${ww3}" rev-parse --short HEAD OUTPUT_VARIABLE rev OUTPUT_STRIP_TRAILING_WHITESPACE)
  foreach(kv "serial;99" "omp;50" "mpi;161" "all;310")
    list(GET kv 0 k)
    list(GET kv 1 want)
    ww3gpu_select_entries(P "${ww3}/regtests/bin/matrix.base" "${ww3}/regtests" ${k})
    list(LENGTH P_TESTS n)
    expect("${n}" "${want}" "WW3@${rev} matrix.base, ${k} entries")
    message(STATUS "ww3gpu_matrix: WW3@${rev} matrix.base: ${n} ${k} entries")
  endforeach()
  foreach(kv "serial;7" "omp;0" "mpi;0" "all;7")
    list(GET kv 0 k)
    list(GET kv 1 want)
    ww3gpu_select_entries(P "${ww3}/regtests/bin/matrix.base" "${ww3}/regtests" ${k} ANY "ST4;NL1;PR3;UQ;SHRD;!PDLIB;!MGP;!MGG")
    list(LENGTH P_TESTS n)
    expect("${n}" "${want}" "WW3@${rev} matrix.base, ${k} entries of the resident preset")
    message(STATUS "ww3gpu_matrix: WW3@${rev} matrix.base: ${n} ${k} entries of the resident preset")
  endforeach()
  ww3gpu_matrix_profile(profile_selection profile_flags profile_words profile_lab mpi-resident)
  ww3gpu_select_entries(P "${ww3}/regtests/bin/matrix.base" "${ww3}/regtests"
    "${profile_selection}" ANY "${profile_words}" mpi-resident)
  list(LENGTH P_TESTS n)
  expect("${n}" "82" "WW3@${rev} mpi-resident profile entry count")
  foreach(i RANGE 0 999)
    if(i LESS n)
      list(GET P_TESTS ${i} test)
      ww3gpu_entry_opts(opts "${P_OPTS}" ${i})
      ww3gpu_words(tok "${opts}")
      ww3gpu_opt_of(sw -s ${tok})
      ww3gpu_opt_of(inp -i ${tok})
      if(inp STREQUAL "")
        set(inp input)
      endif()
      set(f "${ww3}/regtests/${test}/${inp}/switch")
      if(NOT sw STREQUAL "")
        string(APPEND f "_${sw}")
      endif()
      ww3gpu_switch_words(ok "${f}" "${profile_words}")
      if(NOT ok)
        fail("WW3@${rev} mpi-resident profile selected an incompatible switch: ${f}")
      endif()
    endif()
  endforeach()
  message(STATUS "ww3gpu_matrix: WW3@${rev} mpi-resident profile: ${n} switch- and grid-eligible entries")
  ww3gpu_parts_d(pp pc "${CMAKE_CURRENT_LIST_DIR}/../../kokkos/src/fortran_iface/parts.d")
  ww3gpu_kokkos_preset(f resident "${pp}")
  if(f MATCHES "^ERROR")
    fail("the resident preset is not in parts.d: ${f}")
  endif()
endif()

file(REMOVE_RECURSE "${t}")
message(STATUS "ww3gpu_matrix self-test: ok")
