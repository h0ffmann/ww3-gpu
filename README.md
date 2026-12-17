<div align="center">

<img src="https://wave.piabrota.art/favicon.svg" width="120" alt="" />

# ww3-gpu

<sub>making an ocean wave forecast model run faster on graphics cards, without changing its answers · <a href="https://wave.piabrota.art/">website</a> · <a href="README.pt-BR.md">português</a></sub>

[![DOI](https://img.shields.io/badge/DOI-10.5281%2Fzenodo.23221351-1682D4?style=flat-square)](https://doi.org/10.5281/zenodo.23221351)
[![aiXiv](https://img.shields.io/badge/aiXiv-2611.01104-B31B1B?style=flat-square)](https://aixiv.online/abs/2611.01104)
[![release](https://img.shields.io/github/v/tag/h0ffmann/ww3-gpu?style=flat-square&label=release&color=FF4F00)](RELEASES.md)
[![PyPI 0.3.1](https://img.shields.io/badge/PyPI-0.3.1-3775A9?style=flat-square)](https://pypi.org/project/ww3-gpu/0.3.1/)
[![Python](https://img.shields.io/pypi/pyversions/ww3-gpu?style=flat-square)](python/README.md)
[![CI](https://github.com/h0ffmann/ww3-gpu/actions/workflows/ci.yml/badge.svg)](https://github.com/h0ffmann/ww3-gpu/actions/workflows/ci.yml)
[![license](https://img.shields.io/badge/license-MIT%20%2B%20LGPL--3.0%20kernels-1682D4?style=flat-square)](#license)
[![leia em português](https://img.shields.io/badge/leia%20em-portugu%C3%AAs-3FB950?style=flat-square)](README.pt-BR.md)

</div>

> [!WARNING]
> **v1.0.0 is planned for mid-January 2027.** Release requires 100% bit-for-bit parity with
> Fortran for the ported routines across the supported WW3 regtest matrix. Full validation
> is pending ⚠. See the [current port status](kokkos/PORT_STATUS.md).

> [!IMPORTANT]
> **Used by the Federal University of Santa Catarina (UFSC).** The operational wave forecast of
> LabECO/UFSC, [ondaseventos.ufsc.br](https://ondaseventos.ufsc.br/), is the first user of
> ww3-gpu; [marola](https://github.com/marola-dev/marola) is the second.

## Python and notebooks

[Python 0.3.1](https://pypi.org/project/ww3-gpu/0.3.1/) · [24-hour benchmark](notebooks/24h-quarter-degree-benchmark.ipynb) · [CPU and CUDA safety](notebooks/SAFETY.md) · [uv guide](notebooks/README.md)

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

## the problem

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

**The one rule: the answers must not change.** Each rewritten routine must give exactly the same
numbers as the original Fortran, to the last binary digit ("bit for bit"), inside the same
program. If the numbers differ, the rewrite is wrong. Identical numbers mean the faster code
changes nothing that a forecaster relies on.

To make the comparison easy, we do not edit WW3 itself. A copy of WW3 (a *fork*) adds a switch to
each rewritten routine. At run time you choose the original Fortran or the new code, run the same
case twice, and compare the output files byte by byte.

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

(v) On an Intel Core i9-14900 and NVIDIA RTX 4090, the `full` case took **2.29 s on
CUDA** and **13.89 s with Kokkos OpenMP**, versus **27.75 s with NOAA WW3 7.14
Fortran**. That is **12.12×** and **2.00×** relative to the pinned NOAA OpenMP build.
CUDA also ran **6.07×** as fast as Kokkos OpenMP. The MetOcean WW3 7.14.mos reference
build took **58.32 s** with 24 MPI ranks, or **25.47×** the CUDA time.

[![Median model time for NOAA and MetOcean WW3 7.14 and the Kokkos CPU and GPU builds](docs/media/full-model-timing.png)](docs/WW3_FULL_MODEL_TIMING_202612.md)

Each bar shows the median `ww3_shel` wall time from three runs. Shorter bars indicate faster
runs. Strict regtest pending ⚠ at the timing revision. [Commands, revisions, and output checks](docs/WW3_FULL_MODEL_TIMING_202612.md).

<a href="docs/WW3_FULL_MODEL_TIMING_202612.md#what-runs-on-each-device"><img width="48%" src="docs/archify/ww3-full-case-cpu-gpu.png" alt="What runs on the CPU and GPU" /></a>
<a href="docs/WW3_FULL_MODEL_TIMING_202612.md#where-the-25-comes-from"><img width="48%" src="docs/archify/ww3-full-case-25x.png" alt="Where the 25.47× ratio comes from" /></a>

### six-hour quarter-degree comparison

[![Wall-time bars for NOAA Fortran, MetOcean Fortran, Kokkos OpenMP and resident CUDA](docs/media/quarter-degree-runtime.png)](docs/log/2026-12-06-quarter-degree-runtime-comparison.md)

[Interactive Archify view](https://h0ffmann.github.io/ww3-gpu/figures/ww3-quarter-degree-runtimes/)

<details open>
<summary>How to read this figure</summary>

**Takeaway.** (v) Resident CUDA took **0.51 s**. Resident Kokkos OpenMP
took **8.06× as long** and MetOcean Fortran took **20.73× as long**.

**How to read.** Each bar shows the median `ww3_shel` wall time for three runs.
The ratio divides that build's time by the CUDA median. All four builds ran the
same six-hour 0.25° case on a shared i9-14900 and RTX 4090 workstation.

**Evidence.** The Kokkos outputs matched the Fortran path of their own executable
(v). Strict matrix regtest pending ⚠ at the timing revision.
[Run command, revisions and raw times](docs/log/2026-12-06-quarter-degree-runtime-comparison.md).

</details>

### larger quarter-degree ensemble

[![24-hour first-member runtime bars for NOAA OpenMP and resident CUDA](docs/media/quarter-degree-24h-first-member-runtime.png)](docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md)

(v) On the first 24-hour member, resident CUDA ran in **6.020 s** versus **75.020 s** for NOAA with 32 OpenMP threads, a **12.46×** speedup. [Hardware, input, raw runs and output agreement](docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md).

The larger case uses five independent 24-hour wind members on a
241 × 41 grid at 0.25°. Each member uses the available CPU workers.
NOAA Fortran uses OpenMP threads and MetOcean 7.14 uses MPI ranks.
The comparison also runs resident Kokkos with OpenMP and CUDA.
Grid preprocessing passed (v). Full timing run pending ⚠.

```bash
just benchmark-quarter-degree-heavy
```

Use `just bqdh7` for seven simulated days per member.

[Worker settings and timing method](docs/RUN_COMMAND_202611.md#run-a-larger-grid-with-ensemble-members).

## publications

| What | Read |
|---|---|
| Preprint, *Wave models on GPUs* (not peer reviewed), by Matheus Hoffmann, Pedro Veras Guimarães, PhD (UFSC) and Pedro Cruz, D.Sc. (UFRJ). It compares this C++ port with a Rust rewrite of WW3 held to the same rule | [aiXiv:2611.01104](https://aixiv.online/abs/2611.01104), [PDF](pubs/preprint/wave-models-on-gpus.pdf), [PDF in Portuguese](pubs/preprint/wave-models-on-gpus.pt-BR.pdf), [source](pubs/preprint/README.md) |
| Undergraduate project proposal, Electrical Engineering Department (DEL), Federal University of Rio de Janeiro (UFRJ), co-advised at LabECO/UFSC | [PDF in Portuguese](pdf/proposal_pt.pdf), [PDF in English](pdf/proposal_en.pdf), [source](pubs/proposal/) |
| Progress record for NOAA's wave modellers: the 24-hour results on four builds, their limits, and what is not shown yet | [Markdown](docs/NOAA_PROGRESS_RECORD_202612.md), [PDF](pdf/NOAA_PROGRESS_RECORD_202612.pdf). The edition of October: [Markdown](docs/NOAA_PROGRESS_RECORD_202610.md), [PDF](pdf/NOAA_PROGRESS_RECORD_202610.pdf) |
| Short report in plain Portuguese for the Teleinformatics and Automation Group (GTA) of DEL/UFRJ | [PDF](pdf/relatorio-gta-pedro-cruz.pdf) |
| Software archive, every release with its own DOI (digital object identifier) | [Zenodo](https://doi.org/10.5281/zenodo.23221351), [release notes](RELEASES.md) |
| Website, with the progress of the port | [wave.piabrota.art](https://wave.piabrota.art/) |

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

For the specific 0.3.1 Python release used in the benchmark notebooks,
cite the [versioned Zenodo record](https://doi.org/10.5281/zenodo.25306546).
The notebook provenance records the source and model revisions for each run.

~~~bibtex
@software{hoffmann_ww3gpu_031,
  author    = {Hoffmann, Matheus},
  title     = {{WW3 GPU Lab: agentic coding and agentic research on a bit-for-bit GPU port of WAVEWATCH III}},
  year      = {2026},
  version   = {0.3.1},
  publisher = {Zenodo},
  doi       = {10.5281/zenodo.25306546},
  url       = {https://doi.org/10.5281/zenodo.25306546}
}
~~~

For the benchmark methodology and the published 24-hour result, cite the
[preprint by Matheus Hoffmann, Pedro Veras Guimarães and Pedro Cruz](https://aixiv.online/abs/2611.01104).

~~~bibtex
@misc{hoffmann2026aixiv261101104,
  author        = {Hoffmann, Matheus and Guimarães, Pedro Veras and Cruz, Pedro},
  title         = {Wave models on {GPUs}: 12.46\ensuremath{\times} speedup for a 24-hour forecast member and 73.9\% lower hardware cost per unit throughput},
  year          = {2026},
  eprint        = {2611.01104v4},
  archivePrefix = {aiXiv},
  primaryClass  = {math-ph},
  url           = {https://aixiv.online/abs/2611.01104}
}
~~~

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
