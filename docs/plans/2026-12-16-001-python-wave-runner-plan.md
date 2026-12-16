# Python wave runner for 0.3.1

This change adds typed forecast and benchmark commands to the Python package.
It extends the source and prebuilt distribution described in
[WFIP-0008](../WFIPs/WFIP-0008-python-runtime-distribution.md).

1. Add `WaveRunner`, named cases, runtime choices, Kokkos presets and
   benchmark durations. Validate incompatible options before launching the
   existing shell runner. Preserve the package's original functions for
   existing callers.
2. Fetch a release tag or the tip of main into a new checkout. Keep the
   checkout and model build available for subsequent runs. Report its
   concrete commit.
3. Let the quarter-degree benchmark select individual runtimes and retain
   the existing composite defaults. Test dispatch and case preparation
   with fixture processes. Actual model and accelerator runs are pending ⚠.
4. Document source and prebuilt modes, add single and composite examples,
   update the package changelog and include the PyPI link in archive metadata.
