# 1.0.1 preparation and follow-up

## Verified

- [x] Preserve 32 threads for the MetOcean 7.14 reference.
- [x] Complete three optimized Hybrid global 0.25° trials with the full 50 × 36 spectrum.
- [x] Match all three Hybrid native wave-height outputs byte for byte with MetOcean.
- [x] Complete the seven-day global replay and validate all 24 exported maps.
- [x] Record propagation, source integration, transfer and export timings.
- [x] Document configurable memory caps and GPU architecture selection.

## Release gates

- [x] Finish three valid heavy MetOcean timings and publish compute-only and total wall medians.
- [x] Verify all six raw files against the same reference and label both comparison images.
- [ ] Refresh the website source pin and run its four-language build.
- [ ] Complete CI on the final commits of the solver and website PRs.
- [ ] Merge reviewed changes before tagging and publishing 1.0.1.

## Follow-up

- [ ] Profile XYP3 and KTP3 on the seven-day workload, preserving accumulation order.
- [ ] Measure three full seven-day cycles, including fresh GFS download, preparation, publication and MLflow logging.
- [ ] Run the remaining WW3 regression matrix for the changed scheduling path.
- [ ] Refresh the 100 historical-window series under the final native binaries.
- [ ] Validate H100 and A100 examples on their actual hardware.

The CPU controller records cooling separately. Speedup uses compute-only medians;
wall time remains the basis for operational capacity. Do not infer forecast skill
from numerical equality or from runtime tests.
