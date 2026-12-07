# CUDA resident matrix validation on one RTX 4090

6 December 2026. Related work is [WFIP-0003](../WFIPs/WFIP-0003-kokkos-regtest-matrix.md) and #416.

## Test configuration

(v) The run uses ww3-gpu `f31d181` and its WW3 pin `cd057c92` in a separate
worktree with the pinned toolchain. The machine has an Intel Core i9-14900 and
one NVIDIA GeForce RTX 4090. CTest uses strict file comparison and runs each
matrix as one batch with one active test at a time.

```bash
WW3GPU_KOKKOS=resident WW3GPU_LAB_SWITCH=ON WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix-cuda 1 serial
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 1 mpi
```

(v) A CUDA matrix listing selects seven serial cases and 82 MPI cases at this
pin. The single-rank MPI run maps rank 0 to GPU 0. The launcher requires
distinct devices for multiple local ranks, so this configuration provides
single-rank coverage only.

## Temperature monitoring

(v) A local supervisor samples the RTX 4090 about every two seconds using
the following query and records the timestamp with each sample.

```bash
nvidia-smi -i 0 \
  --query-gpu=temperature.gpu,utilization.gpu,power.draw,memory.used \
  --format=csv,noheader,nounits
```

The supervisor starts a batch below 72 °C. It stops its matrix process group
if a sample reaches 78 °C or the sensor query fails. The two matrices run
sequentially on the same GPU. Telemetry represents the whole device.

## MPI fixture preflight

(v) Before starting the MPI cases, CTest passed the package build and data
staging. Its count fixture reported 88 entries while CTest had registered
82. The fixture omitted the profile argument to `ww3gpu_select_entries`,
so it counted six cases outside the resident grid filter. Passing the same
profile as the configuration restored the count of 82 and preserved the
serial count of seven. The MPI batch uses the count-fixture fix.

## Serial result

(v) The serial invocation passed all 11 CTest checks, including all seven model
pairs. The strict `test_comp` column in
`build/ww3-gpu-matrix-cuda-serial-kokkos-resident-lab/summary.tsv` records zero
differences across 190 file comparisons. The 5 km Adriatic entry (004) records
`0/23`, a passing `nccmp-tol` verdict and 137000 spectra processed by
`W3SRCE`. Six cases had a passing `nccmp-tol` verdict and entry 007 records
`n/a`.

(v) Across 604 samples in `run-evidence/serial-thermal.csv`, the GPU ranged from
39 to 48 °C. The thermal stop did not trigger.

## Single-rank MPI result through the four-job handoff

(v) The MPI run used ww3-gpu `5e179e8` and WW3 `cd057c92`. The first
batch ran one case at a time and passed entries 001 through 011. The
two-job batch added 18 passing entries. Entry 012, the 5 km Adriatic grid,
matched all 23 files and processed 137000 spectra through `W3SRCE`.

(v) The two-job batch produced five completed failure verdicts that still
stand at this revision. Entries 020 and 034 each differed on eight files
and had missing T01 and T02 primary-swell partition values. Entry 021
differed on three restart files. Entry 035 differed on 11 files and
failed the peak-frequency tolerance check. Each Fortran repeat matched
its original. On entry 032, both paths stopped at the same SCRIP
integration limit before generating comparable output. A later runtime
commit passed entry 020 separately. See the
[partition-output replay](2026-12-06-mpi-partition-output-parity.md).

(v) Entry 013 had a build failure and was selected for a clean retry.
At the four-job handoff, 29 cases had passed and 48 were selected for
execution, including the retry. The two-job telemetry peaked at 49 °C.
The four-job batch keeps one MPI rank per case on GPU 0 and retains
the 78 °C stop threshold.

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 4 mpi \
  -R '^(selection:count$|013:|03[6-9]:|0[4-7][0-9]:|08[0-2]:)'
```

The four-job outcome and the full MPI verdict on the later runtime
revision remain pending ⚠.

## Four-job MPI checkpoint

(v) At the checkpoint after entry 049 reported its result, the four-job
phase had added 11 distinct passes (036, 037 and 039 through 047).
Their strict rows recorded zero differences across 299 file comparisons.
That brings the combined count to 40 distinct passes from the 82-entry
selection. The repeat of entry 012 again matched all 23 files, so it
counts once. The four-job temperature trace had peaked at 50 °C.

(v) Entry 049 (`ww3_tbt1.1`, `BT8_MPI`) stopped at the model start-time
read in both paths. NetCDF post-processing also reported an error after
the model stopped. Entry 049 produced no completed comparison pair.
Entry 038 completed only the Kokkos path, so it also has no comparison
verdict. The isolated replay will revisit both cases.

The four-job continuation repeated entry 012 after the handoff. The
command for the checkpoint uses the same runtime and WW3 revisions as
the preceding MPI section.

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 4 mpi \
  -R '^(selection:count$|01[23]:|03[6-9]:|0[4-7][0-9]:|08[0-2]:)'
```

(v) Entry 048 added a strict pass, bringing the count to 41 distinct
passes. Entries 049 through 061 stopped on both paths while reading
`ww3_shel.inp`. At WW3 `cd057c92`, both logs for each case report
the same bad-integer error at `model/src/ww3_shel.F90:1333`.

(v) The generated switches for 049 through 061 all contain `BT1 IC0`.
The resident profile applies the lab switch in
`regtests/cmake/stage.cmake:47–48`. In WW3 at this pin,
`model/src/ww3_shel.F90:658–680` sets the first forcing index to
`-7` when the original experimental bottom-friction or ice switch
is active. With the lab switch, the legacy forcing loop at lines
1244–1251 reads fewer records. The start-time read then encounters
a forcing flag in place of an integer.

```bash
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
rg -B1 'Bad integer' "$matrix"/logs/{49..61}.{F,K}.log
rg 'BT1.*IC0' "$matrix"/build_{49..61}_SHRD/switch
```

(v) The four-job temperature peak remained 50 °C.

(v) Entries 054 through 058 repeated the shared `ww3_shel.inp` error.
Entries 062 and 063 stopped while building the coupling dependency on
both paths. For entry 062, `COMP.err` reports that the archiver received
conflicting operation options. In the generated MPEU build directory,
`make -n libmpeu.a` prints `ar libmpeu.a ...` with no operation argument.
The resulting missing MCT module prevents the coupling build from
finishing. The dependency build failure supplies no port comparison.

## OASIS dependency build

(v) Entries 062, 063 and 065 through 068 stopped during the OASIS3-MCT
build. The MCT makefile expands its archiver command to
`ar libmpeu.a …`. The archiver rejects the command and the later
PSMILe compile cannot find `mct_mod.mod`.

```bash
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
rg 'two different operation' \
  "$matrix"/regtests/ww3_tp2.14/work_F_{62,63,65,66,67,68}/work_oasis3-mct/COMP.err
```

(v) In a scratch copy of OASIS3-MCT, setting `AR = @AR@ cr` in
`lib/mct/Makefile.conf.in` let `make -f TopMakefileOasis3` produce
`libmpeu.a`, `libmct.a`, `libscrip.a` and `libpsmile.MPI1.a`
under the pinned CUDA shell. Coupled WW3 replay is pending ⚠.

(v) Entries 064 and 070 built but stopped at the CUDA MPI launcher
in both paths. Their driver logs show the literal `-n $halfnp`
because the CTest argument expansion leaves that token unresolved.
Entry 064 subsequently failed to open the missing gridded output.
Its coupled runner at WW3 `cd057c92`,
`regtests/bin/run_cmake_test:1530–1546`, also splits the requested
ranks between WW3 and the toy coupler. A coupled replay needs a rank
count that leaves both programs with a rank.

```bash
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
rg -n 'Running now|unexpected run_cmake_test' "$matrix"/logs/{64,70}.{F,K}.log
```

## Isolated replays of entries 013 and 038

(v) At ww3-gpu `712b002` and WW3 `cd057c92`, a separate single-job
CUDA matrix completed both pairs. Entry 013 matched all 25 files and
entry 038 matched all 44 files. Both passed the tolerance check. The
isolated replay trace peaked at 52 °C across 398 samples. These verdicts
apply to the replay revision.

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 1 mpi \
  -R '^(selection:count$|013:|038:)'
```

## UFS gridded output parity

(v) Entries 069 and 071 (`ww3_ufs1.1`) each differ in two of 30
files: `out_grd.glo_5deg` and `ww3_ounf_glo_5deg/ww3.202104.nc`.
Both repeat Fortran comparisons match all 30 files. The CUDA
`W3SRCE` counter reports 33286 spectra in each case.

(v) The tolerance diagnostic passes the judged variables and reports
missing partition values in the CUDA NetCDF output. For each of
`phs`, `ptp` and `pdir`, partitions 0, 1 and 2 have 4343, 1411
and 250 cells, respectively, where the Fortran output is valid.
Both entries fail strict comparison.

```bash
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
cat "$matrix"/logs/{69,71}.test_comp.port.log
rg 'NaN/fill|nccmp-tol: PASS' "$matrix"/logs/{69,71}.nccmp.log
```

(v) Entry 072 repeats this failure on `grdset_d`. The Fortran repeat
matched all 29 files, and the CUDA path differed in the same two global
gridded products. Its diagnostic reports 3731, 1063 and 147 missing
cells for partitions 0, 1 and 2 in each of `phs`, `ptp` and `pdir`.
The evidence is in `logs/72.test_comp.port.log` and `logs/72.nccmp.log`
under the MPI matrix build directory.

## UFS one-degree output and coupled startup

(v) At ww3-gpu `5e179e8` with WW3 `cd057c92`, entries 073
through 076 each differed in the native and NetCDF one-degree gridded
outputs. Entries 073 through 075 differed in two of 30 files. Entry
076 differed in two of 29 files. Each Fortran repeat matched every
file, and all four entries failed strict comparison.

(v) Entries 077, 078, 081 and 082 stopped on both paths before the
build because `ESMFMKFILE` was unset. The Earth System Modeling
Framework (ESMF) dependency build and coupled replay are pending ⚠.

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 4 mpi \
  -R '^(selection:count$|07[3-8]:|08[12]:)'
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
rg 'Warning:' "$matrix"/logs/{73,74,75,76}.test_comp.port.log
rg 'ESMFMKFILE must be defined' "$matrix"/logs/{77,78,81,82}.{F,K}.log
```

## ESMF coupled replay startup, 7 December

(v) The replay of entries 077 and 078 used ww3-gpu `84c0efc`,
WW3 `cd057c92` and ESMF 8.9.0 built with the pinned GNU Fortran
and Open MPI toolchain. The coupled diagnostic executable linked
against WW3's ESMF library with the matrix's `MPI_KOKKOS` switch.
The same executable was staged for each comparison path.

(v) Both paths reached `InitializeP1` and stopped when WW3 read the
external clock at `model/src/wmesmfmd.F90:981`. The scratch driver
replaced its default run sequence without setting the clock on the
new slot. Setting the slot's clock before adding the run elements
let initialization continue.

(v) The scratch driver then registered the six partitioned Stokes
drift velocity fields and the wave bottom current period requested
by `model/src/wmesmfmd.F90:1230-1290`. The staged ESMF configuration
used the start and stop dates from the WW3 inputs. Both Fortran runs
reached `ModelAdvance` on 1 April 2021. The strict comparison
verdicts are pending ⚠.

```bash
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
rg '^(start|stop)_time:' "$matrix/regtests/ww3_ufs1.1/input/ww3_esmf.rc"
rg 'current time: 2021|entered ModelAdvance' \
  "$matrix"/regtests/ww3_ufs1.1/work_F_{77,78}/PET0.ESMF_LogFile
```

## Strict UFS replays of entries 073 and 076, 7 December

(v) The two-job replay used ww3-gpu `511a2e0`, WW3 `cd057c92`,
and one MPI rank and one OpenMP thread per case on the RTX 4090.
Entry 073 matched all 30 files and entry 076 matched all 29 files
in strict `test.comp`. Both entries also passed `nccmp-tol` and
recorded activity in the resident source-term and propagation
kernels. The earlier baseline differed in two files per case.

(v) The replay's GPU trace peaked at 51 °C. The trace sampled the
whole GPU while other jobs shared the device.

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 2 mpi \
  -R '^(selection:count$|073:|076:)'
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
cut -f1-10 "$matrix"/rows/{73,76}.tsv
```

## Strict UFS replays of entries 074 and 075, 7 December

(v) Entries 074 and 075 passed on the same code and WW3 pin. Each
matched all 30 files in strict `test.comp`, passed `nccmp-tol` and
recorded resident source-term and propagation activity. All six
CTest checks passed, including the summary. The fresh build
followed a failed Fortran compiler check in the reused directory.

```bash
isolated=$(mktemp -d "$PWD/build/ufs-074-075-clean.XXXXXX")
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just "ww3gpu_build=$isolated/matrix-" \
  ww3-gpu-matrix-cuda 2 mpi -R '^(selection:count$|074:|075:)'
cut -f1-10 "$isolated/matrix-cuda-mpi-resident"/rows/{74,75}.tsv
```
