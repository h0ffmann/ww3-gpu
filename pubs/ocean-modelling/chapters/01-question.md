# Introduction

A wave forecast has a deadline. The wind fields must arrive, the wave model must advance, and users must receive the products while the forecast is useful. A faster nonlinear interaction calculation helps only to the extent that it shortens this sequence. If other parts of the model still consume most of the run, a large kernel speedup can coexist with a small change in delivery time.

We study the interval from process launch to native model output. This boundary captures initialization, propagation, source integration and writing the requested field. It excludes acquiring the forcing and converting the output. A centre that spends most of its cycle preparing inputs should expect a smaller change in delivery time than the solver ratio reported here.

The software, **ww3-gpu**, couples selected C++ routines to WAVEWATCH III (WW3) through Kokkos. Its design poses two related questions. Can a hybrid implementation reduce elapsed time while keeping a familiar Fortran driver? How much agreement can one establish from a forecast product when the implementations have different execution paths?

We address these questions through an audit of the global trials archived with release 1.0.1 [@archive], the original run directories, a separate instrumented replay and the scheduling code. We extend the earlier report [@aixiv] by checking the original output bytes and model definitions, examining initialization costs and separating causal hypotheses from measured effects. The associated engineering monograph studies how the implementation was developed and reviewed.

# Spectral wave computation

## The state advanced by the solver

Third-generation wave models evolve a directional spectrum rather than prescribing its shape [@wamdi1988; @tolman1991]. For intrinsic angular frequency $\sigma$ and direction $\theta$, let $E$ be the variance density and $N=E/\sigma$ the action density. In local Cartesian coordinates a conservative representation is

$$
\frac{\partial N}{\partial t}
+\nabla_{\mathbf{x}}\cdot[(\mathbf{c}_g+\mathbf{U})N]
+\frac{\partial(\dot{\sigma}N)}{\partial\sigma}
+\frac{\partial(\dot{\theta}N)}{\partial\theta}
=\frac{S_{\mathrm{tot}}}{\sigma}.
$$

Here $\mathbf{c}_g$ is the group velocity relative to the current $\mathbf{U}$. The last two transport terms redistribute action in spectral space. The source term collects processes including wind input, nonlinear interactions and dissipation. The expression identifies computational dependencies. A spherical grid and a wavenumber discretization require the corresponding metric factors and Jacobians [@ww3manual].

Spatial transport links neighbouring cells at a given spectral component. Source integration instead needs the spectrum at a sea point. The useful direction of contiguous access can therefore change within a single model step. A layout selected for one phase can leave another reading widely separated addresses. This is why a port of a pointwise calculation alone leaves a substantial software design problem.

## What a wave-height comparison tests

The spectral significant wave height is related to the zeroth moment by

$$
H_{m0}=4\sqrt{m_0},\qquad
m_0=\int\!\!\int E(\sigma,\theta)\,d\theta\,d\sigma .
$$

Two directional distributions can have the same integral. Even exact equality of a stored height cannot distinguish a redistribution of energy among directions that leaves the integral unchanged. Differences below the resolution of the output representation can also disappear. A restart containing the spectrum would exercise a stronger property. We therefore report the file, variable and horizon with every agreement claim.

# Previous work and the comparison boundary

Ikuyajolu et al. [@ikuyajolu2023] examined GPU execution of wave action source terms in WW3 v6.07. That work motivates parallelism across spectra. Yuan et al. [@yuan2024] studied a GPU implementation of the WAM model at global scale. The latter addresses the same broad forecasting problem with a different solver. A ratio from one study cannot rank the implementations without matching physics, workload, reference hardware and timing boundaries.

Kokkos expresses work distribution and memory spaces separately from the numerical operations [@trott2022]. This separation permits a common source to target host threads and accelerators. It leaves the developer responsible for access patterns, synchronization and the arithmetic seen by the compiler. The experience of moving another ocean model to Kokkos [@koldunov2026] also illustrates the importance of specifying the intermediate implementation against which a result was checked.

Our comparison concerns two deployable configurations. A separate verification procedure selects implementations within a common executable. Keeping these questions separate is essential. The fastest available production reference and the best reference for locating a rounding error need not be the same binary.
