# Python package release notes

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
