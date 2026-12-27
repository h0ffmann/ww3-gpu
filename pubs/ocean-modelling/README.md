# Accelerating WAVEWATCH III with Kokkos

[Read the English manuscript](paper.pdf) · [Evidence and build](../shared/README.md) · [Replication design](../shared/replication.md)

Run `just ocean-modelling`. The chapter sources are the editable manuscript. The generated TeX uses a review layout. Verify the [journal instructions](https://www.sciencedirect.com/journal/ocean-modelling/publish/guide-for-authors) before submission. Confirm the author list, funding and conflicts. Full regression and matched profiling remain open ⚠.

[![Hybrid forecast](../../docs/archify/forecast-path.png)](https://h0ffmann.github.io/ww3-gpu/figures/forecast-path/)

Read clockwise from the host. The device advances the spectrum. A forecast product returns to the output path. Only selected dependencies appear.
