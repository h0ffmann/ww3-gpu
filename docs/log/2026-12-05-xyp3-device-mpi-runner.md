# XYP3 device MPI opt-in: runner trace and synthetic rank check

2026-12-05, agent, issue #337 (follow-up to the static audit in #305).

## Scope

This check starts from `ww3-gpu@6c55203` with `WW3@30cd0999` (v, the
commands `git rev-parse HEAD` and `git ls-tree HEAD WW3`, run 2026-12-05).
It changes only the runner and its user documentation. It does not edit WW3
or alter arithmetic, exchange buffers, reduction order or tolerances (v,
reviewed diff, 2026-12-05). No GPU run or WW3 regtest was performed ⚠.

## Current shell trace

In `scripts/ww3-gpu.sh`, `run_model` builds `unset` from the per-part
`WW_KOKKOS_<PART>` flags and additional per-run flags, then calls:

```bash
env "${unset[@]}" OMP_PROC_BIND="${OMP_PROC_BIND:-false}" "${flags[@]}" \
  "${launch[@]}" "$bin/ww3_shel"
```

The XYP3 device-MPI variable is not added to `unset`; the launched MPI
processes therefore inherit the caller's value. The pair invokes this same
function for the Fortran and Kokkos halves. The Fortran half clears the
`WW_KOKKOS_XYP3` part flag, so the variable alone does not enable XYP3. These
are shell-flow claims checked against `scripts/ww3-gpu.sh` at this commit
(v, read 2026-12-05); they repeat #305's static finding with the current
runner lines.

The pinned fork gates `W3KOKKOS_EXCH_INIT` on `KOKKOS_XYP3` in
`model/src/w3kokkos_prop3md.F90:213-220`; `XYP3_MPI` branches between device
and host buffers using `W3KOKKOS_EXCH_DEVICE` at `:423-471` (v,
`WW3@30cd0999`, source read 2026-12-05). At setup,
`model/src/w3kokkos_exchmd.F90:103-117` reads the variable on each rank,
probes device and CUDA-aware MPI capability, reduces minimum and maximum
mode across the grid communicator, and sets the device path only when every
rank agrees on a capable request (v, same pin and date). Thus the setting
selects only XYP3's device exchange; it does not switch other exchanges.

## Validation gap and change

The pinned Fortran declares the environment buffer `CHARACTER(LEN=1)` and
recognizes only the exact string `1` (`w3kokkos_exchmd.F90:75-76,103-108`).
Other values, including longer strings truncated by the Fortran runtime,
fall through to host staging rather than reporting a malformed request (v,
same pin and date). The runner now accepts only unset, `0`, or `1` and exits
64 for other non-empty values before build or launch (v, `scripts/ww3-gpu.sh`,
read 2026-12-05). This is input validation only; the default remains host
staging and `1` remains an opt-in ⚠ (runtime behavior not exercised).

The existing `--self-test` now checks that `true`, `yes`, `2` and `10` fail
with exit 64. It also invokes a synthetic launcher that starts two child
processes and checks both print the inherited `WW_KOKKOS_XYP3_DEVICE_MPI=1`.
The fixture requires neither MPI nor a GPU (v, self-test implementation,
2026-12-05). It tests shell inheritance, not Open MPI's environment handling
or the fork's device exchange ⚠.

## Build-only handoff

The documented command for a CUDA MPI build, without running WW3, is:

```bash
WW_KOKKOS_XYP3_DEVICE_MPI=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 \
  just run --ww3-gpu full --gpu --kokkos resident --build-only
```

`--build-only` returns after compilation and does not require GPU visibility
or interactive run confirmation (`scripts/ww3-gpu.sh`, `--build-only` path,
read 2026-12-05). This command was recorded for the owner validation phase;
it was not run in this change because the worktree's WW3 submodule was
uninitialized and only the root checkout had the pinned source object ⚠.
No compile, transport, parity or performance result is claimed.
