# Results

## One simulated hour

<!-- include: table -->

: Individual global runs on the i9-14900 workstation (v). The RTX 4090 runs have no recorded cooling pause. Reproduce with `just publications-evidence` from the release trial records. Regtest pending ⚠.

![Open circles show wall time. Filled points show time after subtracting cooling pauses. Dashed lines mark adjusted medians. The two ordinate scales differ to show variation within each configuration.](build/publications/trials.pdf){width=150mm}

The median reference time decreases from 1,850.325 to 1,845.114 s after pause subtraction. The Hybrid median remains 98.772 s. Thus $R_A=18.68$ and $R_W=18.73$ (v). The difference between the two ratios is small relative to the gap between configurations. This result concerns the observed sets of three runs. Their range is more informative here than an inferred population confidence interval.

The original logs provide a useful check on the location of the gain. Median initialization took 2.79 s for MetOcean and 2.96 s for Hybrid (v). Hybrid spent slightly longer in initialization. The difference of 1,746.342 s between adjusted medians must therefore arise predominantly elsewhere. Subtracting independently calculated medians would not yield an exact phase budget. The initialization comparison is sufficient to reject a startup-only explanation.

All six native files contain 6,404,174 bytes and compare equal (v). The audit records the digests in `raw.tsv`. This is stronger evidence than similar maps or rounded summary statistics. It says nothing about unrequested diagnostic fields. The cold start also limits what the test can tell us about wave energy carried across a restart.

## Independent regional evidence

The regional series uses a 120 by 80 grid. For a twelve-hour integration the archived MetOcean median is 19.96 s. The Kokkos OpenMP and Hybrid medians are 8.38 and 1.73 s respectively (v, `gfs-timing.tsv` and `metocean714.tsv`). These records suggest two useful comparisons, between host implementations and between execution spaces. They cannot supply the missing global CPU-only point.

A common mistake would be to transfer the regional CPU ratio to the global grid and assign the residual to CUDA. The number of wet points, working set, time horizon and balance between startup and time stepping all change. Even identical ratios on both grids would not identify a mechanism without a controlled comparison.

# Where the time goes

## Direct evidence from the one-hour runs

The three original Hybrid solver logs contain phase timers. Source integration took 68.585, 69.539 and 68.191 s. Spatial propagation took 16.555, 16.898 and 16.492 s. Spectral propagation took 9.704, 9.821 and 9.362 s (v). Each run made three source calls, two spatial calls and four spectral calls. The logs count 1,687,557 source spectra, exactly three times the number of sea points.

The resident field crossed from host to device once per run. The spectrum counters record zero full copies in the reverse direction. The field output counter reports 2,250,076 bytes returned to the host. That payload equals one four-byte value for each sea point. The dense spectrum is 1,800 times as large. This ratio describes the payload of two different operations. It cannot be interpreted as a speedup or as a count of all traffic on the bus.

These observations establish that residence and batched execution were active during the measured interval. The logs also contain a warning about an unset OpenMP binding variable. They do not establish the effective affinity of the reference. The archived Hybrid interval includes the active counters. A new study should measure their overhead against a run with instrumentation disabled.

## Evidence from the tuning sequence

The archived workspace investigation starts with two trials at the same solver revision, `be2ead5`. Raising the propagation and source caps together from 1,024 and 512 MiB to 4,096 and 1,024 MiB increased peak solver memory from 6,786 to 11,670 MiB. The observed interval fell from 759.775 to 257.586 s (v, `marola-rtx4090.tsv`). This is one observation per setting. The two simultaneous changes prevent attribution to a particular workspace.

The subsequent investigation changed team size, memory limits and the source revision. The row-partitioned trial took 97.745 s. Its output digest matches the four other one-hour tuning records. The tuning series has a different output digest from the six final trials. It provides evidence about the search for a schedule. It cannot be spliced into the final experiment as additional repetitions.

This sequence supports a plausible explanation for a large improvement. Batching exposes work across spectra and reduces repeated dispatch. Row ownership exposes parallelism inside propagation without letting independent workers race on an accumulated value. Device residence avoids repeated transport of the complete field. Only a matched series with independent controls can determine the contribution of each mechanism.

## A longer execution profile

A separate run at `d59effa` advanced from forecast hour 6 to hour 168. It used the same nominal spectral dimensions and an RTX 4090. The instrumented process took 5,664.971 s. Dividing inclusive timers by process time assigns 47.47% to spatial propagation, 27.49% to spectral propagation and 24.21% to source integration (v). These are observations from one replay. Another CPU job shared the host during part of it.

![Inclusive stage times as percentages of process time (v). The short series divides each stage median by the median process time. The longer series is one replay with different forcing and output cadence.](build/publications/profile.pdf){width=150mm}

The ordering reverses between the two cases. Sources occupy about 69% of the one-hour interval. In the longer replay, spatial propagation is the largest measured stage. The source integrator may take different amounts of work as the spectrum evolves. No per-point iteration history is available to test that explanation. Forcing, start state, sampling and host contention also differ. Horizon alone cannot be assigned the effect.

Spatial propagation is the largest remaining target in that trace. For example, if its time alone could be halved and the other work remained fixed, the resulting speedup relative to this Hybrid run would be approximately

$$
[1-0.4747+(0.4747/2)]^{-1}=1.31 .
$$

This is a conditional estimate. It does not measure a new implementation. The profile records transfers and kernels inside the inclusive calls. Adding them to their parent timers would count the same interval twice. Likewise, a high fraction of time in spatial propagation after acceleration says nothing by itself about the fraction saved there relative to Fortran.

# Discussion

## Interpreting the comparison

The result is compatible with an implementation that gains performance through several changes at once. On a large grid the simultaneous availability of many sea points supports concurrent source evaluations. During propagation, ownership constrains the update order at a destination while freeing other destinations to proceed. The larger workspace gives the scheduler more work per dispatch. A short host initialization leaves most of the measured interval available for these changes to matter.

There are competing explanations. The reference may suffer from a poor thread placement or an unfavourable thread count on a heterogeneous CPU. Compiler choices, differing model definitions and memory pressure can change the denominator. The three trials do not explore those alternatives. We therefore report the ratio against the stated configuration and leave the fastest attainable CPU reference open.

The next controlled study should interleave uninstrumented reference and Hybrid repetitions, fixing affinity and recording CPU clocks. It should include a CPU-only Kokkos build, hold one workspace constant while varying the other and compare row ownership at the same team size. A separate trace should measure launch count, transferred bytes and inclusive phase time. If a change alters the output, the numerical difference must be explained before using its time.

## Verification and operational limits

A same-executable check fixes the inputs, build, rank and thread settings and varies the routine selection. WW3's `test.comp` identifies differing files. A second Fortran execution tests whether the reference itself reproduces them. A tolerance check measures the size of a deviation. It cannot establish byte equality. Earlier regression records belong to the revisions on which they ran. The complete matrix for the measured scheduling path remains outstanding ⚠.

For a forecast centre the next tests should include warm restarts, multiple wind cycles, shallow coastal cells and conditions with appreciable incoming swell. A wave-height product alone cannot assess directional fidelity. A useful evaluation would include spectra, directional moments, periods and restart continuity. Comparison with observations addresses a separate physical question that cannot be answered by agreement between programs.

# Conclusions

The archived global comparison reduced the median process interval for one simulated hour from about half an hour to under two minutes. The pause-adjusted ratio was 18.68, and the six native height files agree byte for byte. The result applies to the stated machine, forcing, cold start and output request. The original records exclude faster initialization as the explanation. A separate long replay directs optimization effort toward spatial propagation.

The priority for replication is to reconcile the two model definitions and measure the same schedule with controlled alternatives. Multi-GPU decomposition would then warrant a separate study of halo traffic, synchronization and arithmetic order. Extrapolation from a single accelerator would conceal precisely those costs.

# Research record {.unnumbered}

**Availability.** Release 1.0.1 [@archive] supplies the trial data. Its catalogue title refers to a different 24-hour benchmark. The one-hour comparison uses only the six rows in `global-heavy.tsv`. Run `just publications-evidence` in the full publication checkout. The [repository](https://github.com/h0ffmann/ww3-gpu) contains the scheduling implementation and investigation logs. The original binary directories used for the additional audit are local. The accompanying manifest permits comparison against independently supplied files.

**Contributions and disclosure.** The earlier report credits Matheus Hoffmann with directing the work under the supervision of Pedro Cruz and Pedro Veras Guimarães [@aixiv]. Coding agents assisted with implementation and analysis. Codex drafted this manuscript and prepared the additional file audit. The proposed author list follows that report. Author approval, funding and competing-interest declarations remain to be confirmed before submission.

**Acknowledgements.** The work builds on the WW3, MetOcean and Kokkos implementations and their documented interfaces.
