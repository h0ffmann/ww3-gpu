# Python package release notes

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
