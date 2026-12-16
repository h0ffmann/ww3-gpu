---
title: "Direct, agent-assisted Fortran-to-Kokkos porting"
subtitle: "A commit-history case study of WAVEWATCH III, with FESOM2 as a methodological comparator"
author: "Working manuscript for Matheus Hoffmann and co-authors"
date: "Draft for author review · 15 December 2026"
documentclass: article
fontsize: 11pt
geometry: "a4paper,margin=24mm"
linestretch: 1.12
colorlinks: true
linkcolor: "blue!55!black"
urlcolor: "blue!55!black"
header-includes:
  - \usepackage{graphicx}
  - \usepackage{caption}
  - \setlength{\parindent}{0pt}
  - \setlength{\parskip}{7pt}
  - \setlength{\emergencystretch}{2em}
---

## Abstract {.unnumbered}

We reconstruct the development of a direct Fortran-to-C++/Kokkos port of selected WAVEWATCH III routines from public commits, decision records, validation reports and the documented work of multiple coding agents. The port preserves the existing model and exposes replacement kernels through a Fortran/C interoperability boundary. It retains the Fortran path as a reference inside the same executable. We compare this design with Koldunov and colleagues' FESOM2 ocean–sea-ice port, which used an intermediate C implementation to separate numerical translation from the introduction of parallelism.

The evidence shows two distinct transitions within the direct path: bringing a literal translation under the original caller, and changing where the wave spectrum lives so that useful GPU work persists between phases. Source translation, call-site wiring, runtime execution and regression evidence are measured separately. A documented quarter-degree 24-hour forecast member took a median of **6.020 s** with resident Kokkos CUDA on an NVIDIA RTX 4090 and **75.020 s** with NOAA Fortran on an Intel Core i9-14900 using 32 OpenMP threads, a **12.46×** ratio for this hardware pair. Common numeric fields agreed for that member. This comparison measures one executable phase and one case on the recorded workstation. It complements the separately pinned regressions.

The repository attributes work to Claude Code, Qwen Code, Codex and OpenCode with differing levels of evidence. These records support a history of handoffs and diagnostics. They do not establish a ranking of assistants or identify the causal effect of choosing a direct port. We conclude with an experiment to compare workflows under matched scope, inputs and acceptance criteria.

**Keywords:** WAVEWATCH III; Kokkos; numerical preservation; agent-assisted development; software archaeology; accelerator validation.

**Co-advising acknowledgement.** The work was co-advised at LabECO, UFSC. The manuscript and actor descriptions are prepared for author review. No new model runs were made for this reconstruction.

**Sources:** [Repository snapshot][snapshot], [24-hour measurement record][timing], [WAVEWATCH III GPU source-term study][ikuyajolu], and [FESOM2 preprint][fesom].

```{=latex}
\newpage
```

# Introduction: the question the history can answer

How does a team introduce GPU execution into a numerical model when its reference implementation also serves as an operational code base? A scientific port has at least three obligations: expose useful parallel work, preserve the model's intended arithmetic and produce evidence that can survive changes in tools and personnel. The development history of WW3-GPU makes these obligations visible because the Fortran source, the C++/Kokkos implementation, the selected executable path and the run verdict are tracked separately.

The work grew out of a wave-forecast setting in which the cost of a forecast cycle constrains the number of wind products and members that can be evaluated. The engineering objective therefore concerns time for a defined forecast workload. The evidence has several levels: small arithmetic checks, routine-level coverage in model regtests, direct end-to-end comparisons and timing of a declared executable phase. Each level has a different interpretation. Adding a parallel loop establishes capability in a build. A positive counter establishes use in a particular run. Agreement of model outputs supplies the numerical observation needed to interpret the time measurement.

This study builds on two porting studies (v). [Ikuyajolu et al. (2023)][ikuyajolu] identify the wave-action source terms in WAVEWATCH III as a GPU target and analyze the limit imposed by host-to-device transfers. That work frames our analysis of source-term offload and device residency. [Koldunov et al. (2026)][fesom] document the agent-assisted FESOM2 port from Fortran through C to C++/Kokkos. Their separation of numerical translation, parallelization and validation frames our comparison with a direct Fortran-to-Kokkos port.

This article asks how that chain was built. The first question is architectural: what does preservation of the Fortran caller buy when translation targets Kokkos directly? The second is historical: which changes turned a first GPU kernel into a useful resident execution path? The third is methodological: what can public artifacts tell us about multiple agents contributing to the same work?

The bounded answer is a reconstruction rather than a controlled comparison. A single repository traces its own choices over time, with recorded failures and successful replays. FESOM2 supplies a closely related comparison of how to factor validation. Differences in model geometry, model scope and solver structure make raw timings and code-size ratios poor indicators of a universal advantage. The reusable findings concern the location of the reference, the observability of dispatch, and the handoff of evidence from one task to the next.

Sources: [September port plan][plan], [project decision records][adr], [FESOM2 preprint][fesom].

```{=latex}
\newpage
```

# The methodological comparator: FESOM2

Koldunov and colleagues ported the configured core of FESOM2, an unstructured-mesh ocean–sea-ice model. Their Table 2 reports **73,991 Fortran lines** in the exercised core, **20,010 C lines** and **30,663 C++/Kokkos lines**. The counts cover different source representations of the chosen configuration. They should be read with the paper's exclusions for other components of the full distribution.

The first stage translated Fortran into a clean C reference. Its main scientific question was whether the simulated ocean agreed over long runs after crossing languages and compiler behavior. The second stage introduced Kokkos and could use the C reference as an executable twin under compatible conditions. In that stage exact output agreement on the deterministic CPU backend could localize defects introduced by parallelization. Their device validation separately accounted for changes caused by parallel execution.

This partition of uncertainty is directly useful for the present case. An intermediate program supplies a place to freeze configuration, inspect arrays and diagnose differences before introducing device execution. It also requires the team to build, validate and maintain a second source representation. In WW3-GPU the analogous reference is the existing Fortran path. It is already part of the executable, with a shim selecting an alternative implementation at particular boundaries. Both designs preserve a reference that can be exercised against translated work. They put the reference at different points on the path.

The FESOM2 authors explicitly identify a direct Fortran-to-Kokkos route as a future comparison, alongside a staged path and an intermediate C++ variant. A historical comparison with WW3-GPU makes that experimental question more concrete. It does not show that the direct route would carry the FESOM2 configuration with the same reliability, or that its intermediate C stage would help every workload. To study that claim, both routes would need to start from the same source and exercise the same numerical acceptance ladder.

Source: Koldunov et al., Sections 3–5, Table 2, and the discussion of controlled comparisons in Section 8. [Paper][fesom]

```{=latex}
\newpage
```

# What “direct” means in this work

Direct denotes the language transformation at a routine boundary: selected Fortran implementations become C++/Kokkos implementations without a separately maintained C translation of the model. It does not denote a single commit, a single prompt, or a single validation pass. The project routinely divided translation, review, wiring, profiling and device work across different commits and checkouts.

| Design dimension | FESOM2 case | WW3-GPU case |
|---|---|---|
| Scope | A configured ocean–sea-ice core | Selected routines within an existing spectral wave model |
| Translation path | Fortran → C → C++/Kokkos | Fortran → C++/Kokkos behind the existing caller |
| Local numerical reference | The clean C reference for the Kokkos stage | The Fortran path retained in the WW3 executable |
| Scientific comparison | Long-run agreement with the original across the first stage | Strict per-entry checks where recorded, plus field diagnostics and reference comparisons |
| Work needed for acceleration | Parallel execution, data layout, communication and device tuning | The same classes of work, including a separate resident-spectrum design |

The retained Fortran path helps preserve the setup, sequencing and selected switches of a known program. It also means the replacement has to honor the caller's actual storage convention and synchronization contract. Compatibility at that boundary is an obligation on the port. Keeping the reference in the executable does not by itself eliminate compiler, device-math or ordering differences.

The FESOM2 and WW3 scale figures later in this article answer separate questions. FESOM2 reports a configured core that it translated as a program; WW3-GPU reports an inventory of source routines at a reference revision and a staged ledger of how far each replacement has progressed. Source counts and runtime weights cannot be treated as a shared coverage denominator.

Sources: [FESOM2 workflow][fesom], [WW3 interoperability plan][plan], [repository comparison note][direct].

```{=latex}
\newpage
```

# Evidence design for the repository history

The reconstruction uses a fixed history ending at **`f0f9fdd`**. This is a repository commit from 15 December 2026. It includes **1,316 reachable commits**, as reported by `git rev-list --count f0f9fdd`. The count includes merges and documentation. It describes the evidence corpus, not effort, productivity or number of ported changes.

The provenance model has four layers. A commit establishes that a textual or source change entered the DAG. A decision record supplies the policy behind that change at the time. A benchmark or regression report records an observation with a source pin, selected inputs and a verdict. An assistant trailer or named report documents contribution where present. The layers are related but have different authority. For example, a commit proves a guard was added; the report explains what the guard checks, and a later device run would be needed to prove that an affected workload now agrees.

Commits were selected for decision changes and observables, including the benchmark baseline, first DIA implementation, numerical proof, regtest policy, residency, a GPU scratch defect, later matrix replays and packaging. The companion file `commit-landmarks.tsv` carries full hashes, author dates and subjects. Dates refer to the tagged evidence at that point and may differ from the calendar time of a local experiment or a later merge.

Attribution uses commit trailers and named log contributions. It deliberately excludes local private transcripts, credentials and unrecorded sessions. The conversation behind this draft informs the framing: focus on the direct Kokkos method, distinguish authorship from execution, and align the release abstract and runnable distribution with the observed benchmark. Where repository evidence does not sustain a causal claim, the discussion labels the mechanism as a proposal.

Sources: [fixed snapshot][snapshot], [decision records][adr], [run log index][log].

```{=latex}
\newpage
```

# Chronology at a glance

| Period | Development milestone | Commit anchor |
|---|---|---|
| September 11 | Project bootstrap and CPU/GPU benchmark starting point | [`b43a6d3`][bootstrap], [`4ac737a`][firstbench] |
| September 13–15 | Toolchain, agent guidance, first DIA implementation, shim and comparator | [`766c0e5`][guidance], [`423f0c0`][dia], [`94ac744`][shim] |
| October 1–15 | Exhaustive arithmetic probe, profile-based ordering and model matrix driver | [`4bc2898`][proof], [`c2aceae`][order], [`ff81130`][matrix] |
| October 16–18 | Direct-port comparison, resident preset, device-math work and synchronization rule | [`21b5fd2`][direct], [`135a3e6`][resident], [`8eab96d`][residentrule] |
| November | Additional translation units, MPI exchange work and documented assistant roles | [batch notes][batch], [`ac8b756`][opencode] |
| December 4–7 | Runtime diagnostics, scratch correction, forecast timing and recorded matrix evidence | [`5083a44`][scratchcommit], [`3ec0bd9`][fourbuilds], [`99802ac`][matrixfinish] |
| December 15 | Binding, release workflow and benchmark-forward abstracts | [`5593996`][python], [`55bad3f`][tags], [`11066fb`][abstractcommit] |

The chronology is organized around changes in the questions the team could answer. The first kernel showed a viable language boundary. A profiling policy gave a reason to choose the next routine. A comparison harness made a failing configuration observable. Persistent device state changed the unit of optimization from one call to multiple phases. Subsequent matrix reports narrowed the cases in which strict parity could be claimed. The final packaging work did not change the numerical method; it made a configured executable easier to invoke from a notebook.

These stages overlap. A proof artifact may precede deployment. A patched routine may still be pending a device replay. A later test can revise the verdict for one configuration while leaving a different configuration unresolved. The timeline therefore identifies changes in evidence and does not assume a monotonically improving pass rate.

```{=latex}
\newpage
```

# September: establish the benchmark before changing the model

The first benchmark suite entered Git with the repository bootstrap on 11 September. Toolchain and source decisions followed: the project linked an explicit WW3 fork, pinned the build environment and wrote recipes to run a reference case and a regression. This sequence matters for an agent-assisted workflow. It gave subsequent contributors a way to inspect the same reference and made the command line an executable part of the specification.

The September port plan identified the stress between a GPU demonstration and an operational change. A kernel can show that its output is numerically plausible in isolation. A model can still fail when the caller provides a different array extent, disabled option or input configuration. The plan treated the boundary between WW3 and the proposed replacement as a first-class object. The early agent guidance recorded the boundaries of authorized changes and the desired handling of memory and model semantics.

A fixed benchmark is also a design instrument. It constrains the performance question to a recorded executable and case, establishes the cost of retaining the reference, and allows later work to distinguish a faster kernel from a more useful forecast path. It does not make all subsequent timing results comparable. The 12-hour profiling case and the later first 24-hour wind member should retain their own dimensions, pins and execution scopes.

A research manuscript should recover this setup work, even though it produces less striking results than GPU speedup. Requirements that appear late in an abstract were embodied early in recipes and interfaces. The user conversation in December returned to the same distinction when requesting Python invocation: the Python binding is useful only when a separate, compatible execution runtime has been built and checked. The 2026 work therefore moved both the scientific kernel boundary and the boundary at which users can reproduce it.

Evidence: [initial benchmark][firstbench], [agent guidance][guidance], [H100 plan][plan], [Python interface commit][python].

```{=latex}
\newpage
```

# September: use the existing executable as the harness

The first DIA implementation introduced a C++/Kokkos translation of `W3SNL1` and `INSNL1`. The DIA is the discrete interaction approximation used for nonlinear four-wave transfers. The original Fortran caller and the new path were joined through a `bind(C)` interoperability layer. Retaining the original call structure gave early tests a recognizable model context for the new arithmetic.

An interoperable call is an agreement about extents, layout, data ownership and error reporting. It also defines which changes are localized to the replacement and which must be made in the caller. A seemingly innocuous transpose, a zero-based index adjustment or a different interpretation of an active spectral range can change results while keeping a kernel compilable. The early source and shim commits make these risks inspectable rather than hiding them inside a larger rewrite.

```{=latex}
\begin{center}
\includegraphics[width=.93\linewidth,height=2.2in,keepaspectratio]{figures/one-binary.pdf}
\captionof{figure}{An existing repository diagram of the one-executable interoperability design.}
\end{center}
```

The comparator was added alongside the kernel and shim. In practical terms this made the reference useful to later contributors: a mismatch could be reproduced with known inputs, interpreted at the level of output fields and traced back to a switch or call. Adding a comparison facility early is one of the strongest commonalities with the FESOM2 history, despite the different intermediate representation.

Sources: [DIA implementation][dia], [interop shim][shim], [NetCDF comparator][compare], [diagram source][interopfigure].

```{=latex}
\newpage
```

# October: a numerical result changes the engineering process

The October record distinguishes the work needed to establish confidence in one arithmetic expression from the work needed to accept a model configuration. An early exhaustive sweep and SMT queries investigated one part of the DIA translation. The value of such a probe is localization: with a known expression and finite input representation, a failure identifies a tractable boundary between implementations. A correct probe of one expression still leaves initialization, loop order, caller behavior and selected physics to the model regression.

The project recorded this distinction in its decisions. Standalone tests of translated routines appeared in the early history. ADR-0010 subsequently assigned acceptance of ported code to WW3's own regtests. The transition should be narrated explicitly, because a snapshot of tests late in the project would obscure how the team learned what to validate. Infrastructure checks remained relevant for parsers and the matrix driver. The decision concerned evidence that a scientific replacement behaves correctly.

The DIA example also illustrates a trap for an automated translator. Source-level equivalence of an exponentiation and a chain of multiplications does not guarantee that the reference executable uses the same sequence. The Fortran build's optimization can lower the expression differently. A translation that looked natural and passed a tolerance check could still change a binary result. The recorded resolution used the reference operation sequence under the selected compiler flags.

By October 15 the project had a matrix driver capable of running selected entries and producing per-entry judgments. This allowed acceptance to travel with a configuration, rather than being attached only to a routine name. For a manuscript about agents, that distinction is critical: a person or tool can review an expression, yet the repository still needs an agreed way to test its behavior under the original model.

Sources: [exhaustive arithmetic probe][proof], [DIA bitwise case][af11], [ADR-0010][adr10], [matrix driver milestone][matrix].

```{=latex}
\newpage
```

# Port the profile, then measure the inventory

The project adopted measured wall time as the order in which work should be attempted. The historical full profile in the port status report places `W3SNL1` at **48.4%** of sampled self time, with `W3SDS4` at **23.2%** and `W3SIN4` at **12.7%**. These shares come from a one-thread profiling configuration on the recorded 12-hour case. A wide source inventory can contain many routines that contribute little to that workload, while a compact numerical kernel can account for a large fraction.

```{=latex}
\begin{center}
\includegraphics[width=\linewidth,height=2.3in,keepaspectratio]{figures/coverage.pdf}
\captionof{figure}{Staged coverage at the fixed snapshot. The percentages use the reference Fortran inventory, not lines of generated C++. Categories are cumulative.}
\end{center}
```

The ledger reports **344 of 1,023** routines translated, **91** wired and **28** recorded as regtested. These are **33.63%**, **8.90%** and **2.74%** of the routine inventory. The corresponding source-line shares are **29.34%**, **9.11%** and **3.77%**. The ledger's largest timing share cannot replace any of these counts. It means that high-cost routines are represented in those stages for the selected profile. It does not measure the percentage of a forecast actually executed on a GPU, the fraction of the production inventory that works for all switches, or the proportion of source identical at every backend.

The figure uses the pinned port status report. Appendix A gives the Git command to retrieve it. Regenerate the historical profile with `just profile-case full` and its original configuration. The pre-existing percentages are quoted to their recorded precision.

Sources: [ADR-0002][adr2], [port status and denominators][ports], [ledger rows][ledger].

```{=latex}
\newpage
```

# Translating a routine is a sequence of reviewable states

The direct route makes a practical work breakdown visible. First identify a routine and the reference branch that owns its behavior. Record the inputs, compiler mode and purpose of the selected path. Translate the arithmetic mechanically so correspondence to the original is still auditable. Review edge cases such as indexing and early exits. Wire the translated routine behind a switch or flag. Compile and inspect the resulting executable. Exercise the path on an applicable input. Compare its model outputs against the reference. Record the verdict and source pins.

The order is useful even when activities run in parallel. Two assistants can work on distinct routines, but a translation and its flags must share a clear interface definition. A reviewer should be able to locate the corresponding Fortran branch without reconstructing the entire history of the coding session. A passing compile must not promote a row to a stronger scientific status. The ledger and the workflow deliberately provide separate names for these states.

The public history illustrates that discipline. Translation batches in November documented which units were static translations and which were wired. Some support paths, such as configuration and initialization routines, do not belong on a device in the same sense as a source-term loop. Maintaining their translation can still contribute to a future architecture. Counting them as executed GPU kernels would conflate design intent with the observed path.

The direct path saves the maintenance of an intermediate program. It still requires intermediate *evidence*: a mapping from original branches to replacement branches, build logs, counters and strict results. This distinction is one of the core methodological claims of the manuscript. A workflow with fewer source languages can have just as many experimental stages, and it should not skip them because code was generated quickly.

Sources: [port ledger][ledger], [batch-four translation report][batch], [scope and acceptance decisions][adr].

## Numerical semantics are part of the specification

The reference for a bit-for-bit claim is an executed model path under fixed conditions. It includes the compiler's lowering of arithmetic operations, library functions, precision, iteration order and configuration switches. A translation that uses the same equations can produce a different rounding sequence or call a different implementation of a mathematical function. The reference thus has to be named more precisely than “Fortran.”

Two classes of change should be separated. A mechanical representation change adapts the source to the receiving language while preserving which values are computed and when. A numerical change modifies the ordering, approximation, limiter, reduction or integration path. These need different justification and different evidence. The repository's rule to preserve the Fortran evaluation order was a concrete constraint on agent suggestions that improved readability at the expense of arithmetic correspondence.

The same constraint extends to the device. Operations that are individually well defined can be combined in a different way by contraction or optimization. A CPU mathematical library and a CUDA device library can return different representable results for the same argument. The resulting differences may or may not matter to physical output; strict parity captures a particular promise that is stronger than a domain tolerance. The manuscript uses the word “strict” only for records that compare model artifacts under the strict comparison mechanism.

This specification gives an assistant a tractable job: identify the exact disputed expression and demonstrate where the first difference occurs. It also lets a human reject proposed changes without appealing to vague preferences. If replacing a sequential reduction changes the contract, that change cannot enter an arithmetic port merely because it is faster. The case for altered arithmetic belongs in an explicit experiment with its own acceptance decision.

Sources: [DIA proof and arithmetic anchors][proof], [bitwise case][af11], [device-math design][devicemath].

# The validation chain and its observables

The repository maps reference and candidate outputs onto more than one comparison. The strict replay compares model files using WW3's own regression tooling. A field-level comparator quantifies where agreement was lost or which variables are inapplicable. A repeat of the Fortran path can test whether an apparent difference also exists between two executions of the reference itself. These operations solve different diagnostic problems.

A useful result also needs proof of execution. The compiled program can know a component, a preset can select it, and the input can nevertheless avoid the code path. The December run records describe requested flags, parts banners and recognized counters separately. Some existing log formats report calls or batched spectra that the generic parser does not recognize. In those cases one must inspect the original log before interpreting a zero. That qualified uncertainty is more useful than a deceptively complete percentage.

```{=latex}
\begin{center}
\includegraphics[width=.95\linewidth,height=2.15in,keepaspectratio]{figures/parity-workflow.pdf}
\captionof{figure}{The repository's parity workflow. A verdict is tied to a selected reference, the candidate and the evidence produced by the model.}
\end{center}
```

In this manuscript, “strict pass” always refers to a declared case or selection. “Diagnostic agreement” refers to the named field comparison and is reported separately. A failed run before comparison is its own state. These distinctions allow later readers to decide whether a reported discrepancy came from model arithmetic, integration, data provisioning or the definition of the test itself.

Sources: [matrix design][wfip3], [execution evidence guide][execution], [parity workflow drawing][parityfigure].

```{=latex}
\newpage
```

# CPU and CUDA: evidence for individual routines

The important question is which routines have actually run in both backends. The visible coverage ledger contains a limited answer. Four propagation routines have explicit strict OpenMP and CUDA evidence from the same resident serial test selection. The fifth has a separately documented OpenMP execution and a strict CUDA verdict. Table 2 names those routines and the level of claim.

| Routine | Documented evidence |
|---|---|
| `W3XYP3` | Strict OpenMP and CUDA on the serial resident selection; positive propagation counts |
| `W3QCK3` | Strict on both; directional sweeps were enabled in the documented entries |
| `W3QCK1` | Strict on both in the documented selection with refraction enabled |
| `W3KTP3` | Strict on both; positive propagation counts are recorded |
| `W3SRCE` | Resident OpenMP execution is documented separately; strict CUDA passed with positive counters in five entries |

The scope behind the first four rows matters. They share the WW3 `cd057c92` pin; the OpenMP and CUDA runs use their own repository revisions. This is evidence of backend execution and agreement in that selection. It is not a claim of strict parity under every configuration. The `W3SRCE` row is deliberately worded differently to avoid treating an older CPU measurement as a matched strict replay of the same revision.

There is broader model-level evidence. The serial OpenMP and CUDA runs with SNL1, SDS4, SIN4 and SPR4 selected logged **104 model entries** and **2,317 file comparisons** per recorded summary, with zero differences. The OpenMP report identifies positive counters for the ST4 routines. These results should not be silently added to the five-row table as though every enabled routine had an identical, independently audited pairing in both configurations. The ledger, counter schema and raw summaries should drive any later exhaustive census.

Sources: [row-level port ledger][ledger], [propagation parity][prop], [W3SRCE report][srce], [OpenMP and CUDA matrix summaries][serial].

```{=latex}
\newpage
```

# Device arithmetic and the definition of acceptance

The direct route retains the reference source and caller, which reduces some ambiguity. The device still introduces an execution environment with its own math routines and floating-point behavior. The repository history records a device-math implementation intended to reproduce host-library behavior and a decision about whether GPU runs should be judged by strict files or domain tolerances while that work was in progress.

A mature report should give strict and tolerant evidence individual homes. A strict file difference can arise from a meaningful mathematical discrepancy, a deliberately different header, or a non-reproducible reference. A tolerance pass can support a scientific comparison at that tolerance. It cannot promote a strict failure into a strict pass. Likewise, an observational equivalence for selected output fields should not be presented as an exhaustive proof of equality of all computations.

The development process includes examples of changing the code to restore the original operation, such as matching the precision of a partition direction calculation. This is an example of reducing avoidable arithmetic differences rather than increasing an allowed error. Other classes of divergence, such as parallel reduction order, may require an explicit decision about whether preserving exact bits is feasible for the workload. The appropriate result is a narrower claim and a recorded limitation where necessary.

The case-study lesson for agent workflows is to carry the acceptance rule into the data model. A reviewer should see a strict verdict, a diagnostic comparison, a reference repeat, an execution counter and the selected input as separate facts. A single Boolean “passed” discards the intermediate evidence needed to diagnose a subsequent change.

Sources: [GPU arithmetic decision][adr14], [device-math design][devicemath], [partition direction replay][partition].

```{=latex}
\newpage
```

# Residency: from offloaded calls to a timestep design

The wave spectrum is a large evolving field that is read and updated by multiple phases. A one-routine replacement can be correct while repeatedly transferring the same data across the host–device boundary. That traffic can erase the benefit of an optimized kernel. The project therefore treated residence of the spectrum as a change in the timestep design.

The resident preset joined the source terms with propagation paths capable of working on the same device copy. The contract states that a whole-spectrum transfer must not be used simply to keep host and device copies in sync at each step, grid or call. Host writes must be propagated at the appropriate location and time; readers that require host data can fetch only what they read. This model turns a hidden assumption about state into something that can be checked against the integration.

```{=latex}
\begin{center}
\includegraphics[width=.95\linewidth,height=2.25in,keepaspectratio]{figures/resident-step.pdf}
\captionof{figure}{The repository's timestep sequence. The resident path connects consecutive phases rather than treating each kernel as an isolated accelerator call.}
\end{center}
```

The history contains two distinct layers: the Fortran-to-Kokkos translation and the engineering of where its working state lives. The direct approach removed the intermediate C language layer, while residency still introduced a new systems problem. The chronology is valuable because it shows this transition separately, rather than attributing all performance benefits to the translation step.

Sources: [resident timestep proposal][wfip5], [resident preset commit][resident], [memory contract][residentrule], [timestep drawing][stepfigure].

```{=latex}
\newpage
```

# Residency needs evidence for transfers as well as outputs

The resident spectrum contract can fail even when an isolated numerical expression is correct. If an operation reads a stale host buffer, it can work in a deliberately synchronized test and fail in a real timestep. Similarly, an output that uses one subset of the spectrum can unintentionally trigger a full copy that changes throughput without changing any answer.

The project added checks around the protocol and a diagnostic that overwrites stale host data with poison values. The purpose is to expose inappropriate reads rather than letting a leftover buffer produce a plausible result. Device transfer counts supply complementary evidence. A documented run can show that a particular selection made one initial copy and made no subsequent full return on that path, or that the different output arose despite the absence of host reads.

The reasoning is diagnostic, so it must be tied to the instrumentation and covered control flow. A counter showing no host reads narrows the paths consistent with a symptom, but it is not proof that every host reader would be detected or that no device-side aliasing problem exists. A numerical comparison still supplies the acceptance evidence at the model output.

This design is relevant to the use of agents. Tools can explore likely failure locations quickly, but the project needs invariants that compress the search space. Instead of letting each contributor guess whether a result came from stale data, the shared protocol provides a checkable proposition. Agents can then hand off a counter reading, the source range that might have violated the contract and an explicit next check.

Sources: [protocol diagnostics][poison], [resident invariants][residentrule], [scratch defect investigation][scratchlog].

```{=latex}
\newpage
```

# A failure case: Qwen Code and device team scratch

The December 5 scratch investigation is a concrete example of agent-assisted diagnosis. The user supplied a supervised CUDA run whose wave-height output differed from the reference. The report attributed to Qwen Code used device-residency and host-poison observations to narrow the failure toward the device path. It then inspected the storage allocated to the dissipation kernel.

The recorded diagnosis concerned the difference between `NK`, the number of frequency bins, and `NSPEC`, the number of frequency–direction elements in the scratch array. The stale layout advanced between arrays with a frequency-sized stride although one stored spectrum-sized data. This allowed the first array's writes to overlap coefficient storage. The linear stride expression compiled and the CPU path did not exercise the same device team layout.

The report traced both the stale code and the newer layout. The newer code separated the relevant slices using the spectrum stride. The corrective commit added a host-side check of the layout derived from the same accessors as the device code. A review of storage extents could establish that those intervals no longer overlap under the checked formula. A fresh device replay was still needed to retire the observed numerical symptom for the affected configuration.

This case is stronger evidence than an undifferentiated claim that an assistant “fixed the GPU.” The human run supplied a symptom and configuration, the agent-assisted analysis supplied a falsifiable storage hypothesis, a code change encoded the boundary, and later regression work supplied evidence of behavior in its own selections. The roles are separable and can be reported as such.

Sources: [Qwen Code investigation][scratchlog], [guard commit][scratchcommit], [strict resident CUDA selection][residentserial].

```{=latex}
\newpage
```

# Agent work as a sequence of handoffs

The public artifacts describe an arrangement that is neither a single unbroken autonomous session nor four independent ports. A human maintainer selected the purpose, provided the baseline and run access, and made acceptance decisions. Coding agents contributed within repository instructions and handed off evidence in commits, reports and review material. The choice of harness could vary without changing the artifact format expected for verification.

A useful handoff identifies a starting revision, the relevant WW3 pin, the task boundary, the specific changes, the commands that were actually run and the checks that remain. It should also distinguish an available capability from permission or opportunity to use it. Several reported investigations consume saved GPU output instead of starting a new run. That is a meaningful workflow because it permits broad analysis while keeping scarce GPU schedules and model runs under the maintainer's control.

Separating work through branches and detached or isolated checkouts helps preserve the baseline of a numerical investigation. Without this discipline, a later benchmark or agent could compare programs built from different in-flight physics changes. Isolation does not make concurrency free: assumptions about files, Fortran pins, fixtures and available backends need reconciliation before promotion to shared history.

For a controlled follow-up, a handoff record should carry a hypothesis and the evidence needed to reject it. “The backend compiled” and “case 069 matches all checked files” are different deliverables. The first can unblock the second, but neither identifies the author of every line of the port. The public record suggests a pattern of specialist investigations connected by tests, rather than a protocol that systematically assigns one model to every type of task.

Sources: [recorded development policy][adr16], [resident validation record][partition], [isolated replays][isolated].

## What the commit metadata can establish

In the frozen history, a case-insensitive search of named `Co-authored-by` trailers finds the following numbers of commits. A commit contributes at most once to each category and may appear in more than one category. The counts intentionally group recognizable Claude and Codex name variants. They exclude author identity alone, narrative mentions and sessions without a named trailer.

| Recognizable trailer label | Commits carrying the label | What can be inferred |
|---|---:|---|
| Claude variants | 627 | Widespread documented attribution across the history |
| Codex variants | 102 | Repeated attribution, including validation and packaging work |
| Qwen | 15 | A smaller recorded set, with a named scratch investigation |
| OpenCode | 1 | One explicit attribution under the recorded naming convention |

The command in Appendix A gives the counting rule. These values do not estimate time spent, generated lines accepted, review contribution, model accuracy, or independent authorship. Squash merges can consolidate work. Agents may appear in report text without a trailer. Translating a routine, reviewing a defect hypothesis and editing an abstract all count as commits, despite requiring different effort and evidence.

The recorded instances justify a narrative of multiple tools. They do not justify claiming that every one participated equally in porting kernels. In particular, the OpenCode-tagged example concerns repository documentation. Its presence demonstrates a contribution through that harness, not a demonstrated translation role. A claim about unrecorded OpenCode port work would need a public task link or an author-approved record. Such claims are left outside the numerical conclusions of this manuscript.

The contrast with the FESOM2 report is thus about study structure. Their paper identifies a primary agent configuration under domain direction. This repository preserves a history with multiple named tools and a shared project process. Neither observation can isolate the effect of using one tool or several.

Sources: [snapshot][snapshot], [OpenCode-attributed commit][opencode], [FESOM2 agent setup][fesom].

# Claude Code and the early project framework

The early documentation presents Claude Code as a project environment and describes how instructions, scientific scope, repository tooling and review responsibilities were organized. The guidance introduced in September preceded the sustained translation work. Decision records capture the distinction between the hosted project and the parts of the workflow kept under version control. That distinction matters because an agent can be replaced while a repository still needs a visible numerical contract.

For this article, Claude Code's role can be supported at the level of the recorded environment and numerous commit trailers. The public material documents the use of tooling and tasks but does not attribute all early code to Claude Code uniquely. An individual patch can include author work, agent edits and review from other sessions. The stronger historical conclusion is that the project initially made the agent context explicit and subsequently kept the stable rules in repository files.

A useful scientific boundary emerged around what agents were allowed to improve. They could translate a Fortran path and propose mechanical changes, instrument a test, and investigate a performance bottleneck. A change to arithmetic order or a widening of tolerances needed explicit review. This boundary enabled different assistants to enter the project without silently redefining its numerical objective.

The strongest comparison with FESOM2 is precisely this constraint. Both reports describe instructions for close translation under human supervision. WW3-GPU's distinguishing design decision was to retain the existing model and reference path rather than construct a C intermediate. The presence of Claude Code in both histories helps frame a question about process and verification. It cannot establish that the model, tool, or translation strategy alone explains the observed outcomes.

Two October handoffs record how work passed between sessions. The first covers the single-node runtime and open checks. The next continues with the NOAA reference and timings. The companion `agent-traces.tsv` indexes these logs and commit attributions. [First handoff][handoff1], [follow-up handoff][handoff2], [agent guidance][guidance], [FESOM2 methods][fesom].

# Codex, OpenCode and the limits of attribution

The Codex-attributed December records give examples of work with a defined verification unit. The serial matrix report distinguishes owner-run computations from Codex's record of those runs. The isolated CUDA replay report distinguishes two cases with exact matches from a third case that stopped before producing comparable output. These contributions are useful because they make it possible to use a run as evidence without overstating who executed it or how many configurations it covered.

The December packaging work is a different kind of contribution. A Python wrapper around the existing runner, a runtime preflight and a validated wheel expose the tool to a hosted Python user. These commits do not increase the number of ported routines. They do improve the reproducibility boundary by documenting what belongs to the Python binding, what belongs to the Linux model bundle, and what depends on the NVIDIA driver and target architecture.

The public OpenCode attribution in the snapshot names a GLM-5.3/OpenCode contribution to a documentation index commit. That supports mentioning OpenCode as a recorded participant in repository work. It does not support attributing a model-kernel port or GPU validation event to OpenCode on its own. The right remedy for missing attribution is to add evidence with the contributor's consent, not to extend a claim based on familiarity with a tool.

The resulting paper should use verbs with explicit referents: “the maintainer ran,” “the log recorded,” “the commit introduced a guard,” and “the assistant was credited.” This produces a stronger account of collaboration than counting every commit as if it were an independent translation or test. It also makes the case study intelligible to a team using a different mixture of tools.

Sources: [serial matrix run record][serial], [isolated CUDA replays][isolated], [Python binding commit][python], [OpenCode attribution][opencode].

```{=latex}
\newpage
```

# The 24-hour benchmark protocol

The headline benchmark concerns the first wind member of a larger quarter-degree case. The record identifies a **241 × 41** grid at **0.25°** with **9,321 sea points** and uniform **8 m/s** wind for the member. The configuration asks for hourly outputs through the end of a 24-hour forecast. The recorded workstation is an Intel Core i9-14900 with an NVIDIA GeForce RTX 4090. Other GPU work shared the machine.

The timing quantity is wall time for `ww3_shel`, not the sum of setup, external input retrieval, output publication and queueing. Appendix B gives the benchmark command for the NOAA reference and the exact reference pin. The CUDA record identifies the resident configuration, `switch_lab_shrd`, and the separately timed shell call in fresh member directories after grid setup. The NOAA path used the lab OpenMP switch and 32 OpenMP threads. Keeping this detail prevents conflation of a backend comparison with a controlled substitution of a single compiler flag.

Using a median over three recorded runs reduces the influence of one unusual observation within this run set. It does not give a robust confidence interval for another day, device or grid. The accompanying figure plots each observation, uses a zero baseline and labels the medians. A reproducible claim supplies the underlying values and the pinned model revisions rather than relying on the graphic.

This is the appropriate scale for the paper's headline result. A 24-hour forecast is an intuitive unit for laboratory users. The measurements are narrower than full operational latency, and the record supports reporting exactly what was timed.

Sources: [benchmark protocol][timing], [raw times and pins][timingdata], [README result][readme].

```{=latex}
\newpage
```

# Result: 12.46 times for the recorded member

```{=latex}
\begin{center}
\includegraphics[width=\linewidth,height=2.4in,keepaspectratio]{figures/benchmark.pdf}
\captionof{figure}{First 24-hour wind member on the Intel Core i9-14900 versus NVIDIA RTX 4090 only. Dots are individual runs; vertical ticks mark medians. The dots are offset vertically to make all repeats visible.}
\end{center}
```

| Build | Individual run times (s) | Median (s) |
|---|---|---:|
| NOAA Fortran, 32 OpenMP threads | 74.789, 76.356, 75.020 | 75.020 |
| Kokkos CUDA resident, one RTX 4090 | 6.020, 6.240, 5.980 | 6.020 |
| Kokkos OpenMP resident, 32 host threads | 42.630, 41.990, 43.280 | 42.630 |
| MetOcean Fortran 7.14, 32 MPI ranks | 132.210, 141.070, 136.990 | 136.990 |

The focal result is `75.020 / 6.020`, which gives **12.46×** to two decimal places. The table records the other completed builds from the same comparison log for context. They have different runtime paths and, in the MetOcean comparison, a different reference build. The graphic deliberately limits itself to the two configurations behind the headline ratio.

No long-run forecast skill score follows from these timings. The ratio is a measured implementation result only for the selected case and the Intel Core i9-14900 versus RTX 4090 comparison. The paper makes no empirical performance comparison against FESOM2. The comparison of numeric output, described next, is what makes the result meaningful as a claim about accelerating this forecast configuration.

Source: [first-member run record][timing]. The figure's two series are also provided in [the repository timing table][timingdata].

```{=latex}
\newpage
```

# What the benchmark establishes about agreement

The comparison log reports identical native grid and NetCDF files across the CUDA repeats. The CUDA and resident OpenMP builds also matched in both files. The NOAA native grid file matched both Kokkos builds. Common numeric fields in the NOAA and Kokkos NetCDF files agreed exactly, and the headers reflected different build switches. These results concern the measured first member. The full five-member timing comparison and strict matrix regression at the timing revision remain separate checks. [Output agreement and raw runs][timing]

## Brazilian component costs from KaBuM

KaBuM offers from its catalog and price trackers (v, checked 15 December 2026) were **R$2,999.99** for the Core i9-14900 on 3 December 2026, **R$2,508.75** for a Kingston Fury Beast 16 GB DDR5 module listed directly by KaBuM on 15 December 2026, and **R$12,399.90** for an RTX 4090 on 5 May 2025. The GPU quote is historical and its board SKU is unspecified. A representative 24 GB RTX 4090 listing was out of stock when checked. These observations form a mixed-date scenario. [CPU offer][cpuprice], [RAM offer][ramprice], [GPU price history][gpuprice], and [KaBuM GPU listing][gpulisting].

The benchmark log records wall time. Installed host RAM, peak host RAM and peak GPU memory usage remain unverified. Both cost scenarios budget the same 16 GB of host DDR5 as an assumption. The 24 GB of GDDR6X is the GPU's rated capacity, included in its price. A repeat could capture peak host resident memory with GNU `time -f '%M'` (KiB) and sample process GPU memory through NVIDIA NVML. Sampling can miss short peaks.

CPU and RAM total **R$5,508.74**. Adding the GPU raises the subtotal to **R$17,908.64**. Assuming equal utilization for the first 24-hour forecast member, throughput per real is **3.83×** higher with CUDA, computed as `(75.020 / 6.020) * (5508.74 / 17908.64)`. The reciprocal gives **73.9% lower** component capital per unit throughput. The subtotal excludes other workstation parts, shipping, energy and operating costs. Source quotes are in the companion price sheet.

# Beyond the single-node demonstration

A wave-model integration must cope with MPI exchanges, alternate switches and coupled cases. These workflows expose questions that do not appear when measuring one serial or shared-memory run. Host-visible buffers may be needed at exchanges, rank layout can change ownership of data, and a candidate run may stop for reasons unrelated to numerical parity.

The December records illustrate why the paper must distinguish these outcomes. In one isolated replay sequence, two cases completed and matched every checked output file. A third stopped in SCRIP integration on both reference and candidate paths before a strict comparison was possible. The first two outcomes support the corresponding configurations. The third establishes a shared blocker, not success or a numerical difference. The archived commands and case numbers permit the distinction to be checked.

Another comparison recorded three UFS entries passing a NetCDF diagnostic while failing strict file comparison on an earlier revision. On a later revision, the same recorded entry identifiers passed strict checks. These observations belong to their respective pins. Combining them into a single timeless statement about MPI would discard the evidence needed to trace a regression.

There are also CPU and CUDA matrix results with exact file agreement for the selected serial cases. That accomplishment and the MPI difficulties coexist. For planning further work, they imply that the project can reuse its validation instrumentation while extending the matrix, rather than relying on one aggregated coverage number. A future release claim should specify the combinations that ran, the fields that agreed, and the controls used to distinguish infrastructure failures from a change in model output.

Sources: [isolated replays][isolated], [UFS replay status][ufs], [serial CPU and CUDA comparisons][serial].

```{=latex}
\newpage
```

# Reproducibility at the distribution boundary

The December conversation about a Python interface exposed a second kind of reproducibility problem. Importing a Rust/PyO3 extension and executing a CUDA wave model are separate operations. The extension can accept a named case, validate its invocation data and run the existing Bash program. It does not supply the driver, a prebuilt model or the host libraries against which that model links.

The corresponding repository work separates a versioned binding from a native runtime. A documented runtime root carries prebuilt programs and the metadata they need. A runtime export records architecture information and bundles selected executable dependencies. The preflight can check whether the loader resolves those dependencies and whether the driver sees a device. It cannot establish that a CUDA launch will exercise the correct GPU code or that the resulting model fields agree. That still requires a model run under the declared target configuration.

The discussion about Git tags, archives and wheels is therefore part of the methodological history rather than a new numerical result. The same case should be traceable from an executable build and a Git pin to a wrapper and a source release. A recorded archive on one service establishes public availability of that archive. Its presence says nothing about whether a wheel is already available from a separate package index.

This boundary offers a useful division for teams with multiple agents. Infrastructure and packaging changes can be tested without using a scientific GPU environment. Model execution and domain acceptance remain attached to the hardware and inputs that make the scientific claim meaningful. The user-facing interface then consumes a decision that has already been made about compatibility, rather than inferring that compatibility from a successful import.

Sources: [Python runner commit][python], [version-to-tag workflow commit][tags], [Python guide at the snapshot][pythonreadme].

```{=latex}
\newpage
```

# Benefits and costs of the direct route

The direct route preserves the working model as a scaffold. A team can continue running the original configuration while introducing replacement kernels behind explicit selectors. It avoids maintaining a second implementation solely to carry the same modelling configuration into another language. An investigator can also compare a candidate operation with the Fortran path inside the context that already owns the model's state.

The cost is that the interoperation boundary must remain explicit for as long as both implementations coexist. Layout, lifecycle, option handling and synchronization still need owners. Leaving the rest of the model in Fortran also constrains the speedup of any single kernel. The resident-spectrum work is a concrete example: useful end-to-end execution demanded cross-routine state management, even when individual replacements compiled and passed local checks.

The staged route supplies a different kind of isolation. A clean C intermediate can establish a portable numerical reference and separate the effects of moving away from Fortran from changes made for Kokkos. Its additional source representation requires synchronization and scientific validation. In some models that will be a cost worth paying. Which route is easier depends on the model's architecture, on the available references and on the risk tolerance for changing operational behavior.

The strongest shared technique is literal translation under an executable reference. The strongest contrast is where each project placed the reference and how much code it moved before introducing the next comparison. This is the aspect a controlled study could vary while keeping the original model and acceptance tests fixed. The historical evidence from the two projects frames that question without resolving it.

Sources: [WW3 comparative design note][direct], [model interoperability plan][plan], [FESOM2 methods and discussion][fesom].

## A controlled experiment motivated by the two histories

A follow-up should start with one numerical workload and a set of routines chosen before translation. Use the same immutable original source, model switches, input files, reference executable and hardware for all treatments. Assign comparable work packages to three routes: direct Fortran-to-Kokkos, Fortran-to-C++ before parallelization, and Fortran-to-C followed by C++/Kokkos. Compare each final implementation against the same frozen Fortran reference and record any intermediate comparison separately.

Every treatment should meet a common set of acceptance gates. Require a build with explicit precision flags, a positive runtime execution counter, strict comparison where the reference is reproducible, and a defined field-level diagnostic. Time the same phase of the same case. Record whether the replacement changes device transfers and whether the construction of the harness is counted in development effort. If an intermediate program provides a debugging advantage, measure it through failure-localization time and number of reruns rather than inferring it solely from the presence of the extra language stage.

Agent effects should be studied orthogonally. Randomize or counterbalance assignment of assistants, record model and tool versions separately, and distinguish who proposed a change, who reviewed it and who supplied the compute run. Hold the available reference material fixed where the study seeks to compare models. Replicate on more than one numerical task to avoid measuring the familiarity of one evaluator with a single routine.

Good outcome variables include proportion of variants passing the same gates, time to localize injected defects, accepted modifications outside the intended arithmetic scope, code and build artifacts to maintain, and sustained runtime after validation. Select the most informative measurements before inspecting results. The observational histories in this manuscript motivate this design; they are not data points from a randomized comparison.

Source: [experimental question posed in the FESOM2 discussion][fesom].

# Limitations and evidence boundaries

This is a retrospective study of one public repository. A commit is a durable observation about version control, but it may describe work from several sessions, consolidate contributions or omit experimental dead ends. Agent trailers undercount contributors whose work is documented elsewhere and can overrepresent workflows that create more commits. A draft written from public records should give the maintainer a chance to correct or extend attribution before publication.

The case comparison also has a technical scope limit. FESOM2 and WAVEWATCH III have different equations, discretizations, operating configurations and performance characteristics. Their line counts describe unlike source scopes. A ratio of source lines, numbers of commits, or GPU timing values cannot estimate superiority of either route. The comparison is meaningful at the level of the engineering question and the validation arrangement.

Within WW3-GPU, the status ledger is tied to a reference source inventory and profiling configuration. The number of translated or wired routines does not answer whether a routine took the device path in a run. Different stages of the repository also used different acceptance wording. This draft quotes the available contemporaneous records and gives revisions so readers can distinguish historical judgments from the current convention.

Finally, the benchmark data are existing observations. They were not rerun in this preparation. The first-member result is reproducible only when the input, builds and execution conditions are reconstructed; running a similar case on a new GPU is a different measurement. Exact output agreement remains a scoped property of the specific comparison and should continue to be reported with its pins.

Sources: [port ledger and method][ports], [benchmark record][timing], [regression policy][adr10], [case comparator][fesom].

```{=latex}
\newpage
```

# Appendix A: Reproduce the history extraction

The analysis uses public information and does not require model execution. From a clone containing the frozen history, resolve the snapshot and inspect the principal changes:

```bash
git rev-parse f0f9fdd
git rev-list --count f0f9fdd
git show --stat 423f0c0 94ac744 21b5fd2 135a3e6 5083a44
git show f0f9fdd:kokkos/PORT_STATUS.md
git show f0f9fdd:docs/data/ww3_quarter_degree_24h_spot_20261206.tsv
```

The companion file `commit-landmarks.tsv` carries the selected full commit hashes. For a time-ordered view of the whole development, use `git log --date=short --format='%ad %h %s' --reverse f0f9fdd`. Merge commits remain included unless an analysis says otherwise. To recover the weak attribution signal used in Table 3, split commit bodies at a NUL separator and look only at co-author trailers:

```bash
git log f0f9fdd --format='%B%x00' | python3 -c '
import collections, re, sys
counts = collections.Counter()
for body in sys.stdin.read().split("\0"):
    names = re.findall(
        r"(?im)^co-authored-by:\s*([^<\n]+)", body
    )
    for key in ("Claude", "Codex", "Qwen", "OpenCode"):
        if any(key.lower() in name.lower() for name in names):
            counts[key] += 1
print(counts)
'
```

Inspect ambiguous matches manually. Compare selected results with the corresponding reports. A full bibliographic audit would also check release archives, records outside the repository and source-level patches at the declared WW3 gitlink. These commands provide the reproducible starting point for that work.

```{=latex}
\newpage
```

# Appendix B: Reproduce the measurement and the figures

The figures distinguish three types of evidence. The existing Archify diagrams describe architecture and workflow. The inventory chart reads the counts recorded in `kokkos/PORT_STATUS.md` at the frozen snapshot. The forecast chart displays only the raw repeats recorded for NOAA OpenMP and Kokkos CUDA. The chart source is included as LaTeX, and the figure files are vector PDFs. The exact case configuration and full check commands live with the original [timing record][timing].

```bash
just benchmark-quarter-degree-heavy \
  --noaa-ref dea641c427588e5abae00c2fc16de283bf0cf67d \
  --jobs 12
```

The command is given to reconstruct the benchmark context, not as a substitute for reading the recorded device run. The CUDA leg's environment, executed model binary, fresh case directory and timing boundary are documented separately in the log. Use a compatible host and the repository's GPU execution rules when planning a replay.

For the OpenMP/CUDA evidence figure, list the recorded CUDA rows explicitly before interpreting them:

```bash
git show f0f9fdd:kokkos/ports.tsv |
  awk -F '\t' '$4 == "gpu" && $8 ~ /^yes/ {print $1, $6}'
```

Read the row-level citations before making a “both backends” claim. Four propagation rows explicitly cite paired strict selections. The `W3SRCE` report supplies additional OpenMP execution alongside a separately recorded CUDA regression. Other enabled paths need their own counter and verdict checks before being added to an exhaustive count.

For submission, retain the vector figures, the editable Markdown, the ledger snapshot, and the benchmark record together. Include the toolchain and figure-generation versions when rebuilding the manuscript for publication. Verify both that numerical labels match their underlying files and that the final render is legible at column width.

```{=latex}
\newpage
```

# Conclusion and selected references

The WW3-GPU history gives a concrete implementation of a direct route that FESOM2 identifies as worth comparing. Selected numerical routines were replaced behind an existing caller, and the retained Fortran executable path became an experimental reference. The project then had to solve device residency, execution observability and case-specific validation. These were distinct tasks even though the language translation had no intermediate C stage.

The multi-agent contribution is most defensible when described through its durable products. Early policy and integration work supplied a shared numerical objective. Named diagnostics reduced individual failure modes to checkable hypotheses. Human-provided device runs and later replay evidence determined which claims could advance. The history supports a reproducible narrative about collaboration, not a leaderboard of assistants.

The benchmark makes the engineering consequence concrete: for the recorded first 24-hour member, resident CUDA reduced median `ww3_shel` wall time from **75.020 s to 6.020 s**, with exact agreement of common numerical fields in the documented comparison. A separate ledger explains how much of the reference has been translated, wired and recorded as regtested. Together, the two measurements show why performance, implementation coverage and numerical validation should be reported side by side.

### Selected references

- Ikuyajolu, O. J., Van Roekel, L., Brus, S. R., Thomas, E. E., Deng, Y., and Sreepathi, S. (2023). *Porting the WAVEWATCH III (v6.07) wave action source terms to GPU*. Geoscientific Model Development, 16, 1445–1458. [DOI: 10.5194/gmd-16-1445-2023][ikuyajolu].
- Koldunov, N., Cheedela, S. K., Danilov, S., Sidorenko, D., Beyer, S., and Jung, T. (2026). *An Ocean Model Ported by a Large Language Model: Experience and Lessons from FESOM2*. [arXiv:2606.11356][fesom].
- Hoffmann, M., Guimarães, P. V., and Cruz, P. (2026). *Wave models on GPUs*, existing preprint record. [aiXiv:2611.01104][aixiv].
- WW3 GPU Lab. Repository snapshot, decision records, parity reports and benchmark evidence. [Snapshot][snapshot], [Zenodo project archive][zenodo], [benchmark record][timing].

[ikuyajolu]: https://doi.org/10.5194/gmd-16-1445-2023
[fesom]: https://arxiv.org/abs/2606.11356
[snapshot]: https://github.com/h0ffmann/ww3-gpu/tree/f0f9fddfbafaa3fc11d378ef187d0ebee7eb2e04
[aixiv]: https://aixiv.online/abs/2611.01104
[zenodo]: https://doi.org/10.5281/zenodo.23221351
[bootstrap]: https://github.com/h0ffmann/ww3-gpu/commit/b43a6d3
[firstbench]: https://github.com/h0ffmann/ww3-gpu/commit/4ac737a
[guidance]: https://github.com/h0ffmann/ww3-gpu/commit/766c0e5
[plan]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/KOKKOS_H100_PLAN_202609.md
[onboarding]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/ONBOARDING.md
[adr]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/ADRs.md
[adr2]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/ADRs.md#adr-0002-port-order-is-measured-wall-time-most-expensive-first
[adr10]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/ADRs.md#adr-0010-the-kokkos-port-has-no-tests-of-its-own-ww3s-regtests-are-its-only-tests
[adr14]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/ADRs.md#adr-0014
[adr16]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/ADRs.md#adr-0016
[dia]: https://github.com/h0ffmann/ww3-gpu/commit/423f0c0
[shim]: https://github.com/h0ffmann/ww3-gpu/commit/94ac744
[compare]: https://github.com/h0ffmann/ww3-gpu/commit/5e93a99
[interopfigure]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/archify/kokkos-interop-one-binary.pdf
[proof]: https://github.com/h0ffmann/ww3-gpu/commit/4bc2898
[order]: https://github.com/h0ffmann/ww3-gpu/commit/c2aceae
[af11]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-10-14-snl1-bitwise-af11.md
[matrix]: https://github.com/h0ffmann/ww3-gpu/commit/ff81130
[direct]: https://github.com/h0ffmann/ww3-gpu/commit/21b5fd2
[resident]: https://github.com/h0ffmann/ww3-gpu/commit/135a3e6
[residentrule]: https://github.com/h0ffmann/ww3-gpu/commit/8eab96d
[devicemath]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/WFIPs/WFIP-0006-device-libm-bits.md
[poison]: https://github.com/h0ffmann/ww3-gpu/commit/c88c756
[opencode]: https://github.com/h0ffmann/ww3-gpu/commit/ac8b756
[batch]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-11-12-batch4-u3-u7-kokkos-translation.md
[scratchlog]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-12-05-cuda-srce-scratch-guard.md
[scratchcommit]: https://github.com/h0ffmann/ww3-gpu/commit/5083a44
[fourbuilds]: https://github.com/h0ffmann/ww3-gpu/commit/3ec0bd9
[matrixfinish]: https://github.com/h0ffmann/ww3-gpu/commit/99802ac
[partition]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-12-06-cuda-partition-direction-parity.md
[ports]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/kokkos/PORT_STATUS.md
[ledger]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/kokkos/ports.tsv
[log]: https://github.com/h0ffmann/ww3-gpu/tree/f0f9fdd/docs/log
[wfip3]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/WFIPs/WFIP-0003-kokkos-regtest-matrix.md
[wfip5]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/WFIPs/WFIP-0005-device-resident-step.md
[parityfigure]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/archify/ww3-gpu-parity-workflow.pdf
[stepfigure]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/archify/ww3-gpu-step-sequence.pdf
[execution]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-12-05-current-kokkos-execution-evidence.md
[srce]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/kokkos/port_report/W3SRCE_KOKKOS.md
[prop]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-12-06-resident-propagation-parity.md
[serial]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-12-06-serial-matrix-and-cuda-resident-batches.md
[residentserial]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-12-06-st4-cuda-resident-serial.md
[isolated]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-12-07-isolated-resident-cuda-replays.md
[ufs]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-12-07-resident-cuda-replay-status.md
[timing]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md
[timingdata]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/docs/data/ww3_quarter_degree_24h_spot_20261206.tsv
[readme]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/README.md#larger-quarter-degree-ensemble
[python]: https://github.com/h0ffmann/ww3-gpu/commit/5593996
[tags]: https://github.com/h0ffmann/ww3-gpu/commit/55bad3f
[abstractcommit]: https://github.com/h0ffmann/ww3-gpu/commit/11066fb
[pythonreadme]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fdd/python/README.md

[cpuprice]: https://www.poupano.com.br/produtos/processador-intel-core-i9-14900-2-0ghz-5-80-ghz-max-turbo-cache-36mb-24-nucleos
[ramprice]: https://www.kabum.com.br/busca/memoria-kingston-fury-ddr5
[gpuprice]: https://www.hardwarebarato.com/produtos/placas-de-video/rtx-4090
[gpulisting]: https://www.kabum.com.br/produto/387998/placa-de-video-rtx-4090-nvidia-gigabyte-geforce-gaming-oc-24-gb-gddr6x-dlss-ray-tracing-gv-n4090gaming-oc-24gd

[handoff1]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fddfbafaa3fc11d378ef187d0ebee7eb2e04/docs/log/2026-10-18-goal-abbb0456-handover.md
[handoff2]: https://github.com/h0ffmann/ww3-gpu/blob/f0f9fddfbafaa3fc11d378ef187d0ebee7eb2e04/docs/log/2026-10-18-goal-c3e7eecf-handover.md
