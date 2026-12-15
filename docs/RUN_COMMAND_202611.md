# One run command, six runtimes (November 2026)

`just run` is `scripts/ww3-gpu.sh`: one command that runs a wave case in any of six runtimes, on a
regular or a triangular grid, with wind fetched fresh from ECMWF and sea surface temperature from
the Copernicus Marine Service. The owner asked for it on 11 November 2026, for the two systems
that run WAVEWATCH III from this repository: ondaseventos (LabECO/UFSC) first, marola second
([`IFS_FORCING_202611.md`](IFS_FORCING_202611.md), "Who consumes ww3-gpu").

Everything below marked `(v)` was run or read on 2026-11-11 in a cloud container: 4 cores,
x86_64, Ubuntu 24.04, gfortran 13.3.0, CMake 3.28.3, netCDF, NCO and ecCodes from apt, cargo
1.97.0, with `WW3GPU_IN_SHELL=1` so the script skips `nix develop`. That is the host alternative
of [`TOOLCHAIN.md`](TOOLCHAIN.md), not the pinned toolchain: the pinned shell could not be built
there (the network policy of the container refused one source archive of the Nix closure) ⚠. So
nothing here is a reference time or a bit-for-bit verdict, and no GPU was used.

## The six runtimes

The WW3 reference is MetOcean WAVEWATCH III `7.14.mos-92e2cf6`, built by
`--ww3` (v, the release tag matches the `WW3-metocean-7.14/` pin).
The strict Kokkos matrix compares each run with Fortran in the same executable.

```bash
just run --ww3      <case> [--cpu]
just run --ww3-gpu  <case> [--cpu|--gpu] [--kokkos all|none|<PART,...>]
just run --chaceon  <case> [--cpu|--gpu]          # --cceon is the same flag
just run --ww4      smoke|full [--cpu]
# <case> is smoke, full, coast, or --case <dir> [--wind ifs|<file.nc>] [--temp cmems|<file.nc>]
```

| Runtime | Source | What runs | State on 2026-11-11 |
|---|---|---|---|
| `--ww3` | `WW3-metocean-7.14/`: metocean/WW3 `92e2cf66`, tag `7.14.mos-92e2cf6` | MetOcean's WW3 as written, Fortran, `switches/switch_lab_shrd` | `(v)` `smoke`, `full`, a regular grid and a triangular grid on IFS wind reached "End of program" |
| `--ww3-gpu --cpu` | `WW3/`: the h0ffmann/WW3 fork, plus `kokkos/` | the Fortran and the Kokkos port in one executable, Kokkos on OpenMP, compared with each other and with `--ww3-noaa` | ⚠ not built in that container (no Kokkos 5 without the pinned toolchain); `health.yml` runs `smoke` on every pull request |
| `--ww3-gpu --gpu` | the same | the same on Kokkos' CUDA backend | ⚠ not run: only with the owner supervising (AGENTS.md, "Running on the GPU") |
| `--chaceon --cpu` | `chaceon/`: h0ffmann/chaceon `89a11e4` | WW3 in Rust (`ww3_grid`, `ww3_strt`, `ww3_prnc`, `ww3_shel`), compared with `--ww3` built with chaceon's switch | `(v)` `smoke` and a regular grid on IFS wind ran; the comparison is counted, not judged, on x86_64 (below) |
| `--chaceon --gpu` | the same | nothing: exit 5 | `(v)` "Nothing has run on a real GPU, the PTX has never executed" (`chaceon/README.md:37` at `89a11e4`; its SPIR-V kernels run on CPU Vulkan), so there is no GPU run to start |
| `--ww4` | `WW4/`: h0ffmann/WW4 | WAVEWATCH IV, when it is released: exit 5 while a part the case needs is not ported (`scripts/ww4_parts.py`) | unchanged by this work |

A seventh mode is not a runtime. `--ww3-noaa` builds pure NOAA-EMC/WW3 at `03adda91`, the commit
the fork branched from, and is what `--ww3-gpu` is compared with pair to pair. NOAA's WW3 has no
submodule since 11 November 2026 (the owner: "should be only metocean for now"): the commit is in
the fork's own history, `kokkos/src/fortran_iface/WW3_BASE` names it, and `scripts/ww3_base.sh`
(`just ww3-base export`) writes its tree to `WW3-noaa/`, a directory git ignores, before
`--ww3-noaa` builds `(v)` the tree it writes is the removed submodule's, `diff -rq`, 2026-11-11. Until 11 November 2026 that mode was named `--ww3`; a log entry, a plan or an ADR written
before that date means NOAA's WW3 by `--ww3`.

`--cpu` is the default everywhere. `--ww3 --gpu`, `--ww3-noaa --gpu` and `--ww4 --gpu` are
refused (exit 64): none has a GPU path.

For `--ww3-gpu <case> --repeat N` (`N > 1`), run 1 keeps its parity check against `--ww3-noaa` (the
fork's base commit), and the repeated timing loop compares `--ww3-gpu` against `--ww3` (MetOcean's
WW3 7.14 from `WW3-metocean-7.14/`). Because MetOcean's WW3 does not compile with `OMPG`, `--repeat`
defaults the `--ww3` baseline to `switch_lab_mpi` at the host's physical core count (or
`WW3GPU_MPI_RANKS`) whenever the caller's switch contains `OMPG`, and otherwise reuses the caller's
switch. `WW3GPU_PERF_REF_SWITCH` and `WW3GPU_PERF_REF_MPI_RANKS` override the `--ww3` baseline
switch and rank count. `--ww3-gpu coast --repeat N` (`N > 1`) is refused (exit 64) because
MetOcean's `ww3_bounc` fails on `coast` (`model/src/ww3_bounc.F90:556`, v).

## CUDA with MPI

For a supervised single-node run, select a lab MPI switch and give each local
rank its own GPU. List GPU ordinals or full GPU UUIDs in `CUDA_VISIBLE_DEVICES`.
Open MPI assigns the first listed GPU to local rank 0, and so on. For example,
on a node with two GPUs:

```bash
CUDA_VISIBLE_DEVICES=0,1 WW3GPU_MPI_RANKS=2 WW3GPU_SWITCH=switch_lab_mpi \
  just run --ww3-gpu full --gpu --kokkos resident
```

Use the same case, switch, rank count, and Kokkos parts for the CPU comparison:

```bash
WW3GPU_MPI_RANKS=2 WW3GPU_SWITCH=switch_lab_mpi \
  just run --ww3-gpu full --cpu --kokkos resident
```

The CUDA run still asks for confirmation at the terminal. The executable
built with CUDA initializes Kokkos even for its Fortran reference
(`model/src/w3initmd.F90:753-772`), so both runs of that executable use the
same GPU placement. The pure NOAA build uses the same MPI rank count on
the CPU. ⚠ A supervised model run and the parity comparison are pending.

For the opt-in XYP3 device-buffer exchange, `WW_KOKKOS_XYP3_DEVICE_MPI=1`
must be present in every rank's environment. The runner inherits it through
the MPI launcher in both halves of its pair; only the Kokkos half enters
`W3KOKKOS_EXCH_INIT`, and only when XYP3 is enabled (`WW3@30cd0999`,
`model/src/w3kokkos_prop3md.F90:213-220`; exchange selection at
`model/src/w3kokkos_exchmd.F90:103-117` and
`model/src/w3kokkos_prop3md.F90:423-471`). The shell accepts only `0` or `1`.
`1` still requires CUDA buffers and CUDA-aware MPI on every grid rank; the
Fortran collective rejects mixed or incapable requests. This selects the
device exchange path only when XYP3 is selected and its setup succeeds. ⚠
No device transport run is claimed.

To compile the CUDA MPI variant without running WW3, use the build-only form
below on a CUDA-capable toolchain. It does not require `CUDA_VISIBLE_DEVICES`
or the supervised-run confirmation (v, `scripts/ww3-gpu.sh`, read
2026-12-05):

```bash
WW_KOKKOS_XYP3_DEVICE_MPI=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 \
  just run --ww3-gpu full --gpu --kokkos resident --build-only
```

The synthetic runner self-test verifies that the setting reaches two child
rank processes; it does not verify MPI's CUDA-aware capability or execute
the device exchange (v, [issue #337 trace](log/2026-12-05-xyp3-device-mpi-runner.md)).

A launcher that sets no per-rank environment still gets one device per
node-local rank: `W3INIT` splits `MPI_COMM_WORLD` by shared memory and
reports the node-local rank to the shim (`ww_kokkos_local_rank`, PATCH.md
section 43). The device id is `WW_KOKKOS_DEVICE_ID` when set, else the
node-local rank, else 0. A rank beyond the device count stops at
initialization; give each rank a `CUDA_VISIBLE_DEVICES` entry or a
`WW_KOKKOS_DEVICE_ID` as above. With `OMP_NUM_THREADS` unset, the Kokkos
OpenMP pool of each rank is capped at the hardware threads divided by the
node-local rank count; set `OMP_NUM_THREADS` to choose the count yourself.

## Compare MPI CPU and CUDA results

Use the comparison recipe to build and run both sides with one switch, case,
and Kokkos preset. Set the same rank count for a matched MPI comparison. The
CUDA run asks for terminal supervision; run it only in the owner’s validation
phase (v, `scripts/ww3-gpu-compare.sh` and `scripts/ww3-gpu.sh`, read
2026-12-05):

```bash
CUDA_VISIBLE_DEVICES=0,1 \
  WW3GPU_CPU_MPI_RANKS=2 WW3GPU_GPU_MPI_RANKS=2 \
  just compare-ww3-gpu-mpi full
```

Use `--build-only` first to compile both variants without running WW3 or using
CUDA devices (v, `scripts/ww3-gpu-compare.sh --self-test`, run
2026-12-05):

```bash
WW3GPU_CPU_MPI_RANKS=2 WW3GPU_GPU_MPI_RANKS=2 \
  just compare-ww3-gpu-mpi full --build-only
```

The report records each side’s mode, switch, rank count, OpenMP thread count,
and Kokkos parts. It classifies the result as `identical` only when both sides
produce the same files with every byte equal. `differing` means the file sets
match but one or more files differ. `asymmetric` means the settings or result
file sets differ. `missing` means neither side produced NetCDF output, and
`child-failure` names a run or build command that exited nonzero. A successful
build-only comparison is `build-only`. `nccmp-tol` runs as a diagnostic for
byte-different files; even a tolerance pass remains `differing` and exits
nonzero (v, `scripts/ww3-gpu-compare.sh --self-test`, run 2026-12-05). No
model result is claimed by the commands above; runtime comparison remains
pending owner validation ⚠.

## CPU and CUDA regtest matrix configuration

`just ww3-gpu-matrix` and `just ww3-gpu-matrix-cuda` accept the same matrix
configuration: choose `serial`, `omp`, `mpi`, or `all` as the selection;
`WW3GPU_ROUTINES` selects routines; `WW3GPU_KOKKOS` selects a preset;
`WW3GPU_SWITCH_WORDS` filters switches; and `WW3GPU_LAB_SWITCH=ON` applies
the lab switch overlay. Both recipes pass `WW3GPU_MPI_RANKS`,
`WW3GPU_OMP_THREADS`, and `WW3GPU_OMP_NESTED` to CMake. Commas and spaces in
the switch-word list are normalized to semicolons. The CUDA recipe sets
`WW3GPU_BACKEND=cuda`, uses a CUDA-specific build directory, and keeps the
supervised GPU confirmation guard (v, `justfile` and `regtests/CMakeLists.txt`
checked 2026-12-05).

These commands configure and list matrix entries for each backend with the
same filters. `ctest -N` does not execute a WW3 entry or access a GPU (v,
`regtests/CMakeLists.txt` and `justfile`, checked 2026-12-05). A CUDA matrix
run still requires GPU supervision:

```bash
args=(-DWW3GPU_SELECTION=mpi -DWW3GPU_ROUTINES=SPR4 -DWW3GPU_KOKKOS=resident
  '-DWW3GPU_SWITCH_WORDS=ST4;NL1;PR3;UQ;SHRD;!PDLIB;!MGP;!MGG'
  -DWW3GPU_LAB_SWITCH=ON -DWW3GPU_MPI_RANKS=2 -DWW3GPU_OMP_THREADS=4
  -DWW3GPU_OMP_NESTED=ON)
nix develop picasso/labs/pratico#ww3 --command cmake -S regtests \
  -B build/matrix-openmp-list -DWW3GPU_BACKEND=openmp "${args[@]}"
nix develop picasso/labs/pratico#ww3 --command ctest \
  --test-dir build/matrix-openmp-list -N -L entry -FA '.*'
nix develop picasso/labs/pratico#cuda --command cmake -S regtests \
  -B build/matrix-cuda-list -DWW3GPU_BACKEND=cuda "${args[@]}"
nix develop picasso/labs/pratico#cuda --command ctest \
  --test-dir build/matrix-cuda-list -N -L entry -FA '.*'
```

The matrix selftest configures synthetic MPI and OpenMP entries for the CPU
and CUDA backends in separate build directories, then compares normalized
CTest entry lists. It runs no entries (v, `regtests/cmake/selftest.cmake`,
checked 2026-12-05). Run it with `just ww3-gpu-matrix-selftest`.

## MPI validation handoff (2026-12-05)

The owner validation session starts from one recorded root commit and WW3
gitlink. At pickup, record them with `git rev-parse HEAD` and
`git ls-tree HEAD WW3`; the pins checked for this handoff were
`f5bcf364b8ea5100d692df98c0684f3524c9dd53` and
`30cd099928291f671ce137b561971e7768ce763a` (v, 2026-12-05). The sequence
and evidence links are in the [dated handoff log](log/2026-12-05-mpi-validation-handoff.md).

Run these stages in order. The first three are build or static-evidence checks;
they do not run WW3 (v, the listed commands; 2026-12-05). The model runs and
matrix replay remain pending until the owner opens the validation phase
(ADR-0016) ⚠.

1. **Build the CPU and CUDA MPI variants.** Run
   `bash scripts/mpi-build-sweep.sh --backend cpu` and
   `bash scripts/mpi-build-sweep.sh --backend cuda`. Each sweep builds the
   seven listed switch variants with one MPI rank and `--build-only` (v,
   `scripts/mpi-build-sweep.sh`, read 2026-12-05); the
   combined run recorded in the [MPI build-only sweep report](log/2026-12-04-mpi-build-only-sweep.md)
   completed all 14 builds (v, that report). The CUDA link record includes a
   libcuda stub caveat, so it is build evidence only (v, that report). Read the
   [CPU MPI toolchain provenance](log/2026-12-05-cpu-mpi-toolchain-provenance.md),
   [installed Kokkos MPI check](log/2026-12-05-installed-kokkos-mpi-check.md),
   and [PDLIB callback build](log/2026-12-04-pdlib-mpi-cuda-build.md). These
   records are on `main` after PRs #343 to #346 merged (v, main history checked
   2026-12-05).
2. **Review case selection before launching.** Use the merged
   [MPI case-to-part map](log/2026-12-04-mpi-cases-kokkos-parts.md) and
   [launch-flag map](log/2026-12-04-map-mpi-part-flags.md). The generated
   coverage manifest (`scripts/mpi_case_coverage.py` and
   `docs/log/2026-12-05-mpi-coverage-manifest.md`) merged in
   [PR #351](https://github.com/h0ffmann/ww3-gpu/pull/351). It reports 342 MPI
   command templates, including 181 with unknown guards (v, manifest
   reproduction commands); these are source-template inventory rows, not
   runtime matrix selections. Per-part execution evidence from
   [PR #349](https://github.com/h0ffmann/ww3-gpu/pull/349) is now on `main`, with
   its report at `docs/log/2026-12-05-mpi-part-execution-evidence.md` (v, main
   history checked 2026-12-05). It records per-part build, selection, banner,
   and count evidence; runtime entries remain pending the owner validation
   phase ⚠. The static case map and generated manifest identify candidates and
   source templates, not proof that runtime matrix entries selected a part.
3. **Read the memory and transport checks.** The
   [spectrum-write audit](log/2026-12-04-mpi-audit-spectrum-writes.md) and
   [spectrum-read audit](log/2026-12-04-mpi-audit-spectrum-reads.md) identify
   the sync points and expected counters. The
   [CUDA-aware flag audit](log/2026-12-04-check-cuda-aware-flag.md) and
   [node-local rank record](log/2026-12-04-m8-local-rank.md) describe how the
   optional device transport is selected and how each local rank gets a
   device (v, the linked records). These are static/build checks; device
   transport and transfer counters still need an owner-supervised run ⚠.
4. **Run CPU MPI first, at one rank and then two.** Use the same switch,
   case, and Kokkos parts for both runs. For example:

   ```bash
   WW_KOKKOS_VA_COUNT=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=1 \
     just run --ww3-gpu full --cpu --kokkos resident
   WW_KOKKOS_VA_COUNT=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 \
     just run --ww3-gpu full --cpu --kokkos resident
   ```

   Record the full command, root and WW3 pins, `W3KOKKOS_REPORT` part banner
   and positive per-part counters, pair-comparison output, and transfer-count
   output. Do not report a selected part as exercised when it has no positive
   call count. These runs have not been performed for this handoff ⚠.
5. **Discover the MPI resident matrix on CPU.** The generic `resident` profile
   still selects zero MPI entries because its default filter requires `SHRD`
   (v, `regtests/CMakeLists.txt` and
   [`ww3gpu_common.cmake`](../regtests/cmake/ww3gpu_common.cmake), read
   2026-12-05). Use `WW3GPU_PROFILE=mpi-resident` to select the full resident
   preset with the lab source overlay. The profile requires `DIST MPI PR3 UQ`,
   excludes the pinned switch guards, and reads the selected grid namelists to
   exclude unstructured and tripole grids (v, `WW3@cd057c92`,
   `model/src/w3kokkos_prop3md.F90:165-219`,
   `model/src/w3kokkos_outgmd.F90:71-96`,
   `model/src/w3kokkos_updvmd.F90:51-70`,
   `model/src/w3kokkos_cprtmd.F90:63-93`,
   `model/src/w3kokkos_pntmd.F90:45-66`, read 2026-12-05). The profile selected
   82 entries at that pin (v, `WW3GPU_PROFILE=mpi-resident just ww3-gpu-matrix-list mpi`;
   `just ww3-gpu-matrix-selftest` checks the same pinned selection and its expected count). Discovery below lists CTest
   entries only. The first two commands below discover the matrix; the final
   two run WW3 and remain for the owner’s validation phase ⚠.

   ```bash
   WW3GPU_PROFILE=mpi-resident just ww3-gpu-matrix-list mpi
   WW3GPU_PROFILE=mpi-resident just ww3-gpu-matrix 8 mpi -N
   WW3GPU_PROFILE=mpi-resident just ww3-gpu-matrix 8 mpi -R 'ww3_tp2\.15:MPI'
   WW3GPU_PROFILE=mpi-resident just ww3-gpu-matrix 8 mpi
   ```

   `-N` lists selected CTest entries only. Run the model commands during the
   owner’s validation phase, and preserve the summary, parts line,
   `test.comp`, per-part counters, and `WW_KOKKOS_VA_COUNT=1` output. Runtime
   parity is pending ⚠. Use the per-part CTest commands in the case-to-part
   map for opt-in parts such as `PDLIB` and `IC4`.
6. **Run CUDA MPI with the owner present.** Allocate one visible device per
   local rank: one device for one rank, two devices for two ranks (v,
   `scripts/ww3-gpu.sh:661-672`, read 2026-12-05). For two
   devices, the run command is:

   ```bash
   WW_KOKKOS_VA_COUNT=1 CUDA_VISIBLE_DEVICES=0,1 WW3GPU_MPI_RANKS=2 WW3GPU_SWITCH=switch_lab_mpi \
     just run --ww3-gpu full --gpu --kokkos resident
   ```

   Repeat at one rank with `WW_KOKKOS_VA_COUNT=1 CUDA_VISIBLE_DEVICES=0` and
   `WW3GPU_MPI_RANKS=1`. Capture the rank-to-device messages, parity
   output, per-part counts, and `WW_KOKKOS_VA_COUNT=1` transfer report. No CUDA
   model run or GPU matrix run is claimed here ⚠.

Keep the matrix `WW3GPU_STRICT` setting at `ON`; a tolerance never turns a
different file into a pass (v, `regtests/CMakeLists.txt`, read 2026-12-05).
Do not run a GPU command without the owner at the terminal, and do not claim
bit parity, CUDA-aware transport success, or runtime speed from build-only or
static evidence.

## Which MetOcean WW3: 7.14

The owner's words were "--WW3 always on 7.13 MetOcean". metocean/WW3 has no 7.13: its tags are
`7.14`, `7.14.mos-92e2cf6` and `7.14.mos-cfcd089`, and its branches are `develop` and `mos-custom`
`(v)` `git ls-remote https://github.com/metocean/WW3`. NOAA-EMC/WW3 has no 7.13 tag either (its
tags are `6.07` and `6.07.1`) `(v)`. The submodule is therefore pinned to `7.14.mos-92e2cf6`
(`92e2cf66`, 2026-09-01), the ref the owner chose for ondaseventos on 2026-10-29
([log](log/2026-10-29-metocean-ww3-714-mos.md)), the one `docker/Dockerfile.ondaseventos` builds
and the one chaceon's own `WW3/` submodule holds `(v)` `git -C chaceon ls-tree HEAD WW3`. Asked
which ref "7.13" meant, the owner answered "7.14" on 11 November 2026 and asked that the
submodule's name say so: it is `WW3-metocean-7.14/`. `model/src/w3initmd.F90:129` at that commit
reads `WWVER = '7.14'`.

## Why `--ww3-gpu` is still compared with NOAA's WW3

The fork `WW3/` is NOAA's `03adda91` plus the KOKKOS patch. MetOcean's `92e2cf66` is NOAA's
`3eb8161` of June 2023 plus ten commits that change the arithmetic of ST4
([log](log/2026-10-29-metocean-ww3-714-mos.md)). The Kokkos kernels translate NOAA's 2026
arithmetic, so `--ww3` cannot be their bit-for-bit pair. Moving the fork is unit U1 of the
[plan of 2026-10-29](plans/2026-10-29-001-metocean-upstream-plan.md), and it is not a mechanical
rebase: the fork's diff applied to `92e2cf66` leaves 23 conflict hunks in four files
(`w3srcemd.F90` 8, `w3wavemd.F90` 13, `w3initmd.F90` 1, `w3iotrmd.F90` 1) `(v)`:

```bash
git -C WW3 diff 03adda91 96892c95 > patch.diff      # WW3/ needs both commits fetched
git -C <a clone of metocean/WW3 at 92e2cf66> apply --3way patch.diff
grep -c '^<<<<<<<' model/src/w3{srce,wave,init,iotr}md.F90
```

`w3srcemd.F90` and `w3wavemd.F90` are where the kernels are called, and the kernels themselves
would then have to be translated again from MetOcean's Fortran (plan units U3 to U5). This change
does unit U2 only: the reference `--ww3` builds is MetOcean's, in the one WW3 reference submodule,
and the fork keeps its base. Until U1, a difference between `--ww3` and `--ww3-gpu` on the same case is
MetOcean's ten commits and three years of NOAA's development, not the port ⚠.

## A case of your own: `--case <dir>`

`<dir>` holds `ww3_grid.nml`, `ww3_shel.nml` and the files they name, with paths relative to the
directory, and optionally `ww3_strt.inp`, `ww3_ounf.nml`, `ww3_ounp.nml`, `points.list` and
`ww3_prnc_<field>.nml`. The script copies it to `build/runs/<mode>-<name>/`, where `<name>` is
the directory's name, and never writes into it.

| Grid | `GRID%TYPE` | `--ww3` | `--ww3-gpu` | `--chaceon` |
|---|---|---|---|---|
| regular | `RECT` | `(v)` ran | runs every part ⚠ not run here | `(v)` ran |
| curvilinear | `CURV` | ⚠ not run | ⚠ not run | ⚠ not run |
| triangular | `UNST`, a Gmsh `.msh` | `(v)` ran | the per-point parts run; the `resident` preset refuses the grid (`kokkos/src/fortran_iface/PATCH.md`, section 30) ⚠ not run here | refused, exit 5: chaceon has no Rust for the unstructured propagation at its pin (`chaceon/README.md:50`, 0 of 10 108 lines) |

The triangular grid is WW3's unstructured grid, whose explicit and implicit schemes on triangles
are in `model/src/w3profsmd.F90`; the owner's "triangle grids like the one proposed by dr Aron
from NOAA" is read as that grid type ⚠ (asked). The script takes the type from the namelist, so a
case needs no flag for it.

### Run a 0.25° sample grid

Use the fetch-limited growth example with a regular longitude-latitude grid.
The case has 61 × 5 grid points, a flat 250 m seabed and uniform wind.
Run these commands from the repository root in Bash.

```bash
case_root=$(mktemp -d)
case_dir="$case_root/quarter-degree"
mkdir "$case_dir"
cp examples/01-fetch-limited-growth/*.nml "$case_dir/"

sed -i -E \
  -e "s/'FETCH CHANNEL 20KM'/'FETCH CHANNEL 0.25 DEG'/" \
  -e "s/'CART'/'SPHE'/" \
  -e 's/(RECT%S[XY] *= *)20000\./\10.25/' \
  "$case_dir/ww3_grid.nml"

awk 'BEGIN {
  for (j = 1; j <= 5; j++)
    for (i = 1; i <= 61; i++)
      printf "250%s", (i == 61 ? "\n" : " ")
}' > "$case_dir/depth.inp"
awk 'BEGIN {
  for (j = 1; j <= 5; j++)
    for (i = 1; i <= 61; i++)
      printf "%d%s", (i > 1), (i == 61 ? "\n" : " ")
}' > "$case_dir/mask.inp"
```

Use the same case directory for each command. The first run can build the executable.

```bash
# MetOcean Fortran on CPU
just run --ww3 --cpu --case "$case_dir"

# NOAA Fortran on CPU
just run --ww3-noaa --cpu --case "$case_dir"

# Kokkos on CPU with OpenMP
OMP_NUM_THREADS=4 just run --ww3-gpu --cpu --case "$case_dir" --repeat 3

# Kokkos on one NVIDIA GPU with CUDA
OMP_NUM_THREADS=4 just run --ww3-gpu --gpu --case "$case_dir" --repeat 3

# Chaceon on CPU
just run --chaceon --cpu --case "$case_dir"
```

For Kokkos, read `perf.tsv` in the backend's run directory for the model wall times.
The runner also compares the Kokkos output with the Fortran output from the same executable.
Chaceon CUDA is unavailable. The WW4 runner accepts its own built-in `smoke` and `full` cases.
Run `just run --ww4 --cpu smoke` to try the built-in WW4 smoke case.
See the [full-model timing report](WW3_FULL_MODEL_TIMING_202612.md) for the measured case and the commands to reproduce it.

(v) The NOAA Fortran command above completed and wrote `ww3.field.nc`.
The other runtime commands still need a replay on this grid ⚠.

### Compare six-hour runtimes on the 0.25° grid

Run the comparison from a terminal in the repository root. Initialize the
`WW3`, `WW3-metocean-7.14` and `picasso` submodules first.

```bash
just benchmark-quarter-degree
just benchmark-quarter-degree --cpu-only
```

The command uses the sample grid above and stops each model after six simulated
hours. It fetches NOAA WAVEWATCH III from its `develop` branch and records the
source revision. Pass `--noaa-ref <commit>` to repeat the comparison at a fixed
revision. The project reference is the pinned
[MetOcean release `7.14.mos-92e2cf6`](https://github.com/metocean/WW3/releases/tag/7.14.mos-92e2cf6).

Both Fortran builds use the shared-memory serial switch. The Kokkos builds
use the resident preset with four OpenMP host threads by default. Use
`--threads N` to change that count. The resident CUDA benchmark runs
noninteractively on a CUDA-capable device.

The output directory under `build/quarter-degree-*` contains the inputs,
model logs and `summary.tsv`. The table reports each run and the median of
three `ww3_shel` wall times in seconds. Compilation, grid preprocessing and
NetCDF conversion are outside the measured interval. The Kokkos runner checks
against its same-executable Fortran path and checks repeatability of its
outputs. The NOAA and MetOcean timings retain their own source revisions.

### Run a larger grid with ensemble members

```bash
just benchmark-quarter-degree-heavy
```

This run uses 241 × 41 grid points at 0.25° and 24 simulated hours per member.
The five members use uniform winds of 8, 9, 10, 11 and 12 m/s. Each runtime receives
the same inputs. Members run sequentially so each can use the available CPUs.

Use `just bqdh7` to run the same five members for seven simulated days
(168 hours). To pass extra options, use
`just benchmark-quarter-degree-heavy --seven-day`. The model and hourly field
output end at the same time for each runtime. The report labels are
`NOAA Fortran`, `MetOcean Fortran`, `Kokkos OpenMP resident` and
`Kokkos CUDA resident`. If you also pass `--hours`, the last duration option
takes effect. The seven-day timing run is pending ⚠.

With `--parallel`, NOAA Fortran uses OpenMP with `switch_lab_ompg`.
MetOcean Fortran uses MPI with `switch_lab_mpi`. The driver assigns one
NOAA thread, one MetOcean rank and one Kokkos host thread per logical CPU
available to the process. Open MPI counts hardware threads as slots. Pass
`--threads N` to set all three counts explicitly.
Resident CUDA uses one GPU. The NOAA grid preprocessor completed (v).
The full five-member timing run is pending ⚠.

`members.tsv` reports the wind speed and individual wall times. In
`summary.tsv`, the driver sums the member times within each repetition and
reports the median of those ensemble totals. The totals cover `ww3_shel`
only. The default command retains one member on the 61 × 5 sample grid.

### Recorded OpenMP and CUDA regtests

Each row counts WW3 matrix entries for one configuration. The commands and source revisions are in the run records.

| Kokkos backend | WW3 matrix selection | Strict result |
|---|---|---|
| OpenMP, one thread | Serial selection for SNL1, SDS4, SIN4 and SPR4 | (v) 104 of 104 model entries passed, with zero differences across 2,317 file comparisons. [Run record](https://github.com/h0ffmann/ww3-gpu/blob/f31d181/docs/log/2026-12-06-serial-matrix-and-cuda-resident-batches.md#serial-openmp-replay) |
| OpenMP, eight threads | Shared-memory NL1 selection for W3SNL1 | (v) 25 of 25 entries passed, with zero differing files in each entry. [Run record](log/2026-10-15-hoff-matrix-omp.md) |
| CUDA | Serial ST4/NL1 lab selection | (v) 41 of 41 model entries passed byte comparison across 946 files. The W3SRCE counter was positive in 37 entries. The separate selection-count check failed. [Run record](https://github.com/h0ffmann/ww3-gpu/blob/f31d181/docs/log/2026-12-05-strict-cuda-serial-replay.md) |
| CUDA, four OpenMP host threads | Non-MPI ST1 OpenMP selection | (v) 10 of 10 entries passed strict comparison across the recorded replays. [Completion record](log/2026-12-05-cuda-st1-omp-completion.md) |
| CUDA | Serial resident lab selection | (v) All seven model entries passed strict comparison, with zero differences across 190 file comparisons. [Run record](log/2026-12-06-st4-cuda-resident-serial.md) |

## Wind: `--wind ifs` is `just wind`

`just wind` (an alias of `just ifs-get`, [`IFS_FORCING_202611.md`](IFS_FORCING_202611.md)) fetches
one ECMWF IFS cycle from ECMWF Open Data and keeps what it fetched: a GRIB step is never
downloaded twice, the netCDF file is rebuilt only when its parameters change, and each box has
its own file, so the `wind.nc` of an earlier run directory keeps pointing at that run's wind.
`--wind ifs` calls it for the case:

1. The box is the grid's, padded by 1°: from `RECT%NX`, `NY`, `SX`, `SY`, `X0`, `Y0` of a regular
   grid, or from the nodes of the `.msh` of a triangular one. Only a spherical grid inside
   -180° to 180° gets a box ⚠; any other gets the whole globe.
2. The length is `DOMAIN%START` to `DOMAIN%STOP` of `ww3_shel.nml`, rounded up to an IFS step.
3. The cycle is the newest 00z whose last step is published (`WW3GPU_IFS_DATE` and
   `WW3GPU_IFS_CYCLE` choose another). Without a network, the newest cycle already in `data/ifs`
   is used, and the script says so.
4. The file is linked as `wind.nc`. A `ww3_prnc_wind.nml` of the case is kept and pointed at it;
   without one the script writes it (`u10`, `v10` on `longitude`, `latitude`).
5. Every quoted date of `ww3_shel.nml`, `ww3_ounf.nml`, `ww3_ounp.nml` and `ww3_prnc_*.nml` moves
   by the same amount, so the run starts at the cycle and keeps its length and its output steps.

`--wind <file.nc>` takes a file. One named as `ifs_get` names it,
`ifs_<YYYYMMDDHH>_f<HHH>[_box_<W>_<E>_<S>_<N>].nc`,
retimes the case the same way; any other leaves the dates alone. So these two are the same run:

```bash
just run --ww3 --case <dir> --wind ifs
just run --ww3 --case <dir> --wind "$(just wind --print-path -H 6 -b -53,-43,-33,-23)"
```

`ww3_shel.nml` must say `INPUT%FORCING%WINDS = 'T'`; the script stops when it does not.

**`ww3_prnc` read the file** `(v)`, which closes the open point of `IFS_FORCING_202611.md`, and it
found a defect on the way. On a regular grid `ww3_prnc` stops with "LATITUDE VALUES MUST BE
REVERSED" when the latitudes of the file descend (`model/src/ww3_prnc.F90:942` at `92e2cf66`),
and IFS is written north to south. A triangular grid does not take that branch, so the first test
passed and the second did not. `scripts/ifs_get.sh` now turns the latitudes south to north with
`ncpdq`, and a file cached before that is rebuilt from its GRIB.

## Temperature: `--temp cmems` is `just temp`

`just temp` (`scripts/cmems_get.sh`) asks the Copernicus Marine Toolbox for the sea surface
temperature of the same box and time span, and keeps the file while the request is the same:

- Product `GLOBAL_ANALYSISFORECAST_PHY_001_024` (Global Ocean Physics Analysis and Forecast,
  1/12°), dataset `cmems_mod_glo_phy-thetao_anfc_0.083deg_PT6H-i`, variable `thetao` (potential
  temperature, `sea_water_potential_temperature`, °C), every 6 h, longitude -180° to 179.92°,
  latitude -80° to 90°, times to 2026-11-21 on the day it was read; the shallowest level only is
  taken (0 to 1 m) `(v)` `copernicusmarine describe --dataset-id <the id>`, toolbox 2.5.1, which
  answers without an account. `CMEMS_DATASET` names another.
- It needs a free Copernicus Marine account: `copernicusmarine login` once, or
  `COPERNICUSMARINE_SERVICE_USERNAME` and `COPERNICUSMARINE_SERVICE_PASSWORD` in the environment.
  The script reads neither and stores nothing.
- ⚠ The download was not run: the container had no account. `just temp --self-test` passed,
  every option of the command that `just temp -n -b -53,-43,-33,-23` prints is in
  `copernicusmarine subset --help` of toolbox 2.5.1 `(v)`, and `--temp <file.nc>` was run with a
  stand-in file.

The file is linked as `temperature.nc` in the run directory, and **WW3 does not read it**. In
WW3 the temperature enters the wind input only as the air-sea temperature difference, a field
`ww3_prnc` writes from `FORCING%FIELD%WINDS_AST`, and ST4 uses it only under the `STAB3` switch
(`model/src/w3src4md.F90:668`, `:682`, `:796` at `92e2cf66`). Every lab switch and MetOcean's own
`switch_ST4` have `STAB0`. Feeding it to the model needs an air temperature too (IFS `2t`, which
`just wind -p "10u 10v 2t"` already fetches), a file of the difference, and a build with `STAB3`,
which changes the physics of the reference. That is the owner's decision ⚠; until then the file
is beside the run for whoever reads the directory (a product layer of ondaseventos or marola).

## What ran

One run each, the container above, 2026-11-11. The wall times say that the pieces work; they are
not benchmarks, and no table quotes them.

| Command | Result |
|---|---|
| `just run --ww3 smoke` | `(v)` "End of program"; `ww3_ts1` with MetOcean's own inputs |
| `just run --ww3 full` | `(v)` "End of program"; `bench_small`, 4 min 27 s of `ww3_shel`, serial |
| `just run --ww3 coast` | `(v)` fails: MetOcean's `ww3_bounc` stops with a segmentation fault at `model/src/ww3_bounc.F90:556` on the fixture's boundary spectra; cause not found ⚠. `just coast-ww3` runs `--ww3-noaa` |
| `just run --ww3 --case <LIMON> --wind ifs` | `(v)` triangular grid (1 778 nodes, 3 328 triangles, `ww3_tp2.6` of the MetOcean tree with `INPUT%FORCING%WINDS = 'T'`), IFS 2026-11-10 00z, 1 h: `ww3_prnc` read an 8 × 8 input grid, `ww3_shel` reached "End of program" in 321 s, `ww3_ounf` wrote 12 fields |
| `just run --ww3 --case <southern Brazil> --wind ifs` | `(v)` regular grid (81 × 81 at 0.1°, flat test bathymetry ⚠), IFS 2026-11-10 00z, 3 h: `ww3_prnc` read a 41 × 41 input grid at two times, `ww3_shel` reached "End of program" in 180 s, `ww3_ounf` and `ww3_ounp` wrote `ww3.field.nc` and `ww3.spec.nc`. The model's `uwnd` at 00z has the minimum of the file's `u10` (-9.2255 m s⁻¹), and `hs` grows from rest to a maximum of 0.80 m |
| `just run --chaceon smoke` | `(v)` ran; against `--ww3` built with chaceon's switch and `-ffp-contract=off`: `mod_def.ww3` (28 497 841 bytes) and `restart.ww3` byte-identical, `out_grd.ww3` different in 156 of 47 762 bytes, `out_pnt.ww3` in 1 134 608 of 7 652 218 |
| `just run --chaceon --case <southern Brazil> --wind ifs` | `(v)` ran: chaceon's `ww3_prnc` read the IFS file and its `ww3_shel` finished; against `--ww3` built chaceon's way, `mod_def.ww3` (31 031 761 bytes) byte-identical, `out_grd.ww3` different in 12 917 of 2 805 674 bytes, `out_pnt.ww3` in 2 314 of 93 913 |
| `just run --ww3-noaa smoke` | `(v)` "End of program"; the fork differs from `WW3-noaa/` only by the KOKKOS patch; `switch_lab_ompg` |
| `just run --chaceon smoke --gpu` | `(v)` exit 5, before any build |
| `just run --ww3-gpu ...` | ⚠ not run in the container; the self-test checks its arguments |

The two cases are staged by [`examples/03-fresh-forcing/stage.sh`](../examples/03-fresh-forcing/README.md)
from files the repository already holds:

```bash
examples/03-fresh-forcing/stage.sh triangular build/cases/limon
examples/03-fresh-forcing/stage.sh regular build/cases/sbrazil
```

- **LIMON**, triangular: `WW3-metocean-7.14/regtests/ww3_tp2.6/input` (`limon_ll.msh`,
  `namelists_LIMON.nml`, `points.list`, `ww3_grid.nml`, `ww3_shel.nml`, `ww3_ounf.nml`,
  `ww3_strt.inp`) copied flat, the `../input/` paths made `./`, the homogeneous wind of
  `ww3_shel.nml` replaced by `INPUT%FORCING%WINDS = 'T'`, one hour.
- **Southern Brazil**, regular, 81 × 81 at 0.1°: `examples/02-regional-real-forcing` with its
  boundary points removed, three hours, and a flat 100 m test bathymetry ⚠ in place of the GEBCO
  file the example asks for. The run proves the wind path on a regular grid; its waves mean
  nothing on a flat bottom.

Running example 02's namelists found a key no WW3 pin reads: `FIELD%TIMESTOP` and
`POINT%TIMESTOP` in the `ww3_ounf.nml` and `ww3_ounp.nml` of examples 01 and 02 (`ww3_ounf`
stops with "Cannot match namelist object name %timestop"; `model/src/w3nmlounfmd.F90:27` has
`TIMESTART`, `TIMESTRIDE` and `TIMECOUNT` at both pins) `(v)`. The examples now use `TIMECOUNT`.

chaceon's bit-for-bit claim is against its reference image on linux/arm64, whose libm it
reproduces (`chaceon/docs/ADRs/ADR-0005-three-verdicts.md`). So the script judges a difference
only on aarch64, where it fails the run; on any other machine it counts the bytes and says "not
judged". The x86_64 differences above are therefore not a finding against chaceon ⚠.

## What MetOcean's WW3 does not do here

- **No OpenMP build.** With `switches/switch_lab_ompg` the compile stops at
  `model/src/w3iogomd.F90:2380`, "Unexpected !$OMP PARALLEL DO statement": the directive at
  `:2374` is opened again `(v)` gfortran 13.3.0. `--ww3` and `--chaceon` build the serial
  `switch_lab_shrd`, and `--ww3` with an `OMPG` switch is refused (exit 64).
- **Not the fork's 2026 inputs.** The fork's `ww3_ts1/input/ww3_shel.nml` asks for output fields
  the 2023 code does not have (`SKW`, `EMB`, `EMC`), and MetOcean's tree has no
  `ww3_grid_ST4_T475.nml`, so `smoke` takes each tree's own `ww3_ts1` inputs `(v)`.
- **Not `coast`** (the table above).

## What is not done

- The fork on MetOcean's WW3, and with it `--ww3` as the pair of `--ww3-gpu` (plan units U1, U3
  to U5).
- MetOcean's WW3 in the Docker images: they hold NOAA's WW3 (`--ww3-noaa`) and ww3-gpu, and
  `--ww3` in an image stops with exit 64 and says so. `docker/Dockerfile.ondaseventos` builds
  MetOcean's WW3 on its own, as before.
- A longitude convention of 0° to 360°, and a grid that crosses the date line: the box is not
  derived, the whole globe is fetched, and whether `ww3_prnc` then places the wind is not
  checked ⚠.
- The temperature as model forcing (above).
- `docs/ww3-manual/` still cites `model/src` lines at NOAA's `03adda91`, the fork's base. Those
  lines describe the fork and `--ww3-noaa`; they are not re-read at `92e2cf66` ⚠.

## CUDA-aware XYP3 exchange

Set `WW_KOKKOS_XYP3_DEVICE_MPI=1` on every rank to pass the structured
XYP3 exchange buffers directly to CUDA-aware Open MPI. The run requires
a CUDA-enabled Open MPI installation. The pinned shell reports CUDA
support disabled (v, `ompi_info --parsable --all`). Set
`WW3GPU_MPI_PREFIX` to a CUDA-aware Open MPI installation with
`bin/mpirun`, `bin/mpicc` and `bin/mpifort`. The runner uses those
wrappers to link and that launcher to run. Use wrappers compatible
with the pinned C and Fortran compilers. The comparison command uses
direct device exchange on its CUDA run only. ⚠ Direct device exchange
has yet to be checked in a supervised WW3 run.

## Compare Kokkos CPU and CUDA

`just compare-ww3-gpu` runs one case on both backends with the same Kokkos
parts, prints both `ww3_shel` times, and compares their NetCDF outputs with
the repository tolerances. Both output directories and logs stay in the
comparison directory printed by the command. `just compare-ww3-gpu-omp` selects
`switch_lab_ompg` on both sides, and `just compare-ww3-gpu-mpi` selects
`switch_lab_mpi` with 4 CPU ranks and 1 CUDA rank by default.

```bash
just compare-ww3-gpu                             # smoke case (switch_lab_ompg)
just compare-ww3-gpu-omp full                    # OpenMP CPU vs CUDA on full
just compare-ww3-gpu-mpi full --build-only       # compile both MPI backends without running
just compare-ww3-gpu --case /path/to/case        # snapshot one local input directory
just compare-ww3-gpu --case /path/to/case --build-only
```

Rank forwarding depends on each side's switch:

- A shared-memory switch (such as `switch_lab_ompg` or `switch_lab_shrd`) omits
  `WW3GPU_MPI_RANKS` from the child when no rank count is requested for that
  side, and exits with status 64 before either child starts if a rank override
  applies to it.
- An MPI switch uses the side-specific rank (`WW3GPU_CPU_MPI_RANKS` or
  `WW3GPU_GPU_MPI_RANKS`), then the common rank (`WW3GPU_MPI_RANKS`), then `1`.
- In `just compare-ww3-gpu-mpi`, an explicit `WW3GPU_MPI_RANKS` overrides the
  recipe defaults of 4 CPU ranks and 1 CUDA rank; side-specific variables
  override `WW3GPU_MPI_RANKS`.

Pass `--build-only` with a named case or with `--case DIR` to forward
`--build-only` to both children. Build-only stops after the child builds,
prints the build log paths, returns a failure if either child fails, and skips
timings, output comparison, and the GPU device and terminal confirmation checks
required for actual runs.

The default parts preset is `resident`. Set `WW3GPU_COMPARE_PARTS` to use
the same alternative on both backends. Put any local forcing files in the
case directory before calling the command. An actual CUDA run requires terminal
confirmation. ⚠ Runtime comparison on CUDA is pending.

## MPI CPU and CUDA readiness

[![MPI + OpenMP and MPI + CUDA readiness](archify/ww3-mpi-cpu-cuda-readiness.png)](https://h0ffmann.github.io/ww3-gpu/figures/ww3-mpi-cpu-cuda-readiness/)

**How to read this figure.** Both paths use MPI ranks. MPI + OpenMP runs
Kokkos on CPUs, and MPI + CUDA runs Kokkos on NVIDIA GPUs. The boxes on
the right describe the recorded build and validation evidence, not a
percentage of all WW3 configurations. The MPI CPU matrix entries need
further validation (v, [CPU validation](log/2026-12-04-cpu-validation-phase.md)).
The MPI CUDA build has linked (v, [CUDA build sweep](log/2026-12-04-cuda-build-sweep.md));
runtime parity for the later MPI ports is pending ⚠ (v,
[M8 log](log/2026-12-04-m8-local-rank.md)). The diagram does not show
the different sets of physics selected by each switch.
