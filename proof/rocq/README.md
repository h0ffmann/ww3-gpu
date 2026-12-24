# Standalone CUDA calm-start guard

`check_calm_columns` is a first verification target because each active
thread reads one spectrum column and writes one check word. Its data
operations are a bit reinterpretation and integer OR. The result therefore
distinguishes positive zero from negative zero without modeling floating-point
rounding.

## Source correspondence

(v) The model follows these statements at the recorded source revisions.

| Source | Rocq model |
| --- | --- |
| [CUDA kernel, lines 339–347](https://github.com/h0ffmann/ww3-gpu/blob/f3c590530258be2bba7dd4bca253f2f2503a93fb/kokkos/cuda/ww3_cuda.cu#L339-L347) skips points at or beyond `nsea` and reads `(point + 1) * nspec + bin`. | `bin_address` uses that offset. `active_bin_in_allocation` puts every modeled read after the reserved column and inside the allocation. |
| The kernel initializes `bits` to zero, reinterprets each float with `__float_as_uint`, and ORs its bits into the accumulator. | `word` gives the reinterpreted bits at each offset. `scan` follows the loop's order and `column_bits` gives its final accumulator. |
| [Allocation, lines 658–662](https://github.com/h0ffmann/ww3-gpu/blob/f3c590530258be2bba7dd4bca253f2f2503a93fb/kokkos/cuda/ww3_cuda.cu#L658-L662) reserves the extra column. [Launch and host check, lines 795–808](https://github.com/h0ffmann/ww3-gpu/blob/f3c590530258be2bba7dd4bca253f2f2503a93fb/kokkos/cuda/ww3_cuda.cu#L795-L808) launch 128 threads per block and reject any nonzero check word. | `active_point_has_thread` gives a block and lane for each active point. `initial_guard_iff_positive_zero` proves that every check word is zero if and only if every active bin word is zero. |
| [Fortran calm start, lines 1180–1185](https://github.com/h0ffmann/WW3/blob/cd057c92bee0775f176203b4edec5b35be400f58/model/src/w3initmd.F90#L1180-L1185) assigns `VA(:,:) = 0.` when `RSTYPE = 4`. [CUDA initialization, line 710](https://github.com/h0ffmann/ww3-gpu/blob/f3c590530258be2bba7dd4bca253f2f2503a93fb/kokkos/cuda/ww3_cuda.cu#L710) fills the spectrum allocation with zero bytes. | For binary32, the all-zero word represents positive zero. The theorem checks this representation over the active columns. |

The proof applies to a manual model of the source. It assumes the allocation
and launch succeed, the host reads the completed check words, and the
integer operations for the launch and addresses fit their CUDA types.
The proof uses natural numbers for those operations. Compiled CUDA
execution and output-frame parity remain unchecked here ⚠.

## Reproduce

Install Rocq with its standard library. From the repository root, run:

```sh
rocq compile proof/rocq/CalmColumns.v
```

(v) Rocq 9.3.0 with standard library 9.2.0 compiled the file. Each of the
three printed results reads `Closed under the global context`. The
theorems require no admitted lemmas or additional axioms.
