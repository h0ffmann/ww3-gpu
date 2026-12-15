# Python interface for prebuilt WW3-GPU

The Python extension will call the existing WW3-GPU runner with an explicit
binary prefix (v, `scripts/ww3-gpu.sh`, prebuilt branch). It will expose named
cases and case directories, leave model validation to the runner, and preserve
its process status. This change targets access from Python. It has no model
profile row and changes no model arithmetic.

Build a wheel and source distribution locally. Test the wheel with a stand-in
runner, then exercise a failure path of the actual runner with no model
binaries. Compare the CUDA runtime image's file list with the runner's inputs.
A successful Linux CUDA run from Python remains a separate validation step
(⚠). WW3 regression tests remain in the validation phase under ADR-0016.
