---
title: "Accelerating WAVEWATCH III with Kokkos"
subtitle: "A hybrid CPU–GPU implementation for global spectral wave forecasting"
author:
  - Matheus Hoffmann (UFRJ)
  - Pedro Veras Guimarães (UFSC)
  - Pedro Cruz (UFRJ)
date: "Research manuscript · 27 December 2026"
lang: en-US
papersize: a4
geometry: margin=30mm
fontsize: 11pt
linestretch: 1.18
mainfont: TeX Gyre Pagella
monofont: Latin Modern Mono
colorlinks: true
linkcolor: teal
urlcolor: teal
citecolor: teal
reference-section-title: References
abstract: |
  A spectral wave forecast repeatedly transforms an array whose spatial and spectral dimensions compete for memory bandwidth. We examine a port of WAVEWATCH III that retains the Fortran driver and schedules propagation and source integration through Kokkos. On a quarter-degree global grid, a one-hour run took a median of 98.772 s with an RTX 4090 and eight host threads. MetOcean 7.14 on 32 OpenMP threads took 1,850.325 s on the same workstation. Removing recorded cooling pauses from each trial gives a ratio of 18.68. Including them gives 18.73. We compared all six native significant wave height files directly. Their bytes agree. The builds used distinct model definition binaries. Source integration led the short runs. Spatial propagation led a separate 162-hour replay. We explain how destination ownership preserves addition order while exposing parallel work. The measurements establish a configuration comparison for a cold start. They leave the individual contribution of each optimization and full regression parity open.
---

**Keywords** · WAVEWATCH III, spectral waves, Kokkos, CUDA, numerical reproducibility

**Evidence key.** (v) denotes a checked record. ⚠ marks an open question. All speed comparisons carry the qualification *regtest pending ⚠*.
