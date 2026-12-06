# Two shapes for one rule {#sec:shapes}

|                         | ww3-gpu (C++/Kokkos)                                                  | chaceon (Rust)                                   |
|:---------------------|:---------------------------------------|:-------------------------------------|
| Shape                   | Inside WW3: the Fortran calls C++ through a `bind(C)` shim, one flag for each routine | Replaces WW3: no Fortran in a chaceon process    |
| WW3 reference           | MetOcean WW3 `7.14.mos-92e2cf6` [@metoceanww3] | MetOcean WW3 `7.14.mos-92e2cf6` [@metoceanww3] |
| CPU parity against      | the Fortran path of the same executable                               | a reference that is compiled separately          |
| Device targets          | Kokkos 5.2.2, CUDA backend (`sm_89`); OpenMP on the CPU               | rust-gpu (SPIR-V, Vulkan) and Rust-CUDA (PTX)    |
| Spectrum resident on the device | yes, on the OpenMP backend                                    | yes, in SPIR-V on CPU Vulkan (lavapipe)          |
| Size of the port        | 62 257 lines of C++, 355 files (2026-10-14)                           | 29 229 lines of Rust port, 5 936 lines of tools  |
| Formal methods          | SMT queries, exhaustive sweeps                                        | one Lean 4 proof about `f32` division            |
| Licence                 | MIT, LGPL-3.0 kernels                                                 | MPL-2.0                                          |

: The two ports. Sources: chaceon `docs/WW3_GPU_PARITY_202611.md` (2026-11-09) and `README.md`
at `0c098fe` [@chaceon]; ww3-gpu `kokkos/PORT_STATUS.md` at `58167d7` [@ww3gpu]. {#tbl:shapes}

| Metric                      | ww3-gpu                         | chaceon                         |
|:----------------------------|:--------------------------------|:--------------------------------|
| Repository created          | 2026-09-12 01:31 UTC            | 2026-10-23 03:58 UTC            |
| First commit on `main`      | 2026-09-11 13:47 UTC, `b43a6d3` | 2026-10-23 03:58 UTC, `3bad31a` |
| Last commit on `main`       | 2026-11-11 03:16 UTC, `efc0211` | 2026-11-09 08:53 UTC, `0c098fe` |
| Last push, any branch       | 2026-11-11 03:31 UTC            | 2026-11-09 08:53 UTC            |
| Commits on `main`           | 800                             | 110                             |

: The two repositories. Source: the GitHub REST API (`repos/h0ffmann/<repo>` for `created_at`
and `pushed_at`, `commits?sha=main` for the commits), read on 2026-11-11 at 03:35 UTC. The first
commit of ww3-gpu is older than the repository because it was made before the first push.
{#tbl:repos}

The Kokkos route keeps every WW3 program and replaces one routine at a time. Thus one regtest
can isolate the effect of one routine. The Rust route must rebuild the programs, the file formats
and the time loop before it can compare a whole run. After that, no Fortran remains that can
share state with the port.

The CPU results of the whole ww3-gpu runtime, with the resident spectrum, and their limits are
in its NOAA progress record [@noaarecord]. The DIA port is also published alone as
ww3-dia-gpu-v2 [@diagpuv2]. That repository compares the port with an earlier CUDA kernel of the
same routine.

@fig:runtimes shows the six runtimes of `scripts/ww3-gpu.sh`. The project reference is
MetOcean WAVEWATCH III `7.14.mos-92e2cf6`, commit `92e2cf66` [@metoceanww3].
`--ww3` builds that release and `--chaceon --cpu` compares with it using chaceon's
switch. `--ww3-gpu` runs the Kokkos port with OpenMP or CUDA. Its strict parity
tests compare Kokkos and Fortran paths of the same executable. The runner also
compares the Kokkos run with the fork's NOAA base at `03adda91` using `--ww3-noaa`.
Strict Kokkos parity against MetOcean remains pending ⚠. The CUDA option for
chaceon stops with exit code 5. The WW4 runner also stops with exit code 5 when
a case needs a part that is still missing.

![The six runtimes and their intended comparison with the MetOcean reference.
The Kokkos parity gate uses the Fortran path of the same executable.
Drawn with Archify from `docs/archify/ww3-gpu-runtimes.json`
[@ww3gpu].](figures/runtimes.pdf){#fig:runtimes width=100%}
