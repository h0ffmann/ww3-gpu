---
title: "Wave models on GPUs"
subtitle: "An 18.68× speedup for a one-hour global WAVEWATCH III forecast on an RTX 4090"
author:
  - name: Matheus Hoffmann
    orcid: 0009-0009-1056-7661
    affiliation: Escola Politécnica, Universidade Federal do Rio de Janeiro, Brazil
  - name: Pedro Veras Guimarães, PhD
    orcid: 0000-0002-1686-4722
    affiliation: Co-advisor of the first author. Universidade Federal de Santa Catarina, Brazil
  - name: Pedro Cruz, D.Sc.
    orcid: 0000-0002-2019-133X
    affiliation: Advisor of the first author. Universidade Federal do Rio de Janeiro, Brazil
date: "23 December 2026"
version: "v11 (preprint, not peer reviewed)"
abstract: |
  We compared two WAVEWATCH III configurations on the same workstation. Each simulated
  one hour on a global 0.25° grid. MetOcean 7.14 used 32 OpenMP threads on an Intel Core
  i9-14900. Kokkos Hybrid used eight host threads and one NVIDIA RTX 4090. We subtracted
  recorded cooling pauses from each run. The median of three runs fell from 1,845.114 s
  to 98.772 s, a speedup of 18.68×. All six native significant wave height files had the
  same SHA-256 digest. This comparison covers one wind cycle and one output field. Full
  WW3 regression testing remains pending.
keywords:
  - WAVEWATCH III
  - bit-for-bit reproducibility
  - Kokkos
  - wave forecasting
  - GPU porting
  - significant wave height
lang: en-US
papersize: a4
fontsize: 11pt
geometry:
  - top=14mm
  - bottom=17mm
  - left=18mm
  - right=18mm
link-citations: true
header-includes: |
  ```{=latex}
  \AtBeginEnvironment{longtable}{\small}
  \newfontfamily\markfont{DejaVuSans.ttf}
  \catcode`\⚠=\active
  \protected\def⚠{{\markfont\char"26A0\relax}}
  ```
colorlinks: true
---

# Global forecast

How much faster can the hybrid solver produce the same wave height file?
We used the [global case in ww3-gpu v1.0.1](https://doi.org/10.5281/zenodo.25580465).
The grid contains 562,519 sea points. Each point has 50 frequencies and 36 directions.
The Global Forecast System supplied the wind.

Kokkos Hybrid partitions the XYP3 propagation work by row.
The workspace limits were 8,192 MiB for propagation and 1,024 MiB for source terms.
The two configurations differ in software and hardware.
The ratio measures their combined effect.

## Time to produce the output

The timer includes startup and native output. The CPU runs paused for cooling.
The hybrid runs had no recorded pauses. The table gives medians in seconds (v).

| Configuration | With pauses | Without pauses |
|:--------------|------------:|---------------:|
| MetOcean 7.14 OpenMP | 1,850.325 | 1,845.114 |
| Kokkos Hybrid | 98.772 | 98.772 |
| Speedup | 18.73× | 18.68× |

The adjusted time still includes input and output. It does not measure GPU kernel time alone.

## Scope

The recorded hashes agree for the wind, the namelist and the native wave height file (v).
File agreement does not establish forecast accuracy against observations.
Other fields, restart files and longer global forecasts remain unverified ⚠.
Three trials per configuration give little information about timing variability.

The [earlier regional study](https://aixiv.online/abs/2611.01104v10)
compared standalone CUDA with MetOcean over 12 hours (11.41×).
The grid, solver and duration differ. The two ratios cannot measure progress between releases.

\newpage

# Check the result

## Individual measurements

The [trial records](https://github.com/h0ffmann/ww3-gpu/blob/v1.0.1/notebooks/profiling/global-heavy.tsv)
give wall time and cooling time in seconds. Subtract the pause in each row before you find the median.

| Configuration | Run | Wall (s) | Pause (s) | Adjusted (s) |
|:--------------|----:|---------:|----------:|-------------:|
| MetOcean | 1 | 1,880.539 | 6.255 | 1,874.284 |
| MetOcean | 2 | 1,847.541 | 5.212 | 1,842.329 |
| MetOcean | 3 | 1,850.325 | 5.211 | 1,845.114 |
| Hybrid | 1 | 98.772 | 0 | 98.772 |
| Hybrid | 2 | 100.147 | 0 | 100.147 |
| Hybrid | 3 | 97.979 | 0 | 97.979 |

Divide the MetOcean median by the hybrid median for each timing definition.

$$
S_{\mathrm{adjusted}} = \frac{1845.114}{98.772} \approx 18.68\times
\qquad
S_{\mathrm{wall}} = \frac{1850.325}{98.772} \approx 18.73\times
$$

## Reproduce the calculation

Run this Python code from the root of the extracted v1.0.1 archive.
It checks the recorded hashes and prints both ratios. It does not rerun the solver.

```{.python}
import csv
from statistics import median

with open("notebooks/profiling/global-heavy.tsv") as f:
    rows = list(csv.DictReader(f, delimiter="\t"))
for key in ("wind_sha256", "namelist_sha256", "grid_sha256"):
    assert len({r[key] for r in rows}) == 1 and len(rows[0][key]) == 64

def time(name, adjusted):
    runs = [r for r in rows if r["runtime"] == name]
    assert sorted(r["trial"] for r in runs) == ["1", "2", "3"]
    return median(float(r["wall_s"]) - adjusted * float(r["cooling_s"])
                  for r in runs)

for flag in (True, False):
    print(round(time("MetOcean 7.14 OpenMP", flag) /
                time("Kokkos Hybrid", flag), 2))
```

**AI assistance.** Coding agents helped develop the port. Codex revised this paper and
checked the arithmetic against the archived records.
