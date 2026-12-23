<div align="center">

## Heavy global comparison for 1.0.1

Native global 0.25°, 562,519 sea points, full 50 × 36 spectrum, one simulated
hour and three trials per runtime. MetOcean 7.14 used 32 OpenMP threads.
Optimized Hybrid used one RTX 4090, 8,192 / 1,024 MiB caps and XYP3 row partitioning.
**All six native wave-height outputs matched byte for byte.**

| Runtime | Total wall median | Compute median, cooling excluded |
|---|---:|---:|
| MetOcean 7.14 · 32 threads | 1850.325 s | 1845.114 s |
| Kokkos Hybrid · RTX 4090 | 98.772 s | 98.772 s |

**Compute-only speedup is 18.68×**. Compute time is process wall time minus
recorded cooling pauses. CPU peak samples were 95, 94 and 94 °C. The controller
paused at 90 °C, resumed after cooling to 75 °C and stopped at 98 °C.
Startup and output remain included. This result covers significant wave height
on one forcing cycle. Full WW3 regression validation remains pending.

![Heavy compute comparison](docs/media/global-heavy.png)
![Total wall time](docs/media/global-heavy-times.png)
![Compute time excluding cooling](docs/media/global-heavy-compute.png)

[Raw measurements](notebooks/profiling/global-heavy.tsv) · [Release backlog](docs/RELEASE_1_0_1_BACKLOG.md)


<img src="https://wave.piabrota.art/favicon.svg" width="120" alt="" />

# ww3-gpu

<sub>making an ocean wave forecast model run faster on graphics cards, without changing its answers · <a href="https://wave.piabrota.art/">website</a> · <a href="README.pt-BR.md">português</a></sub>

[![DOI](https://img.shields.io/badge/DOI-10.5281%2Fzenodo.23221351-1682D4?style=flat-square)](https://doi.org/10.5281/zenodo.23221351)
[![aiXiv](https://img.shields.io/badge/aiXiv-2611.01104-B31B1B?style=flat-square)](https://aixiv.online/abs/2611.01104)
[![release](https://img.shields.io/github/v/release/h0ffmann/ww3-gpu?include_prereleases&style=flat-square&label=release&color=FF4F00)](https://github.com/h0ffmann/ww3-gpu/releases/tag/v1.0.0)
[![PyPI 1.0.0](https://img.shields.io/badge/PyPI-1.0.0-3775A9?style=flat-square)](https://pypi.org/project/ww3-gpu/1.0.0/)
[![Python](https://img.shields.io/pypi/pyversions/ww3-gpu?style=flat-square)](python/README.md)
[![CPU OpenMP · 32 threads](https://img.shields.io/badge/CPU_OpenMP-32_threads_2.35x-1682D4?style=flat-square)](docs/WW3_FULL_MODEL_TIMING_202612.md#cpu-batch-comparison)

[![CI](https://github.com/h0ffmann/ww3-gpu/actions/workflows/ci.yml/badge.svg)](https://github.com/h0ffmann/ww3-gpu/actions/workflows/ci.yml)
[![PRs merged by h0ffmann](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fh0ffmann%2Fww3-gpu%2Fbadges%2Fmerged.json&style=flat-square)](.github/workflows/merged-pr-badge.yml)
[![license](https://img.shields.io/badge/license-MIT%20%2B%20LGPL--3.0%20kernels-1682D4?style=flat-square)](#license)
[![leia em português](https://img.shields.io/badge/leia%20em-portugu%C3%AAs-3FB950?style=flat-square)](README.pt-BR.md)

</div>

> [!WARNING]
> **MetOcean WW3 7.14 and NOAA WW3 `main` are incompatible for bitwise validation.**
> Use MetOcean 7.14 as the physics reference. (v) With identical GFS winds,
> NOAA `main` (`7823bd24`) and MetOcean OpenMP (`7b9081da`, based on
> `7.14.mos-92e2cf6`) differed in 1,679 of 119,652 wave heights over 12 hours.
> Their native grid formats also differ. [Check the outputs and source revisions](docs/WW3_FULL_MODEL_TIMING_202612.md#noaa-main-versus-metocean-714).
> NOAA `develop` differed at 14 of 119,652 heights over 12 hours and 278,405 of 1,555,476 over seven days.
> The [NOAA comparison](docs/WW3_FULL_MODEL_TIMING_202612.md#noaa-develop-comparison) uses `WW3/` at `develop` commit `c0eacbc4`. The Kokkos builds use `WW3-kokkos/` at `cd057c92`.

[![MetOcean 7.14 vs NOAA main and develop, hourly GFS differences](docs/media/noaa-metocean-disparity.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#noaa-develop-comparison)

**Can we get tomorrow’s wave forecast sooner and still get the same answer?**

Imagine a boat leaving at sunrise. The wind changed overnight.
To update the forecast, ww3-gpu uses a graphics card to calculate waves
at many places at once. The main processor still coordinates the forecast.

**Allow 15 minutes.** Start with how the model represents the sea.
Then see what changed, how we compare answers and how much time we saved.
The commands come later.

## How a wave forecast works

**Wave forecasts come from a computer model.** WAVEWATCH III® (WW3) is the ocean wave model that
the United States weather agency (NOAA, the National Oceanic and Atmospheric Administration) and
many research groups use to forecast waves. It divides the ocean into a grid of points. At each
point it stores how much wave energy travels in each direction and at each wave period (this
table is called the *wave spectrum*). Then, step by step in time, it calculates how the wind adds
energy, how breaking waves remove it, how waves exchange energy with each other, and how the
energy travels across the grid.

**That calculation is slow.** WW3 is written in Fortran, a programming language for scientific
computing, and it runs on ordinary processors (CPUs). A finer grid or a longer forecast costs
more computing time, so a faster model gives a forecast sooner, a finer grid, or more forecasts
for the same cost.

**Graphics cards can do it faster.** A GPU (graphics processing unit) is a chip with thousands
of small cores that do the same calculation on many data points at once. A wave model does the
same calculation at every grid point, so it fits a GPU well. WW3 has no official GPU version.

## what this project does

The WW3 reference is [MetOcean WAVEWATCH III `7.14.mos-92e2cf6`](https://github.com/metocean/WW3/tree/7.14.mos-92e2cf6),
built by `just run --ww3` (v, the release tag matches the `WW3-metocean-7.14/` pin).
The Kokkos parity matrix compares against the Fortran path of the same executable.

We rewrite the slowest parts of WW3 in C++ with
[Kokkos](kokkos/README.md#why-kokkos-not-fortran-90-in-plain-words), a library that lets one copy
of the code run on CPU cores or on an NVIDIA GPU. We rewrite one routine (a self-contained piece
of the model) at a time, and we start with the routine that uses the most run time.

**How do we check the answer?** We run the same case twice in one program.
A switch selects the original Fortran or the new routine. We compare the files
byte by byte. Every bit must match. To judge how well the forecast describes
the sea, we also need observations.

[30-minute UFRJ talk in Portuguese](TALK.md)

## where it stands

The numbers below are from [`kokkos/PORT_STATUS.md`](kokkos/PORT_STATUS.md), the ledger of the
port, regenerated by `just port-score`. The share of run time is measured on a 9 520-point test
grid on one CPU core.

| Stage | Routines of WW3 | Share of run time they cover |
|---|---|---|
| rewritten: a C++ version exists | 344 of 1 023 | 99.3 % |
| connected: WW3 calls the C++ version when its switch is on | 91 | 99.3 % |
| checked against WW3's own test suite | 28 | 99.2 % |

The four propagation routines added to this count passed within the
[strict resident serial test selection](docs/log/2026-12-06-resident-propagation-parity.md) (v).

Earlier results:

- **Shown:** the routine that used the most time (`W3SNL1`, the energy exchange between waves)
  gives byte-identical output to the Fortran on all 100 single-core test cases of WW3's own test
  suite that use it, on a CPU, and on the 9 204-point case (`full`) on an NVIDIA RTX 4090
  (`out_grd.ww3` and `ww3.field.nc`, `max|d| = 0.000e+00`, v).
- **Shown:** on one graphics card (NVIDIA RTX 4090), that routine took 0.047 ms for 1 000 grid
  points, against 24.96 ms on one CPU core
  ([benchmark record](bench/results/snl1-i9-14900-rtx4090-2026-09-15.json)). Calling it one point
  at a time from CPU `W3SRCE` costs 1.7 million GPU round-trips (`132.32 s` vs `24.10 s` Fortran),
  so the resident path keeps the wave spectrum on the card across the whole time step.

Throughout the repository, `(v)` marks a claim that was checked against a source and `⚠` marks
one that was not.

## full-model CPU and GPU timings

(v) **Fortran** runs the model on the CPU. OpenMP shares work among threads,
while MPI splits it among processes. **Kokkos OpenMP** runs the translated
routines on CPU threads. **Kokkos Hybrid** keeps the Fortran time loop on
the CPU and sends selected calculations to the GPU. **100% GPU** runs all
model calculations on the GPU, from wind forcing and wave propagation to
source terms and wave height. The CPU reads inputs, launches CUDA kernels
and writes the results. The percentage describes where the calculations
run, not how busy the GPU is.

### CPU performance with the larger batch limits

(v) On an Intel Core i9-14900 with 32 threads, the 12-hour GFS case took
**8.189 s with Kokkos OpenMP versus 19.280 s with MetOcean 7.14 OpenMP (2.35×)**.
The default CPU caps took 8.167 s. Both settings used the same number of
batches. The speedup compares solvers. All nine native grids matched.
[Three runs per setting, conditions and commands](docs/WW3_FULL_MODEL_TIMING_202612.md#cpu-batch-comparison). Regtest pending ⚠.

[![32-thread CPU benchmark](docs/media/cpu-batches.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#cpu-batch-comparison)

### MetOcean 7.14 physics

(v) With [the MetOcean solver](https://github.com/h0ffmann/ww3-gpu/pull/503) and `WW_KOKKOS_METOCEAN_714=1`, all three runtimes matched every
MetOcean wave height at both forecast lengths. The dedicated OpenMP, Hybrid and CUDA
builds write MetOcean grids directly. Every native grid matched byte for
byte before the common NetCDF writer ran.
(v) MetOcean, Kokkos OpenMP and Kokkos Hybrid each read all four solvers'
native significant wave height grids with their own model definitions.
[Repeat the cross-read check](docs/WW3_FULL_MODEL_TIMING_202612.md#native-grid-interchange).
[Download the runs](docs/data/metocean714-gfs.tar.xz). Regtest pending ⚠.

[![MetOcean GFS timings and bit comparisons](docs/media/metocean714-gfs.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#metocean-714-physics-on-the-three-accelerated-runtimes)

### Native global Marola Wave on one RTX 4090

**1 h 34 min 25 s** of solver time for one seven-day replay at 0.25° with
the full 50 × 36 spectrum. The process peaked at **16,820 MiB**. Export
took 21.747 s. All 24 maps passed validation. Four starts per day leave
about 4 h 25 min per cycle for input preparation, publication and variance.
This replay used prepared winds. The projected solver rental for 124 starts
is **US$173.66 (R$1,001.88)** at the scenario rates.
[Timing breakdown and assumptions](docs/WW3_FULL_MODEL_TIMING_202612.md#native-global-seven-day-rental-projection)
· [Recompute in Python](notebooks/batch-performance.ipynb) · [1.0.1 changes](CHANGELOG.md).

[![Monthly RTX 4090 solver rental projection](docs/media/rtx4090-monthly.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#native-global-seven-day-rental-projection)

<details>
<summary>Earlier NOAA physics benchmarks (archived)</summary>


(v) With NOAA GFS winds over the South Atlantic, **100% GPU** on one RTX 4090
took **1.63 s for 12 hours, 2.95 s for 24 hours and 16.15 s for seven days**.
These are medians of three solver runs on a 120 × 80 grid. They include raw
output and exclude preprocessing and NetCDF export. Regtest pending ⚠.

[![12-hour GFS solver timings](docs/media/gfs-model-timing.png)](docs/WW3_FULL_MODEL_TIMING_202612.md)

(v) All five runs read identical winds. Both Kokkos backends matched their
own Fortran controls. NOAA, both Kokkos backends and standalone CUDA agreed
on every raw grid byte. They differed from MetOcean 7.14 OpenMP at 14 of
119,652 wave heights in the 12-hour case.
[Download the inputs, outputs and checksums](docs/data/gfs-openmp-20250115.tar.xz).

[![GFS output bit parity by runtime](docs/media/full-output-parity.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#gfs-output-checks)

[![Earlier seven-day NOAA physics comparison](docs/media/gfs-week-parity.png)](docs/WW3_FULL_MODEL_TIMING_202612.md#seven-day-gfs-check)

</details>

(v) These charts compare three runtimes on the same 120 × 80 grid with
identical GFS winds and MetOcean 7.14 physics. Median times for 100% GPU
on one RTX 4090 were **2.86 s for 24 h** and **16.77 s for seven days**.
Each runtime ran three times per horizon. All native grids matched MetOcean
byte for byte. [24 h outputs](docs/data/metocean714-24h.tar.xz) ·
[Seven-day outputs](docs/data/metocean714-gfs.tar.xz).

[![24-hour medians](docs/media/gfs-metocean714-24h.png)](notebooks/executed/local-24h-32vcpu/24h-32vcpu-live.ipynb)
[![Seven-day medians](docs/media/gfs-metocean714-168h.png)](notebooks/executed/local-seven-day/7d-workstation-live-run.ipynb)

(v) The [30-day workload](notebooks/30d-hindcast.ipynb) took **15.455 s** at
the median on one RTX 4090 using **100% GPU**. All 100 historical NOAA windows
matched MetOcean 7.14 on the [wind and native output hashes](notebooks/hindcast/cuda-results.tsv).
This runtime benchmark uses a smaller 11 × 11 grid than the GFS forecasts.
It does not assess forecast skill. Regtest pending ⚠.

[![30-day historical windows](docs/media/atlantic-hindcast-720h.png)](notebooks/hindcast/README.md)

[Commands and measurements](notebooks/profiling/FORECASTS.md) ·
[Earlier experiment](docs/WW3_FULL_MODEL_TIMING_202612.md). Regtest pending ⚠.

### Six-hour quarter-degree comparison

(v) The [earlier six-hour experiment](docs/data/ww3_quarter_degree_6h_20261206.tsv)
uses Kokkos Hybrid. Its [timing chart](docs/media/quarter-degree-runtime.png)
covers a different grid. Regtest pending ⚠.

### Choose CUDA batches for your GPU

The resident Kokkos solver splits propagation and source terms into batches.
Larger batches reduce launches but need more VRAM.

One simulated hour per setting on the same native global 0.25° grid with
562,519 sea points, 50 frequencies and 36 directions. All five native output
files matched byte for byte. These are individual trials. Regtest pending ⚠.

| Propagation cap | Source-term cap | XYP3 team | Wall time | Peak solver VRAM |
|---:|---:|:---|---:|---:|
| 1,024 MiB | 512 MiB | default | 759.775 s | 6,786 MiB |
| 4,096 MiB | 1,024 MiB | default | 257.586 s | 11,670 MiB |
| 8,192 MiB | 1,024 MiB | 512 | 173.549 s | 16,424 MiB |
| 12,288 MiB | 1,024 MiB | 256 | 155.381 s | 21,574 MiB |
| 8,192 MiB | 1,024 MiB | 256 + row partition | 97.745 s | 16,312 MiB |

The last row also partitions XYP3 by destination row. It preserves the
Fortran accumulation order and uses less memory than the 12,288 MiB trial.
Batch caps are workspace limits. Peak VRAM includes the solver’s other allocations.
[Raw timings and SHA-256 hashes](notebooks/profiling/marola-rtx4090.tsv).

![Batch limits, solver time and memory](docs/media/marola-batches.png)

Check free memory with `nvidia-smi`. Start with the smaller caps, leave room
for model state and other processes, and measure a short run on your grid.
See [Python and shell configuration](python/README.md#size-gpu-batches) for
the two settings, peak memory sampling, and output checks.

## What does adding an RTX 4090 cost?

(v) The GPU adds R$12,399.90 to a modeled CPU and RAM subtotal of R$5,508.74.
Both configurations keep the i9-14900 and an assumed 16 GB of host RAM.
In the [24-hour notebook](notebooks/executed/local-24h-32vcpu/24h-32vcpu-analysis.ipynb)
at 10 m/s, three-run medians were 31.180 s on Kokkos OpenMP (32 threads)
and 5.560 s on hybrid Kokkos CUDA. At equal sustained utilization, this gives
**42.0% lower modeled component cost per unit of throughput** against the
fastest CPU runtime. The calculation is `1 - (17908.64 / 5508.74) × (5.560 / 31.180)`.
These estimates
exclude the rest of the workstation, electricity and operating costs.

The newer CPU jobs peaked at 335.6 MiB (NOAA) and 1,470.3 MiB (Kokkos) of
sampled summed resident memory. The GPU job still used 566.2 MiB on the host.
These samples cannot establish minimum RAM. Strict regtests pending ⚠.
[Prices, assumptions and timings](pubs/preprint/prose/052-cost.md).
Recalculate with `python3 pubs/preprint/component_cost.py`.

## publications

| What | Read |
|---|---|
| Preprint, *Wave models on GPUs* (not peer reviewed), by Matheus Hoffmann, Pedro Veras Guimarães, PhD (UFSC) and Pedro Cruz, D.Sc. (UFRJ). It compares this C++ port with a Rust rewrite of WW3 held to the same rule | [aiXiv:2611.01104](https://aixiv.online/abs/2611.01104), [PDF](pubs/preprint/wave-models-on-gpus.pdf), [PDF in Portuguese](pubs/preprint/wave-models-on-gpus.pt-BR.pdf), [source](pubs/preprint/README.md) |
| Undergraduate project proposal, Electrical Engineering Department (DEL), Federal University of Rio de Janeiro (UFRJ), co-advised at LabECO/UFSC | [PDF in Portuguese](pdf/proposal_pt.pdf), [PDF in English](pdf/proposal_en.pdf), [source](pubs/proposal/) |
| Progress record for NOAA's wave modellers: the 24-hour results on four builds, their limits, and what is not shown yet | [Markdown](docs/NOAA_PROGRESS_RECORD_202612.md), [PDF](pdf/NOAA_PROGRESS_RECORD_202612.pdf). The edition of October: [Markdown](docs/NOAA_PROGRESS_RECORD_202610.md), [PDF](pdf/NOAA_PROGRESS_RECORD_202610.pdf) |
| Short report in plain Portuguese for the Teleinformatics and Automation Group (GTA) of DEL/UFRJ | [PDF](pdf/relatorio-gta-pedro-cruz.pdf) |
| Software archive, every release with its own DOI (digital object identifier) | [Zenodo](https://doi.org/10.5281/zenodo.23221351), [release notes](RELEASES.md) |
| Website, with the progress of the port | [wave.piabrota.art](https://wave.piabrota.art/) |

> [!IMPORTANT]
> **I dedicate ww3-gpu 1.0.0 to the memory of the woman who inspired me to return to university.**
>
> “I create new possibilities for being, living and sharing.”
>
> She was a historian, writer and entrepreneur who earned her doctorate in art history at UFRJ.
> She passed away in late October 2025.
>
> I returned to university in late 2026 to finish my degree. Her words guide my work on
> [piabrota.art](https://piabrota.art/), marola-dev and ww3-gpu. I hope to start my master’s
> in the second half of 2027.
>
> Matheus Hoffmann

> [!WARNING]
> **v1.0.0 is planned for mid-January 2027.** Release requires 100% bit-for-bit parity with
> Fortran for the ported routines across the supported WW3 regtest matrix. Full validation
> is pending ⚠. See the [current port status](kokkos/PORT_STATUS.md).

> [!IMPORTANT]
> **Used by the Federal University of Santa Catarina (UFSC).** The operational wave forecast of
> LabECO/UFSC, [ondaseventos.ufsc.br](https://ondaseventos.ufsc.br/), is the first user of
> ww3-gpu; [marola](https://github.com/marola-dev/marola) is the second.

## Python and notebooks

[Run the Python example on an H100, A100, or RTX 4090](python/README.md#run-on-an-h100-a100-or-rtx-4090).

[Python 1.0.0](https://pypi.org/project/ww3-gpu/1.0.0/) · [24-hour benchmark](notebooks/24h-quarter-degree-benchmark.ipynb) · [CPU and CUDA safety](notebooks/setup/SAFETY.md) · [uv guide](notebooks/README.md)

~~~sh
uv build --wheel python --out-dir build/python/dist
uv run --locked --project notebooks --python 3.12 jupyter lab
~~~

### Repository counters

From a full checkout, count “sorry” messages and reverts in the current history, in that order.

~~~sh
git rev-list --count --regexp-ignore-case --grep='\<sorry\>' HEAD
git rev-list --count --extended-regexp \
  --grep='^Revert "' --grep='^[Rr]evert:' --grep='^This reverts commit [[:xdigit:]]+[.]' HEAD
~~~

## try it

You need [Nix](https://nixos.org/download/) (a package manager that installs the exact compiler
versions) and [just](https://github.com/casey/just) (a command runner). Docker works too; see
the [detailed guide](docs/REPO_GUIDE_202611.md#three-runtimes).

```console
git clone --recurse-submodules https://github.com/h0ffmann/ww3-gpu.git && cd ww3-gpu
just submodule-init   # fetch the pinned toolchain (once per clone)
just smoke            # run a small WW3 case with the Fortran, then with the C++ code, and compare (seconds)
just port-score       # how much of WW3 runs on the C++ code
```

`just` alone lists every task.

## where to go next

| If you want to | Read |
|---|---|
| look up a term or abbreviation | [`docs/GLOSSARY.md`](docs/GLOSSARY.md) |
| see how the repository runs WW3, the run modes, test cases, Docker images and health checks | [`docs/REPO_GUIDE_202611.md`](docs/REPO_GUIDE_202611.md), the detailed guide |
| see the state of each routine | [`kokkos/PORT_STATUS.md`](kokkos/PORT_STATUS.md) |
| see the system in figures | [`docs/WW3_GPU_VS_NOAA_202610.md`](docs/WW3_GPU_VS_NOAA_202610.md) |
| know what blocks operational use | [`docs/PRODUCTION_READINESS_202610.md`](docs/PRODUCTION_READINESS_202610.md) |
| read the decisions and the research log | [`docs/ADRs.md`](docs/ADRs.md), [`docs/log/`](docs/log/README.md) |
| contribute, or work here with a coding agent | [`CONTRIBUTING.md`](CONTRIBUTING.md), [`AGENTS.md`](AGENTS.md) |

## related work

- [marola](https://github.com/marola-dev/marola) ([marola.dev](https://marola.dev/)) is an open,
  non-profit platform for sea conditions and bathing-water quality at Brazilian beaches, by the
  same author. Running a detailed wave model for its own bays is its planned next step, and this
  repository is the groundwork.
- [chaceon](https://github.com/h0ffmann/chaceon) is WW3 rewritten in Rust, held to the same
  bit-for-bit rule.
- Ikuyajolu et al. (2023), *Porting the WAVEWATCH III (v6.07) wave action source terms to GPU*. The porting
  methodology manuscript builds on their identification of wave-action source terms as a GPU
  target and their analysis of host-to-device transfer costs (v). [Geoscientific Model Development](https://gmd.copernicus.org/articles/16/1445/2023/).
- Koldunov et al. (2026), *An Ocean Model Ported by a Large Language Model: Experience and Lessons from FESOM2 (Fortran to C to C++/Kokkos)*.
  The manuscript draws on their staged translation and validation of FESOM2 to frame its comparison
  with direct Fortran-to-Kokkos porting (v). [arXiv preprint](https://arxiv.org/pdf/2606.11356).
  [Porting methodology manuscript](pubs/preprint/methodology-sample/paper.md).
- More, with every link of the Zenodo record: [`RELATED_WORK.md`](RELATED_WORK.md).

## how to cite

Cite the concept DOI [10.5281/zenodo.23221351](https://doi.org/10.5281/zenodo.23221351); it always
points to the latest release. GitHub's **Cite this repository** button exports APA and BibTeX from
[`CITATION.cff`](CITATION.cff). The ABNT form is in the
[detailed guide](docs/REPO_GUIDE_202611.md#how-to-cite).

```bibtex
@software{hoffmann_ww3gpu,
  author    = {Hoffmann, Matheus},
  title     = {{WW3 GPU Lab: agentic coding and agentic research on a bit-for-bit GPU port of WAVEWATCH III}},
  year      = {2026},
  publisher = {Zenodo},
  doi       = {10.5281/zenodo.23221351},
  url       = {https://github.com/h0ffmann/ww3-gpu}
}
```

For the specific 1.0.0rc1 Python release used in the benchmark notebooks,
cite the [versioned Zenodo record](https://doi.org/10.5281/zenodo.25503842).
The notebook provenance records the source and model revisions for each run.

~~~bibtex
@software{hoffmann_ww3gpu_100rc1,
  author    = {Hoffmann, Matheus},
  title     = {{WW3 GPU Lab: agentic coding and agentic research on a bit-for-bit GPU port of WAVEWATCH III}},
  year      = {2026},
  version   = {v1.0.0-rc1},
  publisher = {Zenodo},
  doi       = {10.5281/zenodo.25503842},
  url       = {https://doi.org/10.5281/zenodo.25503842}
}
~~~

See the [version history and citation for the preprint by Matheus Hoffmann,
Pedro Veras Guimarães and Pedro Cruz](https://aixiv.online/abs/2611.01104).

Cite WW3 itself separately, as the WAVEWATCH III Development Group's user manual for the version
you ran.

## license

This repository is MIT ([`LICENSE`](LICENSE)). The C++ files translated from WW3's Fortran are
derived works of WW3 and are LGPL-3.0-or-later, as each file's header says. No WW3 source is
copied here; scripts download it. The full split is in [`NOTICE`](NOTICE) and
[`LICENSES/`](LICENSES/).

WAVEWATCH III® is a registered trademark of NOAA's National Weather Service, used here only to
name that software. This is an independent project, not affiliated with, sponsored by or endorsed
by NOAA.
