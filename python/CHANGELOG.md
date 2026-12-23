# Python package release notes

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

![Heavy compute comparison](../docs/media/global-heavy.png)
![Total wall time](../docs/media/global-heavy-times.png)
![Compute time excluding cooling](../docs/media/global-heavy-compute.png)

[Raw measurements](../notebooks/profiling/global-heavy.tsv) · [Release backlog](../docs/RELEASE_1_0_1_BACKLOG.md)


## 1.0.0 → 1.0.1 (unreleased)

Kokkos Hybrid now distributes XYP3 averaging across disjoint destination
rows on eligible large GPU grids. The Fortran arithmetic is unchanged.
The Python guide includes memory sizing and device selection examples.

The native global seven-day replay took **5,664.971 s** on one RTX 4090
with the full spectrum and 16,820 MiB peak solver VRAM. Conversion and map
export added 21.747 s. The 24 exported frames passed the map checks.

For a separate 12-hour regional case, 32-thread MetOcean 7.14 OpenMP took
19.280 s versus 8.189 s with resized Kokkos OpenMP (**2.35×**, three-run
medians). All nine output files matched, including the default Kokkos control.

### RTX 4090 propagation batch sizes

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
[Raw timings and SHA-256 hashes](../notebooks/profiling/marola-rtx4090.tsv).

## 1.0.0

- Publish the stable Python runner with Kokkos OpenMP, Kokkos Hybrid and standalone CUDA runtime selection.
- Keep the significant wave height replay and its limits with the [release validation record](../docs/WW3_FULL_MODEL_TIMING_202612.md).

## 1.0.0-rc1

- Select Kokkos OpenMP, Kokkos Hybrid or standalone CUDA for prebuilt runs.
- Resolve the installed Python version `1.0.0rc1` to Git tag `v1.0.0-rc1`.

## 0.3.1

- Add `WaveRunner` with typed forecast cases, model runtimes, Kokkos presets
  and benchmark selections.
- Fetch a release or main directly from Python and expose the checkout commit.
- Fetch the latest available ECMWF IFS wind cycle or use it directly in a custom forecast.
- Add a CUDA device probe and quarter-degree benchmark runtime selection.
- Document single-runtime and composite forecasts for 24 hours and seven days.
- Add the public PyPI project to the Zenodo release metadata.

## 0.3.0

Public distribution of the Python runner with a Linux x86-64 wheel, an
Apple Silicon macOS wheel and a source archive.

## 0.2.5

Initial Python binding for the WW3-GPU runner. `ww3_gpu.run()` exposes
named cases, custom case directories, backend selection and output
controls. `ww3_gpu.run_cli()` forwards the full runner interface.

A separately provisioned native WW3-GPU runtime supplies the model
executables and libraries. The Python CI job audits a Linux wheel and
tests the archive tooling with fixture executables. Hosted CUDA model
execution and a Colab-ready native bundle still require validation (⚠).
