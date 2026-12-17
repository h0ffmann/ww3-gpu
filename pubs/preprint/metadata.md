---
title: "Wave models on GPUs"
subtitle: "WAVEWATCH III forecast timings and the component cost of adding an RTX 4090"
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
date: "17 December 2026"
version: "revision draft (preprint, not peer reviewed)"
abstract: |
  For a 24-hour member at 10 m/s, adding the RTX 4090 reduced median Kokkos wall time from 31.180 s on CPU to 5.560 s. At equal utilization, modeled component capital per unit throughput fell by 42.0%.
  We measure GPU acceleration of WAVEWATCH III spectral wave forecasts.
  For the original 24-hour member at 8 m/s on a 241 × 41 grid at 0.25°, median
  `ww3_shel` wall time over three runs was 6.020 s with resident Kokkos
  CUDA on one NVIDIA GeForce RTX 4090 and 75.020 s with NOAA Fortran
  using 32 OpenMP threads on an Intel Core i9-14900, a 12.46× speedup (v).
  The builds agreed on all common numeric fields for this member.
  The full five-member timing comparison and strict matrix regression test
  are pending ⚠. The work was co-advised at LabECO, UFSC.
  [Benchmark commands, raw timings and output agreement](https://github.com/h0ffmann/ww3-gpu/blob/main/docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md).
keywords:
  - WAVEWATCH III
  - bit-for-bit reproducibility
  - Kokkos
  - wave forecasting
  - GPU porting
  - coding agents
lang: en-US
papersize: a4
fontsize: 10pt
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
