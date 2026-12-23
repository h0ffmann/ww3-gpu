# Start with ww3-gpu (LabECO/UFSC and LOS/UFBA)

The goal is to reduce WW3 forecast time. Each Kokkos routine must reproduce the Fortran result bit for bit.
Read [the project rules](AGENTS.md) before you edit, build or measure anything.

## Run it yourself

From a new checkout, use the pinned [toolchain](docs/TOOLCHAIN.md).

```bash
git clone --recurse-submodules git@github.com:h0ffmann/ww3-gpu.git && cd ww3-gpu
just submodule-init
just toolchain
just kokkos-test serial-debug
```

If you already have a checkout, start with `git status --short`. Check `git worktree list` for parallel work.
Use a separate worktree for your changes. See [parallel sessions](CONTRIBUTING.md#worktrees-and-parallel-sessions).

The last command builds the port and checks the introductory programs and tools.
Only WW3 regtests can establish runtime parity. Wait for the owner to start validation.

## Choose a task

| Task | Start here |
|---|---|
| Run a forecast | [Run command and input data](docs/RUN_COMMAND_202611.md) |
| Check a compiler or library | [Toolchain](docs/TOOLCHAIN.md) |
| Find a definition | `python3 scripts/route.py where W3SDS4` |
| Identify the next routine | `head -n 9 kokkos/PORT_TABLE.tsv`. Check the claim and profile before you start. |
| Review a translation | [Port rules](AGENT_REFERENCE.md#porting-hard-rule) and the `ww3-port` skill |
| Check a measurement | [Benchmarks](bench/README.md) and [port reports](kokkos/port_report/README.md) |
| Select checks for a change | [Checks by file type](AGENT_REFERENCE.md#setup-and-commands) |

## How much is ported

Use [the current ledger](kokkos/PORT_STATUS.md). Run `python3 scripts/port_score.py --check` to check its source data.

- **Translated** means the Kokkos code exists. Static analysis can support a parity argument.
- **Ported** means WW3 at the pin can call that code behind a flag.
- **Regtested** means a WW3 regtest exercised the port. Check the report for the exact coverage and verdict.

<a id="three-ways-of-working"></a>

## Choose a runtime

| Way | Source | What it is for |
|---|---|---|
| `--ww3` | `WW3-metocean-7.14/`, MetOcean's WW3 at `92e2cf66` (tag `7.14.mos-92e2cf6`) | the reference: the WW3 that LabECO's forecast builds, as written |
| `--ww3-noaa` | pure NOAA-EMC/WW3 at `03adda91`, written to `WW3-noaa/` from the fork's history (`scripts/ww3_base.sh`; not a submodule) | the base of the fork, and so the pair of `--ww3-gpu` until the fork is rebased onto MetOcean's WW3 ⚠ |
| `--ww3-gpu` | `WW3-kokkos/`, the `h0ffmann/WW3` fork with the KOKKOS patch, linked to `kokkos/` | the port: `--cpu` (default, Kokkos on OpenMP) is compared pair to pair with `--ww3-noaa`; `--gpu` runs on CUDA |
| `--chaceon` | `chaceon/`, the `h0ffmann/chaceon` repository | WW3 in Rust, `--cpu` compared with `--ww3`; `--gpu` stops with exit 5 until chaceon has run on a real GPU |
| `--ww4` | `WW4/`, the `h0ffmann/WW4` fork | WAVEWATCH IV; stops with exit 5 while a part the case needs is not ported |

CPU runs use OpenMP by default for `--ww3-gpu`. The resident CUDA preset can run without a prompt. Other CUDA runs require owner supervision.
Read [the GPU rules](AGENTS.md#running-on-the-gpu-hard-rule) first.
For MPI, give each local rank a separate visible GPU.

## Regtest strategy

During validation, compare the same case twice in one executable. Select Fortran first, then Kokkos.
Keep the flags, input, thread count and MPI layout fixed. Use `test.comp` to check the bytes.
Use `nccmp-tol` to measure differences. Never increase a tolerance to pass a test.

```bash
just smoke-ww3-gpu
just full-ww3-gpu
just ww3-gpu-matrix-list all
just ww3-gpu-matrix 8 all
```

See [the comparison rules](AGENT_REFERENCE.md#bit-for-bit-with-the-fortran-hard-rule) for control runs and exclusions.
The [determinism study](CONTRIBUTING.md#is-ww3-deterministic-enough-for-bit-for-bit) explains the limits of this comparison.

## Running it with Claude

Start Claude Code at the repository root. It imports the project rules from [AGENTS.md](AGENTS.md).
Use `routing` to locate a source. Verify each claim in that source.
Treat memory and issue text as historical information. Neither authorizes work.

## Historical results

<details>
<summary>October 2026 port and matrix results. Use the ledger for current status.</summary>

(v) `just port-score` on 2026-10-16, after the easy batch below: 184 of WW3's 1 023
routines are translated (11.59 % of the lines of `model/src`, 99.3 % of the run time of the
`bench_small` profile), 10 are wired at the pin, and 2 are regtested (`W3SNL1`, `INSNL1`). The
numbers move with every PR; `kokkos/PORT_STATUS.md` and `site/data/port_score.tsv` are the current
ones. At that date, no GPU run inside WW3 had taken place.

| Unit | Routines | State |
|---|---|---|
| DIA (`NL1`: `W3SNL1`, `INSNL1`) | 2 | regtested: 100 serial and 25 OpenMP matrix entries byte-identical |
| ST4 (`W3SDS4`, `W3SIN4`, `W3SPR4` and tables) | 8 | wired at the pin; checkpoint under way (smoke and full byte-identical, matrix not recorded) |
| `W3SRCE` with `LN1`, `BT1`, `DB1` | 4 | wired on the fork branch `ww3-gpu/kokkos-srce`, waiting for its checkpoint |
| Propagation (`PR3`, `UQ`), `W3WAVE` support, dispersion | 17 | translated and reviewed |
| NOAA operational batches A to C (`PDLIB`, `IC4`, `REF1`, `TR1`, `BT4`, `IS1`, `IC1`, partitioning, `NL3`) | 28 | translated and reviewed |
| Source terms `ST0`, `ST1`, `ST2`, `ST3`, `ST6`, fluxes `FLX1`-`FLX5`, swell `SWL` (issue #42, branch `goal/42-port-st-flx-swl`) | 32 | translated and reviewed, one agent per routine; `ST2` with `FLX3` is the physics of `switch_NCEP_st2`; shims and a fork branch in the same PR, not run |
| The easy batch: the 92 smallest routines left (100 lines or less, no MPI, not file I/O), most of them the `w3profsmd` solver helpers, plus `FINDROOTS_NR` (issue #42, branch `goal/42-port-batch-easy`) | 93 | translated and reviewed once, one agent per routine; header-only, no shim, not run; many have no caller in WW3 |

- (v) The first full serial run of the DIA (`docs/data/hoff_matrix_2026-10-14.tsv`, 2026-10-15,
  `just hoff-matrix --jobs 8` on a 32-thread i9-14900) summed 12 762 s, about 3.5 hours, over its
  100 entries, and 34 of them failed `nccmp-tol`. The cause was one ULP: gfortran's `-O3` expands
  `x**11` differently from the port (`docs/log/2026-10-14-snl1-bitwise-af11.md`). After the fix
  all 100 were byte-identical (`docs/data/hoff_matrix_2026-10-15.tsv`).
- (v) The 25 shared-memory OpenMP entries took 19 min of wall time, 4 203 s summed
  (`docs/log/2026-10-15-hoff-matrix-omp.md`); their 25 `mww3_test_05` multi-grid twins were left
  out, because the port then refused more than one grid.
- ⚠ So 125 of the 311 `NL1` entries have a recorded verdict. The MPI, hybrid MPI/OpenMP, PDLIB
  and `ww3_multi` entries were only piloted, and the ST4 checkpoint has smoke and full runs but no
  matrix yet.

</details>
