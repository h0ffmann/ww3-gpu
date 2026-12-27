# Software architecture

## An incremental port

The Fortran program retains control of the forecast. A switch selects a routine through a C-compatible interface. The interface must preserve the array extents, the meaning of lower bounds and the precision used at the call site. Matching a C++ type is only part of the contract. A shifted sea-point index can still select a valid memory address and silently return the wrong spectrum.

The three Hybrid logs identify a resident execution path. The reported selections include source integration (SRCE), spatial propagation (XYP3), spectral propagation (KTP3) and field output (OUTG). A switch for a standalone source term can be off while the enabled source integrator evaluates that term internally. Counting switches therefore gives neither the fraction of floating-point operations accelerated nor the fraction of elapsed time saved.

![Selected dependencies in the Hybrid forecast. The host starts the calculation. Propagation and source integration use the resident spectrum. The output stage reads the requested field. The drawing omits subcycling.](docs/archify/forecast-path.pdf){width=150mm}

## The cost of moving a spectrum

The global case has 562,519 sea points and $50\times36$ spectral components per point. At four bytes per component, one dense field would occupy

$$
562519\times50\times36\times4=4,050,136,800\ \mathrm{bytes}.
$$

This is a storage estimate for the active components. It excludes halos, padding, indices and temporary arrays. A complete round trip of that payload would move more than eight billion bytes. A succession of individually fast kernels could therefore spend much of the forecast transferring arrays.

The resident design associates the spectrum with device storage across calls. A host operation that changes a subset must make that subset visible to the next device reader. A host consumer must first acquire the values it needs. A diagnostic can poison stale host entries so that a missing synchronization becomes visible when an output uses them. That diagnostic belongs in verification runs. Its work would contaminate a throughput measurement.

The source integrator works in batches. Larger batches may reduce the number of launches and amortize preparation. Their temporary storage competes with the resident state. A memory cap limits a particular workspace, while process memory includes other allocations. Neither cap is a measurement of total device memory.

# Parallel scheduling under an arithmetic constraint

## Ownership of destinations

Consider several source cells that contribute to one destination. A parallel traversal over the sources can issue concurrent updates. An atomic addition protects the individual update but generally leaves its ordering dependent on scheduling. With floating-point arithmetic, changing that order can change the answer.

The implementation at revision `d59effa` assigns each destination to a single stripe. For a destination slot $j$ and row count $n_y$, the owner is determined from $1+(j\bmod n_y)$. Each worker traverses the relevant source sequence in its original order and retains updates to destinations it owns. A halo covers sources near the boundary of the stripe. Coastal redirects make this detail important. A source can contribute outside its own row.

The key property is local. For any fixed destination, the subsequence of writes must be identical to the serial subsequence, including overwrites. Work on independent destinations can proceed concurrently. A proof of this property would still require coverage of exceptional branches and boundary conditions. The implementation can be inspected in `prop_xyp3.hpp`, lines 389–471 at the study snapshot (v). The output comparison tests one consequence of this design.

## Compiler transformations

In the discrete interaction approximation, the initialisation of tables provided a counterexample to a simple source-level check. In the historical WW3 reference at `6d1bcdfe`, see `model/src/w3snl1md.F90`, lines 741 and 750. One expansion of $x^{11}$ ends with $x^3x^8$. The optimized expansion ends with $x^5x^6$. Each intermediate multiplication rounds, so the two sequences need not agree.

A recorded sweep found 643,427 differing results among one million single-precision inputs (v, investigation of 14 October 2026). The choice that matched the debug build failed against the optimized executable. The translation followed the optimized sequence. Disabling contraction with `-ffp-contract=off` and `--fmad=false` prevents one additional source of differences. It cannot guarantee agreement between transcendental libraries.

# Experimental design

## Workload and instruments

The archived comparison advances a calm initial state by one simulated hour on a global 0.25° grid with prescribed winds. The run logs identify no imposed currents, water levels or ice fields. This is a short integration. It does not sample a mature swell field or the cost of a warm restart. The inputs were prepared before the clock started. The clock stopped after production of the native grid file. No map rendering or NetCDF export enters the ratio.

The workstation used an Intel Core i9-14900 and an NVIDIA GeForce RTX 4090. The MetOcean 7.14 reference used 32 OpenMP threads. Hybrid used eight host threads and the GPU, with 8,192 MiB for propagation workspaces and 1,024 MiB for source workspaces. These settings describe the archived experiment [@aixiv]. Thread count, software and hardware path vary together.

Let $W_{ri}$ denote process time and $P_{ri}$ the recorded cooling pause for configuration $r$ and repetition $i$. We compute $A_{ri}=W_{ri}-P_{ri}$ before taking the median. For each timing definition $T$, the reported ratio is

$$
R_T=\frac{\operatorname{median}_i T_{\mathrm{MetOcean},i}}
{\operatorname{median}_i T_{\mathrm{Hybrid},i}} .
$$

The controller paused CPU work at 90 °C and resumed it at 75 °C. Removing recorded pauses leaves any frequency changes due to thermal conditions in the measurement. The elapsed time remains relevant to an operator. The adjusted time addresses a narrower scheduling question. Neither quantity measures GPU kernel time.

## Audit of the original files

We read the start and finish records for Hybrid and the partition timing records for MetOcean. The six wall times agree with the archived table to the reported millisecond (v). For each run we computed SHA-256 digests of the wind, namelist, model definition and native output. We also compared the output bytes directly. These checks use the original files retained on the workstation, independently of the digest comparison in the earlier manuscript.

The column called `grid_sha256` in the trial table identifies the **output**. The model definition is a separate file. Each configuration used an internally consistent definition, but the two definitions differ in bytes. The log reports the same grid name and start conditions. The semantic significance of the binary differences is unresolved ⚠. A controlled replication should decode both definitions with the corresponding readers and compare the geometry, masks, spectral coordinates, switches and tables before attributing the full ratio to code changes.
