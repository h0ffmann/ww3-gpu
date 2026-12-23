# WW3-GPU changelog

## 1.0.0 → 1.0.1 (unreleased)

Kokkos Hybrid now distributes XYP3 averaging across disjoint destination
rows on eligible large GPU grids. The Fortran arithmetic is unchanged.
The Python guide includes memory sizing and device selection examples.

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
[Raw timings and SHA-256 hashes](notebooks/profiling/marola-rtx4090.tsv).

[Earlier releases](RELEASES.md)
