# IC1/IS1 MPI build evidence and source gates mapped

2026-12-05, issue #291.

## Question

Does `switch_lab_mpi_ic1_is1` compile and link for CPU and CUDA, and which shim setup and source-term paths need ice inputs before they can run?

## What was done

(v, checked 2026-12-05) The audit checkout is `origin/main` at `4deb759da18ef2647272ddec094afc46bb8c26fd` (`git rev-parse HEAD`). `git ls-tree HEAD WW3` and `git -C WW3 rev-parse HEAD` agree on the WW3 fork pin and checkout, `cd057c92bee0775f176203b4edec5b35be400f58`. The fork commit is dated 2026-12-05 and titled “Fix resident VA sync for multi-grid point output” (`git -C WW3 log -1 --format='%H %cs %s'`).

(v, checked 2026-12-05) `switches/switch_lab_mpi_ic1_is1:1` contains `DIST MPI`, `IC1`, and `IS1`. Section 49 of [`PATCH.md`](../../kokkos/src/fortran_iface/PATCH.md#49-bt4-ic1-and-is1-in-the-resident-w3srce-batch-ww3-gpuresident-bt4-ic1-is1) describes the resident source-term batch. `W3INIT` calls `W3KOKKOS_SRCE_SETUP` when `KOKKOS_SRCE` is enabled (`WW3/model/src/w3initmd.F90:841-845`); the setup routine then makes two separate switch-guarded calls: `WW_SRCE_IC1_INIT(IMOD)` for `W3_IC1` and `WW_SRCE_IS1_INIT(IMOD, IS1C1, IS1C2)` for `W3_IS1` (`WW3/model/src/w3kokkosmd.F90:2108-2114`). Their C-bound declarations are at `:624-634`; the C++ definitions are `ww_srce_ic1_init` and `ww_srce_is1_init` (`kokkos/src/fortran_iface/srce_shim.cpp:1040-1064`). IC1 sets the `ic1` flag and adds the shared ice work slice unless IC4 already allocated it. IS1 stores both coefficients and allocates its spectral work array. These are per-grid setup calls; they do not require positive ice concentration.

(v, checked 2026-12-05) The completed #335 build-only sweep is prior evidence from repository commit `eeba0151076ffdf141082e4bcabdc0a4a0aea539` and WW3 pin `30cd099928291f671ce137b561971e7768ce763a`. It used these reproducible commands:

```sh
bash scripts/mpi-build-sweep.sh --backend cpu --output build/mpi-build-sweep/issue-335-complete/cpu
bash scripts/mpi-build-sweep.sh --backend cuda --output build/mpi-build-sweep/issue-335-complete/cuda
```

The `ic1_is1` row selected `switch_lab_mpi_ic1_is1` and exited 0 on both backends. CPU produced `build/ww3-gpu-openmp/ww3/bin/ww3_shel` with SHA-256 `e854bc68e91e073327e159171b0e39894d0e553971d9b8becc795e2cf1548aea`; its CMake `ww3_shel` link command uses `g++`, `libww3.a`, `libww_kokkos.a`, and Open MPI libraries. CUDA produced `build/ww3-gpu-cuda/ww3/bin/ww3_shel` with SHA-256 `adcaa052c6eeba2fb78a2144d97397a16002d656a91b1a14554a990cd78b48d3`; its link command uses `nvcc_wrapper -arch=sm_89`, `libww3.a`, `libww_kokkos.a`, CUDA runtime libraries, and Open MPI libraries. The full CMake commands were captured in `build/ww3-gpu-openmp/ww3/model/src/CMakeFiles/ww3_shel.dir/link.txt` and `build/ww3-gpu-cuda/ww3/model/src/CMakeFiles/ww3_shel.dir/link.txt` in the #335 checkout. That sweep used one MPI rank and `--build-only`; this audit did not repeat builds or run WW3.

## Result

⚠ The #335 build results confirm successful CPU and CUDA compile/link for this switch at WW3 pin `30cd099928291f671ce137b561971e7768ce763a`, not the current `origin/main` pin `cd057c92bee0775f176203b4edec5b35be400f58`. The requested switch and build path were not rebuilt at the current pin. No fresh current-pin build claim is made.

(v, checked 2026-12-05) At runtime the batch also needs `KOKKOS_SRCE` enabled and `W3KOKKOS_SRCE_ON` true. That gate requires `IQTPE > 0`, excludes the `INFLAGS2(4) .AND. IICEDISP` case, and requires `IT == 0` or `SINTAILPAR(4) > 0.5` (`WW3/model/src/w3kokkosmd.F90:2143-2150`). The batch packs sea-ice concentration `ICE(ISEA)` for each selected sea point (`:2414`) and, for IC1, copies `ICEP1(IX,IY)` when concentration is positive and `INFLAGS2(-7)` says the parameter was read (`:2462-2465, 2485-2508`).

(v, checked 2026-12-05) For IC1, `W3SRCEMD` calls `W3SIC1` in the `IC_NUMERICS` substep only when `ICE > 0` (`WW3/model/src/w3srcemd.F90:1708-1712`). The batched kernel has the same `p.ic1`, `p.ic_numerics`, positive-ice gate and returns the missing-input status when `IC1_INFLAG` is false (`kokkos/src/ww_kokkos/srce_kernel.hpp:408-417`, `srce_ic1.hpp:25-40`). IC1 needs the `ICEP1(IX,IY)` field: `W3SIC1` exits with `EXTCDE(2)` if `INFLAGS2(-7)` says that parameter was not read (`WW3/model/src/w3sic1md.F90:299-304`). In the non-`IC_NUMERICS` path, the later ice block is eligible only when `INFLAGS2(4)` records a read ice-concentration field and `ICE > 0`; that block calls IC1 and applies `EXP(ICE*VDIC*DTG)` (`WW3/model/src/w3srcemd.F90:2575-2585, 2609-2611, 2644-2647`). The batched path passes the same read flag and positive concentration into its corresponding branch (`srce_kernel.hpp:648-656`).

(v, checked 2026-12-05) For IS1, the `IC_NUMERICS` substep calls `W3SIS1` only when `ICE > 0` (`WW3/model/src/w3srcemd.F90:1708-1733`); the batched kernel uses the same `p.is1`, `p.ic_numerics`, and positive-ice gate (`kokkos/src/ww_kokkos/srce_kernel.hpp:438-439`). The non-`IC_NUMERICS` ice block has the `INFLAGS2(4)` and positive-`ICE` gate, then calls IS1 and applies `EXP(ICE*VDIR*DTG)` (`WW3/model/src/w3srcemd.F90:2575-2585, 2631-2633, 2660-2662`); its batched counterpart has the same gates (`srce_kernel.hpp:648-656`). The routine computes `ALPHA = MAX(0., IS1C1 * ICE + IS1C2)` and redistributes only when `ALPHA > 0` and `ICE > 0` (`WW3/model/src/w3sis1md.F90:184-200`). Thus its required inputs are the ice-concentration field and the two IS1 coefficients; a positive concentration alone does not guarantee nonzero scattering.

⚠ Runtime execution, input-case generation, CPU/CUDA parity at the current pin, and WW3 regtests remain unverified. The completed build-only sweep did not execute `ww3_shel` or launch a GPU.

## What it changes

Records prior build evidence and separates initializer wiring from the two runtime source-term branches. A CPU/CUDA rebuild at the current WW3 pin and runtime or parity evidence remain for the owner’s validation phase.
