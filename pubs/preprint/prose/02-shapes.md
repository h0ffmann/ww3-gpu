# Two shapes for one rule {#sec:shapes}

|                         | ww3-gpu (C++/Kokkos)                                                  | chaceon (Rust)                                   |
|:---------------------|:---------------------------------------|:-------------------------------------|
| Shape                   | Inside WW3: the Fortran calls C++ through a `bind(C)` shim, one flag for each routine | Replaces WW3: no Fortran in a chaceon process    |
| Reference | NOAA WW3, fork `cd057c92` | MetOcean `92e2cf66` [@metoceanww3] |
| CPU parity against      | the Fortran path of the same executable                               | a reference that is compiled separately          |
| Device targets          | Kokkos 5.2.2, CUDA backend (`sm_89`); OpenMP on the CPU               | rust-gpu (SPIR-V, Vulkan) and Rust-CUDA (PTX)    |
| Resident spectrum | Kokkos CUDA (RTX 4090) | SPIR-V (lavapipe, CPU) |
| Source snapshot | 75,140 C++ lines in 380 files | Rust, `89a11e46` |
| Formal methods          | SMT queries, exhaustive sweeps                                        | one Lean 4 proof about `f32` division            |
| Licence                 | MIT, LGPL-3.0 kernels                                                 | MPL-2.0                                          |

: Architecture of the two ports [@ww3gpu; @chaceon]. The Rust column describes
the companion project. The forecast measurements cover WW3 only. {#tbl:shapes}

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
