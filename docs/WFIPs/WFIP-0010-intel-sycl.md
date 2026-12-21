# WFIP-0010: Run WAVEWATCH III on Intel GPUs with Kokkos SYCL

| | |
|---|---|
| **Status** | Accepted |
| **Author** | Matheus Hoffmann |
| **Created** | 2026-12-21 |
| **Deliverable** | D1,D6 |
| **Related** | [Resident spectrum](WFIP-0005-device-resident-step.md), [device math](WFIP-0006-device-libm-bits.md), [Python runtimes](WFIP-0008-python-runtime-distribution.md), [standalone CUDA](WFIP-0009-native-cuda-full-case.md) |
| **Effort** | L: compiler and runtime packaging, device math, and exact replay |
| **Gain** | science: measure whether the Intel device accelerates the same forecast |
| **Effort vs Gain** | do next: compile and confirm Intel device execution before expanding the port |
| **Depends on** | Intel graphics compute runtime, SYCL compiler, and a SYCL-enabled Kokkos build |
| **Blocked by** | none |
| **Risk** | Device arithmetic may differ from the Fortran control even when Kokkos compiles. |

### Readiness

| | |
|---|---|
| **Manually reviewed** | no |
| **Written by** | Matheus Hoffmann, with an agent |
| **Tasks** | none needed: §7 orders the implementation and verification |
| **Tests** | existing WW3 strict comparisons and device-math diagnostics in the validation phase |
| **Spec-kit** | none |
| **Issues** | Not filed. Implementation approved by Matheus Hoffmann on 2026-12-21. |

## 1. Summary

Add an opt-in Kokkos SYCL backend for the Fortran-driven WW3 executable.
Use the lab's Intel UHD Graphics 770 as the first device. Measure wall
time against Kokkos OpenMP after establishing identical output.

## 2. Motivation

(v) On the lab host, `lspci -nnk -s 00:02.0` identified Intel UHD Graphics
770 on the Linux `i915` driver. The Intel render node was accessible.
The shell did not contain `sycl-ls` or `icpx` when checked on 2026-12-21.
The checked-in [presets](../../kokkos/CMakePresets.json) target Serial,
OpenMP and CUDA. The Python [device probe](../../python/package/ww3_gpu/_runner.py)
calls `nvidia-smi`.

## 3. What changes for the reader

| Invocation | Intended result |
|---|---|
| `just run --ww3-gpu --sycl full` | Run the Fortran driver with selected kernels on the Intel SYCL device. Print the backend and device in the log. |
| Same command without an available SYCL GPU | Fail with actionable build or device information before forecasting. |
| Existing OpenMP and CUDA invocations | Continue using their current binaries and selectors. |

## 4. Sources and dependencies reviewed

- (v) [Kokkos configuration](https://kokkos.org/kokkos-core-wiki/get-started/configuration-guide.html#device-backends),
  read 2026-12-21, lists `Kokkos_ENABLE_SYCL` for Intel GPUs.
- (v) [Intel oneAPI device discovery](https://www.intel.com/content/www/us/en/docs/distribution-for-gdb/user-guide/2026-0/intel-distribution-for-gdb-faq.html),
  read 2026-12-21, shows the UHD Graphics 770 enumerated through Level Zero.
- (v) [NVIDIA CUDA requirements](https://docs.nvidia.com/cuda/cuda-installation-guide-linux/#verify-you-have-a-cuda-capable-gpu),
  read 2026-12-21, require a supported NVIDIA GPU for this CUDA stack.

## 5. Design

Pin a SYCL compiler, Intel compute runtime and matching Kokkos build.
Add a `sycl-release` preset and link the installed Kokkos target through
the existing C++/Fortran interface. Keep the Fortran driver and its
control path in the same executable. Add an explicit selection to
[the runner](../../scripts/ww3-gpu.sh) and use the SYCL runtime to log the
selected device. Wire Python runtime selection after the CLI path works.

Start with one device and one process. Review the CUDA-specific execution
space and pinned-memory branches in
[propagation](../../kokkos/src/fortran_iface/prop3_shim.cpp) and
[output](../../kokkos/src/fortran_iface/outg_shim.cpp). Use the portable
Kokkos path where it preserves data movement and ordering. Keep the
spectrum resident and transfer only the columns written or fields
requested by the host. The standalone [CUDA executable](../../kokkos/cuda/CMakeLists.txt)
is a separate port.

## 6. Parity and physics impact

Preserve the Fortran arithmetic, loop order and reduction order. Audit
device branches such as [SDS4](../../kokkos/src/ww_kokkos/st4_sds4.hpp) for
host math fallback and floating-point contraction. Check the Intel
device implementations against the reference libm bits using the device
math procedure in WFIP-0006. Use the same switches and inputs for the
Fortran and SYCL paths. When the owner calls validation, run the
strict WW3 matrix for the affected switches. A native file difference
outside the established harness exclusions fails the replay.

## 7. Verification plan and definition of done

- [x] Intel GPU enumerated under Level Zero with `sycl-ls`. The SYCL Kokkos library and tools built and installed with the `sycl-release` preset.
- [ ] `ONEAPI_DEVICE_SELECTOR=level_zero:gpu just run --ww3-gpu --sycl full` records the Intel GPU and executed kernels. Requesting a missing GPU fails before forecast startup.
- [ ] The same forecast with `WW_KOKKOS_VA_COUNT=1 WW_KOKKOS_VA_POISON=1` reports no whole-spectrum transfer per step and agrees with its Fortran control in the validation phase.
- [ ] In the owner-called validation phase, the SYCL jobs pass WW3 `test.comp` with the strict matrix setting. The build record includes compiler flags and device-math evidence.
- [ ] Three isolated forecast runs per backend report median seconds and runtime per forecast hour. Record the complete commands, hardware, inputs and exact comparison verdict.

## 8. Risks, limitations, and honest caveats

(v) The UHD Graphics 770 reports no native FP64. The existing
`ctest --test-dir kokkos/build/sycl-release -R '^intro_02$' --output-on-failure`
rejected FP64 on this device. Enabling Intel's development FP64 emulation
made the runtime report the aspect, then the same test failed with
Level Zero device loss. Keep source integration gated on FP64 and
validate that backend first on hardware with native FP64.

NetCDF and the Fortran compiler must link cleanly with the SYCL runtime.
The integrated GPU shares memory bandwidth with the Fortran host.
It may give little speedup even with exact output. Intel GPU speed and
parity remain unmeasured ⚠. MPI and the standalone solver need their
own design and evidence.

## 9. Alternatives considered

- Use OpenMP on the current host for a supported CPU forecast today.
- Port the standalone solver with SYCLomatic. Its explicit device
  allocation, kernel launches and math require a separate validation.
- Keep CUDA for NVIDIA workloads and use Kokkos SYCL for the first
  Intel offload path.

## 11. Open questions

- Which device should set the performance baseline? **Default:** use the
  lab's UHD Graphics 770 first. Add a discrete Intel GPU as a separate
  measured configuration when one is available.
- When should Python advertise SYCL? **Default:** after the CLI can
  select and report the Intel device and reject an unavailable device.

## Appendix

### Checked live

The compiler backend, device discovery and NVIDIA requirements above
were checked against upstream documentation on 2026-12-21.

### Not checked

Forecast parity, resident-spectrum transfers and wall time have yet to be
verified on an Intel GPU ⚠.
