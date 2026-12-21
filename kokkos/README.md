# `kokkos/`: the C++/Kokkos half of the lab

One CMake tree, one backend per configure preset. It holds the portable kernel
library (`ww_kokkos`), the intro programs, the GoogleTest suites of the
intro programs and the tools, and the C++ tools. The first ported source term, `W3SNL1`/`INSNL1` (the DIA nonlinear
interactions), lives in `src/ww_kokkos/snl1_*`.

[Generated CUDA](../CUDA.md) describes the standalone CUDA export from a Kokkos loop.

## Toolchain

Everything is built inside the pinned `picasso/labs/pratico` shells. They are
what put Kokkos, GoogleTest, CMake, Ninja and NetCDF on the search path:

| shell | Kokkos backends | used by |
|---|---|---|
| `nix develop ./picasso/labs/pratico#ww3` | Serial + OpenMP | `serial-debug`, `openmp-release`, CI |
| `nix develop ./picasso/labs/pratico#cuda` | CUDA (ADA89) + Serial | `cuda-release`, this host only |
| none yet: `#cuda` with `Kokkos_ARCH_HOPPER90` in place of `ADA89` | CUDA (HOPPER90) + Serial | `cuda-h100-release`, an H100 |

Pins: Kokkos 5.2.2, GoogleTest 1.18.0, CMake 4.4.3, gfortran 16.2 (`just toolchain`, 2026-10-15; nixpkgs `6510408`).

## Why Kokkos, not Fortran 90, in plain words

**The short answer.** The port writes the expensive part of the wave model once, in a form
that can be built for one processor thread, for every core of the processor, or for the
graphics card, and each build must give the same numbers.

[![How does one Kokkos source reach the CPU and the GPU of the lab's workstation? (Archify drawing)](../docs/archify/kokkos-one-source-backends.png)](https://h0ffmann.github.io/ww3-gpu/figures/kokkos-one-source-backends/)

<details open>
<summary>How to read this figure</summary>

**Takeaway.** WW3's own code is built for the processor only; the ported piece is written once and turned into a program for one thread, for the whole processor or for the graphics card, depending on how it is built.

**How to read.** Left to right. Box 1 is WW3 as NOAA ships it, compiled with its parallel switches. Box 2 is this repository's port of one routine: one source, three builds, chosen when the code is compiled, not when it runs. The dashed arrow is the check: the OpenMP build runs inside WW3 and its output is compared with WW3 as written.

**Not shown.** HIP, SYCL and the other Kokkos backends (not built here); the `bind(C)` shim between WW3 and the port; the copies between processor and graphics-card memory; the other WW3 routines, which stay in Fortran. The CUDA build has not yet been run inside WW3 (that run is the owner's, supervised).

**Evidence.** The three presets and the two shells in [Toolchain](#toolchain) and [Presets](#presets) (v, this file); the regtest comparison in [`PORT_STATUS.md`](PORT_STATUS.md), ledger row `W3SNL1` (v, 2026-10-14); hardware as in the text below.

</details>

**A story in three machines.**

- FORTRAN came out in 1957, and IBM's first Fortran compiler was for the IBM 704 (v, [IBM
  history, "Fortran"](https://www.ibm.com/history/fortran), read 2026-10-14). The language was
  shaped by the computers it had to drive.
- Fortran 90 (ISO/IEC 1539:1991 ⚠: ISO's own catalogue page refused the fetch; IBM's XL Fortran
  manual lists it as "ISO/IEC 1539-1:1991 ... informal name, Fortran 90" (v, [IBM
  docs](https://www.ibm.com/docs/en/SSAT4T_16.1.0/com.ibm.xlf161.lelinux.doc/language_ref/standards.html),
  2026-10-14)) added whole-array statements. John Reid wrote that
  arrays belonged in the language "the more so in an era when an increasing number of computers
  have the hardware capability to perform operations on vectors or arrays of operands", and that
  the design "was much influenced by" the ICL DAP, a SIMD machine (v, Reid, *The advantages of
  Fortran 90*, [RAL report](https://numerical.rl.ac.uk/media/reports/rRAL92017.pdf), §§4–5, read
  2026-10-14).
- WW3 is that kind of code: free-form `.F90` files in which parallelism comes from preprocessor
  switches on the CPU, OpenMP threads (`W3_OMPG`, an `!$OMP PARALLEL DO` over sea points at
  `WW3/model/src/w3wavemd.F90:1696-1697`) and MPI ranks (`W3_MPI`, `:193`) (v, WW3@6d1bcdfe). It
  has no GPU path upstream ([README.md](../README.md), "can WW3 use my GPU?").

**The analogy.** Think of the routine as a recipe. WW3's Fortran is a recipe written for one
kind of kitchen, a row of cooks at a counter (CPU cores). To use a factory line with thousands
of workers (a GPU) you would add a second set of instructions to the same card, or write a second
card. Kokkos is a way of writing the recipe once, in C++, and letting the build turn it into
instructions for whichever kitchen is there.

**The words the field uses.**

- *Kokkos* is "a programming model in C++ for writing performance portable applications
  targeting all major HPC platforms" (v, [kokkos/kokkos README](https://github.com/kokkos/kokkos),
  read 2026-10-14). *Performance portability* means one source that runs well on different
  hardware, not just runs.
- A *backend* is what one source is compiled for. Kokkos has a Serial backend for CPUs, which is
  enabled when no other is; OpenMP, C++ threads and HPX (experimental) on the host; CUDA, HIP, SYCL
  and OpenACC (experimental) on devices (v, [Kokkos configuration
  guide](https://kokkos.org/kokkos-core-wiki/get-started/configuration-guide.html), read
  2026-10-14). Only one device backend can be enabled per build (the H100 plan, §2 ⚠). This
  repository builds Serial, OpenMP and CUDA, nothing else ([Toolchain](#toolchain)).
- *This workstation*: an Intel Core i9-14900, 24 cores (8 performance, 16 efficient), 32 threads
  (v, [Intel ARK](https://www.intel.com/content/www/us/en/products/sku/236793/intel-core-i9-processor-14900-36m-cache-up-to-5-80-ghz/specifications.html),
  2026-10-14), and an NVIDIA GeForce RTX 4090, 16 384 CUDA cores (v, [NVIDIA's 40-series
  comparison](https://www.nvidia.com/en-us/geforce/graphics-cards/compare/), 2026-10-14). The
  pairing is the one in
  [`bench/results/snl1-i9-14900-rtx4090-2026-09-15.json`](../bench/results/snl1-i9-14900-rtx4090-2026-09-15.json)
  ("Intel Core i9-14900 (32 hardware threads) + NVIDIA GeForce RTX 4090"). A CUDA core is a far
  simpler unit than a CPU core, so the two counts are not comparable ⚠.

**Why it matters here.** The `W3SNL1` port is one source that gave the Fortran's numbers bit for
bit on Serial, OpenMP and CUDA (L1 tests, 2026-09-15, removed on 2026-10-14 by
[ADR-0010](../docs/ADRs.md#adr-0010)), and the OpenMP build
is byte-identical to the Fortran DIA inside WW3 on the CPU (L2; `just smoke-ww3-gpu`,
`just full-ww3-gpu`, and `test.comp` on all 100 entries of `just ww3-gpu-matrix`) (v,
[`PORT_STATUS.md`](PORT_STATUS.md), 2026-10-15). Same source did not mean same numbers for free: it took turning off
contraction and copying gfortran's `x**n` ([The W3SNL1 port](#the-w3snl1-port)).

**Where the analogy breaks.** Fortran is not stuck in 1957 or 1991. Modern Fortran has coarrays
(Fortran 2008 ⚠) and `do concurrent`, and `nvfortran` offloads `do concurrent`, OpenACC and OpenMP
target regions to an NVIDIA GPU ([README.md](../README.md), "can WW3 use my GPU?"). Lesson 10 of
the removed course built one `do concurrent` file for the GPU, for multicore and for plain `gfortran`
([course/10](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md#do-concurrent)). So the choice is not
"old language, new language". The reasons this repository gives are in
[`docs/KOKKOS_H100_PLAN_202609.md`](../docs/KOKKOS_H100_PLAN_202609.md) (no ADR records the choice
of Kokkos itself):

- §1 and §2: Kokkos over SYCL, chiefly because the Serial backend runs the same kernels on the CPU
  as a deterministic reference, `View` layouts express the column-major question directly, and
  Earth-system models (E3SM's EAMxx and Omega, LICOM3, FESOM2) already went this way.
- §5, conclusion 4: "Directive ports are fast to start and slow to finish; Kokkos rewrites are
  slow to start and then portable"; the LICOM3 row reads "Portability layer ends the 'N variants'
  maintenance problem".
- §7: Route A (Fortran + OpenACC) leaves "a fork with directives"; Route B (C++/Kokkos) a "clean
  C++ product; Serial backend runs anywhere".
- Lesson 11 of the removed course adds that memory spaces are written on every `View`, so host code cannot quietly read
  device memory ([course/11](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md#execution-and-memory-spaces));
  `nvfortran -stdpar=gpu` instead moves data through managed memory implicitly (lesson 10), which
  [AGENTS.md](../AGENTS.md) forbids as a way to avoid thinking about transfers.

The plan's projections (months, stall risk, speed ceilings) are estimates, not measurements.

**Where to read more.** The removed course, at `f9ce3a0`: lesson 11, [Kokkos and modern C++ for Fortran
people](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md); lesson 12, [porting
`W3SNL1`](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md); lesson 10, [modern
Fortran](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md). Papers: Edwards, Trott and Sunderland,
"Kokkos: Enabling manycore performance portability through polymorphic memory access patterns",
*J. Parallel Distrib. Comput.* 74(12), 3202–3216, 2014,
[doi:10.1016/j.jpdc.2014.07.003](https://doi.org/10.1016/j.jpdc.2014.07.003) (v, Crossref,
2026-10-14); Trott et al., "Kokkos 3: Programming model extensions for the exascale era", *IEEE
Trans. Parallel Distrib. Syst.* 33(4), 805–817, 2022,
[doi:10.1109/TPDS.2021.3097283](https://doi.org/10.1109/TPDS.2021.3097283) (v, Crossref,
2026-10-14; `trott2022` in [`refs.bib`](../pubs/proposal/refs.bib)).

## Layout

```
CMakeLists.txt        top level: options, find_package, the ww_kokkos target
CMakePresets.json     serial-debug, openmp-release, cuda-release, cuda-h100-release
cmake/                CompilerWarnings.cmake (the one warning policy), ww_kokkosConfig.cmake.in
src/ww_kokkos/        real.hpp (float32 + helpers), spectrum_fixtures.hpp (JONSWAP, cos^2),
                      snl1_{config,tables,dia} (the DIA port), fixture_io (fixture reader)
src/fortran_iface/    ww_kokkos_c.hpp + snl1_shim.cpp (the C ABI, built into ww_kokkos),
                      w3kokkosmd.F90 (the Fortran module), PATCH.md (the WW3 caller)
intro/                01..06, one Kokkos concept each, each a CTest case
tests/                kokkos_env.hpp (runtime lifetime), L1_* suites of the intro programs and tools,
                      bench_snl1.cpp, L2_replay.sh
tests/fixtures/       the benchmark's inputs: snl1_nk25_nth24.bin (frozen) and bench_small/
PORT_STATUS.md        the port ledger: phase, parity and ms/call per routine
PORT_RANKING.md       what is still in Fortran, by self time, and each port's test coverage
tools/nccmp-tol/      per-field NetCDF comparator                (Task 5)
tools/bench_case/     benchmark-case generator                   (Task 6)
tools/fetch_analyse/  fetch-growth analyser                      (Task 6)
tools/libm_bits/      glibc's libm on a device: copies, checks, gen_tables (WFIP-0006)
```

## Building

From the repository root:

```bash
just kokkos-test serial-debug     # configure + build + ctest
just kokkos-test openmp-release
just kokkos-cuda-test             # cuda-release, inside the #cuda shell
just kokkos-clean                 # rm -rf kokkos/build
```

Or directly, from this directory inside a pratico shell:

```bash
cmake --preset openmp-release && cmake --build --preset openmp-release && ctest --preset openmp-release
```

Builds land in `kokkos/build/<preset>/` (git-ignored).

## Presets

| preset | build type | notable |
|---|---|---|
| `serial-debug` | Debug | AddressSanitizer + UndefinedBehaviorSanitizer, `WW_DETERMINISTIC=ON` |
| `openmp-release` | Release | `-O3 -march=x86-64-v3` |
| `cuda-release` | Release | `CMAKE_CXX_COMPILER=nvcc_wrapper`, `CMAKE_CUDA_ARCHITECTURES=89` |
| `cuda-h100-release` | Release | `cuda-release` with `CMAKE_CUDA_ARCHITECTURES=90` and `WW_KOKKOS_ARCH=HOPPER90` |

**The H100 preset needs a Kokkos the lab does not build yet.** A Kokkos build takes one GPU
architecture, and `Kokkos::kokkos` hands its `-arch` flag to everything that links it, so the
architecture of the code is the Kokkos package's, not the preset's. The `#cuda` shell's Kokkos
is built with `-DKokkos_ARCH_ADA89=ON` (`picasso/labs/pratico/flake.nix`, `kokkosCuda`); an H100
needs a second derivation with `-DKokkos_ARCH_HOPPER90=ON` in its place, and a shell that puts it
on the search path. `WW_KOKKOS_ARCH=HOPPER90` makes the configure call Kokkos' `kokkos_check`, so
`cmake --preset cuda-h100-release` in today's `#cuda` shell stops with "Kokkos does NOT provide all
backends and/or architectures requested" (v, 2026-10-17) instead of building `sm_89` code under
an H100 name. `scripts/ww3-gpu.sh --gpu` still builds `cuda-release`.

`just kokkos-cuda-test` ends with `ctest` on the CUDA default execution space, which is a device
run and the owner's. To build only: `cmake -S kokkos --preset cuda-release` and
`cmake --build kokkos/build/cuda-release` in the `#cuda` shell. The owner's supervised GPU run
follows [`docs/GPU_SUPERVISED_RUN_CHECKLIST_202610.md`](../docs/GPU_SUPERVISED_RUN_CHECKLIST_202610.md).

Two things the names do *not* promise:

- **The backend comes from the shell, not from the preset.** OpenMP is the default
  execution space in `#ww3`, so `serial-debug` is a *build type*, not a Serial-only
  build. Code that must run on Serial says `Kokkos::Serial` explicitly: see
  `intro/03_reduce_and_scan.cpp` and the last case in `tests/L1_test_intro.cpp`.
- **`Kokkos_ENABLE_DEBUG_BOUNDS_CHECK` cannot be set here.** It is an option of the
  Kokkos *build*, so it is fixed by the pinned Kokkos derivation in picasso; a
  consumer project cannot turn it on. `serial-debug`'s safety net is the sanitizers.

`CMakePresets.json` uses presets schema version 10, which needs CMake ≥ 4.1.

## Options

| option | default | meaning |
|---|---|---|
| `WW_ENABLE_FORTRAN` | `ON` | build the Fortran interface module `W3KOKKOSMD` and `intro_06` |
| `WW_DETERMINISTIC` | `OFF` | pin reductions to a fixed summation order for bit-reproducible validation runs |
| `WW_KOKKOS_BUILD_TESTS` | `ON` | build the intro programs, the GoogleTest suites and the NetCDF tools; `OFF` is the install-only configure below |

### Install-only build: `ww_kokkos` with Kokkos as its one dependency

WW3 built with the `KOKKOS` switch links the installed `ww_kokkos` package
(`find_package(ww_kokkos 0.9 REQUIRED)`, v, `WW3/model/src/CMakeLists.txt:43` at `WW3@80644ba9`).
`-DWW_KOKKOS_BUILD_TESTS=OFF` configures only that package: the project enables C++ alone, and
GoogleTest, NetCDF, the intro programs, the tools and the Fortran module are left out
(`WW_ENABLE_FORTRAN` is forced off: WW3 compiles `W3KOKKOSMD` in its own build). The kernels and
their flags do not change: `-ffp-contract=off` and, on CUDA, `--fmad=false` stay `PRIVATE` to
`ww_kokkos` (`src/ww_kokkos/CMakeLists.txt`).

```bash
# inside nix develop ./picasso/labs/pratico#ww3, from the repository root
cmake -S kokkos -B kokkos/build/install-only -G Ninja -DCMAKE_BUILD_TYPE=Release \
      "-DCMAKE_CXX_FLAGS=-O3 -march=x86-64-v3" -DWW_KOKKOS_BUILD_TESTS=OFF
cmake --build kokkos/build/install-only -j8
cmake --install kokkos/build/install-only --prefix <prefix>
# then WW3 against it (scripts/ww3-gpu.sh still builds openmp-release, for nccmp-tol):
WW3GPU_KOKKOS_PREFIX=<prefix> scripts/ww3-gpu.sh --ww3-gpu smoke --cpu
```

The installed `ww_kokkosConfig.cmake` (from `cmake/ww_kokkosConfig.cmake.in`) records the
`Kokkos_VERSION`, `Kokkos_DEVICES` and `Kokkos_ARCH` of the Kokkos the archive was compiled
against, asks for `find_dependency(Kokkos <version> EXACT)`, and sets `ww_kokkos_FOUND` false with
a message when the Kokkos found has other backends or another architecture. `EXACT` works because
Kokkos' `KokkosConfigVersion.cmake` is CMake's basic version file, which sets
`PACKAGE_VERSION_EXACT` when the requested version string equals its own (v, read in the
`kokkos-openmp-5.2.2` store path of the `#ww3` shell, 2026-10-18).

What the configure searched, read from `cmake --trace-expand` (v, 2026-10-18): `find_package(Kokkos
REQUIRED)` in this tree, and `find_package(OpenMP REQUIRED COMPONENTS CXX)` from Kokkos' own
`find_dependency`; no other `find_package` or `pkg_check_modules` call ran, and `Kokkos_DIR` is the
only package directory in the cache. The `#ww3` shell's Kokkos is 5.2.2 with `OPENMP;SERIAL` and no
architecture. The 25 object files of `ww_kokkos` are byte-identical to the `openmp-release`
preset's (`diff -r -q` of the two `CMakeFiles/ww_kokkos.dir`, v, 2026-10-18): the option changes
what is configured around the library, not the library.

The refusals, checked with a one-line consumer project (`find_package(ww_kokkos 0.9 REQUIRED)`)
on 2026-10-18 (v): with the installed config, it finds Kokkos 5.2.2; with `-DKokkos_DIR` pointed
at a Kokkos 5.2.0 it still takes 5.2.2 and ignores 5.2.0; with the recorded version edited to
5.2.1 it stops with "Could not find a configuration file for package "Kokkos" that exactly matches
requested version"; with the recorded backends edited to `CUDA;SERIAL` it stops with the
config's own message.

## Intro programs

Each is a self-checking `main`: it prints one line and exits non-zero if the
concept it demonstrates does not hold, so CI runs them too.

| program | concept |
|---|---|
| `01_views` | `View` allocation, label, extents, `deep_copy` to a host mirror |
| `02_parallel_for` | `MDRangePolicy<Rank<2>>` + `parallel_reduce`, checked against a closed-form `m0` |
| `03_reduce_and_scan` | `Kokkos::MaxLoc` (value + location) and `parallel_scan` |
| `04_layouts_and_mirrors` | `LayoutLeft` vs `LayoutRight` strides, mirrors, unmanaged views |
| `05_team_scratch` | `TeamPolicy` + `team_scratch(0)`: the DIA kernel's extended spectrum |
| `06_interop_bindc` | `extern "C"` + Fortran `bind(C)`, borrowing a Fortran array |

## Tests

`tests/kokkos_env.hpp` starts the Kokkos runtime once per test binary from a
`::testing::Environment` (two OpenMP threads). `ww_add_test(<name>)` in
`tests/CMakeLists.txt` builds `<name>.cpp`, hands it `WW_FIXTURE_DIR` and registers
it with CTest.

The port has no tests of its own. The owner's rule (2026-10-14): "kokkos code should
NOT have its own tests, hard rule. All tests should come [from] WW3 regtests." The
suites left in CTest test the intro programs and the tools, not the port:

| suite | what it pins down |
|---|---|
| `L1_test_intro`, `intro_01`..`intro_06` | the intro programs' invariants |
| `L1_test_nccmp_tol` | the per-field NetCDF comparator |
| `L1_test_bench_case` | the benchmark-case generator |
| `L1_test_fetch_analyse` | the fetch-growth analyser |

The DIA and its shim are validated by WW3's regtests: `scripts/ww3-gpu.sh --ww3-gpu --cpu`
runs a WW3 case with the Kokkos DIA and compares it with the Fortran DIA of the same
executable and pair to pair with `--ww3-noaa` (WW3 built without the KOKKOS switch), and
the regtest matrix of WFIP-0003 (`just ww3-gpu-matrix`, a CMake/CTest driver in `regtests/`, one
CTest test per `matrix.base` entry) extends that to WW3's own regtests: the 100 serial `NL1` entries
and the 25 shared-memory OpenMP ones, byte-identical (v, `docs/data/hoff_matrix_2026-10-15.tsv`,
`docs/data/hoff_matrix_omp_2026-10-15.tsv`, both written by the shell script the driver replaced).
That CTest project runs WW3's regtests, Fortran against Kokkos; it is not a test of the port's own.

Removed on 2026-10-14 under that rule: `L1_test_snl1_tables`, `L1_test_snl1_dia`,
`L1_test_snl1_shim`, the Fortran `shim_roundtrip` CTest case, and the standalone
Fortran reference and fixture generator they were built on. Before removal they
showed the port bit-identical to the Fortran (max relative error 0.0) on
serial-debug, openmp-release and cuda-release (2026-09-15; the two CPU presets
re-run 2026-10-14). That result is history now, with no test left to reproduce it.

Kernels live in free functions rather than in `TEST()` bodies: nvcc rejects an
extended lambda inside a private member function, and a `TEST()` body is one.

## The W3SNL1 port

`src/ww_kokkos/snl1_dia.cpp` and `snl1_tables.cpp` are translations, not
reimplementations: same expressions, same order, same float32 arithmetic as
`WW3/model/src/w3snl1md.F90` (WW3 7.14). They carry `SPDX-License-Identifier:
LGPL-3.0-or-later`, like their source; the tooling around them is MIT.

Two consequences worth knowing before touching them:

- **Floating-point contraction is off** for `ww_kokkos` (`-ffp-contract=off`, and
  `--fmad=false` on the CUDA backend). With GCC's default `-ffp-contract=fast`,
  `-O3 -march=x86-64-v3` fuses `AWG1*UE(..) + AWG2*UE(..)` into an FMA (one
  rounding where the Fortran does two), and `openmp-release` drifted 1.1e-5
  relative from the fixture while `serial-debug` was bit-identical. With
  contraction off all three presets reproduced the Fortran **bit for bit** in the L1 tests
  removed on 2026-10-14.
- **`x**n` is not `std::pow`.** gfortran lowers a real raised to an integer to a
  binary-exponent chain of multiplications; `powf` does something else, to within
  a ULP. `snl1_tables.cpp` has a `powi()` that reproduces the chain, and that is
  what made the L1 parity of the removed tests exact rather than merely close.
  The chain depends on the optimisation level: a literal exponent such as
  `**11` is a call of `__powisf2` at `-O0` (ending `x^3*x^8`) and GCC's power tree
  at `-O3` (ending `x^5*x^6`), and the two differ in the last bit for about 64 %
  of inputs. `pow11()` follows `-O3`, the level WW3 is built at; with it the
  Kokkos DIA inside WW3 is byte-identical to the Fortran
  ([`../docs/log/2026-10-14-snl1-bitwise-af11.md`](../docs/log/2026-10-14-snl1-bitwise-af11.md)).

The DIA has no reduction, so `WW_DETERMINISTIC` changes nothing here: every output
element is written by one thread from inputs no thread modifies.

## The bind(C) boundary

`src/fortran_iface/` is how WAVEWATCH III reaches the kernels. Three files and one
rule each:

| file | rule |
|---|---|
| `ww_kokkos_c.hpp` | the C ABI: `float` (WW3's default `REAL`), Fortran-ordered, caller-owned arrays, and no function that can throw |
| `snl1_shim.cpp` | ownership (finalize only a Kokkos *we* started), lifetime (a `push_finalize_hook` drops the Views before `Kokkos::finalize`), and errors (every entry point is a `try`/`catch` that records a code) |
| `w3kokkosmd.F90` | `MODULE W3KOKKOSMD`: one `ISO_C_BINDING` interface block per C declaration, plus `LOGICAL :: KOKKOS_SNL1` |

The C++ half is compiled into `ww_kokkos` unconditionally, so the benchmark calls
the shim with no Fortran compiler in the loop; only `w3kokkosmd.F90` needs
`WW_ENABLE_FORTRAN`, and it is built as its own target (`ww_kokkos_f`) because it
is meant to be *copied into* `WW3/model/src`. That is what
`src/fortran_iface/PATCH.md` describes, hunk by hunk, with real line numbers.
Nothing in this repository modifies `WW3/`.

Two switches, both read at `ww_kokkos_init()`:

| variable | effect |
|---|---|
| `WW_KOKKOS_SNL1=1` | `ww_snl1_enabled()` returns 1, so `W3KOKKOS_SETUP` sets `KOKKOS_SNL1` and the patched `W3SRCE` calls the port instead of `W3SNL1` |
| `WW_KOKKOS_DEVICE_ID` | which GPU to use. When unset, the node-local rank Fortran reports through `ww_kokkos_local_rank` (PATCH.md section 43), else 0. The library links no MPI on purpose: `ww_kokkos_init(comm_f)` accepts the communicator and ignores it, and Fortran does the `MPI_COMM_SPLIT_TYPE` |

`ww_snl1` is `void` because a Fortran `CALL` cannot read a return value; its status
is `ww_snl1_last_error()`, and a caller that ignores it turns a failed launch into
a plausible-looking wrong forecast.

Three limits of phase 1, all of them consequences of the shim holding one
file-static, unlocked context. They are the caller's problem, so `PATCH.md`
handles each one explicitly:

| limit | what goes wrong without it |
|---|---|
| one spectral grid per process | `ww_snl1_init` replaces the tables rather than adding a grid, so a `ww3_multi` run reads past the end of a later grid's spectra |
| one caller at a time | `W3SRCE` runs inside an `!$OMP PARALLEL` region under `W3_OMPG`/`W3_OMP0`; two threads in `ww_snl1` race over the device buffers |
| `sig` starts at bin 1 | the C dummy is assumed-size and `W3GDATMD` allocates `SIG(0:MK+1)`, so passing the bare name builds every quadruplet one frequency bin low |

[![How do the original Fortran routine and its Kokkos kernel coexist in one WW3 binary? (Archify drawing)](../docs/archify/kokkos-interop-one-binary.png)](https://h0ffmann.github.io/ww3-gpu/figures/kokkos-interop-one-binary/)

<details open>
<summary>How to read this figure</summary>

**Takeaway.** The GPU code is added next to the original Fortran, not in place of it; a switch read at run time picks which one runs, so both are tested with the same executable.

**How to read.** The large frame is one compiled WW3 executable. `WW_KOKKOS_SNL1`, read from the environment at run time, picks one of two paths: `0` runs the original Fortran (blue), `1` goes through the `bind(C)` interface into the Kokkos kernel (amber), which works on WW3's own arrays with no copy and no reshape. Below the frame, the same kernel runs on a CPU or a GPU backend; on the GPU, phase 1 copies the data in and out on each call. The green dashed arrow is testing: WW3's regtest matrix, judged by `test.comp` and `nccmp-tol`, runs both paths of the same executable.

**Not shown.** How state moves between Fortran and the device beyond phase 1's copy in and out per call; that is `docs/AGENTS_KOKKOS_202609.md` §3.4.

**Evidence.** `W3KOKKOSMD`, the switch and the no-copy argument passing, [`src/fortran_iface/PATCH.md`](src/fortran_iface/PATCH.md) "How the first patch was made" and section 1 (v); the drawing's source is [`docs/archify/kokkos-interop-one-binary.json`](../docs/archify/kokkos-interop-one-binary.json); `pubs/proposal/pt/07-methodology.md`, paragraph *Interoperabilidade e testes dos kernels* (v).

</details>

## Run-time flags: 0 % to 100 % Kokkos

A WW3 built with the `KOKKOS` switch from the `WW3/` fork runs every part in Fortran unless a
flag asks for Kokkos. The table of every part, its flag, its counter, what it replaces and the
judgement of its parity is [`src/fortran_iface/PATCH.md`](src/fortran_iface/PATCH.md), section 7;
this is the short form.

| Mode | Environment | `scripts/ww3-gpu.sh` | Runs on Kokkos |
|---|---|---|---|
| default | no `WW_KOKKOS_*` set | (no `--kokkos`) | nothing: the Fortran |
| none | `WW_KOKKOS_ALL=0` | `--kokkos none` | nothing, except a part whose own flag is set to `1` |
| partial | `WW_KOKKOS_<PART>=1` for each part wanted | `--kokkos SNL1,SDS4` | the listed parts |
| full | `WW_KOKKOS_ALL=1` | `--kokkos all` | every wired part whose translation covers the switch file |
| GPU preset | `WW_KOKKOS_ALL=0 WW_KOKKOS_SRCE=1` | `--kokkos gpu` (the default of `--gpu`) | `W3SRCE` with the source terms it calls (ADR-0013) |
| resident preset | `WW_KOKKOS_PRESET=resident`, or `WW_KOKKOS_ALL=0` and `WW_KOKKOS_<PART>=1` for `SRCE`, `XYP3`, `KTP3`, `OUTG`, `IOPE`, `UPDV`, `CPRT` (the line of [`presets.txt`](src/fortran_iface/presets.txt)) | `--kokkos resident` | the parts that keep the spectrum `VA` on the device (WFIP-0005 units 1 to 5, #173, #179); not a default: none of its parts is regtested yet ([`ports.tsv`](ports.tsv)) |

An explicitly set `WW_KOKKOS_<PART>` wins over `WW_KOKKOS_ALL`; one C function,
`ww_kokkos_flag` in `src/fortran_iface/part_flags.cpp`, resolves both for the Fortran and the
shims. `WW_KOKKOS_PRESET=<name>` turns on the parts of one line of
[`src/fortran_iface/presets.txt`](src/fortran_iface/presets.txt) as if each were set to `1`; a set
`WW_KOKKOS_<PART>` still wins and an unknown name stops `W3INIT`. `W3INIT` writes one line to
`log.ww3` naming each part and where it ran, the effective set. Where a part asked on Kokkos would
run the Fortran (`WW_KOKKOS_ALL=1` on a switch file its translation does not cover, or a `W3SRCE`
step with a branch the kernel leaves to the Fortran), the model runs the Fortran and the shim
prints one line at exit with the count per part; `WW_KOKKOS_STRICT=1` stops the model there
instead, with a line naming the part and the reason (PATCH.md sections 24 and 25). "Full" is 100 %
of the wired parts, not of WW3: their share of the profiled run time is in
[`PORT_STATUS.md`](PORT_STATUS.md) (`python3 scripts/port_score.py --write`), and the I/O,
set-up and the rest of the propagation stay Fortran. A part that is wired but whose `regtested`
column in [`ports.tsv`](ports.tsv) says no is for development, not for results.

## Timing

`tests/bench_snl1.cpp` builds `ww_bench_snl1` (not a CTest case): 1 000 sea points,
20 calls, timed both end-to-end through `ww_snl1()` and with everything already on
the device. The numbers, the machine they were measured on and what they do *not*
mean are in [`PORT_STATUS.md`](PORT_STATUS.md).

Inside WW3, `WW_KOKKOS_TIMERS=1` makes every shim report, per part, the copies to the device, the
kernel and the copies back (`src/fortran_iface/timers.hpp`, #175);
`scripts/ww3-gpu.sh --ww3-gpu <case> --timers` prints them with each region's share of `ww3_shel`.
The timers fence the device, so such a run is a breakdown, never a timing for a table.

SPDX-License-Identifier: MIT


## Experimental Intel SYCL build

The SYCL preset uses the Intel Level Zero GPU backend. Supply a DPC++
compiler, Intel Level Zero driver and a SYCL build of Kokkos. Use Fortran, NetCDF and build tools
from a toolchain that shares the SYCL compiler's system C library.
Select the compiler through `CXX` and prepend the installed SYCL Kokkos
prefix to `CMAKE_PREFIX_PATH`.

(v) Device discovery on the lab host used DPC++ 7.2.1 with the Intel
Compute Runtime 26.05.37020.3. Kokkos 5.2.2 configured and built with
`-DKokkos_ENABLE_SYCL=ON -DKokkos_ENABLE_SERIAL=ON -DKokkos_ENABLE_ONEDPL=OFF`.
The UHD Graphics 770 ran a single-precision SYCL kernel and reported
no native double precision. Check the device and its reported aspects
with `ONEAPI_DEVICE_SELECTOR=level_zero:gpu sycl-ls --verbose`. The
existing `intro_02` test requires FP64. On the UHD Graphics 770 it
failed the FP64 aspect check. A diagnostic run with Intel compiler
emulation enabled reported a Level Zero device loss (v).

For a source checkout with the WW3 fork initialized, run:

```bash
just kokkos-build sycl-release
just run --ww3-gpu smoke --sycl --build-only
```

The first runtime comparison starts with the default SNL1 selection,
using `just run --ww3-gpu smoke --sycl` in the validation phase. The
runner checks device visibility and uses the same executable for the
Fortran control. The run fails on a byte difference. Source-term and
resident configurations that require device double precision need a
device that supports it or separately validated emulation.
Full WW3 SYCL parity and runtime measurements are pending ⚠.

### Software FP64 experiment

Use an extracted Berkeley SoftFloat 3e source archive to build the
opt-in source integration path. The installed Kokkos SYCL prefix must
be on `CMAKE_PREFIX_PATH`.

```bash
softfloat_root=/path/to/SoftFloat-3e
softfloat_build="$PWD/build/sycl-softfloat"
cmake -S kokkos -B "$softfloat_build" -G Ninja \
  -DCMAKE_CXX_COMPILER="$CXX" -DCMAKE_BUILD_TYPE=Release \
  -DWW_KOKKOS_REQUIRE_SYCL=ON -DWW_KOKKOS_BUILD_TESTS=OFF \
  -DWW_SYCL_SOFTFLOAT_ROOT="$softfloat_root"
cmake --build "$softfloat_build"
cmake --install "$softfloat_build" --prefix "$softfloat_build/install"
export WW3GPU_KOKKOS_PREFIX="$softfloat_build/install"
env -u IGC_EnableDPEmulation -u OverrideDefaultFP64Settings \
  ONEAPI_DEVICE_SELECTOR=level_zero:gpu WW_KOKKOS_VA_COUNT=1 \
  SYCL_PROGRAM_APPEND_COMPILE_OPTIONS=-cl-opt-disable \
  WW_KOKKOS_SRCE_BATCH_MIB=16 OMP_NUM_THREADS=16 \
  just run --ww3-gpu full --sycl --kokkos resident
```

The run disables Level Zero optimization and limits the source batches
to 16 MiB.
SoftFloat supplies binary64 arithmetic for ice attenuation, reflection
and DB1 depth-induced breaking. The software path preserves the
existing operation and conversion order. It stops if DB1 reaches a
binary64 exponential or hyperbolic tangent. See the
[validation record](../docs/WFIPs/WFIP-0010-intel-sycl.md#integer-backed-binary64)
for the UHD 770 result.
