# Controlled follow-up

The comparison is historical. Use the original i9-14900 and RTX 4090 if available. Keep the wind cycle, grid, spectrum, calm start, duration and native output fixed. Record the actual executable hashes, library versions, compiler flags, CPU placement, clocks and temperature log. Use a fresh output directory for each trial.

| Question | Controlled comparison | Observe |
|---|---|---|
| Reference sensitivity | MetOcean OpenMP with 1, 8, 16 and 32 threads | Median wall time, cooling and affinity |
| Host implementation | MetOcean and Kokkos OpenMP with matching thread placement | Inclusive phases and bytes |
| Device effect | Kokkos OpenMP and Hybrid with eight host threads | End-to-end solver interval |
| Propagation batches | 1024, 4096 and 8192 MiB with source cap 1024 MiB | Launches, memory peak and wall time |
| Source batches | 512 and 1024 MiB with propagation cap 8192 MiB | Source calls and transfers |
| Row scheduling | Single owner and ordered stripes at identical team size | XYP3 time, masks, output and arithmetic order |
| Scale | Cold start, warm restart and longer duration on the same grid | Startup, step time, output and restart equality |

These are proposed settings ⚠. Use only supported configurations. First compare the decoded definitions. Stop causal interpretation if those differ materially. Preserve all trials, including failures. Rotate configuration order between repetitions and retain the thermal controller. Use three uninstrumented trials per setting. Profile in separate executions and report the measured variation. Inspect transfer counters at host writes. Never force full copies for timing.

Use the owner-supervised procedure in AGENTS.md for runs that require it. The owner starts regression validation. Compare WW3 outputs with the established tools on the same revision before promoting a speed result. Report differences and missing coverage. Do not relax comparison settings.
