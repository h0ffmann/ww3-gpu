# Python package release notes

## 0.0.1

Initial Python binding for the WW3-GPU runner. `ww3_gpu.run()` exposes
named cases, custom case directories, backend selection and output
controls. `ww3_gpu.run_cli()` forwards the full runner interface.

A separately provisioned native WW3-GPU runtime supplies the model
executables and libraries. The Python CI job audits a Linux wheel and
tests the archive tooling with fixture executables. Hosted CUDA model
execution and a Colab-ready native bundle still require validation (⚠).
