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
version: "v5 (preprint, not peer reviewed)"
abstract: |
  We timed the single-grid WAVEWATCH III forecast program on an Intel Core i9-14900 with 32
  logical CPUs and an NVIDIA RTX 4090. For a 24-hour forecast on a 241 × 41 grid with 10 m/s
  wind, median wall time over three runs was 65.151 s for NOAA Fortran, 31.180 s for Kokkos
  OpenMP and 5.560 s for hybrid Kokkos CUDA. Adding the GPU to the Kokkos setup gave 5.61× the
  CPU throughput. Sampled job resident memory on the host peaked at 1,470.3 MiB for Kokkos CPU
  and 566.2 MiB for CUDA. With equal sustained utilization, an assumed 16 GB of host RAM in
  both configurations and a historical GPU price, modeled component capital per unit
  throughput fell by 42.0%. The earlier 12.46× and 73.9% estimates used NOAA Fortran and 8 m/s
  wind. For seven days, ten-run medians were 219.885 s for MetOcean Fortran and 25.085 s for
  hybrid CUDA (8.77×). Their native grid outputs differed, so we infer no equivalent-output
  savings for seven days. The same executable’s Fortran and CUDA grid files matched. Full
  regression testing remains pending. These estimates exclude other components and operating
  costs.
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
