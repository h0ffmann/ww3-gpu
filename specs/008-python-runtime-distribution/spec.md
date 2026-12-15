# Python runtime distribution

## User scenarios

A notebook user with a compatible prebuilt runtime calls
`ww3_gpu.run(runtime, case="smoke", gpu=True, kokkos="resident")`. The
wrapper uses the existing runner, honours its exit status and exposes
captured output when requested.

A researcher with a custom case supplies its directory, optional forcing
paths and an output root. Each path remains a single argument. Setting the
output root affects only the child process.

A researcher who needs a runner option outside the typed case interface
uses `run_cli(runtime, args)`. Source mode is selected explicitly.

## Requirements

- Default to a prebuilt binary prefix and retain the runner's validation
  and supervision behavior.
- Preserve argument boundaries, subprocess errors and the runner's status.
- Build the binding without CUDA and distribute the model runtime
  separately with its execution dependencies and build provenance.
- Validate packaging on hosted Linux using fixture executables.
- Require distinct verification of a native bundle for each supported
  hosted GPU target.

## Acceptance

The invocation tests exercise named and custom cases, command forwarding,
error handling and help. The archive fixture verifies a relocated bundle
and rejects incompatible or incomplete trees. [WFIP-0008](../../docs/WFIPs/WFIP-0008-python-runtime-distribution.md)
tracks these outcomes and the remaining native validation.
